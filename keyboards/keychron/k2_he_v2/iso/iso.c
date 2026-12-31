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

#include "quantum.h"

// clang-format off
const matrix_row_t analog_matrix_mask[] = {
    0b1111111111111111,
    0b0111111111111111,
    0b0111111111111111,
    0b0101111111111111,
    0b0111111111111111,
    0b0111111001000111,
};

#ifdef RGB_MATRIX_ENABLE
const wb20144p_led_t PROGMEM g_wb20144p_leds[RGB_MATRIX_LED_COUNT] = {
/* Refer to WB20144P manual for these locations
 *   driver
 *   |  R location
 *   |  |              G location
 *   |  |              |              B location
 *   |  |              |              |*/
    {0, GRID7_SEG15,   GRID9_SEG15,   GRID8_SEG15},
    {0, GRID7_SEG14,   GRID9_SEG14,   GRID8_SEG14},
    {0, GRID7_SEG13,   GRID9_SEG13,   GRID8_SEG13},
    {0, GRID7_SEG12,   GRID9_SEG12,   GRID8_SEG12},
    {0, GRID7_SEG11,   GRID9_SEG11,   GRID8_SEG11},
    {0, GRID7_SEG10,   GRID9_SEG10,   GRID8_SEG10},
    {0, GRID7_SEG9,    GRID9_SEG9,    GRID8_SEG9},
    {0, GRID7_SEG8,    GRID9_SEG8,    GRID8_SEG8},
    {0, GRID7_SEG7,    GRID9_SEG7,    GRID8_SEG7},
    {0, GRID7_SEG6,    GRID9_SEG6,    GRID8_SEG6},
    {0, GRID7_SEG5,    GRID9_SEG5,    GRID8_SEG5},
    {0, GRID7_SEG4,    GRID9_SEG4,    GRID8_SEG4},
    {0, GRID7_SEG3,    GRID9_SEG3,    GRID8_SEG3},
    {0, GRID7_SEG2,    GRID9_SEG2,    GRID8_SEG2},
    {0, GRID7_SEG1,    GRID9_SEG1,    GRID8_SEG1},
    {1, GRID1_SEG1,    GRID3_SEG1,    GRID2_SEG1},

    {0, GRID1_SEG15,   GRID3_SEG15,   GRID2_SEG15},
    {0, GRID1_SEG14,   GRID3_SEG14,   GRID2_SEG14},
    {0, GRID1_SEG13,   GRID3_SEG13,   GRID2_SEG13},
    {0, GRID1_SEG12,   GRID3_SEG12,   GRID2_SEG12},
    {0, GRID1_SEG11,   GRID3_SEG11,   GRID2_SEG11},
    {0, GRID1_SEG10,   GRID3_SEG10,   GRID2_SEG10},
    {0, GRID1_SEG9,    GRID3_SEG9,    GRID2_SEG9},
    {0, GRID1_SEG8,    GRID3_SEG8,    GRID2_SEG8},
    {0, GRID1_SEG7,    GRID3_SEG7,    GRID2_SEG7},
    {0, GRID1_SEG6,    GRID3_SEG6,    GRID2_SEG6},
    {0, GRID1_SEG5,    GRID3_SEG5,    GRID2_SEG5},
    {0, GRID1_SEG4,    GRID3_SEG4,    GRID2_SEG4},
    {0, GRID1_SEG3,    GRID3_SEG3,    GRID2_SEG3},
    {0, GRID1_SEG2,    GRID3_SEG2,    GRID2_SEG2},
    {0, GRID1_SEG1,    GRID3_SEG1,    GRID2_SEG1},

    {0, GRID4_SEG15,   GRID6_SEG15,   GRID5_SEG15},
    {0, GRID4_SEG14,   GRID6_SEG14,   GRID5_SEG14},
    {0, GRID4_SEG13,   GRID6_SEG13,   GRID5_SEG13},
    {0, GRID4_SEG12,   GRID6_SEG12,   GRID5_SEG12},
    {0, GRID4_SEG11,   GRID6_SEG11,   GRID5_SEG11},
    {0, GRID4_SEG10,   GRID6_SEG10,   GRID5_SEG10},
    {0, GRID4_SEG9,    GRID6_SEG9,    GRID5_SEG9},
    {0, GRID4_SEG8,    GRID6_SEG8,    GRID5_SEG8},
    {0, GRID4_SEG7,    GRID6_SEG7,    GRID5_SEG7},
    {0, GRID4_SEG6,    GRID6_SEG6,    GRID5_SEG6},
    {0, GRID4_SEG5,    GRID6_SEG5,    GRID5_SEG5},
    {0, GRID4_SEG4,    GRID6_SEG4,    GRID5_SEG4},
    {0, GRID4_SEG3,    GRID6_SEG3,    GRID5_SEG3},
    {0, GRID4_SEG2,    GRID6_SEG2,    GRID5_SEG2},
    {0, GRID4_SEG1,    GRID6_SEG1,    GRID5_SEG1},

    {1, GRID1_SEG15,   GRID3_SEG15,   GRID2_SEG15},
    {1, GRID1_SEG14,   GRID3_SEG14,   GRID2_SEG14},
    {1, GRID1_SEG13,   GRID3_SEG13,   GRID2_SEG13},
    {1, GRID1_SEG12,   GRID3_SEG12,   GRID2_SEG12},
    {1, GRID1_SEG11,   GRID3_SEG11,   GRID2_SEG11},
    {1, GRID1_SEG10,   GRID3_SEG10,   GRID2_SEG10},
    {1, GRID1_SEG9,    GRID3_SEG9,    GRID2_SEG9},
    {1, GRID1_SEG8,    GRID3_SEG8,    GRID2_SEG8},
    {1, GRID1_SEG7,    GRID3_SEG7,    GRID2_SEG7},
    {1, GRID1_SEG6,    GRID3_SEG6,    GRID2_SEG6},
    {1, GRID1_SEG5,    GRID3_SEG5,    GRID2_SEG5},
    {1, GRID1_SEG4,    GRID3_SEG4,    GRID2_SEG4},
    {1, GRID1_SEG3,    GRID3_SEG3,    GRID2_SEG3},
    {1, GRID1_SEG2,    GRID3_SEG2,    GRID2_SEG2},

    {1, GRID7_SEG15,   GRID9_SEG15,   GRID8_SEG15},
    {1, GRID7_SEG14,   GRID9_SEG14,   GRID8_SEG14},
    {1, GRID7_SEG13,   GRID9_SEG13,   GRID8_SEG13},
    {1, GRID7_SEG12,   GRID9_SEG12,   GRID8_SEG12},
    {1, GRID7_SEG11,   GRID9_SEG11,   GRID8_SEG11},
    {1, GRID7_SEG10,   GRID9_SEG10,   GRID8_SEG10},
    {1, GRID7_SEG9,    GRID9_SEG9,    GRID8_SEG9},
    {1, GRID7_SEG8,    GRID9_SEG8,    GRID8_SEG8},
    {1, GRID7_SEG7,    GRID9_SEG7,    GRID8_SEG7},
    {1, GRID7_SEG6,    GRID9_SEG6,    GRID8_SEG6},
    {1, GRID7_SEG5,    GRID9_SEG5,    GRID8_SEG5},
    {1, GRID7_SEG4,    GRID9_SEG4,    GRID8_SEG4},
    {1, GRID7_SEG3,    GRID9_SEG3,    GRID8_SEG3},
    {1, GRID7_SEG2,    GRID9_SEG2,    GRID8_SEG2},
    {1, GRID7_SEG1,    GRID9_SEG1,    GRID8_SEG1},

    {1, GRID4_SEG15,   GRID6_SEG15,   GRID5_SEG15},
    {1, GRID4_SEG14,   GRID6_SEG14,   GRID5_SEG14},
    {1, GRID4_SEG13,   GRID6_SEG13,   GRID5_SEG13},
    {1, GRID4_SEG9,    GRID6_SEG9,    GRID5_SEG9},
    {1, GRID4_SEG6,    GRID6_SEG6,    GRID5_SEG6},
    {1, GRID4_SEG5,    GRID6_SEG5,    GRID5_SEG5},
    {1, GRID4_SEG4,    GRID6_SEG4,    GRID5_SEG4},
    {1, GRID4_SEG3,    GRID6_SEG3,    GRID5_SEG3},
    {1, GRID4_SEG2,    GRID6_SEG2,    GRID5_SEG2},
    {1, GRID4_SEG1,    GRID6_SEG1,    GRID5_SEG1},
};

