#!/bin/bash
# Usage: tests/symdiff.sh NAME_A NAME_B - symbols whose size differs between two size.sh builds (B - A)
. "$(dirname "$0")/lib.sh"
sym() {
	arm-none-eabi-nm -S --radix=d "$WORK/size_$1/firmware" | awk 'NF==4 && $3 ~ /[tTrRdD]/ {print $4, $2 + 0}' |
		sed -E 's/\.(lto_priv|constprop|isra|part)\.[0-9]+//g' |
		awk '{a[$1] += $2} END {for (k in a) print k, a[k]}' | sort
}
join -a1 -a2 -e0 -o 0,1.2,2.2 <(sym "$1") <(sym "$2") | awk '$2 != $3 {print $3 - $2, $0}' | sort -rn |
	awk '{s += $1; print} END {print "sum", s + 0}'
