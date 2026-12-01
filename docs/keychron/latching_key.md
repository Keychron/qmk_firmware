# LATCHING_KEY — Raw HID Protocol Documentation

This document is intended for host driver / tool developers. It describes the Raw HID protocol of the `LATCHING_KEY` feature in Keychron firmware: commands, packet formats, return values, size limits and examples.

Implementation: `keyboards/keychron/common/latching_key/latching_key.c` (entry point: `latching_key_raw_hid_rx`). Host implementations should reference the constants in the firmware headers (command IDs, `RAW_EPSIZE`, entry types, etc.) instead of hard-coding values.

## Overview

**Purpose**: The host reads or configures the per-key "latching" entries stored in the firmware through Raw HID. Three runtime behaviors are supported:
- **KEY type**: runtime toggle latching (for basic/modifier keycodes and mouse keycodes `KC_MS_*`)
- **TURBO type**: runtime auto-repeat (for basic/modifier keycodes and mouse keycodes `KC_MS_*`)
- **MACRO type**: runtime repeat / repeat-N-times (for dynamic macro keycodes `QK_MACRO_0` ~ `QK_MACRO_31`)

**Enabling**: set `LATCHING_KEY_ENABLE = yes` in the keyboard `rules.mk`. This includes `latching_key.mk`, which adds the sources and defines `LATCHING_KEY_ENABLE`. MACRO entries require `DYNAMIC_KEYMAP_ENABLE` (otherwise macro keycodes are processed normally and the MACRO type has no effect).

**Transport**: Raw HID packets of fixed length (`RAW_EPSIZE` in the firmware, typically 32 bytes).

**Storage**: Entries are stored in EEPROM as a sparse list: an 8-byte header followed by up to `LATCHING_KEY_CAPACITY` (default 64) records of 3 bytes each.

## Feature bits

The host can query the supported feature bits with the `KC_GET_SUPPORT_FEATURE` command (`KC_GET_SUPPORT_FEATURE = 0xA2`).

Request:
- `data[0] = KC_GET_SUPPORT_FEATURE (0xA2)`
- remaining bytes are reserved

Response:
- `resp[0] = KC_GET_SUPPORT_FEATURE` (echo)
- `resp[1] = KC_SUCCESS` (status, `0x00` means success)
- `resp[2]` = `CAP_IDX_MAX` (maximum hardware capability index)
- `resp[3..4]` = hardware capability mask (16-bit, little-endian)
- `resp[5]` = `FEATURE_IDX_MAX` (maximum feature index)
- `resp[6..9]` = feature mask (32-bit, little-endian)
- `resp[10..]` = reserved / future extension

Feature bit mapping (from `keychron_raw_hid.h`):

| Feature | Bit | Byte | Mask | Description |
|---|---:|---|---|---|
| `FEATURE_LATCHING_KEY` | bit 18 | resp[8] | 0x04 | `LATCHING_KEY` is supported |

Recommended way to check the feature bit (combine into a 32-bit value):

```python
# Send KC_GET_SUPPORT_FEATURE
buf = [0] * 32
buf[0] = 0xA2
dev.write(bytes(buf))
resp = dev.read(32)

# Combine resp[6..9] into a 32-bit feature mask
features = resp[6] | (resp[7] << 8) | (resp[8] << 16) | (resp[9] << 24)

# Check FEATURE_LATCHING_KEY (1 << 18)
FEATURE_LATCHING_KEY = 1 << 18
if features & FEATURE_LATCHING_KEY:
    print("Device supports LATCHING_KEY")
else:
    print("Device does not support LATCHING_KEY")
```

Note: the firmware header is authoritative. The byte positions and masks above reflect the current implementation; future extensions may change the response length or layout.

## Command overview (symbols and values)
- `LATCH_CFG_GET_COUNT` — get the number of records — value `0x16`
- `LATCH_CFG_GET` — read records (paged) — value `0x17`
- `LATCH_CFG_SET` — configure latching entries for keys at layer/row/col — value `0x18`

These commands belong to the misc command group: the host sets `data[0] = KC_MISC_CMD_GROUP (0xA7)` and puts the command code in `data[1]`. Prefer the constants in `keychron_raw_hid.h`.

---

## Packet and field conventions
- `data` is the buffer the device receives and writes the response back to (index starts at 0).
- Key offsets of this interface:
  - `data[0]` — `KC_MISC_CMD_GROUP` (`0xA7`), host-written
  - `data[1]` — command code, host-written
  - `data[2]` — result written by the firmware: `0` = success, `1` = failure
- The device writes the response into the same `data` buffer; the host reads and parses it.

## Entry types

