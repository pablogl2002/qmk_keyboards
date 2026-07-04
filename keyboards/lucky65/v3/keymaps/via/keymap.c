/* Copyright 2024 pegi
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include QMK_KEYBOARD_H

// Layer 0
// Layer 1
// Layer 2
// Layer 3
// Layer 4
const uint16_t PROGMEM keymaps[5][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(
        KC_ESC, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7,
        KC_8, KC_9, KC_0, KC_MINS, KC_EQL, KC_BSPC, KC_DEL, KC_TAB,
        KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I,
        KC_O, KC_P, KC_LBRC, KC_RBRC, KC_BSLS, KC_HOME, KC_CAPS, KC_A,
        KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L,
        KC_SCLN, KC_QUOT, KC_BSLS, KC_ENT, KC_END, KC_LSFT, KC_Z, KC_X,
        KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH,
        KC_RSFT, KC_UP, KC_COMM, KC_LCTL, KC_LGUI, KC_LALT, KC_SPC, KC_SPC,
        KC_SPC, KC_MUTE, KC_RALT, KC_RALT, MO(1), KC_LEFT, KC_DOWN, KC_RGHT
    ),
    [1] = LAYOUT(
        KC_GRV, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6, KC_F7,
        KC_F8, KC_F9, KC_F10, KC_F11, KC_F12, EE_CLR, _______, RM_TOGG,
        RM_HUEU, RM_HUED, RM_SATU, RM_SATD, RM_VALU, _______, _______, _______,
        _______, _______, _______, _______, RM_NEXT, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, RM_NEXT, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, RM_PREV, _______, _______, _______,
        MO(4), KC_VOLU, _______, RM_TOGG, GU_TOGG, GU_TOGG, RM_VALD, RM_VALD,
        RM_VALD, _______, _______, _______, _______, KC_MPRV, KC_VOLD, KC_MNXT
    ),
    [2] = LAYOUT(
        QK_GESC, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7,
        KC_8, KC_9, KC_0, KC_MINS, KC_EQL, KC_BSPC, KC_INS, KC_TAB,
        KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I,
        KC_O, KC_P, KC_LBRC, KC_RBRC, KC_BSLS, KC_DEL, KC_CAPS, KC_A,
        KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L,
        KC_SCLN, KC_QUOT, KC_BSLS, KC_ENT, KC_PGUP, KC_LSFT, KC_Z, KC_X,
        KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH,
        KC_RSFT, KC_UP, KC_PGDN, KC_LCTL, KC_LALT, KC_LGUI, KC_SPC, KC_SPC,
        KC_SPC, KC_MUTE, KC_RGUI, MO(3), KC_RCTL, KC_LEFT, KC_DOWN, KC_RGHT
    ),
    [3] = LAYOUT(
        EE_CLR, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6, KC_F7,
        KC_F8, KC_F9, KC_F10, KC_F11, KC_F12, EE_CLR, _______, KC_GRV,
        RM_HUEU, RM_HUED, RM_SATU, RM_SATD, RM_VALU, _______, _______, _______,
        _______, _______, _______, _______, RM_NEXT, _______, _______, _______,
        _______, RM_SPDU, _______, _______, KC_SCRL, KC_PAUS, KC_HOME, KC_END,
        _______, _______, RM_NEXT, RM_HUEU, _______, _______, _______, _______,
        _______, _______, _______, _______, RM_PREV, _______, _______, _______,
        MO(4), RM_VALU, RM_SPDD, RM_TOGG, _______, GU_TOGG, RM_VALD, RM_VALD,
        RM_VALD, _______, _______, _______, _______, RM_SPDD, RM_VALD, RM_SPDU
    ),
    [4] = LAYOUT(
        QK_BOOT, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______,
        _______, KC_NO, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, RM_NEXT,
        _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______
    ),
};

#ifdef ENCODER_MAP_ENABLE
const uint16_t PROGMEM encoder_map[5][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [1] = { ENCODER_CCW_CW(_______, _______) },
    [2] = { ENCODER_CCW_CW(_______, _______) },
    [3] = { ENCODER_CCW_CW(_______, _______) },
    [4] = { ENCODER_CCW_CW(_______, _______) },
};
#endif
