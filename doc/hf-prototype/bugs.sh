r=~/hf-si4732-proto/trace_newbugbug/run_new
run() { echo; echo "=== $1   keys: $2"; timeout 10 $r "$2" 2>&1 | tail -${3:-14}; }
run "side key in FM"                         "F SIDE1 UP" 8 &
wait
run "band list in FM, then EXIT, then leave" "F 0 EXIT EXIT" 14
run "UP at the band edge, 1 MHz steps"       "SIDE1 STAR STAR STAR" 6
run "keypad entry 99999 in AM"               "2 9 9 9 9 9 UP" 12
run "keypad entry 00050 in AM"               "2 0 0 0 5 0" 10
run "FM: BW, ATT keys"                       "F MENU MENU" 6
