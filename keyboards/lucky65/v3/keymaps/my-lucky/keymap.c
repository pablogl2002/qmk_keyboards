// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "wireless.h"

/* ============================================================
 * User keycodes — based on the my-lucky2 VIA layout.
 *
 *   CUSTOM(n) in VIA JSON -> QMK keycode in this file:
 *     0..6   -> LK_OUT_USB / LK_OUT_BT1..5 / LK_OUT_2G4
 *     7      -> LK_PAIR   (WPAIR)
 *     8      -> LK_UNPAIR (WUNPAIR)
 *     9, 10  -> LK_BAT    (battery level inquiry)
 *     11     -> EE_CLR
 *     12     -> LK_MACSWITCH (toggle Win/Mac base layer)
 *     13     -> QK_BOOT
 *     19     -> KC_MUTE
 *     64..70 -> LK_OUT_USB / LK_OUT_BT1..5 / LK_OUT_2G4
 *
 * Keys are listed in LAYOUT macro order, one source line per
 * physical matrix row (15 / 15 / 15 / 14 / 13 = 72 keys).
 * ============================================================ */
enum lucky65_v3_user_keycodes { LK_OUT_USB = SAFE_RANGE, LK_OUT_BT1, LK_OUT_BT2, LK_OUT_BT3, LK_OUT_BT4, LK_OUT_BT5, LK_OUT_2G4, LK_PAIR, LK_UNPAIR, LK_BAT, LK_MACSWITCH };

static void switch_devs(uint8_t new_devs, bool reset) {
    wireless_devs_change(wireless_get_current_devs(), new_devs, reset);
}

static inline uint8_t dev_for_keycode(uint16_t keycode) {
    switch (keycode) {
        case LK_OUT_USB:
            return DEVS_USB;
        case LK_OUT_BT1:
            return DEVS_BT1;
        case LK_OUT_BT2:
            return DEVS_BT2;
        case LK_OUT_BT3:
            return DEVS_BT3;
        case LK_OUT_BT4:
            return DEVS_BT4;
        case LK_OUT_BT5:
            return DEVS_BT5;
        case LK_OUT_2G4:
            return DEVS_2G4;
    }
    return DEVS_USB;
}

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

    /* Layer 0 — Win base */
    [0] = LAYOUT(KC_ESC, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7, KC_8, KC_9, KC_0, KC_MINS, KC_EQL, KC_BSPC, KC_DEL, KC_TAB, KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_LBRC, KC_RBRC, KC_BSLS, KC_HOME, KC_CAPS, KC_A, KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L, KC_SCLN, KC_QUOT, KC_BSLS, KC_ENT, KC_END, KC_LSFT, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_RSFT, KC_UP, KC_NUBS, KC_LCTL, KC_LGUI, KC_LALT, KC_SPC, KC_SPC, KC_SPC, KC_MUTE, KC_RALT, KC_RALT, MO(1), KC_LEFT, KC_DOWN, KC_RGHT),

    /* Layer 1 — Win Fn. Q/W/E/R/T = device switches (CUSTOM(64..70) /
     * LK_OUT_*). Hold any BT/2G4 one past ~350ms to enter pairing for
     * that slot. Bottom row: LCtrl = pair trigger, LGUI = GUI toggle,
     * LAlt = Win <-> Mac toggle, wide spacebar = OUT_BT5. */
    [1] = LAYOUT(KC_GRV, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6, KC_F7, KC_F8, KC_F9, KC_F10, KC_F11, KC_F12, EE_CLR, _______, RM_TOGG, LK_OUT_BT1, LK_OUT_BT2, LK_OUT_BT3, LK_OUT_2G4, LK_OUT_USB, _______, _______, _______, _______, _______, _______, _______, RM_NEXT, _______, _______, BL_TOGG, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, RM_NEXT, _______, _______, _______, _______, _______, _______, _______, _______, KC_MPLY, KC_MUTE, _______, _______, _______, MO(4), KC_VOLU, _______, LK_PAIR, GU_TOGG, LK_MACSWITCH, LK_OUT_BT5, LK_OUT_BT5, LK_OUT_BT5, _______, _______, _______, _______, KC_MPRV, KC_VOLD, KC_MNXT),

    /* Layer 2 — Mac base. Bottom row swaps LGUI/LALT positions; Fn = MO(3). */
    [2] = LAYOUT(QK_GESC, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7, KC_8, KC_9, KC_0, KC_MINS, KC_EQL, KC_BSPC, KC_INS, KC_TAB, KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_LBRC, KC_RBRC, KC_BSLS, KC_DEL, KC_CAPS, KC_A, KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L, KC_SCLN, KC_QUOT, KC_BSLS, KC_ENT, KC_PGUP, KC_LSFT, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_RSFT, KC_UP, KC_PGDN, KC_LCTL, KC_LALT, KC_LGUI, KC_SPC, KC_SPC, KC_SPC, KC_MUTE, KC_RGUI, MO(3), KC_RCTL, KC_LEFT, KC_DOWN, KC_RGHT),

    /* Layer 3 — Mac Fn. Q/W/E/R/T map to OUT_USB / OUT_BT1..4 here. */
    [3] = LAYOUT(QK_CLEAR_EEPROM, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6, KC_F7, KC_F8, KC_F9, KC_F10, KC_F11, KC_F12, EE_CLR, _______, KC_GRV, LK_OUT_USB, LK_OUT_BT1, LK_OUT_BT2, LK_OUT_BT3, LK_OUT_BT4, _______, _______, _______, _______, _______, _______, _______, RM_NEXT, _______, _______, _______, LK_UNPAIR, _______, _______, _______, KC_SCRL, KC_PAUS, KC_HOME, KC_END, _______, _______, RM_NEXT, RM_HUEU, _______, _______, _______, _______, _______, _______, _______, LK_BAT, _______, _______, _______, _______, MO(4), RM_VALU, LK_OUT_2G4, LK_PAIR, _______, LK_MACSWITCH, LK_OUT_BT5, LK_OUT_BT5, LK_OUT_BT5, _______, _______, _______, _______, RM_SPDD, RM_VALD, RM_SPDU),

    /* Layer 4 — reset / recovery. Esc and W = QK_BOOT; matrix[2][9] (L key) = WBAT. */
    [4] = LAYOUT(QK_BOOT, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, QK_BOOT, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, LK_BAT, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______),
};

