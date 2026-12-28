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
#include "progmem.h"
#include "util.h"

/* WB20144P: 16 SEG columns × 9 GRID rows = 144 grayscale channels per chip */
#define WB20144P_SEG_NUM 16
#define WB20144P_GRID_NUM 9

#define WB20144P_FRAME_SIZE (WB20144P_SEG_NUM * WB20144P_GRID_NUM) /* = 144 */

#if defined(RGB_MATRIX_WB20144P)
#    define WB20144P_LED_COUNT RGB_MATRIX_LED_COUNT
#endif

#if !defined(WB20144P_DRIVER_COUNT)
#    error "WB20144P_DRIVER_COUNT must be defined"
#endif

#ifndef WB20144P_CURRENT_GAIN
#    define WB20144P_CURRENT_GAIN 0x30
#endif

#if WB20144P_CURRENT_GAIN > 0x3F
#error "WB20144P_CURRENT_GAIN should be <= 0x3F"
#endif

#ifndef WB20144P_CURRENT_GAIN_RED
#    define WB20144P_CURRENT_GAIN_RED WB20144P_CURRENT_GAIN
#endif
#ifndef WB20144P_CURRENT_GAIN_GREEN
#    define WB20144P_CURRENT_GAIN_GREEN WB20144P_CURRENT_GAIN
#endif
#ifndef WB20144P_CURRENT_GAIN_BLUE
#    define WB20144P_CURRENT_GAIN_BLUE WB20144P_CURRENT_GAIN
#endif

/* CPOL=0, CPHA=1 (Mode 1): clock idle low, data sampled on falling edge */
#ifndef WB20144P_SPI_MODE
#    define WB20144P_SPI_MODE 1
#endif

typedef struct {
    uint8_t driver; /* driver index (0 … WB20144P_DRIVER_COUNT-1) */
    uint8_t r;      /* GRID row wired to red   channel             */
    uint8_t g;      /* GRID row wired to green channel             */
    uint8_t b;      /* GRID row wired to blue  channel             */
} PACKED wb20144p_led_t;

extern const wb20144p_led_t PROGMEM g_wb20144p_leds[WB20144P_LED_COUNT];

void wb20144p_init_drivers(void);
void wb20144p_set_color(int index, uint8_t red, uint8_t green, uint8_t blue);
void wb20144p_set_color_all(uint8_t red, uint8_t green, uint8_t blue);
void wb20144p_flush(void);
void wb20144p_shutdown(void);
void wb20144p_exit_shutdown(void);
float wb20144p_get_total_duty_ratio(void);

#define GRID1_SEG1 0
#define GRID1_SEG2 1
#define GRID1_SEG3 2
#define GRID1_SEG4 3
#define GRID1_SEG5 4
#define GRID1_SEG6 5
#define GRID1_SEG7 6
#define GRID1_SEG8 7
#define GRID1_SEG9 8
#define GRID1_SEG10 9
#define GRID1_SEG11 10
#define GRID1_SEG12 11
#define GRID1_SEG13 12
#define GRID1_SEG14 13
#define GRID1_SEG15 14
#define GRID1_SEG16 15

#define GRID2_SEG1 (WB20144P_SEG_NUM * 1 + 0)
#define GRID2_SEG2 (WB20144P_SEG_NUM * 1 + 1)
#define GRID2_SEG3 (WB20144P_SEG_NUM * 1 + 2)
#define GRID2_SEG4 (WB20144P_SEG_NUM * 1 + 3)
#define GRID2_SEG5 (WB20144P_SEG_NUM * 1 + 4)
#define GRID2_SEG6 (WB20144P_SEG_NUM * 1 + 5)
#define GRID2_SEG7 (WB20144P_SEG_NUM * 1 + 6)
#define GRID2_SEG8 (WB20144P_SEG_NUM * 1 + 7)
#define GRID2_SEG9 (WB20144P_SEG_NUM * 1 + 8)
#define GRID2_SEG10 (WB20144P_SEG_NUM * 1 + 9)
#define GRID2_SEG11 (WB20144P_SEG_NUM * 1 + 10)
#define GRID2_SEG12 (WB20144P_SEG_NUM * 1 + 11)
#define GRID2_SEG13 (WB20144P_SEG_NUM * 1 + 12)
#define GRID2_SEG14 (WB20144P_SEG_NUM * 1 + 13)
#define GRID2_SEG15 (WB20144P_SEG_NUM * 1 + 14)
#define GRID2_SEG16 (WB20144P_SEG_NUM * 1 + 15)

