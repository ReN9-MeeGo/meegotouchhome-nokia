#!/bin/bash
# header names, pair names, rescan, report
for u in "$@"; do make build/base/$u.o >build/log.$u 2>&1 || grep -E "error" build/log.$u | cut -c1-260 | head -15; done
python3 tools/hdrnames.py "$@" | grep -v '^declared'
make -s rescan
for u in "$@"; do python3 tools/pairnames.py $u --apply --size --min ${MIN:-0.9} | grep -v '^wrote\|QString::~QString\|^1.00' | cut -c1-170; done
make -s rescan
python3 tools/quickreport.py -v $(printf '=%s ' "$@") | cut -c1-170