#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)}, [1] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)}, [2] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)}, [3] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)}, [4] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)},
};
#endif

/* ============================================================
 * g_led_config override — 80 LEDs (8 indicators + 72 keys).
 * Indices 0..7 = case/indicator strip. 8..79 = per-key LEDs.
 * Caps Lock is matrix[2][0] -> per-key LED index 38.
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
 * Indicator LEDs (indices 0..7) — battery level + connection
 * blink feedback. Per-key LEDs (8..79) are forced black so only
 * the case strip + caps-lock key ever light, per my-lucky design.
 * ============================================================ */
#ifndef BAT_INDICATOR_LED_BEGIN
#    define BAT_INDICATOR_LED_BEGIN 0
#endif
#ifndef BAT_INDICATOR_LED_COUNT
#    define BAT_INDICATOR_LED_COUNT 8
#endif
/* Real Caps Lock LED index, found with the LED sweep test. Note the
 * physical WS2812 chain order does NOT match keyboard.json, so this is
 * NOT the same as g_led_config matrix_co[2][0]. */
#ifndef CAPS_LOCK_LED
#    define CAPS_LOCK_LED 14
#endif

/* Hold-to-pair timing for the connection keys. */
#define HOLD_PAIR_THRESHOLD_MS 350
/* Double-blink: 4 phases * 80 ms = 320 ms total (on-off-on-off). */
#define DBL_BLINK_PHASE_MS 80
#define DBL_BLINK_PHASES 4
/* Fast pairing blink period: 100 ms (50 on / 50 off). */
#define PAIR_BLINK_PERIOD_MS 100

/* TEMPORARY — LED index sweep test. Set to 1 to light exactly one
 * per-key LED (white) at a time. Each keypress advances the index by 1
 * and prints it on the console (`qmk console`). When the key you are
 * looking for (e.g. Caps Lock) lights up, read its index from the
 * console. Set back to 0 (or delete) when done. */
