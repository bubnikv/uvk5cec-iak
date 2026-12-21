#!/bin/bash
# ui/menu.c: everything UI_DisplayMenu prints for each menu item, old against new.
. "$(dirname "$0")/../lib.sh"; . "$TESTS/link.sh"
N=${N:-100000}; W=$WORK/display; fresh display || exit 1; mkdir -p "$W/inc"; : > "$W/inc/ARMCM0.h"
build() { # NAME NEW_UI_MENU_C FLAGS
	local d=$W/$1 v src cf; mkdir -p "$d"
	for v in old new; do
		src=$WORK/old/ui/menu.c; [ $v = new ] && src=$2
		cf="-O0 -w $3 -I$W/inc -I$WORK/$v -iquote $WORK/$v/ui"
		cp "$src" "$d/ui_$v.c"
		gcc -c $cf -o "$d/ui_$v.o" "$d/ui_$v.c" && gcc -E $cf "$d/ui_$v.c" > "$d/ui_$v.i" &&
		gcc -c $cf -o "$d/app_$v.o" "$WORK/$v/app/menu.c" && gcc -E $cf "$WORK/$v/app/menu.c" > "$d/app_$v.i" &&
		gcc -c $cf -O2 -o "$d/h_$v.o" "$TESTS/display/harness.c" &&
		gcc -c $cf -o "$d/printf_$v.o" "$WORK/new/helper/tiny_printf.c" || return 1
	done
	link_with_stubs "$d" "$d/ui_old.o $d/app_old.o $d/h_old.o $d/printf_old.o" "$d/ui_new.o $d/app_new.o $d/h_new.o $d/printf_new.o"
}
one() {
	local rc=0 s
	build $1 "$WORK/new/ui/menu.c" "$(host_flags $1) $(extra_flags $1)" > "$W/$1.log" 2>&1 || { echo "FAIL  display $1: build, see $W/$1.log"; return 1; }
	for s in 1 2; do
		"$W/$1/run_old" $s $N > "$W/$1/o$s" & "$W/$1/run_new" $s $N > "$W/$1/n$s" &
	done; wait
	for s in 1 2; do
		same "display $1, seed $s" "$W/$1/o$s" "$W/$1/n$s" || rc=1
	done
	return $rc
}
bug() { # a planted bug may also crash the new side; that counts as noticed
	plant "$WORK/new/ui/menu.c" "$W/$1.c" "$2" && build $1 "$W/$1.c" "$(host_flags default)" > "$W/$1.log" 2>&1 || { echo "FAIL  display $1: build"; return 1; }
	"$W/$1/run_old" 1 20000 > "$W/$1/o"; { "$W/$1/run_new" 1 20000 > "$W/$1/n"; } 2>/dev/null
	caught "display, $1" "$W/$1/o" "$W/$1/n"
}
p=(); for c in default plain sstv all; do one $c & p+=($!); done
bug wrong_list_1 's/(MENU_BATTYP,\s*)MENU_VALUES_BATTYP/${1}MENU_VALUES_BAT_TXT/' & p+=($!)
bug wrong_list_2 's/(MENU_F2LONG,\s*)MENU_VALUES_SIDEFUNCTIONS/${1}MENU_VALUES_PTT_ID/' & p+=($!)
rc=0; for i in ${p[@]}; do wait $i || rc=1; done; exit $rc
