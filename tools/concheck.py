#!/usr/bin/env python3
"""String arguments of every connect/disconnect/invokeMethod call, target against ours, as text and
in call order. Follows the literals through ldr/add/mov to r1 and r3 of each call; also compares the
ordered literals of functions with equal code. usage: concheck.py [-v] [unit...]"""
import json, os, re, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
argv, sys.argv = sys.argv[1:], ['x', 'no-such-unit']
_o = sys.stdout; sys.stdout = open(os.devnull, 'w')
import litcheck as S
sys.stdout = _o
V = '-v' in argv
CALLS = {'_ZN7QObject7connectEPKS_PKcS1_S3_N2Qt14ConnectionTypeE': (1, 3), '_ZNK7QObject7connectEPKS_PKcS2_N2Qt14ConnectionTypeE': (2, 3),
         '_ZN7QObject10disconnectEPKS_PKcS1_S3_': (1, 3)}
def calls(o, lc):
    F, cur = {}, None
    for l in subprocess.run([S.TC + 'objdump', '-dr', o], capture_output=True, text=True).stdout.split('\n'):
        m = re.match(r'^[0-9a-f]+ <(.*)>:$', l)
        if m: cur = F.setdefault(m.group(1), []); continue
        if cur is None: continue
        m = re.match(r'\s*([0-9a-f]+):\s+(R_ARM_\S+)\s+(\S+)', l)
        if m: cur.append(('r', int(m.group(1), 16), m.group(2), m.group(3))); continue
        m = re.match(r'\s*([0-9a-f]+):\s+[0-9a-f]{8}\s+(\S+)\s*(.*)', l)
        if m: cur.append(('i', int(m.group(1), 16), m.group(2), m.group(3)))
    out = {}
    for n, L in F.items():
        rel = {a: (t, s) for k, a, t, s in L if k == 'r'}
        reg, st, seq, at, dead = {}, {}, [], {}, False
        for k, a, op, args in L:
            if k != 'i': continue
            if dead: reg, dead = at.get(a, {}), False   # after a jump: the state of the first branch to here
            j = re.match(r'([0-9a-f]+) <', args) if op.startswith('b') and not op.startswith('bl') or op == 'ble' else None
            if j: at.setdefault(int(j.group(1), 16), dict(reg))
            if op == 'b' or op == 'pop' or op == 'bx': dead = True
            r = rel.get(a)
            if r and op in ('bl', 'b', 'blne', 'bleq'):
                s = r[1]
                w = CALLS.get(s) or ((1,) if 'QMetaObject12invokeMethod' in s else None)
                if w: seq.append((s, tuple(reg.get('r%d' % x) for x in w)))
                for x in ('r0', 'r1', 'r2', 'r3', 'ip', 'lr'): reg.pop(x, None)
                continue
            m = re.match(r'(\w+), \[pc, #\d+\]\s*;\s*\(?([0-9a-f]+)', args)
            if op == 'ldr' and m:
                q = rel.get(int(m.group(2), 16)); reg[m.group(1)] = lc(q[1]) if q else None; continue
            m = re.match(r'(\w+), \[(fp|sp), #(-?\d+)\]$', args)
            if m and op == 'str': st[m.group(2, 3)] = reg.get(m.group(1)); continue
            if m and op == 'ldr': reg[m.group(1)] = st.get(m.group(2, 3)); continue
            m = re.match(r'(\w+), (\w+)(?:, (\w+))?$', args)
            if op in ('add', 'mov') and m:
                reg[m.group(1)] = reg.get(m.group(2)) or reg.get(m.group(3)); continue
            m = re.match(r'(\w+),', args)
            if m and not op.startswith(('str', 'cmp', 'tst', 'teq', 'push', 'cmn')): reg.pop(m.group(1), None)
        out[n] = (seq, [lc(L2[3]) for L2 in L if L2[0] == 'r' and lc(L2[3]) is not None], [x[2] for x in L if x[0] == 'i'])
    return out
def tl(s):
    m = re.match(r'\.LC_([0-9a-f]+)', s)
    return cut(S.tstr(int(m.group(1), 16))) if m else None
# the sysroot prefix of the Qt headers in assert texts is ours
def cut(s): return s and re.sub(rb'^/\S*(?=/usr/include/)', b'', s)
U = [a for a in argv if a != '-v'] or [u for u in json.load(open(H + '/units.json')) if os.path.exists(R + '/src/%s.cpp' % u)]
bad = tot = unk = 0
D = lambda x: '?' if x is None else x.decode('latin1')
for u in U:
    b = R + '/build/base/%s.o' % u
    if not os.path.exists(b): print(u, 'not built'); bad += 1; continue
    L = S.lcs(b); T, B = calls(R + '/build/target/%s.o' % u, tl), calls(b, lambda x: cut(L.get(x)))
    for n, (seq, lits, ops) in T.items():
        if n not in B:
            if seq: print('%s %s: %d calls, not in ours' % (u, n, len(seq))); bad += 1
            continue
        o = B[n]; tot += len(seq); unk += sum(None in w for s, w in seq if 'disconnect' not in s)
        for s, w in seq:
            if None in w and 'disconnect' not in s: print('untraced', u, n, [D(i) for i in w])
        if seq != o[0]:
            bad += 1; print(u, n)
            for k in range(max(len(seq), len(o[0]))):
                x = seq[k] if k < len(seq) else None; y = o[0][k] if k < len(o[0]) else None
                if x != y: print('   target', x and [D(i) for i in x[1]], '\n   ours  ', y and [D(i) for i in y[1]])
        if ops == o[2] and lits != o[1]: bad += 1; print(u, n, 'equal code, literals', [(D(p), D(q)) for p, q in zip(lits, o[1]) if p != q])
print('%d call sites compared, %d with an untraced string, %d problems' % (tot, unk, bad))
