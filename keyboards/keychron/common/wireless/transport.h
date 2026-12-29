/* Copyright 2022 ~ 2025 @ lokher (https://www.keychron.com)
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

#ifndef BLUETOOTH_MIN_TAP_INTERVAL_MS
#    define BLUETOOTH_MIN_TAP_INTERVAL_MS 20
#endif
#ifndef P24G_MIN_TAP_INTERVAL_MS
#    define P24G_MIN_TAP_INTERVAL_MS 8
#endif

typedef enum {
    TRANSPORT_NONE,
    TRANSPORT_USB       = 0x01 << 0,
    TRANSPORT_BLUETOOTH = 0x01 << 1,
    TRANSPORT_P2P4      = 0x01 << 2,
    TRANSPORT_MAX,
} transport_t;

#ifdef NKRO_ENABLE
typedef struct {
    bool usb : 1;
    bool bluetooth : 1;
} nkro_t;
#endif

#define TRANSPORT_WIRELESS (TRANSPORT_BLUETOOTH | TRANSPORT_P2P4)

void        set_transport(transport_t new_transport);
transport_t get_transport(void);

void usb_power_connect(void);
void usb_power_disconnect(void);
void usb_transport_enable(bool enable);
void usb_remote_wakeup(void);
bool usb_suspend_wakeup_condition_kb(void);
uint8_t eeprom_read_transport(void);
void eeprom_update_transport(uint8_t val);

