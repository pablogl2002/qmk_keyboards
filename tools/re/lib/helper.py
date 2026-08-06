#!/usr/bin/env python3
"""Analyze the GPIO config helper at 0x800f1f0 and enumerate all callers."""
import struct, re
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_OP_MEM, CS_OP_IMM
from capstone import arm as A

from pathlib import Path
_ROOT = Path(__file__).resolve().parents[3]
import os
_KB = os.environ.get("QMK_RE_KEYBOARD", "lucky65/v3")
_FW = _ROOT / "keyboards" / _KB / "re/inputs/original_firmware.bin"
DATA = open(_FW, "rb").read()
BASE = 0x08000000
N = len(DATA)
md = Cs(CS_ARCH_ARM, CS_MODE_THUMB)
md.detail = True

GPIO_BASES = {0x40000000:"A",0x40000400:"B",0x40000800:"C",0x40000C00:"D"}
def u32(off): return struct.unpack_from("<I", DATA, off)[0]

# ---- decode whole image once ----
print("decoding...")
insns=[]; pos=0
while pos<N:
    d=list(md.disasm(DATA[pos:], BASE+pos))
    if d: insns.extend(d); pos+=sum(i.size for i in d)
    else: pos+=2
byaddr={i.address:i for i in insns}
print(f"  {len(insns)} insns")

# ---- dump the helper 0x800f1f0 ----
print("\n=== GPIO helper @0x0800F1F0 ===")
for i in insns:
    if 0x0800f1f0 <= i.address < 0x0800f260:
        annot=""
        if i.mnemonic=='ldr' and len(i.operands)==2:
            d=i.operands[1]
            if d.type==CS_OP_MEM and d.mem.base==A.ARM_REG_PC:
                la=((i.address+4)&~3)+d.mem.disp; fo=la-BASE
                if 0<=fo<N-3: annot=f"  ; =0x{u32(fo):08X}"
        if i.mnemonic in ('movw','movt') and len(i.operands)==2 and i.operands[1].type==CS_OP_IMM:
            annot=f"  ; 0x{i.operands[1].imm:x}"
        print(f"  0x{i.address:08X}: {i.mnemonic:8} {i.op_str}{annot}")
