#!/usr/bin/env python3
"""Compare a function with registers, stack slots and branch targets blanked out: what is left are
instructions that one side has and the other has not. Usage: normdiff.py unit name [-v]"""
import collections, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
src = open(os.path.dirname(os.path.abspath(__file__)) + '/fdiff.py').read().split("unit, want =")[0]
exec(src)
def norm(l):
    l = re.sub(r'^[0-9a-f]{4}  ', '', l).strip()
    l = re.sub(r'\[(fp|sp|pc)[^\]]*\]!?', '[S]', l); l = re.sub(r'\b(fp|sp), #-?\d+', 'S', l)
    l = re.sub(r'\b(r\d+|sl|ip|lr|s\d+|d\d+|r9)\b', 'R', l)
    l = re.sub(r'^(bl\s).*', r'\1', l) if not l.startswith('R_') else re.sub(r'GOTOFF32.*', 'GOTOFF32', l)
    if l.startswith('.word'): return '.word'
    return re.sub(r'(\.\+[0-9a-f]+)', '.', re.sub(r'\bT\.\d+', 'T.', l))
u, f = sys.argv[1:3]
t, b = [collections.Counter(map(norm, func('build/%s/%s.o' % (s, u), f))) for s in ('target', 'base')]
x, y = t - b, b - t
print(f, sum(t.values()), 'lines, only target', sum(x.values()), 'only ours', sum(y.values()))
if '-v' in sys.argv:
    for k, v in x.items(): print('  T', v, k)
    for k, v in y.items(): print('  O', v, k)
