# MACRO_REPEAT — Raw HID Protocol Documentation

This document is intended for host driver / tool developers. It describes the Raw HID protocol of the standalone `MACRO_REPEAT` feature in Keychron firmware: commands, packet formats, return values and repeat count semantics.

Implementation: `keyboards/keychron/common/advanced_key/macro_repeat/macro_repeat.c`. Host implementations should reference the constants in the firmware headers instead of hard-coding command values, feature bits or slot counts.

## Overview

**Purpose**: The host configures the macro repeat `repeat_count` of dynamic macro keycodes through Raw HID. The configuration is per `macro_id`, not per physical key position.

**Index range**: `macro_id` follows `DYNAMIC_KEYMAP_MACRO_COUNT`, 0..15 by default, which corresponds to `QK_MACRO_0`..`QK_MACRO_15` in `quantum/keycodes.h`.

**Transport**: Raw HID packets of fixed length (`RAW_EPSIZE`).

## Repeat count semantics

Each `macro_id` stores a single `repeat_count`:
- `0`: not set. Pressing the macro key runs the normal dynamic macro without entering macro repeat.
- `0xFF`: infinite. The macro keeps repeating until the same physical key is pressed again or another macro replaces it.
- `1..254`: finite number of repetitions.

The default value is `0`. Because the erased state of the EEPROM is also 0, an uninitialized area naturally reads as "not set" for all macros.

## Feature bits

The host can query the device capabilities with `KC_GET_SUPPORT_FEATURE`.

Feature bit mapping:
- `FEATURE_MACRO_REPEAT`: the standalone `MACRO_REPEAT` feature is supported

## Command overview

These commands belong to `KC_MISC_CMD_GROUP`:
- `MACRO_REPEAT_GET` — read `macro_id` configurations (paged)
- `MACRO_REPEAT_SET` — write `macro_id` configurations (batch)

## Packet conventions

Key offsets:
- `data[1]`: command code
- `data[2]`: result, `0` = success, `1` = failure
- For an unrecognized command the firmware sets `data[0]` to `0xFF`

## Command details

### 1) MACRO_REPEAT_GET

Request:
- `data[1] = MACRO_REPEAT_GET`
- `data[2] = offset`
- `data[3] = count`

Response:
- `data[2] = 0` or `1`
- `data[3] = offset`
- `data[4] = count`
- `data[5...]` is the `repeat_count` array, returned in order starting at `offset`, 1 byte per entry

Size limits:
- 1 byte per entry
- The host must ensure `count + 5 <= RAW_EPSIZE`

Notes:
- `offset` and `count` of GET apply to the fixed macro repeat slots, not only to the configured entries.
- The i-th byte of the response corresponds to `macro_id = offset + i`.

### 2) MACRO_REPEAT_SET

Request:
- `data[1] = MACRO_REPEAT_SET`
- `data[2] = num_configs`
- `data[3...]` is the configuration area, 2 bytes per configuration:
  - `byte 0` = `macro_id`
  - `byte 1` = `repeat_count`

Response:
- `data[2] = 0` or `1`

Size limits:
- 2 bytes per configuration
- The host must ensure `2 * num_configs + 3 <= RAW_EPSIZE`

Validation:
- `macro_id` must be in the range `0..MACRO_REPEAT_COUNT-1`
- All 8-bit values of `repeat_count` are valid; see above for the meaning of `0`, `0xFF` and `1..254`

## Runtime behavior

- Only a `macro_id` with a non-zero `repeat_count` takes the macro repeat path.
- With `repeat_count = 0xFF` the macro repeats indefinitely.
- With `repeat_count` in `1..254` the counter is decremented after each complete playback, and playback stops when it reaches 0.
- Pressing the same physical key that started the macro repeat again stops the current playback.
- While a macro is repeating, triggering another configured macro replaces the current playback target.
- Macro playback is non-blocking and is advanced by a task state machine.

## Host recommendations

- To read the complete state, call `MACRO_REPEAT_GET` page by page according to the current capacity.
- In a UI, show `repeat_count = 0` as disabled and `0xFF` as infinite.
- After configuring, read the corresponding slots or page again to verify the written values.