Defined in the enum in `latching_key.h`:
- `LATCH_ENTRY_NONE = 0` — invalid / delete entry
- `LATCH_ENTRY_KEY = 1` — key latching (basic/modifier keycodes and mouse keycodes `KC_MS_*`)
- `LATCH_ENTRY_TURBO = 2` — turbo key (auto-repeat, basic/modifier keycodes and mouse keycodes `KC_MS_*`; rate given by the `n` field in CPS)
- `LATCH_ENTRY_MACRO = 3` — macro repeat (macro keycodes only; infinite repeat or repeat N times)

## Command details

### 1) LATCH_CFG_GET_COUNT
Get the number of configured records.

**Request (Host → Device)**:
- `data[0] = KC_MISC_CMD_GROUP (0xA7)`
- `data[1] = LATCH_CFG_GET_COUNT`
- remaining bytes may be 0

**Response (Device → Host)**:
- `data[2] = 0` (success)
- `data[3] = <count>` (uint8_t): number of configured records
- `data[4] = <capacity>` (uint8_t): maximum number of records (`LATCHING_KEY_CAPACITY`, default 64)

### 2) LATCH_CFG_GET
Read records in pages.

**Request (Host → Device)**:
- `data[0] = KC_MISC_CMD_GROUP (0xA7)`
- `data[1] = LATCH_CFG_GET`
- `data[2] = offset` (uint8_t): start index (from 0)
- `data[3] = count` (uint8_t): number of records requested

**Response (Device → Host)**:
- `data[2] = 0` (success) or `1` (failure)
- On success:
  - `data[3] = offset` (echo of the requested offset)
  - `data[4] = count` (number of records returned)
  - `data[5...]` is the record area; each record is 5 bytes:
    - `byte 0` = `layer` (uint8_t)
    - `byte 1` = `row` (uint8_t)
    - `byte 2` = `col` (uint8_t)
    - `byte 3` = `type` (uint8_t): entry type (`LATCH_ENTRY_KEY` / `TURBO` / `MACRO`)
    - `byte 4` = `n` (uint8_t): MACRO = repeat count (0 = infinite), TURBO = counts per second (CPS, 1~100), KEY = 0
- On failure the content of the remaining bytes is unspecified.

**Failure conditions**:
- `offset + count` is greater than the number of configured records
- `count * 5 + 5 > RAW_EPSIZE`

**Size limits**:
- Each record occupies 5 bytes in the response
- Maximum records per request: `max_count = floor((RAW_EPSIZE - 5) / 5)` (5 when `RAW_EPSIZE` is 32)
- Use `max_count` as the `count` of a single `LATCH_CFG_GET`

### 3) LATCH_CFG_SET
Configure latching entries for the given layer/row/col (batch configuration is supported).

**Request (Host → Device)**:
- `data[0] = KC_MISC_CMD_GROUP (0xA7)`
- `data[1] = LATCH_CFG_SET`
- `data[2] = num_configs` (uint8_t): number of configurations to set
- `data[3...]` is the configuration area; each configuration is 5 bytes:
  - `byte 0` = `layer` (uint8_t)
  - `byte 1` = `row` (uint8_t)
  - `byte 2` = `col` (uint8_t)
  - `byte 3` = `type` (uint8_t): entry type (`LATCH_ENTRY_NONE` / `KEY` / `TURBO` / `MACRO`)
  - `byte 4` = `n` (uint8_t):
    - KEY: ignored (pass 0)
    - TURBO: counts per second (CPS, range 1~100)
    - MACRO: repeat count (0 = infinite, >0 = N times)

**Response (Device → Host)**:
- `data[2] = 0` success or `1` failure
- Configurations are applied in order. If one fails, processing stops and the whole command returns failure; configurations applied before the failing one are kept.

**Validation**:
- `layer < MAX_LAYER` (`LATCHING_KEY_MAX_LAYERS`), `row < MATRIX_ROWS`, `col < MATRIX_COLS`
- `type` must not be greater than `LATCH_ENTRY_MACRO`
- `LATCH_ENTRY_KEY`: the keycode at that position must be a basic/modifier keycode or a mouse keycode `KC_MS_*`
- `LATCH_ENTRY_TURBO`: the keycode at that position must be a basic/modifier keycode or a mouse keycode `KC_MS_*`, and `n` must be in `1~100`; otherwise the command fails
- `LATCH_ENTRY_MACRO`: the keycode at that position must be a macro keycode (`QK_MACRO_0` ~ `QK_MACRO_31`)
- `LATCH_ENTRY_NONE`: deletes the entry at that position (succeeds if it does not exist)
- Setting a position that already has an entry replaces its type and `n`
- Adding a new entry fails when the list is full (`LATCHING_KEY_CAPACITY`)

