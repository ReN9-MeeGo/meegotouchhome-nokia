#!/usr/bin/env python3
"""Decode moc metadata (Qt 4.7, revision 5) for every QObject class in the original .so.
Usage: metadump.py <orig.so> [ClassName]"""
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_target import Elf
from exe import Image

ACCESS = {0: 'private', 1: 'protected', 2: 'public'}
MTYPE = {0x00: 'method', 0x04: 'signal', 0x08: 'slot', 0x0c: 'constructor'}
PFLAGS = [(0x1, 'READ'), (0x2, 'WRITE'), (0x4, 'RESETTABLE'), (0x8, 'EnumOrFlag'),
          (0x100, 'StdCppSet'), (0x400, 'Constant'), (0x800, 'Final'), (0x1000, 'DESIGNABLE'),
          (0x4000, 'SCRIPTABLE'), (0x10000, 'STORED'), (0x100000, 'USER'), (0x200000, 'NOTIFY')]

elf = Elf(sys.argv[1])
want = sys.argv[2] if len(sys.argv) > 2 else None
img = Image(elf)
rel = img.data_pointers()
dsyms = img.dsyms

def word(a):
    return struct.unpack('<I', elf.read(a, 4))[0]

def cstr(a):
    return elf.read(a, 400).split(b'\0')[0].decode()

import json
mos = {}
for s in dsyms:       # exported staticMetaObjects (a library)
    if s['name'].endswith('16staticMetaObjectE') and s['shndx'] and not img.copy_at(s['value']):
        cls = s['name'][3:]
        n = ''
        while cls[0].isdigit():
            n += cls[0]; cls = cls[1:]
        mos[s['value']] = cls[:int(n)]
ci = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'classinfo.json')
if os.path.exists(ci):  # hidden ones found by funcscan.py (an executable)
    for c, d in json.load(open(ci)).items():
        if 'staticMetaObject' in d:
            mos[int(d['staticMetaObject'], 16)] = c
for a, cls in sorted(mos.items()):
    if want and cls != want:
        continue
    sup = rel.get(a, (None,))[0] or mos.get(word(a)) or ('local@%x' % word(a))
    strs, data = word(a + 4), word(a + 8)
    d = lambda i: word(data + 4 * i)
    print('class %s : %s   (staticMetaObject @%x, revision %d, flags %d, signals %d)' % (
        cls, sup.replace('_ZN', '').replace('16staticMetaObjectE', ''), a, d(0),
        d(12) if d(0) >= 4 else 0, d(13) if d(0) >= 4 else 0))
    ncinfo, icinfo = d(2), d(3)
    for k in range(ncinfo):
        print('  Q_CLASSINFO("%s", "%s")' % (cstr(strs + d(icinfo + 2 * k)), cstr(strs + d(icinfo + 2 * k + 1))))
    nm, im = d(4), d(5)
    for k in range(nm):
        sig, par, typ, tag, fl = (d(im + 5 * k + j) for j in range(5))
        print('  %-9s %-9s %s %s  [params "%s"%s%s]' % (
            ACCESS[fl & 3], MTYPE[fl & 0x0c], cstr(strs + typ) or 'void', cstr(strs + sig),
            cstr(strs + par), (' tag "%s"' % cstr(strs + tag)) if cstr(strs + tag) else '',
            ' flags=%#x' % fl if fl & ~0x0f else ''))
    np_, ip = d(6), d(7)
    for k in range(np_):
        name, typ, fl = d(ip + 3 * k), d(ip + 3 * k + 1), d(ip + 3 * k + 2)
        tname = cstr(strs + typ) if (fl >> 24) == 0xff or True else ''
        print('  Q_PROPERTY(%s %s) flags=%#x %s typeid=%#x' % (
            cstr(strs + typ) if typ < 0x1000 else 'type#%d' % (fl >> 24), cstr(strs + name), fl,
            ' '.join(n for b, n in PFLAGS if fl & b), fl >> 24))
    ne, ie = d(8), d(9)
    for k in range(ne):
        name, fl, cnt, idx = (d(ie + 4 * k + j) for j in range(4))
        keys = ', '.join(cstr(strs + d(idx + 2 * j)) + '=' + str(d(idx + 2 * j + 1)) for j in range(cnt))
        print('  Q_ENUMS %s { %s }' % (cstr(strs + name), keys))
    print()
