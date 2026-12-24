#!/usr/bin/env python3
"""String literals per function, original against ours, as text and in code order. Covers the
functions quickreport.py counts as matching: it does not look at string contents, so a wrong
SIGNAL/SLOT/invokeMethod text hides there. Usage: strcheck.py [-v] [unit ...]
exit code 1 when a multiset differs; "order" lines have the same strings in another order."""
import collections, glob, json, os, re, struct, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, R + '/tools')
import cdis
from gen_target import Elf
E = Elf(R + '/target/call-ui')


class Sections:
    """relocated addresses of our object: symbol or section name + addend -> bytes"""
    def __init__(self, path):
        d = self.d = open(path, 'rb').read()
        off, = struct.unpack_from('<I', d, 0x20)
        n, x = struct.unpack_from('<HH', d, 0x30)
        self.sh = [struct.unpack_from('<10I', d, off + 40 * i) for i in range(n)]
        nm = lambda o: d[o:d.index(b'\0', o)].decode('latin1')
        self.names = [nm(self.sh[x][4] + s[0]) for s in self.sh]
        self.sym = {}
        for s in self.sh:
            if s[1] != 2: continue
            for k in range(s[5] // 16):
                a, v, z, i, o, h = struct.unpack_from('<IIIBBH', d, s[4] + 16 * k)
                t = nm(self.sh[s[6]][4] + a)
                if t and 0 < h < n: self.sym.setdefault(t, (h, v))

        # moc string tables: moccheck.py compares those
        self.meta = {v for k, v in self.sym.items() if 'qt_meta_stringdata' in k or k.startswith('_ZTS')}

    def text(self, name, add):
        if name in self.sym: h, v = self.sym[name]
        elif name in self.names: h, v = self.names.index(name), 0
        else: return None
        if not self.names[h].startswith('.rodata'): return None
        if (h, v + add) in self.meta: return None
        o = self.sh[h][4] + v + add
        return self.d[o:self.d.index(b'\0', o)]


def printable(b):
    return b is not None and len(b) > 0 and all(c in (9, 10) or 32 <= c < 127 or c >= 128 for c in b)


def strings(path, ours):
    S = Sections(path) if ours else None
    F = collections.OrderedDict()
    for name, start, ins in cdis.load(path):
        pool = {i.a: i for i in ins}
        out = []
        for i in ins:
            m = re.search(r'\[pc.*;\s*([0-9a-f]+)', i.ops)
            p = m and pool.get(int(m.group(1), 16))
            if not p or not p.rel or p.rel[0] != 'R_ARM_GOTOFF32': continue
            m = re.match(r'(.*?)(?:\+0x([0-9a-f]+))?$', p.rel[1])
            sym, add = m.group(1), int(m.group(2) or '0', 16)
            if ours: b = S.text(sym, add or p.w)
            else:
                m = re.match(r'\.LC_([0-9a-f]+)$', sym)
                b = (E.read(int(m.group(1), 16) + add, 4000) or b'').split(b'\0')[0] if m else None
            # the sysroot prefix of the Qt headers is ours only
            if printable(b): out.append(re.sub(r'^/.*(/usr/include/)', r'\1', b.decode('utf8', 'replace')))
        F.setdefault(name, []).append(out)
    return F


if __name__ == '__main__':
    av = [a for a in sys.argv[1:] if a != '-v']
    units = av or [u for u in json.load(open(R + '/tools/units.json')) if os.path.exists(R + '/build/base/%s.o' % u)]
    bad = nf = ns = nq = 0
    for u in units:
        T, O = strings(R + '/build/target/%s.o' % u, 0), strings(R + '/build/base/%s.o' % u, 1)
        for f, ls in T.items():
            for k, a in enumerate(ls):
                if f not in O or k >= len(O[f]):
                    if a: print('%s: %s: no function of this name in ours, %d strings' % (u, f, len(a)))
                    continue
                b = O[f][k]
                nf += 1; ns += len(a); nq += sum(s[:1] in '12' and '(' in s for s in a)
                if a == b: continue
                ca, cb = collections.Counter(a), collections.Counter(b)
                if ca == cb:
                    if '-v' in sys.argv: print('%s: %s: order' % (u, f))
                    continue
                bad += 1
                print('%s: %s' % (u, f))
                for s in (ca - cb).elements(): print('    - %r' % s)
                for s in (cb - ca).elements(): print('    + %r' % s)
    print('%d functions, %d strings (%d SIGNAL/SLOT) compared, %d functions differ' % (nf, ns, nq, bad))
    sys.exit(bad > 0)
