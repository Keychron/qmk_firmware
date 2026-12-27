// Copyright 2026 Vlad Dyshakov (@techiedesu)
// SPDX-License-Identifier: GPL-2.0-or-later

#include "gtest/gtest.h"

extern "C" {
#include "battery_report.h"
#include "timer.h"
#include "battery.h"
#include "transport.h"
#include "wireless.h"
#include "report_buffer.h"

void advance_time(uint32_t ms);

static struct {
    uint16_t    voltage;
    uint8_t     percentage;
    uint8_t     charging_state;
    bool        measured;
    bool        critical_low;
    transport_t transport;
    wt_state_t  wireless_state;
    uint32_t    last_input;
    bool        keys_queued;
    uint8_t     key_retry;
} kb;

uint16_t battery_get_voltage(void) {
    return kb.voltage;
}
uint8_t battery_get_percentage(void) {
    return kb.percentage;
}
uint8_t battery_get_charging_state(void) {
    return kb.charging_state;
}
bool battery_is_measured(void) {
    return kb.measured;
}
bool battery_is_critical_low(void) {
    return kb.critical_low;
}
transport_t get_transport(void) {
    return kb.transport;
}
wt_state_t wireless_get_state(void) {
    return kb.wireless_state;
}
bool report_buffer_is_empty(void) {
    return !kb.keys_queued;
}
uint8_t report_buffer_get_retry(void) {
    return kb.key_retry;
}
uint32_t last_input_activity_elapsed(void) {
    return timer_elapsed32(kb.last_input);
}
}

class BatteryReport : public ::testing::Test {
   protected:
    void SetUp() override {
        kb = {3700, 46, BAT_NOT_CHARGING, true, false, TRANSPORT_P2P4, WT_CONNECTED, 0, false, 0};
        /* The module keeps its timers between tests: settle its charging state, then let every timer expire */
        advance_time(10 * BATTERY_REPORT_ACTIVE_TIME);
        battery_report_is_due();
        advance_time(10 * BATTERY_REPORT_ACTIVE_TIME);
    }

    void press_key() {
        kb.last_input = timer_read32();
    }

    int reports_during(uint32_t ms) {
        int count = 0;
        for (uint32_t i = 0; i < ms; i += 100) {
            count += battery_report_is_due();
            advance_time(100);
        }
        return count;
    }
};

TEST_F(BatteryReport, FillsEveryField) {
    uint8_t data[9];
    kb.charging_state = BAT_CHARGING;
    battery_report_fill(data);

    const uint8_t expected[9] = {0xA4, 46, 0x74, 0x0E, 1, 4, 0, 0x34, 0x12};
    for (int i = 0; i < 9; i++) {
        EXPECT_EQ(data[i], expected[i]) << "byte " << i;
    }
}

TEST_F(BatteryReport, LevelIsUnknownBeforeTheFirstSample) {
    uint8_t data[9];
    kb.measured   = false;
    kb.percentage = 100;
    battery_report_fill(data);
    EXPECT_EQ(data[1], 0xFF);
}

TEST_F(BatteryReport, SilentWhileIdle) {
    EXPECT_EQ(reports_during(BATTERY_REPORT_ACTIVE_TIME), 0);
}

TEST_F(BatteryReport, SentEveryIntervalAndStopsAfterTheLastKey) {
    press_key();
    EXPECT_TRUE(battery_report_is_due());
    EXPECT_FALSE(battery_report_is_due());
    advance_time(BATTERY_REPORT_INTERVAL - 1);
    EXPECT_FALSE(battery_report_is_due());
    advance_time(1);
    EXPECT_TRUE(battery_report_is_due());

    advance_time(BATTERY_REPORT_ACTIVE_TIME);
    EXPECT_EQ(reports_during(BATTERY_REPORT_ACTIVE_TIME), 0);
}

TEST_F(BatteryReport, ChargerChangeIsReportedWithoutAKeyPress) {
    kb.charging_state = BAT_CHARGING;
    EXPECT_TRUE(battery_report_is_due());
    advance_time(BATTERY_REPORT_ACTIVE_TIME + 1);
    EXPECT_FALSE(battery_report_is_due());

    kb.charging_state = BAT_NOT_CHARGING;
    EXPECT_TRUE(battery_report_is_due());
}

TEST_F(BatteryReport, OnlySentOverAConnectedReceiver) {
    press_key();
    kb.transport = TRANSPORT_USB;
    EXPECT_FALSE(battery_report_is_due());
    kb.transport = TRANSPORT_BLUETOOTH;
    EXPECT_FALSE(battery_report_is_due());
    kb.transport      = TRANSPORT_P2P4;
    kb.wireless_state = WT_RECONNECTING;
    EXPECT_FALSE(battery_report_is_due());
    kb.wireless_state = WT_CONNECTED;
    EXPECT_TRUE(battery_report_is_due());
}

TEST_F(BatteryReport, WaitsForKeyReportsWithoutLosingItsTurn) {
    press_key();
    kb.keys_queued = true;
    EXPECT_FALSE(battery_report_is_due());
    kb.keys_queued = false;
    kb.key_retry   = 1;
    EXPECT_FALSE(battery_report_is_due());
    kb.key_retry = 0;
    EXPECT_TRUE(battery_report_is_due());
}

TEST_F(BatteryReport, NotSentWithoutASampleOrOnACriticalBattery) {
    press_key();
    kb.measured = false;
    EXPECT_FALSE(battery_report_is_due());
    kb.measured     = true;
    kb.critical_low = true;
    EXPECT_FALSE(battery_report_is_due());
    kb.critical_low = false;
    EXPECT_TRUE(battery_report_is_due());
}
