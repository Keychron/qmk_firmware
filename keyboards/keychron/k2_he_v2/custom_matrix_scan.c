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

#include "stdint.h"
#include "hal.h"
#include "gpio.h"
#include "quantum.h"
#include "analog_matrix.h"
#include "debounce.h"
#include "lpm.h"
#include "transport.h"

#define ANALOG_MATRIX_COL_PIN_COUNT MATRIX_COLS
#define ANALOG_MATRIX_COL_PINS MATRIX_COL_PINS

#define ANALOG_MATRIX_WAKEUP_LEVEL 0

// Each ADC conversion only reads one group (6 channels) instead of all 12,
// cutting conversion time in half. SQR registers are switched at col 0/8 boundary.
#define ADC_CHANNELS_PER_GROUP (ADC_PIN_COUNT / 2)
#define ADC_GRP_NUM_CHANNELS ADC_CHANNELS_PER_GROUP
#define ADC_GRP_BUF_DEPTH 1

extern keypos_t           matrix_map[ADC_PIN_COUNT][16];
extern const matrix_row_t analog_matrix_mask[];
extern matrix_row_t       raw_matrix[MATRIX_ROWS];
extern matrix_row_t       matrix[MATRIX_ROWS];
matrix_row_t              analog_raw_matrix[MATRIX_ROWS];
matrix_row_t              changed_matrix[MATRIX_ROWS];

pin_t        adc_pins[ADC_PIN_COUNT]               = ADC_PINS;
pin_t        col_pins[ANALOG_MATRIX_COL_PIN_COUNT] = ANALOG_MATRIX_COL_PINS;
matrix_row_t matrix_mask[MATRIX_ROWS];

static adcsample_t samples[ADC_GRP_NUM_CHANNELS * ADC_GRP_BUF_DEPTH];

matrix_row_t        virtual_matrix[MATRIX_ROWS] = {0};
extern matrix_row_t game_controller_matrix[MATRIX_ROWS];
extern matrix_row_t okmc_matrix[MATRIX_ROWS];
#ifdef ANALOG_REPEAT_ENABLE
extern matrix_row_t repeat_matrix[MATRIX_ROWS];
#endif

static bool matrix_changed;

static uint32_t sqr_col_0_to_7[3]  = {0, 0, 0};
static uint32_t sqr_col_8_to_16[3] = {0, 0, 0};

static void adcerrorcallback(ADCDriver *adcp, adcerror_t err) {
    dprintf("err\r\n");

    (void)adcp;
    (void)err;
}

ADCConversionGroup adcgrpcfg = {
    FALSE,
    ADC_GRP_NUM_CHANNELS,
    NULL,
    adcerrorcallback,
    0,               /* CR1 */
    ADC_CR2_SWSTART, /* CR2 */
    0,               /* SMPR1*/
    0,               /* SMPR2 */
    0,               /* HTR */
    0,               /* LTR */
    0,               /* SQR1 */
    0,               /* SQR2 */
    0                /* SQR3 */
};

uint8_t pinToAdcChn(pin_t pin) {
    switch (pin) {
        case A0:
            return ADC_CHANNEL_IN0;
        case A1:
            return ADC_CHANNEL_IN1;
        case A2:
            return ADC_CHANNEL_IN2;
        case A3:
            return ADC_CHANNEL_IN3;
        case A4:
            return ADC_CHANNEL_IN4;
        case A5:
            return ADC_CHANNEL_IN5;
        case A6:
            return ADC_CHANNEL_IN6;
        case A7:
            return ADC_CHANNEL_IN7;
        case B0:
            return ADC_CHANNEL_IN8;
        case B1:
            return ADC_CHANNEL_IN9;
        case C0:
            return ADC_CHANNEL_IN10;
        case C1:
            return ADC_CHANNEL_IN11;
        case C2:
            return ADC_CHANNEL_IN12;
        case C3:
            return ADC_CHANNEL_IN13;
        case C4:
            return ADC_CHANNEL_IN14;
        case C5:
            return ADC_CHANNEL_IN15;
    }

    return 0xFF;
}

void matrix_adc_init(void) {
    uint32_t smpr[2] = {0, 0};
    uint8_t  chn;
    uint8_t  chn_cnt_a = 0;
    uint8_t  chn_cnt_b = 0;

    for (uint8_t x = 0; x < ADC_PIN_COUNT; x++) {
        if (adc_pins[x] != NO_PIN) {
            palSetLineMode(adc_pins[x], PAL_MODE_INPUT_ANALOG);
            palWriteLine(adc_pins[x], 0);

            chn = pinToAdcChn(adc_pins[x]);
            if (chn < 0xFF) {
                if (chn > 9)
                    smpr[0] |= ADC_SAMPLE_56 << ((chn - 10) * 3);
                else
                    smpr[1] |= ADC_SAMPLE_56 << (chn * 3);

                // Split ADC channels into two independent SQR groups
                if (x < ADC_CHANNELS_PER_GROUP) {
                    sqr_col_0_to_7[chn_cnt_a / 6] |= chn << ((chn_cnt_a % 6) * 5);
                    chn_cnt_a++;
                } else {
                    sqr_col_8_to_16[chn_cnt_b / 6] |= chn << ((chn_cnt_b % 6) * 5);
                    chn_cnt_b++;
                }
            }
        }
    }

    adcgrpcfg.smpr1 = smpr[0];
    adcgrpcfg.smpr2 = smpr[1];

    // Initialize with Group A (col 0~7) sequence
    adcgrpcfg.sqr3 = sqr_col_0_to_7[0];
    adcgrpcfg.sqr2 = sqr_col_0_to_7[1];
    adcgrpcfg.sqr1 = sqr_col_0_to_7[2];

    SYSCFG->PMC |= SYSCFG_PMC_ADC1DC2;
}

