#!/usr/bin/env python3
"""Disassemble a target (or base) unit object with string literals annotated.
Usage: dis.py <obj> [function-substring]"""
import os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
TC = os.path.expanduser('~/QtSDK/Madde/toolchains/arm-2009q3-67-arm-none-linux-gnueabi-x86_64-unknown-linux-gnu/arm-2009q3-67/bin/arm-none-linux-gnueabi-')
SO = os.path.join(ROOT, 'target/call-ui')
sys.path.insert(0, HERE)
from gen_target import Elf
elf = Elf(SO)
def s_at(addr):
    b = elf.read(addr, 200) or b''
    return b.split(b'\0')[0].decode('latin1')
out = subprocess.run([TC + 'objdump', '-dr', '--no-show-raw-insn', '-C', sys.argv[1]],
                     capture_output=True, text=True).stdout
want = sys.argv[2] if len(sys.argv) > 2 else None
show = want is None
for line in out.splitlines():
    m = re.match(r'^[0-9a-f]+ <(.*)>:$', line)
    if m:
        show = want is None or want in m.group(1)
    if not show:
        continue
    line = re.sub(r'\.LC_([0-9a-f]+)', lambda m: '"%s"' % s_at(int(m.group(1), 16)), line)
    print(line)
