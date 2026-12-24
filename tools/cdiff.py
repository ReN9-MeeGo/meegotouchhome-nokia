#!/usr/bin/env python3
"""Structural diff of a function: cdis listings of the original and ours, with registers,
stack slots and labels made anonymous. No output lines = only allocation differs.
Usage: cdiff.py [-n CONTEXT] <unit> [name ...]   (no names: every function that differs)"""
import difflib, json, os, re, subprocess, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, R + '/tools')
def cd(unit, ours):
    out = subprocess.run([sys.executable, R + '/tools/cdis.py'] + (['-b'] if ours else []) + [unit], capture_output=True, text=True).stdout
    F, cur = {}, None
    for l in out.splitlines():
        m = re.match(r'=== \S* (.*)  \(\d+ bytes\)$', l)
        if m: cur = F.setdefault(m.group(1).strip(), []); continue
        if cur is not None: cur.append(l)
    return F
def norm(L):
    r = []
    for l in L:
        l = re.sub(r'\bL[0-9a-f]+\b', 'L', l); l = re.sub(r'\bl-?\d+', 'l', l)
        l = re.sub(r'\b(r[4-9]|sl)\b', 'R', l); l = re.sub(r'\b(r[0-3]|ip|lr)\b\??', 'r', l)
        l = re.sub(r'\bv\d+\b', 'v', l); l = re.sub(r'"([^"]*)"', r'"\1"', l)
        l = re.sub(r'\$(DAT_\w+|<data>|\.LANCHOR\w*|\.bss|\.data\S*)(\+0x[0-9a-f]+)?', '$data', l)
        r.append(l)
    return r
av = sys.argv[1:]; n = 1
if av and av[0] == '-n': n = int(av[1]); av = av[2:]
T, O = cd(av[0], 0), cd(av[0], 1)
for f in T:
    if av[1:] and not any(w in f for w in av[1:]): continue
    if f not in O:
        if not av[1:]: print('=== %s: MISSING' % f)
        continue
    a, b = norm(T[f]), norm(O[f])
    if a == b:
        if av[1:]: print('=== %s: same structure' % f)
        continue
    print('=== %s' % f)
    for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if op == 'equal': continue
        for k in range(max(0, i1 - n), i1): print('        ' + T[f][k].strip()[:170])
        for k in range(i1, i2): print('   T    ' + T[f][k].strip()[:170])
        for k in range(j1, j2): print('   O    ' + O[f][k].strip()[:170])
        print('        --')
