import lzma,struct,glob,os
d=open('dumps/dump1.bin','rb').read(); i=0; k=0
while i<len(d)-13:
    if d[i]<225 and d[i+9:i+13]==b'\0\0\0\0':
        ds,us=struct.unpack_from('<II',d,i+1)
        if ds and ds&(ds-1)==0 and 0x1000<=ds<=0x4000000 and 64<us<0x1000000:
            try:
                z=lzma.LZMADecompressor(format=lzma.FORMAT_ALONE); o=z.decompress(d[i:])
                if len(o)==us:
                    open(f'analysis/lzma_{i:06x}.bin','wb').write(o); k+=1
                    print(hex(i),'props',hex(d[i]),'dict',hex(ds),'out',hex(us),'->ends',hex(len(d)-len(z.unused_data)))
            except lzma.LZMAError: pass
    i+=1
print(k,'streams')
