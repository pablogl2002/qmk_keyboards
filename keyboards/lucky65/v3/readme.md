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

## Building

Firmware is built as a QMK external keyboard (userspace) from this repo:

    qmk compile -kb lucky65/v3 -km default
    qmk compile -kb lucky65/v3 -km via

## Flashing (no reset pad)

Enter DFU with **any** of:

1. Host HID command (matrix-independent, safest): `python tools/enter_dfu.py`
2. Bootmagic: hold **Esc** while plugging in (clears EEPROM too)
3. `QK_BOOT` keycode: Fn+Esc on the default/via keymaps
4. VIA app: remap any working key to `QK_BOOT`, then press it

Then flash with the WB32 tool (not dfu-util). **Two separate commands** — combining `-D` and `-R` in one invocation silently skips the download (the `-R` flag overwrites the mode):

    sudo ~/Clone/wb32-dfu-updater/bin/Linux_64_{Release,Debug}/wb32-dfu-updater_cli -t -D build/lucky65_v3_<km>.bin
    sudo ~/Clone/wb32-dfu-updater/bin/Linux_64_{Release,Debug}/wb32-dfu-updater_cli -R

First command writes the firmware ("Download completed!"), second resets the device to exit DFU mode.

## Recovery notes

The WB32 DFU bootloader lives in mask ROM at 0x1FFFE000 and cannot be erased by
user firmware (which lives at 0x08000000). A bad flash cannot brick the board;
re-enter DFU with option 1 or 2 above and reflash.

## Reverse-engineering provenance

Matrix/encoder pinout was recovered from the stock firmware image at
`tools/re/inputs/original_firmware.bin` (RE scripts live under `tools/re/scripts/`;
findings in [`docs/re-findings/FINDINGS.md`](../../../docs/re-findings/FINDINGS.md)).
The pinout matches the `epomaker/tide65` reference PCB design; diode direction
is COL2ROW (the Lucky65 V3 firmware drives the 15-pin column side). USB VID/PID
and product string were extracted from the firmware's USB descriptors.
