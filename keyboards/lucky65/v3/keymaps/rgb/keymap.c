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
