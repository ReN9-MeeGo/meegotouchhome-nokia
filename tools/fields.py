#!/usr/bin/env python3
"""Member layout hints: every access to this+off in the methods of a class, with the
callee an address or a loaded member is passed to and what gets stored there.

Seeds are the functions with a certain class (vtable, moc, signals, constructors from
build/ctors.json, tools/manual_names.json); a function that gets `this` unchanged in r0
from a method of X is taken as a method of X too (listed in build/fieldmethods.json).
Usage: fields.py [Class...]      writes build/fields.json"""
import collections, json, os, re, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
sys.path.insert(0, H)
import capstone
from capstone import arm as A
from gen_target import Elf, PLT_HEADER, PLT_ENTRY
from project import BINARY
elf = Elf(os.path.join(R, BINARY)); got = elf.by_name['.got']['addr']
FI = json.load(open(H + '/funcinfo.json')); CI = json.load(open(H + '/classinfo.json'))
F = {int(a, 16): f for a, f in FI.items()}
ds = elf.dynsyms(); plt = elf.by_name['.plt']['addr']
raw = [ds[s]['name'] for _, s, _ in elf.rels('.rel.plt')]
dm = subprocess.run(['c++filt'], input='\n'.join(raw), capture_output=True, text=True).stdout.split('\n')
PLT = {plt + PLT_HEADER + k * PLT_ENTRY: n for k, n in enumerate(dm[:len(raw)])}
md = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_ARM); md.detail = True
STRONG = {'vtable', 'moc-slot', 'moc-signal', 'signal', 'moc-method', 'vtable-dtor', 'manual', 'export'}
CLOB = (A.ARM_REG_R0, A.ARM_REG_R1, A.ARM_REG_R2, A.ARM_REG_R3, A.ARM_REG_R12, A.ARM_REG_LR)
ARGS = CLOB[:4]
FP, SP, PC = A.ARM_REG_R11, A.ARM_REG_SP, A.ARM_REG_PC
ctor = {}
for c, d in json.load(open(R + '/build/ctors.json')).items():
    for k in d['ctors']:
        if k['bases'] and not any('~' in b for b in k['bases']) and set(k['vt']) == {c}:
            ctor[int(k['addr'], 16)] = c


def short(n):
    n = re.sub(r'\(.*', '', n)
    return n


