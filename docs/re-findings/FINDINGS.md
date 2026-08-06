# Lucky65 V3 — Reverse-Engineering Findings

Source: `original_firmware.bin` (262144 bytes, ARM Cortex-M3 @ 0x08000000)
Method: capstone Thumb-2 disassembly + GPIO register tracing (see `re/`)

## Confirmed hardware pinout

### USB
- VID: `0x342D`  PID: `0xE538`  (matches VIA `vendorProductId` 875423032 = 0x342DE538)
- Product string: `Lucky65 V3` (descriptor @ 0x10B9E; USB device descriptor @ 0x10B36)
- Also contains `Lucky65 V3 BT-1..5` / `Lucky65 V3 2.4G` (tri-mode; QMK = wired only)

### MCU
- WB32FQ95 (Cortex-M3, ROM DFU bootloader @ 0x1FFFE000 — immutable, unbrickable)

### Matrix (read from config tables @ flash 0x080101D8 / 0x08010270)
- **diode_direction: COL2ROW** (15 cols driven as output-open-drain, 5 rows read as input-pullup)
- cols (15): `C0 C1 C2 C3 A6 B10 B11 B12 B13 B14 A10 C6 C7 C8 C9`
- rows (5):  `A1 A2 A3 A4 C13`
- NOTE: pinout is byte-identical to `keyboards/epomaker/tide65` (same reference PCB).
  Tide65 uses ROW2COL; Lucky65 V3 firmware drives the 15-pin side => COL2ROW.

### Encoder (knob)
- `B7` (pin_a), `B6` (pin_b) — both input-pullup (matches tide65). Swap A/B if rotation reversed.

### RGB
- Inferred from identical reference PCB = `keyboards/epomaker/tide65`:
  WS2812 (bitbang) data pin **B15**, enable pin **A5** (driven high in pre_init).
- NON-CRITICAL: if RGB doesn't light, it doesn't affect typing or DFU recovery.

## Why it can't brick (no reset pad needed)
- ROM DFU @ 0x1FFFE000 is immutable; firmware flashes to 0x08000000.
- Recovery paths: (1) Host HID command 0x0B via `via_command_kb` (matrix-independent),
  (2) Bootmagic hold Esc, (3) QK_BOOT keycode, (4) VIA remap.

## CH582F wireless module UART

Reverse-engineered from `original_firmware.bin` by tracing UART3 base address
(0x40008400) references and GPIOC AF7 pin configurations.

**IMPORTANT**: WB32FQ95 memory map differs from STM32 — peripherals are at:
- GPIOA = 0x40000000 (APB1 + 0x0000)
- GPIOB = 0x40000400 (APB1 + 0x0400)
- GPIOC = 0x40000800 (APB1 + 0x0800)
- UART1 = 0x40003800 (APB1 + 0x3800)
- UART2 = 0x40008000 (APB2 + 0x0000)
- UART3 = 0x40008400 (APB2 + 0x0400)

The original firmware uses **UART3** (not UART1) for CH582F communication:
- **PC10 = TX** (AF7, push-pull, pull-up) — GPIOC pin 10 bitmask 0x400
- **PC11 = RX** (AF7, push-pull, pull-up) — GPIOC pin 11 bitmask 0x800
- Baud: 115200 (not found as literal; likely calculated from APB clock)
- Config value: 0x382 = AF7, PP, PU, speed 0

PC10/PC11 are NOT used by the matrix, encoder, or RGB — they're dedicated UART pins.

**PA9 is NOT the UART TX** — it's a secondary LED power enable (GPIO output, set high
in pre_init). The earlier assumption that PA9 was UART1 TX was incorrect.

### PB1 note
PB1 "breaks USB enumeration" when driven high — likely a USB power or mode-select
pin. Not yet fully characterized. May need to be driven correctly for wireless mode.
