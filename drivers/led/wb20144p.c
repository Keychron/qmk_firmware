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

#include "wb20144p.h"
#include "spi_master.h"
#include "wait.h"
#include <string.h>

/*
 * Frame format (per driver chip):
 *   Bytes  0- 7 : 8-byte header  (0xAA sync + control registers)
 *   Bytes  8-151: 144 grayscale bytes  [grid_row * SEG_NUM + seg_col]
 *   Byte     152: 1-byte inverted checksum
 *
 * After all driver frames: 1-byte 0x00 cascade terminator.
 *
 * Sleep mode: shutdown sends wb20144p_hdr_sleep (0xA5) with all-zero gray
 * data; exit_shutdown re-sends wb20144p_hdr_normal (0xFD) with all-zero gray
 * data. The whole cascade chain is transmitted in ONE continuous SPI burst.
 *
 * CS pin: WB20144P has no hardware CS; WB20144P_CS_PIN is a dummy GPIO
 * held low for the duration of the full SPI transmission.
 */

#define CFG_INDEX 4 /* Index of the control register byte in the header */
#define CFG_NORMAL 0xF7
#define CFG_SLEEP 0xA5
#define CFG_SLEEP_CASCADE_OFF 0xA1

/* Frame header */
static const uint8_t wb20144p_hdr[11] = {0xAA, 0x00, 0x07, 0xE8, 0x00, WB20144P_CURRENT_GAIN_RED, WB20144P_CURRENT_GAIN_GREEN, WB20144P_CURRENT_GAIN_BLUE, 0x00, 0x00, 0x00};

/* Cascade TX buffer: each chip = 8B header + 144B gray + 1B checksum,
 * followed by a single 0x00 trailer for the whole chain. The entire chain
 * must be pushed in ONE continuous SPI burst. */
#define WB20144P_PER_CHIP_LEN (11U + WB20144P_FRAME_SIZE + 1U)
#define WB20144P_TX_FRAME_LEN (WB20144P_DRIVER_COUNT * WB20144P_PER_CHIP_LEN + 1U)

/* Per-driver 144-byte grayscale framebuffer stored flat as [GRID_NUM][SEG_NUM] */
uint8_t     g_framebuffer[WB20144P_DRIVER_COUNT][WB20144P_FRAME_SIZE];
static bool g_framebuffer_dirty = false;

/* Checksum accumulation seed */
static uint8_t hdr_seed;

/* --------------------------------------------------------------------------
 * Internal helpers
 * -------------------------------------------------------------------------- */

static uint8_t g_tx_buf[WB20144P_TX_FRAME_LEN];

/* Build the full cascade frame and push it in one continuous SPI burst.
 * When zero_gray is true the grayscale section is forced to all-zero;
 * otherwise it carries the per-driver framebuffer.
 * checksum_seed is the hardware-verified initial accumulator value. */
static void wb20144p_build_and_send(const uint8_t *header, uint8_t cfg_bye, bool zero_gray) {
    uint16_t idx = 0;

    for (uint8_t d = 0; d < WB20144P_DRIVER_COUNT; d++) {
        /* 11-byte configuration header */
        memcpy(&g_tx_buf[idx], header, 11);
        g_tx_buf[idx + CFG_INDEX] = cfg_bye;
        idx += 11;

        /* 144-byte grayscale data */
        if (zero_gray) {
            memset(&g_tx_buf[idx], 0, WB20144P_FRAME_SIZE);
        } else {
            memcpy(&g_tx_buf[idx], g_framebuffer[d], WB20144P_FRAME_SIZE);
        }

        /* Checksum: ~(seed + sum of gray data) */
        uint8_t chk = hdr_seed + cfg_bye;
        for (uint16_t i = 0; i < WB20144P_FRAME_SIZE; i++) {
            chk += g_tx_buf[idx + i];
        }
        chk = ~chk;

        idx += WB20144P_FRAME_SIZE;
        g_tx_buf[idx++] = chk;
    }

    /* Single 0x00 trailer for the whole chain */
    g_tx_buf[idx++] = 0x00;

    if (!spi_start(WB20144P_CS_PIN, false, WB20144P_SPI_MODE, WB20144P_SPI_DIVISOR)) return;
    spi_transmit(g_tx_buf, idx);
    spi_stop();
}

/* --------------------------------------------------------------------------
 * Public API
 * -------------------------------------------------------------------------- */

void wb20144p_init_drivers(void) {
#if defined(WB20144P_SHUTDOWN_PIN)
    setPinOutput(WB20144P_SHUTDOWN_PIN);
    writePin(WB20144P_SHUTDOWN_PIN, WB20144P_SHUTDOWN_PIN_ON_STATE);
#endif

    spi_init();

    memset(g_framebuffer, 0, sizeof(g_framebuffer));
    g_framebuffer_dirty = false;

    /* Calculate checksum seeds for each header type */
    hdr_seed = 0;
    for (uint16_t i = 0; i < 8; i++) {
        hdr_seed += wb20144p_hdr[i];
    }
}

void wb20144p_set_color(int index, uint8_t red, uint8_t green, uint8_t blue) {
    if (index < 0 || index >= WB20144P_LED_COUNT) return;

    wb20144p_led_t led;
    memcpy_P(&led, &g_wb20144p_leds[index], sizeof(led));

    g_framebuffer[led.driver][led.r] = red;
    g_framebuffer[led.driver][led.g] = green;
    g_framebuffer[led.driver][led.b] = blue;
    g_framebuffer_dirty              = true;
}

void wb20144p_set_color_all(uint8_t red, uint8_t green, uint8_t blue) {
    for (int i = 0; i < WB20144P_LED_COUNT; i++) {
        wb20144p_set_color(i, red, green, blue);
    }
}

float wb20144p_get_total_duty_ratio(void) {
    uint32_t total = 0;
    for (uint8_t i = 0; i < WB20144P_DRIVER_COUNT; i++)
        for (uint16_t j = 0; j < WB20144P_FRAME_SIZE; j++)
            total += g_framebuffer[i][j];

    return (float)total / (0xFF * 3 * WB20144P_LED_COUNT);
}

void wb20144p_flush(void) {
    if (!g_framebuffer_dirty) return;

    /* Normal refresh always uses normal-mode frames (even when all gray
     * values are zero), so the cascade path stays alive. */
    wb20144p_build_and_send(wb20144p_hdr, CFG_NORMAL, false);
    g_framebuffer_dirty = false;
}

void wb20144p_shutdown(void) {
#if defined(WB20144P_SHUTDOWN_PIN)
    writePin(WB20144P_SHUTDOWN_PIN, !WB20144P_SHUTDOWN_PIN_ON_STATE);
#else
    memset(g_framebuffer, 0, sizeof(g_framebuffer));

    wait_ms(1);
    wb20144p_build_and_send(wb20144p_hdr, CFG_SLEEP, true);

    /* Settle so the first chip processes its sleep frame before the chain off */
    wait_ms(1);
    wb20144p_build_and_send(wb20144p_hdr, CFG_SLEEP_CASCADE_OFF, true);

    g_framebuffer_dirty = false;
#endif
}

void wb20144p_exit_shutdown(void) {
#if defined(WB20144P_SHUTDOWN_PIN)
    writePin(WB20144P_SHUTDOWN_PIN, WB20144P_SHUTDOWN_PIN_ON_STATE);
#endif
}
