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
#include "eeconfig_latching_key.h"
#include "eeprom.h"
#include "quantum_keycodes.h"
#include "keycode.h"
#include "keymap_common.h"
#include "latching_key.h"
#include "latching_macro.h"
#include "latching_turbo.h"
#include "keychron_raw_hid.h"
#include "usb_descriptor.h"
#ifdef DYNAMIC_KEYMAP_ENABLE
#    include "dynamic_keymap.h"
#endif

/* Macros and EEPROM layout (sparse list) */
#define KEYCHRON_LATCHING_MAGIC 0x4B54474CUL // 'KTGL'
#define KEYCHRON_LATCHING_VERSION_V1 1
#define KEYCHRON_LATCHING_VERSION KEYCHRON_LATCHING_VERSION_V1

#define LATCHING_KEY_FLAG_ENABLED 0x01

/* Latch slots available for runtime toggles */
#ifndef KEY_LATCH_MAX
#    define KEY_LATCH_MAX 10
#endif

/* Latch config record size: layer, row, col, type, n */
#define LATCH_CFG_RECORD_SIZE 5

_Static_assert(MATRIX_ROWS <= 8, "macro latch record packing requires MATRIX_ROWS <= 8");

/* Ensure matrix_row_t is wide enough for MATRIX_COLS */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Static_assert(MATRIX_COLS <= (sizeof(matrix_row_t) * 8), "MATRIX_COLS too large for matrix_row_t bitmap");
#else
typedef char STATIC_ASSERT_MATRIX_COLS_TOO_LARGE[(MATRIX_COLS <= (sizeof(matrix_row_t) * 8)) ? 1 : -1];
#endif

#define LATCHING_KEY_MAX_LAYERS MAX_LAYER

/* Types */
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t  version;
    uint8_t  count;
    uint16_t reserved;
} latching_key_header_t;

/* Record layout (3 bytes): row/col/layer/type/n */
typedef union __attribute__((packed)) {
    struct __attribute__((packed)) {
        uint16_t row : 3;   // 0..7
        uint16_t col : 5;   // 0..31
        uint16_t layer : 5; // 0..31
        uint16_t type : 3;  // 0/1/2
        uint8_t  n;         // 0 => default_n
    };
    uint8_t raw[3];
} latching_key_record_t;

_Static_assert(sizeof(latching_key_record_t) == LATCHING_KEY_RECORD_SIZE, "macro record must be 3 bytes");

typedef union __attribute__((packed)) {
    uint32_t raw;
    struct __attribute__((packed)) {
        uint8_t  keycode : 8; // only basic keycode
        unsigned col : 5;
        unsigned row : 5;
        unsigned active : 1;
        unsigned reserved : 5;
    };
} key_latch_t;

/* EEPROM-backed cache */
static latching_key_header_t latching_hdr;
static latching_key_record_t latching_records[LATCHING_KEY_CAPACITY];

/* layer x row bitmap cache for O(1) lookup */
static matrix_row_t latching_toggle_map[LATCHING_KEY_MAX_LAYERS][MATRIX_ROWS];

/* Runtime latch slots */
static key_latch_t latch_slots[KEY_LATCH_MAX];

/* Forward declarations */
static inline void latching_key_map_set(uint8_t layer, uint8_t row, uint8_t col, bool v);
static inline bool latching_key_map_get(uint8_t layer, uint8_t row, uint8_t col);
static void        latching_key_save(void);
static void        latching_key_valid(void);

/* Defined in quantum/action.c */
extern void register_mouse(uint8_t mouse_keycode, bool pressed);

#ifdef DYNAMIC_KEYMAP_ENABLE
static bool find_macro_record(uint8_t layer, uint8_t row, uint8_t col, uint8_t *out_n) {
    for (uint8_t i = 0; i < latching_hdr.count; i++) {
        latching_key_record_t *r = &latching_records[i];
        if (r->layer == layer && r->row == row && r->col == col && r->type == LATCH_ENTRY_MACRO) {
            if (out_n) *out_n = r->n;
            return true;
        }
    }
    return false;
}
#endif

