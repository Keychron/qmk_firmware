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

#include "latching_macro.h"

#ifdef DYNAMIC_KEYMAP_ENABLE
#    include "dynamic_keymap.h"
#    include "send_string/send_string.h"

#    ifndef DYNAMIC_KEYMAP_MACRO_DELAY
#        define DYNAMIC_KEYMAP_MACRO_DELAY TAP_CODE_DELAY
#    endif

bool latching_key_process_record_macro(uint8_t layer, uint8_t row, uint8_t col, uint16_t keycode, keyrecord_t *record, bool *out_result, bool (*find_macro_record_cb)(uint8_t, uint8_t, uint8_t, uint8_t *)) {
    if (!IS_MACRO_KEYCODE(keycode)) {
        return false;
    }

    uint8_t n = 0;
    if (!find_macro_record_cb(layer, row, col, &n)) {
        *out_result = true;
        return true;
    }

    *out_result = latching_macro_process_record(row, col, keycode, n, record->event.pressed);
    return true;
}

__attribute__((weak)) bool latching_macro_rate_limited(uint32_t last_action_time) {
    (void)last_action_time;
    return false;
}

/* Runtime macro latch types */

typedef enum {
    MACRO_LATCH_REPEAT  = 1,
    MACRO_LATCH_COUNT_N = 2,
} macro_latch_type_t;

/* Runtime state for one active macro latch */
typedef struct __attribute__((packed)) {
    uint8_t row : 3;
    uint8_t col : 5;
    uint8_t type : 3;
    uint8_t macro_id : 5;
    uint8_t remaining;
    uint8_t n;
} macro_latch_t;

/* Macro player state machine */
typedef enum {
    MACRO_PLAYER_IDLE = 0,
    MACRO_PLAYER_CHECK_VALID,
    MACRO_PLAYER_SEEK,
    MACRO_PLAYER_PLAY,
    MACRO_PLAYER_PREFIX_CODE,
    MACRO_PLAYER_PREFIX_KEYCODE,
    MACRO_PLAYER_DELAY_PARSE,
    MACRO_PLAYER_DONE,
    MACRO_PLAYER_ABORT,
} macro_player_state_t;

/* Runtime player context */
typedef struct {
    macro_player_state_t state;
    bool                 active;
    bool                 finished;
    uint8_t              macro_id;
    uint8_t              seek_remaining;
    uint16_t             offset;
    uint16_t             start_offset;
    uint16_t             size;
    uint32_t             next_at;
    uint8_t              prefix_code;
    uint16_t             delay_acc;
    uint8_t              delay_digits;
    bool                 start_offset_valid;
} macro_player_t;

/* Single-instance runtime state */
static macro_latch_t  macro_latch;
static macro_player_t macro_player;
static uint32_t       macro_last_action_time;

__attribute__((weak)) bool macro_lock_acquire(void) {
    return true;
}

__attribute__((weak)) void macro_lock_release(void) {}

static inline bool macro_latch_active(void) {
    return macro_latch.remaining != 0;
}

static inline bool macro_player_state_may_emit(void) {
    return macro_player.state == MACRO_PLAYER_PLAY || macro_player.state == MACRO_PLAYER_PREFIX_KEYCODE;
}

static inline void macro_player_read_byte(uint16_t offset, uint8_t *out) {
    // Underlying API clamps beyond end to 0.
    dynamic_keymap_macro_get_buffer(offset, 1, out);
}

static bool macro_player_find_start_offset(uint8_t macro_id, uint16_t size, uint16_t *out_start_offset) {
    if (size == 0) {
        return false;
    }

    uint8_t last = 0;
    macro_player_read_byte((uint16_t)(size - 1), &last);
    if (last != 0) {
        return false;
    }

    uint16_t offset         = 0;
    uint8_t  seek_remaining = macro_id;
    uint8_t  b              = 0;

    while (seek_remaining > 0) {
        if (offset >= size) {
            return false;
        }

        macro_player_read_byte(offset, &b);
        offset++;
        if (b == 0) {
            seek_remaining--;
        }
    }

    *out_start_offset = offset;
    return true;
}

static void macro_player_cancel(void) {
    macro_player.active             = false;
    macro_player.finished           = false;
    macro_player.state              = MACRO_PLAYER_IDLE;
    macro_player.start_offset_valid = false;
}

