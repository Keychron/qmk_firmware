# BOOTLOADER_JUMP — Raw HID Interface Specification

This document is intended for driver / host-application developers. It describes the `BOOTLOADER_JUMP` flow implemented in the firmware: the host asks the device, over Raw HID, to start a physical key confirmation, and the device finally jumps to the bootloader/DFU after a second confirmation from the host. It covers the packet format, state machine, timing parameters, an example and integration advice.

> Note: this specification is based on the implementation in `keychron_raw_hid.c`, `dfu_info.c` and `bootloader_confirm.{c,h}`. Host software should prefer the constants from the firmware headers (e.g. `KC_MISC_CMD_GROUP` and `BOOTLOADER_JUMP`) instead of hard-coding values, unless you have verified the values for a specific firmware version.

## Overview
- Function: the host sends a `BOOTLOADER_JUMP` request over Raw HID and the device enters a "physical key confirmation" flow (the user must hold ESC + TAB on the device). Once the keys have been held long enough, the device reports `BL_AWAIT_CONFIRM` to the host. The host must then send `BOOTLOADER_JUMP` again to complete the jump to the bootloader/DFU.
- Design principle: a physical confirmation by the user prevents accidental or malicious triggering. When ESC + TAB are detected together, the firmware clears the keyboard report (`clear_keyboard()`) so the held keys are not reported to the host.

## Feature Bits

### Querying feature bits (KC_GET_SUPPORT_FEATURE)

The host queries the features supported by the device with the `KC_GET_SUPPORT_FEATURE (0xA2)` command.

**Request:**
- `data[0]` = `KC_GET_SUPPORT_FEATURE` (0xA2)
- `data[1..]` = reserved

**Response:**
- `resp[0]` = `KC_GET_SUPPORT_FEATURE` (0xA2, echoed command)
- `resp[1]` = `KC_SUCCESS` (0x00, status code)
- `resp[2]` = `CAP_IDX_MAX` (maximum hardware capability index)
- `resp[3..4]` = hardware capability mask (16-bit, little-endian)
- `resp[5]` = `FEATURE_IDX_MAX` (maximum software feature index)
- `resp[6..9]` = software feature mask (32-bit, little-endian)

### Feature bit for BOOTLOADER_JUMP

- Bit index: `FEATURE_IDX_BOOTLOADER_TRIGGER = 16`
- Feature macro: `FEATURE_BOOTLOADER_TRIGGER = (1u << 16)`
- Build option: `BOOTLOADER_TRIGGER_ENABLE`
- Mask value: `0x00010000`

> Note: in the 32-bit little-endian feature mask, bit 16 is bit 0 of `resp[8]` (`resp[6]` holds bits 0–7, `resp[7]` bits 8–15, `resp[8]` bits 16–23, `resp[9]` bits 24–31).

### Example: checking FEATURE_BOOTLOADER_TRIGGER

**Method 1: check the byte and bit directly**
```python
# Send the query
buf = [0] * 64
buf[0] = 0xA2  # KC_GET_SUPPORT_FEATURE
dev.write(bytes(buf))

# Read the response
resp = dev.read(64)
# resp[0]    = 0xA2 (echoed command)
# resp[1]    = 0x00 (KC_SUCCESS)
# resp[2]    = maximum capability index
# resp[3..4] = hardware capability mask
# resp[5]    = maximum feature index
# resp[6..9] = software feature mask (32-bit, little-endian)

# FEATURE_BOOTLOADER_TRIGGER is bit 16 -> bit 0 of resp[8]
if resp[8] & 0x01:
    print("Device supports BOOTLOADER_JUMP")
else:
    print("Device does not support BOOTLOADER_JUMP")
```

**Method 2: combine into a 32-bit integer**
```python
# Combine resp[6..9] into a 32-bit feature mask
features = resp[6] | (resp[7] << 8) | (resp[8] << 16) | (resp[9] << 24)
FEATURE_BOOTLOADER_TRIGGER = 0x00010000  # 1 << 16

if features & FEATURE_BOOTLOADER_TRIGGER:
    print("Device supports BOOTLOADER_JUMP")
```

> **Recommendation**: before sending `BOOTLOADER_JUMP`, the host should check the `FEATURE_BOOTLOADER_TRIGGER` bit via `KC_GET_SUPPORT_FEATURE`, so that no invalid request is sent to a device that does not support the feature.

### Querying the trigger type (DFU_INFO_GET)

The key combination used for the confirmation can be queried with `DFU_INFO_GET`.

