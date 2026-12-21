export PATH=~/toolchains/xpack-arm-none-eabi-gcc-13.3.1-1.1/bin:$PATH; W=~/hf-si4732-proto; P=$(dirname $(realpath $0))
one() { local n=$1 ideas=$2 d=$W/pack_$1; shift 2; rm -rf ${W:?}/pack_${n:?}; cp -r $W/proto $d; sed -i "s/#define HF_TIGHT 0/#define HF_TIGHT 1/;s/#define HF_QUALITY 0/#define HF_QUALITY 1/" $d/hf_cfg.h; [ "$V1" ] && sed -i "s/#define HF_V1SSB 0/#define HF_V1SSB 1/" $d/hf_cfg.h
 python3 -I $P/ideas.py $d ${ideas//+/ } 2> $d/py.log || { printf '%-10s PATCH %s\n' $n "$(tail -1 $d/py.log | cut -c1-150)"; return; }
 make -C $d -j2 "$@" > $d/build.log 2>&1 && { s=$(stat -c %s $d/firmware.bin); printf '%-10s flash %6d  free %6d   %s  %s\n' $n $s $((61440-s)) $ideas "$*"; } || printf '%-10s FAILED %s\n' $n "$(grep -m3 -E 'error|undefined' $d/build.log | cut -c1-200)"; }
B=fixes+firstdigit+nohang+antcap+bksleep+cwpitch
C=$B+fm50+step9+ppm
one allAM0 $C+sync+battery+seek+agcspeed+memch+squelch ENABLE_AM_FIX=0 &
V1=1 one v1list $C+sync+battery+seek+agcspeed+memch+squelch ENABLE_AM_FIX=0 ENABLE_RSSI_BAR=0 ENABLE_AUDIO_BAR=0 ENABLE_SCAN_RANGES=0 ENABLE_F_CAL_MENU=0 & wait
