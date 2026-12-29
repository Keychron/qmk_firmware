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

void macro_repeat_init(void);
void macro_repeat_config_reset(void);
void macro_repeat_task(void);
void macro_repeat_stop(void);
void macro_repeat_raw_hid_rx(uint8_t *data, uint8_t length);
bool macro_repeat_rate_limited(uint32_t last_action_time);
bool macro_repeat_process_record(uint16_t keycode, keyrecord_t *record);