**Request:**
- `data[0]` = `KC_MISC_CMD_GROUP` (0xA7)
- `data[1]` = `DFU_INFO_GET` (0x02)
- `data[2..5]` = list of requested info types (`DFU_INFO_MAX - 1` = 4 bytes). Use `0` for unused entries. The request is rejected with `KC_FAIL` if the packet is shorter than 6 bytes.

| Info type | Value | Meaning |
| --- | --- | --- |
| `DFU_INFO_CHIP` | 1 | MCU name string |
| `DFU_INFO_TYPE` | 2 | Bootloader type (`BL_TYPE_STM32` = 1, `BL_TYPE_WB32` = 2, `BL_TYPE_AT32` = 3, otherwise 0) |
| `DFU_INFO_NAME` | 3 | DFU device name string |
| `DFU_INFO_TRIGGER` | 4 | Trigger type (only when `BOOTLOADER_TRIGGER_ENABLE` is defined) |

**Response:**
- `resp[0]` = `KC_MISC_CMD_GROUP`, `resp[1]` = `DFU_INFO_GET`
- `resp[2]` = `KC_SUCCESS` or `KC_FAIL` (e.g. request too short or response does not fit in the packet)
- `resp[3..]` = a sequence of `[type][length][value...]` items, one for each recognised requested type, in request order

For `DFU_INFO_TRIGGER` the value is a single byte, `BL_TRIGGER_KEY`; the default `BL_TRIGGER_ESC_TAB = 1` means ESC + TAB.

## Command ID Values

To simplify driver implementation, the constants used by the firmware are listed here (the symbols in the firmware header `keychron_raw_hid.h` are authoritative):

- `KC_MISC_CMD_GROUP` = 0xA7  // misc command group in Raw HID
- `BOOTLOADER_JUMP` = 0x15    // command ID of the jump command described here

Example: a Raw HID packet normally sets `data[0] = KC_MISC_CMD_GROUP (0xA7)` and `data[1] = BOOTLOADER_JUMP (0x15)`.

## Packet Format (Raw HID)
The firmware uses fixed-length Raw HID packets (`RAW_EPSIZE`, 32 bytes in QMK; the firmware definition is authoritative).

- Host -> device (request)
  - `data[0]` = `KC_MISC_CMD_GROUP`  // command group
  - `data[1]` = `BOOTLOADER_JUMP`    // this command ID
  - `data[2..]` = reserved (no additional parameters in the current implementation)

- Device -> host (response / notification)
  - `resp[0]` = `KC_MISC_CMD_GROUP`
  - `resp[1]` = `BOOTLOADER_JUMP`
  - `resp[2]` = status (always `KC_SUCCESS` in the current implementation)
  - `resp[3]` = `bl_state` (state enumeration, see below)
  - remaining bytes are 0

> Note: the host should drive its UI/interaction from `resp[3]`, and should not rely on receiving ESC/TAB events to detect user actions (the device clears these key reports during the confirmation).

> Note: the response is a notification sent by the firmware with `raw_hid_send()`; it is sent on every state change as well as in reply to a request.

## State Enumeration
States implemented in the firmware (`bl_state_t`) and their meaning:

- `BL_IDLE = 0`: idle.
- `BL_WAITING = 1`: a host request has been accepted; waiting for the user to press ESC + TAB.
- `BL_HOLDING = 2`: ESC + TAB are both pressed and the hold timer is running. If they are released before the required time, the state returns to `BL_WAITING`. When ESC and TAB are detected together, the firmware immediately calls `clear_keyboard()` so the held keys are not reported to the host.
- `BL_AWAIT_CONFIRM = 3`: the keys were held long enough; the device has confirmed locally and notifies the host, and waits for the host to send `BOOTLOADER_JUMP` again to trigger the final jump.
- `BL_CONFIRMED = 4`: the host confirmed; the device will jump to the bootloader/DFU.
- `BL_TIMEOUT = 5`: timed out; the flow is cancelled and the device returns to `BL_IDLE`.
- `BL_EXCEEDED = 6`: the maximum number of triggers was exceeded. The firmware reports this state and refuses further requests until the device is power-cycled, to prevent the host/malware from triggering the flow repeatedly.

`resp[3]` is always one of the values above. The firmware sends a notification whenever the state changes. A `BOOTLOADER_JUMP` request received while the state is not `BL_IDLE`/`BL_TIMEOUT`/`BL_AWAIT_CONFIRM` does not restart the flow; the device just replies with the current state.

## Flow Diagrams

### State machine

`BL_TIMEOUT` and `BL_EXCEEDED` are notifications; after a timeout the device is back in `BL_IDLE` (a new request is accepted again).

