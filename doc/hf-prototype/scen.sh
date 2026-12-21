r=~/hf-si4732-proto/trace_$1/run_new
echo "=== AM"; timeout 10 $r "UP MENU MENU SIDE1 MENU SIDE1" -v
echo "=== SSB"; timeout 10 $r "F:1500 UP 1 MENU MENU MENU SIDE1 UP:2000 1:2000" -v | sed -n '/F for/,$p' | awk '/for 2000/{q=1} !(q&&/^      \+/)'
