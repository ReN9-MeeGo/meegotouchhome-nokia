#!/usr/bin/env python3
"""String literals per function, target against ours, also for matching functions
(quickreport.py ignores string contents). usage: strcheck.py [-v] [unit...]"""
import json, os, re, struct, subprocess, sys
from collections import Counter
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H); sys.path.insert(0, H)
from gen_target import Elf
elf = Elf(R + '/target/call-ui')
sec = [(s['addr'], s['addr'] + s['size'], n) for n, s in elf.by_name.items() if s['addr']]
def tstr(a):
    if not any(s <= a < e and n == '.rodata' for s, e, n in sec): return None
    return (elf.read(a, 2000) or b'').split(b'\0')[0]
TC = os.path.expanduser('~/QtSDK/Madde/toolchains/arm-2009q3-67-arm-none-linux-gnueabi-x86_64-unknown-linux-gnu/arm-2009q3-67/bin/arm-none-linux-gnueabi-')
def funcs(o):
    F, cur = {}, None
    for l in subprocess.run([TC + 'objdump', '-dr', o], capture_output=True, text=True).stdout.split('\n'):
        m = re.match(r'^[0-9a-f]+ <(.*)>:$', l)
        if m: cur = F.setdefault(m.group(1), []); continue
        m = re.search(r'R_ARM_(?:GOTOFF32|ABS32|REL32)\s+(\S+)', l)
        if m and cur is not None: cur.append(m.group(1))
    return F
def lcs(o):
    d = open(o, 'rb').read(); off, = struct.unpack_from('<I', d, 32); n, x = struct.unpack_from('<HH', d, 48)
    S = [struct.unpack_from('<10I', d, off + 40 * i) for i in range(n)]; out = {}
    for s in S:
        if s[1] == 2:
            st = S[s[6]]
            for k in range(s[5] // 16):
                a, v, z, i, h, sh = struct.unpack_from('<IIIBBH', d, s[4] + 16 * k)
                e = d.index(b'\0', st[4] + a); nm = d[st[4] + a:e].decode()
                if nm.startswith('.LC') and 0 < sh < n and S[sh][2] & 0x20:   # SHF_STRINGS
                    p = S[sh][4] + v; out[nm] = d[p:d.index(b'\0', p)]
    return out
argv = [a for a in sys.argv[1:] if a != '-v']
U = argv or [u for u in json.load(open(H + '/units.json')) if os.path.exists(R + '/src/%s.cpp' % u)]
bad = 0
for u in U:
    b = R + '/build/base/%s.o' % u
    if not os.path.exists(b): continue
    T, B, L = funcs(R + '/build/target/%s.o' % u), funcs(b), lcs(b)
    for n in T:
        if n not in B: continue
        t = Counter(s for s in (tstr(int(m.group(1), 16)) for m in (re.match(r'\.LC_([0-9a-f]+)', r) for r in T[n]) if m) if s is not None)
        o = Counter(L[r] for r in B[n] if r in L)
        d1, d2 = t - o, o - t
        if d1 or d2:
            bad += 1; dm = subprocess.run(['c++filt', n], capture_output=True, text=True).stdout.strip()
            print('%s %s\n   target %s\n   ours   %s' % (u, dm[:90], [s.decode('latin1') for s in d1.elements()], [s.decode('latin1') for s in d2.elements()]))
print('%d functions with different strings' % bad)
