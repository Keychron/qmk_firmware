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

#include "keychron.h"

#define POWER_ON_LED_DURATION 3000
static uint32_t power_on_indicator_timer;

bool dip_switch_update_kb(uint8_t index, bool active) {
    if (index == 0) {
        default_layer_set(1UL << (active ? 2 : 0));
    }
    dip_switch_update_user(index, active);

#if defined(LED_WIN_PIN) && defined(LED_MAC_PIN)
#    ifdef LK_WIRELESS_ENABLE
    /* Don't light up system LEDs after low battery shutdown */
    if (battery_is_critical_low()) return true;
#    endif
    if (active == 0) {
        gpio_write_pin(LED_WIN_PIN, !LED_OS_PIN_ON_STATE);
        gpio_write_pin(LED_MAC_PIN, LED_OS_PIN_ON_STATE);
    } else if (active == 1) {
        gpio_write_pin(LED_WIN_PIN, LED_OS_PIN_ON_STATE);
        gpio_write_pin(LED_MAC_PIN, !LED_OS_PIN_ON_STATE);
    }
#endif
    return true;
}

void keyboard_post_init_kb(void) {
    gpio_set_pin_output_push_pull(LED_WIN_PIN);
    gpio_set_pin_output_push_pull(LED_MAC_PIN);
    gpio_write_pin(LED_WIN_PIN, !LED_OS_PIN_ON_STATE);
    gpio_write_pin(LED_MAC_PIN, !LED_OS_PIN_ON_STATE);
    keychron_common_init();
    power_on_indicator_timer = timer_read32();
    keyboard_post_init_user();
}

void keychron_task_kb(void) {
    if (power_on_indicator_timer) {
        if (timer_elapsed32(power_on_indicator_timer) > POWER_ON_LED_DURATION) {
            power_on_indicator_timer = 0;

            if (!host_keyboard_led_state().caps_lock) gpio_write_pin(LED_CAPS_LOCK_PIN, !LED_PIN_ON_STATE);
            if (!host_keyboard_led_state().num_lock) gpio_write_pin(LED_NUM_LOCK_PIN, !LED_PIN_ON_STATE);
            if (readPin(B14) == 0) {
                writePin(LED_MAC_PIN, !LED_OS_PIN_ON_STATE);
            } else if (readPin(B14) == 1) {
                writePin(LED_WIN_PIN, !LED_OS_PIN_ON_STATE);
            }
#ifdef LK_WIRELESS_ENABLE
            gpio_write_pin(BAT_LOW_LED_PIN, !BAT_LOW_LED_PIN_ON_STATE);
#endif

        } else {
            gpio_write_pin(LED_CAPS_LOCK_PIN, LED_PIN_ON_STATE);
            gpio_write_pin(LED_NUM_LOCK_PIN, LED_PIN_ON_STATE);
            gpio_write_pin(LED_WIN_PIN, LED_OS_PIN_ON_STATE);
            gpio_write_pin(LED_MAC_PIN, LED_OS_PIN_ON_STATE);
#ifdef LK_WIRELESS_ENABLE
            gpio_write_pin(BAT_LOW_LED_PIN, BAT_LOW_LED_PIN_ON_STATE);

#endif
        }
    }
}

#ifdef LK_WIRELESS_ENABLE
bool lpm_is_kb_idle(void) {
    return power_on_indicator_timer == 0 && !backlight_indicator_is_active();
}

void lpm_enter_low_power_kb(void) {
    if (wireless_get_state() == WT_SUSPEND || battery_is_critical_low()) {
        gpio_write_pin(LED_WIN_PIN, !LED_OS_PIN_ON_STATE);
        gpio_write_pin(LED_MAC_PIN, !LED_OS_PIN_ON_STATE);
    }
}
#endif

void suspend_power_down_keychron_kb(void) {
    if (get_transport() == TRANSPORT_USB) {
        gpio_write_pin(LED_WIN_PIN, !LED_OS_PIN_ON_STATE);
        gpio_write_pin(LED_MAC_PIN, !LED_OS_PIN_ON_STATE);
    }
    suspend_power_down_user();
}

void suspend_wakeup_init_keychron_kb(void) {
    if (get_transport() == TRANSPORT_USB) {
        dip_switch_read(true);
    }
    suspend_wakeup_init_user();
}
