// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#define RGB_MATRIX_DEFAULT_ON true
#define RGB_MATRIX_DEFAULT_MODE RGB_MATRIX_SOLID_COLOR
#define RGB_MATRIX_DEFAULT_HUE 0
#define RGB_MATRIX_DEFAULT_SAT 0
#define RGB_MATRIX_DEFAULT_VAL 0
#define RGB_MATRIX_DEFAULT_SPD 0
#define RGB_MATRIX_DEFAULT_FLAGS LED_FLAG_ALL

/* 82 LEDs on the WS2812 chain: the 8 case/battery indicator LEDs sit at
 * the START of the chain (indices 0-7), followed by 74 main-area LEDs
 * (indices 8-81: 71 per-key + 3 below-switch at 23/54/59). The physical
 * chain order does not match keyboard.json. See keymap.c's corrected
 * g_led_config and the swept mapping in readme.md. */
#undef RGB_MATRIX_LED_COUNT
#define RGB_MATRIX_LED_COUNT 82

/* Battery indicator LEDs (indices into g_led_config). */
#define BAT_INDICATOR_LED_COUNT 8
#define BAT_INDICATOR_LED_BEGIN 0

/* Stock charge-detect pins, reverse-engineered from the original firmware
 * (FUN_08005a84 reads GPIOA IDR bits 7 and 15):
 *   PA7  (charge present): cable/charger detection
 *   PA15 (charge done):    charge-complete status, pulled up
 * These pins are unused by the V3 matrix/encoder/WS2812. */
#define BAT_CHARGE_PRESENT_PIN A7
#define BAT_CHARGE_DONE_PIN A15

/* Battery level color bands (percent) — see keymap.c renderer. */
#define BAT_LEVEL_FULL 100
#define BAT_LEVEL_OK_BOUND 30
#define BAT_LEVEL_WARN_BOUND 10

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
#define UART_DRIVER SD3
#define UART_TX_PIN C10
#define UART_TX_PAL_MODE 7
#define UART_RX_PIN C11
#define UART_RX_PAL_MODE 7

/* Stock parity: allow PC11 UART RX and PA7 charger-detect to wake STOP mode
 * (keypress wake is still handled by the matrix, and is disabled for the
 * low-battery shutdown path in keymap.c). */

/* Optional: reset board on wake from deep sleep to avoid USB reinit races. */
/* #define WB32_WAKE_RESET_HACK */

/* Sleep timeout (5 min). Battery polling is driven at 1 Hz by the my-lucky
 * keymap task; suppress the shared wireless_task 3 s poll so it does not
 * duplicate frames or starve on smsg_is_busy(). */
#define LPWR_TIMEOUT 300000
#define WLS_INQUIRY_BAT_TIME 0xFFFFFFFFu
#define BATTERY_SAMPLE_INTERVAL 1000

/* 6KRO face for BT; protocol still sends the NKRO bitmap via 0xA2. */
#define WLS_KEYBOARD_REPORT_KEYS KEYBOARD_REPORT_KEYS

/* BLE advertising / 2.4G dongle identity strings — stock Lucky65 V3 names. */
#define MD_BT1_NAME "Lucky65 V3 BT-1"
#define MD_BT2_NAME "Lucky65 V3 BT-2"
#define MD_BT3_NAME "Lucky65 V3 BT-3"
#define MD_BT4_NAME "Lucky65 V3 BT4"
#define MD_BT5_NAME "Lucky65 V3 BT5"
#define MD_DONGLE_MANUFACTURER "LEKU"
#define MD_DONGLE_PRODUCT "Lucky65 V3 2.4G"
