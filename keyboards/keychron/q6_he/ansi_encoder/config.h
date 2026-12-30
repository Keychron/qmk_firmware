/* Copyright 2025 @ Keychron (https://www.keychron.com)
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

#define KEYCHRON_KEYCODE_VERSION 2
#define VIA_FIRMWARE_VERSION 0x01

#define ENCODER_MATRIX_ROW 0
#define ENCODER_MATROX_COL 13

#ifdef RGB_MATRIX_ENABLE
/* LED Current Configuration */
#    define SNLED27351_CURRENT_TUNE \
        { 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28 }

/* RGB Matrix Configuration */
#    define RGB_MATRIX_LED_COUNT 108

/* Indications */
#    define NUM_LOCK_INDEX 37
#    define CAPS_LOCK_INDEX 62

#    define PROFILE_LED_MATRIX_LIST \
        { 79, 80, 81 }

#endif

