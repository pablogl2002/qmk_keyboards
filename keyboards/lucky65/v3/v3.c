// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later

#include "quantum.h"
#include "raw_hid.h"
#include "dynamic_keymap.h"

void keyboard_pre_init_kb(void) {
    gpio_set_pin_output(A5);
    gpio_write_pin_high(A5);
    keyboard_pre_init_user();
}

/* Weak hook for keymap-level custom VIA commands. Return true if handled
 * (including calling raw_hid_send), false to let VIA process normally. */
bool via_command_user(uint8_t *data, uint8_t length) __attribute__((weak));
bool via_command_user(uint8_t *data, uint8_t length) {
    return false;
}

/*
 * Matrix-independent DFU entry + VIA encoder protocol compat.
 *
 * The VIA web app uses command IDs 0x20/0x21 for encoder keymap,
 * while QMK 0.33 defines them as 0x14/0x15. Intercept both sets.
 */
bool via_command_kb(uint8_t *data, uint8_t length) {
    uint8_t *command_id   = &(data[0]);
    uint8_t *command_data = &(data[1]);

    switch (*command_id) {
        case id_bootloader_jump: {
            raw_hid_send(data, length);
            wait_ms(15);
            bootloader_jump();
            return true;
        }

        case 0x20:
        case 0x14: {
            uint16_t keycode = dynamic_keymap_get_encoder(
                command_data[0],
                command_data[1],
                command_data[2] != 0
            );
            command_data[3] = keycode >> 8;
            command_data[4] = keycode & 0xFF;
            raw_hid_send(data, length);
            return true;
        }

        case 0x21:
        case 0x15: {
            dynamic_keymap_set_encoder(
                command_data[0],
                command_data[1],
                command_data[2] != 0,
                (command_data[3] << 8) | command_data[4]
            );
            raw_hid_send(data, length);
            return true;
        }

        default:
            return via_command_user(data, length);
    }
}