**Size limits**:
- Each configuration is 5 bytes; the host must ensure `num_configs * 5 + 3 <= RAW_EPSIZE`
- Maximum configurations per request: `max_configs = floor((RAW_EPSIZE - 3) / 5)` (5 when `RAW_EPSIZE` is 32)

## Returned data layout (host-side parsing)

In EEPROM the firmware stores each record in the compact 3-byte `latching_key_record_t` (bit fields: row 3 bits, col 5 bits, layer 5 bits, type 3 bits, n 8 bits). `LATCH_CFG_GET` returns the "expanded" 5-byte record instead:
- `layer` (uint8_t)
- `row` (uint8_t)
- `col` (uint8_t)
- `type` (uint8_t) — entry type (`LATCH_ENTRY_KEY` / `TURBO` / `MACRO`)
- `n` (uint8_t) — MACRO = repeat count (0 = infinite), TURBO = counts per second (CPS, 1~100), KEY = 0

The host must parse the `data[5...]` area byte by byte as above and must not read it as the 3-byte `latching_key_record_t`.

## Examples (byte streams, `RAW_EPSIZE` = 32, unused trailing bytes omitted)

### Get count
```
Request:  A7 16 00 00 ...
Response: A7 16 00 <count> <capacity> ...
Example:  A7 16 00 05 40 ...  (5 records, max 64)
```

### Paged read (offset=2, count=3)
```
Request:          A7 17 02 03 ...
Success response: A7 17 00 02 03 [rec0][rec1][rec2] ...
Failure response: A7 17 01 ...
```

### Configure key latching (layer=1, row=2, col=3, type=KEY)
```
Request:  A7 18 01 01 02 03 01 00 ...
Response: A7 18 00 ...
```

### Batch configuration (2 entries)
```
Request:  A7 18 02
          01 02 03 01 00       // config 1: layer=1, row=2, col=3, type=KEY, n=0
          02 04 02 03 0A       // config 2: layer=2, row=4, col=2, type=MACRO, n=10
          ...
Response: A7 18 00 ...
```

### Configure macro repeat (layer=2, row=4, col=2, type=MACRO, n=10)
```
Request:  A7 18 01 02 04 02 03 0A ...
Response: A7 18 00 ...
```

### Configure turbo key (layer=2, row=4, col=2, type=TURBO, n=10 CPS)
```
Request:  A7 18 01 02 04 02 02 0A ...
Response: A7 18 00 ...
```

### Delete entry (layer=1, row=2, col=3, type=NONE)
```
Request:  A7 18 01 01 02 03 00 00 ...
Response: A7 18 00 ...
```

## Runtime behavior

The latching logic runs in `pre_process_record_kb` (before VIA processing). The layer of an event is the source layer cached at key press, so it stays stable until release even if the layer key is released first. Entries are matched by layer/row/col.

### KEY type (key latching)
- Runtime toggle latching: pressing a key configured as `LATCH_ENTRY_KEY` toggles its latched state; the physical press and release events are swallowed.
- Only for basic keycodes, modifier keycodes and mouse keycodes.
- Pressing the same physical key again releases the latch.
- While a keycode is latched, pressing any other key that produces the same keycode (and is not a latching key) is swallowed; it does not release the latch.
- If another KEY-latching position that produces the same keycode is pressed, the existing latch is released and the new position becomes the latch owner.
- Up to 10 keys can be latched at the same time (`KEY_LATCH_MAX`). If no slot is free, the key is processed normally.

### TURBO type (turbo key)
- Runtime auto-repeat: pressing a key configured as `LATCH_ENTRY_TURBO` sends the key immediately and keeps repeating it while the key is held; the original press/release events are swallowed.
- The `n` field is the repeat rate in counts per second (CPS, 1~100). One count is a complete tap (press + release sent back to back), and a new tap is sent every `round(1000 / n)` ms (for example `n = 10` sends a tap every 100 ms).
- Releasing the key stops repeating; the key must be pressed again to restart.
- When several turbo keys are held, the firmware services them round-robin, one turbo key per task call, to avoid overloading the report.
- Taps are generated in `latching_key_task()` using `timer_read32()`. The task is only run when the transport is USB, or when wireless is connected and the report buffer is empty.
- **Rate limiting**: on wireless transports the interval between two taps is not shorter than `BLUETOOTH_MIN_TAP_INTERVAL_MS` (20 ms, Bluetooth) or `P24G_MIN_TAP_INTERVAL_MS` (8 ms, 2.4 GHz), both defined in `transport.h`. When a tap is rate limited the task simply retries later, so the effective rate may be lower than `n`. Wired keyboards (weak default `latching_turbo_rate_limited()`) are not limited.
- **Mutual exclusion with MACRO repeat**: turbo keys and macro repeat share one lock (`repeat_lock.c`). While a macro repeat is running, pressing a turbo key is swallowed and has no effect; multiple turbo keys can be active together.
- Up to 8 turbo keys can be active at the same time (`TURBO_KEY_MAX`); additional turbo keys are ignored.

