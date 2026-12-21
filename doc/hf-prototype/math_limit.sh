d=~/hf-si4732-proto/trace_bug_limit; W=~/hf-si4732-proto/bug_limit; . /mnt/c/data/src/uvk5cec-iak/hf-si4732/tests/lib.sh; WORK=~/hf-si4732-proto
cf="-O2 -w -fno-builtin-printf -Dsprintf=fw_sprintf -Dsnprintf=fw_snprintf -funsigned-char $(host_flags default) -I$d/inc -I$W -iquote $W"
gcc -c $cf -o $d/math.o $(dirname $0)/math.c && grep -v "KEYBOARD_Poll\|EEPROM_\|SYSTEM_Delay" $d/stubs.c > $d/ms.c
printf 'gFrameBuffer 400\ngStatusLine 80\n' > $d/sz; gcc -c $cf -O2 -o $d/si2.o $W/driver/cec_si4735.c
s=$(comm -23 <(nm -u $d/math.o $d/si2.o $d/printf.o | awk 'NF==2&&$1=="U"{print $2}'|sort -u) <(nm --defined-only $d/math.o $d/si2.o $d/printf.o | awk 'NF==3{print $3}'|sort -u) | grep -v '^_\|^mem\|^str[a-z]*$\|^printf$\|^puts$\|^putchar$\|^mmap$\|^s\?rand$\|^atoi$\|^strtol$\|^abs$')
gcc -E $cf $(dirname $0)/math.c > $d/all.txt; python3 $TESTS/gen_stubs.py $d/all.txt $d/ms.c $d/sz $s && gcc -c -w -o $d/ms.o $d/ms.c && gcc -no-pie -o $d/math $d/math.o $d/si2.o $d/printf.o $d/ms.o || exit 1
for m in 4; do timeout 50 $d/math $m & done; wait