void latching_key_task(void) {
#ifdef DYNAMIC_KEYMAP_ENABLE
    latching_macro_task();
#endif
    latching_turbo_task();
}

/* EEPROM helpers */
static void latching_key_save(void) {
    uint8_t *base = (uint8_t *)(EECONFIG_BASE_LATCHING_KEY);
    eeprom_update_block(&latching_hdr, base, sizeof(latching_hdr));
    if (latching_hdr.count) {
        eeprom_update_block(latching_records, base + sizeof(latching_hdr), (size_t)latching_hdr.count * sizeof(latching_key_record_t));
    }
}

void latching_key_config_reset(void) {
    latching_hdr.magic    = KEYCHRON_LATCHING_MAGIC;
    latching_hdr.version  = KEYCHRON_LATCHING_VERSION;
    latching_hdr.count    = 0;
    latching_hdr.reserved = 0;
    memset(latching_records, 0, sizeof(latching_records));
    memset(latching_toggle_map, 0, sizeof(latching_toggle_map));
    latching_key_save();
}

static void latching_key_valid(void) {
    if (latching_hdr.magic == KEYCHRON_LATCHING_MAGIC && latching_hdr.count <= LATCHING_KEY_CAPACITY) {
        if (latching_hdr.version == KEYCHRON_LATCHING_VERSION) return;
    }

    // Invalid header: reset to empty state.
    latching_key_config_reset();
}

void latching_key_init(void) {
    if (EECONFIG_SIZE_LATCHING_KEY < sizeof(latching_key_header_t)) {
        return;
    }

    uint8_t *base = (uint8_t *)(EECONFIG_BASE_LATCHING_KEY);
    eeprom_read_block(&latching_hdr, base, sizeof(latching_hdr));
    latching_key_valid();
    memset(latching_toggle_map, 0, sizeof(latching_toggle_map));
    if (latching_hdr.count) {
        eeprom_read_block(latching_records, base + sizeof(latching_hdr), (size_t)latching_hdr.count * sizeof(latching_key_record_t));
        bool changed = false;
        for (uint8_t i = 0; i < latching_hdr.count;) {
            latching_key_record_t *r = &latching_records[i];
            // Only LATCH_ENTRY_KEY contributes to the toggle bitmap.
            if (r->type != LATCH_ENTRY_KEY || r->layer >= LATCHING_KEY_MAX_LAYERS || r->row >= MATRIX_ROWS || r->col >= MATRIX_COLS) {
                i++;
                continue;
            }

            keypos_t kp     = MAKE_KEYPOS(r->row, r->col);
            uint16_t pos_kc = keymap_key_to_keycode(r->layer, kp);
            if (!(IS_BASIC_KEYCODE(pos_kc) || IS_MODIFIER_KEYCODE(pos_kc) || IS_MOUSE_KEYCODE(pos_kc))) {
                /* remove by swapping last into this index and shrink count */
                latching_records[i] = latching_records[latching_hdr.count - 1];
                latching_hdr.count--;
                changed = true;
                /* re-check the swapped-in record at same index */
                continue;
            }

            latching_key_map_set(r->layer, r->row, r->col, true);
            i++;
        }
        if (changed) {
            latching_key_save();
        }
    }

    // Initialize turbo runtime state.
    latching_turbo_init();
}

static bool is_toggle_enabled(uint8_t layer, uint8_t row, uint8_t col) {
    return latching_key_map_get(layer, row, col);
}

static bool latching_key_get(uint8_t offset, uint8_t count, uint8_t *data) {
    uint16_t last = (uint16_t)offset + (uint16_t)count;
    if (last > (uint16_t)latching_hdr.count) return false;

    for (uint16_t i = (uint16_t)offset; i < last; i++) {
        latching_key_record_t *r = &latching_records[(uint8_t)i];
        data[0]                  = r->layer;
        data[1]                  = r->row;
        data[2]                  = r->col;
        data[3]                  = r->type;
        data[4]                  = r->n; // Macro repeat count (0 for KEY type).
        data += LATCH_CFG_RECORD_SIZE;
    }

    return true;
}

