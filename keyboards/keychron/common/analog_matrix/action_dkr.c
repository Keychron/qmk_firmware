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
#include "keymap_introspection.h"
#include "analog_matrix.h"
#include "action_dkr.h"
#include "profile.h"

// Dynamic key repeat: key travel decides the repeat rate
#define DKR_FIRST_TAP 0x80
#define DKR_FREQ_RANGE_MARGIN 3
#define DKR_TAP_DELAY 1
#define DKR_KEY_LIST_MAX 20
#define DKR_INVALID_IDX 0xFF

typedef struct {
    analog_key_t *key;
    uint8_t       freq;
    uint32_t      last_time;
    uint16_t      keycode;
    bool          suppress;
} dkr_state_t;

matrix_row_t dkr_matrix[MATRIX_ROWS] = {0};

extern bool regular_trigger_action(analog_key_t *key);

static dkr_state_t dkr_key_list[DKR_KEY_LIST_MAX];
static uint8_t     dkr_key_list_count = 0;
static uint8_t     dkr_active_count   = 0;
static uint32_t    dkr_last_tap_time  = 0;
static uint8_t     dkr_rr_start_idx   = 0;

__attribute__((weak)) bool dkr_lock_acquire(void) {
    return true;
}

__attribute__((weak)) void dkr_lock_release(void) {}

__attribute__((weak)) uint8_t dkr_max_freq(void) {
    return DKR_MAX_FREQ;
}

__attribute__((weak)) bool dkr_rate_limited(uint32_t last_action_time) {
    (void)last_action_time;
    return false;
}

static bool dkr_tap(uint16_t keycode) {
    if (dkr_rate_limited(dkr_last_tap_time)) return false;

    dkr_last_tap_time = timer_read32();
    tap_code16_delay(keycode, DKR_TAP_DELAY);
    return true;
}

static uint16_t dkr_get_keycode(analog_key_t *key) {
    keypos_t keypos = {.row = key->r, .col = key->c};
    return keymap_key_to_keycode(layer_switch_get_layer(keypos), keypos);
}

static dkr_state_t *dkr_get_state(analog_key_t *key) {
    uint8_t idx = key->dkr_idx;

    if (idx < dkr_key_list_count && dkr_key_list[idx].key == key) {
        return &dkr_key_list[idx];
    }

    for (uint8_t i = 0; i < dkr_key_list_count; i++) {
        if (dkr_key_list[i].key == key) {
            key->dkr_idx = i;
            return &dkr_key_list[i];
        }
    }

    key->dkr_idx = DKR_INVALID_IDX;
    return NULL;
}

static inline void clear_dkr_state(analog_key_t *key, dkr_state_t *state) {
    if (dkr_matrix[key->r] & (0x01 << key->c)) {
        dkr_matrix[key->r] &= ~(0x01 << key->c);
        if (dkr_active_count) dkr_active_count--;
        if (!dkr_active_count) dkr_lock_release();
    }

    state->freq      = 0;
    state->keycode   = 0;
    state->last_time = 0;
}

bool dkr_freq_is_valid(uint8_t freq) {
    return freq >= DKR_MIN_FREQ && freq <= DKR_MAX_FREQ;
}

bool dkr_list_is_full(void) {
    return dkr_key_list_count >= DKR_KEY_LIST_MAX;
}

void dkr_key_init(analog_key_t *key) {
    analog_key_config_t *cfg = &profile_get_current()->key_config[key->r][key->c];

    if (!dkr_freq_is_valid(cfg->dkr_freq)) {
        cfg->dkr_freq = (cfg->dkr_freq < DKR_MIN_FREQ) ? DKR_MIN_FREQ : DKR_MAX_FREQ;
    }

    dkr_state_t *state = dkr_get_state(key);

    if (!state) {
        if (dkr_key_list_count >= DKR_KEY_LIST_MAX) return;

        uint8_t idx  = dkr_key_list_count++;
        state        = &dkr_key_list[idx];
        state->key   = key;
        key->dkr_idx = idx;
    }

    clear_dkr_state(key, state);
    state->suppress = false;
}

// Remove by pointer: key->r/c are not valid until update_key_config() has filled them
void dkr_key_remove(analog_key_t *key) {
    for (uint8_t i = 0; i < dkr_key_list_count; i++) {
        if (dkr_key_list[i].key != key) continue;

        clear_dkr_state(key, &dkr_key_list[i]);
        key->dkr_idx = DKR_INVALID_IDX;
        for (uint8_t j = i; j < dkr_key_list_count - 1; j++) {
            dkr_key_list[j]              = dkr_key_list[j + 1];
            dkr_key_list[j].key->dkr_idx = j;
        }
        dkr_key_list_count--;
        break;
    }
}

void dkr_clear(void) {
    memset(dkr_matrix, 0, sizeof(dkr_matrix));
    dkr_active_count = 0;
    dkr_lock_release();

    for (uint8_t i = 0; i < dkr_key_list_count; i++) {
        dkr_key_list[i].freq      = 0;
        dkr_key_list[i].keycode   = 0;
        dkr_key_list[i].last_time = 0;
        dkr_key_list[i].suppress  = false;
    }
}

