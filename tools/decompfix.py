#!/usr/bin/env python3
"""Readable copy of the Ghidra text: build/decomp/<unit>.c -> decomp/<unit>.txt.

Resolves literal pool words and data addresses (strings, vtables, floats), drops the
reference count loops, and names `param_1 + off` after the members in tools/members.json
(written by layoutcheck.py) in functions of a known class."""
import glob, json, os, re, struct, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
sys.path.insert(0, H)
from exe import Image
from gen_target import Elf, data_symbols
from project import BINARY
img = Image(Elf(os.path.join(R, BINARY))); elf = img.elf
FI = {int(a, 16): f for a, f in json.load(open(H + '/funcinfo.json')).items()}
try: MEM = json.load(open(H + '/members.json'))
except OSError: MEM = {}
DATA = {}
for lo, hi, n in data_symbols(H):
    for x in range(lo, hi): DATA[x] = (n, x - lo)


def dem(n):
    if n not in dem.c:
        dem.c[n] = subprocess.run(['c++filt', n], capture_output=True, text=True).stdout.strip()
    return dem.c[n]


dem.c = {}


def cstr(a):
    b = b''
    while len(b) < 400:
        c = elf.read(a, 1)
        if c in (b'\0', b'', None): break
        b += c; a += 1
    try: s = b.decode('utf-8')
    except UnicodeDecodeError: return None
    return s if all(ch >= ' ' or ch in '\n\t' for ch in s) else None


def addr(v):
    """text for an address, or None"""
    c = img.copy_at(v)
    if c: return dem(c[0]) + ('+%#x' % c[1] if c[1] else '')
    if v in img.plt: return dem(img.plt[v])
    if v in FI: return re.sub(r'\(.*', '', FI[v].get('demangled') or FI[v]['name'])
    if v in DATA:
        n, o = DATA[v]
        return dem(n) + ('+%d' % o if o else '')
    s = img.section(v)
    if s == '.rodata':
        t = cstr(v)
        return json.dumps(t, ensure_ascii=False) if t is not None else 'rodata_%x' % v
    if s in ('.data', '.bss', '.dynbss'): return '%s_%x' % (s[1:], v)
    return None


def lit(a):
    v, = struct.unpack('<I', elf.read(a, 4))
    t = addr(v)
    if t: return t if t[0] == '"' else '&' + t
    f = struct.unpack('<f', struct.pack('<I', v))[0]
    if v > 0x10000 and 1e-4 < abs(f) < 1e7: return '%#x/*%.6gf*/' % (v, f)
    return '%#x' % v if v > 0xffff else str(v)


def ref(k):
    a = int(k.group(2), 16)
    if img.section(a) == '.text': return k.group(1).replace('&', '') + lit(a)
    t = addr(a)
    if t is None: return k.group(0)
    if t[0] == '"': return t if k.group(1) == '&' or k.group(0).startswith('s_') else '*' + t
    return k.group(1) + t


def callee(k):
    f = FI.get(int(k.group(1), 16), {}); n = f.get('name', '')
    if not n or n.startswith('FUN_'): return k.group(0)
    return re.sub(r'\(.*', '', dem(n)).replace('::~', '__D_').replace('::', '__')


def tidy(s):
    s = re.sub(r'\n\s*do \{\n(\s*\w+ = \*[^\n]*\n)?\s*[bc]Var\d+ = \(bool\)hasExclusiveAccess\([^\n]*\n\s*\} while \(!?[bc]Var\d+[^\n]*\);', '', s)
    s = re.sub(r'\n\s*do \{\n([^{}]*\n)?[^{}\n]*hasExclusiveAccess\([^{}]*\n\s*\} while \([^\n]*\);', '', s)
    s = re.sub(r'\n\s*ExclusiveAccess\([^\n]*\);', '', s)
    s = re.sub(r'\n\s*(?:DataMemoryBarrier|coproc_[^\n(]*)\([^\n]*\);', '', s)
    s = re.sub(r'\n\s*if \(\w+ (?:\+ -1 )?== 0\) \{\n\s*(QString::free|qFree|QHashData::free_helper)\(([^\n]*)\);\n\s*\}', '', s)
    return s


def main():
    os.makedirs(R + '/decomp', exist_ok=True)
    for fn in sorted(glob.glob(R + '/build/decomp/*.c')):
        unit = os.path.basename(fn)[:-2]
        parts = re.split(r'(?m)^(?=// =====)', open(fn).read()); out = []
        for p in parts:
            m = re.match(r'// ===== ([0-9a-f]+) (\S+)', p)
            if not m: out.append(p); continue
            f = FI.get(int(m.group(1), 16), {})
            p = tidy(p)
            p = re.sub(r'(&?)\b(?:DAT|PTR|UNK|s|u|LAB|_DAT|PTR_\w+?)_(?:[^\s,;()&*"]*?_)?([0-9a-f]{8})\b', ref, p)
            p = re.sub(r'\((?:char|undefined\d?|int|uint|code|undefined4|Data) \*+\)(?=["&])', '', p)
            p = re.sub(r'(?m)^  (?!return)\w[\w ]* \*?\**\w+( ?\[\d+\])*;\n', '', p)
            p = re.sub(r'\(Data \*\)QString::fromAscii_helper\(("(?:[^"\\]|\\.)*"),-1\)', r'QString(\1)', p)
            p = re.sub(r'QObject::connect\b', 'connect', p)
            c = f.get('class')
            if f.get('name', '').startswith('FUN_') and (c or '').lower() != unit:
                c = None        # only a guess
            if c in MEM:
                p = re.sub(r'\bthis\b', 'obj', p)     # Ghidra's own variable name
                chain = {int(k): v for k, v in MEM[c].items()}

                def mem(k):
                    o = int(k.group(1), 0)
                    return 'this->%s' % chain[o] if o in chain else 'this + ' + k.group(1)
                p = re.sub(r'\*\([^()]*\)\(param_1 \+ (0x[0-9a-f]+|\d+)\)', mem, p)
                p = re.sub(r'\(param_1 \+ (0x[0-9a-f]+|\d+)\)', lambda k: '&' + mem(k) if int(k.group(1), 0) in chain else '(%s)' % mem(k), p)
                w = 4 if re.search(r'\((?:int|uint|undefined4) \*param_1\b', p) else 1 if re.search(r'\([A-Z]\w* \*param_1\b', p) else 0
                if w: p = re.sub(r'\bparam_1\[(0x[0-9a-f]+|\d+)\]', lambda k: 'this->%s' % chain[w * int(k.group(1), 0)] if w * int(k.group(1), 0) in chain else k.group(0), p)
                p = re.sub(r'\bparam_1\b', 'this', p)
            p = re.sub(r'\bFUN_([0-9a-f]{8})\b', callee, p)
            dn = f.get('demangled') or f.get('name', '')
            out.append('// ===== %s %s\n' % (m.group(1), dn) + p.split('\n', 1)[1])
        open(R + '/decomp/%s.txt' % unit, 'w').write(re.sub(r'\n{3,}', '\n\n', ''.join(out)))


main()