// Configure a latching entry for a layer/row/col position.
// n semantics by type:
//   - LATCH_ENTRY_KEY:   ignored (pass 0)
//   - LATCH_ENTRY_MACRO: repeat count (0 = infinite, >0 = N times)
//   - LATCH_ENTRY_TURBO: count per second (CPS, valid range: 1..100)
bool latching_key_config_set(uint8_t layer, uint8_t row, uint8_t col, uint8_t type, uint8_t n) {
    if (layer >= LATCHING_KEY_MAX_LAYERS || row >= MATRIX_ROWS || col >= MATRIX_COLS) return false;

    // Accept only enum values in range [LATCH_ENTRY_NONE .. LATCH_ENTRY_MACRO]
    if (type > LATCH_ENTRY_MACRO) {
        return false;
    }

    // Validate by type: KEY/TURBO require basic/modifier/mouse, MACRO requires macro keycode.
    if (type != LATCH_ENTRY_NONE) {
        keypos_t kp     = MAKE_KEYPOS(row, col);
        uint16_t pos_kc = keymap_key_to_keycode(layer, kp);
        if (type == LATCH_ENTRY_KEY || type == LATCH_ENTRY_TURBO) {
            if (!(IS_BASIC_KEYCODE(pos_kc) || IS_MODIFIER_KEYCODE(pos_kc) || IS_MOUSE_KEYCODE(pos_kc))) return false;
            if (type == LATCH_ENTRY_TURBO) {
                if (n < TURBO_CPS_MIN || n > TURBO_CPS_MAX) {
                    return false;
                }
            } else {
                n = 0;
            }
        } else if (type == LATCH_ENTRY_MACRO) {
            if (!IS_MACRO_KEYCODE(pos_kc)) return false;
        }
    }

    // Find existing record
    for (uint8_t i = 0; i < latching_hdr.count; i++) {
        latching_key_record_t *r = &latching_records[i];
        if (r->layer == layer && r->row == row && r->col == col) {
            if (type == LATCH_ENTRY_NONE) {
                latching_key_map_set(layer, row, col, false);
                latching_records[i] = latching_records[latching_hdr.count - 1];
                latching_hdr.count--;
            } else {
                r->type = type;
                r->n    = n;
                // Only LATCH_ENTRY_KEY contributes to the toggle bitmap.
                latching_key_map_set(layer, row, col, type == LATCH_ENTRY_KEY);
            }

            latching_key_save();
            return true;
        }
    }

    // No existing record: if clearing, done; if enabling, add new
    if (type == LATCH_ENTRY_NONE) {
        return true;
    }

    if (latching_hdr.count >= LATCHING_KEY_CAPACITY) return false;

    latching_key_record_t *r = &latching_records[latching_hdr.count++];
    r->layer                 = layer & 0x1F;
    r->row                   = row & 0x07;
    r->col                   = col & 0x1F;
    r->type                  = type;
    r->n                     = n;
    latching_key_map_set(layer, row, col, type == LATCH_ENTRY_KEY);
    latching_key_save();

    return true;
}

/* Map helpers */
static inline void latching_key_map_set(uint8_t layer, uint8_t row, uint8_t col, bool v) {
    if (layer >= LATCHING_KEY_MAX_LAYERS || row >= MATRIX_ROWS || col >= MATRIX_COLS) return;
    matrix_row_t mask = ((matrix_row_t)1) << col;
    if (v)
        latching_toggle_map[layer][row] |= mask;
    else
        latching_toggle_map[layer][row] &= ~mask;
}

static inline bool latching_key_map_get(uint8_t layer, uint8_t row, uint8_t col) {
    if (layer >= LATCHING_KEY_MAX_LAYERS || row >= MATRIX_ROWS || col >= MATRIX_COLS) return false;
    return (latching_toggle_map[layer][row] >> col) & 1;
}

/* Keycode helpers */

/* Latch helpers */
static key_latch_t *find_latch_by_pos(uint8_t row, uint8_t col) {
    for (uint8_t i = 0; i < KEY_LATCH_MAX; i++) {
        if (latch_slots[i].active && latch_slots[i].row == row && latch_slots[i].col == col) return &latch_slots[i];
    }
    return NULL;
}

