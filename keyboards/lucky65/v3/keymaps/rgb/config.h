// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#define RGB_MATRIX_DEFAULT_ON true
#define RGB_MATRIX_DEFAULT_MODE RGB_MATRIX_SOLID_COLOR
#define RGB_MATRIX_DEFAULT_HUE 170
#define RGB_MATRIX_DEFAULT_SAT 255
#define RGB_MATRIX_DEFAULT_VAL 180
#define RGB_MATRIX_DEFAULT_SPD 0
#define RGB_MATRIX_DEFAULT_FLAGS LED_FLAG_ALL
#define RGB_MATRIX_LED_COUNT 72

/* SPI WS2812 — SPIM2 on PB15.
 * Divisor 24 = 3 MHz (72 MHz APB2 / 24). Matches the original Lucky65 V3
 * firmware. The WB32 BAUDR register accepts any 16-bit integer divisor.
 * WS2812_SPI_MOSI_PAL_MODE defaults to 5 (datasheet AF5 = SPIM2_MOSI).
 */
#define WS2812_SPI_DRIVER SPIDM2
#define WS2812_SPI_DIVISOR 24

/* Turn RGB off when the USB host suspends the bus. */
#define RGB_DISABLE_WHEN_USB_SUSPENDED
