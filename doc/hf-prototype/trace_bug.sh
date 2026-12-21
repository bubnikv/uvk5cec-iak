# Usage: trace.sh TREE OUT_DIR   (TREE: a fixed-up copy of hf-si4732)
. /mnt/c/data/src/uvk5cec-iak/hf-si4732/tests/lib.sh; . $TESTS/link.sh; WORK=~/hf-si4732-proto; mkdir -p $WORK
[ "$1" = new ] && [ -z "$TAG" ] && { copy_tree new && sed -i "/^void CEC_Radio_DrawScreen/,/tmpBuff/ s/tmpBuff\[16\]/tmpBuff[32]/" $WORK/new/cec_radio.c || exit 1; }
n=$1$TAG; d=$WORK/trace_$n; fresh trace_$n; mkdir -p $d/inc; : > $d/inc/ARMCM0.h
F="$(cd $WORK && WORK=$WORK host_flags default) $HFDEFS"; cf="${SAN:--fno-stack-protector} -fno-builtin -Dsprintf=fw_sprintf -Dsnprintf=fw_snprintf -Dprintf=fw_printf -Dprintf_=fw_printf_ -O1 -g -w -funsigned-char $F -I$d/inc -I$WORK/$1 -iquote $WORK/$1"
for f in cec_radio driver/cec_si4735; do o=$(basename $f); gcc -c $cf -o $d/$o.o $WORK/$1/$f.c && gcc -E $cf $WORK/$1/$f.c > $d/$o.i || exit 1; done
gcc -c $cf -o $d/printf.o $WORK/$1/helper/tiny_printf.c && gcc -c -O1 -w -o $d/trace.o $(dirname $0)/trace_bug.c || exit 1
printf 'gFrameBuffer 400\ngStatusLine 80\ngEeprom 400\n' > $WORK/sizes.txt
fw="$d/cec_radio.o $d/cec_si4735.o $d/printf.o"
syms=$(comm -23 <(nm -u $fw | awk 'NF==2 && $1=="U"{print $2}' | sort -u) <(nm --defined-only $fw $d/trace.o | awk 'NF==3{print $3}' | sort -u) | grep -v '^_\|^mem\|^str[a-z]*$')
cat $d/*.i > $d/all.txt
python3 $TESTS/gen_stubs.py $d/all.txt $d/stubs.c $WORK/sizes.txt $syms && gcc -c -w -o $d/stubs.o $d/stubs.c && gcc ${SAN%%-fno-omit*} -no-pie -o $d/run_new $fw $d/trace.o $d/stubs.o || exit 1
echo built $1, stubs: $(echo $syms | wc -w)
