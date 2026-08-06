#!/usr/bin/env python3
"""Read the matrix pin tables from firmware flash."""
import struct
from pathlib import Path
_ROOT = Path(__file__).resolve().parents[3]
import os
_KB = os.environ.get("QMK_RE_KEYBOARD", "lucky65/v3")
_FW = _ROOT / "keyboards" / _KB / "re/inputs/original_firmware.bin"
DATA = open(_FW, "rb").read()
BASE = 0x08000000
GPIO = {0x40000000:"A",0x40000400:"B",0x40000800:"C",0x40000C00:"D"}

def read_table(flash_addr, max_n, label):
    off = flash_addr - BASE
    print(f"\n=== {label} @ 0x{flash_addr:08X} ===")
    pins=[]
    for i in range(max_n):
        v = struct.unpack_from("<I", DATA, off+i*4)[0]
        if v == 0xFFFFFFFF:
            print(f"  [{i}] END (0xFFFFFFFF)")
            break
        base = v & ~0xF
        pin = v & 0xF
        port = GPIO.get(base, f"?0x{base:X}")
        pins.append((port,pin,v))
        print(f"  [{i}] entry=0x{v:08X}  -> GPIO{port} pin {pin}")
    return pins

print("Reading matrix pin tables (entry = GPIO_base | pin)")
cols = read_table(0x080101D8, 16, "TABLE 1: columns (output, open-drain) [15]")
rows = read_table(0x08010270, 8,  "TABLE 2: rows (input pullup) [5]")

print("\n================ SUMMARY ================")
print("COLS (driven, output):", [f"{p}{n}" for p,n,_ in cols])
print("ROWS (sensed, input): ", [f"{p}{n}" for p,n,_ in rows])
print(f"\nFor QMK keyboard.json (diode_direction COL2ROW):")
print(f'  "matrix_pins": {{')
print(f'    "cols": ["' + '", "'.join(f"{p}{n}" for p,n,_ in cols) + '"],')
print(f'    "rows": ["' + '", "'.join(f"{p}{n}" for p,n,_ in rows) + '"]')
print(f'  }},')
print(f'  "diode_direction": "COL2ROW"')
