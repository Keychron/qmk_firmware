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

#define PROTOCOL_VERSION 0x04
#define MISC_PROTOCOL_VERSION 0x0003
#define QMK_COMMAND_SET COMMAND_SET_QMK

enum {
    KC_SUCCESS = 0,
    KC_FAIL,
};

enum {
    KC_GET_PROTOCOL_VERSION = 0xA0,
    KC_GET_FIRMWARE_VERSION = 0xA1,
    KC_GET_SUPPORT_FEATURE  = 0xA2,
    KC_GET_DEFAULT_LAYER    = 0xA3,
    KC_MISC_CMD_GROUP       = 0xA7,
    KC_KEYCHRON_RGB         = 0xA8,
    KC_ANALOG_MATRIX        = 0xA9,
    KC_WIRELESS_DFU         = 0xAA,
    KC_FACTORY_TEST         = 0xAB,
};

enum {
    COMMAND_SET_TELINK = 0x01,
    COMMAND_SET_QMK    = 0x02,
    COMMAND_SET_ZMK    = 0x03,
    COMMAND_SET_HPM    = 0x04,
};

#define _BITMASK(x) (1 << (x))

/* Hardware capability
 * OS toggle switch and encoder are not listed here
 * because they are no configurable features.
 */

enum {
    CAP_IDX_BLUETOOTH     = 0,
    CAP_IDX_P24G          = 1,
    CAP_IDX_HSUSB_8K      = 2,
    CAP_IDX_ANALOG_MATRIX = 3,
    CAP_IDX_NKRO          = 4,
    CAP_IDX_LED_MATRIX    = 5,
    CAP_IDX_RGB_MATRIX    = 6,
    CAP_IDX_LCD_DISPLAY   = 7,
    CAP_IDX_3_POS_SWITCH  = 8,
    CAP_IDX_MAX,
};

enum {
    CAP_BLUETOOTH     = _BITMASK(CAP_IDX_BLUETOOTH),
    CAP_P24G          = _BITMASK(CAP_IDX_P24G),
    CAP_HSUSB_8K      = _BITMASK(CAP_IDX_HSUSB_8K),
    CAP_ANALOG_MATRIX = _BITMASK(CAP_IDX_ANALOG_MATRIX),
    CAP_NKRO          = _BITMASK(CAP_IDX_NKRO),
    CAP_LED_MATRIX    = _BITMASK(CAP_IDX_LED_MATRIX),
    CAP_RGB_MATRIX    = _BITMASK(CAP_IDX_RGB_MATRIX),
    CAP_LCD_DISPLAY   = _BITMASK(CAP_IDX_LCD_DISPLAY),
    CAP_3_POS_SWITCH  = _BITMASK(CAP_IDX_3_POS_SWITCH),
};

/* Supported features */
enum {
    FEATURE_IDX_DEFAULT_LAYER           = 0,
    FEATURE_IDX_VIA                     = 1,
    FEATURE_IDX_KEYCHRON_RGB            = 2,
    FEATURE_IDX_FACTORY_TEST            = 3,
    FEATURE_IDX_DFU_INFO                = 4,
    FEATURE_IDX_LANGUAGE                = 5,
    FEATURE_IDX_DYNAMIC_DEBOUNCE        = 6,
    FEATURE_IDX_SNAP_CLICK              = 7,
    FEATURE_IDX_WIRELESS_LPM            = 8,
    FEATURE_IDX_REPORT_RATE             = 9,
    FEATURE_IDX_3_POS_SWITCH            = 10,
    FEATURE_IDX_REMOTE_FACTORY_RESET    = 11,
    FEATURE_IDX_SETTINGS_CHANGED_NOTIFY = 12,
    FEATURE_IDX_NKRO                    = 13,
    FEATURE_IDX_KEYMAP_RESET            = 14,
    FEATURE_IDX_QUICK_START_KEYCODE     = 15,
    FEATURE_IDX_BOOTLOADER_TRIGGER      = 16,
    FEATURE_IDX_PERFORMANCE_MODE        = 17,
    FEATURE_IDX_LATCHING_KEY            = 18,
    FEATURE_IDX_SYSTEM_INDICATOR        = 19,
    FEATURE_IDX_MACRO_REPEAT            = 20,
    FEATURE_IDX_MAX,
};

