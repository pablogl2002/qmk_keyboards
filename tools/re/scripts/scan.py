#!/usr/bin/env python3
"""Dump direct GPIO accesses with resolved values + their containing functions."""
import struct
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_OP_MEM, CS_OP_IMM, CS_OP_REG
from capstone import arm as A

from pathlib import Path
_ROOT = Path(__file__).resolve().parents[3]
import os
_KB = os.environ.get("QMK_RE_KEYBOARD", "lucky65/v3")
_FW = _ROOT / "keyboards" / _KB / "re/inputs/original_firmware.bin"
DATA = open(_FW, "rb").read()
BASE = 0x08000000; N = len(DATA)
md = Cs(CS_ARCH_ARM, CS_MODE_THUMB); md.detail = True
GPIO_BASES = {0x40000000:"A",0x40000400:"B",0x40000800:"C",0x40000C00:"D"}
GPIO_OFFSETS={0x00:"MODER",0x04:"OTYPER",0x08:"OSPEEDR",0x0C:"PUPDR",
              0x10:"IDR",0x14:"ODR",0x18:"BSRR",0x30:"CFGMSK",0x20:"AFRL",0x24:"AFRH"}
def u32(off): return struct.unpack_from("<I", DATA, off)[0]
print("decoding...")
insns=[]; pos=0
while pos<N:
    d=list(md.disasm(DATA[pos:], BASE+pos))
    if d: insns.extend(d); pos+=sum(i.size for i in d)
    else: pos+=2
print(f"  {len(insns)} insns")

def back_resolve(k, reg, window=60, depth=0):
    if depth>6: return None
    for j in range(k-1, max(-1,k-window), -1):
        i=insns[j]; m=i.mnemonic; ops=i.operands
        if m in ('ldr',) and len(ops)==2 and ops[0].type==CS_OP_REG and i.reg_name(ops[0].reg)==reg:
            d=ops[1]
            if d.type==CS_OP_MEM and d.mem.base==A.ARM_REG_PC:
                la=((i.address+4)&~3)+d.mem.disp; fo=la-BASE
                if 0<=fo<N-3: return u32(fo)
        if m in ('movs','mov','movw','mvns') and len(ops)==2 and ops[0].type==CS_OP_REG and i.reg_name(ops[0].reg)==reg:
            if ops[1].type==CS_OP_IMM:
                v=ops[1].imm & 0xFFFFFFFF
                return (~v)&0xFFFFFFFF if m=='mvns' else v
            if ops[1].type==CS_OP_REG:
                return back_resolve(j, i.reg_name(ops[1].reg), window-1, depth+1)
        if m in ('add','adds') and len(ops)==3 and ops[0].type==CS_OP_REG and i.reg_name(ops[0].reg)==reg:
            # add rd, rs, #imm
            if ops[1].type==CS_OP_REG and ops[2].type==CS_OP_IMM:
                base=back_resolve(j, i.reg_name(ops[1].reg), window-1, depth+1)
                if base is not None: return (base + ops[2].imm)&0xFFFFFFFF
    return None

# Find direct GPIO accesses and resolve
print("\n=== Direct GPIO accesses (base resolved via backward scan) ===")
hits=[]
for k,i in enumerate(insns):
    if i.mnemonic in ('str','strb','strh','ldr','ldrb','ldrh') and len(i.operands)>=2:
        for o in i.operands:
            if o.type==CS_OP_MEM and o.mem.base!=0:
                breg=i.reg_name(o.mem.base)
                bv=back_resolve(k, breg)
                if bv in GPIO_BASES:
                    src=i.operands[0]
                    val=None
                    if src.type==CS_OP_REG: val=back_resolve(k,i.reg_name(src.reg))
                    elif src.type==CS_OP_IMM: val=src.imm
                    hits.append((i.address,GPIO_BASES[bv],o.mem.disp,i.mnemonic,val,i.op_str))
                break
for a,port,off,mn,val,ops in sorted(hits):
    nm=GPIO_OFFSETS.get(off,f"+0x{off:X}")
    v=f"0x{val:X}" if val is not None else "?"
    print(f"  0x{a:08X} GPIO{port}.{nm:7} {mn:5} val={v:12} | {ops}")

# Dump the function containing the IDR read at 0x800aeee (the scan candidate)
print("\n=== Function around IDR read @0x0800AEEE (likely scan) ===")
lo,hi=0x0800ae00,0x0800afc0
for i in insns:
    if lo<=i.address<hi:
        if i.address%2: continue
        annot=""
        if i.mnemonic=='ldr' and len(i.operands)==2:
            d=i.operands[1]
            if d.type==CS_OP_MEM and d.mem.base==A.ARM_REG_PC:
                la=((i.address+4)&~3)+d.mem.disp; fo=la-BASE
                if 0<=fo<N-3:
                    v=u32(fo); annot=f"  ; =0x{v:08X}"+(f"[GPIO{'A' if v==0x40000000 else 'B' if v==0x40000400 else 'C' if v==0x40000800 else 'D' if v==0x40000C00 else ''}]" if v in GPIO_BASES else "")
        print(f"  0x{i.address:08X}: {i.mnemonic:8} {i.op_str}{annot}")
