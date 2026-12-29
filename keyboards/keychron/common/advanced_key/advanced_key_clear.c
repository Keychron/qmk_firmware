/* Copyright 2026 @ Keychron (https://www.keychron.com)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General PublicLicense for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include QMK_KEYBOARD_H
#ifdef MACRO_REPEAT_ENABLE
#    include "macro_repeat.h"
#endif
#ifdef LATCHING_KEY_ENABLE
#    include "latching_key.h"
#endif
#if defined(LK_WIRELESS_ENABLE) || defined(KC_BLUETOOTH_ENABLE)
#    include "transport.h"
#    include "wireless.h"
#endif

void wireless_enter_disconnected_kb2(uint8_t host_idx, uint8_t reason) {
    (void)host_idx;
    (void)reason;
#ifdef LATCHING_KEY_ENABLE
    latching_key_clear_latches();
#endif
#if defined(MACRO_REPEAT_ENABLE) && defined(DYNAMIC_KEYMAP_ENABLE)
    macro_repeat_stop();
#endif
}

#if defined(LK_WIRELESS_ENABLE) || defined(KC_BLUETOOTH_ENABLE)
void wireless_enter_sleep_kb(void) {
#ifdef LATCHING_KEY_ENABLE
    latching_key_clear_latches();
#endif
#if defined(MACRO_REPEAT_ENABLE) && defined(DYNAMIC_KEYMAP_ENABLE)
    macro_repeat_stop();
#endif
}

void transport_changed_kb(transport_t new_transport) {
    (void)new_transport;
#ifdef LATCHING_KEY_ENABLE
    latching_key_clear_latches();
#endif
#if defined(MACRO_REPEAT_ENABLE) && defined(DYNAMIC_KEYMAP_ENABLE)
    macro_repeat_stop();
#endif
}
#endif
