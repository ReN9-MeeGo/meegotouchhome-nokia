#!/usr/bin/env python3
"""Constructors and object sizes of the target's own classes.

A function that stores the primary vtable of X and is not a known destructor is a
constructor of X (or has one inlined). Sizes come from the `operator new(N)` whose result
goes into that constructor. Writes build/ctors.json; needs build/all.dis:
  python3 tools/disaddr.py 2d794 e7d64 > build/all.dis"""
import collections, json, os, re, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
sys.path.insert(0, H)
from gen_target import Elf
from project import BINARY
elf = Elf(os.path.join(R, BINARY)); got = elf.by_name['.got']['addr']
CI = json.load(open(H + '/classinfo.json')); FI = json.load(open(H + '/funcinfo.json'))
VT = {}
for c, d in CI.items():
    for v in d['vtables']:
        if v['offset'] == 0:
            for k in (0, -8):
                VT[int(v['addr'], 16) + k] = c
fn = collections.OrderedDict(); cur = None
for l in open(R + '/build/all.dis'):
    m = re.match(r'([0-9a-f]{8}) <(.*)>:$', l)
    if m:
        cur = fn[int(m.group(1), 16)] = dict(name=m.group(2), calls=[], vt=[], ins=[]); continue
    m = re.match(r'([0-9a-f]{8}): ([0-9a-f]{8})  (.*)$', l)
    if not m or cur is None:
        continue
    a, w, t = int(m.group(1), 16), int(m.group(2), 16), m.group(3)
    cur['ins'].append((a, w, t))
    if t.startswith('.word'):
        x = VT.get((got + w) & 0xffffffff)
        if x: cur['vt'].append(x)
        m2 = re.search(r'GOT\[&?(\S+)\]', t)
        if m2:
            m3 = re.match(r'[0-9a-f]+$', m2.group(1))
            y = VT.get(int(m2.group(1), 16)) if m3 else \
                next((c for c in CI if t.endswith('GOT[vtable for %s]' % c)), None)
            if y: cur['vt'].append(y)
    m2 = re.match(r'bl?\S* #0x([0-9a-f]+)  ; ?(.*)$', t)
    if m2 and t.startswith('b'):
        cur['calls'].append((a, int(m2.group(1), 16), m2.group(2)))
res = collections.defaultdict(list); size = collections.defaultdict(set)
ctor_of = {}
for a, f in fn.items():
    if not f['vt'] or '::~' in f['name'] or 'thunk' in f['name']:
        continue
    for x in dict.fromkeys(f['vt']):
        res[x].append(a); ctor_of.setdefault(a, []).append(x)
# sizes: new(N) then the next call to a constructor (ours by address, or the caller has it inline)
for a, f in fn.items():
    regs = {}; pend = None
    pool = {x: w for x, w, t in f['ins'] if t.startswith('.word')}
    for x, w, t in f['ins']:
        m = re.match(r'mov r0, #(\S+)', t)
        if m: regs['r0'] = int(m.group(1), 0)
        m = re.match(r'ldr r0, \[pc, #(\S+)\]', t)
        if m: regs['r0'] = pool.get(x + 8 + int(m.group(1), 0))
        m = re.match(r'bl #0x([0-9a-f]+)  ; ?(.*)$', t)
        if m:
            tgt, nm = int(m.group(1), 16), m.group(2)
            if nm.startswith('operator new(unsigned'):
                pend = regs.get('r0')
            elif pend is not None and tgt in ctor_of:
                for c in ctor_of[tgt]: size[c].add((pend, '%x' % a))
                pend = None
            elif pend is not None and re.search(r'(\w+)::\1\(', nm):
                size['ext ' + nm.split('(')[0]].add((pend, '%x' % a)); pend = None
            regs = {}
callers = collections.defaultdict(set)
for a, f in fn.items():
    for x, t, n in f['calls']: callers[t].add(a)
out = {}
for x in sorted(res):
    d = out[x] = dict(size=sorted({s for s, _ in size.get(x, ())}), ctors=[])
    for a in res[x]:
        base = [n for _, t, n in fn[a]['calls'] if re.search(r'(\w+)::\1\(', n) or (t in ctor_of and t != a)]
        d['ctors'].append(dict(addr='%08x' % a, name=fn[a]['name'], bases=base[:3], vt=fn[a]['vt'],
                               callers=['%x' % c for c in sorted(callers[a])]))
    print(x, [hex(s) for s in d['size']])
    for c in d['ctors']:
        print('    %s %-34s %s <- %s' % (c['addr'][3:], c['name'][:34], '; '.join(c['bases'])[:150], ' '.join(c['callers'][:6])))
json.dump(out, open(R + '/build/ctors.json', 'w'), indent=1)
json.dump({k: sorted(v) for k, v in size.items()}, open(R + '/build/newsites.json', 'w'), indent=1)
