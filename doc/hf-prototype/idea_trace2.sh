W=~/hf-si4732-proto; cd $(dirname $(realpath $0))
b() { TAG= timeout 50 bash trace_bug.sh $1 > $W/$1.tr 2>&1; tail -1 $W/$1.tr | grep -q '^built' || echo "$1: $(tail -2 $W/$1.tr)"; }
for i in idea_seek idea_cwside idea_battery idea_memch idea_autoatt idea_squelch; do b $i & done; wait
run() { echo; echo "=== $1   keys: $3"; timeout 10 $W/trace_$2/run_new "$3" -v 2>&1 | grep -v "audio disturbed\|^(start)" | tail -$4; }
run "agc slow" idea_agcspeed "F:1500 MENU MENU SIDE2 SIDE2" 16
run "cw pitch" idea_cwpitch "F:1500 F MENU MENU MENU SIDE2 SIDE1" 14
run "cwr" idea_cwside "F:1500 F F" 20
run "seek" idea_seek "STAR:1500 UP" 14
run "att" idea_autoatt "UP" 5
run "memch" idea_memch "MENU:1500" 5
run "UP at edge" idea_fixes "2 2 9 9 9 5 UP UP" 6
