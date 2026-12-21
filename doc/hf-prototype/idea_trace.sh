W=~/hf-si4732-proto; cd $(dirname $(realpath $0))
b() { TAG= timeout 50 bash trace_bug.sh $1 > $W/$1.tr 2>&1; tail -1 $W/$1.tr | grep -q '^built' || { echo "$1: $(tail -2 $W/$1.tr)"; }; }
for i in idea_fixes idea_firstdigit idea_sync idea_antcap; do b $i & done; wait
for i in idea_agcspeed idea_seek idea_cwpitch idea_cwside; do b $i & done; wait
run() { echo; echo "=== $1   keys: $3"; timeout 10 $W/trace_$2/run_new "$3" $5 2>&1 | grep -v "audio disturbed\|^(start)" | tail -$4; }
run "fixes: side key in FM"            idea_fixes "F SIDE1 UP" 3
run "fixes: band list in FM"           idea_fixes "F 0 EXIT EXIT" 8
run "fixes: 99999 on the keypad"       idea_fixes "2 9 9 9 9 9 UP" 2
run "first digit counts: 1 is BFO, so 0 7 -> 2 1 0 7 4"  idea_firstdigit "2 1 0 7 4 UP" 2
run "sync: AM > USB > CW > SAM, UP"    idea_sync "F:1500 F F UP UP" 34 -v
run "antcap: keypad 00.954, 01.810"    idea_antcap "2 0 0 9 5 4 2 0 1 8 1 0" 12 -v
run "agc: slow"                        idea_agcspeed "F:1500 MENU MENU SIDE1 SIDE1" 26 -v
run "cw 0.5k filter pitch"             idea_cwpitch "F:1500 F F MENU MENU MENU SIDE1 SIDE2" 14 -v
