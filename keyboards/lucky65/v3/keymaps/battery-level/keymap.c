// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "wireless.h"
#include "raw_hid.h"
#include "battery.h"

enum lucky65_v3_wl_keycodes {
    OUT_USB = SAFE_RANGE,
    OUT_BT1,
    OUT_BT2,
    OUT_BT3,
    OUT_BT4,
    OUT_BT5,
    OUT_2G4,
    WPAIR,
    WUNPAIR,
    WBAT
};

static void switch_devs(uint8_t new_devs, bool reset) {
    wireless_devs_change(wireless_get_current_devs(), new_devs, reset);
}

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(
        KC_ESC,  KC_1,    KC_2,    KC_3,   KC_4,    KC_5,   KC_6,    KC_7,
        KC_8,    KC_9,    KC_0,    KC_MINS,KC_EQL,  KC_BSPC,KC_DEL,  KC_TAB,
        KC_Q,    KC_W,    KC_E,    KC_R,   KC_T,    KC_Y,   KC_U,    KC_I,
        KC_O,    KC_P,    KC_LBRC, KC_RBRC,KC_BSLS, KC_HOME,KC_CAPS, KC_A,
        KC_S,    KC_D,    KC_F,    KC_G,   KC_H,    KC_J,   KC_K,    KC_L,
        KC_SCLN, KC_QUOT, KC_BSLS, KC_ENT, KC_END,  KC_LSFT,         KC_Z,
        KC_X,    KC_C,    KC_V,    KC_B,   KC_N,    KC_M,   KC_COMM, KC_DOT,
        KC_SLSH, KC_RSFT, KC_UP,   _______,KC_LCTL, KC_LGUI,KC_LALT, KC_SPC,
        KC_SPC,  KC_SPC,  KC_MUTE, KC_RALT,KC_RALT, MO(1),  KC_LEFT, KC_DOWN,
        KC_RGHT
    ),

    /* Layer 1 — Win Fn (function + wireless device switching).
     * Q..T -> OUT_BT1 / OUT_BT2 / OUT_BT3 / OUT_2G4 / OUT_USB (per the
     * my-lucky2 layout). Space row -> OUT_BT5 (3 cells). LCTL -> WPAIR,
     * LGUI -> GU_TOGG, LALT -> MO(3) (Mac Fn). Up-cluster -> MO(4).
     * Each source line below = one matrix row of the LAYOUT() macro.
     */
    [1] = LAYOUT(
        KC_GRV,  KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,  EE_CLR,  _______,
        RM_TOGG, OUT_BT1, OUT_BT2, OUT_BT3, OUT_2G4, OUT_USB, DB_TOGG, _______, _______, _______, _______, _______, _______, RM_NEXT, _______,
        _______, BL_TOGG, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, RM_NEXT, _______, _______,
        _______, _______, _______, _______, _______, _______, KC_MPLY, KC_MUTE, _______, _______, _______, MO(4),   KC_VOLU, _______,
        WPAIR,   GU_TOGG, MO(3),   OUT_BT5, OUT_BT5, OUT_BT5, _______, _______, _______, _______, KC_MPRV, KC_VOLD, KC_MNXT
    ),

    /* Layer 2 — Mac base (Fn = MO(3)). GESC vs ESC, GUI/ALT swapped on
     * the bottom row, PGUP/PGDN in the right cluster.
     */
    [2] = LAYOUT(
        QK_GESC, KC_1,    KC_2,    KC_3,    KC_4,    KC_5,    KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS, KC_EQL,  KC_BSPC, KC_INS,
        KC_TAB,  KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,    KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_LBRC, KC_RBRC, KC_BSLS, KC_DEL,
        KC_CAPS, KC_A,    KC_S,    KC_D,    KC_F,    KC_G,    KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT, KC_BSLS, KC_ENT,  KC_PGUP,
        KC_LSFT, KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,    KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH, KC_RSFT, KC_UP,   KC_PGDN,
        KC_LCTL, KC_LALT, KC_LGUI, KC_SPC,  KC_SPC,  KC_SPC,  KC_MUTE, KC_RGUI, MO(3),   KC_RCTL, KC_LEFT, KC_DOWN, KC_RGHT
    ),

    /* Layer 3 — Mac Fn. Mirrors layer 1 alongside the Mac base. MO(4)
     * (LALT key) and the up-cluster reach the reset layer.
     */
    [3] = LAYOUT(
        EE_CLR,  KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,  EE_CLR,  _______,
        KC_GRV,  OUT_USB, OUT_BT1, OUT_BT2, OUT_BT3, OUT_BT4, _______, _______, _______, _______, _______, _______, _______, RM_NEXT, _______,
        _______, _______, _______, WUNPAIR, _______, _______, KC_SCRL, KC_PAUS, KC_HOME, KC_END, _______, _______, RM_NEXT, RM_HUEU, _______,
        _______, _______, _______, _______, _______, _______, _______, WBAT,    _______, _______, _______, MO(4),   RM_VALU, OUT_2G4,
        WPAIR,   _______, MO(4),   OUT_BT5, OUT_BT5, OUT_BT5, _______, _______, _______, _______, RM_SPDD, RM_VALD, RM_SPDU
    ),

    /* Layer 4 — Reset / recovery. Reached via MO(4) from L1 or L3.
     * Esc (matrix [0,0]) and W (matrix [1,2]) = QK_BOOT; the key at
     * matrix [2,9] is WBAT.
     */
    [4] = LAYOUT(
        QK_BOOT, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, QK_BOOT, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, WBAT,    _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______
    ),
};