### MACRO type (macro repeat)
- Runtime repeat / repeat-N-times: pressing a key configured as `LATCH_ENTRY_MACRO` starts playing the corresponding dynamic macro; key release is swallowed.
- `n = 0`: repeat indefinitely (`MACRO_LATCH_REPEAT`) until the key is pressed again.
- `n > 0`: repeat N times, then stop automatically (`MACRO_LATCH_COUNT_N`). Pressing the key again during playback also stops it.
- Playback is non-blocking: a state machine in `latching_key_task()` processes the macro buffer byte by byte.
- send_string style macros are supported (ASCII characters, tap/down/up keycodes, delays).
- Only one macro repeat can run at a time. Triggering another macro-repeat key while one is running stops the old one and starts the new one.
- **Mutual exclusion with TURBO**: macro repeat and turbo keys share one lock (`repeat_lock.c`). While any turbo key is held, pressing a macro-repeat key is swallowed and has no effect.
- **Rate limiting**: on wireless transports, before each emitting step the firmware checks `latching_macro_rate_limited()`; if the last action is more recent than half of `BLUETOOTH_MIN_TAP_INTERVAL_MS` (Bluetooth) or `P24G_MIN_TAP_INTERVAL_MS` (2.4 GHz), the state machine does not advance and retries on the next task call. Wired keyboards are not limited.
- A macro key without a configured MACRO entry is processed as a normal macro key.

## Implementation notes
- Prefer the constants in the firmware headers (command IDs, `RAW_EPSIZE`, entry types).
- Call `LATCH_CFG_GET_COUNT` before reading, compute the page size from it and `RAW_EPSIZE`, and read page by page to avoid the firmware size check failing.
- When `LATCH_CFG_SET` fails, the host should check:
  - whether layer/row/col are in range (`layer < MAX_LAYER`, `row < MATRIX_ROWS`, `col < MATRIX_COLS`)
  - whether the keycode at that position matches the entry type (KEY/TURBO need a basic/modifier/mouse keycode, MACRO needs a macro keycode)
  - for TURBO, whether `n` is in `1~100`
  - whether the list is full
- Parse records byte by byte according to the entry type definitions.
- Host checklist:
  - [ ] Implement the `LATCH_CFG_GET_COUNT` query and read `LATCH_CFG_GET` in pages based on the result
  - [ ] Ensure `5 * count + 5 <= RAW_EPSIZE` for each `LATCH_CFG_GET`
  - [ ] Ensure `5 * num_configs + 3 <= RAW_EPSIZE` for each `LATCH_CFG_SET`
  - [ ] Support `LATCH_CFG_SET` and check the return code (`data[2]`)
  - [ ] Provide `n` when configuring TURBO (1~100) and MACRO (0 = infinite, >0 = N times)

---

## Behavior when the keymap is modified through VIA

- **Trigger**: when the host sends `id_dynamic_keymap_set_keycode` (dynamic keymap set) through VIA, `via_command_kb` in [keychron_raw_hid.c](../../keyboards/keychron/common/keychron_raw_hid.c) calls `latching_key_on_keymap_set(layer, row, col, new_keycode)` before VIA writes the keycode, and then lets VIA continue processing the command.
- **Purpose**: when the host changes the keycode at a position to a type that is incompatible with the stored entry, the firmware must not keep the entry, which avoids inconsistent or invalid runtime state. The implementation is in [latching_key.c](../../keyboards/keychron/common/latching_key/latching_key.c).
- **Signature**: `void latching_key_on_keymap_set(uint8_t layer, uint8_t row, uint8_t col, uint16_t new_keycode)`.
- **Logic**: if an entry exists at the position and the new keycode is incompatible with its type, the firmware:
  - removes the entry from the sparse record list (overwrite with the last record and decrement the count),
  - clears the toggle flag of that position in the runtime bitmap (layer × row map),
  - saves the updated records to EEPROM.
- **Compatibility rules**:
  - KEY / TURBO entries are kept only if the new keycode is a basic, modifier or mouse keycode
  - MACRO entries are kept only if the new keycode is a macro keycode (`QK_MACRO_0` ~ `QK_MACRO_31`)
- **Startup check**: at init, KEY entries whose position no longer holds a basic/modifier/mouse keycode are removed in the same way.
- **Host recommendation**: after modifying the keymap, if the UI/tool depends on the latching list, call `LATCH_CFG_GET_COUNT` and the paged `LATCH_CFG_GET` again to refresh. If `LATCH_CFG_SET` fails, ask the user to confirm that the keycode at that position is valid for the entry type.
