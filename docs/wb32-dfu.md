# WB32 DFU Bootloader & Flashing

Shared notes for any keyboard built on a Westberry WB32FQ95 (Cortex-M3) MCU.
Board-specific DFU-entry procedures (key combos, VIA injection, etc.) live under
each keyboard's own `docs/` directory.

## Bootloader

The WB32FQ95 has a **mask-ROM DFU bootloader** at `0x1FFFE000` that cannot be
erased by user firmware (which lives at `0x08000000`). A bad flash cannot brick
the board — re-enter DFU and reflash.

* USB DFU VID/PID: `342D:DFA0` ("Westberry Tech. WB Device in DFU Mode")
* App-mode VID/PID is keyboard-specific (see each keyboard's `readme.md`)

## Entering DFU

The WB32FQ95 has **no BOOT0 pin**. Bootloader entry is 100% software-driven:

1. Firmware writes magic `0xDEADBEEF` to the last 4 bytes of SRAM
   (`__ram0_end__ - 4`), optionally `PWR->GPREG0 = 0x4A379CEB` (backup register)
2. `NVIC_SystemReset()`
3. On boot, `enter_bootloader_mode_if_requested()` checks the magic value
4. If it matches, jumps to `0x1FFFE000` (WB32 IAP / DFU mode)

So you can only enter DFU if the running firmware cooperates — it must call
`bootloader_jump()` (via `QK_BOOT` keycode, Bootmagic, or a custom HID command).
If the firmware lacks all of those, you need SWD. Each keyboard's `docs/recovery.md`
documents how to get a `QK_BOOT` press on that specific board when the stock
firmware blocks the standard paths.

Reference implementation: `platforms/chibios/bootloaders/wb32_dfu.c` in QMK.

## Flashing tool

Use **`wb32-dfu-updater_cli`** (from
[WestberryTech/wb32-dfu-updater](https://github.com/WestberryTech/wb32-dfu-updater)),
**not** `dfu-util` — `dfu-util` does not understand the WB32 DFU protocol.

Pre-built packages exist for Windows (MSYS2), macOS (Homebrew), and Fedora
(COPR). On other Linux, build from source (`bash ./bootstrap.sh install`).

## Flashing commands

**Two separate commands** — combining `-D` and `-R` in one invocation silently
skips the download (the `-R` flag overwrites the mode to `MODE_RESET`, so the
firmware never gets written):

```bash
# 1. Download (flash) the firmware
sudo wb32-dfu-updater_cli -t -D <keyboard>_<keymap>.bin
# 2. Reset the device to exit DFU mode
sudo wb32-dfu-updater_cli -R
```

Flags:
* `-t` — toolbox mode, disables read protection. **Required.** Without it:
  `DFU_CMD_READ command failed! (error code: 0x01)`.
* `-D <file>` — download/flash the `.bin`
* `-R` — reset after flash (**separate invocation**, run after `-D` completes
  with "Download completed!")

Plug the keyboard **directly** into a motherboard USB port (no hubs) for the
flash — intermediated hubs can trigger `DFU_CMD_READ` errors.

## udev rules

Grant host access to the DFU device once (adjust VID:PID to the keyboard's DFU
pair `342D:DFA0`):

```bash
# /etc/udev/rules.d/50-wb32-dfu.rules
SUBSYSTEM=="usb", ATTR{idVendor}=="342d", ATTR{idProduct}=="dfa0", MODE="0666"
sudo udevadm control --reload-rules && sudo udevadm trigger
```