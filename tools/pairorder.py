#!/usr/bin/env python3
"""Name the target's unnamed functions of a unit after our functions at the same place: both
lists in layout order, aligned on the sizes and on the names already equal.
Usage: pairorder.py [--apply] unit...   (writes tools/manual_names.json; then make rescan)"""
import difflib, json, os, re, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
TC = os.path.expanduser('~/QtSDK/Madde/toolchains/arm-2009q3-67-arm-none-linux-gnueabi-x86_64-unknown-linux-gnu/arm-2009q3-67/bin/arm-none-linux-gnueabi-')
U = json.load(open(H + '/units.json')); FI = {int(a, 16): f for a, f in json.load(open(H + '/funcinfo.json')).items()}
MP = H + '/manual_names.json'; M = json.load(open(MP)); n = 0
for u in [a for a in sys.argv[1:] if a[0] != '-']:
    o = '%s/build/base/%s.o' % (R, u)
    sec, order = {}, []
    for l in subprocess.run([TC + 'readelf', '-SW', o], capture_output=True, text=True).stdout.split('\n'):
        m = re.match(r'\s*\[\s*(\d+)\] (\.text\S*)', l)
        if m: sec[m.group(1)] = len(sec)
    fs = {}
    for l in subprocess.run([TC + 'readelf', '-sW', o], capture_output=True, text=True).stdout.split('\n'):
        p = l.split()
        if len(p) == 8 and p[3] == 'FUNC' and p[6] in sec:
            size = int(p[2], 0)
            fs.setdefault((sec[p[6]], int(p[1], 16)), (p[7], size))
            if 'C1E' in p[7] or 'D1E' in p[7]: fs[(sec[p[6]], int(p[1], 16))] = (p[7], size)
    ours = [fs[k] for k in sorted(fs)]
    tg = [(a, f) for a, f in sorted(FI.items()) if U[u]['start'] <= a < U[u]['end']]
    ts = [f['size'] for a, f in tg]; os_ = [(s + 3) & ~3 for x, s in ours]
    for i, j, k in difflib.SequenceMatcher(None, ts, os_, False).get_matching_blocks():
        for d in range(k):
            a, f = tg[i + d]; nm = ours[j + d][0]
            if f['name'] != nm and (f['name'].startswith('FUN_') or '__vslot' in f['name']):
                if nm in {g['name'] for g in FI.values()}: continue
                M['%08x' % a] = nm; n += 1
                if '-v' in sys.argv: print('%x %s' % (a, nm))
print('named', n)
if '--apply' in sys.argv: json.dump(M, open(MP, 'w'), indent=1, sort_keys=True)
