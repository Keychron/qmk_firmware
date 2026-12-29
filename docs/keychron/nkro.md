# Keychron NKRO Raw HID Protocol

This document describes the NKRO-related Raw HID protocol fields and their bit definitions in `keyboards/keychron/common/nkro.c`.

## Status Bit Definitions

When `NKRO_GET` returns, `data[3]` is the status byte, defined bitwise as follows:

- `NKRO_STATUS_SUPPORTED_MASK` (`1u << 0`): Firmware supports the NKRO feature
- `NKRO_STATUS_ADAPTIVE_MASK` (`1u << 1`): Firmware supports Adaptive NKRO mode
- `NKRO_STATUS_ENABLED_MASK` (`1u << 2`): NKRO is currently enabled (only valid in normal NKRO mode)

## NKRO_GET Behavior

When handling `NKRO_GET`:

- `data[2] = KC_SUCCESS`
- `data[3]` includes `NKRO_STATUS_SUPPORTED_MASK` by default
- If `ADAPTIVE_NKRO_ENABLE` is defined:
  - Additionally set `NKRO_STATUS_ADAPTIVE_MASK`
- If `ADAPTIVE_NKRO_ENABLE` is not defined:
  - Set `NKRO_STATUS_ENABLED_MASK` when `keymap_config.nkro` is true

## NKRO_SET Behavior

When handling `NKRO_SET`:

- If `data[2] > 1`, return `KC_FAIL`
- Writing is only allowed when `ADAPTIVE_NKRO_ENABLE` is not defined:
  - `keymap_config.nkro = data[2]`
  - Call `eeconfig_update_keymap(keymap_config.raw)` to persist
  - Return `KC_SUCCESS`
- Under other compile conditions, return `KC_FAIL`
