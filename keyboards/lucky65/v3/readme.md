# Lucky65 V3

A 65% keyboard (WB32FQ95) with per-key RGB (WS2812), a rotary encoder, and
wireless capability. This is a custom QMK firmware for the wired/USB mode,
VIA-compatible.

* Maintainer: pegi
* Hardware: WB32FQ95 (Cortex-M3), ROM DFU bootloader
* Hardware availability: Lucky65 V3

## Features

- 5×15 matrix, COL2ROW
- Rotary encoder (knob): B7/B6
- WS2812 RGB data on B15 (A5 power enable)
- USB VID:0x342D / PID:0xE538
- VIA support (dynamic keymaps + RGB)
- Matrix-independent DFU entry over HID (no reset pad needed)

## Keymaps

| Keymap | Purpose |
|---|---|
| `default` | Minimal 2-layer base (base + Fn). QK_BOOT on Fn+Esc keeps DFU always one chord away. No RGB/wireless — the cleanest reference for what the keyboard is. |
| `via` | 5-layer keymap-shaped for the VIA app — dynamic-keymap editing in the browser. Same keycodes as `default`'s Fn layer plus layers 2-4 left blank for VIA to remap live. |
| `led-index` | Diagnostic keymap to map the physical WS2812 chain order to the `keyboard.json` LAYOUT. Flash it, run `qmk console`, tap any key to advance one LED index at a time; Fn+Esc/Fn+Home resets the sweep, Fn+Tab = bootloader. Now-mandatory over RGB effects. |
| `my-lucky` | The daily-driver keymap. 5 layers (Win base/Fn, Mac base/Fn, reset): CH582F wireless transport switching (`LK_OUT_USB/BT1..5/2G4`, hold-to-pair `LK_PAIR`), battery inquiry (`LK_BAT`) and on-keyboard battery indicator (case-strip colour + charging state), Win/Mac base toggle (`LK_MACSWITCH`), QK_BOOT on Esc and W of the reset layer. Enables `WS2812_DRIVER = custom`, `BATTERY_ENABLE = custom`, and the CH582F wireless stack — see `keymap.c` header for the CUSTOM(n) → QMK keycode table. |

## Per-key RGB (LED indices)

The WS2812 chain is **82 LEDs (0..81)**. Indices **0..7** are the case/indicator
strip (battery level, connection blinks); indices **8..81** are the main area:
**71 per-key LEDs** plus **3 below-switch LEDs** (indices **23**, **54**, **59**)
that sit under switch housings and match no exact key (they are addressable but
`NO_LED` in `matrix_co`).

The physical chain order does **not** match the `keyboard.json` LAYOUT. It was
mapped by flashing the `led-index` keymap and tapping keys while watching
`qmk console`. Grid cells show: keycap / matrix `(row,col)` / LED index (`---` =
below-switch LED, no per-key LED).

```
┌────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────────────┬────────┐
│  Esc   │   1    │   2    │   3    │   4    │   5    │   6    │   7    │   8    │   9    │   0    │   -    │   =    │      BSpc      │  Del   │
│ (0,0)  │ (0,1)  │ (0,2)  │ (0,3)  │ (0,4)  │ (0,5)  │ (0,6)  │ (0,7)  │ (0,8)  │ (0,9)  │ (0,10) │ (0,11) │ (0,12) │     (0,13)     │ (0,14) │
│   67   │   68   │   69   │   70   │   71   │   72   │   73   │   74   │   75   │   76   │   77   │   78   │   79   │       80       │   81   │
└────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────────────┴────────┘
┌────────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────────┬────────┐
│    Tab     │   Q    │   W    │   E    │   R    │   T    │   Y    │   U    │   I    │   O    │   P    │   [    │   ]    │     \      │  Home  │
│   (1,0)    │ (1,1)  │ (1,2)  │ (1,3)  │ (1,4)  │ (1,5)  │ (1,6)  │ (1,7)  │ (1,8)  │ (1,9)  │ (1,10) │ (1,11) │ (1,12) │   (1,13)   │ (1,14) │
│     13     │   12   │   11   │   10   │   9    │   8    │   66   │   65   │   64   │   63   │   62   │   61   │   60   │     58     │   57   │
└────────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────────┴────────┘
┌──────────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬──────────┬────────┐
│     Caps     │   A    │   S    │   D    │   F    │   G    │   H    │   J    │   K    │   L    │   ;    │   '    │   \    │   Ent    │  End   │
│    (2,0)     │ (2,1)  │ (2,2)  │ (2,3)  │ (2,4)  │ (2,5)  │ (2,6)  │ (2,7)  │ (2,8)  │ (2,9)  │ (2,10) │ (2,11) │ (2,12) │  (2,13)  │ (2,14) │
│      14      │   43   │   44   │   45   │   46   │   47   │   48   │   49   │   50   │   51   │   52   │   53   │   ---  │    55    │   56   │
└──────────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴──────────┴────────┘
┌───────────────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬──────────────┬────────┬────────┐
│       LSft        │   Z    │   X    │   C    │   V    │   B    │   N    │   M    │   ,    │   .    │   /    │     RSft     │   Up   │  NUBS  │
│      (3,0)        │ (3,2)  │ (3,3)  │ (3,4)  │ (3,5)  │ (3,6)  │ (3,7)  │ (3,8)  │ (3,9)  │ (3,10) │ (3,11) │    (3,12)    │ (3,13) │ (3,14) │
│        42         │   41   │   40   │   39   │   38   │   37   │   36   │   35   │   34   │   33   │   32   │      31      │   30   │   29   │
└───────────────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴──────────────┴────────┴────────┘
┌──────────┬───────────┬──────────┬─────────┬─────────┬─────────┬─────────┬─────────┬─────────┬──────────┬──────────┬────────┬────────┬────────┐
│   LCtl   │    LGui   │   LAlt   │   Spc   │   Spc   │   Spc   │   Spc   │   Spc   │   Spc   │   RAlt   │    Fn    │  Lft   │  Dwn   │  Rgt   │
│  (4,0)   │   (4,1)   │  (4,2)   │  (4,4)  │  (4,5)  │  (4,6)  │  (4,7)  │  (4,8)  │  (4,9)  │  (4,10)  │  (4,11)  │ (4,12) │ (4,13) │ (4,14) │
│    16    │     15    │    17    │    18   │    19   │    20   │    21   │    22   │    ---  │   24     │   25     │   26   │   27   │   28   │
└──────────┴───────────┴──────────┴─────────┴─────────┴─────────┴─────────┴─────────┴─────────┴──────────┴──────────┴────┬───┴────────┴────┬───┘
                                                                                                                          | 0 1 2 3 4 5 6 7 |
                                                                                                                          └─────────────────┘
```