void select_mux_channel(uint8_t channel) {
    gpio_write_pin(MUX_BIT0_PIN, channel & (0x01 << 0));
    gpio_write_pin(MUX_BIT1_PIN, channel & (0x01 << 1));
    gpio_write_pin(MUX_BIT2_PIN, channel & (0x01 << 2));
    // gpio_write_pin(MUX_BIT3_PIN, channel & (0x01 << 3));
}

static inline void shifter_delay(uint16_t n) {
    while (n-- > 0) {
        asm volatile("nop" ::: "memory");
    }
}

static void HC164_output(uint16_t data, bool bit_flag) {
    uint8_t n = 50;

    ATOMIC_BLOCK_FORCEON {
        for (uint8_t i = 0; i < MATRIX_COLS; i++) {
            if (data & 0x1) {
                gpio_write_pin_high(HC164_DS);
            } else {
                gpio_write_pin_low(HC164_DS);
            }
            shifter_delay(n);
            gpio_write_pin_high(HC164_CP);
            shifter_delay(n);
            gpio_write_pin_low(HC164_CP);
            shifter_delay(n);
            if (bit_flag) {
                break;
            } else {
                data = data >> 1;
            }
        }
    }
}

static bool select_col(uint8_t shift) {
    if (shift == 0) {
        HC164_output(0x8080, false); // Select Col 0 and Col 8
        wait_us(75);
    }

    // Select MUX channel
    if (shift < 8) {
        select_mux_channel(shift);
    } else {
        select_mux_channel(shift - 8);
    }

    return true;
}

static void unselect_col(uint8_t col) {
    HC164_output(0x00, true);
    return;
}

void select_all_cols(void) {}

static void unselect_cols(void) {}

void matrix_read_rows_on_col(uint8_t current_col) {
    // Select col
    if (!select_col(current_col)) { // select col
        return;
    }
    // Switch ADC channel group at group boundaries
    if (current_col == 0) {
        adcgrpcfg.sqr3 = sqr_col_0_to_7[0];
        adcgrpcfg.sqr2 = sqr_col_0_to_7[1];
        adcgrpcfg.sqr1 = sqr_col_0_to_7[2];
    } else if (current_col == 8) {
        adcgrpcfg.sqr3 = sqr_col_8_to_16[0];
        adcgrpcfg.sqr2 = sqr_col_8_to_16[1];
        adcgrpcfg.sqr1 = sqr_col_8_to_16[2];
    }

#ifdef ANALOG_MATRIX_POWER_PIN
    wait_us(current_col == 0 ? 100 : 150);
#else
    wait_us(100);
#endif

    uint8_t  debouce_times   = ANALOG_DEBOUCE_TIME;
    uint32_t first_row_state = 0, recheck_row_state = 0;
    bool     changed = false;

    do {
        adcConvert(&ADCD1, &adcgrpcfg, samples, ADC_GRP_BUF_DEPTH);

        matrix_row_t row_mask = 0x01 << current_col;

        for (uint8_t row_index = 0; row_index < MATRIX_ROWS; row_index++) {
            if ((analog_matrix_mask[row_index] & row_mask) == 0) { // Skip if this col is not used for this row
                continue;
            }
            // Each group converts only 6 channels -> always samples[row_index]
            update_raw_value(row_index, current_col, samples[row_index]);

            bool pressed = analog_matrix_get_key_state(row_index, current_col);

            if (pressed) { // Key press detected
                if ((analog_raw_matrix[row_index] & row_mask) == 0) {
                    changed = true;
                }

                if (debouce_times == ANALOG_DEBOUCE_TIME) {
                    first_row_state |= (0x01 << row_index);
                } else {
                    recheck_row_state |= (0x01 << row_index);
                }
            } else if (analog_raw_matrix[row_index] & (0x01 << current_col)) {
                // Key release detected
                changed = true;

                // Update the matrix state
                analog_raw_matrix[row_index] &= ~(0x01 << current_col);
                changed_matrix[row_index] |= (0x01 << current_col);
            }
        }

        // Compare the complete row state after processing all rows to avoid
        // intermediate mismatches that could break multi-key combinations in the same column.
        if (debouce_times != ANALOG_DEBOUCE_TIME) {
            if (first_row_state != recheck_row_state) {
                changed = false;
            } else if (debouce_times == 1) {
                // Debounce confirmed; update the matrix state
                for (uint8_t ri = 0; ri < MATRIX_ROWS; ri++) {
                    if (recheck_row_state & (0x01 << ri)) {
                        analog_raw_matrix[ri] |= (0x01 << current_col);
                        changed_matrix[ri] |= (0x01 << current_col);
                    }
                }
            }
            recheck_row_state = 0; // Reset each iteration so the next comparison is independent
        }

    } while (--debouce_times && changed);

    // Unselect col
    unselect_col(current_col);
}