static void macro_player_start(uint8_t macro_id) {
    macro_player.active       = true;
    macro_player.finished     = false;
    macro_player.macro_id     = macro_id;
    macro_player.size         = dynamic_keymap_macro_get_buffer_size();
    macro_player.next_at      = timer_read32();
    macro_player.prefix_code  = 0;
    macro_player.delay_acc    = 0;
    macro_player.delay_digits = 0;

    if (macro_player.start_offset_valid) {
        macro_player.state          = MACRO_PLAYER_PLAY;
        macro_player.seek_remaining = 0;
        macro_player.offset         = macro_player.start_offset;
        return;
    }

    if (macro_player_find_start_offset(macro_id, macro_player.size, &macro_player.start_offset)) {
        macro_player.start_offset_valid = true;
        macro_player.state              = MACRO_PLAYER_PLAY;
        macro_player.seek_remaining     = 0;
        macro_player.offset             = macro_player.start_offset;
        return;
    }

    macro_player.state          = MACRO_PLAYER_CHECK_VALID;
    macro_player.seek_remaining = macro_id;
    macro_player.offset         = 0;
}

static inline void macro_player_note_action(void) {
    macro_last_action_time = timer_read32();
}

static void latching_macro_reset_runtime(void) {
    macro_latch.remaining  = 0;
    macro_latch.n          = 0;
    macro_last_action_time = 0;
    macro_player_cancel();
}

/*
 * Advance macro playback by one state-machine step.
 * This function is non-blocking and is called from the task loop.
 */
static void macro_player_step(void) {
    if (!macro_player.active) return;

    uint32_t now = timer_read32();
    if (!timer_expired32(now, macro_player.next_at)) return;

    if (macro_player.state == MACRO_PLAYER_IDLE) return;

    /* Hold the state machine until the transport can accept another report.
     * Offset and timestamps are intentionally left untouched while limited. */
    if (macro_player_state_may_emit() && latching_macro_rate_limited(macro_last_action_time)) {
        return;
    }

    if (macro_player.size == 0) {
        macro_player.state    = MACRO_PLAYER_ABORT;
        macro_player.active   = false;
        macro_player.finished = true;
        return;
    }

    uint8_t b = 0;

    switch (macro_player.state) {
        case MACRO_PLAYER_CHECK_VALID: {
            uint8_t last = 0;
            macro_player_read_byte((uint16_t)(macro_player.size - 1), &last);
            if (last != 0) {
                macro_player.state    = MACRO_PLAYER_ABORT;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }
            macro_player.state = MACRO_PLAYER_SEEK;
            return;
        }

        case MACRO_PLAYER_SEEK: {
            if (macro_player.offset >= macro_player.size) {
                macro_player.state    = MACRO_PLAYER_ABORT;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }
            if (macro_player.seek_remaining == 0) {
                macro_player.start_offset       = macro_player.offset;
                macro_player.start_offset_valid = true;
                macro_player.state = MACRO_PLAYER_PLAY;
                return;
            }
            macro_player_read_byte(macro_player.offset, &b);
            macro_player.offset++;
            if (b == 0) {
                macro_player.seek_remaining--;
            }
            return;
        }

        case MACRO_PLAYER_PLAY: {
            if (macro_player.offset >= macro_player.size) {
                macro_player.state    = MACRO_PLAYER_ABORT;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }
            macro_player_read_byte(macro_player.offset, &b);
            macro_player.offset++;

            if (b == 0) {
                macro_player.state    = MACRO_PLAYER_DONE;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }

            if (b == SS_QMK_PREFIX) {
                macro_player.state = MACRO_PLAYER_PREFIX_CODE;
                return;
            }

            send_char((char)b);
            macro_player_note_action();
            macro_player.next_at = timer_read32() + DYNAMIC_KEYMAP_MACRO_DELAY;
            return;
        }

        case MACRO_PLAYER_PREFIX_CODE: {
            if (macro_player.offset >= macro_player.size) {
                macro_player.state    = MACRO_PLAYER_ABORT;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }
            macro_player_read_byte(macro_player.offset, &b);
            macro_player.offset++;

            if (b == 0) {
                macro_player.state    = MACRO_PLAYER_ABORT;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }

            macro_player.prefix_code = b;
            if (b == SS_TAP_CODE || b == SS_DOWN_CODE || b == SS_UP_CODE) {
                macro_player.state = MACRO_PLAYER_PREFIX_KEYCODE;
                return;
            }
            if (b == SS_DELAY_CODE) {
                macro_player.delay_acc    = 0;
                macro_player.delay_digits = 0;
                macro_player.state        = MACRO_PLAYER_DELAY_PARSE;
                return;
            }

            macro_player.state    = MACRO_PLAYER_ABORT;
            macro_player.active   = false;
            macro_player.finished = true;
            return;
        }

        case MACRO_PLAYER_PREFIX_KEYCODE: {
            if (macro_player.offset >= macro_player.size) {
                macro_player.state    = MACRO_PLAYER_ABORT;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }
            macro_player_read_byte(macro_player.offset, &b);
            macro_player.offset++;
            if (b == 0) {
                macro_player.state    = MACRO_PLAYER_ABORT;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }

            uint16_t kc = (uint16_t)b;
            if (macro_player.prefix_code == SS_TAP_CODE) {
                tap_code16(kc);
            } else if (macro_player.prefix_code == SS_DOWN_CODE) {
                register_code16(kc);
            } else if (macro_player.prefix_code == SS_UP_CODE) {
                unregister_code16(kc);
            }

            macro_player_note_action();

            macro_player.state   = MACRO_PLAYER_PLAY;
            macro_player.next_at = timer_read32() + DYNAMIC_KEYMAP_MACRO_DELAY;
            return;
        }

        case MACRO_PLAYER_DELAY_PARSE: {
            if (macro_player.offset >= macro_player.size) {
                macro_player.state    = MACRO_PLAYER_ABORT;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }
            macro_player_read_byte(macro_player.offset, &b);
            macro_player.offset++;

            if (b == 0) {
                macro_player.state    = MACRO_PLAYER_ABORT;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }

            if (b == '|') {
                macro_player.state   = MACRO_PLAYER_PLAY;
                macro_player.next_at = timer_read32() + (uint32_t)macro_player.delay_acc;
                return;
            }

            if (b < '0' || b > '9') {
                macro_player.state    = MACRO_PLAYER_ABORT;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }

            if (macro_player.delay_digits >= 4) {
                macro_player.state    = MACRO_PLAYER_ABORT;
                macro_player.active   = false;
                macro_player.finished = true;
                return;
            }

            macro_player.delay_acc = (uint16_t)(macro_player.delay_acc * 10 + (uint16_t)(b - '0'));
            macro_player.delay_digits++;
            return;
        }

        case MACRO_PLAYER_DONE:
        case MACRO_PLAYER_ABORT:
        default:
            macro_player.active   = false;
            macro_player.finished = true;
            return;
    }
}

