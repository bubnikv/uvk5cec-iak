import re
def frame(b):
    i=0;out=[]
    while i<len(b):
        r=b[i:i+8]; assert r[0]==0x15,(i,r.hex()); n=r[2]<<8|r[3]; rows=(n+6)//7
        assert all(b[i+8+8*k]==0x16 for k in range(rows))
        out.append((n,bytes(r[4:8]),b''.join(b[i+8+8*k+1:i+16+8*k] for k in range(rows)))); i+=8+8*rows
    return out
def ours():
    s=open('C:/data/src/uvk5cec-iak/hf-si4732/driver/patch_ssb_compressed.h',encoding='latin-1').read()
    s=re.sub(r'//[^\n]*','',re.sub(r'/\*.*?\*/','',s,flags=re.S))
    def arr(name):
        m=re.search(name+r'\s*\[\s*\]\s*(?:PROGMEM)?\s*=\s*\{(.*?)\}',s,re.S); return [int(x,0) for x in re.findall(r'0x[0-9A-Fa-f]+|\d+',m.group(1))]
    pk=bytes(arr('ssb_patch_content')); idx=arr('cmd_0x15'); return pk,idx
def raw(pk,idx,base): return b''.join(bytes([0x15 if k+base in idx else 0x16])+pk[7*k:7*k+7] for k in range(len(pk)//7))
def load(f): return open(f,'rb').read()