#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [1] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [2] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [3] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [4] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
};
#endif

/* ------------------------------------------------------------------
 * g_led_config override — 80 LEDs (8 indicators + 72 keys)
 *
 * Physical WS2812 chain: 8 battery/case indicator LEDs FIRST (indices
 * 0-7), then the 72 per-key LEDs (indices 8-79). The keyboard.json
 * mapping only covers 72 LEDs starting at index 0, so per-key lighting
 * is shifted by 8 versus hardware unless this strong definition is
 * supplied. Indicator coordinates are nominal (right edge strip).
 * ------------------------------------------------------------------ */
#ifdef RGB_MATRIX_ENABLE
led_config_t g_led_config = {
    {   // matrix_co
        { 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22 },
        { 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37 },
        { 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52 },
        { 53, NO_LED, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66 },
        { 67, 68, 69, NO_LED, 70, 71, NO_LED, 72, 73, 74, 75, 76, 77, 78, 79 },
    },
    {   // point
        {224, 64 }, {224, 80 }, {224, 96 }, {224,112 }, {224,128 }, {224,144 }, {224,160 }, {224,176 },
        { 0,  0 }, {16,  0 }, {32,  0 }, {48,  0 }, {64,  0 }, {80,  0 }, {96,  0 }, {112,  0 },
        {128,  0 }, {144,  0 }, {160,  0 }, {176,  0 }, {192,  0 }, {208,  0 }, {240,  0 }, { 0, 16 },
        {24, 16 }, {40, 16 }, {56, 16 }, {72, 16 }, {88, 16 }, {104, 16 }, {120, 16 }, {136, 16 },
        {152, 16 }, {168, 16 }, {184, 16 }, {200, 16 }, {216, 16 }, {240, 16 }, { 0, 32 }, {28, 32 },
        {44, 32 }, {60, 32 }, {76, 32 }, {92, 32 }, {108, 32 }, {124, 32 }, {140, 32 }, {156, 32 },
        {172, 32 }, {188, 32 }, {204, 32 }, {220, 32 }, {244, 32 }, { 0, 48 }, {44, 48 }, {60, 48 },
        {76, 48 }, {92, 48 }, {108, 48 }, {124, 48 }, {140, 48 }, {156, 48 }, {172, 48 }, {188, 48 },
        {204, 48 }, {220, 48 }, {236, 48 }, { 0, 64 }, {20, 64 }, {40, 64 }, {60, 64 }, {80, 64 },
        {100, 64 }, {120, 64 }, {136, 64 }, {152, 64 }, {168, 64 }, {184, 64 }, {200, 64 }, {216, 64 },
    },
    {   // flags
        2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    },
};
#endif

/* ------------------------------------------------------------------
 * Battery indicator on LEDs 0-7.
 *
 * Charging state (USB cable present):
 *   green pulse (1s on / 1s off) — distinguishes from the white "full"
 *   band. The CH582F module often reports 0 or a stale percent while on
 *   mains power, so the discharge band is NOT used while charging.
 *
 * Discharging (on battery, wireless transport):
 *   white  (> 40%), orange (> 20%), red (<= 20%).
 *
 * Charging is determined by:
 *   1. transport == TRANSPORT_USB  (keyboard powered by USB mains)
 *   2. MM_BAT_CABLE_PIN (B9) reads high (USB cable connected while on BT)
 * B9 polarity is unverified — define MM_BAT_CABLE_INVERT in config.h if
 * B9 is active-low. Use tools/battery_query.py to verify the raw B9 read.
 * ------------------------------------------------------------------ */
