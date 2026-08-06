# RGB LED Debug Report — Lucky65 V3

> **Historical record.** The `keymaps/rgb/` keymap referenced below was an
> intermediate step during the RGB work; it has been removed and the working
> WS2812 driver + RGB config were consolidated into `keymaps/my-lucky/`
> (along with the custom `ws2812_custom.c` and `WS2812_DRIVER = custom` in
> `rules.mk`). Read this as a post-mortem of the journey, not as a path
> you can still `qmk flash` today.

## Objective
Get WS2812 RGB LEDs working on the lucky65 V3 keyboard (WB32FQ95 MCU) using QMK's RGB Matrix feature.

## Constraint
Only the `keymaps/rgb/` directory may be modified. Keyboard-level files (`keyboard.json`, `v3.c`, `readme.md`, `default/`) must remain untouched. The keyboard-level `halconf.h` and `mcuconf.h` files are allowed since they are new files that don't exist in the stock tree.

---

## Hardware

| Parameter | Value |
|-----------|-------|
| MCU | WB32FQ95 (Cortex-M3, 72 MHz) |
| WS2812 pin | PB15 (per `keyboard.json`) |
| WS2812 LEDs | 72 (per `keyboard.json` layout — 72 physical LEDs) |
| RGB_MATRIX_LED_COUNT | 72 (set in config.h, matching keyboard.json) |
| Encoder pins | B7 (pin_a), B6 (pin_b) |
| Bootloader | wb32-dfu (ROM DFU, VID 0x342D) |
| USB PID | 0xE538 |

