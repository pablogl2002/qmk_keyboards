// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "dynamic_keymap.h"
#include "eeconfig.h"
#include "raw_hid.h"
#include "wireless.h"

/* Not declared in wireless/lowpower.h even though it is defined in lowpower.c. */
void lpwr_set_timeout_value(uint32_t timeout);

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
 *     LK_PROVISION is a service-layer key (see layer 4): full clean +
 *     BLE name / dongle USB identity + pair for the current wireless slot.
 *     LK_TIMEOUT cycles the 1/3/5/10/20/30-minute inactivity timeout profile
 *     (persisted in EEPROM user data).
 *
 * Keys are listed in LAYOUT macro order, one source line per
 * physical matrix row (15 / 15 / 15 / 14 / 13 = 72 keys).
 * ============================================================ */
enum lucky65_v3_user_keycodes { LK_OUT_USB = SAFE_RANGE, LK_OUT_BT1, LK_OUT_BT2, LK_OUT_BT3, LK_OUT_BT4, LK_OUT_BT5, LK_OUT_2G4, LK_PAIR, LK_UNPAIR, LK_BAT, LK_MACSWITCH, LK_PROVISION, LK_TIMEOUT };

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

    /* Layer 2 — Mac base. Mirrors layer 0 except bottom-row modifier roles
     * (Option/Command swap) and Fn remains on the same physical key. */
    [2] = LAYOUT(KC_ESC, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7, KC_8, KC_9, KC_0, KC_MINS, KC_EQL, KC_BSPC, KC_DEL, KC_TAB, KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_LBRC, KC_RBRC, KC_BSLS, KC_HOME, KC_CAPS, KC_A, KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L, KC_SCLN, KC_QUOT, KC_BSLS, KC_ENT, KC_END, KC_LSFT, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_RSFT, KC_UP, KC_NUBS, KC_LCTL, KC_LALT, KC_LGUI, KC_SPC, KC_SPC, KC_SPC, KC_MUTE, KC_RALT, KC_RGUI, MO(3), KC_LEFT, KC_DOWN, KC_RGHT),

    /* Layer 3 — Mac Fn. Mirrors layer 1 exactly so behavior matches Windows. */
    [3] = LAYOUT(KC_GRV, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6, KC_F7, KC_F8, KC_F9, KC_F10, KC_F11, KC_F12, EE_CLR, _______, RM_TOGG, LK_OUT_BT1, LK_OUT_BT2, LK_OUT_BT3, LK_OUT_2G4, LK_OUT_USB, _______, _______, _______, _______, _______, _______, _______, RM_NEXT, _______, _______, BL_TOGG, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, RM_NEXT, _______, _______, _______, _______, _______, _______, _______, _______, KC_MPLY, KC_MUTE, _______, _______, _______, MO(4), KC_VOLU, _______, LK_PAIR, GU_TOGG, LK_MACSWITCH, LK_OUT_BT5, LK_OUT_BT5, LK_OUT_BT5, _______, _______, _______, _______, KC_MPRV, KC_VOLD, KC_MNXT),

    /* Layer 4 — reset / recovery. Esc and W = QK_BOOT; E = reprovision
     * current wireless slot (clean + identity + pair); R = cycle inactivity
     * timeout profile; L = WBAT. */
    [4] = LAYOUT(QK_BOOT, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, QK_BOOT, LK_PROVISION, LK_TIMEOUT, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, LK_BAT, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______),
};

#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)}, [1] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)}, [2] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)}, [3] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)}, [4] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)},
};
#endif

/* ============================================================
 * g_led_config override — corrected 82-LED physical chain mapping
 * (same swept mapping as keymaps/led-index).
 * Indices 0..7 = case/indicator strip. 8..81 = main-area LEDs:
 * 71 per-key + 3 below-switch LEDs (23, 54, 59, NO_LED in matrix_co).
 * Caps Lock is matrix[2][0] -> physical LED index 14.
 * ============================================================ */
