#!/usr/bin/env python3
"""Split the stripped original executable into per-TU relocatable objects that objdiff and
quickreport.py can compare against our gcc 4.4.1 builds.

The original is a non-PIC, prelinked ET_EXEC. The relocations gcc would have emitted are put
back in the same shape:

  bl / b to another function        -> R_ARM_CALL / R_ARM_JUMP24 against its symbol
  movw/movt pair with an address    -> R_ARM_MOVW_ABS_NC / R_ARM_MOVT_ABS
  literal pool word with an address -> R_ARM_ABS32
  switch table word                 -> R_ARM_ABS32 against .text
  call of an unnamed local function -> no relocation (gas resolves it too)

An address in .dynbss is named after its COPY reloc, one in the PLT after the import, a
vtable / typeinfo / staticMetaObject / function after our own name; the rest are labels in
.rodata.str1.4 / .rodata / .data / .bss.

Usage: gen_target.py <orig> <units.json> <outdir>
"""
import json
import os
import struct
import sys

R_ARM_ABS32 = 2
R_ARM_CALL = 28
R_ARM_JUMP24 = 29
R_ARM_MOVW_ABS_NC = 43
R_ARM_MOVT_ABS = 44


class Elf:
    def __init__(self, path):
        self.data = open(path, 'rb').read()
        d = self.data
        (self.shoff,) = struct.unpack_from('<I', d, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from('<HHH', d, 0x2e)
        self.sections = []
        for i in range(shnum):
            f = struct.unpack_from('<10I', d, self.shoff + i * shentsize)
            self.sections.append(dict(name_off=f[0], type=f[1], flags=f[2], addr=f[3],
                                      offset=f[4], size=f[5], link=f[6], info=f[7],
                                      align=f[8], entsize=f[9]))
        strtab = self.sections[shstrndx]
        for s in self.sections:
            s['name'] = self._cstr(strtab['offset'] + s['name_off'])
        self.by_name = {s['name']: s for s in self.sections}

    def _cstr(self, off):
        end = self.data.index(b'\0', off)
        return self.data[off:end].decode()

    def sec_bytes(self, name):
        s = self.by_name[name]
        return self.data[s['offset']:s['offset'] + s['size']]

    def read(self, addr, n):
        for s in self.sections:
            if s['addr'] and s['addr'] <= addr < s['addr'] + s['size'] and s['type'] != 8:
                o = s['offset'] + addr - s['addr']
                return self.data[o:o + n]
        return None

    def section_of(self, addr):
        for s in self.sections:
            if s['addr'] and s['addr'] <= addr < s['addr'] + s['size'] and s['flags'] & 2:
                return s
        return None

    def dynsyms(self):
        ds = self.by_name['.dynsym']
        strs = self.by_name['.dynstr']
        out = []
        for i in range(ds['size'] // 16):
            name, value, size, info, other, shndx = struct.unpack_from(
                '<IIIBBH', self.data, ds['offset'] + i * 16)
            out.append(dict(name=self._cstr(strs['offset'] + name), value=value, size=size,
                            bind=info >> 4, type=info & 15, shndx=shndx))
        return out

    def rels(self, name):
        return [r[:3] for r in self.relas(name)]

    def relas(self, name):
        # (offset, sym, type, addend); prelink rewrites .rel.dyn as RELA
        s = self.by_name[name]
        ent = 12 if s['type'] == 4 else 8
        out = []
        for i in range(s['size'] // ent):
            off, info = struct.unpack_from('<II', self.data, s['offset'] + i * ent)
            add = struct.unpack_from('<i', self.data, s['offset'] + i * ent + 8)[0] \
                if ent == 12 else None
            out.append((off, info >> 8, info & 0xff, add))
        return out

    def symtab(self):
        if '.symtab' not in self.by_name:
            return []
        ds = self.by_name['.symtab']
        strs = self.sections[ds['link']]
        out = []
        for i in range(ds['size'] // 16):
            name, value, size, info, other, shndx = struct.unpack_from(
                '<IIIBBH', self.data, ds['offset'] + i * 16)
            out.append(dict(name=self._cstr(strs['offset'] + name), value=value, size=size,
                            bind=info >> 4, type=info & 15, shndx=shndx))
        return out


def is_cstring(blob, off):
    end = blob.find(b'\0', off)
    if end < 0:
        return False
    s = blob[off:end]
    return all(32 <= c < 127 or c in (9, 10, 13) for c in s)


class ObjWriter:
    """Minimal ELF32 ARM relocatable writer."""

    def __init__(self):
        self.sections = []   # dicts: name,type,flags,data,size,align,entsize,link,info
        self.syms = []       # dicts: name,value,size,bind,type,shndx
        self.rels = []       # (sym_index_key, offset, type)

    def add_section(self, name, data, type_=1, flags=0, align=4, size=None, entsize=0):
        self.sections.append(dict(name=name, type=type_, flags=flags, data=data,
                                  size=len(data) if size is None else size, align=align,
                                  entsize=entsize, link=0, info=0))
        return len(self.sections)  # index (null section is 0)

    def write(self, path, text_index, rels, attributes):
        # symbol ordering: null, locals, globals
        locs = [s for s in self.syms if s['bind'] == 0]
        globs = [s for s in self.syms if s['bind'] != 0]
        ordered = [dict(name='', value=0, size=0, bind=0, type=0, shndx=0)] + locs + globs
        index = {id(s): i for i, s in enumerate(ordered)}
        secs = list(self.sections)
        attr_idx = len(secs) + 1
        secs.append(dict(name='.ARM.attributes', type=0x70000003, flags=0, data=attributes,
                         size=len(attributes), align=1, entsize=0, link=0, info=0))
        relbuf = b''.join(struct.pack('<II', off, (index[id(sym)] << 8) | typ)
                          for sym, off, typ in sorted(rels, key=lambda r: r[1]))
        strtab = b'\0'
        name_off = {}
        for s in ordered[1:]:
            if s['name'] not in name_off:
                name_off[s['name']] = len(strtab)
                strtab += s['name'].encode() + b'\0'
        symbuf = b''
        for s in ordered:
            symbuf += struct.pack('<IIIBBH', name_off.get(s['name'], 0) if s['name'] else 0,
                                  s['value'], s['size'], (s['bind'] << 4) | s['type'], 0,
                                  s['shndx'])
        symtab_idx = len(secs) + 2
        secs.append(dict(name='.rel.text', type=9, flags=0, data=relbuf, size=len(relbuf),
                         align=4, entsize=8, link=symtab_idx, info=text_index))
        secs.append(dict(name='.symtab', type=2, flags=0, data=symbuf, size=len(symbuf),
                         align=4, entsize=16, link=symtab_idx + 1, info=len(locs) + 1))
        secs.append(dict(name='.strtab', type=3, flags=0, data=strtab, size=len(strtab),
                         align=1, entsize=0, link=0, info=0))
        shstr = b'\0'
        for s in secs:
            s['name_off'] = len(shstr)
            shstr += s['name'].encode() + b'\0'
        secs.append(dict(name='.shstrtab', type=3, flags=0, data=shstr, size=len(shstr),
                         align=1, entsize=0, link=0, info=0, name_off=0))
        secs[-1]['name_off'] = len(shstr)
        shstr += b'.shstrtab\0'
        secs[-1]['data'] = shstr
        secs[-1]['size'] = len(shstr)

        out = bytearray(52)
        for s in secs:
            while len(out) % max(s['align'], 1):
                out.append(0)
            s['offset'] = len(out)
            if s['type'] != 8:
                out += s['data']
        while len(out) % 4:
            out.append(0)
        shoff = len(out)
        out += b'\0' * 40
        for s in secs:
            out += struct.pack('<10I', s['name_off'], s['type'], s['flags'], 0, s['offset'],
                               s['size'], s['link'], s['info'], s['align'], s['entsize'])
        hdr = b'\x7fELF\x01\x01\x01\x00' + b'\0' * 8
        hdr += struct.pack('<HHIIIIIHHHHHH', 1, 40, 1, 0, 0, shoff, 0x05000000, 52, 0, 0,
                           40, len(secs) + 1, len(secs))
        out[:52] = hdr
        open(path, 'wb').write(out)


def data_symbols(here):
    """[(start, end, symbol)] of the named data in .rodata, .data and .bss."""
    out = []
    for cls, c in json.load(open(os.path.join(here, 'classinfo.json'))).items():
        mg = c.get('mangled')
        cid = cls.replace('::', '__')
        if mg and c.get('vtables'):
            v = [(int(g['addr'], 16), int(g['addr'], 16) + 8 + 4 * g['nslots']) for g in c['vtables']]
            out.append((min(x[0] for x in v), max(x[1] for x in v), '_ZTV' + mg))
        if mg and 'typeinfo' in c:
            a = int(c['typeinfo'], 16)
            out.append((a, a + 8, '_ZTI' + mg))
        if 'staticMetaObject' in c:
            a = int(c['staticMetaObject'], 16)
            out.append((a, a + 16, '_ZN%s16staticMetaObjectE' % ''.join(
                '%d%s' % (len(x), x) for x in cls.split('::'))))
        if 'moc' in c:
            for k, n in (('stringdata', 'qt_meta_stringdata_'), ('data', 'qt_meta_data_')):
                a = int(c['moc'][k], 16)
                out.append((a, a + 4, n + cid))
    p = os.path.join(here, 'data_names.json')   # hand-named: hex address -> symbol
    if os.path.exists(p):
        for a, n in json.load(open(p)).items():
            out.append((int(a, 16), int(a, 16) + 4, n))
    return out


def main():
    from funcscan import Target, explore, A
    so_path, units_path, outdir = sys.argv[1:4]
    here = os.path.dirname(os.path.abspath(__file__))
    units = json.load(open(units_path))
    T = Target(so_path)
    elf = T.elf
    funcs = {}
    for a, f in json.load(open(os.path.join(here, 'funcinfo.json'))).items():
        funcs[int(a, 16)] = dict(name=f['name'], value=int(a, 16), size=f['size'],
                                 bind=1 if f.get('exported') else 0)
    p = os.path.join(here, 'static_names.json')
    if os.path.exists(p):
        for a, n in json.load(open(p)).items():
            if int(a, 16) in funcs:
                funcs[int(a, 16)]['name'] = n
    starts = sorted(funcs)
    known = set(starts)
    named = {}
    for lo, hi, n in data_symbols(here):
        for x in range(lo, hi):
            named[x] = (n, x - lo)
    rodata = elf.sec_bytes('.rodata')
    ro = elf.by_name['.rodata']
    attributes = elf.sec_bytes('.ARM.attributes')
    os.makedirs(outdir, exist_ok=True)

    for uname, u in units.items():
        lo, hi = u['start'], u['end']
        ufuncs = [funcs[a] for a in starts if lo <= a < hi]
        w = ObjWriter()
        code = bytearray(elf.read(lo, hi - lo))
        text_idx = w.add_section('.text', b'', flags=6, align=8)
        data_secs, sym_cache, defined = {}, {}, {}
        rels = []
        stats = dict(call=0, imp=0, named=0, func=0, data=0, table=0, unknown=0)

        def sec_index(name):
            if name not in data_secs:
                if name == '.rodata.str1.4':
                    data_secs[name] = w.add_section(name, rodata, flags=0x32, align=4, entsize=1)
                elif name == '.rodata':
                    data_secs[name] = w.add_section(name, rodata, flags=2, align=4)
                elif name == '.bss':
                    data_secs[name] = w.add_section(name, b'', type_=8, flags=3,
                                                    size=elf.by_name['.bss']['size'], align=4)
                else:
                    data_secs[name] = w.add_section(name, elf.sec_bytes(name), flags=3, align=4)
            return data_secs[name]

        def undef(name):
            if name in defined:
                return defined[name]
            if name not in sym_cache:
                s = dict(name=name, value=0, size=0, bind=1, type=0, shndx=0)
                w.syms.append(s)
                sym_cache[name] = s
            return sym_cache[name]

        def resolve(v):
            """(symbol, addend) for address v, or None."""
            c = T.img.copy_at(v)
            if c:
                stats['imp'] += 1
                return undef(c[0]), c[1]
            if v in T.img.plt:
                stats['imp'] += 1
                return undef(T.img.plt[v]), 0
            if T.in_text(v):
                if v not in funcs:
                    return None
                stats['func'] += 1
                return undef(funcs[v]['name']), 0
            if v in named:
                stats['named'] += 1
                return undef(named[v][0]), named[v][1]
            sec = T.img.section(v)
            if sec is None:
                return None
            stats['data'] += 1
            if ('L', v) not in sym_cache:
                nm = 'DAT_%05x' % v
                if sec == '.rodata':
                    if is_cstring(rodata, v - ro['addr']):
                        sec, nm = '.rodata.str1.4', '.LC_%05x' % v
                    else:
                        nm = '.LANCHOR_%05x' % v
                base = ro['addr'] if nm[0] == '.' else elf.by_name[sec]['addr']
                s = dict(name=nm, value=v - base, size=0, bind=0, type=0, shndx=sec_index(sec))
                w.syms.append(s)
                sym_cache['L', v] = s
            return sym_cache['L', v], 0

        for f in ufuncs:
            fs = dict(name=f['name'], value=f['value'] - lo, size=f['size'], bind=f['bind'],
                      type=2, shndx=text_idx)
            w.syms.append(fs)
            defined[f['name']] = fs
        text_sym = dict(name='', value=0, size=0, bind=0, type=3, shndx=text_idx)
        w.syms.append(text_sym)

        for f in ufuncs:
            fa, fe = f['value'], f['value'] + f['size']
            r = explore(T, fa, fe, known)
            for loc, v in r['ptrs'].items():
                if loc in r['lits']:
                    s = resolve(v)
                    if s is None:
                        stats['unknown'] += 1
                        print('  ? %s literal at %x: %x' % (f['name'], loc, v))
                        continue
                    struct.pack_into('<I', code, loc - lo, s[1])
                    rels.append((s[0], loc - lo, R_ARM_ABS32))
            addr_vals = {v for loc, v in r['ptrs'].items() if loc not in r['lits']}
            for loc, v in r['movs'].items():
                if v is None:
                    print('  ? %s movt without movw at %x' % (f['name'], loc))
                    stats['unknown'] += 1
                if v is None or v not in addr_vals:
                    continue
                s = resolve(v)
                if s is None:
                    stats['unknown'] += 1
                    print('  ? %s address at %x: %x' % (f['name'], loc, v))
                    continue
                word, = struct.unpack_from('<I', code, loc - lo)
                add = (s[1] & 0xf000) << 4 | s[1] & 0xfff
                struct.pack_into('<I', code, loc - lo, word & 0xfff0f000 | add)
                rels.append((s[0], loc - lo,
                             R_ARM_MOVT_ABS if T.ins[loc].mn.startswith('movt') else R_ARM_MOVW_ABS_NC))
            for loc, v in r['jumps'].items():
                struct.pack_into('<I', code, loc - lo, v - lo)
                rels.append((text_sym, loc - lo, R_ARM_ABS32))
                stats['table'] += 1
            for a in range(fa, fe, 4):
                i = T.ins.get(a)
                if a in r['lits'] or i is None or i.id not in (A.ARM_INS_B, A.ARM_INS_BL) \
                        or i.ops[0][0] != 'i':
                    continue
                t = i.ops[0][1]
                nm = T.plt_name.get(t)
                if nm is None:
                    if t not in funcs or fa <= t < fe:
                        continue
                    nm = funcs[t]['name']
                    if lo <= t < hi and nm.startswith(('FUN_', '_GLOBAL__')):
                        continue
                word, = struct.unpack_from('<I', code, a - lo)
                struct.pack_into('<I', code, a - lo, word & 0xff000000 | 0xfffffe)
                rels.append((undef(nm), a - lo,
                             R_ARM_CALL if i.id == A.ARM_INS_BL and i.mn == 'bl' else R_ARM_JUMP24))
                stats['call'] += 1
            state = None
            for a in range(fa, fe, 4):
                st = '$d' if a in r['lits'] else '$a'
                if st != state:
                    w.syms.append(dict(name=st, value=a - lo, size=0, bind=0, type=0, shndx=text_idx))
                    state = st

        w.sections[text_idx - 1]['data'] = bytes(code)
        w.sections[text_idx - 1]['size'] = len(code)
        w.write(os.path.join(outdir, uname + '.o'), text_idx, rels, attributes)
        print('%-32s %3d funcs  %s' % (uname, len(ufuncs), stats))
    json.dump({'%05x' % a: funcs[a]['name'] for a in starts},
              open(os.path.join(outdir, 'functions.json'), 'w'), indent=1)


if __name__ == '__main__':
    main()