void matrix_init_custom(void) {
    dprintf("matrix_init_custom\r\n");

    gpio_set_pin_output_push_pull(ANALOG_MATRIX_POWER_PIN);
    gpio_write_pin(ANALOG_MATRIX_POWER_PIN, ANALOG_MATRIX_POWER_ENABLE_LEVEL);
    gpio_set_pin_input_high(ANALOG_MATRIX_WAKEUP_PIN);

    // Wait for the boost DC/DC converter to stabilize; otherwise, HC164 control may fail.
    wait_ms(5);

    gpio_set_pin_output_push_pull(HC164_DS);
    gpio_set_pin_output_push_pull(HC164_CP);
    gpio_write_pin_low(HC164_CP);
    gpio_set_pin_output_push_pull(HC164_MR);
    gpio_write_pin_high(HC164_MR);

    shifter_delay(300);
    HC164_output(0xffff, false); // Select all columns

    gpio_set_pin_output_push_pull(MUX_BIT0_PIN);
    gpio_set_pin_output_push_pull(MUX_BIT1_PIN);
    gpio_set_pin_output_push_pull(MUX_BIT2_PIN);

    matrix_adc_init();

#ifdef ENCODER_SWITCH_PIN
    gpio_set_pin_input_high(ENCODER_SWITCH_PIN);
#endif
    unselect_cols();
    adcStart(&ADCD1, NULL);

    // The first ADC reading may be abnormal, so perform invalid scans to discard it.
    for (uint8_t i = 0; i < 5; i++)
        for (uint8_t col = 0; col < ANALOG_MATRIX_COL_PIN_COUNT; col++) {
            matrix_read_rows_on_col(col);
        }

    for (uint8_t i = 0; i < MATRIX_ROWS; i++) {
        analog_raw_matrix[i] = 0;
        changed_matrix[i]    = 0;
    }

    analog_matrix_init();
}

__attribute__((weak)) void matrix_scan_start(void) {}
__attribute__((weak)) void matrix_scan_finish(void) {}

bool matrix_scan_custom(matrix_row_t current_matrix[]) {
    matrix_row_t last_raw_matrix[MATRIX_ROWS];

    memcpy(last_raw_matrix, raw_matrix, sizeof(raw_matrix));
    memcpy(virtual_matrix, matrix, sizeof(matrix));
    memset(changed_matrix, 0, sizeof(changed_matrix));
    matrix_changed = false;

    matrix_scan_start();
    // Set col, read rows
    for (uint8_t col = 0; col < MATRIX_COLS; col++) {
        matrix_read_rows_on_col(col);
    }
    matrix_scan_finish();

    analog_matrix_task();

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        raw_matrix[row] &= analog_matrix_mask[row];
    }

    bool changed = memcmp(raw_matrix, last_raw_matrix, sizeof(last_raw_matrix)) != 0;

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        virtual_matrix[row] |= (game_controller_matrix[row] | okmc_matrix[row]
#ifdef ANALOG_REPEAT_ENABLE
                                | repeat_matrix[row]
#endif
        );
    }

    matrix_scan_kb();

    return matrix_changed | changed;
}

void matrix_enter_low_power(void) {
    adcStop(&ADCD1);

    setPinInputLow(HC164_DS);
    setPinInputLow(HC164_CP);
    setPinInputLow(HC164_MR);
    gpio_write_pin(ANALOG_MATRIX_POWER_PIN, !ANALOG_MATRIX_POWER_ENABLE_LEVEL);
    palEnableLineEvent(ANALOG_MATRIX_WAKEUP_PIN, PAL_EVENT_MODE_FALLING_EDGE);

    // Set all row to input low
    pin_t pins_row[ADC_PIN_COUNT] = ADC_PINS;
    for (uint8_t x = 0; x < ADC_PIN_COUNT; x++) {
        if (pins_row[x] != NO_PIN) {
            setPinInputLow(pins_row[x]);
        }
    }
    gpio_write_pin(MUX_BIT0_PIN, 0);
    gpio_write_pin(MUX_BIT1_PIN, 0);
    gpio_write_pin(MUX_BIT2_PIN, 0);
}

// Repeat keys only show up in virtual_matrix, never in matrix
bool usb_suspend_wakeup_condition_kb(void) {
    matrix_power_up();
    matrix_scan();
    matrix_power_down();

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        if (virtual_matrix[row]) return true;
    }

    return false;
}
