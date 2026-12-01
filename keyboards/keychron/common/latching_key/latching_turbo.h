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

/* Turbo slots available for runtime turbo keys */
#ifndef TURBO_KEY_MAX
#    define TURBO_KEY_MAX 8
#endif

/* Turbo key CPS (counts per second) range */
#define TURBO_CPS_MIN 1
#define TURBO_CPS_MAX 100

void     latching_turbo_init(void);
void     latching_turbo_task(void);
void     latching_turbo_start(uint8_t row, uint8_t col, uint16_t keycode, uint16_t period_ms);
void     latching_turbo_stop(uint8_t row, uint8_t col);
void     latching_turbo_clear(void);
uint16_t latching_turbo_cps_to_tap_period_ms(uint8_t cps);
bool     latching_turbo_rate_limited(uint32_t last_action_time);
bool     latching_key_process_record_turbo(uint8_t layer, uint8_t row, uint8_t col, uint16_t keycode, keyrecord_t *record, bool *out_result, bool (*find_turbo_record_cb)(uint8_t, uint8_t, uint8_t, uint16_t *));
