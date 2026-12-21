#!/bin/bash
# Usage: tests/size.sh "NAME [VAR=value ...]" ...
# Builds the working tree once per argument, in parallel, and prints the sizes. Example:
#   tests/size.sh "default" "noam ENABLE_AM_FIX=0"
. "$(dirname "$0")/lib.sh"
one() {
	local n=$1 d=$WORK/size_$1 s t dat b; shift
	copy_tree "size_$n" || return 1
	if make -C "$d" -j2 "$@" > "$d/build.log" 2>&1; then
		s=$(stat -c %s "$d/firmware.bin"); read -r t dat b _ < <(arm-none-eabi-size "$d/firmware" | tail -1)
		printf '%-24s flash %6d  free %6d  RAM %5d\n' $n $s $((61440 - s)) $((dat + b))
	else
		printf '%-24s FAILED: %s\n' $n "$(grep -m1 -E 'undefined reference|error' "$d/build.log")"
	fi
}
for spec in "$@"; do one $spec & done; wait
