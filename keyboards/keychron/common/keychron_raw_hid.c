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

#include QMK_KEYBOARD_H
#include "keychron_common.h"
#include "keychron_raw_hid.h"
#include "raw_hid.h"
#include "version.h"
#include "language.h"
#ifdef FACTORY_TEST_ENABLE
#    include "factory_test.h"
#endif
#ifdef ANANLOG_MATRIX
#    include "analog_matrix.h"
#endif
#ifdef DYNAMIC_DEBOUNCE_ENABLE
#    include "keychron_debounce.h"
#endif
#ifdef SNAP_CLICK_ENABLE
#    include "snap_click.h"
#endif
#if defined(LK_WIRELESS_ENABLE) || defined(KC_BLUETOOTH_ENABLE)
#    include "wireless.h"
#    if defined(LK_WIRELESS_ENABLE)
#        include "lkbt51.h"
#    else
#        include "ckbt51.h"
#    endif
#endif
#ifdef LATCHING_KEY_ENABLE
#    include "latching_key.h"
#endif
#ifdef MACRO_REPEAT_ENABLE
#    include "macro_repeat.h"
#endif
#ifdef SYSTEM_INDICATOR_CONTROL_ENABLE
#    include "system_indicator.h"
#endif
#if defined(VIA_ENABLE)
#    include "via.h"
#endif

#ifdef RAW_ENABLE
extern void dfu_info_rx(uint8_t *data, uint8_t length);
extern void nkro_rx(uint8_t *data, uint8_t length);

void get_support_feature(uint8_t *data) {
    uint8_t  i    = 0;
    uint16_t caps = 0
#    if defined(KC_BLUETOOTH_ENABLE)
                    | CAP_BLUETOOTH
#    endif
#    if defined(LK_WIRELESS_ENABLE)
                    | CAP_BLUETOOTH | CAP_P24G
#    endif
#    if defined(HSUSB_8K_ENABLE)
                    | CAP_HSUSB_8K
#    endif
#    if defined(ANANLOG_MATRIX)
                    | CAP_ANALOG_MATRIX
#    endif
#    if defined(NKRO_ENABLE)
                    | CAP_NKRO
#    endif
#    if defined(LED_MATRIX_ENABLE)
                    | CAP_LED_MATRIX
#    endif
#    if defined(RGB_MATRIX_ENABLE)
                    | CAP_RGB_MATRIX
#    endif
#    if defined(LCD_ENABLE)
                    | CAP_LCD_DISPLAY
#    endif
#    if defined(BOOTLOADER_ENABLE)
                    | CAP_BOOTLOADER
#    endif
#    if defined(THREE_POS_SWITCH_ENABLE)
                    | CAP_3_POS_SWITCH
#    endif
        ;

    uint32_t features = FEATURE_DEFAULT_LAYER | FEATURE_DFU_INFO | FEATURE_LANGUAGE
#    if defined(VIA_ENABLE)
                        | FEATURE_VIA
#    endif
#    if defined(KEYCHRON_RGB_ENABLE)
                        | FEATURE_KEYCHRON_RGB
#    endif
#    if defined(FACTORY_TEST_ENABLE)
                        | FEATURE_FACTORY_TEST
#    endif
#    if defined(DYNAMIC_DEBOUNCE_ENABLE)
                        | FEATURE_DYNAMIC_DEBOUNCE
#    endif
#    if defined(SNAP_CLICK_ENABLE) && !defined(ANANLOG_MATRIX)
                        | FEATURE_SNAP_CLICK
#    endif
#    if defined(LK_WIRELESS_ENABLE) || defined(KC_BLUETOOTH_ENABLE)
                        | FEATURE_WIRELESS_LPM
#    endif
#    if defined(HSUSB_8K_ENABLE) || defined(USB_REPORT_INTERVAL_ENABLE)
                        | FEATURE_REPORT_RATE
#    endif
#    if defined(THREE_POS_SWITCH_ENABLE)
                        | FEATURE_3_POS_SWITCH
#    endif
#    if defined(REMOTE_FACTORY_RESET_ENABLE)
                        | FEATURE_REMOTE_FACTORY_RESET
#    endif
#    if defined(STATE_NOTIFY_ENABLE)
                        | FEATURE_SETTINGS_CHANGED_NOTIFY
#    endif
#    if defined(NKRO_ENABLE)
                        | FEATURE_NKRO
#    endif
#    if defined(KEYMAP_RESET_ENABLE)
                        | FEATURE_KEYMAP_RESET
#    endif
#    if defined(RESERVED_KEYCODE_RANGE)
                        | FEATURE_QUICK_START_KEYCODE
#    endif
#    if defined(BOOTLOADER_TRIGGER_ENABLE)
                        | FEATURE_BOOTLOADER_TRIGGER
#    endif
#    if defined(LATCHING_KEY_ENABLE) && defined(DYNAMIC_KEYMAP_ENABLE)
                        | FEATURE_LATCHING_KEY
#    endif
#    if defined(MACRO_REPEAT_ENABLE) && defined(DYNAMIC_KEYMAP_ENABLE)
                        | FEATURE_MACRO_REPEAT
#    endif
#    if defined(SYSTEM_INDICATOR_CONTROL_ENABLE) && defined(SYSTEM_INDICATOR_AVAILABLE)
                        | FEATURE_SYSTEM_INDICATOR
#    endif
        ;

    data[i++] = KC_SUCCESS;
    /* This byte ensures forward compatibility for PC drivers when new capabilities are added.
       - `CAP_IDX_MAX` indicates the maximum capability index supported by the current hardware.
       - If a new capability bit is added in the future, the driver will check `CAP_IDX_MAX` to
         understand the total number of supported capabilities. */
    data[i++] = CAP_IDX_MAX;
    memcpy(&data[i], &caps, sizeof(caps));

    i += sizeof(caps);
    data[i++] = FEATURE_IDX_MAX;
    memcpy(&data[i], &features, sizeof(features));
}