static key_latch_t *find_latch_by_keycode(uint16_t keycode) {
    if (keycode == 0) return NULL;
    for (uint8_t i = 0; i < KEY_LATCH_MAX; i++) {
        if (!latch_slots[i].active) continue;

        if (latch_slots[i].keycode == keycode) return &latch_slots[i];
    }
    return NULL;
}

static key_latch_t *alloc_latch_slot(void) {
    for (uint8_t i = 0; i < KEY_LATCH_MAX; i++) {
        if (!latch_slots[i].active) return &latch_slots[i];
    }
    return NULL;
}

static void latch_release(key_latch_t *kl) {
    if (!kl || !kl->active) return;

    if (IS_MOUSE_KEYCODE((uint16_t)kl->keycode)) {
        register_mouse((uint8_t)kl->keycode, false);
    } else {
        unregister_code16((uint16_t)kl->keycode);
    }
    kl->active = 0;
}

static bool should_block_event(uint16_t keycode, keyrecord_t *record) {
    if (!(IS_BASIC_KEYCODE(keycode) || IS_MODIFIER_KEYCODE(keycode) || IS_MOUSE_KEYCODE(keycode))) return false;

    uint16_t kc  = keycode;
    uint8_t  row = record->event.key.row;
    uint8_t  col = record->event.key.col;

    key_latch_t *latch = find_latch_by_keycode(kc);
    if (!latch) return false;

    // Allow the latch owner key position to toggle itself off.
    if (latch->row == row && latch->col == col) return false;

    return true;
}

/* Turbo helpers */
static bool find_turbo_record(uint8_t layer, uint8_t row, uint8_t col, uint16_t *out_period_ms) {
    for (uint8_t i = 0; i < latching_hdr.count; i++) {
        latching_key_record_t *r = &latching_records[i];
        if (r->layer == layer && r->row == row && r->col == col && r->type == LATCH_ENTRY_TURBO) {
            if (out_period_ms) {
                *out_period_ms = latching_turbo_cps_to_tap_period_ms(r->n);
            }

            return true;
        }
    }
    return false;
}

static bool latching_key_process_record_key(uint8_t layer, uint8_t row, uint8_t col, uint16_t keycode, keyrecord_t *record) {
    if (!(IS_BASIC_KEYCODE(keycode) || IS_MODIFIER_KEYCODE(keycode) || IS_MOUSE_KEYCODE(keycode))) return true;

    bool enabled = is_toggle_enabled(layer, row, col);

    // Block same-keycode interference only when this position is not toggle-enabled.
    if (!enabled) {
        return !should_block_event(keycode, record);
    }

    // For toggle-enabled keys, swallow the original event and toggle on key press.
    if (!record->event.pressed) {
        return false;
    }

    key_latch_t *existing = find_latch_by_pos(row, col);
    if (existing) {
        latch_release(existing);
        return false;
    }

    key_latch_t *key = find_latch_by_keycode(keycode);

    if (key) {
        latch_release(key);
    }

    key_latch_t *slot = alloc_latch_slot();
    if (!slot) {
        // No free slot: fall back to normal key processing.
        return true;
    }

    slot->active  = 1;
    slot->row     = row;
    slot->col     = col;
    slot->keycode = keycode;

    if (IS_MOUSE_KEYCODE(keycode)) {
        register_mouse((uint8_t)keycode, true);
    } else {
        register_code16(keycode);
    }

    return false;
}

bool latching_key_process_record(uint16_t keycode, keyrecord_t *record) {
    uint8_t row = record->event.key.row;
    uint8_t col = record->event.key.col;

    uint8_t layer = 0;
#if !defined(NO_ACTION_LAYER) && !defined(STRICT_LAYER_RELEASE)
    // Keep source layer stable across press/release (e.g. MO layer released first).
    layer = read_source_layers_cache(record->event.key);
#else
    layer = layer_switch_get_layer(record->event.key);
#endif

    bool result = true;

    // Order: Macro (swallow), then Turbo (swallow), then KEY latch fallback.
#ifdef DYNAMIC_KEYMAP_ENABLE
    if (latching_key_process_record_macro(layer, row, col, keycode, record, &result, find_macro_record)) {
        return result;
    }
#endif

    if (latching_key_process_record_turbo(layer, row, col, keycode, record, &result, find_turbo_record)) {
        return result;
    }

    return latching_key_process_record_key(layer, row, col, keycode, record);
}

