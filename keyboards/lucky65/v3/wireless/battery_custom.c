// Copyright 2025 emolitor (github.com/emolitor)
// SPDX-License-Identifier: GPL-2.0-or-later

#include <stdbool.h>
#include <stdint.h>
#include "module.h"

static uint8_t last_good = 0;

void battery_driver_init(void) {
    last_good = 0;
}

uint8_t battery_driver_sample_percent(void) {
    uint8_t level = *md_getp_bat();

    /* The CH582F replies 0x5C 00 while the keyboard is powered by USB
     * mains — that is a "mains powered" sentinel, not a real 0 % level.
     * Remember the last genuine reading (only accepted once the module has
     * actually delivered a battery report) so battery_get_percent() does
     * not bounce to 0 every time the cable is plugged in. A genuinely empty
     * battery is signalled by the 0x5B 0x22 power-off event (bat = 0 +
     * md_receive_bat_critical_cb()), which forces sleep, so the raw 0 from
     * the sentinel never needs to be surfaced here. */
    if (md_bat_received() && level > 0) {
        last_good = level;
    }

    return last_good;
}
