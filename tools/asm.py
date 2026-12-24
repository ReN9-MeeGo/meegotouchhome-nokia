#!/usr/bin/env python3
"""Compact disassembly of target functions, literals and call names inlined.
usage: asm.py unit name-prefix-or-hex[,..]"""
import json, os, re, struct, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H); sys.path.insert(0, H)
from gen_target import Elf
elf = Elf(R + '/target/call-ui')
def s_at(a):
    b = elf.read(a, 300) or b''
    return b.split(b'\0')[0].decode('latin1')
TC = os.path.expanduser('~/QtSDK/Madde/toolchains/arm-2009q3-67-arm-none-linux-gnueabi-x86_64-unknown-linux-gnu/arm-2009q3-67/bin/arm-none-linux-gnueabi-')
FI = json.load(open(H + '/funcinfo.json'))
want = []
for w in sys.argv[2].split(','):
    if re.match(r'^[0-9a-f]{5}$', w):
        if '%08x' % int(w, 16) not in FI: print('no function at', w); continue
        want.append(('=', subprocess.run(['c++filt', FI['%08x' % int(w, 16)]['name']], capture_output=True, text=True).stdout.strip()))
    else: want.append(('^', w))
out = subprocess.run([TC + 'objdump', '-dr', '--no-show-raw-insn', '-C', R + '/build/target/%s.o' % sys.argv[1]], capture_output=True, text=True).stdout
F, cur = [], None
for l in out.split('\n'):
    m = re.match(r'^([0-9a-f]+) <(.*)>:$', l)
    if m: cur = (m.group(2), int(m.group(1), 16), []); F.append(cur); continue
    if cur and l.strip(): cur[2].append(l)
seen = set()
for n, base, L in F:
    if not any(n == w if k == '=' else n.startswith(w) for k, w in want) or n in seen: continue
    seen.add(n)
    I, lit = [], {}
    for l in L:
        m = re.match(r'^\s*([0-9a-f]+):\s+(\S+)\s*(.*)$', l)
        if m and not m.group(2).startswith('R_ARM'):
            a = int(m.group(1), 16) - base; I.append([a, m.group(2), re.sub(r'\s*; 0x[0-9a-f]+$', '', m.group(3)), '']); continue
        m = re.search(r'(R_ARM_\w+)\s+(.*)$', l)
        if m:
            a = int(l.split(':')[0], 16) - base
            if I[-1][0] == a: I[-1][3] = m.group(2)
            else: I.append([a, '.word', '0', m.group(2)])
    W = {}
    for a, op, ar, rel in I:
        if op == '.word':
            v = int(ar.split()[0], 16)
            if rel.startswith('.LC_'): W[a] = '"%s"' % s_at(int(rel[4:].split('+')[0], 16))
            else: W[a] = rel or v
    print('## %s' % n)
    end = min([a for a in W] or [1 << 30])
    for a, op, ar, rel in I:
        if op in ('.word', 'nop'): continue
        m = re.search(r'; ([0-9a-f]+) <', ar)
        if 'pc, #' in ar and m:
            t = int(m.group(1), 16) - base; v = W.get(t, '?')
            if op.startswith('vldr') and isinstance(v, int):
                hi = W.get(t + 4, 0)
                v = struct.unpack('<d', struct.pack('<II', v, hi if isinstance(hi, int) else 0))[0] if ar[0] == 'd' else struct.unpack('<f', struct.pack('<I', v))[0]
            ar = ar.split(',')[0] + ', =%s' % (hex(v) if isinstance(v, int) else v)
        elif re.match(r'^[0-9a-f]+ <', ar):
            ar = rel if rel else '->%x' % (int(ar.split()[0], 16) - base)
        elif rel: ar += ' ' + rel
        print('%x %s %s' % (a, op, ar))
