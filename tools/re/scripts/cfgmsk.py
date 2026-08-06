#!/usr/bin/env python3
"""Find EVERY GPIO pin config by locating all CFGMSK (offset 0x30) stores."""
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
def u32(off): return struct.unpack_from("<I", DATA, off)[0]

print("decoding...")
insns=[]; pos=0
while pos<N:
    d=list(md.disasm(DATA[pos:], BASE+pos))
    if d: insns.extend(d); pos+=sum(i.size for i in d)
    else: pos+=2
print(f"  {len(insns)} insns")

def back_resolve(k, reg, window=50):
    for j in range(k-1, max(-1,k-window), -1):
        i=insns[j]; m=i.mnemonic; ops=i.operands
        if m in ('ldr',) and len(ops)==2 and ops[0].type==CS_OP_REG and i.reg_name(ops[0].reg)==reg:
            d=ops[1]
            if d.type==CS_OP_MEM and d.mem.base==A.ARM_REG_PC:
                la=((i.address+4)&~3)+d.mem.disp; fo=la-BASE
                if 0<=fo<N-3: return u32(fo)
        if m in ('movs','mov','movw') and len(ops)==2 and ops[0].type==CS_OP_REG and i.reg_name(ops[0].reg)==reg:
            if ops[1].type==CS_OP_IMM: return ops[1].imm & 0xFFFFFFFF
        if m in ('mvns',) and len(ops)==2 and ops[0].type==CS_OP_REG and i.reg_name(ops[0].reg)==reg:
            if ops[1].type==CS_OP_REG:
                inner=back_resolve(j, i.reg_name(ops[1].reg), window-1)
                return None if inner is None else (~inner)&0xFFFFFFFF
        if m in ('movs','mov') and len(ops)==2 and ops[0].type==CS_OP_REG and i.reg_name(ops[0].reg)==reg and ops[1].type==CS_OP_REG:
            return back_resolve(j, i.reg_name(ops[1].reg), window-1)
    return None

# Find all STR reg, [rX, #0x30]
cfgmsk_writes=[]
for k,i in enumerate(insns):
    if i.mnemonic in ('str',) and len(i.operands)==2:
        src=i.operands[0]; dst=i.operands[1]
        if dst.type==CS_OP_MEM and dst.mem.base!=0 and dst.mem.disp==0x30:
            base_reg=i.reg_name(dst.mem.base)
            bval=back_resolve(k, base_reg)
            if bval in GPIO_BASES:
                val = back_resolve(k, i.reg_name(src.reg)) if src.type==CS_OP_REG else None
                cfgmsk_writes.append((i.address, GPIO_BASES[bval], bval, val))

print(f"\n=== {len(cfgmsk_writes)} CFGMSK writes (GPIO pin configs) ===")
pins={}
for addr,port,bval,val in cfgmsk_writes:
    if val is not None:
        mask = (~val) & 0xFFFF   # pin bitmask being configured
        bits=[str(b) for b in range(16) if mask&(1<<b)]
        label=",".join(bits)
    else:
        label="?"
    pins.setdefault((port,label),[]).append(addr)
    print(f"  0x{addr:08X}: GPIO{port} CFGMSK<-0x{val if val is not None else 0:x} (pin {label})")

print(f"\n=== Distinct pin-config events by (port,pin) ===")
for (port,label),addrs in sorted(pins.items()):
    print(f"  GPIO{port} pin {label}: {len(addrs)}x @ {[hex(a) for a in addrs[:4]]}")
