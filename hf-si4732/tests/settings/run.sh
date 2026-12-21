#!/bin/bash
# settings.c: load and save against a simulated EEPROM, old against new.
. "$(dirname "$0")/../lib.sh"
N=${N:-20000}; W=$WORK/settings; fresh settings || exit 1
build() { # TREE SETTINGS_C OUT FLAGS
	gcc -O1 -w $4 -I"$WORK/$1" -o "$W/$3" "$TESTS/settings/harness.c" "$2" "$WORK/$1/misc.c" "$TESTS/settings/stubs.c"
}
one() {
	local f m rc=0; f=$(host_flags $1)
	build old "$WORK/old/settings.c" old_$1 "$f" && build new "$WORK/new/settings.c" new_$1 "$f" || { echo "FAIL  settings $1: build"; return 1; }
	"$W/old_$1" 0 1 1 | grep -q . || { echo "FAIL  settings $1: no output"; return 1; }
	for m in 0 1 2; do	# the images are large: compare them as they are produced
		if cmp -s <("$W/old_$1" $m 1 $N) <("$W/new_$1" $m 1 $N); then echo "ok    settings $1, mode $m: $N cases identical"
		else echo "FAIL  settings $1, mode $m: output differs"; rc=1; fi
	done
	return $rc
}
bug() { # NAME PERL MODE
	local f; f=$(host_flags default)
	plant "$WORK/new/settings.c" "$W/$1.c" "$2" && build new "$W/$1.c" $1 "$f" && build old "$WORK/old/settings.c" ref_$1 "$f" || { echo "FAIL  settings $1: build"; return 1; }
	"$W/ref_$1" $3 1 1000 > "$W/$1.o"; "$W/$1" $3 1 1000 > "$W/$1.n"
	caught "settings, $1" "$W/$1.o" "$W/$1.n"
}
CFG="default plain vox noaa dtmf all"
# older revisions have no switches for the CW key types, so they differ there on purpose
grep -q ENABLE_CEC_CW_EXTKEY "$WORK/old/settings.c" && CFG="$CFG cwnoext cwnokp"
p=(); for c in $CFG; do one $c & p+=($!); done
bug wrong_limit 's/(SQUELCH_LEVEL,\s*)10/${1}9/' 0 & p+=($!)
bug missing_save 's/State\[6\] = gEeprom\.AUTO_KEYPAD_LOCK;//' 2 & p+=($!)
rc=0; for i in ${p[@]}; do wait $i || rc=1; done; exit $rc
