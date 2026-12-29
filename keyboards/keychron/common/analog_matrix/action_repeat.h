/* Copyright 2026 @ Keychron (https://www.keychron.com)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "analog_matrix_type.h"

#define DKR_MIN_FREQ 5
#define DKR_MAX_FREQ 100

uint8_t repeat_max_freq(void);
bool repeat_rate_limited(uint32_t last_action_time);
void repeat_key_init(analog_key_t *key);
void repeat_key_remove(analog_key_t *key);
void repeat_clear(void);
bool repeat_list_is_full(void);
bool repeat_freq_is_valid(uint8_t freq);
bool repeat_get_key_state(analog_key_t *key);
void repeat_task(void);

bool dkr_action(analog_key_t *key);
bool dkr_lock_acquire(void);
void dkr_lock_release(void);

bool turbo_action(analog_key_t *key);
bool turbo_lock_acquire(void);
void turbo_lock_release(void);
