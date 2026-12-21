#!/bin/bash
# app/menu.c: MENU_ShowCurrentSetting and MENU_AcceptSetting, old against new.
. "$(dirname "$0")/../lib.sh"; . "$TESTS/link.sh"
N=${N:-200000}; W=$WORK/menu; fresh menu || exit 1; mkdir -p "$W/inc"; : > "$W/inc/ARMCM0.h"
build() { # NAME NEW_MENU_C FLAGS
	local d=$W/$1 v src cf; mkdir -p "$d"
	for v in old new; do
		src=$WORK/old/app/menu.c; [ $v = new ] && src=$2
		cf="-O0 -w $3 -I$W/inc -I$WORK/$v -iquote $WORK/$v/app"
		cp "$src" "$d/$v.c"
		gcc -c $cf -o "$d/$v.o" "$d/$v.c" && gcc -E $cf "$d/$v.c" > "$d/$v.i" &&
		gcc -c $cf -O2 -o "$d/h_$v.o" "$TESTS/menu/harness.c" || return 1
	done
	link_with_stubs "$d" "$d/old.o $d/h_old.o" "$d/new.o $d/h_new.o"
}
one() {
	local rc=0 s
	build $1 "$WORK/new/app/menu.c" "$(host_flags $1) $(extra_flags $1)" > "$W/$1.log" 2>&1 || { echo "FAIL  menu $1: build, see $W/$1.log"; return 1; }
	for s in 1 2; do
		"$W/$1/run_old" $s $N > "$W/$1/o$s" & "$W/$1/run_new" $s $N > "$W/$1/n$s" &
	done; wait
	for s in 1 2; do
		same "menu $1, seed $s" "$W/$1/o$s" "$W/$1/n$s" || rc=1
	done
	return $rc
}
bug() {
	plant "$WORK/new/app/menu.c" "$W/$1.c" "$2" && build $1 "$W/$1.c" "$(host_flags default)" > "$W/$1.log" 2>&1 || { echo "FAIL  menu $1: build"; return 1; }
	"$W/$1/run_old" 1 20000 > "$W/$1/o"; "$W/$1/run_new" 1 20000 > "$W/$1/n"
	caught "menu, $1" "$W/$1/o" "$W/$1/n"
}
p=(); for c in default plain sstv all; do one $c & p+=($!); done
bug swapped_items 's/MENU_BYTE\(gEeprom\.BATTERY_SAVE\)(.*?)MENU_BYTE\(gEeprom\.TX_TIMEOUT_TIMER\)/MENU_BYTE(gEeprom.TX_TIMEOUT_TIMER)$1MENU_BYTE(gEeprom.BATTERY_SAVE)/s' & p+=($!)
bug wrong_save_request 's/gRequestSaveChannel = 1/gRequestSaveChannel = 2/g' & p+=($!)
rc=0; for i in ${p[@]}; do wait $i || rc=1; done; exit $rc
