// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include_next <mcuconf.h>

#undef WB32_SPI_USE_SPIM2
#define WB32_SPI_USE_SPIM2 TRUE

/* UART3 on PC10 (TX) / PC11 (RX) AF7 — CH582F wireless module.
 * Reverse-engineered from original_firmware.bin: the stock firmware
 * configures GPIOC pins 10/11 with AF7 and uses UART3 at 0x40008400. */
#undef WB32_SERIAL_USE_UART1
#define WB32_SERIAL_USE_UART1 FALSE
#undef WB32_SERIAL_USE_UART3
#define WB32_SERIAL_USE_UART3 TRUE
