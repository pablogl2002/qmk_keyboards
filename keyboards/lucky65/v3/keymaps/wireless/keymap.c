// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "wireless.h"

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
        KC_SLSH, KC_RSFT, KC_UP,   KC_COMM,KC_LCTL, KC_LGUI,KC_LALT, KC_SPC,
        KC_SPC,  KC_SPC,  KC_MUTE, KC_RALT,KC_RALT, MO(1),  KC_LEFT, KC_DOWN,
        KC_RGHT
    ),

    /* ---- Fn layer: function + wireless device switching ----
     *
     * Top row labels the layer (QK_BOOT on Esc).
     * Number row becomes device-select: OUT_USB / OUT_BT1..BT5 / OUT_2G4.
     * Pair commands (WPAIR = force re-pair, WUNPAIR = clear pairing,
     * WBAT = poll battery) on Q/W/E row.
     * Media on bottom row (as the default keymap).
     */
    [1] = LAYOUT(
        QK_BOOT, OUT_USB, OUT_BT1, OUT_BT2,OUT_BT3, OUT_BT4,OUT_BT5, OUT_2G4,
        _______, _______, _______,  _______, _______,_______, _______, _______,
        WPAIR,   WUNPAIR, WBAT,     _______, _______,_______, _______, _______,
        _______, _______, _______,  _______, _______,_______, _______, _______,
        _______, _______, _______,  _______, _______,_______, _______, _______,
        _______, _______, _______,  _______, _______,_______,          _______,
        _______, _______, _______,  _______, _______,_______, _______, _______,
        _______, _______, _______,  _______, _______,_______, _______, _______,
        _______, _______, _______,  _______, _______,_______, KC_MPRV, KC_VOLD,
        KC_MNXT
    ),
};

#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [1] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
};
#endif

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