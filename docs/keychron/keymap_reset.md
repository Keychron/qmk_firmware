# KEYMAP_RESET — Raw HID Interface Specification

This document is intended for driver/host-software developers. It describes the `KEYMAP_RESET` flow implemented in the firmware, which restores specified layers, matrix positions (row/column) and encoders to their default keycodes over Raw HID. It covers the protocol format, parameter definitions, execution semantics, sample code and integration advice.

> Note: This specification is based on the current implementation of `keychron_raw_hid.c`, `keychron_raw_hid.h` and `keymap_reset.c` in the repository. Host software should use the constants from the firmware headers (e.g. `KC_MISC_CMD_GROUP` and `KEYMAP_RESET`) instead of hard-coding values.

## Overview
- Function: The host sends a `KEYMAP_RESET` request over Raw HID. The device selects the layers / rows / columns (and optionally encoders) to restore according to the masks, and resets the dynamic keymap entries to their default keycodes.
- Granularity: Partial reset is supported; the whole keymap does not have to be reset at once.
- Design principle: The host explicitly specifies the target range, and the firmware only restores the matching positions.

## Feature Bits

### Querying feature bits (KC_GET_SUPPORT_FEATURE)

The host can first send `KC_GET_SUPPORT_FEATURE` to query device capabilities and confirm that `KEYMAP_RESET` is supported.

**Request format:**
- `data[0]` = `KC_GET_SUPPORT_FEATURE` (0xA2)
- `data[1..]` = reserved

**Response format (key fields):**
- `resp[0]` = `KC_GET_SUPPORT_FEATURE` (command echo)
- `resp[1]` = `KC_SUCCESS` (0x00)
- `resp[2]` = `CAP_IDX_MAX` (not relevant here)
- `resp[3..4]` = capability (16-bit, little-endian; not relevant here)
- `resp[5]` = `FEATURE_IDX_MAX`
- `resp[6..9]` = `features` (32-bit, little-endian)

### Feature bit for KEYMAP_RESET

- `FEATURE_KEYMAP_RESET = (1 << FEATURE_IDX_KEYMAP_RESET)`
- In the current implementation: `FEATURE_IDX_KEYMAP_RESET = 14`
- Corresponding 32-bit feature mask: `0x00004000`

### Example: checking FEATURE_KEYMAP_RESET

**Method 1: Combine the 32-bit features value (recommended)**
```python
# resp is the response to KC_GET_SUPPORT_FEATURE
# resp[6..9] is the little-endian 32-bit features value
features = resp[6] | (resp[7] << 8) | (resp[8] << 16) | (resp[9] << 24)
FEATURE_KEYMAP_RESET = 1 << 14

if features & FEATURE_KEYMAP_RESET:
    print("Device supports KEYMAP_RESET")
else:
    print("Device does not support KEYMAP_RESET")
```

**Method 2: Check the byte bit directly**
```python
# bit14 is in byte 1 of features (0-based) = bit 6 of resp[7]
if resp[7] & 0x40:
    print("Device supports KEYMAP_RESET")
```

> Important: The host should check `FEATURE_KEYMAP_RESET` before sending `KEYMAP_RESET`, to avoid sending invalid requests to unsupported devices.

## Command ID Values

- `KC_MISC_CMD_GROUP` = 0xA7
- `KEYMAP_RESET` = 0x14

When sending this command, normally set:
- `data[0] = KC_MISC_CMD_GROUP`
- `data[1] = KEYMAP_RESET`

## Packet Format (Raw HID)

The firmware uses fixed-length Raw HID packets (usually `RAW_EPSIZE=64`; the firmware definition prevails).

### Host -> Device (request)
- `data[0]`: `KC_MISC_CMD_GROUP`
- `data[1]`: `KEYMAP_RESET`
- `data[2]`: `layer_mask`
- `data[3]`: `encoder_mask`
- `data[4..]`: `row_mask`, encoded row by row, 3 bytes per row (little-endian)

`row_mask` encoding rules (consistent with the firmware implementation):
- Row `i` uses `data[4 + i*3]`, `data[5 + i*3]` and `data[6 + i*3]`
- The firmware writes into a `uint32_t` via `memcpy(&row_mask[i], &data[j], 3)`
- Whether column `c` is selected is determined by `(row_mask[i] & (1 << c))`

### Device -> Host (response)
- `resp[0]`: `KC_MISC_CMD_GROUP`
- `resp[1]`: `KEYMAP_RESET`
- `resp[2]`: result code
  - `0`: success
  - `1`: failure
- Remaining bytes are not cleared: the firmware reuses the request buffer and only overwrites `resp[2]`, so the other bytes echo the request. Hosts should ignore them.

> In the current implementation `keymap_reset()` always returns `true`, so `resp[2]` is `0` on the normal path.

## Execution Semantics (Firmware Behavior)

After receiving `KEYMAP_RESET`, the firmware performs the following:

1. Iterate `layer = 0 .. DYNAMIC_KEYMAP_LAYER_COUNT-1`
   - Skip the layer if its bit is not set in `layer_mask`