```mermaid
stateDiagram-v2
    [*] --> BL_IDLE
    BL_IDLE --> BL_WAITING: BOOTLOADER_JUMP request (trigger count below limit)
    BL_IDLE --> BL_EXCEEDED: BOOTLOADER_JUMP request (trigger count at limit)
    BL_EXCEEDED --> BL_EXCEEDED: any request (until power cycle)
    BL_WAITING --> BL_HOLDING: ESC + TAB pressed together
    BL_HOLDING --> BL_WAITING: keys released early
    BL_HOLDING --> BL_AWAIT_CONFIRM: held for 3 s
    BL_WAITING --> BL_IDLE: 60 s timeout (notify BL_TIMEOUT)
    BL_HOLDING --> BL_IDLE: 60 s timeout (notify BL_TIMEOUT)
    BL_AWAIT_CONFIRM --> BL_CONFIRMED: host sends BOOTLOADER_JUMP again
    BL_AWAIT_CONFIRM --> BL_IDLE: no host confirmation within 1 s (notify BL_TIMEOUT)
    BL_CONFIRMED --> [*]: clear_keyboard, wait 100 ms, bootloader_jump
```

### Message sequence

```mermaid
sequenceDiagram
    participant H as Host
    participant D as Device
    participant U as User

    H->>D: KC_GET_SUPPORT_FEATURE (0xA2)
    D-->>H: feature mask (FEATURE_BOOTLOADER_TRIGGER set)
    H->>D: BOOTLOADER_JUMP (request)
    D-->>H: BL_WAITING
    U->>D: press ESC + TAB
    D-->>H: BL_HOLDING
    Note over D: hold timer runs (3 s)
    D-->>H: BL_AWAIT_CONFIRM
    H->>D: BOOTLOADER_JUMP (confirm, within 1 s)
    D-->>H: BL_CONFIRMED
    Note over D: clear_keyboard, wait 100 ms
    D->>D: bootloader_jump()
```

## Timing Parameters (firmware defaults)
- `BL_CONFIRM_HOLD_TIME_MS`: hold time, default 3000 ms (3 s). The user must keep ESC + TAB pressed for at least this long.
- `BL_CONFIRM_TIMEOUT_MS`: overall timeout, default 60000 ms (60 s), measured from the accepted request. The user must finish the key confirmation within 60 s, otherwise the device sends `BL_TIMEOUT` and returns to `BL_IDLE`.
- `BL_AWAIT_CONFIRM_TIMEOUT_MS`: host confirmation timeout, default 1000 ms (1 s). After entering `BL_AWAIT_CONFIRM`, the device waits for the host to send `BOOTLOADER_JUMP` again; if it is not received within 1 s, the device sends `BL_TIMEOUT` and returns to `BL_IDLE`.
- On `BL_CONFIRMED`, the firmware sends the notification, calls `clear_keyboard()`, waits 100 ms (`wait_ms(100)`) and then calls `bootloader_jump()`.

## Maximum Number of Triggers
To prevent the host or malware from repeatedly starting the confirmation flow, the firmware limits the number of triggers (`BL_CONFIRM_MAX_TRIGGERS`, default 3). Each time a new flow is started from `BL_IDLE`/`BL_TIMEOUT` the counter is incremented; the counter is only cleared by a power cycle. Once the limit has been reached, the next request makes the device report `BL_EXCEEDED`, and no further flow is accepted until the device is power-cycled (unplug/re-plug or power off). After receiving `BL_EXCEEDED`, the host should stop retrying and ask the user to power-cycle the device.

The host should not apply strict timeouts based on these values, and should rely on the device state messages instead.

## Host / Driver Implementation Advice
1. Send the request:
   - Build a Raw HID packet with `data[0]=KC_MISC_CMD_GROUP`, `data[1]=BOOTLOADER_JUMP` and the rest zero; send it once.
   - Do not resend frequently. If a retry is needed, wait for a device state reply or for the timeout first.
2. Listen for device replies:
   - Receive Raw HID packets and check that the first two bytes are `KC_MISC_CMD_GROUP/BOOTLOADER_JUMP`.
   - Use the state in `resp[3]` to drive the UI:
     - `BL_WAITING`: prompt "Hold ESC+TAB to confirm".
     - `BL_HOLDING`: show the hold progress (countdown or progress bar).
     - `BL_AWAIT_CONFIRM`: the device has confirmed locally. The host must send `BOOTLOADER_JUMP` again as soon as possible (within 1 s) to complete the confirmation.
     - `BL_CONFIRMED`: the host confirmed (the second `BOOTLOADER_JUMP` was sent) and the device will enter the bootloader; tell the user the device is entering DFU mode. Do not send further commands; wait for the device to disconnect or re-enumerate.
     - `BL_TIMEOUT`: show "timed out" and allow a retry.
     - `BL_EXCEEDED`: stop retrying and ask the user to power-cycle the device.