#define GRID3_SEG1 (WB20144P_SEG_NUM * 2 + 0)
#define GRID3_SEG2 (WB20144P_SEG_NUM * 2 + 1)
#define GRID3_SEG3 (WB20144P_SEG_NUM * 2 + 2)
#define GRID3_SEG4 (WB20144P_SEG_NUM * 2 + 3)
#define GRID3_SEG5 (WB20144P_SEG_NUM * 2 + 4)
#define GRID3_SEG6 (WB20144P_SEG_NUM * 2 + 5)
#define GRID3_SEG7 (WB20144P_SEG_NUM * 2 + 6)
#define GRID3_SEG8 (WB20144P_SEG_NUM * 2 + 7)
#define GRID3_SEG9 (WB20144P_SEG_NUM * 2 + 8)
#define GRID3_SEG10 (WB20144P_SEG_NUM * 2 + 9)
#define GRID3_SEG11 (WB20144P_SEG_NUM * 2 + 10)
#define GRID3_SEG12 (WB20144P_SEG_NUM * 2 + 11)
#define GRID3_SEG13 (WB20144P_SEG_NUM * 2 + 12)
#define GRID3_SEG14 (WB20144P_SEG_NUM * 2 + 13)
#define GRID3_SEG15 (WB20144P_SEG_NUM * 2 + 14)
#define GRID3_SEG16 (WB20144P_SEG_NUM * 2 + 15)

#define GRID4_SEG1 (WB20144P_SEG_NUM * 3 + 0)
#define GRID4_SEG2 (WB20144P_SEG_NUM * 3 + 1)
#define GRID4_SEG3 (WB20144P_SEG_NUM * 3 + 2)
#define GRID4_SEG4 (WB20144P_SEG_NUM * 3 + 3)
#define GRID4_SEG5 (WB20144P_SEG_NUM * 3 + 4)
#define GRID4_SEG6 (WB20144P_SEG_NUM * 3 + 5)
#define GRID4_SEG7 (WB20144P_SEG_NUM * 3 + 6)
#define GRID4_SEG8 (WB20144P_SEG_NUM * 3 + 7)
#define GRID4_SEG9 (WB20144P_SEG_NUM * 3 + 8)
#define GRID4_SEG10 (WB20144P_SEG_NUM * 3 + 9)
#define GRID4_SEG11 (WB20144P_SEG_NUM * 3 + 10)
#define GRID4_SEG12 (WB20144P_SEG_NUM * 3 + 11)
#define GRID4_SEG13 (WB20144P_SEG_NUM * 3 + 12)
#define GRID4_SEG14 (WB20144P_SEG_NUM * 3 + 13)
#define GRID4_SEG15 (WB20144P_SEG_NUM * 3 + 14)
#define GRID4_SEG16 (WB20144P_SEG_NUM * 3 + 15)

#define GRID5_SEG1 (WB20144P_SEG_NUM * 4 + 0)
#define GRID5_SEG2 (WB20144P_SEG_NUM * 4 + 1)
#define GRID5_SEG3 (WB20144P_SEG_NUM * 4 + 2)
#define GRID5_SEG4 (WB20144P_SEG_NUM * 4 + 3)
#define GRID5_SEG5 (WB20144P_SEG_NUM * 4 + 4)
#define GRID5_SEG6 (WB20144P_SEG_NUM * 4 + 5)
#define GRID5_SEG7 (WB20144P_SEG_NUM * 4 + 6)
#define GRID5_SEG8 (WB20144P_SEG_NUM * 4 + 7)
#define GRID5_SEG9 (WB20144P_SEG_NUM * 4 + 8)
#define GRID5_SEG10 (WB20144P_SEG_NUM * 4 + 9)
#define GRID5_SEG11 (WB20144P_SEG_NUM * 4 + 10)
#define GRID5_SEG12 (WB20144P_SEG_NUM * 4 + 11)
#define GRID5_SEG13 (WB20144P_SEG_NUM * 4 + 12)
#define GRID5_SEG14 (WB20144P_SEG_NUM * 4 + 13)
#define GRID5_SEG15 (WB20144P_SEG_NUM * 4 + 14)
#define GRID5_SEG16 (WB20144P_SEG_NUM * 4 + 15)

#define GRID6_SEG1 (WB20144P_SEG_NUM * 5 + 0)
#define GRID6_SEG2 (WB20144P_SEG_NUM * 5 + 1)
#define GRID6_SEG3 (WB20144P_SEG_NUM * 5 + 2)
#define GRID6_SEG4 (WB20144P_SEG_NUM * 5 + 3)
#define GRID6_SEG5 (WB20144P_SEG_NUM * 5 + 4)
#define GRID6_SEG6 (WB20144P_SEG_NUM * 5 + 5)
#define GRID6_SEG7 (WB20144P_SEG_NUM * 5 + 6)
#define GRID6_SEG8 (WB20144P_SEG_NUM * 5 + 7)
#define GRID6_SEG9 (WB20144P_SEG_NUM * 5 + 8)
#define GRID6_SEG10 (WB20144P_SEG_NUM * 5 + 9)
#define GRID6_SEG11 (WB20144P_SEG_NUM * 5 + 10)
#define GRID6_SEG12 (WB20144P_SEG_NUM * 5 + 11)
#define GRID6_SEG13 (WB20144P_SEG_NUM * 5 + 12)
#define GRID6_SEG14 (WB20144P_SEG_NUM * 5 + 13)
#define GRID6_SEG15 (WB20144P_SEG_NUM * 5 + 14)
#define GRID6_SEG16 (WB20144P_SEG_NUM * 5 + 15)

