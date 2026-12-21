# Writes patch_tight.h (length, 4 bytes of metadata, payload without padding) and the raw 8-byte rows for checking
import sys; sys.path.insert(0, sys.argv[1])
import os; os.chdir(sys.argv[1])
from patchtool import *
out=sys.argv[2]
pk,idx=ours(); stock=raw(pk,idx,0); O=frame(stock); v=load('patches/patches/v1/patch_ssb_continuous.bin'); V=frame(v); a=load('patches/patches/v1/patch_am_continuous.bin'); A=frame(a)
assert V[:54]==O[:54] and O[54][0]==0 and V[75][0]==0 and len(V)==76
def enc(B):
    r=b''
    for n,m,p in B: r+=(bytes([n]) if n<128 else bytes([0x80|n>>8,n&255]))+m+p[:n]
    return r
arr={'patch_ssb_common':O[:54],'patch_ssb_extra':V[54:76],'patch_ssb_end':O[54:],'patch_am':A}
with open(out+'/patch_tight.h','w',newline='\n') as f:
    for k,B in arr.items():
        e=enc(B); print(k,len(e)); f.write('static const uint8_t %s[%d] = {\n%s};\n'%(k,len(e),''.join('\t'+','.join('0x%02X'%x for x in e[i:i+16])+',\n' for i in range(0,len(e),16))))
for n,b in (('stock',stock),('v1ssb',v),('v1am',a)): open(out+'/rows_'+n+'.bin','wb').write(b)
