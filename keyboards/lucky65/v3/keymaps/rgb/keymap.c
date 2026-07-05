// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(
        KC_ESC,  KC_1,    KC_2,    KC_3,   KC_4,    KC_5,   KC_6,    KC_7,
        KC_8,    KC_9,    KC_0,    KC_MINS,KC_EQL,  KC_BSPC,KC_DEL,  KC_TAB,
        KC_Q,    KC_W,    KC_E,    KC_R,   KC_T,    KC_Y,   KC_U,    KC_I,
        KC_O,    KC_P,    KC_LBRC, KC_RBRC,KC_BSLS, KC_HOME,KC_CAPS, KC_A,
        KC_S,    KC_D,    KC_F,    KC_G,   KC_H,    KC_J,   KC_K,    KC_L,
        KC_SCLN, KC_QUOT, KC_BSLS, KC_ENT, KC_END,  KC_LSFT,         KC_Z,
        KC_X,    KC_C,    KC_V,    KC_B,   KC_N,    KC_M,   KC_COMM, KC_DOT,
        KC_SLSH, KC_RSFT, KC_UP,   KC_COMM,KC_LCTL, KC_LGUI,KC_LALT, KC_SPC,
        KC_SPC,  KC_SPC,  KC_MUTE, KC_RALT,KC_RALT, MO(1),  KC_LEFT, KC_DOWN,
        KC_RGHT
    ),
    [1] = LAYOUT(
        QK_BOOT, _______, _______, _______,_______, _______,_______, _______,
        _______, _______, _______, _______,_______, _______,_______, _______,
        _______, _______, _______, _______,_______, _______,_______, _______,
        _______, _______,_______, _______,_______, _______,_______, _______,
        _______, _______,_______, _______,_______, _______,_______, _______,
        _______, _______,_______, _______,_______, _______,         _______,
        _______, _______,_______, _______,_______, _______,_______,_______,
        _______, _______,_______, _______,_______, _______,_______, _______,
        _______, _______,_______, _______,_______, _______,KC_MPRV, KC_VOLD,
        KC_MNXT
    ),
};

#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [1] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
};
#endif

/**
 * @brief Force RGB Matrix defaults into EEPROM on first boot.
 *
 * Rationale:
 *   rgb_matrix_init() only calls eeconfig_update_rgb_matrix_default()
 *   when rgb_matrix_config.mode == 0.  If EEPROM carries stale data
 *   from a prior firmware (e.g. community lucky65v3 that bricks),
 *   mode may be non-zero and the defaults are never written.
 *
 *   By calling eeconfig_update_rgb_matrix_default() here — before the
 *   first rgb_matrix_task() runs — we ensure any corrupt EEPROM is
 *   overwritten with valid values (enable=1, mode=SOLID_COLOR, our
 *   hue/sat/val from config.h).
 *
 * Keyboard post-init is preferred over matrix_scan_user() because it
 * fires once during keyboard_init(), before the main loop starts.
 */
/**
 * @brief Power up the LED rail BEFORE ws2812_init() runs.
 *
 * Reverse-engineered from the original Lucky65 V3 firmware by disassembling
 * the stock binary and tracing the BSRR (bit-set/reset register) writes done
 * at startup. The original firmware toggles three pins with the classic
 * "reset-low then set-high" power-rail enable pattern:
 *
 *   PB1  →  low briefly, then high   (RGB_DRIVER_EN — main LED power enable)
 *   PA8  →  low briefly, then high   (POWER_DCDC_EN — boost converter)
 *   PA9  →  high                     (secondary enable, e.g. gate driver)
 *
 * None of these pins are in the matrix (matrix uses C0-C3, A6, B10-B14, A10,
 * C6-C9 for cols and A1-A4, C13 for rows), so setting them as static outputs
 * is safe and does not interfere with key scanning.
 *
 * This function runs during keyboard_pre_init() -> keyboard_pre_init_user(),
 * which fires BEFORE keyboard_init() -> rgb_matrix_init() -> ws2812_init().
 */
void keyboard_pre_init_user(void) {
    /* --- Enable PB1 (RGB_DRIVER_EN) ---
     * Original firmware: GPIOB->BSRR = 0x00020000 (RESET PB1 = drive low)
     *                    GPIOB->BSRR = 0x00000002 (SET PB1   = drive high)
     */
    gpio_set_pin_output(B1);
    gpio_write_pin_low(B1);
    wait_ms(2);
    gpio_write_pin_high(B1);

    /* --- Enable PA8 (POWER_DCDC_EN) ---
     * Original firmware: GPIOA->BSRR = 0x01000000 (RESET PA8 = drive low)
     *                    GPIOA->BSRR = 0x00000100 (SET PA8   = drive high)
     */
    gpio_set_pin_output(A8);
    gpio_write_pin_low(A8);
    wait_ms(2);
    gpio_write_pin_high(A8);

    /* --- Enable PA9 (secondary enable / gate driver) ---
     * Original firmware: GPIOA->BSRR = 0x00000200 (SET PA9 = drive high)
     * No reset pulse — driven high immediately after PA8.
     */
    gpio_set_pin_output(A9);
    gpio_write_pin_high(A9);

    /* Let the VLED rail stabilize before ws2812_init() runs */
    wait_ms(10);
}

void keyboard_post_init_user(void) {
    /* 1. Force defaults into EEPROM (overwrites stale/corrupt data) */
    eeconfig_update_rgb_matrix_default();

    /* 2. Ensure enable bit is set (default_ON may be overridden, but be explicit) */
    rgb_matrix_enable();

    /* 3. Ensure the first rendered frame uses our target mode/colour */
    rgb_matrix_mode(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_sethsv(RGB_MATRIX_DEFAULT_HUE, RGB_MATRIX_DEFAULT_SAT, RGB_MATRIX_DEFAULT_VAL);
    rgb_matrix_set_flags(RGB_MATRIX_DEFAULT_FLAGS);
}
