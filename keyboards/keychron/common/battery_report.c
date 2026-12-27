// Copyright 2026 Vlad Dyshakov (@techiedesu)
// SPDX-License-Identifier: GPL-2.0-or-later

#include "battery_report.h"
#include "keyboard.h"
#include "timer.h"
#include "battery.h"
#include "transport.h"
#include "wireless.h"
#include "report_buffer.h"
#include "keychron_raw_hid.h"

#if !defined(LK_WIRELESS_ENABLE)
#    error "BATTERY_REPORT_ENABLE requires a keyboard with the LKBT51 wireless module"
#endif

void battery_report_fill(uint8_t *data) {
    uint16_t voltage = battery_get_voltage();

    data[0] = KC_GET_BATTERY;
    data[1] = battery_is_measured() ? battery_get_percentage() : BATTERY_REPORT_LEVEL_UNKNOWN;
    data[2] = voltage & 0xFF;
    data[3] = voltage >> 8;
    data[4] = battery_get_charging_state();
    data[5] = get_transport();
    data[6] = 0; // Reserved
    /* A report that arrives through a receiver does not say which keyboard sent it */
    data[7] = PRODUCT_ID & 0xFF;
    data[8] = PRODUCT_ID >> 8;
}

/* The keyboard sends the report by itself, because every request from the host would wake the MCU from STOP mode.
 * It stops soon after the last key press or charger change, so that it does not keep the wireless module awake. */
bool battery_report_is_due(void) {
    static uint32_t report_timer     = 0;
    static uint32_t charging_timer   = 0;
    static bool     charging_changed = false;
    static uint8_t  charging_state   = BAT_NOT_CHARGING;

    if (get_transport() != TRANSPORT_P2P4 || wireless_get_state() != WT_CONNECTED) {
        return false;
    }
    if (!battery_is_measured() || battery_is_critical_low()) {
        return false;
    }

    if (charging_state != battery_get_charging_state()) {
        charging_state   = battery_get_charging_state();
        charging_timer   = timer_read32();
        charging_changed = true;
    } else if (charging_changed && timer_elapsed32(charging_timer) > BATTERY_REPORT_ACTIVE_TIME) {
        charging_changed = false;
    }
    if (!charging_changed && last_input_activity_elapsed() > BATTERY_REPORT_ACTIVE_TIME) {
        return false;
    }
    if (timer_elapsed32(report_timer) < BATTERY_REPORT_INTERVAL) {
        return false;
    }
    /* Key reports go first: wait until all of them are sent and acknowledged */
    if (!report_buffer_is_empty() || report_buffer_get_retry()) {
        return false;
    }

    report_timer = timer_read32();
    return true;
}
