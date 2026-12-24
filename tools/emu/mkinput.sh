#!/bin/sh
# mkinput.sh REPO TARGET OURS OUTDIR: collect the four input files of one repo.
# Run it after a full build (make app | exe | lib), on the machine that has the repo.
set -e
TC=${TC:-$HOME/QtSDK/Madde/toolchains/arm-2009q3-67-arm-none-linux-gnueabi-x86_64-unknown-linux-gnu/arm-2009q3-67/bin/arm-none-linux-gnueabi-}
mkdir -p "$4"
cp -f "$1/$2" "$4/target.elf"
cp -f "$1/$3" "$4/ours.elf"
cp -f "$1/tools/funcinfo.json" "$4/funcinfo.json"
"${TC}nm" "$1"/build/base/*.o | awk 'NF==3 && $2=="T"{print $3}' | sort -u > "$4/strong.txt"
chmod u+w "$4"/*
