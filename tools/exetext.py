#!/usr/bin/env python3
"""Compare the compiled part of two small executables that link at different addresses.
Usage: exetext.py ORIG OURS FIRST   (FIRST: address of the first function in ORIG, hex)
Both are read from FIRST (ours: the first _GLOBAL__I symbol) to the crt/libc code at the end.
Words may differ only where both sides refer to the same thing: branches and addresses are
compared as import names, .rodata offsets, distances in .text, or distances in .data/.bss."""
import struct, sys
from gen_target import Elf


class Exe:
    def __init__(s, path):
        s.e = e = Elf(path)
        s.sec = {x['name']: (x['addr'], x['size'], x['offset']) for x in e.sections if x['addr']}
        s.word = lambda a: struct.unpack('<I', e.read(a, 4))[0]
        n = next(x for x in e.sections if x['name'] == '.rel.plt')
        got, copy = {}, {}
        ds = next(x for x in e.sections if x['name'] == '.dynsym')
        st = next(x for x in e.sections if x['name'] == '.dynstr')
        def dyn(i):
            o = struct.unpack_from('<I', e.data, ds['offset'] + 16 * i)[0] + st['offset']
            return e.data[o:e.data.index(b'\0', o)].decode()
        for r in ('.rel.plt', '.rel.dyn'):
            a, z, o = s.sec[r]
            for i in range(o, o + z, 8):
                w, inf = struct.unpack_from('<II', e.data, i)
                (got if r == '.rel.plt' else copy)[w] = dyn(inf >> 8)
        imm = lambda w: (w & 255) if not w >> 8 & 15 else ((w & 255) << (32 - 2 * (w >> 8 & 15))) & 0xffffffff
        s.names = dict(copy)
        a, z, _ = s.sec['.plt']
        for p in range(a, a + z - 8, 4):
            w = [s.word(p + 4 * i) for i in range(3)]
            if w[0] >> 12 == 0xe28fc and w[1] >> 12 == 0xe28cc and w[2] >> 12 == 0xe5bcf:
                s.names[p] = got[p + 8 + imm(w[0]) + imm(w[1]) + (w[2] & 0xfff)]

    def ref(s, a, base):
        if a in s.names:
            return s.names[a]
        for n, (b, z, _) in s.sec.items():
            if b <= a < b + z:
                if n == '.rodata': return n, a - b
                if n == '.text': return n, a - base
                return n, a - b
        return a


T, O = Exe(sys.argv[1]), Exe(sys.argv[2])
t0 = int(sys.argv[3], 16)
syms = sorted((x['value'], x['size'], x['name']) for x in O.e.symtab() if x['type'] == 2 and x['size'])
o0 = next(v for v, z, n in syms if n.startswith('_GLOBAL__I'))
fs = [x for x in syms if x[0] >= o0 and not x[2].startswith(('__libc_csu', '__do_global', 'atexit', '_fini'))]
total = good = 0
# start of each function in ORIG: next to the one before, moved by the size difference of that one
at, d = {}, 0
for v, z, n in fs:
    d = max(sorted(range(d - 64, d + 68, 4), key=lambda k: abs(k - d)),
            key=lambda k: 99 * (T.word(t0 + v - o0 + k) == O.word(v)) + sum(T.word(t0 + v - o0 + k + i) == O.word(v + i) for i in range(0, min(z, 400), 4)))
    at[v] = t0 + v - o0 + d
start = {a: n for v, z, n in fs for a in [at[v]]}
ours = {v: n for v, z, n in fs}
shift = {}      # .data/.bss: one constant distance per section
for v, z, n in fs:
    bad, mw = [], {}
    base = at[v]
    for i in range(0, z, 4):
        x, y = T.word(base + i), O.word(v + i)
        ok = x == y
        k = x >> 20 & 0xff
        if x >> 20 == y >> 20 and k in (0x30, 0x34) and x >> 12 & 15 == y >> 12 & 15:
            r, f = x >> 12 & 15, lambda w: w >> 4 & 0xf000 | w & 0xfff
            if k == 0x30: mw[r] = f(x), f(y); continue
            p, q = mw[r][0] | f(x) << 16, mw[r][1] | f(y) << 16
        elif x >> 24 == y >> 24 and x >> 25 & 7 == 5:
            f = lambda w: ((w & 0xffffff) ^ 0x800000) - 0x800000
            p, q = base + i + 8 + 4 * f(x), v + i + 8 + 4 * f(y)
        elif ok: continue
        else: p, q = x, y
        a, b = start.get(p) or T.ref(p, base), ours.get(q) or O.ref(q, v)
        if a != b and isinstance(a, tuple) and isinstance(b, tuple) and a[0] == b[0] and a[0] in ('.data', '.bss'):
            b = (b[0], b[1] + shift.setdefault(a[0], a[1] - b[1]))
        if a != b: bad.append('%x: %s | %s' % (base + i, a, b))
    total += z; good += 0 if bad else z
    print('%-60s %6d %s' % (n, z, 'equal' if not bad else 'DIFFERS %d %s' % (len(bad), bad[:4])))
a, z, o = T.sec['.rodata']; b, y, p = O.sec['.rodata']
r = T.e.data[o:o + z] == O.e.data[p:p + y]
print('functions: %d of %d bytes equal; .rodata %s' % (good, total, 'equal' if r else 'differs'))
sys.exit(0 if good == total and r else 1)
