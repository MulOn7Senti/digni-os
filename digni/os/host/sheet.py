import sys,zlib,struct
fs=sys.argv[2:]; cols=min(len(fs),6); W,H=240,320; rows=-(-len(fs)//cols); g=6
cw=(W+g)*cols+g; ch=(H+g)*rows+g; im=bytearray(b'\x60\x60\x60'*(cw*ch))
for k,f in enumerate(fs):
    d=open(f,'rb').read(); px=d[-W*H*3:]; ox=g+(k%cols)*(W+g); oy=g+(k//cols)*(H+g)
    for y in range(H): im[((oy+y)*cw+ox)*3:((oy+y)*cw+ox+W)*3]=px[y*W*3:(y+1)*W*3]
raw=b''.join(b'\0'+bytes(im[y*cw*3:(y+1)*cw*3]) for y in range(ch))
c=lambda t,b: struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b))
open(sys.argv[1],'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',cw,ch,8,2,0,0,0))+c(b'IDAT',zlib.compress(raw))+c(b'IEND',b''))
