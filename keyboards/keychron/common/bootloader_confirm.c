/* Copyright 2026 @ Keychron (https://www.keychron.com)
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

#include "quantum.h"
#include "timer.h"
#include "raw_hid.h"
#include "keychron_raw_hid.h"
#include "keymap_introspection.h"
#include <string.h>
#include "usb_descriptor.h"
#include "bootloader_confirm.h"

#if defined(RAW_ENABLE)

#define BL_CONFIRM_HOLD_TIME_MS 3000 // Duration to hold ESC+TAB (milliseconds)
#define BL_CONFIRM_TIMEOUT_MS 60000  // Total timeout period (milliseconds)
#define BL_CONFIRM_MAX_TRIGGERS 3
#define BL_AWAIT_CONFIRM_TIMEOUT_MS 1000 // Host confirmation timeout (1 second)

static bl_state_t bl_state = BL_IDLE;

// Matrix masks to determine ESC/TAB positions in the keymap
static matrix_row_t esc_mask[MATRIX_ROWS];
static matrix_row_t tab_mask[MATRIX_ROWS];

static uint32_t hold_start         = 0;
static uint32_t wait_start         = 0;
static uint32_t host_confirm_start = 0;
static uint8_t  bl_trigger_count   = 0;

static bool esc_pressed(void);
static bool tab_pressed(void);

void bootloader_confirm_event(bl_state_t state) {
    uint8_t resp[RAW_EPSIZE];
    memset(resp, 0, sizeof(resp));

    resp[0] = KC_MISC_CMD_GROUP;
    resp[1] = BOOTLOADER_JUMP;
    resp[2] = KC_SUCCESS;
    resp[3] = (uint8_t)state;

    raw_hid_send(resp, RAW_EPSIZE);
}

static void find_esc_tab_positions(void) {
    memset(esc_mask, 0, sizeof(esc_mask));
    memset(tab_mask, 0, sizeof(tab_mask));

    for (int row = 0; row < MATRIX_ROWS; row++) {
        for (int col = 0; col < MATRIX_COLS; col++) {
            // Use raw version to retrieve default keycode without layer overrides
            uint16_t kc = keycode_at_keymap_location_raw(0, row, col);

            if (kc == BL_TRIGGER_ESC_KEYCODE) {
                esc_mask[row] |= (1u << col);
            } else if (kc == BL_TRIGGER_TAB_KEYCODE) {
                tab_mask[row] |= (1u << col);
            }
        }
    }
}

void bootloader_confirm_start(void) {
    if (bl_state == BL_IDLE || bl_state == BL_TIMEOUT) {
        if (bl_trigger_count >= BL_CONFIRM_MAX_TRIGGERS) {
            bl_state = BL_EXCEEDED;
            bootloader_confirm_event(BL_EXCEEDED);
        } else {
            find_esc_tab_positions();

            bl_trigger_count++;
            bl_state   = BL_WAITING;
            wait_start = timer_read32();

            bootloader_confirm_event(BL_WAITING);
        }

        return;
    }

    bootloader_confirm_event(bl_state);
}

static bool esc_pressed(void) {
    for (int row = 0; row < MATRIX_ROWS; row++) {
        if (matrix_get_row(row) & esc_mask[row]) return true;
    }
    return false;
}

static bool tab_pressed(void) {
    for (int row = 0; row < MATRIX_ROWS; row++) {
        if (matrix_get_row(row) & tab_mask[row]) return true;
    }
    return false;
}

void bootloader_confirm_scan(void) {
    /* During host confirmation phase, check for 1s timeout separately */
    if (bl_state == BL_AWAIT_CONFIRM) {
        if (timer_read32() - host_confirm_start > BL_AWAIT_CONFIRM_TIMEOUT_MS) {
            bl_state = BL_IDLE;
            bootloader_confirm_event(BL_TIMEOUT);
        }
        return; /* AWAIT_CONFIRM does not process key state changes */
    }

    if (bl_state != BL_WAITING && bl_state != BL_HOLDING) return;

    uint32_t now = timer_read32();

    /* Check for timeout */
    if (now - wait_start > BL_CONFIRM_TIMEOUT_MS) {
        bl_state = BL_TIMEOUT;
        bootloader_confirm_event(BL_TIMEOUT);

        bl_state = BL_IDLE;
        return;
    }

    /* Check if ESC+TAB are both pressed */
    bool esc = esc_pressed();
    bool tab = tab_pressed();

    if (esc && tab) {
        /* Start hold period */
        if (bl_state != BL_HOLDING) {
            bl_state = BL_HOLDING;

            hold_start = now;
            bootloader_confirm_event(BL_HOLDING);
            /* Release holding keys */
            clear_keyboard();
        }

        // Check if hold duration requirement is met
        if (now - hold_start >= BL_CONFIRM_HOLD_TIME_MS && bl_state == BL_HOLDING) {
            /* Local keys held long enough, enter host confirmation state */
            bl_state = BL_AWAIT_CONFIRM;
            bootloader_confirm_event(BL_AWAIT_CONFIRM);
            /* Release keypress during holding */
            clear_keyboard();
            /* Host must send BOOTLOADER_JUMP again to confirm and trigger the jump */
            host_confirm_start = now;
        }
    } else {
        /* If keys are released, return to waiting state */
        if (bl_state == BL_HOLDING) {
            bl_state = BL_WAITING;
            bootloader_confirm_event(BL_WAITING);
        }
    }
}

void matrix_scan_kb(void) {
    bootloader_confirm_scan();
}

void bootloader_confirm_rx(uint8_t *data, uint8_t length) {
    if (bl_state == BL_AWAIT_CONFIRM) {
        /* Host confirmed, enter final confirmation and trigger bootloader jump */
        bl_state = BL_CONFIRMED;
        bootloader_confirm_event(BL_CONFIRMED);
        clear_keyboard();

        /* Small delay to allow host/UI to process the notification */
        wait_ms(100);
        bootloader_jump();
        return;
    }

    /* In other cases, treat as a new request initiation */
    bootloader_confirm_start();
}

#endif