void latching_key_clear_latches(void) {
    memset(latch_slots, 0, sizeof(latch_slots));
#ifdef DYNAMIC_KEYMAP_ENABLE
    latching_macro_stop();
#endif
    // Clear turbo runtime state.
    latching_turbo_clear();
}

void latching_key_release_latches(void) {
    for (uint8_t i = 0; i < KEY_LATCH_MAX; i++) {
        if (latch_slots[i].active) {
            latch_release(&latch_slots[i]);
        }
    }
#ifdef DYNAMIC_KEYMAP_ENABLE
    latching_macro_stop();
#endif
    // Release active turbo keys.
    latching_turbo_clear();
}

void latching_key_raw_hid_rx(uint8_t *data, uint8_t length) {
    bool    success = true;
    uint8_t cmd     = data[1];

    switch (cmd) {
        case LATCH_CFG_GET_COUNT:
            data[3] = latching_hdr.count;
            data[4] = LATCHING_KEY_CAPACITY;
            break;

        case LATCH_CFG_GET: {
            // Parameters: offset, count.
            uint8_t offset = data[2];
            uint8_t count  = data[3];
            // Each record uses 5 bytes: layer, row, col, type, n.
            if ((uint16_t)count * LATCH_CFG_RECORD_SIZE + 5 > RAW_EPSIZE) {
                success = false;
            } else {
                data[3] = offset;
                data[4] = count;
                success = latching_key_get(offset, count, &data[5]);
            }
        } break;

        case LATCH_CFG_SET: {
            // Batch configuration: data[2] is the number of entries.
            // Each entry uses 5 bytes: layer, row, col, type, param.
            uint8_t num_configs = data[2];
            uint8_t offset      = 3;
            uint8_t max_configs = (RAW_EPSIZE - offset) / 5;

            if (num_configs > max_configs) {
                success = false;
            } else {
                // Process each entry.
                for (uint8_t i = 0; i < num_configs; i++) {
                    uint8_t layer = data[offset + 0];
                    uint8_t row   = data[offset + 1];
                    uint8_t col   = data[offset + 2];
                    uint8_t type  = data[offset + 3];
                    uint8_t param = data[offset + 4];

                    if (!latching_key_config_set(layer, row, col, type, param)) {
                        success = false;
                        break;
                    }
                    offset += 5;
                }
            }
        } break;

        default:
            data[0] = 0xFF;
            break;
    }

    data[2] = success ? 0 : 1;
}

void latching_key_on_keymap_set(uint8_t layer, uint8_t row, uint8_t col, uint16_t new_keycode) {
    if (layer >= LATCHING_KEY_MAX_LAYERS || row >= MATRIX_ROWS || col >= MATRIX_COLS) return;

    bool    changed = false;
    uint8_t i       = 0;
    while (i < latching_hdr.count) {
        latching_key_record_t *r = &latching_records[i];
        if (r->layer == layer && r->row == row && r->col == col) {
            bool remove = false;
            if (r->type == LATCH_ENTRY_KEY || r->type == LATCH_ENTRY_TURBO) {
                remove = !(IS_BASIC_KEYCODE(new_keycode) || IS_MODIFIER_KEYCODE(new_keycode) || IS_MOUSE_KEYCODE(new_keycode));
            } else if (r->type == LATCH_ENTRY_MACRO) {
                remove = !IS_MACRO_KEYCODE(new_keycode);
            } else {
                // Unknown or disabled type in list: remove it.
                remove = true;
            }

            if (remove) {
                /* remove by swapping last into this index and shrink count */
                latching_records[i] = latching_records[latching_hdr.count - 1];
                latching_hdr.count--;
                latching_key_map_set(layer, row, col, false);
                changed = true;
                /* re-check the swapped-in record at same index */
                continue;
            }
        }
        i++;
    }

    if (changed) {
        latching_key_save();
    }
}