#ifndef BAT_INDICATOR_LED_BEGIN
#    define BAT_INDICATOR_LED_BEGIN 0
#endif
#ifndef BAT_INDICATOR_LED_COUNT
#    define BAT_INDICATOR_LED_COUNT 8
#endif

static bool battery_is_charging(void) {
    bool charging = (get_transport() == TRANSPORT_USB);
#ifdef MM_BAT_CABLE_PIN
#    ifdef MM_BAT_CABLE_INVERT
    if (!gpio_read_pin(MM_BAT_CABLE_PIN)) charging = true;
#    else
    if (gpio_read_pin(MM_BAT_CABLE_PIN)) charging = true;
#    endif
#endif
    return charging;
}

static void battery_indicator_render(uint8_t led_min, uint8_t led_max) {
    /* Use the documented battery_get_percent() API, which is fed by the
     * custom driver in wireless/battery_custom.c -> *md_getp_bat(). */
    uint8_t level = battery_get_percent();

    uint8_t r, g, b;

    if (battery_is_charging()) {
        /* Green pulse while charging (1s on / 1s off). */
        if ((timer_read() % 2000) < 1000) {
            r = 0; g = 255; b = 0;   /* green */
        } else {
            r = 0; g = 0;   b = 0;   /* off */
        }
    } else {
        /* Discharging: color band by percent. Only light up once the
         * module has actually reported a level (0 is the "on mains"
         * sentinel from the CH582F, not a real 0%). */
        if (level == 100) {
            r = 255; g = 0; b = 0;   /* off */
        } else if (level > BAT_LEVEL_GOOD) {
            r = 0; g = 0; b = 0; /* white */
        } else if (level > BAT_LEVEL_WARN) {
            r = 255; g = 165; b = 0;   /* orange */
        } else {
            r = 255; g = 0;   b = 0;   /* red */
        }
    }

    for (uint8_t i = BAT_INDICATOR_LED_BEGIN; i < BAT_INDICATOR_LED_BEGIN + BAT_INDICATOR_LED_COUNT; i++) {
        if (i >= led_min && i < led_max) {
            rgb_matrix_set_color(i, r, g, b);
        }
    }
}

/* ------------------------------------------------------------------
 * Number-row battery bar (Fn held => Fn+Space style display).
 *
 * While the Fn layer (1 or 3) is held, the number keys 1-0 render as a
 * 10-segment bar, each segment ~10%:
 *
 *   discharging:  ceil(percent/10) segments in red (KC_1 = lowest)
 *   charging:     all segments in a green pulse (sweep)
 *   no reading:   nothing (percent 0 is the mains sentinel)
 *
 * Number keys 1-0 map to LED indices 9-18 (matrix row 0, cols 1-10).
 * ------------------------------------------------------------------ */
#define BAT_NUM_BAR_LED_BEGIN 9
#define BAT_NUM_BAR_LED_COUNT 10

static void battery_number_bar_render(uint8_t led_min, uint8_t led_max) {
    uint8_t level = battery_get_percent();

    if (battery_is_charging()) {
        /* Charging: green sweep across all ten segments. */
        uint8_t phase = (timer_read() / 120) % (BAT_NUM_BAR_LED_COUNT * 2);
        for (uint8_t i = 0; i < BAT_NUM_BAR_LED_COUNT; i++) {
            uint8_t led = BAT_NUM_BAR_LED_BEGIN + i;
            if (led < led_min || led >= led_max) continue;
            if (i <= phase && phase < i + BAT_NUM_BAR_LED_COUNT) {
                rgb_matrix_set_color(led, 0, 255, 0);
            } else {
                rgb_matrix_set_color(led, 0, 0, 0);
            }
        }
        return;
    }

    /* Discharging: 0 is the "on mains / not yet read" sentinel, so a
     * 0% level must not be drawn as an empty-but-red bar. */
    if (level == 0) {
        return;
    }

    uint8_t lit = (level + 9) / 10; /* ceil(percent/10), 1..10 */
    for (uint8_t i = 0; i < BAT_NUM_BAR_LED_COUNT; i++) {
        uint8_t led = BAT_NUM_BAR_LED_BEGIN + i;
        if (led < led_min || led >= led_max) continue;
        if (i < lit) {
            rgb_matrix_set_color(led, 255, 0, 0); /* red */
        } else {
            rgb_matrix_set_color(led, 0, 0, 0);
        }
    }
}

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    battery_indicator_render(led_min, led_max);

    /* Fn held (layer 1 or 3) => show the 10-segment battery bar on the
     * number row, mirroring the stock firmware's Fn+Space indicator. */
    if (IS_LAYER_ON(1) || IS_LAYER_ON(3)) {
        battery_number_bar_render(led_min, led_max);
    }
    return true;
}

