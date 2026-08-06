#!/usr/bin/env python3
"""Broad analysis of the Lucky65 V3 firmware to guide RE."""
import struct, re, sys

from pathlib import Path
_ROOT = Path(__file__).resolve().parents[3]
import os
_KB = os.environ.get("QMK_RE_KEYBOARD", "lucky65/v3")
_FW = _ROOT / "keyboards" / _KB / "re/inputs/original_firmware.bin"
DATA = open(_FW, "rb").read()
BASE = 0x08000000
N = len(DATA)

def u32(off):
    return struct.unpack_from("<I", DATA, off)[0]

def u16(off):
    return struct.unpack_from("<H", DATA, off)[0]

print(f"Image: {N} bytes, base 0x{BASE:08X}")
print(f"SP=0x{u32(0):08X}  Reset=0x{u32(4):08X}")

# 1. Is it QMK/TMK based? search signatures
print("\n=== Signature scan ===")
sigs = {
    b"QMK": "QMK", b"quantum": "quantum", b"tmk_core": "tmk",
    b"chibios": "chibios", b"ChibiOS": "ChibiOS",
    b"Lucky": "Lucky", b"LEKU": "LEKU",
    b"version": "version", b"build": "build",
    b"DESCRIPTION": "DESCRIPTION", b"lufa": "lufa",
    b"main.c": "main.c", b"keyboard": "keyboard",
}
for sig, name in sigs.items():
    cnt = DATA.count(sig)
    if cnt:
        idx = DATA.find(sig)
        print(f"  {name!r:14}: {cnt}x  first@0x{idx:05X}")

# 2. WB32 peripheral base addresses referenced
print("\n=== Peripheral references ===")
periph = {
    0x40000000: "GPIOA", 0x40000400: "GPIOB", 0x40000800: "GPIOC", 0x40000C00: "GPIOD",
    0x40001400: "AFIO", 0x40001C00: "TIM1", 0x40002000: "TIM2",
    0x40002400: "TIM3", 0x40002800: "TIM4",
    0x40003000: "QSPI", 0x40009000: "SPIM2",
    0x40008800: "I2C1", 0x40008C00: "I2C2",
    0x4003800: "UART1", 0x40010000: "AHB(RCC..)", 0x40014000: "USB",
}
# count exact 32-bit-word matches
counts = {a: 0 for a in periph}
for off in range(0, N - 3, 4):
    w = u32(off)
    if w in periph:
        counts[w] += 1
for a, c in sorted(counts.items(), key=lambda x: -x[1]):
    if c:
        print(f"  0x{a:08X} {periph[a]:12}: {c} word-matches")

# 3. I2C 7-bit addresses (RGB LED driver detection)
# Common: SNLED27351 GND=0x74, VDDIO=0x75; IS31FL3733 0x50/0x51; AW20216 is SPI
print("\n=== Possible I2C slave address bytes ===")
i2c_cands = {0x74, 0x75, 0x76, 0x77, 0x50, 0x51, 0x52, 0x53, 0x6F, 0x68, 0x69}
for off in range(0, N):
    if DATA[off] in i2c_cands and off + 3 < N:
        # heuristic: I2C address often preceded/followed by shifts
        pass
# count occurrences of each candidate byte (weak signal)
for a in sorted(i2c_cands):
    c = DATA.count(bytes([a]))
    print(f"  0x{a:02X}: {c} byte-hits")

# 4. Look for "LED driver" detectable patterns - clock-stretching / PWM
# Check TIM1 references count (often used for PWM/RGB on these boards)

# 5. Find the USB descriptor region (already found ~0x10B36)
print("\n=== USB descriptor area ===")
for off in [0x10B36]:
    d = DATA[off:off+18]
    vid, pid = struct.unpack_from("<HH", d, 8)
    print(f"  @0x{off:05X}: VID=0x{vid:04X} PID=0x{pid:04X}")

# 6. Printable ASCII strings >=6 chars (may reveal SDK / config)
print("\n=== Notable ASCII strings ===")
for m in re.finditer(rb"[\x20-\x7e]{8,}", DATA):
    s = m.group().decode("ascii", "ignore")
    if any(k in s.lower() for k in ["lucky", "leku", "version", "build", "qmk", "tmk", "v3", "sdk", "osal", "hal_", "matrix", "rgb", "ws2812", "snled", "is31", ".c", "bootloader"]):
        print(f"  @0x{m.start():05X}: {s[:80]}")
