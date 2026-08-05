// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H

/* ============================================================
 * LED index sweep keymap.
 *
 * Purpose: discover the physical WS2812 chain order — which LED
 * index (0..79) lights which physical key / case LED. The physical
 * chain order does NOT match keyboard.json / g_led_config.
 *
 * Usage:
 *   1. Flash this keymap, then run:  qmk console
 *   2. Tap ANY key. The next LED index lights up (white); everything
 *      else stays off. Its index is printed on the console.
 *   3. Tap through the whole board, noting which physical position
 *      each printed index lights.
 *   4. Fn + Esc (or Fn + Home) restarts the sweep at index 0.
 *   5. Fn + Tab = QK_BOOT.
 *
 * LEDs 0..7   = case/indicator strip (start of the chain).
 * LEDs 8..79  = per-key LEDs.
 * ============================================================ */

enum led_index_keycodes { SWEEP_RST = SAFE_RANGE };

/* Currently swept LED index. 0xFF = nothing lit yet. */
static uint8_t s_sweep_led = 0xFF;

static void sweep_advance(void) {
    if (s_sweep_led == 0xFF) {
        s_sweep_led = 0;
    } else {
        s_sweep_led++;
        if (s_sweep_led >= RGB_MATRIX_LED_COUNT) {
            s_sweep_led = 0;
        }
    }
    uprintf("LED index: %d\n", s_sweep_led);
}

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

    /* Layer 0 — base. Every tap advances the sweep (see
     * process_record_user), keys still type normally. */
    [0] = LAYOUT(KC_ESC, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7, KC_8, KC_9, KC_0, KC_MINS, KC_EQL, KC_BSPC, KC_DEL, KC_TAB, KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_LBRC, KC_RBRC, KC_BSLS, KC_HOME, KC_CAPS, KC_A, KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L, KC_SCLN, KC_QUOT, KC_BSLS, KC_ENT, KC_END, KC_LSFT, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_RSFT, KC_UP, KC_NUBS, KC_LCTL, KC_LGUI, KC_LALT, KC_SPC, KC_SPC, KC_SPC, KC_MUTE, KC_RALT, KC_RALT, MO(1), KC_LEFT, KC_DOWN, KC_RGHT),

    /* Layer 1 — Fn. Esc/Home restart the sweep; Tab = bootloader. */
    [1] = LAYOUT(SWEEP_RST, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, QK_BOOT, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, SWEEP_RST, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______),
};

#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)}, [1] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)},
};
#endif

/* ============================================================
 * g_led_config override — 80 LEDs (8 indicators + 72 keys).
 * Indices 0..7 = case/indicator strip. 8..79 = per-key LEDs.
 * ============================================================ */
#ifdef RGB_MATRIX_ENABLE
led_config_t g_led_config = {
    {
        /* matrix_co */
        {8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22},
        {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37},
        {38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52},
        {53, NO_LED, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66},
        {67, 68, 69, NO_LED, 70, 71, NO_LED, 72, 73, 74, 75, 76, 77, 78, 79},
    },
    {
        /* point */
        {224, 64}, {224, 80}, {224, 96}, {224, 112}, {224, 128}, {224, 144}, {224, 160}, {224, 176}, {0, 0}, {16, 0}, {32, 0}, {48, 0}, {64, 0}, {80, 0}, {96, 0}, {112, 0}, {128, 0}, {144, 0}, {160, 0}, {176, 0}, {192, 0}, {208, 0}, {240, 0}, {0, 16}, {24, 16}, {40, 16}, {56, 16}, {72, 16}, {88, 16}, {104, 16}, {120, 16}, {136, 16}, {152, 16}, {168, 16}, {184, 16}, {200, 16}, {216, 16}, {240, 16}, {0, 32}, {28, 32}, {44, 32}, {60, 32}, {76, 32}, {92, 32}, {108, 32}, {124, 32}, {140, 32}, {156, 32}, {172, 32}, {188, 32}, {204, 32}, {220, 32}, {244, 32}, {0, 48}, {44, 48}, {60, 48}, {76, 48}, {92, 48}, {108, 48}, {124, 48}, {140, 48}, {156, 48}, {172, 48}, {188, 48}, {204, 48}, {220, 48}, {236, 48}, {0, 64}, {20, 64}, {40, 64}, {60, 64}, {80, 64}, {100, 64}, {120, 64}, {136, 64}, {152, 64}, {168, 64}, {184, 64}, {200, 64}, {216, 64},
    },
    {
        /* flags */
        2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    },
};
#endif

/* ============================================================
 * Render — light only the swept index white, everything else off.
 * ============================================================ */
bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    for (uint8_t i = led_min; i < led_max; i++) {
        if (s_sweep_led != 0xFF && i == s_sweep_led) {
            rgb_matrix_set_color(i, 255, 255, 255);
        } else {
            rgb_matrix_set_color(i, 0, 0, 0);
        }
    }
    return true;
}

/* ============================================================
 * process_record_user — each tap advances the sweep and prints
 * the newly lit LED index. SWEEP_RST consumes the tap to reset.
 * ============================================================ */
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) {
        if (keycode == SWEEP_RST) {
            s_sweep_led = 0xFF;
            uprintf("LED sweep reset (nothing lit)\n");
            return false;
        }
        sweep_advance();
    }
    return true;
}

/* ============================================================
 * PA8 = LED rail power enable, PA9 = secondary gate driver.
 * Reverse-engineered from the stock Lucky65 V3 firmware via
 * BSRR writes. Runs before ws2812_init() so the rail is up.
 * ============================================================ */
void keyboard_pre_init_user(void) {
    gpio_set_pin_output(A8);
    gpio_write_pin_low(A8);
    wait_ms(2);
    gpio_write_pin_high(A8);

    gpio_set_pin_output(A9);
    gpio_write_pin_high(A9);

    wait_ms(10);
}

void keyboard_post_init_user(void) {
    /* Force RGB defaults: SOLID_COLOR with HSV 0/0/0 — every LED starts
     * black. The indicator hook paints only the swept index each frame. */
    eeconfig_update_rgb_matrix_default();
    rgb_matrix_enable();
    rgb_matrix_mode(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_sethsv(0, 0, 0);
    rgb_matrix_set_flags(LED_FLAG_ALL);
}
