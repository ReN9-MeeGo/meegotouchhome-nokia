#!/bin/sh
# Decompile every unit of tools/units.json with Ghidra (headless), functions named
# from tools/funcinfo.json. Output: build/ghidra/<unit>.c, plus <unit>.cc with the
# atomic refcount loops of QString/QList/QHash removed (much shorter to read).
#
#   GHIDRA=~/tools/ghidra_12.2_PUBLIC tools/ghidra.sh
#
# Runs wherever Ghidra is installed; copy the binary and tools/*.json there first.
# The executable is a PIE: it must be imported at image base 0 (Ghidra's default
# for ET_DYN on ARM is 0x10000, which shifts every address).
set -e
GHIDRA=${GHIDRA:-$HOME/tools/ghidra_12.2_PUBLIC}
HERE=$(cd "$(dirname "$0")/.." && pwd)
BIN=$HERE/$(python3 -c 'import sys; sys.path.insert(0, "'"$HERE"'/tools"); import project; print(project.BINARY)')
OUT=$HERE/build/ghidra
mkdir -p "$OUT/proj"
python3 - "$HERE" "$OUT" <<'EOF'
import json, re, sys
here, out = sys.argv[1:3]
fi = json.load(open(here + '/tools/funcinfo.json'))
with open(out + '/names.txt', 'w') as f:
    for a, d in fi.items():
        n = d.get('demangled', d['name'])
        n = n.split('(')[0] if not n.startswith('operator') else n
        n = re.sub(r'[^\w]', '_', n.replace('::', '__').replace('~', 'D_'))
        f.write('%s %s\n' % (a, n))
with open(out + '/ranges.txt', 'w') as f:
    for n, r in json.load(open(here + '/tools/units.json')).items():
        f.write('%s %x %x\n' % (n, r['start'], r['end']))
EOF
"$GHIDRA/support/analyzeHeadless" "$OUT/proj" proj -import "$BIN" -overwrite \
    -loader ElfLoader -loader-imagebase 0 -scriptPath "$HERE/tools/ghidra" \
    -postScript DecompRanges.java "$OUT/names.txt" "$OUT/ranges.txt" "$OUT" > "$OUT/run.log" 2>&1
python3 - "$OUT" <<'EOF'
import glob, re, sys
for fn in glob.glob(sys.argv[1] + '/*.c'):
    s = open(fn).read()
    s = re.sub(r'\n\s*do \{\n(\s*\w+ = \*[^\n]*\n)?\s*bVar\d+ = \(bool\)hasExclusiveAccess\([^\n]*\n\s*\} while \(!bVar\d+\);', '', s)
    s = re.sub(r'\n\s*\*\(?[^\n]*= \*?[^\n]*\+ -?1;\n', '\n', s)
    s = re.sub(r'\n\s*if \(\w+ \+ -1 == 0\) \{\n\s*(QString::free|qFree|QHashData::free_helper)\(([^\n]*)\);\n\s*\}',
               r'\n  /*deref \2*/', s)
    open(fn + 'c', 'w').write(s)
EOF
echo "decompiled into $OUT"