2. For each selected layer, iterate all matrix positions `(r, c)`
   - If the bit for the column is set in `row_mask[r]`, restore it:
     - `dynamic_keymap_set_keycode(layer, r, c, keycode_at_keymap_location_raw(layer, r, c))`
3. Still within the same selected layer, if `ENCODER_MAP_ENABLE` is enabled
   - Iterate the encoders selected by `encoder_mask`
   - Restore both the clockwise and counter-clockwise keycodes:
     - `dynamic_keymap_set_encoder(layer, ..., true,  keycode_at_encodermap_location_raw(layer, ..., true))`
     - `dynamic_keymap_set_encoder(layer, ..., false, keycode_at_encodermap_location_raw(layer, ..., false))`

> Encoders are only reset on layers selected by `layer_mask`. If `layer_mask` is 0, nothing is reset even when `encoder_mask` is non-zero.

## Mask Parameters

### layer_mask
- 8-bit bitmap; bitN indicates whether layer N is reset
- Examples:
  - `0x01`: layer 0 only
  - `0x03`: layer 0 and layer 1

### encoder_mask
- 8-bit bitmap; bitN indicates whether encoder N is reset
- Only effective when compiled with `ENCODER_MAP_ENABLE`

### row_mask
- 24 valid bits per row (3 bytes); bitC indicates whether column C of that row is reset
- Examples (for a single row):
  - `0x000001`: reset column 0 only
  - `0x00000F`: reset columns 0~3
  - `0xFFFFFF`: reset the first 24 columns of the row
- Limitations:
  - The firmware reads `3 * MATRIX_ROWS` bytes starting at `data[4]` without checking the packet length, so `4 + 3 * MATRIX_ROWS` must fit in the Raw HID packet (at most 20 rows for 64 bytes).
  - Only 24 columns per row can be addressed; columns beyond that are not supported.

## Host/Driver Implementation Advice
1. Query features first
   - Use `KC_GET_SUPPORT_FEATURE` to confirm that `FEATURE_KEYMAP_RESET` is enabled
2. Build masks precisely
   - Avoid accidentally overwriting with all-ones; set `layer_mask/row_mask/encoder_mask` according to the actual UI selection
3. Verify the result after sending
   - Check that `resp[0..1]` matches `KC_MISC_CMD_GROUP/KEYMAP_RESET`
   - Check that `resp[2]` is 0
4. Keep the UI consistent
   - Refresh the dynamic keymap display after the operation to avoid the UI going out of sync with the device

## Example: Minimal Python (hidapi) Integration

```python
import hid

RAW_EPSIZE = 64
KC_MISC_CMD_GROUP = 0xA7
KEYMAP_RESET = 0x14

# Example: reset "row 0, columns 0~3" on layer 0, leave encoders untouched
layer_mask = 0x01
encoder_mask = 0x00

# Build to the device's MATRIX_ROWS length; only 6 rows shown here
row_masks = [0] * 6
row_masks[0] = 0x00000F  # row0, col0~3

buf = [0] * RAW_EPSIZE
buf[0] = KC_MISC_CMD_GROUP
buf[1] = KEYMAP_RESET
buf[2] = layer_mask
buf[3] = encoder_mask

j = 4
for mask in row_masks:
    buf[j + 0] = mask & 0xFF
    buf[j + 1] = (mask >> 8) & 0xFF
    buf[j + 2] = (mask >> 16) & 0xFF
    j += 3

dev = hid.Device(vendor_id=0x1234, product_id=0x5678)
dev.write(bytes(buf))

resp = dev.read(RAW_EPSIZE, timeout_ms=1000)
if resp and resp[0] == KC_MISC_CMD_GROUP and resp[1] == KEYMAP_RESET and resp[2] == 0:
    print("KEYMAP_RESET succeeded")
else:
    print("KEYMAP_RESET failed or invalid response")
```

> Note: `MATRIX_ROWS` and VID/PID in the example should be adjusted to the specific device; use the values exported by the firmware headers for command constants.

## Debugging Tips
- No response
  - Check Raw HID permissions, device path, and VID/PID
  - Confirm the firmware was built with `KEYMAP_RESET_ENABLE`
- Response is successful but the result is not as expected
  - First check that `layer_mask` and `row_mask` bitmaps are packed correctly in little-endian order
  - Check whether column bit indices were confused with physical key positions
- Encoder not reset
  - Confirm the firmware enables `ENCODER_MAP_ENABLE`
  - Confirm the corresponding bit in `encoder_mask` is set to 1

## Quick Checklist (Minimum Driver Requirements)
- [ ] Call `KC_GET_SUPPORT_FEATURE` first and check `FEATURE_KEYMAP_RESET`
- [ ] Fill `layer_mask`, `encoder_mask` and `row_mask` per the protocol
- [ ] Send `KC_MISC_CMD_GROUP + KEYMAP_RESET`
- [ ] Verify the response `resp[2] == 0`
- [ ] Refresh the host-side keymap view
