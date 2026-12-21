export TAG=_san SAN="-fsanitize=address -fno-omit-frame-pointer"; timeout 60 bash trace.sh $1 || exit 1
ASAN_OPTIONS=halt_on_error=0:detect_leaks=0 timeout 20 ~/hf-si4732-proto/trace_$1_san/run_new "UP" 2>&1 | grep -v "^  *#[4-9]\|^  0x\|^=>" | head -40
