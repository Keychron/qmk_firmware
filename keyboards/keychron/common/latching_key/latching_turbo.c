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

#include <string.h>
#include "latching_turbo.h"

/* Defined in quantum/action.c */
extern void register_mouse(uint8_t mouse_keycode, bool pressed);

typedef struct {
    uint8_t  row;       // Physical row
    uint8_t  col;       // Physical column
    uint16_t keycode;   // Keycode to repeat
    uint16_t period_ms; // Tap period in milliseconds
    uint32_t next_at;   // Next trigger time (timer_read32() value)
    bool     active;    // Whether this slot is in use
} turbo_key_t;

static turbo_key_t turbo_slots[TURBO_KEY_MAX];
static uint8_t     turbo_active_count = 0;
static uint8_t     turbo_round_robin  = 0;
static uint32_t    turbo_last_tap_time;

__attribute__((weak)) bool latching_turbo_lock_acquire(void) {
    return true;
}

__attribute__((weak)) void latching_turbo_lock_release(void) {}

__attribute__((weak)) bool latching_turbo_rate_limited(uint32_t last_action_time) {
    (void)last_action_time;
    return false;
}

uint16_t latching_turbo_cps_to_tap_period_ms(uint8_t cps) {
    if (cps < TURBO_CPS_MIN) {
        cps = TURBO_CPS_MIN;
    } else if (cps > TURBO_CPS_MAX) {
        cps = TURBO_CPS_MAX;
    }

    uint16_t tap_period_ms = (uint16_t)((1000U + (cps / 2U)) / cps); // Rounded 1000/cps.
    return tap_period_ms ? tap_period_ms : 1;
}

static inline void turbo_tap_key(uint16_t keycode) {
    if (IS_MOUSE_KEYCODE(keycode)) {
        register_mouse((uint8_t)keycode, true);
        wait_ms(1);
        register_mouse((uint8_t)keycode, false);
    } else {
        tap_code16_delay(keycode, 1);
    }

    turbo_last_tap_time = timer_read32();
}

static turbo_key_t *find_turbo_by_pos(uint8_t row, uint8_t col) {
    for (uint8_t i = 0; i < TURBO_KEY_MAX; i++) {
        if (turbo_slots[i].active && turbo_slots[i].row == row && turbo_slots[i].col == col) {
            return &turbo_slots[i];
        }
    }
    return NULL;
}

static turbo_key_t *alloc_turbo_slot(void) {
    for (uint8_t i = 0; i < TURBO_KEY_MAX; i++) {
        if (!turbo_slots[i].active) return &turbo_slots[i];
    }
    return NULL;
}

bool latching_key_process_record_turbo(uint8_t layer, uint8_t row, uint8_t col, uint16_t keycode, keyrecord_t *record, bool *out_result, bool (*find_turbo_record_cb)(uint8_t, uint8_t, uint8_t, uint16_t *)) {
    if (!(IS_BASIC_KEYCODE(keycode) || IS_MODIFIER_KEYCODE(keycode) || IS_MOUSE_KEYCODE(keycode))) {
        return false;
    }

    uint16_t period_ms = 0;
    if (!find_turbo_record_cb(layer, row, col, &period_ms)) {
        return false;
    }

    if (record->event.pressed) {
        latching_turbo_start(row, col, keycode, period_ms);
    } else {
        latching_turbo_stop(row, col);
    }

    *out_result = false; // Swallow; turbo task handles repeated taps.
    return true;
}

void latching_turbo_init(void) {
    memset(turbo_slots, 0, sizeof(turbo_slots));
    turbo_active_count  = 0;
    turbo_round_robin   = 0;
    turbo_last_tap_time = 0;
}

void latching_turbo_task(void) {
    // Process turbo keys in round-robin order (one key per task call).
    if (turbo_active_count == 0) {
        return;
    }

    if (latching_turbo_rate_limited(turbo_last_tap_time)) {
        return;
    }

    // Process at most one active turbo slot each time.
    uint32_t now = timer_read32();

    // Find the next active turbo key.
    uint8_t checked = 0;
    while (checked < TURBO_KEY_MAX) {
        turbo_key_t *turbo = &turbo_slots[turbo_round_robin];
        turbo_round_robin  = (turbo_round_robin + 1) % TURBO_KEY_MAX;
        checked++;

        if (!turbo->active) continue;

        // Emit one tap when the deadline is reached, then schedule the next tap.
        if (timer_expired32(now, turbo->next_at)) {
            turbo_tap_key(turbo->keycode);
            turbo->next_at = now + turbo->period_ms;
        }

        break; // Keep fairness by processing one key per call.
    }
}

void latching_turbo_start(uint8_t row, uint8_t col, uint16_t keycode, uint16_t period_ms) {
    if (!latching_turbo_lock_acquire()) {
        return;
    }

    // Reuse an active slot at the same position.
    turbo_key_t *existing = find_turbo_by_pos(row, col);
    if (existing) {
        // Already active here; just update keycode/period.
        existing->keycode   = keycode;
        existing->period_ms = (period_ms == 0) ? latching_turbo_cps_to_tap_period_ms(TURBO_CPS_MIN) : period_ms;
        return;
    }

    turbo_key_t *slot = alloc_turbo_slot();
    if (!slot) {
        latching_turbo_lock_release();
        return;
    }

    slot->active    = true;
    slot->row       = row;
    slot->col       = col;
    slot->keycode   = keycode;
    slot->period_ms = (period_ms == 0) ? latching_turbo_cps_to_tap_period_ms(TURBO_CPS_MIN) : period_ms;
    slot->next_at   = timer_read32() - 1; // Trigger immediately on first task call.

    turbo_active_count++;

    // Send initial tap now; subsequent taps are generated by the task.
    if (!latching_turbo_rate_limited(turbo_last_tap_time)) {
        turbo_tap_key(keycode);
        slot->next_at = timer_read32() + slot->period_ms;
    }
}

void latching_turbo_stop(uint8_t row, uint8_t col) {
    turbo_key_t *turbo = find_turbo_by_pos(row, col);
    if (!turbo) return;

    turbo->active = false;
    if (turbo_active_count > 0) {
        turbo_active_count--;
    }

    if (turbo_active_count == 0) {
        latching_turbo_lock_release();
    }
}

void latching_turbo_clear(void) {
    for (uint8_t i = 0; i < TURBO_KEY_MAX; i++) {
        if (turbo_slots[i].active) {
            latching_turbo_stop(turbo_slots[i].row, turbo_slots[i].col);
        }
    }
    turbo_active_count  = 0;
    turbo_round_robin   = 0;
    turbo_last_tap_time = 0;
    latching_turbo_lock_release();
}
