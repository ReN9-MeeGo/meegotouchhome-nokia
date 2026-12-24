#!/bin/sh
# Decompile units on a host that has Ghidra (default buildvm), results into build/decomp/.
#   tools/ghidra-remote.sh [unit-regex]      e.g. "^(wbsetting|moc_wbsetting)$"
# REMOTE=buildvm  RDIR=~/tel-ghidra-call-ui  GHIDRA=~/tools/ghidra_12.2_PUBLIC (on the remote)
set -e
REMOTE=${REMOTE:-buildvm}
RDIR=${RDIR:-tel-ghidra-call-ui}
GHIDRA=${GHIDRA:-tools/ghidra_12.2_PUBLIC}
HERE=$(cd "$(dirname "$0")/.." && pwd)
OUT=$HERE/build/decomp
mkdir -p "$OUT/in"
python3 - "$HERE" "$OUT/in" "${1:-.}" <<'EOF'
import json, re, sys
here, out, pat = sys.argv[1:4]
fi = json.load(open(here + "/tools/funcinfo.json"))
with open(out + "/names.txt", "w") as f:
    for a, d in fi.items():
        n = d.get("demangled", d["name"])
        n = n.split("(")[0] if not n.startswith("operator") else n
        n = re.sub(r"[^\w]", "_", n.replace("::", "__").replace("~", "D_"))
        f.write("%s %s\n" % (a, n))
with open(out + "/ranges.txt", "w") as f:
    for n, r in json.load(open(here + "/tools/units.json")).items():
        if re.search(pat, n):
            f.write("%s %x %x\n" % (n, r["start"], r["end"]))
EOF
RUN=out-$(date +%Y%m%d-%H%M%S)
ssh $REMOTE "mkdir -p $RDIR/$RUN $RDIR/proj"
ssh $REMOTE "test -f $RDIR/call-ui" || scp -q "$HERE/target/call-ui" $REMOTE:$RDIR/
scp -q "$OUT/in/names.txt" "$OUT/in/ranges.txt" "$HERE/tools/ghidra/DecompRanges.java" $REMOTE:$RDIR/
ssh $REMOTE "cd $RDIR && if [ -d proj/proj.rep ]; then A=\"-process call-ui -noanalysis\"; else A=\"-import call-ui -loader ElfLoader -loader-imagebase 0\"; fi; \
  ~/$GHIDRA/support/analyzeHeadless \$PWD/proj proj \$A -scriptPath \$PWD -postScript DecompRanges.java \$PWD/names.txt \$PWD/ranges.txt \$PWD/$RUN > run.log 2>&1; tail -3 run.log"
scp -q "$REMOTE:$RDIR/$RUN/*.c" "$OUT/"
python3 - "$OUT" <<'EOF'
import glob, re, sys
for fn in glob.glob(sys.argv[1] + "/*.c"):
    s = open(fn).read()
    s = re.sub(r"\n\s*do \{\n(\s*\w+ = \*[^\n]*\n)?\s*bVar\d+ = \(bool\)hasExclusiveAccess\([^\n]*\n\s*\} while \(!bVar\d+\);", "", s)
    s = re.sub(r"\n\s*\*\(?[^\n]*= \*?[^\n]*\+ -?1;\n", "\n", s)
    s = re.sub(r"\n\s*if \(\w+ \+ -1 == 0\) \{\n\s*(QString::free|qFree|QHashData::free_helper)\(([^\n]*)\);\n\s*\}", r"\n  /*deref \2*/", s)
    open(fn + "c", "w").write(s)
EOF
echo "decompiled into $OUT"
