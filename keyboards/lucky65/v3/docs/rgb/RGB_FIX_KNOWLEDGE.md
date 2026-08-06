# Lucky65 V3 RGB Fix — Knowledge Record

## The fix (TL;DR)

The LEDs never received power because the firmware wasn't driving the board's LED power-enable GPIO pins. The WS2812 driver configuration (SPI, divisor, pin mapping) was **already correct** — QMK was sending valid WS2812 data to PB15, but the RGB rail had no power.

**3 pins** in `keyboard_pre_init_user()`:

| Pin | Role | Sequence |
|-----|------|----------|
| PA8 | RGB_EN / DCDC_EN | low → 2 ms → high |
| PA9 | Secondary enable | high (static, no pulse) |

```c
void keyboard_pre_init_user(void) {
    gpio_set_pin_output(A8);
    gpio_write_pin_low(A8);
    wait_ms(2);
    gpio_write_pin_high(A8);

    gpio_set_pin_output(A9);
    gpio_write_pin_high(A9);

    wait_ms(10);
}
```

**NOT driven** (breaks USB):
- PB1 — this pin controls something related to USB/wireless mode selection

---

## How we found it — methodology

### Step 1: Normal QMK RGB debugging didn't help

All standard QMK RGB checks passed:
- `RGB_MATRIX_ENABLE` yes → `keyboard.json` had `"rgb_matrix": true` ✓
- `RGB_DI_PIN` correct (B15) ✓
- `RGB_MATRIX_LED_COUNT` correct (72) ✓
- WS2812 driver selected (SPI) and compiled (`ws2812_spi.o` in build) ✓
- SPI peripheral enabled (`halconf.h` + `mcuconf.h`) ✓
- VIA showed correct color settings → software layer fine ✓
- Same hardware with original firmware → LEDs lit ✓

### Step 2: Disassembled the original firmware

The original `original_firmware.bin` (256 KB, includes Bluetooth/wireless) was the source of truth. Three discovery techniques:

#### a. Vector table extraction
```bash
arm-none-eabi-objdump -D -b binary -marm \
  --disassembler-options=force-thumb \
  --adjust-vma=0x08000000 \
  --start-address=0 --stop-address=64 \
  original_firmware.bin
```
Recovered SP (0x20000400) and reset vector (0x080001b9 → 0x080001b8).

#### b. Reset handler → main() flow
```bash
arm-none-eabi-objdump ... --start-address=0x080001b8 --stop-address=0x08000250
```
Traced: `reset_handler → __early_init → __libc_init_array → _init_constructors → main()` at 0x08007ed4.

#### c. Searched for GPIO register writes at boot

The WB32FQ95 GPIO registers have known offsets:
- MODER 0x00, OTYPER 0x04, OSPEEDR 0x08, PUPDR 0x0C
- ODR 0x14, **BSRR 0x18** (bit-set/reset — key for finding pin toggles)
- AFRL 0x20, AFRH 0x24, CURRENT 0x2C, CFGMSK 0x30

Port base addresses:
```c
GPIOA = 0x40000000
GPIOB = 0x40000400
GPIOC = 0x40000800
GBIOB = 0x40000C00
```

The compiler encodes port base addresses either as:
- **literal pool entries** (`ldr r3, [pc, #N]` with 32-bit constant) — searchable as 4-byte LE patterns `00 00 00 40`
- **Thumb-2 MOV.W immediate** (`mov.w r3, #0x40000000` encoded as `4F F0 80 4X`) — invisible to literal-pool search

Scanned disassembly around each port reference looking for `str rX, [rY, #24]` (BSRR write at offset 0x18), and read the immediate value being stored to decode which pin was set or reset:

```python
BSRR value 0x00000100 → SET PA8  (bit 8 in lower 16)
BSRR value 0x01000000 → RESET PA8 (bit 8 in upper 16, because bit 8+16 = 24)
BSRR value 0x00000200 → SET PA9  (bit 9)
BSRR value 0x00000002 → SET PB1  (bit 1)
BSRR value 0x00020000 → RESET PB1 (bit 1+16 = 17)
```

### Step 3: Iterative bisection on real hardware

Drove candidate pins one group at a time:

| Test | Pins driven | Result | Conclusion |
|------|------------|--------|------------|
| (baseline) | none | USB ✓, LEDs ✗ | No LED power |
| All three | PB1 + PA8 + PA9 | USB ✗, LEDs ✓ | Found enables; PB1 breaks USB |
| PB1 only | PB1 | USB ✗, LEDs ✗ | PB1 = USB-killer, not LED enable |
| PA8 + PA9 | PA8 + PA9 | USB ✓, LEDs ✓ | **Correct** |

---

## Key insights for future QMK RGB debugging

1. **If original firmware lights LEDs but your QMK build doesn't**, the hardware is fine. The issue is almost certainly a **power-enable GPIO** that your firmware isn't driving. Don't waste time debugging the WS2812 driver config unless you can confirm data is actually being sent.

2. **Use the original binary as the source of truth.** The factory firmware knows the correct pinout. Disassemble it, find the startup code, and look for `str … [r…, #24]` (BSRR writes) — they reveal every pin the firmware toggles at boot.

3. **BSRR interpretation:** On STM32-style GPIO peripherals, BSRR is a 32-bit write-only register:
   - Bits 0–15: SET pin N (write 1 → pin goes high)
   - Bits 16–31: RESET pin N (write 1 → pin goes low)

4. **Not all BSRR writes happen at boot.** Some live inside functions called only in specific modes (wireless, sleep, etc.). The `push {r4, lr}` instruction indicates a function entry — a BSRR write after that prologue may be in a conditional code path (useful but dangerous to blindly replicate).

5. **Pre-init vs post-init timing matters:**
   - `keyboard_pre_init_user()` runs early, before matrix/USB/RGB init — safe place to set enable pins.
   - `keyboard_post_init_user()` runs after all subsystems are initialized — too late for power enables.
   - `wait_ms()` requires SysTick/ChibiOS to be running (it is by pre_init time on ChibiOS).

6. **Drive pins with a "reset then set" sequence if the original firmware does it.** Many LED power ICs expect a clean low→high edge at startup.

7. **WS2812 driver config (SPI, divisor, PAL mode) was NOT the issue** in this case. The original QMK ws2812_spi.c works fine with divisor 16 and default PAL mode 5. The custom driver workaround (adding divisor 24 support) was unnecessary — the community firmware's divisor 16 works when the EN pins are driven.