#define LED_INDEX_SWEEP_TEST 0
#if LED_INDEX_SWEEP_TEST
static uint8_t s_sweep_led = BAT_INDICATOR_LED_BEGIN + BAT_INDICATOR_LED_COUNT; /* start at LED 8 */
#endif

/* 0 = idle, 1 = double-blink after tap, 2 = fast blink while pairing. */
static uint8_t  s_blink_mode  = 0;
static uint32_t s_blink_start = 0;

static void start_double_blink(void) {
    s_blink_mode  = 1;
    s_blink_start = timer_read32();
}

static void start_pair_blink(void) {
    s_blink_mode  = 2;
    s_blink_start = timer_read32();
}

static void stop_blink(void) {
    s_blink_mode = 0;
}

/* Hold-to-pair tracking. */
static uint16_t s_held_dev_keycode = KC_NO;
static uint32_t s_held_dev_start   = 0;
static bool     s_pair_armed       = false;

/* LED index of the connection key currently blinking. 0xFF = none
 * (fall back to the case strip). Populated from the physical matrix
 * position, because the WS2812 chain order differs from keyboard.json. */
static uint8_t s_conn_led = 0xFF;

/* Map a pressed connection key (by matrix row/col) to its physical LED.
 * Measured with the sweep test:
 *   Q = 12, W = 11, E = 10, R = 9, T = 8 (home row, right-to-left). */
static uint8_t conn_led_for_matrix(uint8_t row, uint8_t col) {
    if (row == 1) {
        switch (col) {
            case 1: return 12; /* Q */
            case 2: return 11; /* W */
            case 3: return 10; /* E */
            case 4: return 9;  /* R */
            case 5: return 8;  /* T */
        }
    }
    return 0xFF;
}

static inline bool is_pairable_dev_keycode(uint16_t keycode) {
    return keycode == LK_OUT_BT1 || keycode == LK_OUT_BT2 || keycode == LK_OUT_BT3 || keycode == LK_OUT_BT4 || keycode == LK_OUT_BT5 || keycode == LK_OUT_2G4;
}

/* ------------------------------------------------------------------
 * Battery colour for the case strip (LEDs 0..7).
 *   cable connected (charging):
 *       100% -> green, otherwise white
 *   cable disconnected:
 *       100%   -> green
 *       30 < % < 100 -> off (healthy)
 *       10 < % <= 30 -> orange (low)
 *       0 <= % <= 10 -> red (critical)
 * ------------------------------------------------------------------ */
static void battery_color(uint8_t *r, uint8_t *g, uint8_t *b) {
    uint8_t level = *md_getp_bat();

    /* Charging detection.
     *  - USB transport: cable present switches the keyboard to USB. This
     *    is the reliable, polarity-independent signal.
     *  - B9 cable-detect pin: the only signal available in wireless mode
     *    (the module's 0x5C 00 "on mains" sentinel only appears on USB).
     *    Its polarity is unverified; MM_BAT_CABLE_INVERT flips it. */
    bool charging = (get_transport() == TRANSPORT_USB);
#ifdef MM_BAT_CABLE_PIN
    if (!charging) {
        bool b9 = gpio_read_pin(MM_BAT_CABLE_PIN);
#ifdef MM_BAT_CABLE_INVERT
        charging = !b9;
#else
        charging = b9;
#endif
    }
#endif

    if (charging) {
        if (level >= BAT_LEVEL_FULL) {
            *r = 0;
            *g = 255;
            *b = 0;
        } else {
            *r = 255;
            *g = 255;
            *b = 255;
        }
        return;
    }

    if (level >= BAT_LEVEL_FULL) {
        *r = 0;
        *g = 255;
        *b = 0;
    } else if (level > BAT_LEVEL_OK_BOUND) {
        *r = 0;
        *g = 0;
        *b = 0;
    } else if (level > BAT_LEVEL_WARN_BOUND) {
        *r = 255;
        *g = 165;
        *b = 0;
    } else {
        *r = 255;
        *g = 0;
        *b = 0;
    }
}

/* ------------------------------------------------------------------
 * Indicator render — battery colour + connection blink overrides.
 * ------------------------------------------------------------------ */
