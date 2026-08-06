#!/usr/bin/env python3
"""Disassemble Lucky65 V3 firmware and locate GPIO/matrix/RGB config."""
import struct, json
from collections import defaultdict
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_OP_MEM, CS_OP_IMM, CS_OP_REG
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

GPIO_BASES = {0x40000000:"A",0x40000400:"B",0x40000800:"C",0x40000C00:"D",
              0x40001400:"AFIO",0x40001C00:"TIM1",0x40002000:"TIM2",
              0x40002400:"TIM3",0x40002800:"TIM4",0x40003000:"QSPI",
              0x40009000:"SPIM2",0x40008800:"I2C1",0x40014000:"USB",
              0x40010000:"AHB"}

def u32(off): return struct.unpack_from("<I", DATA, off)[0]

print("=== Disassembling full image (Thumb, resyncing over data) ===")
insns = []
pos = 0
while pos < N:
    decoded = list(md.disasm(DATA[pos:], BASE + pos))
    if decoded:
        insns.extend(decoded)
        pos += sum(i.size for i in decoded)
    else:
        pos += 2   # skip 2 bytes on hard decode failure
print(f"  decoded {len(insns)} instructions")
byaddr = {i.address: i for i in insns}

# Forward value tracking: reg name -> last known 32-bit value
regval = {}
accesses = []   # (insn_addr, base_val, offset, mnemonic, op_str)
movw_movt_constructs = defaultdict(list)  # full32 -> [movt addr]

for i in insns:
    m = i.mnemonic
    ops = i.operands
    upd = None

    if m == 'movw' and len(ops) == 2 and ops[1].type == CS_OP_IMM:
        r = i.reg_name(ops[0].reg)
        upd = (r, ops[1].imm & 0xFFFF)
    elif m == 'movt' and len(ops) == 2 and ops[1].type == CS_OP_IMM:
        r = i.reg_name(ops[0].reg)
        if r in regval:
            upd = (r, ((ops[1].imm & 0xFFFF) << 16) | (regval[r] & 0xFFFF))
            if upd[1] in GPIO_BASES:
                movw_movt_constructs[upd[1]].append(i.address)
    elif m in ('mov',) and len(ops) == 2 and ops[1].type == CS_OP_IMM:
        r = i.reg_name(ops[0].reg)
        upd = (r, ops[1].imm & 0xFFFFFFFF)
    elif m in ('ldr','ldrb','ldrh') and len(ops) >= 1:
        # LDR rX, [pc, #disp] literal pool load
        d = ops[1] if len(ops) >= 2 else None
        if d and d.type == CS_OP_MEM and d.mem.base == A.ARM_REG_PC:
            disp = d.mem.disp
            lit_addr = ((i.address + 4) & ~3) + disp
            foff = lit_addr - BASE
            if 0 <= foff < N - 3:
                r = i.reg_name(ops[0].reg)
                upd = (r, u32(foff))

    if upd:
        regval[upd[0]] = upd[1]

    # detect memory access to a peripheral base register
    if m in ('str','strb','strh','ldr','ldrb','ldrh'):
        memop = None
        for o in ops:
            if o.type == CS_OP_MEM and o.mem.base != 0:
                memop = o; break
        if memop:
            base_reg = i.reg_name(memop.mem.base)
            off = memop.mem.disp
            if base_reg in regval and regval[base_reg] in GPIO_BASES:
                accesses.append((i.address, regval[base_reg], off, m, i.op_str))

print("\n=== Peripheral addresses built by MOVW+MOVT ===")
for v, ats in sorted(movw_movt_constructs.items()):
    print(f"  0x{v:08X} {GPIO_BASES[v]:6}: {[hex(a) for a in ats]}")

# Also: literal-pool (PC-relative LDR) loads of peripheral bases
print("\n=== Peripheral bases loaded via LDR [pc] (literal pool) ===")
litbases = defaultdict(list)
regval2 = {}
for i in insns:
    if i.mnemonic == 'ldr' and len(i.operands)==2:
        d=i.operands[1]
        if d.type==CS_OP_MEM and d.mem.base==A.ARM_REG_PC:
            disp=d.mem.disp; lit=((i.address+4)&~3)+disp; fo=lit-BASE
            if 0<=fo<N-3:
                v=u32(fo); r=i.reg_name(i.operands[0].reg); regval2[r]=v
                if v in GPIO_BASES: litbases[v].append(i.address)
for v,ats in sorted(litbases.items()):
    print(f"  0x{v:08X} {GPIO_BASES[v]:6}: {[hex(a) for a in ats]}")

print(f"\n=== Memory accesses to peripherals ({len(accesses)}) ===")
summary = defaultdict(list)
for a,bv,off,mn,ops in accesses:
    summary[(GPIO_BASES[bv],off)].append((mn,a))
for (name,off),lst in sorted(summary.items()):
    kinds = sorted(set(k for k,_ in lst))
    sample = [hex(a) for _,a in lst[:3]]
    print(f"  {name}+0x{off:02X}: {len(lst)}x {kinds}  e.g. {sample}")

_OUT = _ROOT / "keyboards" / _KB / "re/outputs/gpio_accesses.json"
with open(_OUT, "w") as f:
    json.dump([{"addr":a,"base":GPIO_BASES[b],"off":off,"op":mn,"ops":ops}
               for a,bv,off,mn,ops in accesses], f, indent=1)
print("\nsaved re/gpio_accesses.json")