def walk(fa, size, rec, methods):
    code = elf.read(fa, size)
    ins = [next(md.disasm(code[o:o + 4], fa + o), None) for o in range(0, size, 4)]
    words = [int.from_bytes(code[o:o + 4], 'little') for o in range(0, size, 4)]
    st = {A.ARM_REG_R0: ('this', 0)}
    for k, r in enumerate(ARGS[1:]):
        st[r] = ('arg', k + 1)
    saved = {}
    pend_new = {}
    n = 0

    def note(off, what):
        rec[off][what] += 1
    for k, i in enumerate(ins):
        a = fa + 4 * k
        if a in saved:
            st = dict(saved[a])
        if i is None:
            continue
        m, ops = i.mnemonic, i.operands
        cond = i.cc != A.ARM_CC_AL
        base = m[:-2] if cond and m[-2:] in ('eq', 'ne', 'gt', 'lt', 'ge', 'le', 'hi', 'ls', 'lo', 'hs', 'mi', 'pl', 'vs', 'vc') else m
        if i.id in (A.ARM_INS_B, A.ARM_INS_BL) and ops and ops[0].type == A.ARM_OP_IMM:
            t = ops[0].imm
            if fa <= t < fa + size and i.id == A.ARM_INS_B:
                saved.setdefault(t, dict(st))
                if not cond:
                    nx = saved.get(a + 4)
                    if nx is None:
                        st = {r: v for r, v in st.items() if r not in CLOB}
                continue
            name = PLT.get(t) or F.get(t, {}).get('demangled') or F.get(t, {}).get('name', '?')
            for j, r in enumerate(ARGS):
                v = st.get(r)
                if v and v[0] == 'this' and v[1]:
                    note(v[1], '&->%s#%d' % (short(name), j))
                elif v and v[0] == 'field':
                    note(v[1], '*->%s#%d' % (short(name), j))
            v0 = st.get(A.ARM_REG_R0)
            if v0 == ('this', 0) and t in F and t not in PLT:
                methods.add(t)
            res = ('ret', short(name))
            if name.startswith('operator new('):
                sz = st.get(A.ARM_REG_R0)
                res = ('new', sz[1] if sz and sz[0] == 'imm' else '?', a)
            if v0 and v0[0] == 'new':
                cn = ctor.get(t) or (re.match(r'(?:.*::)?(\w+)::\1\(', name) and name.split('(')[0].rsplit('::', 1)[0])
                if cn:
                    pend_new[v0[2]] = cn
                    res = v0
            for r in CLOB:
                st.pop(r, None)
            st[A.ARM_REG_R0] = res
            continue
        if m.startswith('blx') or (m.startswith('bx') and ops and ops[0].type == A.ARM_OP_REG and ops[0].reg != A.ARM_REG_LR):
            for j, r in enumerate(ARGS):
                v = st.get(r)
                if v and v[0] == 'field':
                    note(v[1], '*->virtual#%d' % j)
                elif v and v[0] == 'this' and v[1]:
                    note(v[1], '&->virtual#%d' % j)
            for r in CLOB:
                st.pop(r, None)
            continue
        mem = [o for o in ops if o.type == A.ARM_OP_MEM]
        if mem and (base.startswith(('ldr', 'str', 'vldr', 'vstr'))):
            mo = mem[0].mem
            isload = base.startswith(('ldr', 'vldr'))
            reg = ops[0].reg
            if mo.base == PC and isload:
                if len(ops) == 2 and not mo.index:
                    w = words[(a + 8 + mo.disp - fa) // 4] if 0 <= a + 8 + mo.disp - fa < size else None
                    st[reg] = ('imm', w)
                continue
            b = st.get(mo.base)
            if mo.base in (FP, SP) and not mo.index:
                key = (mo.base, mo.disp)
                if isload:
                    if key in st: st[reg] = st[key]
                    else: st.pop(reg, None)
                else:
                    if reg in st: st[key] = st[reg]
                    else: st.pop(key, None)
                if i.writeback or len(ops) == 3:
                    pass
                continue
            if b and b[0] == 'this' and not mo.index:
                off = b[1] + mo.disp
                w = {'ldrb': 'b', 'strb': 'b', 'ldrh': 'h', 'strh': 'h', 'ldrd': 'd', 'strd': 'd',
                     'vldr': 'f', 'vstr': 'f', 'ldrsb': 'sb', 'ldrsh': 'sh'}.get(base, 'w')
                if isload:
                    note(off, 'L' + w)
                    st[reg] = ('field', off)
                    if base == 'ldrd': note(off + 4, 'Lw')
                else:
                    v = st.get(reg)
                    src = ''
                    if v:
                        if v[0] == 'new': src = '=new %s(%s)' % (pend_new.get(v[2], '?'), v[1])
                        elif v[0] == 'ret': src = '=ret ' + v[1]
                        elif v[0] == 'imm': src = '=%s' % (v[1] if v[1] is not None and v[1] < 0x10000 else 'lit')
                        elif v[0] == 'arg': src = '=arg%d' % v[1]
                        elif v[0] == 'field': src = '=field %#x' % v[1]
                        elif v[0] == 'this': src = '=this'
                    note(off, 'S' + w + src)
                if i.writeback and len(ops) == 2:
                    st[mo.base] = ('this', off)
                elif len(ops) == 3 and ops[2].type == A.ARM_OP_IMM:
                    st[mo.base] = ('this', b[1] + ops[2].imm)
                continue
            if b and b[0] == 'field' and isload and not mo.index and base == 'ldr':
                if mo.disp == 0:
                    note(b[1], 'deref0')
                st[reg] = ('deref', b[1], mo.disp)
                continue
            if isload:
                st.pop(reg, None)
            continue
        if base in ('mov', 'movs') and len(ops) == 2:
            if ops[1].type == A.ARM_OP_REG and not ops[1].shift.type:
                if ops[1].reg in st: st[ops[0].reg] = st[ops[1].reg]
                elif not cond: st.pop(ops[0].reg, None)
                continue
            if ops[1].type == A.ARM_OP_IMM:
                if not cond: st[ops[0].reg] = ('imm', ops[1].imm)
                continue
        if base in ('add', 'adds', 'sub', 'subs') and len(ops) == 3 and ops[2].type == A.ARM_OP_IMM and ops[1].type == A.ARM_OP_REG:
            v = st.get(ops[1].reg)
            d = ops[2].imm if base.startswith('add') else -ops[2].imm
            if v and v[0] == 'this':
                st[ops[0].reg] = ('this', v[1] + d)
                continue
            if v and v[0] == 'field' and d == 0:
                st[ops[0].reg] = v
                continue
        if m.startswith(('ldm', 'pop')) and not cond and any(o.type == A.ARM_OP_REG and o.reg == PC for o in ops):
            if a + 4 not in saved:
                st = {r: v for r, v in st.items() if r not in CLOB}
            continue
        try:
            _, wr = i.regs_access()
        except capstone.CsError:
            wr = ()
        for r in wr:
            if r not in (SP, FP):
                st.pop(r, None)
        if len(ops) >= 1 and (m.startswith('stm') or m.startswith('ldm')) and ops[0].type == A.ARM_OP_REG:
            v = st.get(ops[0].reg)
            if v and v[0] == 'this':
                for j in range(len(ops) - 1):
                    note(v[1] + 4 * j, ('S' if m.startswith('stm') else 'L') + 'w-multiple')


def main():
    seeds = collections.defaultdict(set)
    for a, f in F.items():
        c = f.get('class')
        if c in CI and STRONG & set(f.get('evidence', [])) and 'thunk' not in (f.get('demangled') or '') and \
                not f['name'].endswith(('metaObjectEv', 'qt_metacastEPKc')):
            seeds[c].add(a)
    for a, c in ctor.items():
        seeds[c].add(a)
    owner = {a: c for c, s in seeds.items() for a in s}
    out, meth = {}, {}
    order = [c for c in CI if c in seeds]
    want = sys.argv[1:] or order
    todo = {c: set(s) for c, s in seeds.items()}
    recs = {}; done = {}
    for c in order:
        rec = collections.defaultdict(collections.Counter)
        seen = set(); q = sorted(todo[c]); extra = {}
        while q:
            a = q.pop()
            if a in seen or a not in F: continue
            seen.add(a)
            ms = set()
            r1 = collections.defaultdict(collections.Counter)
            walk(a, F[a]['size'], r1, ms)
            nm = F[a].get('demangled') or F[a]['name']
            for off, k in r1.items():
                for w, n in k.items():
                    rec[off][w] += n
            for t in ms:
                if t not in owner:
                    extra[t] = extra.get(t, nm)
                    q.append(t)
        out[c] = {'%#x' % o: dict(rec[o].most_common()) for o in sorted(rec) if o >= 0}
        meth[c] = {'%08x' % t: v for t, v in sorted(extra.items())}
    json.dump(out, open(R + '/build/fields.json', 'w'), indent=1)
    json.dump(meth, open(R + '/build/fieldmethods.json', 'w'), indent=1)
    size = json.load(open(R + '/build/ctors.json'))
    for c in want:
        if c not in out: continue
        print('== %s : %s  size %s' % (c, CI[c]['bases'][0][0] if CI[c]['bases'] else '-',
                                        [hex(s) for s in size.get(c, {}).get('size', [])]))
        for o, k in out[c].items():
            print('  %6s  %s' % (o, '; '.join('%s%s' % (w, 'x%d' % n if n > 1 else '') for w, n in list(k.items())[:9])[:230]))
        if meth[c]:
            print('  methods:', ' '.join(a[3:] for a in meth[c]))


main()
