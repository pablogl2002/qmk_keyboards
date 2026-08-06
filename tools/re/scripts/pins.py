#!/usr/bin/env python3
"""Enumerate every pin configured via the GPIO config helper(s)."""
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
md = Cs(CS_ARCH_ARM, CS_MODE_THUMB); md.detail = True
GPIO_BASES = {0x40000000:"A",0x40000400:"B",0x40000800:"C",0x40000C00:"D"}
def u32(off): return struct.unpack_from("<I", DATA, off)[0]

print("decoding...")
insns=[]; pos=0
while pos<N:
    d=list(md.disasm(DATA[pos:], BASE+pos))
    if d: insns.extend(d); pos+=sum(i.size for i in d)
    else: pos+=2
byaddr={i.address:i for i in insns}
idx={i.address:k for k,i in enumerate(insns)}
print(f"  {len(insns)} insns")

# helpers to resolve a register's value just before a given instruction index
def resolve_lit(ops, opn):
    d=ops[opn]
    if d.type==CS_OP_MEM and d.mem.base==A.ARM_REG_PC:
        la=((0)*0); return None  # filled below
    return None

def back_resolve(insn_k, reg, window=40):
    """Scan backward up to `window` insns for the value last assigned to `reg`."""
    k=insn_k
    for j in range(k-1, max(-1,k-window), -1):
        i=insns[j]
        m=i.mnemonic; ops=i.operands
        # ldr rX,[pc,#d]
        if m in ('ldr',) and len(ops)==2 and ops[0].type==1 and i.reg_name(ops[0].reg)==reg:
            d=ops[1]
            if d.type==CS_OP_MEM and d.mem.base==A.ARM_REG_PC:
                la=((i.address+4)&~3)+d.mem.disp; fo=la-BASE
                if 0<=fo<N-3: return u32(fo)
        # movs/mov/movw rX, #imm
        if m in ('movs','mov','movw') and len(ops)==2 and ops[0].type==1 and i.reg_name(ops[0].reg)==reg:
            if ops[1].type==CS_OP_IMM: return ops[1].imm & 0xFFFFFFFF
        # movt modifies high half - skip (would need combine)
        # rX = rY (movs rX,rY)
        if m in ('movs','mov') and len(ops)==2 and ops[0].type==1 and i.reg_name(ops[0].reg)==reg and ops[1].type==1:
            return back_resolve(j, i.reg_name(ops[1].reg), window-1)
    return None

def decode_cfg(cfg):
    if cfg is None: return "?"
    mode = cfg & 3
    otype=(cfg>>2)&1
    spd=(cfg>>3)&3
    pupd=(cfg>>5)&3
    af=(cfg>>7)&0xF
    cur=(cfg>>11)&3
    mn={0:"IN",1:"OUT",2:"AF",3:"ANL"}[mode]
    pu={0:"-",1:"UP",2:"DN"}[pupd]
    ty={0:"PP",1:"OD"}[otype]
    return f"{mn} {ty} {pu} spd{spd} af{af} cur{cur}"

CONFIG_FUNCS={0x0800f1f0:"cfgA"}  # add more if found
# Find all BL/BX targets == 0x800f1f0
calls=[]
for k,i in enumerate(insns):
    if i.mnemonic in ('bl','blx') and len(i.operands)==1 and i.operands[0].type==CS_OP_IMM:
        tgt=i.operands[0].imm
        if tgt in CONFIG_FUNCS.values() or tgt==0x0800f1f0:
            r0=back_resolve(k,'r0')
            r1=back_resolve(k,'r1')
            r2=back_resolve(k,'r2')
            calls.append((i.address,tgt,r0,r1,r2))

print(f"\n=== {len(calls)} calls to GPIO cfg helper @0x800F1F0 ===")
# group by (port, pin)
seen={}
for addr,tgt,r0,r1,r2 in calls:
    port=GPIO_BASES.get(r0,"?") if r0 is not None else "?"
    pin = (r1.bit_length()-1) if (r1 and (r1 & (r1-1))==0) else r1  # pin index if power of 2
    key=(port, pin)
    seen.setdefault(key,[]).append((addr, r2))
    c = r2 if r2 is not None else 0
    pl = pin if pin is not None else '?'
    print(f"  0x{addr:08X}: {port}{pl:>2}  cfg=0x{c:<5x} [{decode_cfg(r2)}]")

print(f"\n=== Unique (port,pin) configured ({len(seen)}) ===")
for (port,pin),lst in sorted(seen.items()):
    cfgs=sorted(set(hex(a[1]) for a in lst))
    pl = pin if pin is not None else '?'
    print(f"  {port}{pl:>2}: {len(lst)} cfg call(s) -> {cfgs}")