#    if defined(ANANLOG_MATRIX)
void via_raw_hid_send(uint8_t src, uint8_t *data, uint8_t length);

void send_analog_matrix(uint8_t *data, uint8_t length) {
    uint8_t offset = data[2];
    uint8_t rows   = 28 / ((MATRIX_COLS + 7) / 8);
    uint8_t i      = 3;
    for (uint8_t row = 0; row < rows && row + offset < MATRIX_ROWS; row++) {
        matrix_row_t value = analog_matrix_get_row(row + offset);
#        if (MATRIX_COLS > 24)
        data[i++] = (value >> 24) & 0xFF;
#        endif
#        if (MATRIX_COLS > 16)
        data[i++] = (value >> 16) & 0xFF;
#        endif
#        if (MATRIX_COLS > 8)
        data[i++] = (value >> 8) & 0xFF;
#        endif
        data[i++] = value & 0xFF;
    }

    via_raw_hid_send(RAW_HID_SRC_USB, data, length);
}
#    endif

void get_firmware_version(uint8_t *data) {
    uint8_t i = 0;
    data[i++] = 'v';
    if ((DEVICE_VER & 0xF000) != 0) itoa((DEVICE_VER >> 12), (char *)&data[i++], 16);
    itoa((DEVICE_VER >> 8) & 0xF, (char *)&data[i++], 16);
    data[i++] = '.';
    itoa((DEVICE_VER >> 4) & 0xF, (char *)&data[i++], 16);
    data[i++] = '.';
    itoa(DEVICE_VER & 0xF, (char *)&data[i++], 16);
    data[i++] = ' ';
    memcpy(&data[i], QMK_BUILDDATE, sizeof(QMK_BUILDDATE));
    i += sizeof(QMK_BUILDDATE);
}

void kc_raw_hid_send(uint8_t src, uint8_t *data, uint8_t len) {
    if (src == RAW_HID_SRC_USB) {
        extern host_driver_t chibios_driver;
        chibios_driver.send_raw_hid(data, len);
    }
#    if defined(LK_WIRELESS_ENABLE)
    else if (wireless_get_state() == WT_CONNECTED) {
        extern wt_func_t wireless_transport;
        if (wireless_transport.send_raw_hid) {
            wireless_transport.send_raw_hid(data, len);
        }
    }
#    endif
}

