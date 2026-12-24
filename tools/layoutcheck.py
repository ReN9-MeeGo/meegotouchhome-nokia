#!/usr/bin/env python3
"""Check the class layouts in src/*.h against the notes in the comments: '// 0xNN' after a
member is its offset in the target, '// sizeof 0xNN' above a class its operator new size.
Usage: layoutcheck.py [header-stem]..."""
import glob, json, os, re, struct, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
TC = os.path.expanduser('~/QtSDK/Madde/toolchains/arm-2009q3-67-arm-none-linux-gnueabi-x86_64-unknown-linux-gnu/arm-2009q3-67/bin/arm-none-linux-gnueabi-')
flags = subprocess.run(['make', '-n', '-W', 'src/date.h', 'build/base/moc_date.o'], cwd=R, capture_output=True, text=True).stdout
cc = [l for l in flags.split('\n') if ' -c ' in l and 'moc_date.cpp' in l][0].strip()
os.makedirs(R + '/build/try', exist_ok=True)
good = bad = 0
MEM, BASE = {}, {}
for h in [R + '/src/%s.h' % x for x in sys.argv[1:]] or sorted(glob.glob(R + '/src/*.h')):
    chk, cls, size, depth = [], None, None, 0
    for l in open(h):
        m = re.match(r'// sizeof 0x([0-9a-f]+)', l)
        if m: size = int(m.group(1), 16)
        m = re.match(r'(?:class|struct) (?:\w+_EXPORT )?(\w+)\b[^;]*$', l)
        if m:
            cls = m.group(1)
            if size: chk.append((cls + ' sizeof', 'sizeof(%s)' % cls, size))
            size = None
        if l.startswith('};'): cls = None
        k = re.match(r'class (\w+) : (.*)', l)
        if k: BASE[k.group(1)] = re.findall(r'public (\w+)', k.group(2))
        m = re.match(r'    [^(]*?(\w+)(?:\[[^\]]*\])*;\s*// 0x([0-9a-f]+)', l)
        if m and cls: MEM.setdefault(cls, {})[str(int(m.group(2), 16))] = m.group(1)
        if m and cls: chk.append((cls + '::' + m.group(1), '__builtin_offsetof(%s, %s)' % (cls, m.group(1)), int(m.group(2), 16)))
    if not chk: continue
    x = os.path.basename(h)[:-2]
    open('%s/build/try/lc_%s.cpp' % (R, x), 'w').write('#include "%s.h"\nextern const unsigned chk[] __attribute__((section(".chk"))) = {\n%s};\n' % (x, ''.join('    %s,\n' % c[1] for c in chk)))
    o = '%s/build/try/lc_%s.o' % (R, x)
    r = subprocess.run(cc.replace('build/base/moc_date.o', o).replace('build/moc/moc_date.cpp', o[:-1] + 'cpp') + ' -fno-access-control -w', shell=True, cwd=R, capture_output=True, text=True)
    if r.returncode:
        print(x, [e for e in r.stderr.split('\n') if 'error' in e][:3]); bad += 1; continue
    subprocess.run([TC + 'objcopy', '-O', 'binary', '-j', '.chk', o, o + '.bin'], check=True)
    v = struct.unpack('<%dI' % len(chk), open(o + '.bin', 'rb').read())
    for c, got in zip(chk, v):
        if got != c[2]:
            print('%-24s %-40s is 0x%x, target 0x%x' % (x, c[0], got, c[2])); bad += 1
        else: good += 1
print('%d ok, %d wrong' % (good, bad))
if not sys.argv[1:]:   # offset -> name for decompfix.py, bases of ours included
    def chain(c): return {k: v for b in BASE.get(c, []) for k, v in chain(b).items()} | MEM.get(c, {})
    json.dump({c: chain(c) for c in sorted(BASE) if chain(c)}, open(H + '/members.json', 'w'), indent=1, sort_keys=True)
