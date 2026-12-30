/* Copyright 2024 ~ 2026 @ Keychron (https://www.keychron.com)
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

/* VIA Firmware Version */
#define VIA_FIRMWARE_VERSION 0x01

#ifdef RGB_MATRIX_ENABLE
/* RGB Matrix driver configuration */
#    define SNLED27351_SELECT_PINS \
        { C13, C14 }

/* RGB Matrix Current Configuration */
#    define SNLED27351_CURRENT_TUNE \
        { 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27 }

/* RGB Matrix Configuration */
#    define RGB_MATRIX_LED_COUNT 108

/* Indications */
#    define NUM_LOCK_INDEX 37
#    define LOW_BAT_IND_INDEX \
        { 98 }

#endif
