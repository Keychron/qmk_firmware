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
#include "action_repeat.h"
#include "profile.h"

#ifdef ANALOG_REPEAT_ENABLE

// DKR scales the repeat rate with key travel, TURBO repeats at a fixed rate
#define DKR_FIRST_TAP 0x80
#define DKR_FREQ_RANGE_MARGIN 3
#define DKR_TAP_DELAY 1
#define REPEAT_KEY_LIST_MAX 20
#define REPEAT_INVALID_IDX 0xFF

typedef struct {
    analog_key_t *key;
    uint8_t       freq;
    uint32_t      last_time;
    uint16_t      keycode;
    bool          suppress;
} repeat_state_t;

matrix_row_t repeat_matrix[MATRIX_ROWS] = {0};

extern bool regular_trigger_action(analog_key_t *key);

static repeat_state_t repeat_key_list[REPEAT_KEY_LIST_MAX];
static uint8_t        repeat_key_list_count = 0;
static uint8_t        repeat_active_count   = 0;
static uint32_t       repeat_last_tap_time  = 0;
static uint8_t        repeat_rr_start_idx   = 0;

__attribute__((weak)) uint8_t repeat_max_freq(void) {
    return DKR_MAX_FREQ;
}

__attribute__((weak)) bool repeat_rate_limited(uint32_t last_action_time) {
    (void)last_action_time;
    return false;
}

static bool repeat_tap(uint16_t keycode) {
    if (repeat_rate_limited(repeat_last_tap_time)) return false;

    repeat_last_tap_time = timer_read32();
    tap_code16_delay(keycode, DKR_TAP_DELAY);
    return true;
}

static uint16_t repeat_get_keycode(analog_key_t *key) {
    keypos_t keypos = {.row = key->r, .col = key->c};
    return keymap_key_to_keycode(layer_switch_get_layer(keypos), keypos);
}

static bool repeat_is_supported(uint16_t keycode) {
    return IS_BASIC_KEYCODE(keycode) || IS_MODIFIER_KEYCODE(keycode) || IS_MOUSE_KEYCODE(keycode);
}

static repeat_state_t *repeat_get_state(analog_key_t *key) {
    uint8_t idx = key->repeat_idx;

    if (idx < repeat_key_list_count && repeat_key_list[idx].key == key) {
        return &repeat_key_list[idx];
    }

    for (uint8_t i = 0; i < repeat_key_list_count; i++) {
        if (repeat_key_list[i].key == key) {
            key->repeat_idx = i;
            return &repeat_key_list[i];
        }
    }

    key->repeat_idx = REPEAT_INVALID_IDX;
    return NULL;
}

// Release both: key->mode may already hold the new mode, and only the owner is affected
static void repeat_release_locks(void) {
    dkr_lock_release();
    turbo_lock_release();
}

static inline void clear_repeat_state(analog_key_t *key, repeat_state_t *state) {
    if (repeat_matrix[key->r] & (0x01 << key->c)) {
        repeat_matrix[key->r] &= ~(0x01 << key->c);
        if (repeat_active_count) repeat_active_count--;
        if (!repeat_active_count) repeat_release_locks();
    }

    state->freq      = 0;
    state->keycode   = 0;
    state->last_time = 0;
}

bool repeat_freq_is_valid(uint8_t freq) {
    return freq >= DKR_MIN_FREQ && freq <= DKR_MAX_FREQ;
}

bool repeat_list_is_full(void) {
    return repeat_key_list_count >= REPEAT_KEY_LIST_MAX;
}

void repeat_key_init(analog_key_t *key) {
    analog_key_config_t *cfg = &profile_get_current()->key_config[key->r][key->c];

    if (!repeat_freq_is_valid(cfg->freq)) {
        cfg->freq = (cfg->freq < DKR_MIN_FREQ) ? DKR_MIN_FREQ : DKR_MAX_FREQ;
    }

    repeat_state_t *state = repeat_get_state(key);

    if (!state) {
        if (repeat_key_list_count >= REPEAT_KEY_LIST_MAX) return;

        uint8_t idx     = repeat_key_list_count++;
        state           = &repeat_key_list[idx];
        state->key      = key;
        key->repeat_idx = idx;
    }

    clear_repeat_state(key, state);
    state->suppress = false;
}

// Remove by pointer: key->r/c are not valid until update_key_config() has filled them
void repeat_key_remove(analog_key_t *key) {
    for (uint8_t i = 0; i < repeat_key_list_count; i++) {
        if (repeat_key_list[i].key != key) continue;

        clear_repeat_state(key, &repeat_key_list[i]);
        key->repeat_idx = REPEAT_INVALID_IDX;
        for (uint8_t j = i; j < repeat_key_list_count - 1; j++) {
            repeat_key_list[j]                 = repeat_key_list[j + 1];
            repeat_key_list[j].key->repeat_idx = j;
        }
        repeat_key_list_count--;
        break;
    }
}

void repeat_clear(void) {
    memset(repeat_matrix, 0, sizeof(repeat_matrix));
    repeat_active_count = 0;
    repeat_release_locks();

    for (uint8_t i = 0; i < repeat_key_list_count; i++) {
        repeat_key_list[i].freq      = 0;
        repeat_key_list[i].keycode   = 0;
        repeat_key_list[i].last_time = 0;
        repeat_key_list[i].suppress  = false;
    }
}

