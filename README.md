# my_qmk

QMK userspace for the **Lucky65 V3** keyboard (WB32FQ95, Cortex-M3) plus tooling
that reverse-engineers the stock firmware. The keyboard itself lives under
`keyboards/lucky65/v3/` — see
[`keyboards/lucky65/v3/readme.md`](keyboards/lucky65/v3/readme.md) for the
hardware/features/DFU-flashing walkthrough.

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
├── community_repos/           Upstream qmk_firmware tree, kept on disk only,
│                              NOT tracked in this repo (see "Setup" below)
├── .opencode/                 OpenCode subagents for the QMK RE pipeline
├── pyproject.toml             Python env for RE scripts (capstone)
├── qmk.json                   QMK CLIs default build targets
└── .gitignore
```

## Setup

### 1. QMK firmware tree (vendored, not git-tracked)

`community_repos/qmk_firmware` is the upstream QMK tree on disk only — it is
gitignored here so this repo stays tiny. To (re)populate it:

    git clone https://github.com/qmk/qmk_firmware.git community_repos/qmk_firmware
    # or the specific fork this keyboard was developed against:
    git clone -b wireless-2.0 https://github.com/emolitor/qmk_firmware.git community_repos/qmk_firmware

Point `QMK_HOME` (or run `qmk setup`) at this clone, then build as usual:

    qmk compile -kb lucky65/v3 -km default
    qmk compile -kb lucky65/v3 -km via

Output `.bin` files are written to `build/` (gitignored).

### 2. Python tooling (RE scripts)

    uv sync      # installs capstone from pyproject.toml

All RE scripts resolve paths relative to the script file
(`Path(__file__).resolve().parents[3]`), so they can be invoked from any
directory:

    python tools/re/scripts/analyze.py
    python tools/re/scripts/disasm.py
    python tools/re/scripts/scan.py | less

### 3. Flashing

See [`docs/flashing/flashing.md`](docs/flashing/flashing.md) and
[`docs/recovery/DFU_RECOVERY_GUIDE.md`](docs/recovery/DFU_RECOVERY_GUIDE.md).
Quick recap: enter DFU via host HID / Bootmagic / QK_BOOT / VIA remap, then
flash with the WB32 DFU updater (not dfu-util). The ROM bootloader at
0x1FFFE000 cannot be erased by user firmware, so the board cannot be bricked
by a bad flash.

## Reverse-engineering

The original stock firmware image is committed at
`tools/re/inputs/original_firmware.bin` (262144 bytes, ARM Cortex-M3 Thumb-2
@ 0x08000000). All findings are documented in
[`docs/re-findings/FINDINGS.md`](docs/re-findings/FINDINGS.md); RGB work is
in [`docs/rgb/`](docs/rgb), the CH582F wireless protocol in
[`docs/wireless/`](docs/wireless).