void latching_macro_stop(void) {
    latching_macro_reset_runtime();
    macro_lock_release();
}

/* Start (or restart) macro latch playback for a key position. */
static void latching_macro_start(uint8_t row, uint8_t col, uint8_t macro_id, uint8_t repeat_count) {
    macro_latch.row       = row & 0x07;
    macro_latch.col       = col & 0x1F;
    macro_latch.type      = (repeat_count == 0) ? MACRO_LATCH_REPEAT : MACRO_LATCH_COUNT_N;
    macro_latch.macro_id  = macro_id & 0x1F;
    macro_latch.n         = repeat_count;
    macro_latch.remaining = (repeat_count == 0) ? 0xFF : repeat_count;

    macro_player_start(macro_latch.macro_id);
}

/*
 * Handle key events for macro-latch keys.
 * - Release events are swallowed.
 * - Pressing the same latch key again stops playback.
 * - Pressing a different latch key replaces current playback.
 */
bool latching_macro_process_record(uint8_t row, uint8_t col, uint16_t keycode, uint8_t repeat_count, bool pressed) {
    if (!pressed) {
        return false;
    }

    uint8_t macro_id = (uint8_t)(keycode - QK_MACRO_0);

    if (macro_latch_active() && macro_latch.row == (row & 0x07) && macro_latch.col == (col & 0x1F)) {
        latching_macro_stop();
        return false;
    }

    if (!macro_lock_acquire()) {
        return false;
    }

    latching_macro_reset_runtime();
    latching_macro_start(row, col, macro_id, repeat_count);
    return false;
}

/*
 * Periodic task for macro latch runtime.
 * Replays indefinitely or decrements remaining count for count-N mode.
 */
void latching_macro_task(void) {
    if (!macro_latch_active()) {
        return;
    }

    macro_player_step();

    if (macro_player.finished) {
        macro_player.finished = false;

        if (macro_latch.type == MACRO_LATCH_COUNT_N) {
            if (macro_latch.remaining > 0) macro_latch.remaining--;
        }

        if (!macro_latch_active()) {
            latching_macro_stop();
        } else {
            macro_player_start(macro_latch.macro_id);
        }
    }
}

#endif
