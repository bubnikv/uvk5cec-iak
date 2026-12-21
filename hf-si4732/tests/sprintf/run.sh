#!/bin/bash
# helper/tiny_printf.c against external/printf: text, terminator and return value.
. "$(dirname "$0")/../lib.sh"
fresh sprintf && cd "$WORK/sprintf" || exit 1
python3 "$TESTS/sprintf/gen_printf_test.py" "$WORK/new" cases.c > gen.log &&
gcc -O1 -w -DPRINTF_INCLUDE_CONFIG_H -I"$WORK/new" -c "$WORK/new/external/printf/printf.c" -o ref.o &&
gcc -O1 -w -Dsprintf_=tiny_sprintf_ -I"$WORK/new" -c "$WORK/new/helper/tiny_printf.c" -o tiny.o &&
gcc -O0 -w -c cases.c -o cases.o && gcc cases.o ref.o tiny.o -o run || { echo "FAIL  sprintf: build"; exit 1; }
r=$(./run) && echo "ok    sprintf: $r" || { echo "FAIL  sprintf: $r"; exit 1; }