static void indicator_render(uint8_t led_min, uint8_t led_max) {
#if LED_INDEX_SWEEP_TEST
    /* Light only s_sweep_led white; everything else off. */
    for (uint8_t i = BAT_INDICATOR_LED_BEGIN; i < RGB_MATRIX_LED_COUNT; i++) {
        if (i >= led_min && i < led_max) {
            if (i == s_sweep_led) rgb_matrix_set_color(i, 255, 255, 255);
            else                  rgb_matrix_set_color(i, 0, 0, 0);
        }
    }
    return;
#endif
    uint8_t r = 0, g = 0, b = 0;
    battery_color(&r, &g, &b);

    /* Connection blink: light the physical key LED blue on/off. The
     * case strip keeps its battery colour. 0xFF = no key (blink the
     * case strip instead). */
    bool blink_on = false;
    if (s_blink_mode == 1) {
        uint32_t elapsed = timer_elapsed32(s_blink_start);
        uint8_t  phase   = (uint8_t)(elapsed / DBL_BLINK_PHASE_MS);
        if (phase >= DBL_BLINK_PHASES) {
            stop_blink();
        } else {
            blink_on = ((phase & 1U) == 0); /* on-phase */
        }
    } else if (s_blink_mode == 2) {
        if (*md_getp_state() == MD_STATE_CONNECTED) {
            stop_blink();
        } else {
            blink_on = (((timer_read32() / (PAIR_BLINK_PERIOD_MS / 2)) & 1U) == 0);
        }
    }

    if (s_blink_mode) {
        if (s_conn_led == 0xFF && !blink_on) {
            r = 0;
            g = 0;
            b = 0;
        } else if (s_conn_led == 0xFF && blink_on) {
            r = 0;
            g = 0;
            b = 255;
        }
    }

    for (uint8_t i = BAT_INDICATOR_LED_BEGIN; i < BAT_INDICATOR_LED_BEGIN + BAT_INDICATOR_LED_COUNT; i++) {
        if (i >= led_min && i < led_max) {
            rgb_matrix_set_color(i, r, g, b);
        }
    }

    /* Force every per-key LED off, except the blinking connection key
     * (painted below, after this loop). */
    for (uint8_t i = BAT_INDICATOR_LED_BEGIN + BAT_INDICATOR_LED_COUNT; i < RGB_MATRIX_LED_COUNT; i++) {
        if (i >= led_min && i < led_max) {
            if (s_blink_mode && i == s_conn_led) continue;
            rgb_matrix_set_color(i, 0, 0, 0);
        }
    }

    /* Connection key blink: blue on the on-phase, black on the off-phase. */
    if (s_blink_mode && s_conn_led != 0xFF) {
        if (s_conn_led >= led_min && s_conn_led < led_max) {
            if (blink_on)
                rgb_matrix_set_color(s_conn_led, 0, 0, 255);
            else
                rgb_matrix_set_color(s_conn_led, 0, 0, 0);
        }
    }

    /* Caps Lock key (matrix[2][0] -> LED 38) lights WHITE while on. */
    if (host_keyboard_led_state().caps_lock) {
        if (CAPS_LOCK_LED >= led_min && CAPS_LOCK_LED < led_max) {
            rgb_matrix_set_color(CAPS_LOCK_LED, 255, 255, 255);
        }
    }
}

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    indicator_render(led_min, led_max);
    return true;
}

/* ============================================================
 * Housekeeping — USB-transport battery polling (because
 * wireless_task() only polls when transport != USB) and the
 * timer-driven hold-to-pair trigger for connection keys.
 * ============================================================ */