/* ------------------------------------------------------------------
 * USB-transport battery polling.
 *
 * wireless_task() only sends MD_SND_CMD_DEVCTRL_INQVOL when the active
 * transport is NOT USB, so while on USB the module percent would go
 * stale. Poll here too so battery_get_percent() (and the indicator)
 * tracks the level while on mains power. battery_task() in
 * quantum/battery/battery.c reads the updated *md_getp_bat() every
 * BATTERY_SAMPLE_INTERVAL (3s) and fires battery_percent_changed_user.
 * ------------------------------------------------------------------ */
void housekeeping_task_user(void) {
    static uint32_t bat_timer = 0;

    if (get_transport() != TRANSPORT_USB) {
        return; /* wireless_task() already polls for us */
    }

    if (timer_elapsed32(bat_timer) >= (WLS_INQUIRY_BAT_TIME)) {
        if (md_inquire_bat()) {
            bat_timer = timer_read32();
        }
    }
}

/* ------------------------------------------------------------------
 * Device-switch keycodes.
 *
 * OUT_<dev> selects that device. We currently pass reset=false so the
 * module prefers to reconnect to a stored peer; if none is stored, the
 * module falls back to advertise. To force a full re-pair (clear stored
 * pairing + enter pairing mode), map WPAIR onto the currently-active
 * slot, or change the reset argument to true below.
 *
 * Workflow for first-time pairing on a new host:
 *   1. press OUT_BT2 while the host scans
 *   2. (optional) press WPAIR if it does not show up
 *   3. wait for 0x5B 0x32 (connected)
 *
 * WUNPAIR clears the stored peer for whichever slot is currently active.
 * ------------------------------------------------------------------*/
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (!record->event.pressed) {
        return true;
    }

    switch (keycode) {
        case OUT_USB:  { switch_devs(DEVS_USB,  false); break; }
        case OUT_BT1:  { switch_devs(DEVS_BT1,  false); break; }
        case OUT_BT2:  { switch_devs(DEVS_BT2,  false); break; }
        case OUT_BT3:  { switch_devs(DEVS_BT3,  false); break; }
        case OUT_BT4:  { switch_devs(DEVS_BT4,  false); break; }
        case OUT_BT5:  { switch_devs(DEVS_BT5,  false); break; }
        case OUT_2G4:  { switch_devs(DEVS_2G4,  false); break; }
        case WPAIR:    { md_send_devctrl(MD_SND_CMD_DEVCTRL_PAIR);  break; }
        case WUNPAIR:  { md_send_devctrl(MD_SND_CMD_DEVCTRL_CLEAN); break; }
        case WBAT:     { md_inquire_bat();                          break; }

        default: return true;
    }
    return false;
}

/**
 * @brief Power up the LED rail BEFORE ws2812_init() runs.
 *
 * Reverse-engineered from the original Lucky65 V3 firmware by disassembling
 * the stock binary and tracing BSRR (bit-set/reset) writes.
 *
 * PA8 — LED power enable (DCDC boost or RGB EN).
 * PA9 — secondary enable / gate driver (driven high after PA8).
 *
 * NOTE: PA9 is NOT the UART TX — the CH582F UART is on PC10/PC11 (UART3).
 * The earlier assumption that PA9 was UART1 TX was wrong; the WB32FQ95
 * memory map (GPIOA=0x40000000, GPIOC=0x40000800) differs from STM32,
 * and the original firmware uses UART3 on GPIOC pins 10/11.
 *
 * This function runs during keyboard_pre_init() -> keyboard_pre_init_user(),
 * which fires BEFORE keyboard_init() -> rgb_matrix_init() -> ws2812_init().
 */
void keyboard_pre_init_user(void) {
    /* PA8 — LED power enable (DCDC boost or RGB EN).
     * Original firmware: GPIOA->BSRR = 0x01000000 (RESET PA8)
     *                    GPIOA->BSRR = 0x00000100 (SET   PA8)
     */
    gpio_set_pin_output(A8);
    gpio_write_pin_low(A8);
    wait_ms(2);
    gpio_write_pin_high(A8);

    /* PA9 — secondary enable / gate driver.
     * Original firmware: GPIOA->BSRR = 0x00000200 (SET PA9)
     * Driven high immediately after PA8, no reset pulse.
     */
    gpio_set_pin_output(A9);
    gpio_write_pin_high(A9);

#ifdef MM_BAT_CABLE_PIN
    /* B9 — USB cable-detect / charge indicator (input). */
    gpio_set_pin_input(MM_BAT_CABLE_PIN);
#endif

    /* Let the VLED rail stabilize before ws2812_init() runs */
    wait_ms(10);
}

