// Copyright 2025 pegi
// SPDX-License-Identifier: GPL-2.0-or-later

#include <stdbool.h>
#include <stdint.h>
#include "module.h"

/* Stock parity: expose the raw CH582F battery percentage, including 0%.
 * Charging/shutdown handling lives in keymap.c and uses PA7/PA15 so a real
 * 0% on battery is not confused with the USB-mains 0x5C 00 sentinel. */
void battery_driver_init(void) {
}

uint8_t battery_driver_sample_percent(void) {
    return *md_getp_bat();
}
