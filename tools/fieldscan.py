#!/usr/bin/env python3
"""List every this-relative access in methods of a class (heuristic: registers that hold the
incoming r0, tracked linearly through mov/ldr-free copies). Usage: fieldscan.py <so> <Class>"""
import os, struct, sys, subprocess, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_target import Elf
import capstone
from capstone import arm as A
elf = Elf(sys.argv[1]); cls = sys.argv[2]
md = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_ARM); md.detail = True
mang = '_ZN%d%s' % (len(cls), cls); mangk = '_ZNK%d%s' % (len(cls), cls)
fields = collections.defaultdict(lambda: collections.defaultdict(set))
for s in elf.dynsyms():
    if s['type'] != 2 or not s['shndx'] or not (s['name'].startswith(mang) or s['name'].startswith(mangk)):
        continue
    if 'qt_meta' in s['name'] or 'D0Ev' in s['name']:
        pass
    name = subprocess.run(['c++filt', s['name']], capture_output=True, text=True).stdout.strip()
    short = name.split('::', 1)[1].split('(')[0]
    code = elf.read(s['value'], s['size'])
    this = {A.ARM_REG_R0}
    for i in md.disasm(code, s['value']):
        if i.mnemonic in ('bl', 'blx') or i.mnemonic.startswith('bl'):
            this -= {A.ARM_REG_R0, A.ARM_REG_R1, A.ARM_REG_R2, A.ARM_REG_R3, A.ARM_REG_R12}
            continue
        ops = i.operands
        mem = [o for o in ops if o.type == A.ARM_OP_MEM]
        if mem and mem[0].mem.base in this and mem[0].mem.index == 0:
            m = i.mnemonic.rstrip('eqnltgshicvlspm') if False else i.mnemonic
            fields[mem[0].mem.disp][m].add(short)
        r, w = i.regs_access()
        if i.mnemonic.startswith('mov') and len(ops) == 2 and ops[1].type == A.ARM_OP_REG and ops[1].reg in this:
            this.add(ops[0].reg); continue
        if i.mnemonic in ('subs', 'sub') and len(ops) == 3 and ops[1].type == A.ARM_OP_REG and ops[1].reg in this \
                and ops[2].type == A.ARM_OP_IMM and ops[2].imm == 0:
            this.add(ops[0].reg); continue
        for x in w:
            this.discard(x)
for off in sorted(fields):
    acc = fields[off]
    kinds = ' '.join(sorted(acc))
    users = sorted(set().union(*acc.values()))
    print('%#05x  %-28s %s' % (off, kinds[:28], ', '.join(users)[:150]))