void keyboard_post_init_user(void) {
#ifdef WIRELESS_DEBUG
    /* Stream CH582F UART frames to `qmk console` immediately. DB_TOGG on
     * Layer 1 turns it off at runtime. */
    debug_enable = true;
#endif

    /* 1. Force defaults into EEPROM (overwrites stale/corrupt data) */
    eeconfig_update_rgb_matrix_default();

    /* 2. Ensure enable bit is set (default_ON may be overridden, but be explicit) */
    rgb_matrix_enable();

    /* 3. Ensure the first rendered frame uses our target mode/colour */
    rgb_matrix_mode(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_sethsv(RGB_MATRIX_DEFAULT_HUE, RGB_MATRIX_DEFAULT_SAT, RGB_MATRIX_DEFAULT_VAL);
    rgb_matrix_set_flags(RGB_MATRIX_DEFAULT_FLAGS);

    /* 4. Initialise the CH582F wireless module and boot to USB transport.
     *
     * wireless_init() configures UART1 (PA9/PA10, AF7, 115200) and the
     * protocol state machine. set_transport(TRANSPORT_USB) wires the
     * ChibiOS host driver so USB HID works immediately; the Fn-layer
     * OUT_BT* / OUT_2G4 keycodes swap to the wireless_driver at runtime.
     *
     * housekeeping_task_kb() is provided by wireless.c and pumps both
     * md_main_task() (UART TX/RX) and lpwr_task() (sleep/wake) every
     * USB poll, so we do NOT redefine it here. */
    wireless_init();
    set_transport(TRANSPORT_USB);
}

/* ------------------------------------------------------------------
 * RAW HID battery query endpoint (VIA-compatible).
 *
 * VIA is enabled at the keyboard level, so VIA's raw_hid_receive()
 * intercepts all RAW HID traffic. v3.c's via_command_kb() handles
 * encoder/DFU commands and forwards unhandled commands to this weak
 * hook via via_command_user().
 *
 * Host sends [0x30, 0, 0, ...] (32 bytes). Firmware replies:
 *   [0x30, percent, charging, transport, module_state, valid, 0, ...]
 *
 * percent       battery_get_percent() (0-100; last known good level — the
 *               CH582F reports 0x5C 00 while on USB mains, see notes)
 * charging      1 if on USB transport or MM_BAT_CABLE_PIN high
 * transport     get_transport() raw enum (0 NONE, 1 USB, 2 WLS)
 * module_state  *md_getp_state() (0 NONE, 1 PAIRING, 2 CONNECTED, ...)
 * valid         1 once the module has delivered a real battery report;
 *               0 means percent is the "on mains / not read yet" sentinel
 *
 * Command 0x30 is outside VIA (0x01-0x15) and v3.c encoder (0x20/0x21)
 * ranges. Also triggers md_inquire_bat() so the next poll gets a
 * fresh sample. See tools/battery_query.py for the host-side client.
 * ------------------------------------------------------------------ */
bool via_command_user(uint8_t *data, uint8_t length) {
    if (length < 1 || data[0] != 0x30) {
        return false; /* not our command, let VIA handle it */
    }

    uint8_t response[32] = {0}; /* RAW_EPSIZE — QMK RAW HID packet size */
    response[0] = 0x30;
    response[1] = battery_get_percent();
    response[2] = battery_is_charging() ? 1 : 0;
    response[3] = (uint8_t)get_transport();
    response[4] = *md_getp_state();
    response[5] = md_bat_received() ? 1 : 0;
    raw_hid_send(response, sizeof(response));

    /* Force a fresh inquiry so the next poll gets an updated % */
    md_inquire_bat();
    return true;
}

/* ------------------------------------------------------------------
 * Battery level change callback (documented QMK battery feature API).
 * Called by battery_task() when battery_get_percent() changes. The
 * indicator re-renders automatically every RGB matrix frame, so no
 * explicit action is needed here — but this is a useful hook for
 * future low-battery alerts or RAW HID push notifications.
 * ------------------------------------------------------------------ */
void battery_percent_changed_user(uint8_t level) {
    dprintf("[battery] percent changed: %u%%\n", level);
}
