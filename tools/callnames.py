#!/usr/bin/env python3
"""Name unnamed target functions (FUN_xxxxxxxx) after the callee at the same call site of
our matching function: when the target's and our function have the same shape and a
call goes to FUN_x in the target and to S in ours, S is FUN_x's name.
Usage: callnames.py [--apply] unit-substring...   (--apply adds to tools/manual_names.json;
run make rescan afterwards)"""
import collections, json, os, sys

sys.argv, ARGS = sys.argv[:1], sys.argv[1:]
HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'quickreport.py')).read().split('units = json.load')[0]
exec(src)

apply_ = '--apply' in ARGS
only = [a for a in ARGS if a != '--apply']
props = collections.defaultdict(set)
for u in json.load(open('tools/units.json')):
    if only and not any(o in u for o in only):
        continue
    b, t = 'build/base/%s.o' % u, 'build/target/%s.o' % u
    if not os.path.exists(b):
        continue
    TF, BF = funcs(t), funcs(b)
    for name, ins in TF.items():
        mine = BF.get(name)
        if mine is None:
            continue
        a, c = norm(ins), norm(mine)
        if len(a) != len(c):
            continue
        for x, y in zip(a, c):
            if x.startswith('BR ') and y.startswith('BR '):
                tx, ty = x.split()[2], y.split()[2]
                if tx.startswith('FUN_') and ty != '*' and not ty.startswith('FUN_'):
                    props[tx[4:]].add(ty)
mp = os.path.join(HERE, 'manual_names.json')
manual = json.load(open(mp))
n = 0
for addr, names in sorted(props.items()):
    if len(names) != 1:
        print('ambiguous %s: %s' % (addr, sorted(names)))
        continue
    nm = names.pop()
    print('%s <- %s' % (addr, nm))
    if manual.get(addr) not in (None, nm):
        print('   (manual_names has %s, kept)' % manual[addr])
        continue
    manual[addr] = nm
    n += 1
if apply_:
    json.dump(dict(sorted(manual.items())), open(mp, 'w'), indent=1)
    print('applied %d names' % n)
