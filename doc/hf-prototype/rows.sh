P=$(dirname $(realpath $0)); cd $P; go() { HFDEFS="-DHF_TIGHT=1 $2" TAG=_$1 timeout 60 bash trace.sh proto >/dev/null; ROWS=/tmp/rows_$1 timeout 10 ~/hf-si4732-proto/trace_proto_$1/run_new "F:1500 UP" > /tmp/log_$1; }
go stock "" & go v1 "-DHF_V1SSB=1 -DHF_QUALITY=1" & go v1am "-DHF_V1SSB=1 -DHF_V1AM=1" & wait
cmp /tmp/rows_stock rows_stock.bin && echo "stock SSB patch: $(stat -c %s /tmp/rows_stock) bytes sent, identical"
cmp /tmp/rows_v1 rows_v1ssb.bin && echo "V1 SSB patch: $(stat -c %s /tmp/rows_v1) bytes sent, identical"
cat rows_v1am.bin rows_v1ssb.bin | cmp /tmp/rows_v1am - && echo "V1 AM then V1 SSB patch: identical"
grep "^F" -A2 /tmp/log_v1
