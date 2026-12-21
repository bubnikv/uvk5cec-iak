# Usage: sizes3.sh "IDEA+IDEA [make vars]" ...: full default build of the stage 1 prototype plus ideas
export PATH=~/toolchains/xpack-arm-none-eabi-gcc-13.3.1-1.1/bin:$PATH; W=~/hf-si4732-proto; P=$(dirname $(realpath $0))
one() { local n=$1 d=$W/idea_$1; shift; rm -rf ${W:?}/idea_${n:?}; cp -r $W/proto $d; sed -i "s/#define HF_TIGHT 0/#define HF_TIGHT 1/;s/#define HF_QUALITY 0/#define HF_QUALITY 1/" $d/hf_cfg.h
 [ $n = none ] || python3 -I $P/ideas.py $d ${n//+/ } 2> $d/py.log || { printf '%-12s PATCH %s\n' $n "$(tail -1 $d/py.log | cut -c1-150)"; return; }
 if make -C $d -j2 "$@" > $d/build.log 2>&1; then s=$(stat -c %s $d/firmware.bin); read -r t dat b _ < <(arm-none-eabi-size $d/firmware | tail -1); printf '%-12s flash %6d  cost %5d  RAM %5d\n' $n $s $((s-61348)) $((dat+b)); else printf '%-12s FAILED %s\n' $n "$(grep -m3 -E 'error|undefined' $d/build.log | cut -c1-200)"; fi; }
for x in "$@"; do one $x & done; wait
