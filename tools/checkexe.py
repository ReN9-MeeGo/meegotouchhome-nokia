#!/usr/bin/env python3
"""Compare two executables: NEEDED list (in order), RPATH, interpreter and the
defined dynamic symbols (name, type, binding).
Usage: checkexe.py <original> <rebuilt>    Exit code 1 on a difference."""
import re
import subprocess
import sys


def info(path):
    dyn = subprocess.run(['readelf', '-dW', path], capture_output=True, text=True).stdout
    needed = re.findall(r'\(NEEDED\)\s+Shared library: \[(.*?)\]', dyn)
    rpath = re.findall(r'\((?:RPATH|RUNPATH)\)\s+Library r(?:un)?path: \[(.*?)\]', dyn)
    syms = set()
    out = subprocess.run(['readelf', '--dyn-syms', '-W', path], capture_output=True, text=True).stdout
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 8 and p[0].endswith(':') and p[6] != 'UND' and p[4] in ('GLOBAL', 'WEAK'):
            syms.add((p[7], p[4], p[3]))
    hdr = subprocess.run(['readelf', '-lW', path], capture_output=True, text=True).stdout
    interp = re.findall(r'interpreter: (.*?)\]', hdr)
    return needed, rpath, syms, interp


a, b = sys.argv[1:3]
na, ra, sa, ia = info(a)
nb, rb, sb, ib = info(b)
ok = True
print('NEEDED  original: %s' % ' '.join(na))
print('NEEDED  rebuilt:  %s' % ' '.join(nb))
if na != nb:
    ok = False
    print('  NEEDED differs: only original %s, only rebuilt %s, order same: %s' % (
        sorted(set(na) - set(nb)), sorted(set(nb) - set(na)), [x for x in na if x in nb] == [x for x in nb if x in na]))
for label, x, y in (('RPATH', ra, rb), ('interpreter', ia, ib)):
    print('%-12s %s | %s%s' % (label, x, y, '' if x == y else '   DIFFERS'))
    ok &= x == y
print('defined dynamic symbols: original %d, rebuilt %d' % (len(sa), len(sb)))
for s in sorted(sa - sb):
    print('  only original: %s %s %s' % s)
    ok = False
for s in sorted(sb - sa):
    print('  only rebuilt:  %s %s %s' % s)
    ok = False
print('OK: same NEEDED, RPATH, interpreter and dynamic exports' if ok else 'DIFFERENCES')
sys.exit(0 if ok else 1)
