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

#include "eeconfig_kb.h"
#include "eeconfig_macro_repeat.h"
#include "eeprom.h"
#include "keychron_raw_hid.h"
#include "macro_repeat.h"
#include "usb_descriptor.h"

#ifdef DYNAMIC_KEYMAP_ENABLE
#    include "dynamic_keymap.h"
#    include "send_string/send_string.h"

#    define MACRO_REPEAT_DISABLED 0x00
#    define MACRO_REPEAT_INFINITE 0xFF

#    ifndef DYNAMIC_KEYMAP_MACRO_DELAY
#        define DYNAMIC_KEYMAP_MACRO_DELAY TAP_CODE_DELAY
#    endif

typedef struct __attribute__((packed)) {
    uint8_t macro_id;
    uint8_t remaining;
} macro_repeat_t;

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

static uint8_t      macro_repeat_counts[MACRO_REPEAT_COUNT];
static macro_repeat_t  macro_latch;
static macro_player_t macro_player;
static uint32_t       macro_last_action_time;

__attribute__((weak)) bool macro_repeat_rate_limited(uint32_t last_action_time) {
    (void)last_action_time;
    return false;
}

__attribute__((weak)) bool macro_lock_acquire(void) {
    return true;
}

__attribute__((weak)) void macro_lock_release(void) {}

static void macro_repeat_save(void) {
    uint8_t *base = (uint8_t *)(EECONFIG_BASE_MACRO_REPEAT);

    eeprom_update_block(macro_repeat_counts, base, sizeof(macro_repeat_counts));
}

static uint8_t macro_repeat_count_get(uint8_t macro_id) {
    if (macro_id >= MACRO_REPEAT_COUNT) {
        return MACRO_REPEAT_DISABLED;
    }

    return macro_repeat_counts[macro_id];
}

static bool macro_repeat_config_set(uint8_t macro_id, uint8_t repeat_count) {
    if (macro_id >= MACRO_REPEAT_COUNT) {
        return false;
    }

    macro_repeat_counts[macro_id] = repeat_count;
    macro_repeat_save();
    return true;
}

static bool macro_repeat_config_get(uint8_t offset, uint8_t count, uint8_t *data) {
    uint16_t last = (uint16_t)offset + (uint16_t)count;

    if (last > MACRO_REPEAT_COUNT) {
        return false;
    }

    for (uint16_t macro_id = offset; macro_id < last; macro_id++) {
        *data++ = macro_repeat_counts[macro_id];
    }

    return true;
}

static inline bool macro_repeat_active(void) {
    return macro_latch.remaining != 0;
}

static inline bool macro_player_state_may_emit(void) {
    return macro_player.state == MACRO_PLAYER_PLAY || macro_player.state == MACRO_PLAYER_PREFIX_KEYCODE;
}

static inline void macro_player_read_byte(uint16_t offset, uint8_t *out) {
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

static void macro_repeat_reset_runtime(void) {
    macro_latch.remaining  = 0;
    macro_last_action_time = 0;
    macro_player_cancel();
}

void macro_repeat_config_reset(void) {
    memset(macro_repeat_counts, 0, sizeof(macro_repeat_counts));
    macro_repeat_save();
}

void macro_repeat_init(void) {
    if (EECONFIG_SIZE_MACRO_REPEAT < sizeof(macro_repeat_counts)) {
        return;
    }

    uint8_t *base = (uint8_t *)(EECONFIG_BASE_MACRO_REPEAT);
    eeprom_read_block(macro_repeat_counts, base, sizeof(macro_repeat_counts));

    macro_repeat_reset_runtime();
}

void macro_repeat_raw_hid_rx(uint8_t *data, uint8_t length) {
    (void)length;

    bool    success = true;
    uint8_t cmd     = data[1];

    switch (cmd) {
        case MACRO_REPEAT_GET: {
            uint8_t offset = data[2];
            uint8_t count  = data[3];
            if ((uint16_t)count + 5 > RAW_EPSIZE) {
                success = false;
            } else {
                data[3] = offset;
                data[4] = count;
                success = macro_repeat_config_get(offset, count, &data[5]);
            }
        } break;

        case MACRO_REPEAT_SET: {
            uint8_t num_configs = data[2];
            uint8_t offset      = 3;
            uint8_t max_configs = (RAW_EPSIZE - offset) / 2;

            if (num_configs > max_configs) {
                success = false;
            } else {
                for (uint8_t i = 0; i < num_configs; i++) {
                    uint8_t macro_id     = data[offset + 0];
                    uint8_t repeat_count = data[offset + 1];

                    if (!macro_repeat_config_set(macro_id, repeat_count)) {
                        success = false;
                        break;
                    }

                    offset += 2;
                }
            }
        } break;

        default:
            data[0] = 0xFF;
            break;
    }

    data[2] = success ? 0 : 1;
}

static void macro_player_step(void) {
    if (!macro_player.active) return;

    uint32_t now = timer_read32();
    if (!timer_expired32(now, macro_player.next_at)) return;

    if (macro_player.state == MACRO_PLAYER_IDLE) return;

    /* Hold the state machine until the transport can accept another report.
     * Offset and timestamps are intentionally left untouched while limited. */
    if (macro_player_state_may_emit() && macro_repeat_rate_limited(macro_last_action_time)) {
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
                macro_player.state              = MACRO_PLAYER_PLAY;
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

void macro_repeat_stop(void) {
    macro_repeat_reset_runtime();
    macro_lock_release();
}

static void macro_repeat_start(uint8_t macro_id, uint8_t repeat_count) {
    macro_latch.macro_id  = macro_id & 0x1F;
    macro_latch.remaining = repeat_count;

    macro_player_start(macro_latch.macro_id);
}

bool macro_repeat_process_record(uint16_t keycode, keyrecord_t *record) {
    if (!IS_MACRO_KEYCODE(keycode)) {
        return true;
    }

    uint8_t macro_id     = (uint8_t)(keycode - QK_MACRO_0);
    uint8_t repeat_count = macro_repeat_count_get(macro_id);

    if (repeat_count == MACRO_REPEAT_DISABLED) {
        return true;
    }

    if (!record->event.pressed) {
        return false;
    }

    if (!macro_lock_acquire()) {
        return false;
    }

    macro_repeat_reset_runtime();
    macro_repeat_start(macro_id, repeat_count);

    return false;
}

void macro_repeat_task(void) {
    if (!macro_repeat_active()) {
        return;
    }

    macro_player_step();

    if (macro_player.finished) {
        macro_player.finished = false;

        if (macro_latch.remaining != MACRO_REPEAT_INFINITE) {
            if (macro_latch.remaining > 0) macro_latch.remaining--;
        }

        if (!macro_repeat_active()) {
            macro_repeat_stop();
        } else {
            macro_player_start(macro_latch.macro_id);
        }
    }
}

#endif
