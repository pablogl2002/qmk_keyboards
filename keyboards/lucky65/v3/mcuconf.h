// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include_next <mcuconf.h>

#undef WB32_SPI_USE_SPIM2
#define WB32_SPI_USE_SPIM2 TRUE
