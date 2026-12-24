#!/usr/bin/env python3
"""Disassemble an address range of the original binary with names: functions from
funcinfo.json, PLT targets and the addresses of movw/movt pairs, literals and switch tables
(strings shown). Usage: disaddr.py <start-hex> [end-hex | +bytes]
A function name (substring of the demangled name) also works as <start>."""
import json, os, subprocess, sys
import capstone
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from funcscan import Target, explore
from gen_target import data_symbols, is_cstring
from project import BINARY
T = Target(os.path.join(os.path.dirname(HERE), BINARY))
fi = json.load(open(os.path.join(HERE, 'funcinfo.json')))
names = {int(a, 16): f.get('demangled', f['name']) for a, f in fi.items()}
sizes = {int(a, 16): f['size'] for a, f in fi.items()}
data = data_symbols(HERE)
_dm = {}


def dm(n):
    if n not in _dm:
        _dm[n] = subprocess.run(['c++filt', n], capture_output=True, text=True).stdout.strip() if n.startswith('_Z') else n
    return _dm[n]


def describe(v):
    c = T.img.copy_at(v)
    if c:
        return dm(c[0]) + ('+%#x' % c[1] if c[1] else '')
    if v in T.img.plt:
        return dm(T.img.plt[v])
    if v in names:
        return names[v]
    for lo, hi, n in data:
        if lo <= v < hi:
            return dm(n) + ('+%#x' % (v - lo) if v > lo else '')
    s = T.img.section(v)
    if s == '.rodata':
        ro = T.elf.by_name['.rodata']
        if is_cstring(T.elf.sec_bytes('.rodata'), v - ro['addr']):
            return '"%s"' % T.cstr(v)[:90].replace('\n', '\\n')
    return '%s:%x' % (s, v) if s else ''


def main():
    arg = sys.argv[1]
    try:
        lo = int(arg, 16)
    except ValueError:
        lo = next(a for a, n in sorted(names.items()) if arg in n)
    e = sys.argv[2] if len(sys.argv) > 2 else None
    hi = lo + sizes.get(lo, 0x80) if e is None else lo + int(e[1:], 0) if e.startswith('+') else int(e, 16)
    md = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_ARM)
    for a in sorted(names):
        if not (a < hi and a + sizes[a] > lo):
            continue
        print('\n%08x <%s>:' % (a, names[a]))
        r = explore(T, a, a + sizes[a], set(names))
        for x in range(max(a, lo), min(a + sizes[a], hi), 4):
            v = T.word(x)
            if x in r['jumps']:
                print('%08x: %08x  .word -> %x' % (x, v, v))
                continue
            if x in r['lits']:
                print('%08x: %08x  .word %s' % (x, v, describe(v)))
                continue
            i = next(md.disasm(T.elf.read(x, 4), x), None)
            note = ''
            if i and i.mnemonic.startswith('b') and i.op_str.startswith('#'):
                t = int(i.op_str[1:], 16)
                note = '  ; ' + (dm(T.img.plt[t]) if t in T.img.plt else names.get(t, ''))
            elif i and i.mnemonic.startswith('movt') and r['movs'].get(x) is not None:
                v2 = r['movs'][x]
                note = '  ; %x %s' % (v2, describe(v2))
            print('%08x: %08x  %s %s%s' % (x, v, i.mnemonic if i else '.word', i.op_str if i else '', note))


if __name__ == '__main__':
    main()
