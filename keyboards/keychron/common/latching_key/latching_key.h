/* Copyright 2026 @ Keychron (https://www.keychron.com)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General PublicLicense for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "action.h"

// Latch entry types stored in EEPROM
enum {
    LATCH_ENTRY_NONE = 0,
    LATCH_ENTRY_KEY,
    LATCH_ENTRY_TURBO,
    LATCH_ENTRY_MACRO,
};

void latching_key_init(void);
void latching_key_config_reset(void);
void latching_key_clear_latches(void);
void latching_key_release_latches(void);

// Periodic task hook (called from Keychron housekeeping task)
void latching_key_task(void);

/* Process latching key events. Called from pre_process_record_kb.
 * Returns false to swallow the event.
 * Supports:
 * - KEY type: runtime toggle latching for basic/modifier keys and mouse keycodes (KC_MS_*)
 * - MACRO type: runtime repeat/count-n for dynamic macro keycodes
 * - TURBO type: runtime auto-repeat for basic/modifier keys and mouse keycodes (KC_MS_*)
 */
bool latching_key_process_record(uint16_t keycode, keyrecord_t *record);

// Configure an entry (stored in EEPROM).
// type: LATCH_ENTRY_NONE/KEY/MACRO/TURBO
// n: KEY ignored; MACRO repeat count (0=infinite, >0=N); TURBO count per second (CPS, valid 1..100)
bool latching_key_config_set(uint8_t layer, uint8_t row, uint8_t col, uint8_t type, uint8_t n);

void latching_key_raw_hid_rx(uint8_t *data, uint8_t length);

/* Called when a dynamic keymap set operation is received via VIA.
 * layer/row/col indicate the physical position being changed,
 * new_keycode is the keycode being written (host-supplied).
 * If the position exists in the latching list and the new keycode
 * is not compatible with the entry type, the entry will be removed.
 */
void latching_key_on_keymap_set(uint8_t layer, uint8_t row, uint8_t col, uint16_t new_keycode);
