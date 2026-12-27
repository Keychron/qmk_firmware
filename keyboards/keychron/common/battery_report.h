// Copyright 2026 Vlad Dyshakov (@techiedesu)
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifndef BATTERY_REPORT_INTERVAL
#    define BATTERY_REPORT_INTERVAL 2000
#endif

#ifndef BATTERY_REPORT_ACTIVE_TIME
#    define BATTERY_REPORT_ACTIVE_TIME 60000
#endif

/* Level sent until the first voltage sample arrives */
#define BATTERY_REPORT_LEVEL_UNKNOWN 0xFF

/* Writes the KC_GET_BATTERY report, 9 bytes, to data */
void battery_report_fill(uint8_t *data);

/* True when the keyboard has to send a report through the 2.4 GHz receiver now. Restarts the interval. */
bool battery_report_is_due(void);

/* Implemented in keychron_raw_hid.c */
void battery_report_task(void);