bool kc_raw_hid_rx(uint8_t src, uint8_t *data, uint8_t length) {
#    if defined(ANANLOG_MATRIX) && defined(VIA_ENABLE)
    if (src == RAW_HID_SRC_USB && data[0] == id_get_keyboard_value && data[1] == id_switch_matrix_state) {
        send_analog_matrix(data, length);
        return true;
    }
#    endif

    switch (data[0]) {
#    if defined(VIA_ENABLE)
        case id_get_protocol_version:
            if (src != RAW_HID_SRC_USB) {
                data[3] = VENDOR_ID >> 8;
                data[4] = VENDOR_ID & 0xFF;
                data[5] = PRODUCT_ID >> 8;
                data[6] = PRODUCT_ID & 0xFF;
                data[7] = DEVICE_VER >> 8;
                data[8] = DEVICE_VER & 0xFF;
            }
            return false;
#    endif
        case KC_GET_PROTOCOL_VERSION:
            data[1] = PROTOCOL_VERSION;
            data[2] = 0;
            data[3] = QMK_COMMAND_SET;
            break;

        case KC_GET_FIRMWARE_VERSION:
            get_firmware_version(&data[1]);
            break;

        case KC_GET_SUPPORT_FEATURE:
            get_support_feature(&data[1]);
            break;

        case KC_GET_DEFAULT_LAYER:
            data[1] = get_highest_layer(default_layer_state);
            data[2] = get_highest_layer(layer_state);
            break;

        case KC_MISC_CMD_GROUP:
            switch (data[1]) {
                case MISC_GET_PROTOCOL_VER:
                    data[2] = 0;
                    data[3] = MISC_PROTOCOL_VERSION & 0xFF;
                    data[4] = (MISC_PROTOCOL_VERSION >> 8) & 0xFF;
                    break;

                case DFU_INFO_GET:
                    dfu_info_rx(data, length);
                    break;

                case LANGUAGE_GET ... LANGUAGE_SET:
                    language_rx(data, length);
                    break;

#    if defined(DYNAMIC_DEBOUNCE_ENABLE)
                case DEBOUNCE_GET ... DEBOUNCE_SET:
                    debounce_rx(data, length);
                    break;
#    endif
#    if defined(SNAP_CLICK_ENABLE) && !defined(ANANLOG_MATRIX)
                case SNAP_CLICK_GET_INFO ... SNAP_CLICK_SAVE:
                    snap_click_rx(data, length);
                    break;
#    endif
#    if (defined(LK_WIRELESS_ENABLE) || defined(KC_BLUETOOTH_ENABLE)) && defined(EECONFIG_BASE_WIRELESS_CONFIG)
                case WIRELESS_LPM_GET ... WIRELESS_LPM_SET:
                    wireless_raw_hid_rx(data, length);
                    break;
#    endif
#    if defined(USB_REPORT_INTERVAL_ENABLE)
                case REPORT_RATE_GET ... REPORT_RATE_SET: {
                    extern void report_rate_hid_rx(uint8_t * data, uint8_t length);
                    report_rate_hid_rx(data, length);
                } break;
#    endif
#    if defined(NKRO_ENABLE)
                case NKRO_GET ... NKRO_SET:
                    nkro_rx(data, length);
                    break;
#    endif
#    if defined(KEYMAP_RESET_ENABLE) && defined(DYNAMIC_KEYMAP_ENABLE)
                case KEYMAP_RESET:
                    extern void keymap_reset_rx(uint8_t * data, uint8_t length);
                    keymap_reset_rx(data, length);
                    break;
#    endif
#    if defined(BOOTLOADER_TRIGGER_ENABLE)
                case BOOTLOADER_JUMP:
                    extern void bootloader_confirm_rx(uint8_t * data, uint8_t length);
                    bootloader_confirm_rx(data, length);
                    return true;
#    endif
#    if defined(LATCHING_KEY_ENABLE) && defined(DYNAMIC_KEYMAP_ENABLE)
                case LATCH_CFG_GET_COUNT ... LATCH_CFG_SET:
                    latching_key_raw_hid_rx(data, length);
                    break;
#    endif
#    if defined(MACRO_REPEAT_ENABLE) && defined(DYNAMIC_KEYMAP_ENABLE)
                case MACRO_REPEAT_GET ... MACRO_REPEAT_SET:
                    macro_repeat_raw_hid_rx(data, length);
                    break;
#    endif
#    if defined(SYSTEM_INDICATOR_CONTROL_ENABLE) && defined(SYSTEM_INDICATOR_AVAILABLE)
                case SYSTEM_INDICATOR_GET ... SYSTEM_INDICATOR_SET:
                    system_indicator_rx(data, length);
                    break;
#    endif
                default:
                    data[0] = 0xFF;
                    data[1] = 0x00;
                    break;
            }
            break;

#    if defined(KEYCHRON_RGB_ENABLE)
        case KC_KEYCHRON_RGB: {
            extern void kc_rgb_matrix_rx(bool usb, uint8_t *data, uint8_t length);
            kc_rgb_matrix_rx(src == RAW_HID_SRC_USB, data, length);
        } break;
#    endif

#    if defined(ANANLOG_MATRIX)
        case KC_ANALOG_MATRIX:
            analog_matrix_rx(data, length);
            return true;
#    endif
        case KC_WIRELESS_DFU:
            if (src == RAW_HID_SRC_USB) {
#    if defined(LK_WIRELESS_ENABLE)
                lkbt51_dfu_rx(data, length);
                return true;
#    endif
#    if defined(KC_BLUETOOTH_ENABLE)
                ckbt51_dfu_rx(data, length);
                return true;
#    endif
            }
#    if defined(FACTORY_TEST_ENABLE)
        case KC_FACTORY_TEST:
            factory_test_rx(src == RAW_HID_SRC_USB, data, length);
            return true;

#    endif
        default:
            return false;
    }

    kc_raw_hid_send(src, data, length);
    return true;
}

#    if defined(VIA_ENABLE)
bool via_command_kb(uint8_t src, uint8_t *data, uint8_t length) {
#        if defined(LATCHING_KEY_ENABLE)
    if (data && length >= 6 && data[0] == id_dynamic_keymap_set_keycode) {
        uint8_t  layer  = data[1];
        uint8_t  row    = data[2];
        uint8_t  col    = data[3];
        uint16_t new_kc = ((uint16_t)data[4] << 8) | (uint16_t)data[5];
        latching_key_on_keymap_set(layer, row, col, new_kc);
        return false;
    }
#        endif

    return kc_raw_hid_rx(src, data, length);
}

/* Override default via_raw_hid_send implement */
void via_raw_hid_send(uint8_t src, uint8_t *data, uint8_t len) {
    kc_raw_hid_send(src, data, len);
}
#    else
void raw_hid_receive(uint8_t src, uint8_t *data, uint8_t length) {
    kc_raw_hid_rx(src, data, length);
}
#    endif
#endif
