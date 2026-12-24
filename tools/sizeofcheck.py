#!/usr/bin/env python3
"""sizeof of our classes against every `operator new(N)` + ctor site of the target binary.

Usage: sizeofcheck.py [-v]   (repo root, after `make target`)
A class whose sizeof is smaller than the target's allocation overflows the heap when the
original's size is what a caller allocates or our ctor writes the original's fields.
Classes are looked up in src/**/*.h, the others through include/camerauicommon.h."""
import collections, glob, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from newsizes import scan

verbose = '-v' in sys.argv
T = collections.defaultdict(set)
for o in sorted(glob.glob('build/target/*.o')):
    for k, v in scan(o).items():
        T[k] |= {n for n, f in v}

hdr = {}
for h in glob.glob('src/**/*.h', recursive=True):
    for m in re.finditer(r'^class\s+(?:\w+_EXPORT\s+)?(\w+)\s*(?::|\{|$)', open(h, errors='replace').read(), re.M):
        hdr.setdefault(m.group(1), []).append(h)
# A class can have a stale draft header in another directory: prefer the header next to
# its .cpp, then the biggest one.
hdr = {c: os.path.relpath(max(hs, key=lambda h: (os.path.exists(h[:-2] + '.cpp'), os.path.getsize(h))), 'src')
       for c, hs in hdr.items()}
groups = collections.defaultdict(list)
for cls in T:
    if '<' in cls or '::' in cls:
        continue
    groups[hdr.get(cls, 'camerauicommon.h')].append(cls)

one = next(o for o in sorted(glob.glob('build/base/*.o')) if not os.path.basename(o).startswith(('moc_', 'gen_')))
cmd = subprocess.run('make -s -n -B ' + one, shell=True, capture_output=True, text=True).stdout
cmd = next(l for l in cmd.splitlines() if ' -c ' in l)
ours = {}
for h, classes in sorted(groups.items()):
    src = '#include "%s"\n' % h + ''.join(
        'template<int N> struct SZ_%s; SZ_%s<sizeof(%s)> sz_%s;\n' % (c, c, c, c) for c in classes)
    open('build/szcheck.cpp', 'w').write(src)
    line = re.sub(r'-o \S+ \S+\.cpp\s*$', '-fsyntax-only %s/build/szcheck.cpp' % os.getcwd(), cmd)
    err = subprocess.run(line, shell=True, capture_output=True, text=True).stderr
    for c, n in re.findall(r'SZ_(\w+)<(\d+)', err):
        ours[c] = int(n)
    for c in classes:
        if c not in ours and verbose:
            print('?    %-36s %s: no sizeof (%s)' % (c, h, 'header error' if 'error' in err else ''))
bad = 0
for cls in sorted(T):
    if cls not in ours:
        continue
    t = T[cls]
    flag = 'SMALL' if ours[cls] < max(t) else ('BIG' if ours[cls] > max(t) else '')
    if flag or verbose:
        print('%-5s %-36s target new %s, our sizeof %d' % (flag, cls, sorted(t), ours[cls]))
    bad += bool(flag)
print('%d classes checked, %d differ' % (len(ours), bad))
