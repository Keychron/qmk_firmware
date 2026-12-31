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

/* Analog switch parameters */
#define DEFAULT_ZERO_TRAVEL_VALUE 2600
#define DEFAULT_FULL_RANGE 800

#define BOTTOM_DEAD_ZONE (FULL_TRAVEL_UNIT - 1)
#define ZERO_TRAVEL_DEAD_ZONE 10
#define FULL_TRAVEL_UNIT 35
#define DEFAULT_ACTUATION_POINT 17

#define REF_ZERO_TRAVEL 3568
#define REF_FULL_TRAVEL 2248

#define CONST_A1 -100.858756357742
#define CONST_B1 0.156804302765504
#define CONST_C1 -8.75466984265574E-05
#define CONST_D1 2.16278826610349E-08
#define CONST_E1 -2.01417275868592E-12

#define TRAVEL_POLYNOMIAL(x) (CONST_A1 + CONST_B1 * x + CONST_C1 * x * x + CONST_D1 * x * x * x + CONST_E1 * x * x * x * x)

/* VIA version */
#define VIA_FIRMWARE_VERSION 0x00000001
/* Keycode version */
#define KEYCHRON_KEYCODE_VERSION 2

#ifdef RGB_MATRIX_ENABLE
/* RGB matrix driver configuration */
#    define WB20144P_DRIVER_COUNT 2
#    define RGB_MATRIX_LED_COUNT 85

/* WB20144P has no hardware CS; B3 is used as a dummy GPIO held low during SPI */
#    define WB20144P_CS_PIN B3
#    define WB20144P_SHUTDOWN_PIN B5
#    define WB20144P_SHUTDOWN_PIN_ON_STATE 1
#    define WB20144P_SPI_DIVISOR 16
#    define SPI_DRIVER SPID1

/* Current gain for WB20144P LED driver */
#    define WB20144P_CURRENT_GAIN 0x0D

/* Caps lock indicating led */
#    define CAPS_LOCK_INDEX 46
#    define LOW_BAT_IND_INDEX \
        { 78 }
#    define PROFILE_LED_MATRIX_LIST \
        { 62, 63, 64 }

#endif
