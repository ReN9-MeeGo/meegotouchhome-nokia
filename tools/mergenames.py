#!/usr/bin/env python3
"""Resolve merge conflicts in the JSON name files: a three-way merge by key, ours wins a real conflict."""
import json, subprocess, sys
def side(n, f): return json.loads(subprocess.check_output(['git', 'show', ':%d:%s' % (n, f)]))
for f in sys.argv[1:]:
    base, ours, theirs = side(1, f), side(2, f), side(3, f)
    m = {}
    for k in sorted(set(ours) | set(theirs)):
        b, o, t = base.get(k), ours.get(k), theirs.get(k)
        m[k] = t if o == b or o is None else o
        if o != t and o != b and t != b and o and t: print(f, k, 'ours', o, 'theirs', t)
        if m[k] is None: del m[k]
    json.dump(m, open(f, 'w'), indent=1, sort_keys=True); open(f, 'a').write('\n')