void housekeeping_task_user(void) {
    /* hold-to-pair: once the held key has exceeded the threshold,
     * send the pairing command and start the fast pair blink. The
     * _armed flag guarantees this fires only once per press. */
    if (s_held_dev_keycode != KC_NO && !s_pair_armed) {
        if (timer_elapsed32(s_held_dev_start) >= HOLD_PAIR_THRESHOLD_MS) {
            if (is_pairable_dev_keycode(s_held_dev_keycode)) {
                md_send_devctrl(MD_SND_CMD_DEVCTRL_PAIR);
                start_pair_blink();
            }
            s_pair_armed = true;
        }
    }

    /* USB-transport battery poll (matches WLS_INQUIRY_BAT_TIME). */
    static uint32_t bat_timer = 0;
    if (get_transport() == TRANSPORT_USB) {
        if (timer_elapsed32(bat_timer) >= WLS_INQUIRY_BAT_TIME) {
            if (md_inquire_bat()) {
                bat_timer = timer_read32();
            }
        }
    }

    /* TEMPORARY — cable-detect pin diagnostic. Prints the B9 pin state,
     * battery level and derived charging flag once per second so we can
     * determine B9's polarity. Plug/unplug the USB cable while running
     * `qmk console` and compare the printed pin value. */
    static uint32_t dbg_timer = 0;
    if (timer_elapsed32(dbg_timer) >= 1000) {
        dbg_timer = timer_read32();
        uint8_t b9 = 0xFF;
#ifdef MM_BAT_CABLE_PIN
        b9 = gpio_read_pin(MM_BAT_CABLE_PIN);
#endif
        uprintf("cable: B9=%d bat=%d%% transport=%d charging-dbg\n", b9, *md_getp_bat(), get_transport());
    }
}

/* ============================================================
 * process_record_user — handle every custom keycode.
 * ============================================================ */
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
#if LED_INDEX_SWEEP_TEST
    /* TEMPORARY sweep: each press advances the lit LED and prints it.
     * The pressed key still passes through (we return true below). */
    if (record->event.pressed) {
        s_sweep_led++;
        if (s_sweep_led >= RGB_MATRIX_LED_COUNT) s_sweep_led = BAT_INDICATOR_LED_BEGIN + BAT_INDICATOR_LED_COUNT;
        uprintf("Sweep LED index: %d\n", s_sweep_led);
    }
#endif
    if (record->event.pressed) {
        switch (keycode) {
            case LK_OUT_USB:
            case LK_OUT_BT1:
            case LK_OUT_BT2:
            case LK_OUT_BT3:
            case LK_OUT_BT4:
            case LK_OUT_BT5:
            case LK_OUT_2G4:
                switch_devs(dev_for_keycode(keycode), false);
                s_conn_led         = conn_led_for_matrix(record->event.key.row, record->event.key.col);
                s_held_dev_keycode = keycode;
                s_held_dev_start   = timer_read32();
                s_pair_armed       = false;
                start_double_blink();
                return false;
            case LK_PAIR:
                md_send_devctrl(MD_SND_CMD_DEVCTRL_PAIR);
                return false;
            case LK_UNPAIR:
                md_send_devctrl(MD_SND_CMD_DEVCTRL_CLEAN);
                return false;
            case LK_BAT:
                md_inquire_bat();
                return false;
            case LK_MACSWITCH: {
                /* Cycle base layer: Win (layer 0) <-> Mac (layer 2). */
                uint8_t base = get_highest_layer(default_layer_state);
                if (base == 2)
                    default_layer_set((layer_state_t)1 << 0);
                else
                    default_layer_set((layer_state_t)1 << 2);
                return false;
            }
            default:
                break;
        }
    } else {
        /* Release of a held connection key: clear the tracking
         * so the hold-to-pair trigger doesn't fire post-release. */
        if (keycode == s_held_dev_keycode) {
            s_held_dev_keycode = KC_NO;
        }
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

#ifdef MM_BAT_CABLE_PIN
    gpio_set_pin_input(MM_BAT_CABLE_PIN);
#endif

    wait_ms(10);
}

void keyboard_post_init_user(void) {
    /* Force RGB defaults: SOLID_COLOR with HSV 0/0/0 — every per-key
     * LED stays black. Battery + caps indicators are painted from
     * indicator_render() each refresh. */
    eeconfig_update_rgb_matrix_default();
    rgb_matrix_enable();
    rgb_matrix_mode(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_sethsv(0, 0, 0);
    rgb_matrix_set_flags(LED_FLAG_ALL);

    /* Boot CH582F wireless module on USB transport. */
    wireless_init();
    set_transport(TRANSPORT_USB);

    /* Starting base layer: Win (layer 0). Mac mode is reachable
     * via LK_MACSWITCH on LALT (Win Fn) which toggles to layer 2. */
    default_layer_set((layer_state_t)1 << 0);
}