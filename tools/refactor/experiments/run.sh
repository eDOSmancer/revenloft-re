#!/bin/sh
# Build the scratch tree $1 and compare it with the reference build of tree $2 (objects, images).
# usage: run.sh SCRATCH_TREE REFERENCE_TREE        (one DOSBox-X job at a time)
# A program is compared only if this run linked it (its SHA-1 line is in the build output).
S=$1; R=$2; T=$(dirname "$0")/..
if pgrep -x dosbox-x >/dev/null; then echo "dosbox-x is running"; exit 2; fi
LOG=$(cd "$S" && for P in CODE.1 CODE.2; do timeout 230 python3 tools/build.py $P 2>&1 | tail -12; done)
echo "$LOG"
for P in 1 2; do
  if echo "$LOG" | grep -q "CODE.$P  [0-9]* bytes"; then
    echo "== CODE.$P objects"; python3 "$T/objdiff.py" "$R/build/CODE$P/cc" "$S/build/CODE$P/cc"
    python3 "$T/lediff.py" "$R/build/CODE.$P" "$R/build/CODE$P/link/CODE.MAP" "$S/build/CODE.$P" "$S/build/CODE$P/link/CODE.MAP"
  else echo "== CODE.$P: NOT BUILT"; fi
done
