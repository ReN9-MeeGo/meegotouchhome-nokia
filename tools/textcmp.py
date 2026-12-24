#!/usr/bin/env python3
"""Compare .text of two linked libraries word by word. Usage: textcmp.py ORIG OURS
Branch targets are compared by symbol or by offset in .text; GOT/PLT-relative literal
words cannot be equal and are only counted."""
import re, struct, subprocess, sys
import capstone
def load(p):
    d = open(p, 'rb').read()
    S = {}
    for l in subprocess.run(['readelf', '-SW', p], capture_output=True, text=True).stdout.splitlines():
        m = re.match(r'\s*\[\s*\d+\] (\S+)\s+\S+\s+(\w+) (\w+) (\w+)', l)
        if m: S[m[1]] = [int(x, 16) for x in m.groups()[1:]]
    a, o, n = S['.text']
    pa, _, pn = S['.plt']
    r = subprocess.run(['readelf', '-rW', p], capture_output=True, text=True).stdout
    names = [l.split()[4].split('@')[0] for l in r.splitlines() if 'R_ARM_JUMP_SLOT' in l]
    return struct.unpack('<%dI' % (n // 4), d[o:o + n]), a, pa, pn, names
A, B = load(sys.argv[1]), load(sys.argv[2])
D = len(B[0]) - len(A[0])     # crt start-up code differs in size; align the ends
CRT = 0x40                     # words before the first unit
print('.text words', len(A[0]), len(B[0]))
def tgt(L, i, w):
    off = w & 0xffffff
    off = (off - (1 << 24) if off >> 23 else off) * 4
    t = L[1] + i * 4 + 8 + off
    if L[2] <= t < L[2] + L[3]:
        k = (t - L[2] - (L[3] - 12 * len(L[4]))) // 12
        return L[4][k]
    return t - L[1] - (4 * D if L is B else 0)
import collections
delta = collections.Counter()
lit = bad = same = 0
out = []
# literal words: pc-relative load targets
def lits(W):
    s = set()
    for i, w in enumerate(W):
        if w & 0x0f7f0000 == 0x051f0000:
            s.add(i + 2 + (w & 0xfff) // 4 * (1 if w >> 23 & 1 else -1))
        elif w & 0x0f3f0e00 == 0x0d1f0a00:  # vldr
            k = i + 2 + (w & 0xff) * (1 if w >> 23 & 1 else -1); s |= {k, k + 1}
    return s
la, lb = lits(A[0]), lits(B[0])
for i in range(CRT - 0, len(A[0])):
    x, y = A[0][i], B[0][i + D]
    if x == y: same += 1
    elif i in la and i + D in lb: lit += 1; delta[(y - x + (1 << 31)) % (1 << 32) - (1 << 31)] += 1
    elif x >> 24 == y >> 24 and x >> 25 & 7 == 5 and tgt(A, i, x) == tgt(B, i + D, y): same += 1
    else: bad += 1; out.append((hex(A[1] + 4 * i), hex(x), hex(y)))
print('same %d, literal-pool words that differ %d, code words that differ %d' % (same, lit, bad))
print(out[:20])
print('literal word deltas (ours - original):', dict(delta))
