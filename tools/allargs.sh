#!/bin/bash
# args.py of every function of a unit: allargs.sh unit [ctor|rest]
python3 tools/sq.py $1 | grep '^// == ' | grep -v 'clone\|template' | awk '{print $3}' | while read a; do python3 tools/args.py $1 $a; done | grep -v "fromAscii\|operator new\|^$\|QString::operator\|removeGuard\|addGuard\|changeGuard\|MViewCreator"