static bool repeat_action(analog_key_t *key, repeat_state_t *state, uint8_t freq) {
    uint16_t keycode = repeat_get_keycode(key);

    if (!repeat_is_supported(keycode)) {
        /* Layer switch to an unsupported keycode: stop repeating and suppress until release. */
        if (state->freq != 0 || (repeat_matrix[key->r] & (0x01 << key->c))) {
            clear_repeat_state(key, state);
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

    /* Layer switched from unsupported to supported while held; wait until release. */
    if (key->state == AKS_REGULAR_PRESSED && state->freq == 0) return regular_trigger_action(key);

    if (key->travel >= key->regular.actn_pt) {
        bool turbo = key->mode == AKM_TURBO;

        // freq can be 0 while active, so only the matrix bit tells whether the key is active
        if (!(repeat_matrix[key->r] & (0x01 << key->c))) {
            if (!(turbo ? turbo_lock_acquire() : dkr_lock_acquire())) {
                state->suppress = true;
                return false;
            }

            state->last_time = 0; // 0: first tap still pending
            state->freq      = turbo ? freq : (DKR_FIRST_TAP | freq); // only DKR delays after the first tap
            state->keycode   = keycode;
            repeat_matrix[key->r] |= (0x01 << key->c);
            repeat_active_count++;

            if (repeat_tap(keycode)) state->last_time = timer_read32();
        } else {
            /* Update frequency */
            state->freq = (state->freq & DKR_FIRST_TAP) | freq;
        }
    } else {
        clear_repeat_state(key, state);
    }

    return false;
}

// Configured frequency, capped by what the current link can carry
static uint8_t repeat_cfg_freq(analog_key_t *key) {
    uint8_t freq     = profile_get_current()->key_config[key->r][key->c].freq;
    uint8_t max_freq = repeat_max_freq();

    return freq > max_freq ? max_freq : freq;
}

bool repeat_get_key_state(analog_key_t *key) {
    repeat_state_t *state = repeat_get_state(key);

    if (state && state->freq == 0 && !repeat_is_supported(repeat_get_keycode(key))) {
        return (key->state == AKS_REGULAR_PRESSED);
    }
    return false;
}

void repeat_task(void) {
    if (!repeat_active_count) return;

    // Round-robin so the rate limit does not starve later keys
    uint8_t start = repeat_rr_start_idx < repeat_key_list_count ? repeat_rr_start_idx : 0;

    for (uint8_t step = 0; step < repeat_key_list_count; step++) {
        uint8_t         i     = (start + step) % repeat_key_list_count;
        repeat_state_t *state = &repeat_key_list[i];
        analog_key_t   *key   = state->key;
        if (!(repeat_matrix[key->r] & (0x01 << key->c))) continue;

        bool first_tap = state->freq & DKR_FIRST_TAP;

        if (first_tap && state->last_time != 0) {
            if (timer_elapsed32(state->last_time) > 500) {
                state->freq &= ~DKR_FIRST_TAP;
                state->last_time = timer_read32();
            }
        } else if (first_tap) {
            if (repeat_tap(state->keycode)) {
                state->last_time    = timer_read32();
                repeat_rr_start_idx = (i + 1) % repeat_key_list_count;
            }
        } else if (state->freq && timer_elapsed32(state->last_time) > 1000 / state->freq - DKR_TAP_DELAY) {
            if (repeat_tap(state->keycode)) {
                // Advance by the period so that latency does not accumulate, but never burst
                uint32_t interval = 1000 / state->freq;
                state->last_time += interval;
                if (timer_elapsed32(state->last_time) >= interval) state->last_time = timer_read32();
                repeat_rr_start_idx = (i + 1) % repeat_key_list_count;
            }
        }
    }
}

__attribute__((weak)) bool dkr_lock_acquire(void) {
    return true;
}

__attribute__((weak)) void dkr_lock_release(void) {}

#    ifdef DKR_ENABLE
bool dkr_action(analog_key_t *key) {
    repeat_state_t *state = repeat_get_state(key);
    if (!state) return false;

    /* Calculate frequency based on the position between actuation point and travel */
    uint8_t actn_pt_unit = key->regular.actn_pt / TRAVEL_SCALE;
    uint8_t travel_unit  = key->travel / TRAVEL_SCALE;
    uint8_t range_unit   = (FULL_TRAVEL_UNIT - DKR_FREQ_RANGE_MARGIN > actn_pt_unit) ? (FULL_TRAVEL_UNIT - DKR_FREQ_RANGE_MARGIN - actn_pt_unit) : 1;
    uint8_t depth_unit   = (travel_unit > actn_pt_unit) ? (travel_unit - actn_pt_unit) : 0;

    /* Keep depth within the effective repeat range to avoid overshoot. */
    if (depth_unit > range_unit) depth_unit = range_unit;

    return repeat_action(key, state, (uint16_t)depth_unit * repeat_cfg_freq(key) / range_unit);
}
#    endif

__attribute__((weak)) bool turbo_lock_acquire(void) {
    return true;
}

__attribute__((weak)) void turbo_lock_release(void) {}

#    ifdef TURBO_ENABLE
bool turbo_action(analog_key_t *key) {
    repeat_state_t *state = repeat_get_state(key);
    if (!state) return false;

    return repeat_action(key, state, repeat_cfg_freq(key));
}
#    endif

#endif // ANALOG_REPEAT_ENABLE
