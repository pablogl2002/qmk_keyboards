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

## Battery, charging, and low-power behavior (stock firmware)

Verified on `original_firmware.bin` with REA/Ghidra 12.1.4 and Phrack/Thumb disassembly.
All addresses are Thumb VMAs unless noted.

### Charge sense pins — PA7 and PA15 (not B9)

`FUN_08005a84` runs from the main loop (`FUN_08007ed4` → `FUN_080076f8` → `FUN_08002e5c`)
and reads `GPIOA->IDR` at `0x40000010`:

- bit 7 (`PA7`) → `0x20001e58` — charger/cable present (active high)
- bit 15 (`PA15`) → `0x20001e50` — charge-complete/status (input pull-up, configured by
  `FUN_08004394`)

The earlier `B9`/`MM_BAT_CABLE_PIN` assumption was wrong. `PA7` and `PA15` are unused by
the V3 matrix, encoder, and WS2812 pins.

### Charging commands and battery polling (~1 Hz)

Every `> 1000 ms` (`cmp #0x3e8; bhi`), `FUN_08005a84` sends a charging-state command
followed immediately by the battery query:

| PA7 | PA15 | `0xA6` sub-command |
|-----|------|--------------------|
| 0 | x | `0x65` charging stopped |
| 1 | 0 | `0x64` charging active |
| 1 | 1 | `0x66` charging done |

Then it sends `0xA6 0x53` (battery inquiry). Both frames are queued back-to-back; there is
no `smsg_is_busy()`-style gate before the follow-up frame. The stock firmware never sends
`0x5B` battery events itself. Its incoming `0x5B` parser maps only `0x31`/`0x32`/`0x33`/`0x36`
to connection states `1`/`2`/`3`/`4`; it ignores `0x21`/`0x22`/`0x23`.

Incoming `0x5C <level>` is stored raw at `0x20000c80` (initial value `100` at flash
`0x08010edc`). Stock does **not** maintain a last-known-good value.

### Stock battery/charge LEDs

`FUN_08003ef8` (LED effect callback id `0xFA`, reached indirectly through the LED table at
`0x20000c84`) uses PA7/PA15 and the raw battery level:

- PA7=1, PA15=0: red, steady (charging)
- PA7=1, PA15=1: green, steady (charge complete)
- PA7=0, level ≤ 15%: red, 500 ms blink
- PA7=0, level > 15%: off

`FUN_08002608` drives a 10-segment number-row/indicator bar using `floor(level/10)`
segments (minimum one segment): red ≤ 29%, green ≥ 30%.

`my-lucky` intentionally keeps its own battery status colour scheme
(green full / off healthy / orange low / red critical) instead of the stock LED mapping.

### Low-battery shutdown sequence

In `FUN_08003ef8`, when PA7=0 and the battery level is exactly `0` for longer than
`0x61A8` = **25,000 ms**:

1. Set low-battery flag `0x20001e88 = 1`.
2. Send `0xA6 0x11` (module USB/power-down mode).
3. Set `manual_timeout` (`0x200014b5 = 1`).

On sleep entry (`FUN_080031c4` → `FUN_080028fc`):

1. Send `0xA6 0x11` again.
2. Wait **20,000 ms** (`FUN_0800dc7e(20000)`) for the module to settle.
3. In `FUN_08003be4` → `FUN_08002830`, with `0x20001e88` set, reconfigure the 15 matrix
   columns as push-pull outputs driven **high** (normally open-drain low). This prevents
   keypresses from producing falling edges on the matrix rows, disabling key wake.
4. Enter WB32 STOP/WFI; the only practical wake from this state is a **PA7 rising edge**
   (charger insertion), handled by `FUN_08002954`, which clears `0x20001e88` and returns
   to the wake state.

### Sleep/wake sources and connection-state timeouts

Stock wake configuration (`FUN_08003be4` / `FUN_08002830`) includes:

- matrix row pins: input pull-up, EXTI falling edge (key wake)
- **PC11** (UART RX): input floating, EXTI both edges (`FUN_0800f230(..., 0xb, 3)`)
- **PA7**: input floating, EXTI line 7 rising edge (charger insertion)
- **PA12**: EXTI line 12 rising edge (also armed; wake-reason path appears unreachable in
  this image)
- matrix columns normally open-drain low; reconfigured push-pull high during low-battery
  shutdown

`LPWR_UART_WAKEUP_DISABLE` is **not** set in stock; the my-lucky keymap enables UART wake
for stock parity.

Idle/sleep timeout handling (`FUN_080026e4` via `FUN_080044e0` → `FUN_08002814`):

- Timeout profile comes from `DAT_20003a8d & 7`; the profile table at `0x08010104` is
  `{60000, 180000, 300000, 600000, 1200000, 1800000, 300000}` ms (profiles 1..7; default
  profile 7 = 5 min).
- Connection state `1` (pairing) or `3` (disconnected): 30 s idle → `0xA6 0x11` + 20 s
  settle → force sleep.
- State `2` (connected): selected timeout profile → force sleep (local reset via
  `FUN_08006b10`, no `0xA6 0x11` there).
- State `4` (reject): no timeout; state `0`: clear timer.

At startup/initialisation (~100 ms after reset, `FUN_080044e0`): stock sends
`0xA6 0x70` (module firmware version), `0xA6 0x55` (enable BT 30-minute auto-sleep), and
`0xA6 0x57` (enable 2.4G 30-minute auto-sleep).

### my-lucky keymap implementation notes

Implemented only in `keymaps/my-lucky/` (not shared `wireless/`):

- `battery_custom.c` locally returns raw `*md_getp_bat()` so a real 0% is visible to QMK.
- `keymap.c` reads PA7/PA15, sends `A6 64/65/66` + `A6 53` at 1 Hz on both transports,
  implements the 25 s `0%` + 20 s settle shutdown, the 30 s pairing/disconnected idle
  sequence, and the startup `A6 70/55/57` commands.
- `keymap.c` defines `lpwr_is_allow_timeout_hook`, `lpwr_exti_init_hook`, and
  `lpwr_stop_hook_post` to normalize `0x5B 0x22` premature sleeps, mask key wake during
  low-battery shutdown, and wake on PA7.
- `config.h` sets `WLS_INQUIRY_BAT_TIME` to `0xFFFFFFFF` to suppress the shared
  `wireless_task()` 3 s poll, and sets `BATTERY_SAMPLE_INTERVAL` to 1000 ms.
