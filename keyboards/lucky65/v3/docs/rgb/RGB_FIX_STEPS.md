# Lucky65 V3 RGB LED Fix Steps

> **Historical record.** The `keymaps/rgb/` keymap referenced below was an
> intermediate step during the RGB work; it has been removed and the working
> WS2812 driver + RGB config were consolidated into `keymaps/my-lucky/`
> (along with the custom `ws2812_custom.c` and `WS2812_DRIVER = custom` in
> `rules.mk`). Read this as the journey to the working solution, not as a
> path you can still `qmk flash` today.

This is a sequence of prompts you can feed to an AI assistant (or execute manually) to fix the WS2812 RGB LEDs on the lucky65 V3 keyboard.

**Constraint:** Only files inside `keyboards/lucky65/v3/keymaps/rgb/` may be modified. Keyboard-level files (`keyboard.json`, `v3.c`, etc.) must remain untouched.

---

## Step 1 — Set SPI Divisor to 24 and PAL mode to 0

**File:** `keyboards/lucky65/v3/keymaps/rgb/config.h`

**Prompt:**

```
I have a lucky65 V3 keyboard (WB32FQ95 MCU) with WS2812 RGB LEDs using the SPI driver (SPIM2 on PB15). My current config.h uses WS2812_SPI_DIVISOR 16 (4.5 MHz) and does not set WS2812_SPI_MOSI_PAL_MODE (defaults to 5).

I need to change two things:
1. Set WS2812_SPI_DIVISOR to 24 instead of 16. This matches the community lucky65v2 firmware which shipped with divisor 24 on the same WB32FQ95+B15+SPIDM2 hardware. The slower clock (3 MHz vs 4.5 MHz) reduces risk of signal integrity issues and SPI FIFO underruns that can corrupt the WS2812 bitstream.
2. Add WS2812_SPI_MOSI_PAL_MODE 0 and WS2812_SPI_SCK_PAL_MODE 0. This matches the upstream QMK keyboard moky/moky67 which uses the same WB32FQ95+B15+SPIDM2 combo. The datasheet documents PB15 AF5 as SPIM2_MO, but the WB32 PAL hardware appears to map SPI alternate functions implicitly when the peripheral clock is enabled; setting AFR=0 in the AFR register (rather than AFR=5) avoids any conflict with the implicit mapping.
3. Remove WS2812_SPI_SYNC. This was added to prevent partial frames, but the async path (`spiStartSend`) is what all reference implementations use. The synchronous path can block rgb_matrix_task and cause missed matrix scans.

Read the file first, then make the changes.
```

**What changes:**

| Old | New |
|-----|-----|
| `#define WS2812_SPI_DIVISOR 16` | `#define WS2812_SPI_DIVISOR 24` |
| *(not present)* | `#define WS2812_SPI_MOSI_PAL_MODE 0` |
| *(not present)* | `#define WS2812_SPI_SCK_PAL_MODE 0` |
| `#define WS2812_SPI_SYNC` | *(remove this line and its comment)* |
| GPIO drive current override block | *(move to Step 2 logic change)* |

**Expected `config.h` after step 1:**

```c
// Copyright 2024 pegi
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#define RGB_MATRIX_DEFAULT_ON true
#define RGB_MATRIX_DEFAULT_MODE RGB_MATRIX_SOLID_COLOR
#define RGB_MATRIX_DEFAULT_HUE 170
#define RGB_MATRIX_DEFAULT_SAT 255
#define RGB_MATRIX_DEFAULT_VAL 180
#define RGB_MATRIX_DEFAULT_SPD 0
#define RGB_MATRIX_DEFAULT_FLAGS LED_FLAG_ALL
#define RGB_MATRIX_LED_COUNT 72

/* SPI WS2812 — SPIM2 on PB15.
 * Divisor 24 = 3 MHz (72 MHz APB2 / 24). Matches community lucky65v2 reference.
 * PAL mode 0 matches upstream moky/moky67 (same WB32FQ95+B15+SPIDM2 hardware).
 * The WB32 SPI pins are implicitly routed when the peripheral clock is enabled;
 * setting AFR=0 rather than AFR=5 avoids overriding the default mapping. */
#define WS2812_SPI_DRIVER SPIDM2
#define WS2812_SPI_DIVISOR 24
#define WS2812_SPI_MOSI_PAL_MODE 0
#define WS2812_SPI_SCK_PAL_MODE 0
```

---

## Step 2 — Remove GPIO drive override from keymap.c

**File:** `keyboards/lucky65/v3/keymaps/rgb/keymap.c`

**Prompt:**

```
I have a lucky65 V3 keyboard keymap.c that overrides WS2812_DI_PIN GPIO configuration in keyboard_post_init_user():

    palSetLineMode(WS2812_DI_PIN,
                   PAL_MODE_ALTERNATE(5) |
                   PAL_OUTPUT_TYPE_PUSHPULL |
                   PAL_OUTPUT_SPEED_HIGHEST |
                   PAL_WB32_CURRENT_LEVEL3);

This is no longer needed because:
1. Now that WS2812_SPI_MOSI_PAL_MODE is defined to 0 in config.h, ws2812_spi.c:ws2812_init() will apply PAL_MODE_ALTERNATE(0) | PAL_OUTPUT_TYPE_PUSHPULL automatically. My override that uses PAL_MODE_ALTERNATE(5) would fight with the init-time value and set the wrong alternate function (5 instead of 0), defeating the test.
2. Adding PAL_WB32_CURRENT_LEVEL3 for drive strength is best handled by modifying the WS2812 driver definition itself mechanism, not by post-init pin stomping.

Remove the entire palSetLineMode block (lines 69-84), keeping the eeconfig and rgb_matrix setup. Read the file first, then make the change.
```

