#!/usr/bin/env python3
"""Pair the functions of our build of a unit with the target's still-unnamed (or
differently named) functions, so objdiff can compare them.

Both sides are compared by their call sequence (PLT32 relocation symbols) and size.
Prints the proposed pairs; with --apply writes them to tools/manual_names.json
(then run tools/funcscan.py, tools/mkunits.py and make target).
Usage: pairnames.py <unit> [--apply] [--min 0.5]"""
import difflib, json, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
TC = os.path.expanduser('~/QtSDK/Madde/toolchains/arm-2009q3-67-arm-none-linux-gnueabi-x86_64-unknown-linux-gnu/arm-2009q3-67/bin/arm-none-linux-gnueabi-')


def funcs(obj):
    """name -> (size, [call symbols]) in address order."""
    out = subprocess.run([TC + 'objdump', '-dr', obj], capture_output=True, text=True).stdout
    syms = subprocess.run([TC + 'nm', '-S', '--defined-only', obj], capture_output=True, text=True).stdout
    size = {}
    for line in syms.splitlines():
        p = line.split()
        if len(p) == 4 and p[2] in 'tTwW':
            size[p[3]] = int(p[1], 16)
    res, cur = {}, None
    for line in out.splitlines():
        m = re.match(r'^[0-9a-f]+ <(.*)>:$', line)
        if m:
            cur = m.group(1) if m.group(1) in size else None
            if cur:
                res[cur] = (size[cur], [], [])
            continue
        m = re.search(r'R_ARM_(PLT32|CALL|JUMP24|GOT32)\s+(\S+)', line)
        if m and cur:
            res[cur][1].append(m.group(2))
        m = re.match(r'^\s+[0-9a-f]+:\s+[0-9a-f]{8}\s+(\S+)\s*([^;<]*)', line)
        if m and cur:
            res[cur][2].append(m.group(1) + ' ' + m.group(2).strip())
    return res


unit = sys.argv[1]
apply = '--apply' in sys.argv
mn = float(sys.argv[sys.argv.index('--min') + 1]) if '--min' in sys.argv else 0.5
b = funcs('build/base/%s.o' % unit)
t = funcs('build/target/%s.o' % unit)
fi = json.load(open(os.path.join(HERE, 'funcinfo.json')))
addr = {f['name']: a for a, f in fi.items()}
ub = [n for n in b if n not in t]
ut = [n for n in t if n not in b]
cand = []
for x in ub:
    for y in ut:
        sb, cb, ib = b[x]
        st, ct, it = t[y]
        r = difflib.SequenceMatcher(None, cb, ct, autojunk=False).ratio() if cb or ct else 1.0
        ri = difflib.SequenceMatcher(None, ib, it, autojunk=False).ratio() if ib or it else 1.0
        sz = min(sb, st) / max(sb, st)
        cand.append((0.4 * r + 0.4 * ri + 0.2 * sz, x, y))
cand.sort(reverse=True)
done_b, done_t, pairs = set(), set(), []
for sc, x, y in cand:
    if x in done_b or y in done_t or sc < mn:
        continue
    done_b.add(x); done_t.add(y)
    pairs.append((sc, x, y))
# leftovers with a size that is unique on both sides (complete/base object clones)
if '--size' in sys.argv:
    rb = [x for x in ub if x not in done_b]; rt = [y for y in ut if y not in done_t]
    for x in rb:
        c = [y for y in rt if t[y][0] == b[x][0]]
        if len(c) == 1 and len([z for z in rb if b[z][0] == b[x][0]]) == 1:
            done_b.add(x); done_t.add(c[0]); pairs.append((0, x, c[0]))
dm = lambda n: subprocess.run(['c++filt', n], capture_output=True, text=True).stdout.strip()
for sc, x, y in sorted(pairs, key=lambda p: addr.get(p[2], '')):
    print('%.2f  %s %-14s <- %s (%d vs %d)' % (sc, addr.get(y, '?'), y[:14], dm(x), b[x][0], t[y][0]))
for x in ub:
    if x not in done_b:
        print('unpaired ours:   %s (%d)' % (dm(x), b[x][0]))
for y in ut:
    if y not in done_t:
        print('unpaired target: %s %s (%d)' % (addr.get(y, '?'), y, t[y][0]))
if apply:
    p = os.path.join(HERE, 'manual_names.json')
    mnj = json.load(open(p)) if os.path.exists(p) else {}
    for sc, x, y in pairs:
        if y in addr:
            mnj[addr[y]] = x
    json.dump(dict(sorted(mnj.items())), open(p, 'w'), indent=1)
    print('wrote', len(pairs), 'names to', p)
