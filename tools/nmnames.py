import json, collections, subprocess, sys
# nm.py obj addr=Class::method ... : name target addresses after symbols in our object
obj = sys.argv[1]
out = subprocess.run(["nm", obj], capture_output=True, text=True).stdout.split("\n")
syms = [l.split()[-1] for l in out if l.strip()]
dem = subprocess.run(["c++filt"], input="\n".join(syms), capture_output=True, text=True).stdout.split("\n")
p = "tools/manual_names.json"
m = json.load(open(p), object_pairs_hook=collections.OrderedDict)
for arg in sys.argv[2:]:
    a, want = arg.split("=")
    hits = [s for s, d in zip(syms, dem) if (d.startswith(want + "(") or d == want) and "::__FUNCTION__" not in d]
    if len(hits) != 1:
        print("??", a, want, hits); continue
    m[a.zfill(8)] = hits[0]
json.dump(m, open(p, "w"), indent=1)