**What changes:**

Remove these lines from `keyboard_post_init_user()`:
```c
    /* 4. Override WS2812 MOSI pin configuration with max drive current.
     *
     *    ws2812_spi.c:ws2812_init() sets B15 to PAL_MODE_ALTERNATE(5) |
     *    PAL_OUTPUT_TYPE_PUSHPULL, which defaults to CURRENT_LEVEL0
     *    (minimum drive). The SPI_SCK_FLAGS in chibios_config.h uses
     *    CURRENT_LEVEL3 (maximum) — duplicate that here for the WS2812
     *    data line so the signal has enough strength to reach the LEDs.
     *
     *    Note: WS2812_SPI_MOSI_PAL_MODE is defined inside ws2812_spi.c
     *    and NOT exported to headers, so we use the literal 5 directly.
     */
    palSetLineMode(WS2812_DI_PIN,
                   PAL_MODE_ALTERNATE(5) |
                   PAL_OUTPUT_TYPE_PUSHPULL |
                   PAL_OUTPUT_SPEED_HIGHEST |
                   PAL_WB32_CURRENT_LEVEL3);
```

**Expected `keyboard_post_init_user()` after step 2:**

```c
void keyboard_post_init_user(void) {
    /* Force known-good RGB defaults into EEPROM, overwriting any stale */
    eeconfig_update_rgb_matrix_default();

    /* Enable + initial mode/colour, in case the cfg init saw stale EEPROM */
    rgb_matrix_enable();
    rgb_matrix_mode(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_sethsv(RGB_MATRIX_DEFAULT_HUE, RGB_MATRIX_DEFAULT_SAT, RGB_MATRIX_DEFAULT_VAL);
    rgb_matrix_set_flags(RGB_MATRIX_DEFAULT_FLAGS);
}
```

---

## Step 3 — Add USB suspend protection

**File:** `keyboards/lucky65/v3/keymaps/rgb/config.h`

**Prompt:**

```
I need to add RGB_DISABLE_WHEN_USB_SUSPENDED to my keyboard's config.h. Without this define, the RGB matrix driver does not turn off the LEDs when the USB bus suspends (e.g., computer sleep). When the host suspends USB, the WS2812 driver data stream stops but the LED power rail stays live — the LEDs freeze on their last color and go out of sync with firmware, giving the false impression that the LEDs "don't work" on next wake.

The community lucky65v2 firmware includes this define. Add it right after the WS2812 SPI configuration block. Read the file first, then make the change.
```

**What changes:**

Add `#define RGB_DISABLE_WHEN_USB_SUSPENDED` after `WS2812_SPI_SCK_PAL_MODE 0`.

---

## Step 4 — Flash and verify

**Prompt:**

```
Now build and flash the firmware:

    cd ~/qmk_firmware
    make clean
    make lucky65/v3:rgb:flash

After flashing and unplugging/replugging the keyboard, verify:

1. The keyboard boots and keys register (VIA opens, all keys work).
2. RGB LEDs light up in SOLID_COLOR mode at hue=170 (blue with a touch of green).
3. The brightness is 180/255.

If the LEDs still don't light up, the issue is hardware-level:
- Probe PB15 on the MCU with an oscilloscope or logic analyzer. If you see valid 3 MHz SPI MOSI pulses (bit patterns 10001000 and 11101110 alternating), the firmware is driving the data line correctly and the problem is between PB15 pin and the first LED.
- Measure the VLED rail feeding the LED anodes. If 0 V, find the power-enable pin on the PCB. In the community lucky65v2, this was a dedicated GPIO (B12) driven high at boot. On V3, pin A5 is driven high in keyboard_pre_init_kb() — check if A5 is the V3 equivalent of VLED_EN. If it's not, trace the power-enable line and drive the correct GPIO high from keyboard_pre_init_user().
```

---

## If LEDs still don't light — Step 5: Hardware power-rail debug

**File:** `keyboards/lucky65/v3/keymaps/rgb/keymap.c`

**Prompt:**

```
The RGB LEDs still don't light after the SPI config changes. The hardware likely has a power-enable GPIO for the LED rail that is not being driven high.

The community lucky65v2 firmware uses:
    #define RGB_DRIVER_EN_PIN B12
with setPinOutput + writePinHigh in keyboard_pre_init_user() and via-keymap init functions.

On the lucky65 V3, the keyboard-level v3.c drives pin A5 high at boot:
    gpio_set_pin_output(A5);
    gpio_write_pin_high(A5);

But A5 may not be the actual LED power-enable pin. I need to:
1. Measure A5 voltage at boot — should be 3.3V continuously.
2. If A5 is NOT the RGB_EN pin: trace the PCB to find which pin controls the VLED power MOSFET/boost converter. Common candidates on WB32 keyboards: B12, B13, A6, A7, B1.
3. Once found, add to keyboard_pre_init_user() in my keymap.c:

    void keyboard_pre_init_user(void) {
        setPinOutput(RGB_EN_PIN);
        writePinHigh(RGB_EN_PIN);
        wait_ms(2);  // let rail settle
    }

Replace RGB_EN_PIN with the actual pin found by tracing. Read the file first, then make the change.
```

**What changes:**

Add `keyboard_pre_init_user()` function to `keymap.c`:

```c
void keyboard_pre_init_user(void) {
    /* Enable the LED power rail before ws2812_init() runs.
     * <PIN> identified by PCB trace. */
    setPinOutput(<PIN>);
    writePinHigh(<PIN>);
}
```

This runs during `keyboard_pre_init()`, BEFORE `keyboard_init()` → `rgb_matrix_init()` → `ws2812_init()`, ensuring the LED rail is live before the WS2812 driver attempts to send any data.