bool dkr_action(analog_key_t *key) {
    dkr_state_t *state = dkr_get_state(key);
    if (!state) return false;

    uint16_t keycode = dkr_get_keycode(key);

    bool is_basic = IS_BASIC_KEYCODE(keycode) || IS_MODIFIER_KEYCODE(keycode);

    if (!is_basic) {
        /* DKR -> non-basic layer switch: clear DKR and suppress until release. */
        if (state->freq != 0 || (dkr_matrix[key->r] & (0x01 << key->c))) {
            clear_dkr_state(key, state);
            state->suppress = true;
        }

        if (state->suppress) {
            if (key->travel == 0 || key->travel < key->regular.deactn_pt) {
                state->suppress = false;
                key->state      = AKS_REGULAR_RELEASED;
            }
            return false;
        }

        return regular_trigger_action(key);
    }

    if (state->suppress) {
        if (key->travel == 0 || key->travel < key->regular.deactn_pt) {
            state->suppress = false;
            key->state      = AKS_REGULAR_RELEASED;
        }
        return false;
    }

    /* Layer switched from non-basic to basic while held; wait until release. */
    if (key->state == AKS_REGULAR_PRESSED && state->freq == 0) return regular_trigger_action(key);

    if (key->travel >= key->regular.actn_pt) {
        /* Calculate frequency based on the position between actuation point and travel */
        uint8_t actn_pt_unit = key->regular.actn_pt / TRAVEL_SCALE;
        uint8_t travel_unit  = key->travel / TRAVEL_SCALE;
        uint8_t range_unit   = (FULL_TRAVEL_UNIT - DKR_FREQ_RANGE_MARGIN > actn_pt_unit) ? (FULL_TRAVEL_UNIT - DKR_FREQ_RANGE_MARGIN - actn_pt_unit) : 1;
        uint8_t depth_unit   = (travel_unit > actn_pt_unit) ? (travel_unit - actn_pt_unit) : 0;

        /* Keep depth within the effective repeat range to avoid overshoot. */
        if (depth_unit > range_unit) depth_unit = range_unit;

        uint8_t cfg_freq = profile_get_current()->key_config[key->r][key->c].dkr_freq;
        uint8_t max_freq = dkr_max_freq();
        if (cfg_freq > max_freq) cfg_freq = max_freq;

        uint8_t freq = (uint16_t)depth_unit * cfg_freq / range_unit;

        // freq can be 0 while active, so only the matrix bit tells whether the key is active
        if (!(dkr_matrix[key->r] & (0x01 << key->c))) {
            if (!dkr_lock_acquire()) {
                state->suppress = true;
                return false;
            }

            state->last_time = 0; // 0: first tap still pending
            state->freq      = DKR_FIRST_TAP | freq;
            state->keycode   = keycode;
            dkr_matrix[key->r] |= (0x01 << key->c);
            dkr_active_count++;

            if (dkr_tap(keycode)) state->last_time = timer_read32();
        } else {
            /* Update frequency */
            state->freq = (state->freq & DKR_FIRST_TAP) | freq;
        }
    } else {
        clear_dkr_state(key, state);
    }

    return false;
}

bool dkr_get_key_state(analog_key_t *key) {
    dkr_state_t *state = dkr_get_state(key);

    if (state && state->freq == 0) {
        uint16_t keycode = dkr_get_keycode(key);
        if (!(IS_BASIC_KEYCODE(keycode) || IS_MODIFIER_KEYCODE(keycode))) {
            return (key->state == AKS_REGULAR_PRESSED);
        }
    }
    return false;
}

void dkr_task(void) {
    if (!dkr_active_count) return;

    // Round-robin so the rate limit does not starve later keys
    uint8_t start = dkr_rr_start_idx < dkr_key_list_count ? dkr_rr_start_idx : 0;

    for (uint8_t step = 0; step < dkr_key_list_count; step++) {
        uint8_t       i     = (start + step) % dkr_key_list_count;
        dkr_state_t  *state = &dkr_key_list[i];
        analog_key_t *key   = state->key;
        if (!(dkr_matrix[key->r] & (0x01 << key->c))) continue;

        bool first_tap = state->freq & DKR_FIRST_TAP;

        if (first_tap && state->last_time != 0) {
            if (timer_elapsed32(state->last_time) > 500) {
                state->freq &= ~DKR_FIRST_TAP;
                state->last_time = timer_read32();
            }
        } else if (first_tap) {
            if (dkr_tap(state->keycode)) {
                state->last_time = timer_read32();
                dkr_rr_start_idx = (i + 1) % dkr_key_list_count;
            }
        } else if (state->freq && timer_elapsed32(state->last_time) > 1000 / state->freq - DKR_TAP_DELAY) {
            if (dkr_tap(state->keycode)) {
                // Advance by the period so that latency does not accumulate, but never burst
                uint32_t interval = 1000 / state->freq;
                state->last_time += interval;
                if (timer_elapsed32(state->last_time) >= interval) state->last_time = timer_read32();
                dkr_rr_start_idx = (i + 1) % dkr_key_list_count;
            }
        }
    }
}
