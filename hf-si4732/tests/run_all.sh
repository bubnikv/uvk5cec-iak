#!/bin/bash
# Usage: tests/run_all.sh [GIT_REVISION]
# Compares the working tree with GIT_REVISION (default: the source before the memory
# optimization). N=... sets the number of cases per run. See README.md.
. "$(dirname "$0")/lib.sh"
BASE=${1:-f17c0a5}
copy_tree new & a=$!; base_tree old "$BASE" & b=$!
wait $a && wait $b || { echo "FAIL  could not prepare the source trees"; exit 1; }
# the firmware gives the real size of every variable, for the generated stubs
make -C "$WORK/new" -j8 > "$WORK/firmware.log" 2>&1 || { echo "FAIL  firmware build, see $WORK/firmware.log"; exit 1; }
arm-none-eabi-nm -S "$WORK/new/firmware" | awk 'NF==4 {print $4, $2}' > "$WORK/sizes.txt"
echo "working tree against $(git_repo log -1 --format='%h %s' "$BASE")"
p=(); for t in settings menu display i2c div sprintf; do bash "$TESTS/$t/run.sh" & p+=($!); done
rc=0; for i in ${p[@]}; do wait $i || rc=1; done
[ $rc = 0 ] && echo "ALL OK" || echo "SOME TESTS FAILED"
exit $rc
