#!/usr/bin/env python3
"""Dump board-init function and alt config helper with full literal resolution."""
import struct
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_OP_MEM, CS_OP_IMM
from capstone import arm as A
from pathlib import Path
_ROOT = Path(__file__).resolve().parents[3]
import os
_KB = os.environ.get("QMK_RE_KEYBOARD", "lucky65/v3")
_FW = _ROOT / "keyboards" / _KB / "re/inputs/original_firmware.bin"
DATA = open(_FW, "rb").read()
BASE = 0x08000000; N = len(DATA)
md = Cs(CS_ARCH_ARM, CS_MODE_THUMB); md.detail = True
NAMES={0x40000000:"GPIOA",0x40000400:"GPIOB",0x40000800:"GPIOC",0x40000C00:"GPIOD",
       0x40001400:"AFIO",0x40010C00:"RCC",0x40014000:"USB",0x1FFFF400:"INFO4",
       0x40003000:"QSPI",0x40009000:"SPIM2"}
def u32(off): return struct.unpack_from("<I", DATA, off)[0]
print("decoding...")
insns=[]; pos=0
while pos<N:
    d=list(md.disasm(DATA[pos:], BASE+pos))
    if d: insns.extend(d); pos+=sum(i.size for i in d)
    else: pos+=2

def dump_region(lo,hi,label):
    print(f"\n##### {label}: 0x{lo:08X}-0x{hi:08X} #####")
    for i in insns:
        if lo<=i.address<hi:
            annot=""
            if i.mnemonic=='ldr' and len(i.operands)==2:
                d=i.operands[1]
                if d.type==CS_OP_MEM and d.mem.base==A.ARM_REG_PC:
                    la=((i.address+4)&~3)+d.mem.disp; fo=la-BASE
                    if 0<=fo<N-3:
                        v=u32(fo); nm=NAMES.get(v)
                        annot=f"  ; =0x{v:08X}"+(f" [{nm}]" if nm else f" (ram/data)")
            if i.mnemonic in ('movw','movt') and len(i.operands)==2 and i.operands[1].type==CS_OP_IMM:
                annot=f"  ; 0x{i.operands[1].imm:x}"
            print(f"  0x{i.address:08X}: {i.mnemonic:8} {i.op_str}{annot}")

dump_region(0x0800F230,0x0800F320,"alt config helper @0x800F230")
dump_region(0x08003BCC,0x08003EA0,"GPIOC/AFIO/RCC init candidate @0x8003BCC")
