#!/usr/bin/env python3
"""Compile units with other compiler flags and count the functions that stay equal.
Usage: flagtest.py unit[,unit...] "<flags>" ["<flags>"...]   (added after the normal flags;
unit prefixes ending in * work; -v lists the functions that differ)"""
import concurrent.futures as cf, json, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import objfuncs
args = [a for a in sys.argv[1:] if a != '-v']
units = [u for u in json.load(open('tools/units.json')) if os.path.exists('build/base/%s.o' % u)
         and any(u == a or a[-1] == '*' and u.startswith(a[:-1]) for a in args[0].split(','))]
plan = subprocess.run(['make', '-n', '-B'] + ['build/base/%s.o' % u for u in units], capture_output=True, text=True).stdout
cmds = {}
for l in plan.replace('\\\n', ' ').splitlines():
    m = re.search(r' -o (\S*build/base/(\S+)\.o) ', l)
    if m and ' -c ' in l: cmds[m.group(2)] = l


def job(a):
    i, fl, u = a
    o = os.path.abspath('build/ft/%d-%s.o' % (i, u))
    r = subprocess.run(re.sub(r'-o \S+', lambda m: '-o %s %s' % (o, fl), cmds[u]), shell=True, capture_output=True, text=True)
    if r.returncode: return i, u, None, r.stderr[-300:]
    T, B = objfuncs.load('build/target/%s.o' % u), objfuncs.load(o)
    bad = [k for k in T if k not in B or objfuncs.compare(B[k], T[k]) == 'differs']
    os.remove(o)
    return i, u, len(T), bad


os.makedirs('build/ft', exist_ok=True)
res = {}
with cf.ThreadPoolExecutor(2) as ex:
    for i, u, n, bad in ex.map(job, [(i, fl, u) for i, fl in enumerate(args[1:]) for u in units]):
        res.setdefault(i, []).append((u, n, bad))
for i, fl in enumerate(args[1:]):
    r = res[i]
    if any(n is None for u, n, b in r):
        print('%-40s FAILED %s' % (fl, [b for u, n, b in r if n is None][0])); continue
    print('%-40s %d of %d functions differ' % (fl or '(none)', sum(len(b) for u, n, b in r), sum(n for u, n, b in r)))
    if '-v' in sys.argv:
        for u, n, b in r:
            for k in b: print('      ', u, k)
