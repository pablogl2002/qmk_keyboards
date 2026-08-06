#!/usr/bin/env python3
"""Dump disassembly around target addresses with literal-pool resolution."""
import struct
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

GPIO_BASES = {0x40000000:"GPIOA",0x40000400:"GPIOB",0x40000800:"GPIOC",
              0x40000C00:"GPIOD",0x40001400:"AFIO",0x40001C00:"TIM1",
              0x40002000:"TIM2",0x40002400:"TIM3",0x40002800:"TIM4",
              0x40003000:"QSPI",0x40009000:"SPIM2",0x40008800:"I2C1",
              0x40014000:"USB",0x40010000:"AHB"}

def u32(off): return struct.unpack_from("<I", DATA, off)[0]
def litval(addr):
    """If insn is LDR r,[pc,#d] return loaded constant else None."""
    return None

def dump_func(center, before=0x60, after=0x120, label=""):
    start = center - before
    # resync disassembly from a bit before start
    pos = max(0, start - BASE)
    # decode forward collecting instructions; trim to window
    out = []
    # ensure we start decoding a bit earlier to resync
    pre = 0x20
    p = max(0, start - BASE - pre)
    insns = []
    while p < min(N, (center + after) - BASE + 0x10):
        decoded = list(md.disasm(DATA[p:], BASE+p))
        if decoded:
            insns.extend(decoded); p += sum(i.size for i in decoded)
        else:
            p += 2
    print(f"\n##### {label} around 0x{center:08X} #####")
    for i in insns:
        if i.address < start or i.address > center+after: continue
        annot = ""
        # annotate PC-relative literal loads
        if i.mnemonic=='ldr' and len(i.operands)==2:
            d=i.operands[1]
            if d.type==CS_OP_MEM and d.mem.base==A.ARM_REG_PC:
                la=((i.address+4)&~3)+d.mem.disp; fo=la-BASE
                if 0<=fo<N-3:
                    v=u32(fo)
                    nm=GPIO_BASES.get(v)
                    annot=f"  ; =0x{v:08X}"+(f" [{nm}]" if nm else "")
        # annotate movw/movt imm
        if i.mnemonic in ('movw','movt') and len(i.operands)==2 and i.operands[1].type==CS_OP_IMM:
            annot=f"  ; 0x{i.operands[1].imm:x}"
        print(f"  0x{i.address:08X}: {i.mnemonic:8} {i.op_str}{annot}")

# GPIO config / scan candidate clusters
for (c,lab) in [
    (0x0800c93a, "GPIOB cluster A (7 refs)"),
    (0x0800c93a+0x10, "GPIOB cluster A detail"),
    (0x080043ba, "GPIOB cluster B"),
    (0x0800aed4, "GPIOB cluster C"),
    (0x08002910, "GPIOB ref #1"),
    (0x08003c9a, "GPIOC cluster A"),
    (0x0800cad4, "GPIOC cluster B"),
    (0x0800f5ba, "QSPI ref"),
]:
    dump_func(c, before=0x30, after=0x60, label=lab)
