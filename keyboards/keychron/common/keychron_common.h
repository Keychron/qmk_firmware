/* Copyright 2023 ~ 2025 @ Keychron (https://www.keychron.com)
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
#include <assert.h>
#include "keycodes.h"

#ifndef KEYCHRON_KEYCODE_VERSION
#    define KEYCHRON_KEYCODE_VERSION 1
#endif

#if KEYCHRON_KEYCODE_VERSION >= 2 && !defined(KEYBOARD_SHARED_EP)
#    error "KEYBOARD_SHARED_EP must be defined when KEYCHRON_KEYCODE_VERSION is 2 or above, which is required by the globe key (KC_GLOBE)"
#endif

#ifndef CUSTOM_KEYCODES_ENABLE
enum {
    KC_LOPTN = QK_KB_0,
    KC_ROPTN,
    KC_LCMMD,
    KC_RCMMD,
    KC_MAC_MISSION_CONTROL,
    KC_MAC_LAUCHPAD,
#    if KEYCHRON_KEYCODE_VERSION >= 2
    KC_MAC_GLOBE,
    KC_MAC_FOCUS,
#    endif
    KC_WIN_TASK_VIEW,
    KC_WIN_FILE_EXPLORER,
    KC_MAC_SCREEN_SHOT,
    KC_WIN_CORTANA,
#    if KEYCHRON_KEYCODE_VERSION >= 2
    KC_VOICE_TYPING,
#    endif
#    ifdef WIN_LOCK_SCREEN_ENABLE
    KC_WIN_LOCK_SCREEN,
#    endif
#    ifdef MAC_LOCK_SCREEN_ENABLE
    KC_MAC_LOCK_SCREEN,
#    endif
    KC_MAC_SIRI,
#    if defined(LK_WIRELESS_ENABLE) || defined(KC_BLUETOOTH_ENABLE)
    BT_HST1,
    BT_HST2,
    BT_HST3,
#        if (defined(P24G_MODE_SELECT_PIN) || defined(KEYCOMBO_CONN_SWITCH_ENABLE)) && !defined(KC_BLUETOOTH_ENABLE)
    P2P4G,
#        endif
#        if defined(KEYCOMBO_CONN_SWITCH_ENABLE)
    TP_USB,
#        endif
    BAT_LVL,
#    endif
#    ifdef KEYCOMBO_OS_TOGGLE_ENABLE
    OS_TOGGL,
#    endif
#    ifdef KEYCOMBO_OS_SELECT_ENABLE
    OS_WIN,
    OS_MAC,
#    endif
#    ifdef ANANLOG_MATRIX
    PROF1,
    PROF2,
    PROF3,
#    endif
#    ifdef LED_MATRIX_ENABLE
    BL_SPI,
    BL_SPD,
#    endif
#    if KEYCHRON_KEYCODE_VERSION >= 2
    KC_MAC_LAUNCHER,
    KC_WIN_LAUNCHER,
#    endif
    NEW_SAFE_RANGE,
};

#    define KC_MCTRL KC_MAC_MISSION_CONTROL
#    define KC_LNPAD KC_MAC_LAUCHPAD
#    define KC_SIRI KC_MAC_SIRI
#    define KC_SNAP KC_MAC_SCREEN_SHOT
#    define KC_CTANA KC_WIN_CORTANA
#    define KC_WLCK KC_WIN_LOCK_SCREEN
#    define KC_MLCK KC_MAC_LOCK_SCREEN
#    if KEYCHRON_KEYCODE_VERSION >= 2
#        define KC_GLOBE KC_MAC_GLOBE
#        define KC_FOCUS KC_MAC_FOCUS
#        define KC_VOICE KC_VOICE_TYPING
#        define MAC_LCHR KC_MAC_LAUNCHER
#        define WIN_LCHR KC_WIN_LAUNCHER
#    endif
#else

#    include "keycodes_custom.h"
#endif

#define KC_TASK KC_WIN_TASK_VIEW
#define KC_FILE KC_WIN_FILE_EXPLORER

#if !defined(LK_WIRELESS_ENABLE) && !defined(KC_BLUETOOTH_ENABLE)
#    define BT_HST1 KC_TRNS
#    define BT_HST2 KC_TRNS
#    define BT_HST3 KC_TRNS
#    define P2P4G KC_TRNS
#    define BAT_LVL KC_TRNS
#endif

#if defined(KEYCOMBO_CONN_SWITCH_ENABLE) && (!defined(LK_WIRELESS_ENABLE) && !defined(KC_BLUETOOTH_ENABLE))
#    define TP_USB KC_TRNS
#endif

static_assert(NEW_SAFE_RANGE <= 0x7E1F /* QK_KB_31 */, "Keycode overflow");

enum {
    KEY_PRESS_FN = 0x01 << 0,
#ifdef ANANLOG_MATRIX
    KEY_PRESS_P          = 0x01 << 1,
    KEY_PRESS_PROF_COMBO = KEY_PRESS_FN | KEY_PRESS_P,
#endif
};

typedef struct PACKED {
    uint8_t len;
    uint8_t keycode[3];
} key_combination_t;

void keychron_common_init(void);
bool process_record_keychron_common(uint16_t keycode, keyrecord_t *record);
void keychron_common_task(void);

#ifdef ENCODER_ENABLE
void encoder_cb_init(void);
#endif