enum {
    FEATURE_DEFAULT_LAYER           = _BITMASK(FEATURE_IDX_DEFAULT_LAYER),
    FEATURE_VIA                     = _BITMASK(FEATURE_IDX_VIA),
    FEATURE_KEYCHRON_RGB            = _BITMASK(FEATURE_IDX_KEYCHRON_RGB),
    FEATURE_FACTORY_TEST            = _BITMASK(FEATURE_IDX_FACTORY_TEST),
    FEATURE_DFU_INFO                = _BITMASK(FEATURE_IDX_DFU_INFO),
    FEATURE_LANGUAGE                = _BITMASK(FEATURE_IDX_LANGUAGE),
    FEATURE_DYNAMIC_DEBOUNCE        = _BITMASK(FEATURE_IDX_DYNAMIC_DEBOUNCE),
    FEATURE_SNAP_CLICK              = _BITMASK(FEATURE_IDX_SNAP_CLICK),
    FEATURE_WIRELESS_LPM            = _BITMASK(FEATURE_IDX_WIRELESS_LPM),
    FEATURE_REPORT_RATE             = _BITMASK(FEATURE_IDX_REPORT_RATE),
    FEATURE_3_POS_SWITCH            = _BITMASK(FEATURE_IDX_3_POS_SWITCH),
    FEATURE_REMOTE_FACTORY_RESET    = _BITMASK(FEATURE_IDX_REMOTE_FACTORY_RESET),
    FEATURE_SETTINGS_CHANGED_NOTIFY = _BITMASK(FEATURE_IDX_SETTINGS_CHANGED_NOTIFY),
    FEATURE_NKRO                    = _BITMASK(FEATURE_IDX_NKRO),
    FEATURE_KEYMAP_RESET            = _BITMASK(FEATURE_IDX_KEYMAP_RESET),
    FEATURE_QUICK_START_KEYCODE     = _BITMASK(FEATURE_IDX_QUICK_START_KEYCODE),
    FEATURE_BOOTLOADER_TRIGGER      = _BITMASK(FEATURE_IDX_BOOTLOADER_TRIGGER),
    FEATURE_PERFORMANCE_MODE        = _BITMASK(FEATURE_IDX_PERFORMANCE_MODE),
    FEATURE_LATCHING_KEY            = _BITMASK(FEATURE_IDX_LATCHING_KEY),
    FEATURE_SYSTEM_INDICATOR        = _BITMASK(FEATURE_IDX_SYSTEM_INDICATOR),
    FEATURE_MACRO_REPEAT            = _BITMASK(FEATURE_IDX_MACRO_REPEAT),
};

enum {
    MISC_GET_PROTOCOL_VER = 0x01, // 0x01
    DFU_INFO_GET,                 // 0x02
    LANGUAGE_GET,                 // 0x03
    LANGUAGE_SET,                 // 0x04
    DEBOUNCE_GET,                 // 0x05
    DEBOUNCE_SET,                 // 0x06
    SNAP_CLICK_GET_INFO,          // 0x07
    SNAP_CLICK_GET,               // 0x08
    SNAP_CLICK_SET,               // 0x09
    SNAP_CLICK_SAVE,              // 0x0A
    WIRELESS_LPM_GET,             // 0x0B
    WIRELESS_LPM_SET,             // 0x0C
    REPORT_RATE_GET,              // 0x0D
    REPORT_RATE_SET,              // 0x0E
    DIP_SWITCH_GET,               // 0x0F
    DIP_SWITCH_SET,               // 0x10
    FACTORY_RESET,                // 0x11
    NKRO_GET,                     // 0x12
    NKRO_SET,                     // 0x13
    KEYMAP_RESET,                 // 0x14
    BOOTLOADER_JUMP,              // 0x15
    LATCH_CFG_GET_COUNT,          // 0x16
    LATCH_CFG_GET,                // 0x17
    LATCH_CFG_SET,                // 0x18
    SYSTEM_INDICATOR_GET,         // 0x19
    SYSTEM_INDICATOR_SET,         // 0x1A
    MACRO_REPEAT_GET,             // 0x1B
    MACRO_REPEAT_SET,             // 0x1C
};

void kc_raw_hid_send(uint8_t src, uint8_t *data, uint8_t len);