3. Cancel / retry strategy:
   - The firmware does not implement an explicit "cancel" command. The device sends `BL_TIMEOUT` automatically on timeout and returns to `BL_IDLE`.
4. About ESC/TAB reports:
   - When ESC + TAB are detected together (`BL_HOLDING`), the firmware clears all key reports with `clear_keyboard()`. During `BL_WAITING`, if ESC and TAB are not pressed at the same time, they are still reported normally.
   - The host must not rely on receiving ESC/TAB key events to decide whether the user pressed them (once `BL_HOLDING` is entered the key reports are cleared); use the `BL_HOLDING` / `BL_AWAIT_CONFIRM` states sent by the device.

## Example: Python (hidapi)
```python
import hid

RAW_EPSIZE = 32
# Prefer the constants from the firmware header; values shown here are for illustration
KC_MISC_CMD_GROUP = 0xA7
BOOTLOADER_JUMP = 0x15

dev = hid.Device(vid=0x1234, pid=0x5678)  # replace with the real VID/PID

# Send the request
buf = [0] * RAW_EPSIZE
buf[0] = KC_MISC_CMD_GROUP
buf[1] = BOOTLOADER_JUMP
dev.write(bytes(buf))

print('Request sent, waiting for the device...')

while True:
    resp = dev.read(RAW_EPSIZE, timeout=5000)
    if not resp:
        continue
    if resp[0] != KC_MISC_CMD_GROUP or resp[1] != BOOTLOADER_JUMP:
        continue
    state = resp[3]
    if state == 1:
        print('Device: WAITING (hold ESC+TAB on the keyboard)')
    elif state == 2:
        print('Device: HOLDING (timing the hold)')
    elif state == 3:
        print('Device: AWAIT_CONFIRM (confirmed locally, waiting for the host to confirm)')
        # The host should resend BOOTLOADER_JUMP as soon as possible (within 1 s)
        buf = [0] * RAW_EPSIZE
        buf[0] = KC_MISC_CMD_GROUP
        buf[1] = BOOTLOADER_JUMP
        dev.write(bytes(buf))
        print('BOOTLOADER_JUMP resent, waiting for the final confirmation...')
    elif state == 4:
        print('Device: CONFIRMED (the device will enter the bootloader)')
        break
    elif state == 5:
        print('Device: TIMEOUT')
        break
    elif state == 6:
        print('Device: EXCEEDED (power-cycle the device before retrying)')
        break

# After CONFIRMED, wait for the device to disconnect and enter the bootloader
print('Waiting for the device to enter the bootloader...')
```

> Note: take the values of `KC_MISC_CMD_GROUP` and `BOOTLOADER_JUMP` from the firmware headers rather than hard-coding them blindly.

## Debugging Tips
- If no response is received:
  - Check the Raw HID permissions and VID/PID, and make sure the correct device was opened.
  - Make sure the firmware was built with Raw HID and `BOOTLOADER_TRIGGER_ENABLE`, and that `FEATURE_BOOTLOADER_TRIGGER` is reported.
- If `BL_WAITING` is received but the keys have no effect:
  - Make sure layer 0 of the keymap contains `KC_ESC` and `KC_TAB` (the firmware locates the two keys in layer 0 with `keycode_at_keymap_location_raw()`; the keycodes can be overridden with `BL_TRIGGER_ESC_KEYCODE` / `BL_TRIGGER_TAB_KEYCODE`).
  - Make sure `matrix_scan_kb()` is called periodically. It is defined in `bootloader_confirm.c` and calls `bootloader_confirm_scan()`; a keyboard-level `matrix_scan_kb()` elsewhere would conflict with it.
- If `BL_CONFIRMED` is received but the device does not enter the bootloader:
  - The firmware waits about 100 ms after sending `BL_CONFIRMED` before jumping, so the host should wait for a while before trying to talk to the device or looking for a DFU device.

## Quick Checklist (minimum driver requirements)
- [ ] Check `FEATURE_BOOTLOADER_TRIGGER` (bit 0 of `resp[8]` of `KC_GET_SUPPORT_FEATURE`)
- [ ] Send Raw HID: `data[0]=KC_MISC_CMD_GROUP`, `data[1]=BOOTLOADER_JUMP`
- [ ] Receive and parse replies, handle the state in `resp[3]`
- [ ] Resend `BOOTLOADER_JUMP` within 1 s after `BL_AWAIT_CONFIRM`
- [ ] After `BL_CONFIRMED`, wait for the device to enter the bootloader (or detect the DFU device)
- [ ] Do not rely on ESC/TAB events to detect the key action (use the device state)
