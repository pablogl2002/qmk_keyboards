# Lucky65 V3 — Flash default firmware

> Shared WB32 DFU mechanics (bootloader, the `-D` vs `-R` two-command pitfall,
> udev rules, toolbox mode) live in [`../../../docs/wb32-dfu.md`](../../../docs/wb32-dfu.md).
> This page covers the Lucky65 V3-specific flashing recipe.

## Prerequisites

- `wb32-dfu-updater_cli` built at `~/Clone/wb32-dfu-updater/bin/Linux_64_{Release,Debug}/`
- Firmware binary `lucky65_v3_default.bin`
- udev rules installed (one-time):

```bash
sudo cp ~/repos/my_qmk/tools/50-lucky65-v3.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
```

## Flash

Device must be in DFU mode (VID 0x342D:PID 0xDFA0).

```bash
sudo ~/Clone/wb32-dfu-updater/bin/Linux_64_{Release,Debug}/wb32-dfu-updater_cli \
    -t -D ~/repos/my_qmk/lucky65_v3_default.bin -R
```

Flags:
- `-t` — toolbox mode (disables read protection)
- `-D` — download/flash the firmware
- `-R` — reset after flash