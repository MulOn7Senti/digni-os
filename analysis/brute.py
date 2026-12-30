import lzma
d=open('dumps/dump1.bin','rb').read(); want=0x13115c
def run(data,lc,lp,pb):
    z=lzma.LZMADecompressor(format=lzma.FORMAT_RAW,filters=[{'id':lzma.FILTER_LZMA1,'dict_size':1<<22,'lc':lc,'lp':lp,'pb':pb}])
    n=0;out=b''
    try:
        for p in range(0,len(data),32):
            out+=z.decompress(data[p:p+32])
            if len(out)>want: break
    except lzma.LZMAError: pass
    return out
res=[]
for s in range(0xcd548,0xcd590):
    if d[s]!=0: continue
    for pb in range(5):
        for lp in range(5):
            for lc in range(5-lp):
                o=run(d[s:s+0x3000],lc,lp,pb); res.append((len(o),hex(s),lc,lp,pb,o[:24].hex()))
res.sort(reverse=True); print(*res[:8],sep='\n')
import struct
for s in (0x164228,0x165ae8): print(hex(s),d[s-24:s+20].hex(' '))
print('tail',d[0x1640d0:0x164100].hex(' '))
# is the block obfuscated? compare byte stats
import collections
b=d[0xcd56d:0x1640eb]; c=collections.Counter(b); print(c.most_common(4),len(b)/256)
