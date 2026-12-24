#!/usr/bin/env python3
"""Make build/linklibs/libX.so symlinks to the libraries the home app links against
(tools/needed.txt), from the first directory that has them.
Usage: linklibs.py <dir>..."""
import os, sys
out = 'build/linklibs'
os.makedirs(out, exist_ok=True)
miss = []
for so in open('tools/needed.txt').read().split():
    if so.startswith(('libc.so', 'libpthread', 'libm.so', 'libgcc_s', 'libstdc++', 'librt')):
        continue   # from the toolchain
    p = next((os.path.join(d, so) for d in sys.argv[1:] if os.path.exists(os.path.join(d, so))), None)
    if not p:
        miss.append(so)
        continue
    l = os.path.join(out, so.split('.so')[0] + '.so')
    if os.path.lexists(l):
        os.unlink(l)
    os.symlink(p, l)
    print('%s -> %s' % (l, p))
if miss:
    sys.exit('missing: %s' % miss)
open(os.path.join(out, '.stamp'), 'w').close()
