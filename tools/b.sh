#!/bin/bash
# build units quietly, report, show real diffs of the differing functions (NOD=1: do not)
for u in "$@"; do
 make build/base/$u.o >build/log.$u 2>&1 || true
 grep -E 'error|warning: (unused|no return|control|.*uninit|.*reorder)|Error' build/log.$u | grep -v '^/home.*g++' | sed 's/^\S*MeeGo\/call-ui-agentB\///' | cut -c1-260 | head -${N:-15}
done
python3 tools/quickreport.py -v $(printf '=%s ' "$@") | cut -c1-170
python3 tools/litcheck.py "$@"
