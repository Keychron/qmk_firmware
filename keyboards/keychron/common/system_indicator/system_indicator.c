/* Copyright 2025 ~ 2026 @ Keychron (https://www.keychron.com)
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

#include <string.h>
#include "eeconfig_kb.h"
#include "raw_hid.h"
#include "eeconfig.h"
#include "eeprom.h"
#include "matrix.h"
#include "quantum.h"
#include "keychron_raw_hid.h"
#include "eeconfig_system_indicator.h"
#include "system_indicator.h"

#if defined(SYSTEM_INDICATOR_CONTROL_ENABLE) && defined(SYSTEM_INDICATOR_AVAILABLE)

enum {
    NUM_LOCK_MASK    = 1 << 0x00,
    CAPS_LOCK_MASK   = 1 << 0x01,
    SCROLL_LOCK_MASK = 1 << 0x02,
    COMPOSE_MASK     = 1 << 0x03,
    KANA_MASK        = 1 << 0x04,
};

#    if defined(LED_NUM_LOCK_PIN)
#        define NUM_LOCK_ENABLE_MASK NUM_LOCK_MASK
#    else
#        define NUM_LOCK_ENABLE_MASK 0
#    endif

#    if defined(LED_CAPS_LOCK_PIN)
#        define CAPS_LOCK_ENABLE_MASK CAPS_LOCK_MASK
#    else
#        define CAPS_LOCK_ENABLE_MASK 0
#    endif

#    if defined(LED_SCROLL_LOCK_PIN)
#        define SCROLL_LOCK_ENABLE_MASK SCROLL_LOCK_MASK
#    else
#        define SCROLL_LOCK_ENABLE_MASK 0
#    endif

#    if defined(LED_COMPOSE_PIN)
#        define COMPOSE_ENABLE_MASK COMPOSE_MASK
#    else
#        define COMPOSE_ENABLE_MASK 0
#    endif

#    if defined(LED_KANA_PIN)
#        define KANA_ENABLE_MASK KANA_MASK
#    else
#        define KANA_ENABLE_MASK 0
#    endif

#    define LED_ENABLE_MASK (NUM_LOCK_ENABLE_MASK | CAPS_LOCK_ENABLE_MASK | SCROLL_LOCK_ENABLE_MASK | COMPOSE_ENABLE_MASK | KANA_ENABLE_MASK)

static uint8_t disable_bits;

_Static_assert(EECONFIG_SIZE_SYSTEM_INDICATOR == sizeof(disable_bits), "EECONFIG_SIZE_SYSTEM_INDICATOR must be equal to sizeof(disable_bits)");

void system_indicator_init(void) {
    eeprom_read_block(&disable_bits, (uint8_t *)(EECONFIG_BASE_SYSTEM_INDICATOR), sizeof(disable_bits));
}

static bool system_indicator_get(uint8_t *data) {
    data[1] = LED_ENABLE_MASK
#    ifdef SYSTEM_INDICATOR_MASK
              & SYSTEM_INDICATOR_MASK
#    endif
        ;

    data[2] = disable_bits;

    return true;
}

static bool system_indicator_set(uint8_t *data) {
    disable_bits = data[0] & LED_ENABLE_MASK;

#    ifdef SYSTEM_INDICATOR_MASK
    disable_bits &= SYSTEM_INDICATOR_MASK;
#    endif

    eeprom_update_block(&disable_bits, (uint8_t *)(EECONFIG_BASE_SYSTEM_INDICATOR), sizeof(disable_bits));
    led_update_ports(host_keyboard_led_state());

    return true;
}

void system_indicator_rx(uint8_t *data, uint8_t length) {
    uint8_t cmd     = data[1];
    bool    success = true;

    switch (cmd) {
        case SYSTEM_INDICATOR_GET:
            success = system_indicator_get(&data[2]);
            break;

        case SYSTEM_INDICATOR_SET:
            success = system_indicator_set(&data[2]);
            break;

        default:
            data[0] = 0xFF;
            break;
    }

    data[2] = success ? 0 : 1;
}

void led_update_ports(led_t led_state) {
#    if LED_PIN_ON_STATE == 0
    // invert the whole thing to avoid having to conditionally !led_state.x later
    led_state.raw = ~led_state.raw;
#    endif

#    ifdef LED_NUM_LOCK_PIN
    if (disable_bits & NUM_LOCK_MASK)
        writePin(LED_NUM_LOCK_PIN, !LED_PIN_ON_STATE);
    else
        writePin(LED_NUM_LOCK_PIN, led_state.num_lock);
#    endif
#    ifdef LED_CAPS_LOCK_PIN
    if (disable_bits & CAPS_LOCK_MASK)
        writePin(LED_CAPS_LOCK_PIN, !LED_PIN_ON_STATE);
    else
        writePin(LED_CAPS_LOCK_PIN, led_state.caps_lock);
#    endif
#    ifdef LED_SCROLL_LOCK_PIN
    if (disable_bits & SCROLL_LOCK_MASK)
        writePin(LED_SCROLL_LOCK_PIN, !LED_PIN_ON_STATE);
    else
        writePin(LED_SCROLL_LOCK_PIN, led_state.scroll_lock);
#    endif
#    ifdef LED_COMPOSE_PIN
    if (disable_bits & COMPOSE_MASK)
        writePin(LED_COMPOSE_PIN, !LED_PIN_ON_STATE);
    else
        writePin(LED_COMPOSE_PIN, led_state.compose);
#    endif
#    ifdef LED_KANA_PIN
    if (disable_bits & KANA_MASK)
        writePin(LED_KANA_PIN, !LED_PIN_ON_STATE);
    else
        writePin(LED_KANA_PIN, led_state.kana);
#    endif
}
#endif
