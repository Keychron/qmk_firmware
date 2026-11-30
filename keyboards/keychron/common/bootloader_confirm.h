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

#include "quantum.h"

/* Bootloader Trigger Type */
enum {
    BL_TRIGGER_ESC_TAB = 1,
    // Add more custom triggers if needed
};

#ifndef BL_TRIGGER_KEY
#    define BL_TRIGGER_KEY BL_TRIGGER_ESC_TAB
#    define BL_TRIGGER_ESC_KEYCODE (KC_ESC) // Default trigger keycode for ESC+TAB
#    define BL_TRIGGER_TAB_KEYCODE (KC_TAB)
#endif

typedef enum {
    BL_IDLE = 0,
    BL_WAITING,       // 等待用户按下 ESC+TAB
    BL_HOLDING,       // ESC+TAB 正在持续按下
    BL_AWAIT_CONFIRM, // 本地按键确认后，等待上位机确认
    BL_CONFIRMED,     // 已确认，可跳转
    BL_TIMEOUT,       // 超时
    BL_EXCEEDED       // 超过最大触发次数
} bl_state_t;

void bootloader_confirm_start(void);
void bootloader_confirm_scan(void);
void bootloader_confirm_event(bl_state_t state);
