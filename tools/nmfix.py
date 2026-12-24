#!/usr/bin/env python3
"""Take the mangled names of slots, signals and virtuals from our moc objects: a target
function known as X::name(...) with another spelling of the parameters (typedefs, value or
reference) gets our symbol in tools/manual_names.json. Run make rescan afterwards.
Usage: nmfix.py [unit-regex]"""
import collections, glob, json, os, re, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
TC = os.path.expanduser('~/QtSDK/Madde/toolchains/arm-2009q3-67-arm-none-linux-gnueabi-x86_64-unknown-linux-gnu/arm-2009q3-67/bin/arm-none-linux-gnueabi-')
pat = sys.argv[1] if len(sys.argv) > 1 else '.'
objs = [o for o in glob.glob(R + '/build/base/*.o') if re.search(pat, os.path.basename(o))]
syms = {l.split()[-1] for l in subprocess.run([TC + 'nm'] + objs, capture_output=True, text=True).stdout.split('\n') if '_ZN' in l}
CI = json.load(open(H + '/classinfo.json'))
FI = json.load(open(H + '/funcinfo.json')); MP = H + '/manual_names.json'; M = json.load(open(MP))


def dem(ns):
    ns = list(ns)
    return dict(zip(ns, subprocess.run(['c++filt'], input='\n'.join(ns), capture_output=True, text=True).stdout.split('\n')))


def key(d):
    m = re.match(r'(?:non-virtual thunk to )?(\w+)::(\w+)\((.*)\)( const)?$', d)
    if not m or 'thunk' in d or '~' in d:
        return None
    n, depth = 0 if m.group(3) in ('', 'void') else 1, 0
    for ch in m.group(3):
        depth += (ch == '<') - (ch == '>')
        n += ch == ',' and depth == 0
    return m.group(1), m.group(2), n


mine = collections.defaultdict(set)
for s, d in dem(syms).items():
    k = key(d)
    if k and k[0] in CI:
        mine[k].add(s)
D = dem({f['name'] for f in FI.values()})
tc = collections.Counter(key(D[f['name']]) for f in FI.values())
n = 0
for a, f in FI.items():
    k = key(D[f['name']])
    if k in mine and f['name'] not in mine[k] and len(mine[k]) == 1 and tc[k] == 1:
        s = next(iter(mine[k]))
        M[a] = s; n += 1
json.dump(M, open(MP, 'w'), indent=1, sort_keys=True)
print('renamed', n)
