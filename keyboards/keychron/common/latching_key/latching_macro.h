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

#include <stdbool.h>
#include <stdint.h>
#include "action.h"

void latching_macro_task(void);
void latching_macro_stop(void);
bool latching_macro_rate_limited(uint32_t last_action_time);
bool latching_macro_process_record(uint8_t row, uint8_t col, uint16_t keycode, uint8_t repeat_count, bool pressed);
bool latching_key_process_record_macro(uint8_t layer, uint8_t row, uint8_t col, uint16_t keycode, keyrecord_t *record, bool *out_result, bool (*find_macro_record_cb)(uint8_t, uint8_t, uint8_t, uint8_t *));
