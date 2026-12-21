#!/bin/bash
# helper/aeabi_div.c against the PC's own / and %.
. "$(dirname "$0")/../lib.sh"
W=$WORK/div; fresh div || exit 1
gcc -O2 -w -I"$WORK/new" -o "$W/run" "$TESTS/div/test_div.c" && r=$("$W/run") && echo "ok    division: $r" || { echo "FAIL  division: $r"; exit 1; }