#define __ NO_LED

led_config_t g_led_config = {
    {
        // Key Matrix to LED Index
        {  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15 },
        { 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, __ },
        { 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, __ },
        { 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, __, 59, __ },
        { 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, __ },
        { 75, 76, 77, __, __, __, 78, __, __, 79, 80, 81, 82, 83, 84, __ },
    },
    {
        // LED Index to Physical Position
        {0, 0}, {15, 0}, {30, 0}, {45, 0}, {60, 0}, {75, 0}, { 90, 0}, {104, 0}, {119, 0}, {134, 0}, {149, 0}, {164, 0}, {179, 0}, {194, 0}, {209, 0}, {224, 0},
        {0,13}, {15,13}, {30,13}, {45,13}, {60,13}, {75,13}, { 90,13}, {104,13}, {119,13}, {134,13}, {149,13}, {164,13}, {179,13},           {202,13}, {224,13},
        {4,26}, {22,26}, {37,26}, {52,26}, {67,26}, {82,26}, { 97,26}, {112,26}, {127,26}, {142,26}, {157,26}, {172,26}, {183,26},           {205,32}, {224,26},
        {6,38}, {26,38}, {41,38}, {56,38}, {71,38}, {86,38}, {101,38}, {116,38}, {131,38}, {146,38}, {161,38}, {175,38}, {190,38},                     {224,38},
        {1,51}, {14,51}, {26,51}, {34,51}, {49,51}, {63,51}, { 78,51}, { 93,51}, {108,51}, {123,51}, {138,51}, {153,51}, {172,51},           {209,51}, {224,51},
        {2,64}, {21,64}, {39,64},                            { 95,64},                     {150,64}, {165,64}, {179,64}, {194,64},           {209,64}, {224,64}
    },
    {
        // RGB LED Index to Flag
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,    1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,    1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,       1,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,    1, 1,
        1, 1, 1,          1,       1, 1, 1, 1,    1, 1
    }
};

// Default Color of Per Key RGB
#define DC_RED {HSV_RED}
#define DC_BLU {HSV_BLUE}
#define DC_YLW {HSV_YELLOW}

HSV default_per_key_led[RGB_MATRIX_LED_COUNT] = {
    DC_RED, DC_YLW, DC_YLW, DC_YLW, DC_YLW, DC_YLW, DC_YLW, DC_YLW, DC_YLW, DC_YLW, DC_YLW, DC_YLW, DC_YLW, DC_YLW, DC_YLW, DC_YLW,
    DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU,         DC_YLW, DC_YLW,
    DC_YLW, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU,         DC_RED, DC_YLW,
    DC_YLW, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU,                 DC_YLW,
    DC_YLW, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_BLU, DC_YLW,         DC_YLW, DC_YLW,
    DC_YLW, DC_YLW, DC_YLW,                         DC_BLU,                 DC_YLW, DC_YLW, DC_YLW, DC_YLW,         DC_YLW, DC_YLW
};

// Default Mixed RGB Region
uint8_t default_region[RGB_MATRIX_LED_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,    0, 0,
    0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,    0, 0,
    0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,       0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,    0, 0,
    0, 0, 0,          0,       0, 0, 0, 0,    0, 0
};
#endif
