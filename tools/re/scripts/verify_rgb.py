#!/usr/bin/env python3
"""Verify WS2812 pin B15 and enable pin A5 in the firmware."""
import struct
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_OP_MEM, CS_OP_IMM, CS_OP_REG
from capstone import arm as A
from pathlib import Path
_ROOT = Path(__file__).resolve().parents[3]
import os
_KB = os.environ.get("QMK_RE_KEYBOARD", "lucky65/v3")
_FW = _ROOT / "keyboards" / _KB / "re/inputs/original_firmware.bin"
DATA = open(_FW, "rb").read()
BASE=0x08000000; N=len(DATA)
md=Cs(CS_ARCH_ARM,CS_MODE_THUMB); md.detail=True
GPIO={0x40000000:"A",0x40000400:"B",0x40000800:"C",0x40000C00:"D"}
def u32(o): return struct.unpack_from("<I",DATA,o)[0]
insns=[]; pos=0
while pos<N:
    d=list(md.disasm(DATA[pos:],BASE+pos))
    if d: insns.extend(d); pos+=sum(i.size for i in d)
    else: pos+=2

def back_resolve(k,reg,window=60,depth=0):
    if depth>6: return None
    for j in range(k-1,max(-1,k-window),-1):
        i=insns[j]; m=i.mnemonic; ops=i.operands
        if m=='ldr' and len(ops)==2 and ops[0].type==CS_OP_REG and i.reg_name(ops[0].reg)==reg:
            d=ops[1]
            if d.type==CS_OP_MEM and d.mem.base==A.ARM_REG_PC:
                la=((i.address+4)&~3)+d.mem.disp; fo=la-BASE
                if 0<=fo<N-3: return u32(fo)
        if m in ('movs','mov','movw') and len(ops)==2 and ops[0].type==CS_OP_REG and i.reg_name(ops[0].reg)==reg:
            if ops[1].type==CS_OP_IMM: return ops[1].imm&0xFFFFFFFF
        if m in ('movs','mov') and len(ops)==2 and ops[0].type==CS_OP_REG and i.reg_name(ops[0].reg)==reg and ops[1].type==CS_OP_REG:
            return back_resolve(j,i.reg_name(ops[1].reg),window-1,depth+1)
    return None

# Find all calls to cfg helper 0x800f1f0 and report pin + port, focus on B15/A5/Aanything not yet seen
print("=== All pins configured via 0x800F1F0 (port-resolved, wide) ===")
allpins={}
for k,i in enumerate(insns):
    if i.mnemonic=='bl' and len(i.operands)==1 and i.operands[0].type==CS_OP_IMM and i.operands[0].imm==0x0800f1f0:
        r0=back_resolve(k,'r0'); r1=back_resolve(k,'r1'); r2=back_resolve(k,'r2')
        port=GPIO.get(r0,'?')
        pin = (r1.bit_length()-1) if (r1 and (r1&(r1-1))==0) else r1
        allpins.setdefault((port,pin),set()).add(r2)
for (port,pin),cfgs in sorted(allpins.items(), key=lambda x:(x[0][0], x[0][1] if x[0][1] else 0)):
    cs=' '.join(f"0x{c:x}" for c in sorted(c for c in cfgs if c is not None))
    print(f"  {port}{pin}: {cs}")

print("\n=== Look for BSRR/ODR drive of B15 (0x8000) and A5 (0x20) - RGB data/enable ===")
# search whole image for the immediate 0x8000 and 0x20 near GPIO stores
for target,name in [(0x8000,"B15"),(0x20,"A5/B5"),(0x80000,"B15 reset<<16")]:
    hits=[i.address for ii,i in enumerate(insns)
          if i.mnemonic in ('movs','mov','movw') and len(i.operands)==2
          and i.operands[1].type==CS_OP_IMM and i.operands[1].imm==target]
    if hits:
        print(f"  imm 0x{target:X} ({name}): {[hex(h) for h in hits[:6]]} ({len(hits)} total)")
