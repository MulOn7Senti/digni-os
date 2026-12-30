"""Extracts the outer screen start-up tables from this phone's ROM into ramtest/outer_tables.h."""
import struct
d=open('dumps/dump1.bin','rb').read(); B=0x10000000
h=lambda o: struct.unpack_from('<H',d,o)[0]; w=lambda o: struct.unpack_from('<I',d,o)[0]
def trace(o,end):
    r=[None]*16; out=[]
    while o<end:
        i=h(o); nx=o+2
        if i>>11==4: r[i>>8&7]=i&255
        elif i>>11==9: r[i>>8&7]=w(((o+4)&~3)+(i&255)*4)
        elif i>>11==6: x=r[i>>8&7]; r[i>>8&7]=None if x is None else (x+(i&255))&0xffffffff
        elif i>>11==7: x=r[i>>8&7]; r[i>>8&7]=None if x is None else (x-(i&255))&0xffffffff
        elif i>>9==0xe: x=r[i>>3&7]; r[i&7]=None if x is None else x+(i>>6&7)
        elif i>>9==0xf: x=r[i>>3&7]; r[i&7]=None if x is None else x-(i>>6&7)
        elif i>>11==0: x=r[i>>3&7]; r[i&7]=None if x is None else (x<<(i>>6&31))&0xffffffff
        elif i>>11==1: x=r[i>>3&7]; r[i&7]=None if x is None else x>>((i>>6&31) or 32)
        elif i>>11 in (0x10,0xe,0xc):
            b=r[i>>3&7]; a=None if b is None else b+(i>>6&31)*{0x10:2,0xe:1,0xc:4}[i>>11]
            if a in (0xa0450fa0,0xa0450fb0): out.append(('c' if a==0xa0450fa0 else 'd',r[i&7]))
        elif i>>11 in (0x11,0xf,0xd): r[i&7]=None
        elif i>>11==0x1e:
            y=h(o+2); off=((i&0x7ff)<<12|(y&0x7ff)<<1); off-=(1<<23) if off&(1<<22) else 0; t=(o+B+4+off)&~1; nx=o+4
            if t in (0x10035f74,0x10036efc): out.append(('w',r[0]))
            r[0]=r[1]=r[2]=r[3]=None
        elif i>>11==0x1c:
            off=(i&0x7ff)<<1; off-=0x1000 if off&0x800 else 0; nx=o+4+off
            if nx<=o: break
        elif i&0xff00==0xbd00: break
        o=nx
    return out
if __name__=='__main__':
    f=open('ramtest/outer_tables.h','w'); f.write('/* Outer screen start-up tables, extracted from this phone\'s ROM by analysis/outer.py.\n * Format: command, number of data bytes, data...; 0xFF 0xFF n = wait n*5 ms; 0xFF 0x00 ends. */\n')
    for n,s,e in (('gc9102',0x2dddc,0x2e802),('gc9106',0x2e810,0x2f030),('nv3021',0x2f568,0x2fc46)):
        t=trace(s,e); L=[]
        for k,v in t:
            if v is None: print(n,'unknown value!'); v=0
            if k=='c': L.append([v])
            elif k=='d': L[-1].append(v)
            else: L.append(['w',v])
        print('---',n,'(%d steps)'%len(L)); print('  '+' | '.join('wait %s'%x[1] if x[0]=='w' else '%02x:'%x[0]+' '.join('%02x'%y for y in x[1:]) for x in L))
        b=[]
        for x in L:
            if x[0]=='w': b+=[255,255,min(250,(x[1]+4)//5)]
            elif x[0]==0xff: b+=[0xfe,0xfd]+[len(x)-1]+x[1:]     # 0xFF as a real command
            elif x[0]==0xfe and len(x)==1: b+=[0xfe,0]
            else: b+=[x[0],len(x)-1]+x[1:]
        b+=[255,0]; f.write('static const uint8_t %s[] = { %s };\n'%(n,', '.join('0x%02x'%x for x in b)))
