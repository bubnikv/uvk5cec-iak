W=~/hf-si4732-proto; P=$(pwd)
go() { rm -rf ${W:?}/bug_$1 ${W:?}/trace_bug_$1; cp -r $W/proto $W/bug_$1; cp -r $W/trace_proto $W/trace_bug_$1; sed -i "$2" $W/bug_$1/cec_radio.c; cmp -s $W/proto/cec_radio.c $W/bug_$1/cec_radio.c && echo "bug $1 not applied"
 sed "s#trace_proto#trace_bug_$1#; s#proto/proto#proto/bug_$1#; s#for m in 2 3 4#for m in 4#" math.sh > math_$1.sh; echo "== planted $1: $(timeout 55 bash math_$1.sh | tail -1)"; }
go sign 's/- currentBFO - (NowMode/+ currentBFO - (NowMode/' & go limit 's/#define BFO_LIMIT 14000/#define BFO_LIMIT 33000/; s/#define GRID_KHZ  24/#define GRID_KHZ  60/' & go nocw 's/(NowMode == MODE_CW ? CW_Tone \* 10 : 0)/0/' & wait
