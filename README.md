# qmk_keyboards

QMK userspace for the **Lucky65 V3** keyboard (WB32FQ95, Cortex-M3) plus tooling that reverse-engineers the stock firmware. The keyboard itself lives under `keyboards/lucky65/v3/` — see [`keyboards/lucky65/v3/readme.md`](keyboards/lucky65/v3/readme.md) for the hardware/features/DFU-flashing walkthrough.

## Repository layout

```
my_qmk/
├── keyboards/lucky65/v3/      QMK userspace keyboard (config/halconf/keymaps/...)
├── tools/
│   ├── re/                    Reverse-engineering of original_firmware.bin
│   │   ├── scripts/           disasm/scan/pins/cfgmsk/... (capstone-based)
│   │   ├── lib/               shared helper module
│   │   ├── inputs/            original_firmware.bin (recovered stock image)
│   │   └── outputs/           gpio_accesses.json + other RE output (gitignored)
│   └── battery/               battery monitor scripts (battery_query.py, .sh)
├── layouts/                   VIA layout JSON files (lucky65_v3.layout*.json)
├── docs/                      Recovered + engineering documentation
│   ├── recovery/              DFU_RECOVERY_GUIDE.md
│   ├── flashing/              flashing.md
│   ├── wireless/              CH582F wireless-module UART protocol
│   ├── rgb/                   RGB debug/fix reports
│   └── re-findings/FINDINGS.md  Master RE findings (pinout, descriptors, ...)
├── build/                     qmk compile output (.bin) — gitignored, !.gitkeep
├── community_repos/           QMK trees on disk only, NOT tracked in this repo
│                              (upstream qmk/qmk_firmware = build target,
│                               emolitor wireless-2.0 fork = reference)
├── .opencode/                 OpenCode subagents for the QMK RE pipeline
├── pyproject.toml             Python env for RE scripts (capstone)
├── qmk.json                   QMK CLIs default build targets
└── .gitignore
```

## Setup

### 1. QMK firmware tree