- `---` cells = the two keys whose LED is a below-switch one: `\` (2,12) and the
  6th `Spc` (4,9). Indices **23** and **54** are the below-switch LEDs in those
  rows; index **59** is the standalone below-switch LED (row 1 side area,
  before `]`).
- **Chain order**: 0..7 indicator strip → 8..13 `T R E W Q Tab` → 14 Caps →
  15..28 bottom row → 29..42 row 3 → 43..56 row 2 → 57..58 Home/`\` → 59
  below-switch → 60..66 `] [ P O I U Y` → 67..81 row 0.
- Sweep workflow: flash the `led-index` keymap, run `qmk console`, tap any key
  to advance one LED index at a time; Fn+Esc/Fn+Home resets, Fn+Tab = bootloader.

## Building

Firmware is built as a QMK external keyboard (userspace) from this repo. Pick a
keymap from the table above and build it:

    qmk compile -kb lucky65/v3 -km default
    qmk compile -kb lucky65/v3 -km via
    qmk compile -kb lucky65/v3 -km my-lucky
    qmk compile -kb lucky65/v3 -km led-index

## Flashing (no reset pad)

Enter DFU with **any** of:

1. Bootmagic: hold **Esc** while plugging in (clears EEPROM too)
2. `QK_BOOT` keycode: Fn+Esc on the `default`/`via` keymaps; Esc and W on the `my-lucky` reset layer
3. VIA app: remap any working key to `QK_BOOT`, then press it
4. Stock firmware blocks the paths above — see [`docs/recovery.md`](docs/recovery.md) for the HID-injection procedure

Then flash with the WB32 tool (not dfu-util). **Two separate commands** — combining `-D` and `-R` in one invocation silently skips the download (the `-R` flag overwrites the mode):

    sudo ~/Clone/wb32-dfu-updater/bin/Linux_64_{Release,Debug}/wb32-dfu-updater_cli -t -D build/lucky65_v3_<km>.bin
    sudo ~/Clone/wb32-dfu-updater/bin/Linux_64_{Release,Debug}/wb32-dfu-updater_cli -R

First command writes the firmware ("Download completed!"), second resets the device to exit DFU mode. Shared WB32 DFU mechanics live in [`../../../docs/wb32-dfu.md`](../../../docs/wb32-dfu.md).

## Recovery notes

The WB32 DFU bootloader lives in mask ROM at 0x1FFFE000 and cannot be erased by
user firmware (which lives at 0x08000000). A bad flash cannot brick the board;
re-enter DFU with option 1 or 2 above and reflash. Full stock-firmware recovery
when the bootloader is blocked is in [`docs/recovery.md`](docs/recovery.md).

## Reverse-engineering provenance

Matrix/encoder pinout was recovered from the stock firmware image at
`re/inputs/original_firmware.bin` (RE scripts live under `tools/re/scripts/`;
findings in [`docs/re-findings/FINDINGS.md`](docs/re-findings/FINDINGS.md)).
The pinout matches the `epomaker/tide65` reference PCB design; diode direction
is COL2ROW (the Lucky65 V3 firmware drives the 15-pin column side). USB VID/PID
and product string were extracted from the firmware's USB descriptors.