#define GRID7_SEG1 (WB20144P_SEG_NUM * 6 + 0)
#define GRID7_SEG2 (WB20144P_SEG_NUM * 6 + 1)
#define GRID7_SEG3 (WB20144P_SEG_NUM * 6 + 2)
#define GRID7_SEG4 (WB20144P_SEG_NUM * 6 + 3)
#define GRID7_SEG5 (WB20144P_SEG_NUM * 6 + 4)
#define GRID7_SEG6 (WB20144P_SEG_NUM * 6 + 5)
#define GRID7_SEG7 (WB20144P_SEG_NUM * 6 + 6)
#define GRID7_SEG8 (WB20144P_SEG_NUM * 6 + 7)
#define GRID7_SEG9 (WB20144P_SEG_NUM * 6 + 8)
#define GRID7_SEG10 (WB20144P_SEG_NUM * 6 + 9)
#define GRID7_SEG11 (WB20144P_SEG_NUM * 6 + 10)
#define GRID7_SEG12 (WB20144P_SEG_NUM * 6 + 11)
#define GRID7_SEG13 (WB20144P_SEG_NUM * 6 + 12)
#define GRID7_SEG14 (WB20144P_SEG_NUM * 6 + 13)
#define GRID7_SEG15 (WB20144P_SEG_NUM * 6 + 14)
#define GRID7_SEG16 (WB20144P_SEG_NUM * 6 + 15)

#define GRID8_SEG1 (WB20144P_SEG_NUM * 7 + 0)
#define GRID8_SEG2 (WB20144P_SEG_NUM * 7 + 1)
#define GRID8_SEG3 (WB20144P_SEG_NUM * 7 + 2)
#define GRID8_SEG4 (WB20144P_SEG_NUM * 7 + 3)
#define GRID8_SEG5 (WB20144P_SEG_NUM * 7 + 4)
#define GRID8_SEG6 (WB20144P_SEG_NUM * 7 + 5)
#define GRID8_SEG7 (WB20144P_SEG_NUM * 7 + 6)
#define GRID8_SEG8 (WB20144P_SEG_NUM * 7 + 7)
#define GRID8_SEG9 (WB20144P_SEG_NUM * 7 + 8)
#define GRID8_SEG10 (WB20144P_SEG_NUM * 7 + 9)
#define GRID8_SEG11 (WB20144P_SEG_NUM * 7 + 10)
#define GRID8_SEG12 (WB20144P_SEG_NUM * 7 + 11)
#define GRID8_SEG13 (WB20144P_SEG_NUM * 7 + 12)
#define GRID8_SEG14 (WB20144P_SEG_NUM * 7 + 13)
#define GRID8_SEG15 (WB20144P_SEG_NUM * 7 + 14)
#define GRID8_SEG16 (WB20144P_SEG_NUM * 7 + 15)

#define GRID9_SEG1 (WB20144P_SEG_NUM * 8 + 0)
#define GRID9_SEG2 (WB20144P_SEG_NUM * 8 + 1)
#define GRID9_SEG3 (WB20144P_SEG_NUM * 8 + 2)
#define GRID9_SEG4 (WB20144P_SEG_NUM * 8 + 3)
#define GRID9_SEG5 (WB20144P_SEG_NUM * 8 + 4)
#define GRID9_SEG6 (WB20144P_SEG_NUM * 8 + 5)
#define GRID9_SEG7 (WB20144P_SEG_NUM * 8 + 6)
#define GRID9_SEG8 (WB20144P_SEG_NUM * 8 + 7)
#define GRID9_SEG9 (WB20144P_SEG_NUM * 8 + 8)
#define GRID9_SEG10 (WB20144P_SEG_NUM * 8 + 9)
#define GRID9_SEG11 (WB20144P_SEG_NUM * 8 + 10)
#define GRID9_SEG12 (WB20144P_SEG_NUM * 8 + 11)
#define GRID9_SEG13 (WB20144P_SEG_NUM * 8 + 12)
#define GRID9_SEG14 (WB20144P_SEG_NUM * 8 + 13)
#define GRID9_SEG15 (WB20144P_SEG_NUM * 8 + 14)
#define GRID9_SEG16 (WB20144P_SEG_NUM * 8 + 15)
