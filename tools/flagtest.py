#!/usr/bin/env python3
"""Compile units with extra compiler flags and list the functions that differ from the target.
Usage: flagtest.py unit[,unit...] "<flags>" ["<flags>"...]"""
import concurrent.futures as cf, os, re, subprocess, sys
units = sys.argv[1].split(',')
src = open('tools/quickreport.py').read()
ns = {}
exec(src[:src.index('verbose =')] + src[src.index('def funcs'):src.index('    return F') + 12], ns)
def job(a):
    i, fl, u = a
    cmd = [l for l in subprocess.run(['make', '-n', '-B', 'build/base/%s.o' % u], capture_output=True, text=True).stdout.splitlines() if ' -c ' in l][-1]
    o = os.path.abspath('build/ft/%d-%s.o' % (i, u))
    r = subprocess.run(re.sub(r'-o \S+', lambda m: '-o %s %s' % (o, fl), cmd), shell=True, capture_output=True, text=True)
    if r.returncode: return fl, u, 'FAILED ' + r.stderr[-300:]
    T, B = ns['funcs']('build/target/%s.o' % u), ns['funcs'](o)
    both = [k for k in T if k in B]
    return fl, u, '%d compared, differ: %s' % (len(both), [k[:70] for k in both if T[k] != B[k]])
os.makedirs('build/ft', exist_ok=True)
with cf.ThreadPoolExecutor(3) as ex:
    for r in ex.map(job, [(i, fl, u) for i, fl in enumerate(sys.argv[2:]) for u in units]): print(*r, sep=' | ')