### Pin Alternate Function Mapping (from Westberry datasheet)
Confirmed via WB32FQ95xC YAML data from [emolitor/WestberryTech-WB32](https://github.com/emolitor/WestberryTech-WB32):

**PB15 (pin 28):**
| AF | Function |
|----|----------|
| AF1 | TIM1_CH3N |
| AF3 | I2S_SD0 |
| **AF5** | **SPIM2_MO** (Master Out / MOSI) ← what we need |
| AF6 | SPIS2_SI |

**SPIM2 peripheral:**
- Base address: 0x40009000
- Clock bus: APB2 (RCC_APB2ENR_SPIM2EN)
- Interrupt: SPIM2_IRQn = 27, vector VectorAC
- DMA: DMAC2 handshake 0 (RX), 1 (TX)

---

## Files Involved

### Keyboard-level (created by us, allowed)
| File | Purpose |
|------|---------|
| `keyboards/lucky65/v3/halconf.h` | Enables `HAL_USE_SPI TRUE` |
| `keyboards/lucky65/v3/mcuconf.h` | Enables `WB32_SPI_USE_SPIM2 TRUE` |

### Keymap-level (`keymaps/rgb/`)
| File | Purpose |
|------|---------|
| `config.h` | RGB defaults + WS2812 SPI config |
| `rules.mk` | `WS2812_DRIVER = spi` |
| `keymap.c` | Key layout, encoder map, `keyboard_post_init_user()` |

---

## Attempts Summary

### Attempt 1: Bitbang WS2812 Driver (stock keyboard.json)
**Files changed:** `keymaps/rgb/` (initial creation)
**What was done:**
- Copied `default/` keymap to `rgb/`
- Set `keyboard.json` ws2812 pin to B15
- Added `keyboard_post_init_user()` with `eeconfig_update_rgb_matrix_default()` + `rgb_matrix_enable()` + color configuration
- RGB Matrix uses `keyboard_post_init_user()` instead of `matrix_scan_user()` for one-shot init

**Result:** ❌ LEDs do not light up.
**Evidence:** VIA shows correct blue (#0000ff) in lighting UI — software layer is working, but physical LEDs remain off.

**Hypothesis from this attempt:** Bitbang WS2812 timing may be incorrect for WB32FQ95 (NOP fudge factor of 0.4 might not be calibrated for 72 MHz Cortex-M3).

---

### Attempt 2: SPI WS2812 Driver (community reference pattern)
**Files changed:** `config.h`, `rules.mk`, `halconf.h`, `mcuconf.h`
**What was done:**
- Changed `WS2812_DRIVER = spi` in `rules.mk`
- Added `WS2812_SPI_DRIVER SPIDM2` and `WS2812_SPI_DIVISOR 16` to `config.h`
- Created `halconf.h` with `HAL_USE_SPI TRUE`
- Created `mcuconf.h` with `WB32_SPI_USE_SPIM2 TRUE`
- Modeled after community lucky65v3 which uses `SPIDM2` with divisor 16 and default `WS2812_SPI_MOSI_PAL_MODE` (defaults to 5)

**Result:** ❌ LEDs do not light up.
**Evidence:**
- Both `lucky65/v3:default` and `lucky65/v3:rgb` compile cleanly
- VIA still shows correct color in UI
- Binary size: 39,196 bytes (rgb) vs 38,748 bytes (default)

**Observation from this attempt:** The community lucky65v3 reference uses identical SPI config (`SPIDM2`, divisor 16, AF5 default). If it works on that hardware revision, it should work on this one — unless the PCB revision has different WS2812 pin routing.

---

### Attempt 3: Increased GPIO Drive Current + Synchronous SPI Send
**Files changed:** `keymaps/rgb/config.h`, `keymaps/rgb/keymap.c`
**What was done:**
1. **Increased drive current:** Added `palSetLineMode(WS2812_DI_PIN, ...)` in `keyboard_post_init_user()` with:
   - `PAL_MODE_ALTERNATE(5)` — SPIM2 MOSI AF
   - `PAL_OUTPUT_TYPE_PUSHPULL`
   - `PAL_OUTPUT_SPEED_HIGHEST`
   - `PAL_WB32_CURRENT_LEVEL3` (maximum drive strength)
   
   Rationale: The SPI SCK config in `chibios_config.h` uses `CURRENT_LEVEL3`, but the WS2812 driver defaults to `CURRENT_LEVEL0` (minimum). The weak drive could fail to produce valid logic levels at the first LED.

2. **Added `#define WS2812_SPI_SYNC`:** Makes SPI send synchronous — `ws2812_flush()` blocks until the full frame (data + reset period) completes. Prevents the RGB matrix task from starting a new frame before the previous one finishes, which could cause a premature reset.

**Result:** ⏳ Not yet tested on hardware. Compiles cleanly.

---

## Key Code Analysis Findings

### WS2812 SPI Encoding (from `ws2812_spi.c`)
- Each WS2812 byte is encoded as 4 SPI bytes
- `get_protocol_eq()` produces 0x88 for "0" (10001000b) and 0xEE for "1" (11101110b)
- Each nibble encodes one WS2812 bit: `1000` = "0", `1110` = "1"
- At 4.5 MHz SPI clock (72 MHz / 16):
  - T0H = 222 ns (WS2812 spec: 200-500ns ✓)
  - T1H = 666 ns (WS2812 spec: 550-850ns ✓)
  - Total bit period = 888 ns (WS2812 spec: 650-1850ns ✓)
- **Timing is within spec!** The encoding should work.

### WB32 GPIO Configuration (`_pal_lld_setgroupmode`)
The function writes ALL configuration registers (MODER, OTYPER, OSPEEDR, PUPDR, CURRENT, AFRL, AFRH) using multiplier patterns. The `CFGMSK` register at offset 0x30 protects non-targeted pins from modification. This is confirmed working because the encoder (B6/B7) and matrix operate normally.

### WB32 SPI LLD (`hal_spi_lld.c`)
- `spi_lld_select` / `spi_lld_unselect` are no-ops (hardware NSS is managed via SER register)
- SPIM2 clock enabled via `rccEnableSPIM2()`
- SPI configured as: 8-bit data, Motorola SPI format, TX_AND_RX mode
- Interrupt-driven transfer using TX FIFO threshold
- ISR properly discards RX data when `rx_buf == NULL` (send-only mode)
- DMA is NOT used by the SPI WS2812 driver

### SPI Reset Period
- `RESET_SIZE = 112` bytes of zeros (1000 * 280us / (2 * 1250ns))
- At 4.5 MHz: 112 * 8 / 4.5 MHz = **199 µs** of MOSI low
- WS2812 requires > 50 µs — well within spec

---

## Reference Comparison: Community Lucky65 V3

| Feature | Community | Pegi's V3 |
|---------|-----------|-----------|
| MCU | WB32FQ95 | WB32FQ95 |
| WS2812 pin | B15 | B15 |
| WS2812 driver | SPI | SPI (overridden) |
| SPI driver | SPIDM2 | SPIDM2 |
| Divisor | 16 | 16 |
| PAL mode | **default AF5** (not set) | **AF5** (explicit) |
| `"driver":` in keyboard.json | **`"spi"`** | **not set** (defaults to bitbang) |
| Encoder | C9/C8 | B7/B6 |
| Matrix cols | B0-B7, C12, D2, B10 | C0-C3, A6, B10-B14, A10, C6-C9 |
| Matrix rows | (different) | A1-A4, C13 |
| USB PID | (different) | 0xE538 |

**Key difference:** Community keyboard.json specifies `"driver": "spi"` at the keyboard level. Pegi's does not, so the `rules.mk` override in the keymap is required.

---

## Reference Comparison: moky/moky67

| Feature | moky67 | Pegi's V3 |
|---------|--------|-----------|
| MCU | WB32FQ95 | WB32FQ95 |
| WS2812 pin | B15 | B15 |
| Encoder | B6/B7 (same!) | B6/B7 |
| SPI driver | SPIDM2 | SPIDM2 |
| **PAL mode** | **AF0** | **AF5** |
| Divisor | (not set → default 16) | 16 |

The moky67 uses `WS2812_SPI_MOSI_PAL_MODE 0` — but per the WB32FQ95 datasheet, **PB15 has no AF0 defined**. AF5 is the correct mapping for SPIM2_MO. This suggests moky67's configuration may be incorrect (or uses a different chip revision with different AF mapping).

---

## Remaining Hypotheses (Untested)

### Hypothesis A: Signal integrity / current drive
**Likelihood:** Medium
**What to try already in current build:** `PAL_WB32_CURRENT_LEVEL3` in `keyboard_post_init_user()`

### Hypothesis B: SPI transfer timing / partial frames
**What to try already in current build:** `WS2812_SPI_SYNC`

### Hypothesis C: PAL mode mismatch
**What to try:** Change `WS2812_SPI_MOSI_PAL_MODE` to 0 (matching moky67 despite datasheet conflict). Could also try other values (1, 2, 3, 4, 6, 7).

### Hypothesis D: SPI clock frequency mismatch
**What to try:** Change `WS2812_SPI_DIVISOR`:
- 8 → 9 MHz (too fast for WS2812? T0H=111ns borderline)
- 32 → 2.25 MHz (slower pulses, T1H=1.33µs may be too long)
- 24 → 3 MHz
- 12 → 6 MHz

### Hypothesis E: Hardware issue
**What to try:** Probe B15 with oscilloscope/logic analyzer to verify signal presence, amplitude, and timing. Check LED power supply voltage.

### Hypothesis F: SPI peripheral conflict
The SPI SCK (PB13, AF5) and MISO (PB14, AF5) pins are also set to AF5 by the `_pal_lld_setgroupmode` function. If these pins are connected to something that pulls them to wrong levels, it could interfere with SPIM2 operation. However, CFGMSK should protect them.

### Hypothesis G: DMA-based SPI transfer
The current interrupt-based SPI transfer could have FIFO underflow under heavy interrupt load. Using DMA (DMAC2 handshake 1 for TX) would guarantee continuous data flow. This requires modifying the SPI WS2812 driver to use DMA on WB32.

---

## Summary of Status

| Attempt | Configuration | Result |
|---------|--------------|--------|
| 1. Bitbang | WS2812_DRIVER = bitbang (default) | ❌ LEDs off |
| 2. SPI, AF5, divisor 16 | WS2812_DRIVER = spi, SPIDM2, /16 | ❌ LEDs off |
| 3. SPI + max drive + sync | Attempt 2 + CURRENT_LEVEL3 + WS2812_SPI_SYNC | ⏳ Not tested yet |

Current binary compiles clean. Next step: **flash and test Attempt 3 firmware**.
