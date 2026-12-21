# makes ~/hf-si4732-proto/proto from the scratch copy "new"
W=~/hf-si4732-proto; P=$(dirname $(realpath $0)); mkdir -p $W/proto && rm -rf ${W:?}/proto && cp -r $W/new $W/proto && python3 -I $P/proto.py $W/proto && cp $P/patch_tight.h $W/proto/
sed -i '/^all:/i CFLAGS += $(HFDEFS)' $W/proto/Makefile; grep -c HFDEFS $W/proto/Makefile