#ifdef RGB_MATRIX_ENABLE
led_config_t g_led_config = {
    {
        /* matrix_co */
        {67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81},
        {13, 12, 11, 10, 9, 8, 66, 65, 64, 63, 62, 61, 60, 58, 57},
        {14, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, NO_LED, 55, 56},
        {42, NO_LED, 41, 40, 39, 38, 37, 36, 35, 34, 33, 32, 31, 30, 29},
        {16, 15, 17, NO_LED, 18, 19, 20, 21, 22, NO_LED, 24, 25, 26, 27, 28},
    },
    {
        /* point */
        {224, 64}, {224, 80}, {224, 96}, {224, 112}, {224, 128}, {224, 144}, {224, 160}, {224, 176}, {96, 24}, {80, 24}, {64, 24}, {48, 24}, {32, 24}, {12, 24}, {14, 40}, {30, 72}, {10, 72}, {50, 72}, {70, 72}, {90, 72}, {100, 72}, {110, 72}, {128, 72}, {144, 72}, {160, 72}, {176, 72}, {192, 72}, {208, 72}, {224, 72}, {244, 56}, {228, 56}, {212, 56}, {196, 56}, {180, 56}, {164, 56}, {148, 56}, {132, 56}, {116, 56}, {100, 56}, {84, 56}, {68, 56}, {52, 56}, {14, 56}, {36, 40}, {52, 40}, {68, 40}, {84, 40}, {100, 40}, {116, 40}, {132, 40}, {148, 40}, {164, 40}, {180, 40}, {196, 40}, {212, 40}, {232, 40}, {252, 40}, {248, 24}, {228, 24}, {218, 24}, {208, 24}, {192, 24}, {176, 24}, {160, 24}, {144, 24}, {128, 24}, {112, 24}, {8, 8}, {24, 8}, {40, 8}, {56, 8}, {72, 8}, {88, 8}, {104, 8}, {120, 8}, {136, 8}, {152, 8}, {168, 8}, {184, 8}, {200, 8}, {224, 8}, {248, 8},
    },
    {
        /* flags */
        2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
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
/* Slow link-lost blink: 1200 ms period (600 ms on / 600 ms off). */
#define DISCONNECT_BLINK_PERIOD_MS 1200
/* Slow critical-battery red blink: 1000 ms period (500 ms on / 500 ms off). */
#define BAT_CRITICAL_BLINK_PERIOD_MS 1000
/* Single mode-switch confirmation blink on the battery LED bar:
 * blue for Win, red for Mac. 500 ms colour + 250 ms off. */
#define MODE_BLINK_ON_MS  300
#define MODE_BLINK_OFF_MS 150

/* TEMPORARY — LED index sweep test. Set to 1 to light exactly one
 * per-key LED (white) at a time. Each keypress advances the index by 1
 * and prints it on the console (`qmk console`). When the key you are
 * looking for (e.g. Caps Lock) lights up, read its index from the
 * console. Set back to 0 (or delete) when done. */
#define LED_INDEX_SWEEP_TEST 0
#if LED_INDEX_SWEEP_TEST
static uint8_t s_sweep_led = BAT_INDICATOR_LED_BEGIN + BAT_INDICATOR_LED_COUNT; /* start at LED 8 */
#endif

/* 0 = idle, 1 = double-blink after tap, 2 = fast blink while pairing,
 * 3 = slow blink while wireless link is disconnected. */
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

static void start_disconnect_blink(void) {
    s_blink_mode  = 3;
    s_blink_start = timer_read32();
}

static void stop_blink(void) {
    s_blink_mode = 0;
}

/* Hold-to-pair tracking. */
static uint16_t s_held_dev_keycode = KC_NO;
static uint32_t s_held_dev_start   = 0;
static bool     s_pair_armed       = false;

/* Stock firmware battery-management timers/state (my-lucky only). */
#define BAT_CHARGE_TASK_INTERVAL_MS     1000
#define BAT_LOW_ZERO_TIMEOUT_MS         25000
#define BAT_SHUTDOWN_MODULE_DELAY_MS    20000
#define MODULE_IDLE_DISCONNECT_MS       30000
#define MODULE_INIT_DELAY_MS            100

static bool     s_low_battery_shutdown = false;
static bool     s_low_battery_sleep_armed = false;
static uint32_t s_zero_battery_since = 0;
static uint32_t s_shutdown_start = 0;
static uint8_t  s_last_md_state = MD_STATE_NONE;
static uint32_t s_md_state_since = 0;
static bool     s_md_idle_shutdown = false;
static uint32_t s_md_idle_start = 0;

/* Stock inactivity timeout profiles: 1..7 -> ms. */
static const uint32_t timeout_profile_table[] = {
    60000, 180000, 300000, 600000, 1200000, 1800000, 300000,
};
static uint8_t s_timeout_profile = 7;

/* QMK keeps the live keymap in EEPROM whenever VIA/dynamic keymaps are enabled,
 * so compiled layer changes do not appear after flashing unless that EEPROM
 * image is refreshed. Byte 1 of eeconfig user data tracks the compiled keymap
 * revision; bumping it triggers dynamic_keymap_reset() once after flashing.
 * Byte 0 remains the inactivity timeout profile. */
#define EECONFIG_USER_PROFILE_MASK       0x000000FFu
#define EECONFIG_USER_KEYMAP_REV_SHIFT   8
#define EECONFIG_USER_KEYMAP_REV_MASK    0x0000FF00u
#define KEYMAP_EEPROM_REVISION           1u

static inline bool charge_present_pin(void) {
    return gpio_read_pin(BAT_CHARGE_PRESENT_PIN);
}

static inline bool charge_done_pin(void) {
    return gpio_read_pin(BAT_CHARGE_DONE_PIN);
}

static inline bool battery_is_charging(void) {
    return (get_transport() == TRANSPORT_USB) || charge_present_pin();
}

static uint32_t timeout_profile_to_ms(uint8_t profile) {
    if (profile < 1 || profile > 7) {
        return 300000;
    }
    return timeout_profile_table[profile - 1];
}

static void apply_timeout_profile(uint8_t profile) {
    if (profile < 1 || profile > 7) {
        profile = 7;
    }
    s_timeout_profile = profile;
    lpwr_set_timeout_value(timeout_profile_to_ms(profile));
}

static void load_timeout_profile(void) {
    uint8_t profile = (uint8_t)(eeconfig_read_user() & 0xFF);
    apply_timeout_profile((profile >= 1 && profile <= 7) ? profile : 7);
}

static void save_timeout_profile(uint8_t profile) {
    if (profile < 1 || profile > 7) {
        return;
    }
    apply_timeout_profile(profile);
    uint32_t user = eeconfig_read_user();
    user = (user & ~EECONFIG_USER_PROFILE_MASK) | profile;
    eeconfig_update_user(user);
}

static void sync_keymap_eeprom_revision(void) {
    uint32_t user = eeconfig_read_user();
    uint8_t  rev  = (uint8_t)((user & EECONFIG_USER_KEYMAP_REV_MASK) >> EECONFIG_USER_KEYMAP_REV_SHIFT);
    if (rev != KEYMAP_EEPROM_REVISION) {
        dynamic_keymap_reset();
        user = (user & ~EECONFIG_USER_KEYMAP_REV_MASK) |
               ((uint32_t)KEYMAP_EEPROM_REVISION << EECONFIG_USER_KEYMAP_REV_SHIFT);
        eeconfig_update_user(user);
    }
}


/* LED index of the connection key currently blinking. 0xFF = none
 * (fall back to the case strip). Populated from the physical matrix
 * position, because the WS2812 chain order differs from keyboard.json. */
static uint8_t s_conn_led = 0xFF;

static bool provision_current_device(void) {
    uint8_t dev = wireless_get_current_devs();
    if (dev == DEVS_USB) {
        return false;
    }
    s_conn_led = 0xFF;
    switch_devs(dev, true);
    start_pair_blink();
    return true;
}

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

static bool     s_mode_blink_active = false;
static uint32_t s_mode_blink_start  = 0;
static uint8_t  s_mode_blink_r      = 0;
static uint8_t  s_mode_blink_g      = 0;
static uint8_t  s_mode_blink_b      = 0;

static bool mac_mode_active(void) {
    return get_highest_layer(default_layer_state) == 2;
}

static void start_mode_blink(bool mac_mode) {
    s_mode_blink_r = mac_mode ? 255 : 0;
    s_mode_blink_g = 0;
    s_mode_blink_b = mac_mode ? 0 : 255;
    s_mode_blink_start  = timer_read32();
    s_mode_blink_active = true;
}

static void toggle_mac_mode(void) {
    bool next_mac = !mac_mode_active();
    default_layer_set(next_mac ? ((layer_state_t)1 << 2) : ((layer_state_t)1 << 0));
    start_mode_blink(next_mac);
}

/* Fn + Left Ctrl + Left arrow chord state (physical positions 4,0 and 4,12). */
static bool s_chord_ctrl_down = false;
static bool s_chord_left_consumed = false;
static bool s_chord_triggered = false;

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

    /* Charging detection — stock PA7 (active-high charger present) plus USB
     * transport as in the previous my-lucky behaviour. Battery level colour
     * bands (green / off / orange / red) are intentionally unchanged. */
    bool charging = battery_is_charging();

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

    /* Critical battery (<=10%, not charging): slow red blink; otherwise keep
     * the static green/off/orange/red battery status scheme. */
    if (!battery_is_charging() && *md_getp_bat() <= BAT_LEVEL_WARN_BOUND &&
        ((timer_read32() / (BAT_CRITICAL_BLINK_PERIOD_MS / 2)) & 1U)) {
        r = 0;
        g = 0;
        b = 0;
    }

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
    } else if (s_blink_mode == 3) {
        if (get_transport() == TRANSPORT_USB || *md_getp_state() == MD_STATE_CONNECTED ||
            *md_getp_state() == MD_STATE_NONE || *md_getp_state() == MD_STATE_REJECT) {
            stop_blink();
        } else {
            blink_on = (((timer_read32() / (DISCONNECT_BLINK_PERIOD_MS / 2)) & 1U) == 0);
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

    /* One-shot Win/Mac confirmation on the battery strip. Applied after
     * normal battery/connection colours so full-charge green cannot mask it. */
    if (s_mode_blink_active) {
        uint32_t elapsed = timer_elapsed32(s_mode_blink_start);
        if (elapsed >= (MODE_BLINK_ON_MS + MODE_BLINK_OFF_MS)) {
            s_mode_blink_active = false;
        } else if (elapsed < MODE_BLINK_ON_MS) {
            r = s_mode_blink_r;
            g = s_mode_blink_g;
            b = s_mode_blink_b;
        } else {
            r = 0;
            g = 0;
            b = 0;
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
 * Battery / charge management — stock parity in my-lucky only.
 *
 *  - 1 Hz charging-state report (A6 64/65/66) + battery query (A6 53)
 *  - PA7/PA15 charge pins; USB-mains sentinel no longer hides real 0%
 *  - not-charging 0% for >25 s -> module USB-mode command + 20 s settle
 *    -> forced STOP with key wake masked; PA7 rising edge wakes
 *  - pairing/disconnected link idle >30 s -> module USB-mode + 20 s -> sleep
 *  - module auto-sleep timeouts (A6 55/57) + version query (A6 70) at boot
 * ============================================================ */
static void battery_management_task(void) {
    static uint32_t bat_cmd_timer = 0;
    static bool     first_poll = true;
    static bool     module_init_sent = false;
    static uint32_t module_init_start = 0;

    bool charge_present = charge_present_pin();
    bool charge_done = charge_done_pin();
    uint8_t level = *md_getp_bat();

    /* One-shot module initialisation, delayed ~100 ms like the stock FW. */
    if (!module_init_sent) {
        if (module_init_start == 0) {
            module_init_start = timer_read32();
            if (module_init_start == 0) {
                module_init_start = 1;
            }
        }
        if (timer_elapsed32(module_init_start) >= MODULE_INIT_DELAY_MS) {
            md_send_devctrl(MD_SND_CMD_DEVCTRL_FW_VERSION);   /* A6 70 */
            md_send_devctrl(MD_SND_CMD_DEVCTRL_SLEEP_BT_EN);  /* A6 55 */
            md_send_devctrl(MD_SND_CMD_DEVCTRL_SLEEP_2G4_EN); /* A6 57 */
            module_init_sent = true;
        }
    }

    /* Stock connection-state idle handling: pairing/disconnected link goes
     * to sleep quickly (30 s idle + 20 s module-settle), while connected
     * operation uses the normal 5 min LPWR_TIMEOUT. */
    uint8_t md_state = *md_getp_state();
    if (md_state != s_last_md_state) {
        s_last_md_state = md_state;
        s_md_state_since = timer_read32();
        s_md_idle_shutdown = false;
    }

    /* Persistent link-state indication: fast blink while pairing, slow blink
     * while a selected wireless link is disconnected, off when connected/USB. */
    if (get_transport() == TRANSPORT_WLS) {
        if (md_state == MD_STATE_PAIRING) {
            if (s_blink_mode != 2) {
                start_pair_blink();
            }
        } else if (md_state == MD_STATE_DISCONNECTED) {
            if (s_blink_mode == 0) {
                start_disconnect_blink();
            }
        } else if (md_state == MD_STATE_CONNECTED || md_state == MD_STATE_NONE ||
                   md_state == MD_STATE_REJECT) {
            if (s_blink_mode == 2 || s_blink_mode == 3) {
                stop_blink();
            }
        }
    } else if (s_blink_mode == 2 || s_blink_mode == 3) {
        stop_blink();
    }

    if (md_state == MD_STATE_PAIRING || md_state == MD_STATE_DISCONNECTED) {
        if (!s_md_idle_shutdown && timer_elapsed32(s_md_state_since) >= MODULE_IDLE_DISCONNECT_MS) {
            s_md_idle_shutdown = true;
            s_md_idle_start = timer_read32();
            if (s_md_idle_start == 0) {
                s_md_idle_start = 1;
            }
            md_send_devctrl(MD_SND_CMD_DEVCTRL_USB); /* A6 11 */
        }
        if (s_md_idle_shutdown && timer_elapsed32(s_md_idle_start) >= BAT_SHUTDOWN_MODULE_DELAY_MS) {
            s_md_idle_shutdown = false;
            if (lpwr_get_state() == LPWR_NORMAL) {
                lpwr_set_timeout_manual(true);
            }
        }
    } else {
        s_md_idle_shutdown = false;
    }

    /* Low-battery shutdown: only when cable/charger is not present. */
    if (charge_present || level > 15) {
        s_zero_battery_since = 0;
        if (s_low_battery_sleep_armed) {
            lpwr_set_timeout_manual(false);
        }
        s_low_battery_shutdown = false;
        s_low_battery_sleep_armed = false;
    } else if (level == 0) {
        if (s_zero_battery_since == 0) {
            s_zero_battery_since = timer_read32();
            if (s_zero_battery_since == 0) {
                s_zero_battery_since = 1;
            }
        }
        if (!s_low_battery_shutdown && timer_elapsed32(s_zero_battery_since) > BAT_LOW_ZERO_TIMEOUT_MS) {
            s_low_battery_shutdown = true;
            s_low_battery_sleep_armed = false;
            s_shutdown_start = timer_read32();
            if (s_shutdown_start == 0) {
                s_shutdown_start = 1;
            }
            md_send_devctrl(MD_SND_CMD_DEVCTRL_USB); /* A6 11 */
        }
    }
    if (s_low_battery_shutdown && !s_low_battery_sleep_armed &&
        timer_elapsed32(s_shutdown_start) >= BAT_SHUTDOWN_MODULE_DELAY_MS) {
        s_low_battery_sleep_armed = true;
        if (lpwr_get_state() == LPWR_NORMAL) {
            lpwr_set_timeout_manual(true);
        }
    }

    /* 1 Hz stock charge-state report + battery query, both transports.
     * Stop polling while the 20 s module-settle window is running so the
     * CH582F can actually drop out of active wireless mode. */
    if (module_init_sent && lpwr_get_state() == LPWR_NORMAL &&
        !s_low_battery_shutdown && !s_md_idle_shutdown) {
        if (first_poll || timer_elapsed32(bat_cmd_timer) >= BAT_CHARGE_TASK_INTERVAL_MS) {
            uint8_t charge_cmd;
            if (!charge_present) {
                charge_cmd = MD_SND_CMD_DEVCTRL_CHARGING_STOP;  /* A6 65 */
            } else if (charge_done) {
                charge_cmd = MD_SND_CMD_DEVCTRL_CHARGING_DONE;  /* A6 66 */
            } else {
                charge_cmd = MD_SND_CMD_DEVCTRL_CHARGING;       /* A6 64 */
            }
            md_send_devctrl(charge_cmd);
            /* Direct subcommand send matches stock back-to-back queueing;
             * md_inquire_bat() would reject because the charge frame just
             * made smsg_is_busy() true. */
            md_send_devctrl(MD_SND_CMD_DEVCTRL_INQVOL);          /* A6 53 */
            bat_cmd_timer = timer_read32();
            first_poll = false;
        }
    }
}

void housekeeping_task_user(void) {
    if (!layer_state_is(1) && !layer_state_is(3)) {
        s_chord_ctrl_down     = false;
        s_chord_left_consumed = false;
    }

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

    battery_management_task();
}

/* ============================================================
 * process_record_user — handle every custom keycode.
 * ============================================================ */
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    /* Fn + Left Ctrl + Left arrow toggles Win/Mac base layer. Intercept the
     * physical positions because layer 1/3 remap Ctrl/Left to other actions. */
    const bool at_chord_ctrl = record->event.key.row == 4 && record->event.key.col == 0;
    const bool at_chord_left = record->event.key.row == 4 && record->event.key.col == 12;
    const bool fn_active     = layer_state_is(1) || layer_state_is(3);

    if (at_chord_ctrl) {
        if (record->event.pressed) {
            if (fn_active) {
                s_chord_ctrl_down = true;
                s_chord_triggered = false;
                return false; /* suppress layer-1/3 LK_PAIR on Ctrl press */
            }
        } else if (s_chord_ctrl_down) {
            s_chord_ctrl_down = false;
            if (!s_chord_triggered) {
                /* Preserve the existing Fn+Ctrl pair shortcut when no chord. */
                md_send_devctrl(MD_SND_CMD_DEVCTRL_PAIR);
                start_pair_blink();
            }
            return false;
        }
    }

    if (at_chord_left) {
        if (record->event.pressed) {
            if (fn_active && s_chord_ctrl_down) {
                toggle_mac_mode();
                s_chord_triggered     = true;
                s_chord_left_consumed = true;
                return false;
            }
        } else if (s_chord_left_consumed) {
            s_chord_left_consumed = false;
            return false;
        }
    }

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
                toggle_mac_mode();
                return false;
            }
            case LK_PROVISION: {
                /* Explicit service action: clean the paired peer and re-send
                 * this slot's BLE name (BT) or dongle identity (2.4G), then
                 * enter pairing. Only meaningful for a selected wireless slot. */
                provision_current_device();
                return false;
            }
            case LK_TIMEOUT: {
                uint8_t next = (s_timeout_profile >= 7) ? 1 : (uint8_t)(s_timeout_profile + 1);
                save_timeout_profile(next);
                start_double_blink();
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

    /* Stock charge-detect pins: PA7 floating input (charger present),
     * PA15 input pull-up (charge complete/status). */
    gpio_set_pin_input(BAT_CHARGE_PRESENT_PIN);
    gpio_set_pin_input_high(BAT_CHARGE_DONE_PIN);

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

    /* Refresh EEPROM dynamic keymap when compiled layers changed, then
     * restore the stock-style inactivity timeout profile. */
    sync_keymap_eeprom_revision();
    load_timeout_profile();

    /* Starting base layer: Win (layer 0). Mac mode is reachable
     * via LK_MACSWITCH on LALT (Win Fn) which toggles to layer 2. */
    default_layer_set((layer_state_t)1 << 0);
}

/* ============================================================
 * Raw HID (VIA custom command) endpoints — my-lucky only.
 *
 * 0x30: battery status   [0x30, percent, charging, transport,
 *                         module_state, valid]
 * 0x31: system status    [0x31, transport, current_dev, module_state,
 *                         fw_version, charge_present, charge_done,
 *                         lpwr_state, timeout_profile, timeout_ms x4]
 * 0x32: provision current wireless slot [0x32, status, dev, state]
 * 0x33: get/set timeout profile [0x33, status, profile, timeout_ms x4]
 *        request data[1]: 0 = get, 1..7 = set.
 * ============================================================ */
bool via_command_user(uint8_t *data, uint8_t length) {
    if (length < 32) {
        return false;
    }

    uint8_t command = data[0];
    uint8_t arg = data[1];
    uint32_t timeout_ms;

    switch (command) {
        case 0x30: {
            uint8_t level = *md_getp_bat();
            bool charging = battery_is_charging();
            memset(data, 0, length);
            data[0] = 0x30;
            data[1] = level;
            data[2] = charging ? 1 : 0;
            data[3] = (uint8_t)get_transport();
            data[4] = *md_getp_state();
            /* On battery, a real 0% is valid. On USB charging, 0 is the
             * mains sentinel and not a real report. */
            data[5] = (!charging || level > 0) ? 1 : 0;
            raw_hid_send(data, length);
            return true;
        }
        case 0x31: {
            timeout_ms = timeout_profile_to_ms(s_timeout_profile);
            memset(data, 0, length);
            data[0] = 0x31;
            data[1] = (uint8_t)get_transport();
            data[2] = wireless_get_current_devs();
            data[3] = *md_getp_state();
            data[4] = md_get_version();
            data[5] = charge_present_pin() ? 1 : 0;
            data[6] = charge_done_pin() ? 1 : 0;
            data[7] = (uint8_t)lpwr_get_state();
            data[8] = s_timeout_profile;
            data[9] = (uint8_t)(timeout_ms & 0xFF);
            data[10] = (uint8_t)((timeout_ms >> 8) & 0xFF);
            data[11] = (uint8_t)((timeout_ms >> 16) & 0xFF);
            data[12] = (uint8_t)((timeout_ms >> 24) & 0xFF);
            raw_hid_send(data, length);
            return true;
        }
        case 0x32: {
            uint8_t dev = wireless_get_current_devs();
            bool ok = provision_current_device();
            memset(data, 0, length);
            data[0] = 0x32;
            data[1] = ok ? 0 : 1;
            data[2] = dev;
            data[3] = *md_getp_state();
            raw_hid_send(data, length);
            return true;
        }
        case 0x33: {
            bool valid = true;
            if (arg >= 1 && arg <= 7) {
                save_timeout_profile(arg);
            } else if (arg != 0) {
                valid = false;
            }
            timeout_ms = timeout_profile_to_ms(s_timeout_profile);
            memset(data, 0, length);
            data[0] = 0x33;
            data[1] = valid ? 0 : 2;
            data[2] = s_timeout_profile;
            data[3] = (uint8_t)(timeout_ms & 0xFF);
            data[4] = (uint8_t)((timeout_ms >> 8) & 0xFF);
            data[5] = (uint8_t)((timeout_ms >> 16) & 0xFF);
            data[6] = (uint8_t)((timeout_ms >> 24) & 0xFF);
            raw_hid_send(data, length);
            return true;
        }
        default:
            return false;
    }
}

/* ============================================================
 * my-lucky-only low-power hooks (stock battery parity)
 * ============================================================ */

bool lpwr_is_allow_timeout_hook(void) {
    if (s_low_battery_shutdown) {
        return s_low_battery_sleep_armed &&
               timer_elapsed32(s_shutdown_start) >= BAT_SHUTDOWN_MODULE_DELAY_MS;
    }
    /* If the module sends 0x5B 0x22 early, normalise it to the stock
     * 25 s zero-level + 20 s module-settle shutdown path instead of
     * dropping straight into STOP. */
    if (lpwr_get_timeout_manual() && *md_getp_bat() == 0 && !charge_present_pin()) {
        if (s_zero_battery_since == 0) {
            s_zero_battery_since = timer_read32();
            if (s_zero_battery_since == 0) {
                s_zero_battery_since = 1;
            }
        }
        return false;
    }
    return true;
}

void lpwr_exti_init_hook(void) {
    if (s_low_battery_shutdown) {
        static const pin_t col_pins[] = MATRIX_COL_PINS;
        for (uint8_t i = 0; i < ARRAY_SIZE(col_pins); i++) {
            if (col_pins[i] != NO_PIN) {
                /* Stock low-battery shutdown drives matrix columns high so
                 * keypresses cannot generate a falling edge on the rows. */
                gpio_set_pin_output_push_pull(col_pins[i]);
                gpio_write_pin_high(col_pins[i]);
            }
        }
    }

    /* Stock also wakes on charger insertion (PA7 rising edge). */
    gpio_set_pin_input(BAT_CHARGE_PRESENT_PIN);
    palEnableLineEvent(BAT_CHARGE_PRESENT_PIN, PAL_EVENT_MODE_RISING_EDGE);
}

void lpwr_stop_hook_post(void) {
    /* Charger insertion wakes the low-battery shutdown and clears its state. */
    if (s_low_battery_shutdown && charge_present_pin()) {
        s_low_battery_shutdown = false;
        s_low_battery_sleep_armed = false;
        s_zero_battery_since = 0;
        lpwr_set_timeout_manual(false);
    }
}
