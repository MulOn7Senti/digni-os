import struct,lzma,sys
d=open('dumps/dump1.bin','rb').read()
def alice(off,end):
    base,mp,dc=struct.unpack_from('<III',d,off+8)
    regs=list(struct.unpack_from('<7H',d,off+20))+[16]; blk=struct.unpack_from('<H',d,off+36)[0]
    A=lambda x:(x&0xffffff)
    dic=struct.unpack_from('<%dH'%sum(1<<r for r in regs[:7]),d,A(dc))
    starts=[sum(1<<r for r in regs[:i]) for i in range(8)]
    n=(A(dc)-A(mp))//4; out=bytearray(); bad=0
    maps=struct.unpack_from('<%dI'%n,d,A(mp))
    for m in maps[:-1]:
        p=(A(m))
        for half in range(2):          # each map entry covers two blocks
            x=int.from_bytes(d[p:p+90],'big'); tot=720; b=0
            for _ in range(blk//2):
                s=(x>>(tot-b-3))&7; r=regs[s]
                v=(x>>(tot-b-3-r))&((1<<r)-1); b+=3+r
                out+=struct.pack('<H',v if s==7 else dic[starts[s]+v])
            p+=(b+7)//8
    print('alice regs',regs,'blk',blk,'entries',n,'out',hex(len(out)),'map0',hex(maps[0]),'last',hex(maps[-1]))
    return bytes(out)
a=alice(0x183384,0); open('analysis/alice.bin','wb').write(a)
print(a[:64].hex(' '))
print('push/bx-lr counts (code sanity)',a.count(b'\x70\x47'),a.count(b'\x10\xb5'),a.count(b'\xf8\xb5'))
print('VIVA hdr'); 
for o in range(0xcd4fc,0xcd4fc+0x120,32): print(hex(o),d[o:o+32].hex(' '))
# raw LZMA (no header): try plausible starts near region starts
def tryraw(o,lc=3,lp=0,pb=2):
    try:
        z=lzma.LZMADecompressor(format=lzma.FORMAT_RAW,filters=[{'id':lzma.FILTER_LZMA1,'dict_size':1<<23,'lc':lc,'lp':lp,'pb':pb}])
        return z.decompress(d[o:0x350000],max_length=0x20000)
    except Exception: return b''
hits=[]
for o in list(range(0xcd4fc,0xcd4fc+0x400))+[]:
    if d[o]==0:
        r=tryraw(o)
        if len(r)>0x8000: hits.append((hex(o),len(r),r[:32].hex(' ')))
print('raw hits',hits[:20])
