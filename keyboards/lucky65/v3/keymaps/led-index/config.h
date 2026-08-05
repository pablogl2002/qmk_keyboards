// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

/* All LEDs off by default; the sweep hook paints the single swept
 * index each frame. */
#define RGB_MATRIX_DEFAULT_ON true
#define RGB_MATRIX_DEFAULT_MODE RGB_MATRIX_SOLID_COLOR
#define RGB_MATRIX_DEFAULT_HUE 0
#define RGB_MATRIX_DEFAULT_SAT 0
#define RGB_MATRIX_DEFAULT_VAL 0
#define RGB_MATRIX_DEFAULT_SPD 0
#define RGB_MATRIX_DEFAULT_FLAGS LED_FLAG_ALL

/* 80 LEDs on the WS2812 chain: the 8 case/battery indicator LEDs sit at
 * the START of the chain (indices 0-7), followed by the 72 per-key LEDs
 * (indices 8-79). This overrides the 72-LED keyboard.json mapping, which
 * does not model the indicators. See keymap.c's g_led_config override. */
#undef RGB_MATRIX_LED_COUNT
#define RGB_MATRIX_LED_COUNT 80

/* SPI WS2812 — SPIM2 on PB15.
 * Divisor 24 = 3 MHz (72 MHz APB2 / 24). Matches the original Lucky65 V3
 * firmware. The WB32 BAUDR register accepts any 16-bit integer divisor.
 * WS2812_SPI_MOSI_PAL_MODE defaults to 5 (datasheet AF5 = SPIM2_MOSI).
 */
#define WS2812_SPI_DRIVER SPIDM2
#define WS2812_SPI_DIVISOR 24

/* Turn RGB off when the USB host suspends the bus. */
#define RGB_DISABLE_WHEN_USB_SUSPENDED
