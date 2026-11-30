/* Copyright 2025 ~ 2026 @ Keychron (https://www.keychron.com)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <string.h>
#include "quantum.h"
#include "keychron_raw_hid.h"
#include "keymap_introspection.h"

#ifdef DYNAMIC_KEYMAP_ENABLE
bool keymap_reset(uint8_t layer_mask, uint8_t encoder_mask, uint32_t row[]) {
    for (int layer = 0; layer < DYNAMIC_KEYMAP_LAYER_COUNT; layer++) {
        if (!(layer_mask & (0x01 << layer))) {
            continue; // Skip layers that are not set
        }

        for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
            for (uint8_t c = 0; c < MATRIX_COLS; c++) {
                if (row[r] & (0x01 << c)) {
                    dynamic_keymap_set_keycode(layer, r, c, keycode_at_keymap_location_raw(layer, r, c));
                }
            }
        }

#    ifdef ENCODER_MAP_ENABLE
        for (uint8_t i = 0; i < NUM_ENCODERS; i++) {
            if (!(encoder_mask & (0x01 << i))) {
                continue; // Skip encoders that are not set
            }

            dynamic_keymap_set_encoder(layer, i, true, keycode_at_encodermap_location_raw(layer, i, true));
            dynamic_keymap_set_encoder(layer, i, false, keycode_at_encodermap_location_raw(layer, i, false));
        }
#    endif // ENCODER_MAP_ENABLE
    }

    return true;
}

void keymap_reset_rx(uint8_t *data, uint8_t length) {
    if (data[0] != KC_MISC_CMD_GROUP) return;

    uint8_t cmd = data[1];
    switch (cmd) {
        case KEYMAP_RESET:
            uint8_t  layer_mask            = data[2];
            uint8_t  encoder_mask          = data[3];
            uint32_t row_mask[MATRIX_ROWS] = {0};
            for (uint8_t i = 0, j = 4; i < MATRIX_ROWS && j + 3 <= length; i++, j += 3) {
                memcpy(&row_mask[i], &data[j], 3);
            }

            data[2] = keymap_reset(layer_mask, encoder_mask, row_mask) ? 0 : 1;
            break;

        default:
            data[0] = 0xFF;
            break;
    }
}
#endif
