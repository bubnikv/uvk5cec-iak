# Usage: sizes.sh "NAME TREE [VAR=value]" ... in parallel
export PATH=~/toolchains/xpack-arm-none-eabi-gcc-13.3.1-1.1/bin:$PATH; W=~/hf-si4732-proto
one() { local n=$1 t=$2 d=$W/size_$1; shift 2; rm -rf ${W:?}/size_${n:?}; cp -r $W/$t $d
 if make -C $d -j3 "$@" > $d/build.log 2>&1; then s=$(stat -c %s $d/firmware.bin); read -r t dat b _ < <(arm-none-eabi-size $d/firmware | tail -1); printf '%-22s flash %6d  free %6d  RAM %5d\n' $n $s $((61440-s)) $((dat+b)); else printf '%-22s FAILED %s\n' $n "$(grep -m2 -E 'error|undefined' $d/build.log)"; fi; }
for x in "$@"; do one $x & done; wait
