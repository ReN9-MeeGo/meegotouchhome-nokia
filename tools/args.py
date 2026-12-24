#!/usr/bin/env python3
"""calls of a target function in address order with the constants last put in r1-r3/s0-s3 (linear, not flow aware)
usage: args.py unit func-prefix|hexaddr [-b]   (-b: also branches)"""
import re, subprocess, sys
u, f = sys.argv[1:3]
br = '-b' in sys.argv
o = subprocess.run(['python3', 'tools/asm.py', u, f], capture_output=True, text=True).stdout
R = {}; prev = ''; skip = 0
def vf(n):
    n = int(n); s = -1 if n & 128 else 1
    e = (n >> 4) & 7; e = (e & 3) - 4 + 1 if e & 4 else (e & 3) + 1
    return s * (16 + (n & 15)) / 16 * 2.0 ** e
for l in o.split('\n'):
    m = re.match(r'([0-9a-f]+) (\S+)\s*(.*)', l)
    if not m:
        print(l); continue
    a, op, x = m.groups()
    x = re.sub(r'\s*;.*', '', x)
    p = x.split(', ', 1)
    d = p[0]; v = p[1] if len(p) > 1 else ''
    if br and re.match(r'(b|b[a-z]{2}|cmp|tst|cmn)$', op) and 'teq' not in op: print(' ', a, op, x)
    if op in ('bl', 'blx') or (op == 'b' and '(' in x) or (op.startswith('b') and x.startswith('->-')):
        if 'QString::free' in x or '~QString' in x: R = {k: z for k, z in R.items() if k > 'r3'}; continue
        t = [f'{k}={R[k]}' for k in ('r0', 'r1', 'r2', 'r3', 's0', 's1', 's2', 's3') if k in R]
        st = [f'{k}={z}' for k, z in R.items() if k.startswith('[')]
        print(a, re.sub(r'\(.*', '', x) if len(x) > 60 else x, '|', ' '.join(t + st))
        R = {k: z for k, z in R.items() if k[0] == 'r' and k[1:].isdigit() and int(k[1:]) > 3 or k in ('sl',) or k[0] == 's' and k[1:].isdigit() and int(k[1:]) > 15}
        continue
    if op == 'mov' and v.startswith('#'): R[d] = v[1:]
    elif op == 'mvn' and v == '#0': R[d] = '-1'
    elif op == 'movw': R[d] = v[1:]
    elif op == 'ldr' and v.startswith('='): R[d] = v[1:]
    elif op == 'mov' and v in R: R[d] = R[v]
    elif op == 'add' and re.search(r', (\w+)$', x) and p[1].split(', ')[-1] in R and '"' in str(R[p[1].split(', ')[-1]]): R[d] = R[p[1].split(', ')[-1]]
    elif op == 'vldr' and v.startswith('='): R[d] = v[1:]
    elif op.startswith('vmov.f32') and v.startswith('#'): R[d] = vf(v[1:])
    elif op.startswith('vmov') and v in R: R[d] = R[v]
    elif op == 'ldr' and re.match(r'\[r\d+, #\d+\]$|\[sl, #\d+\]$', v): R[d] = '@' + hex(int(v[1:-1].split('#')[1]))[2:]
    elif op == 'str' and d in R and ('[sp' in v or ']!' in v): R['[' + v.strip('[]!') + ']'] = R[d]
    elif d in R and op not in ('cmp', 'str', 'strb', 'tst', 'teq', 'cmn'): del R[d]
