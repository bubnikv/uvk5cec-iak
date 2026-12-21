# Usage: sizes2.sh "NAME SWITCHES(+ separated, or -) [make vars]" ...: prototype with HF_ switches on
export PATH=~/toolchains/xpack-arm-none-eabi-gcc-13.3.1-1.1/bin:$PATH; W=~/hf-si4732-proto
one() { local n=$1 sw=$2 d=$W/size_$1 x; shift 2; rm -rf ${W:?}/size_${n:?}; cp -r $W/proto $d; for x in ${sw//+/ }; do [ $x = - ] || sed -i "s/#define $x 0/#define $x 1/" $d/hf_cfg.h; done
 if make -C $d -j2 "$@" > $d/build.log 2>&1; then s=$(stat -c %s $d/firmware.bin); read -r t dat b _ < <(arm-none-eabi-size $d/firmware | tail -1); printf '%-18s flash %6d  free %6d  RAM %5d   %s %s\n' $n $s $((61440-s)) $((dat+b)) $sw "$*"; else printf '%-18s FAILED %s\n' $n "$(grep -m2 -E 'error|undefined' $d/build.log)"; fi; }
for x in "$@"; do one $x & done; wait
