#!/bin/sh
# Decompile units on a host that has Ghidra (default buildvm) into build/decomp/; then
# tools/decompfix.py writes the readable copies to decomp/.
#   tools/ghidra-remote.sh [unit-regex]      e.g. "^(date|moc_date)$"
# REMOTE=buildvm  RDIR=home-ghidra  GHIDRA=tools/ghidra_12.2_PUBLIC (on the remote)
# The binary is an ET_EXEC: Ghidra keeps its addresses, no image base option.
set -e
REMOTE=${REMOTE:-buildvm}
RDIR=${RDIR:-home-ghidra}
GHIDRA=${GHIDRA:-tools/ghidra_12.2_PUBLIC}
HERE=$(cd "$(dirname "$0")/.." && pwd)
BIN=${BIN:-meegotouchhome}
OUT=$HERE/build/decomp
mkdir -p "$OUT/in"
python3 - "$HERE" "$OUT/in" "${1:-.}" <<'EOF'
import json, re, subprocess, sys
here, out, pat = sys.argv[1:4]
sys.path.insert(0, here + "/tools")
from gen_target import data_symbols
fi = json.load(open(here + "/tools/funcinfo.json"))
ds = data_symbols(here + "/tools")
dem = subprocess.run(["c++filt"], input="\n".join(x[2] for x in ds), capture_output=True, text=True).stdout.split("\n")
clean = lambda n: re.sub(r"[^\w]", "_", n.replace("::", "__").replace("~", "D_"))
with open(out + "/names.txt", "w") as f:
    for a, d in fi.items():
        n = d.get("demangled", d["name"])
        f.write("%s %s\n" % (a, clean(n.split("(")[0] if "operator()" not in n else n)))
    for (a, e, n), d in zip(ds, dem):
        f.write("%x =%s\n" % (a, clean(d.replace("vtable for ", "vtable_").replace("typeinfo for ", "typeinfo_"))))
with open(out + "/ranges.txt", "w") as f:
    for n, r in json.load(open(here + "/tools/units.json")).items():
        if re.search(pat, n):
            f.write("%s %x %x\n" % (n, r["start"], r["end"]))
EOF
RUN=out-$(date +%Y%m%d-%H%M%S)
ssh $REMOTE "mkdir -p $RDIR/$RUN $RDIR/proj"
ssh $REMOTE "test -f $RDIR/$BIN" || scp -q "$HERE/target/$BIN" $REMOTE:$RDIR/
scp -q "$OUT/in/names.txt" "$OUT/in/ranges.txt" "$HERE/tools/ghidra/DecompRanges.java" $REMOTE:$RDIR/
ssh $REMOTE "cd $RDIR && if [ -d proj/$BIN.rep ]; then A=\"-process $BIN -noanalysis\"; else A=\"-import $BIN -loader ElfLoader\"; fi; \
  ~/$GHIDRA/support/analyzeHeadless \$PWD/proj $BIN \$A -scriptPath \$PWD -postScript DecompRanges.java \$PWD/names.txt \$PWD/ranges.txt \$PWD/$RUN > run-$BIN.log 2>&1; tail -3 run-$BIN.log"
scp -q "$REMOTE:$RDIR/$RUN/*.c" "$OUT/"
echo "decompiled into $OUT"
