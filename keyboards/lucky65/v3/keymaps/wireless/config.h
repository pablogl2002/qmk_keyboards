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

/* ---------------------------------------------------------------
 * CH582F wireless module — UART3 on PC10 (TX) / PC11 (RX), AF7.
 * Pinout reverse-engineered from original_firmware.bin: the stock
 * firmware uses UART3 (0x40008400) with GPIOC pins 10/11 AF7.
 *--------------------------------------------------------------- */
#define UART_DRIVER         SD3
#define UART_TX_PIN         C10
#define UART_TX_PAL_MODE    7
#define UART_RX_PIN         C11
#define UART_RX_PAL_MODE    7

/* Wake only on keypress in STOP mode (wake on UART RX disabled to match
 * Bridge75 default). Flip if you want module events to wake the keyboard. */
#define LPWR_UART_WAKEUP_DISABLE

/* Optional: reset board on wake from deep sleep to avoid USB reinit races. */
/* #define WB32_WAKE_RESET_HACK */

/* Sleep timeout (5 min) and battery poll every 3 s (protocol default). */
#define LPWR_TIMEOUT        300000
#define WLS_INQUIRY_BAT_TIME 3000

/* 6KRO face for BT; protocol still sends the NKRO bitmap via 0xA2. */
#define WLS_KEYBOARD_REPORT_KEYS KEYBOARD_REPORT_KEYS

/* BLE advertising / 2.4G dongle identity strings. */
#define MD_BT1_NAME  "Lucky65 BT1"
#define MD_BT2_NAME  "Lucky65 BT2"
#define MD_BT3_NAME  "Lucky65 BT3"
#define MD_BT4_NAME  "Lucky65 BT4"
#define MD_BT5_NAME  "Lucky65 BT5"
#define MD_DONGLE_MANUFACTURER  "Lucky"
#define MD_DONGLE_PRODUCT       "Lucky65 Dongle"