The WB32FQ95 platform support and CH582F wireless stack are **not** in upstream QMK. This repo carries the necessary code ported into the userspace itself (`keyboards/lucky65/v3/wireless/`, `mcuconf.h`, `halconf.h`, `v3.c`, ...) so it builds against upstream without forking. The [`emolitor/qmk_firmware`](https://github.com/emolitor/qmk_firmware) `wireless-2.0` branch is the **reference** that code was ported from.

Point `QMK_HOME` (or run `qmk setup`) at the **upstream** clone, then build:

    qmk compile -kb lucky65/v3 -km default
    qmk compile -kb lucky65/v3 -km via

Output `.bin` files are written to `build/` (gitignored).

> **Which tree to build against.** Set `QMK_HOME` to upstream `qmk/qmk_firmware`. The emolitor fork is kept only as a reference for the WB32/wireless source this repo's port derives from (see [References](#references--upstream-sources) and [Tested versions](#tested-versions)).

### 2. Python tooling (RE scripts)

    uv sync      # installs capstone from pyproject.toml

All RE scripts resolve paths relative to the script file (`Path(__file__).resolve().parents[3]`), so they can be invoked from any directory:

    python tools/re/scripts/analyze.py
    python tools/re/scripts/disasm.py
    python tools/re/scripts/scan.py | less

### 3. Flashing

See [`docs/flashing/flashing.md`](docs/flashing/flashing.md) and [`docs/recovery/DFU_RECOVERY_GUIDE.md`](docs/recovery/DFU_RECOVERY_GUIDE.md).
Quick recap: enter DFU via host HID / Bootmagic / QK_BOOT / VIA remap, then flash with the WB32 DFU updater (not dfu-util). The ROM bootloader at 0x1FFFE000 cannot be erased by user firmware, so the board cannot be bricked by a bad flash.

## Reverse-engineering

The original stock firmware image is committed at `tools/re/inputs/original_firmware.bin` (262144 bytes, ARM Cortex-M3 Thumb-2 @ 0x08000000). All findings are documented in [`docs/re-findings/FINDINGS.md`](docs/re-findings/FINDINGS.md); RGB work is in [`docs/rgb/`](docs/rgb), the CH582F wireless protocol in [`docs/wireless/`](docs/wireless).

## References & upstream sources

The sites/repositories used to build, flash, and understand this keyboard:

| Resource | What it gives you |
| --- | --- |
| [qmk/qmk_firmware](https://github.com/qmk/qmk_firmware) | **Upstream QMK — the build target.** Set `QMK_HOME` here. This repo carries the WB32FQ95 + CH582F support ported into the userspace so it builds against upstream without a fork. |
| [emolitor/qmk_firmware](https://github.com/emolitor/qmk_firmware) (`wireless-2.0` branch) | **Reference fork.** Adds WB32FQ95 platform support, CH582F BLE wireless stack, and battery/low-power drivers. The `keyboards/lucky65/v3/wireless/` sources in this repo were ported from this fork; clone it alongside to diff. |
| [emolitor/WestberryTech-WB32](https://github.com/emolitor/WestberryTech-WB32) | emolitor's fork of the WB32 MCU SDK/HAL. Reference for the Westberry WB32FQ95 (Cortex-M3) register layout, clock tree, and DFU bootloader behaviour used by the firmware. |
| [CH582F wireless-module UART protocol](https://github.com/emolitor/WestberryTech-WB32/blob/main/docs/wireless/ch582f-protocol.md) | The on-host description of the UART `smsg`/`md_raw` framing the CH582F BLE module speaks. The same protocol is implemented in `keyboards/lucky65/v3/wireless/` (see `smsg.c`, `transport.c`, `module.c`) and documented locally at [`docs/wireless/CH582F_WIRELESS_PROTOCOL.md`](docs/wireless/CH582F_WIRELESS_PROTOCOL.md). |
| [docs.qmk.fm](https://docs.qmk.fm/) | Main QMK documentation (keycodes, features, build system, `keyboard.json` schema, keymap API). |
| [docs.qmk.fm/drivers/battery](https://docs.qmk.fm/drivers/battery) | QMK battery telemetry driver docs. The Lucky65 V3 uses a custom battery readout (`wireless/battery_custom.c`, `tools/battery/`) layered on the CH582F module, not the stock QMK battery driver. |
| [WestberryTech/wb32-dfu-updater](https://github.com/WestberryTech/wb32-dfu-updater) | **The CLI used to flash this keyboard.** `wb32-dfu-updater_cli` downloads/uploads firmware to WB32 MCUs over USB DFU. This replaces `dfu-util`, which does not understand the WB32 DFU protocol. Pre-built packages exist for Windows (MSYS2), macOS (Homebrew), and Fedora (COPR); on other Linux build from source (`bash ./bootstrap.sh install`). See [Flashing](#3-flashing) and [`docs/flashing/flashing.md`](docs/flashing/flashing.md). |

## Tested versions

This build is known-good against the following stack. The WB32 platform + wireless code is the fragile part — it lives in this userspace as a port from the emolitor fork, and if a future upstream QMK bumps the HAL/ChibiOS layer or the emolitor fork bumps its wireless SMSG layer, re-verify pin assignments, USB descriptors, and the RGB timing constants before flashing:

- **QMK userspace schema**: `1.1` (this repo's `qmk.json`)
- **Build tree**: upstream [`qmk/qmk_firmware`](https://github.com/qmk/qmk_firmware) (set `QMK_HOME` here)
- **Reference fork**: [`emolitor/qmk_firmware`](https://github.com/emolitor/qmk_firmware) branch `wireless-2.0`, checked out at tag `em-2.0.0-1-gb3f5ed4bfc` — the source the `wireless/` port in this repo derives from
- **`qmk` CLI**: 1.2.0 (Python)
- **Toolchain**: `arm-none-eabi-gcc` (ARM embedded toolchain, as installed by `qmk setup` / the QMK MSYS bundle)
- **Flashing tool**: [`wb32-dfu-updater_cli`](https://github.com/WestberryTech/wb32-dfu-updater) (Linux self-built binary)
- **Python tooling**: Python `>=3.12`, `capstone>=5.0.9` (for the RE scripts in `tools/re/`, installed via `uv sync`)
- **MCU**: WB32FQ95 (ARM Cortex-M3, Thumb-2), ROM DFU bootloader at `0x1FFFE000`, user flash at `0x08000000`

If the build breaks on a newer tree, first check that:
1. `QMK_HOME` points at upstream `qmk/qmk_firmware` and this repo's `wireless/` port still compiles against the current HAL/ChibiOS layer
2. the ported files haven't drifted from the emolitor reference fork (`diff -r keyboards/lucky65/v3/wireless ../qmk_firmware_emolitor/...`)
3. `keyboard.json` matrix pins / `ws2812.pin` / `encoder` pins match the [RE-derived pinout](docs/re-findings/FINDINGS.md) (the stock-firmware pinout is the source of truth, not the QMK reference PCB).