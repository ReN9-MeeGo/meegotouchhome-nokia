#!/usr/bin/env python3
"""Fast per-function code comparison of build/base/<unit>.o against build/target/<unit>.o.

objdiff-cli needs ~30 s a unit here (every target object carries the whole .rodata and
.data.rel.ro), so this compares only code: per function the instruction words and the
relocations (type + symbol; offsets into sections are ignored, like objdiff's data_value
mode does not check them either). A function counts as matching when both agree.
Usage: quickreport.py [-v] [unit-substring...]   (no units: every unit with a base object)"""
import collections, json, os, re, subprocess, sys

TC = os.path.expanduser('~/QtSDK/Madde/toolchains/arm-2009q3-67-arm-none-linux-gnueabi-x86_64-unknown-linux-gnu/arm-2009q3-67/bin/arm-none-linux-gnueabi-')
verbose = '-v' in sys.argv
only = [a for a in sys.argv[1:] if a != '-v']


def funcs(obj):
    out = subprocess.run([TC + 'objdump', '-dr', obj], capture_output=True,
                         text=True).stdout
    F = collections.OrderedDict()
    cur = None
    # gcc numbers its clones (T.1281) per compilation: use their order in the file instead
    clones = {}
    for c in re.findall(r'^[0-9a-f]+ <(T\.\d+)>:$', out, re.M):
        clones.setdefault(c, 'T.clone%d' % len(clones))
    for line in out.splitlines():
        m = re.match(r'^[0-9a-f]+ <(.*)>:$', line)
        if m:
            cur = F.setdefault(clones.get(m.group(1), m.group(1)), [])
            continue
        if cur is None:
            continue
        m = re.match(r'^\s+[0-9a-f]+:\s+([0-9a-f]{8})\s', line)
        if m:
            cur.append(m.group(1))
            continue
        m = re.match(r'^\s+[0-9a-f]+: (R_ARM_\w+)\s+(\S+)', line)
        if m:
            sym = re.sub(r'[+-]0x[0-9a-f]+$', '', m.group(2))
            sym = clones.get(sym, sym)
            if sym.startswith('.') or sym.startswith('$'):
                sym = 'SECTION'
            cur.append('%s %s' % (m.group(1), sym))
    return F


CALLS = ('R_ARM_PLT32', 'R_ARM_CALL', 'R_ARM_JUMP24', 'R_ARM_GOT32', 'R_ARM_GOT_BREL')


def norm(ins):
    """Tokens: a branch carries its target from the relocation ('*' when gcc resolved a
    branch inside the section, e.g. a thunk to its destructor); a word with a data
    relocation (GOTOFF/ABS/GOTPC: section anchor + addend in ours, symbol in the target's)
    is compared by relocation type only."""
    out = []
    k = 0
    while k < len(ins):
        x = ins[k]
        nxt = ins[k + 1] if k + 1 < len(ins) else ''
        if ' ' not in x and (int(x, 16) >> 25) & 7 == 5:      # b / bl
            if nxt.startswith(CALLS):
                out.append('BR %s %s' % (x[:2], nxt.split()[1]))
                k += 2
                continue
            out.append('BR %s *' % x[:2])
        elif ' ' not in x and nxt.startswith('R_ARM_'):
            out.append('DATAWORD')
        elif x.startswith('R_ARM_'):
            out.append(x if x.startswith(CALLS) else x.split()[0])
        else:
            out.append(x)
        k += 1
    return out


def same(a, b):
    # the target keeps an alignment word behind some template instances
    if len(b) == len(a) + 1 and b[-1] == '00000000': b = b[:-1]
    if len(a) != len(b):
        return False
    for x, y in zip(a, b):
        if x != y and not (x.startswith('BR ') and y.startswith('BR ') and x[3:5] == y[3:5]
                           and (x.endswith(' *') or y.endswith(' *'))):
            return False
    return True


units = json.load(open('tools/units.json'))
tot = good = 0
for u in units:
    if only and not any((o[1:] == u) if o[0] == "=" else (o in u) for o in only):
        continue
    b, t = 'build/base/%s.o' % u, 'build/target/%s.o' % u
    if not os.path.exists(b):
        continue
    TF, BF = funcs(t), funcs(b)
    code = ok = 0
    bad = []
    for name, ins in TF.items():
        size = 4 * sum(1 for x in ins if ' ' not in x)
        code += size
        mine = BF.get(name)
        if mine is not None and same(norm(mine), norm(ins)):
            ok += size
        else:
            bad.append((name, size, 'missing' if mine is None else 'differs'))
    tot += code
    good += ok
    print('%-36s %7d bytes %6.1f%%  %3d/%3d funcs' % (u, code, 100.0 * ok / code if code else 0,
                                                     len(TF) - len(bad), len(TF)))
    if verbose:
        dm = subprocess.run(['c++filt'], input='\n'.join(n for n, s, w in bad), capture_output=True,
                            text=True).stdout.split('\n')
        for (n, s, w), d in zip(bad, dm):
            print('      %-8s %6d  %s' % (w, s, d))
print('TOTAL %d / %d bytes (%.1f%%) in matching functions' % (good, tot, 100.0 * good / tot if tot else 0))
