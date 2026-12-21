W=~/hf-si4732-proto; cd $(dirname $(realpath $0))
b() { TAG= timeout 50 bash trace_bug.sh $1 > $W/$1.tr 2>&1; tail -1 $W/$1.tr | grep -q '^built' || echo "$1: $(tail -2 $W/$1.tr)"; }
run() { echo; echo "=== $1   keys: $3"; timeout 10 $W/trace_$2/run_new "$3" -v 2>&1 | grep -v "audio disturbed\|^(start)" | tail -$4; }
run "agc slow" idea_agcspeed "F:1500 MENU MENU SIDE1 SIDE1 SIDE1 SIDE1 SIDE1 SIDE1" 14
