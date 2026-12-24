#!/usr/bin/env python3
"""Make build/linklibs/libX.so symlinks to the libraries call-ui links against (tools/needed.txt):
from the PR1.3 debs, else from the PR1.3 lib dir, else from the SDK sysroot.
Usage: SYSROOT=<sysroot> linklibs.py <pr13 lib dir> <PR1.3 deb dir>"""
import glob, os, subprocess, sys
libdir, debs = sys.argv[1:3]
sysroot = os.environ.get('SYSROOT', '/nonexistent')
out = 'build/linklibs'
os.makedirs('build/debs', exist_ok=True)
os.makedirs(out, exist_ok=True)
DEB = {'libprofile-qt.so.1': 'libprofile-qt0', 'libmngfclient.so.0': 'libmngfclient0', 'libtimed.so.0': 'libtimed0',
       'libcontactswidgets.so.0': 'libcontactswidgets0', 'libdialerui0.so.0': 'libdialerui',
       'libcellular-qt.so.1': 'libcellular-qt1', 'libtelepathy-qt4.so.1': 'libtelepathy-qt4-1',
       'libcontactsvoicemail.so.0': 'libcontactsvoicemail0', 'libmessagingif0.so.0': 'libmessagingif0',
       'libQtMeeGoGraphicsSystemHelper.so.4': 'libqt4-meegographicssystemhelper',
       'libqtcontacts_extensions_tracker.so.4': 'libqtcontacts-extensions-tracker0',
       'libaccounts-qt.so.1': 'libaccounts-qt1', 'libqmsystem2.so.1': 'libqmsystem2',
       'libcontextprovider.so.0': 'libcontextprovider0', 'libcontextsubscriber.so.0': 'libcontextsubscriber0'}
miss = []
for so in open('tools/needed.txt').read().split():
    p = None
    if so in DEB:
        d = os.path.abspath('build/debs/' + DEB[so])
        if not os.path.isdir(d):
            deb = sorted(glob.glob(os.path.join(debs, DEB[so] + '_*')))
            if deb:
                subprocess.run(['dpkg-deb', '-x', deb[-1], d], check=True)
        p = (glob.glob(d + '/usr/lib/' + so) + [None])[0]
    for root in (libdir, sysroot + '/usr/lib', sysroot + '/lib'):
        if not p and os.path.exists(os.path.join(root, so)):
            p = os.path.join(root, so)
    if not p:
        miss.append(so)
        continue
    if so.startswith(('libc.so', 'libpthread', 'libm.so', 'libgcc_s', 'libstdc++', 'librt')):
        continue
    l = os.path.join(out, so.split('.so')[0] + '.so')
    if os.path.lexists(l):
        os.unlink(l)
    os.symlink(p, l)
    print('%s -> %s' % (l, p))
print('missing:', miss)
open(os.path.join(out, '.stamp'), 'w').close()
