# list 32-bit literals pointing at chosen hardware blocks, and the code that loads them
import struct,re,sys
d=open('dumps/dump1.bin','rb').read(); B=0x10000000
R=[(0xa0450000,0xa0451000,'LCDIF'),(0xa0700c00,0xa0700d00,'ISINK/KPLED'),(0xa0020800,0xa0020900,'CLKSEL'),(0xa0010320,0xa0010324,'PDN')]
use={}
for o in range(0xa000,0x96590,2):
    h=struct.unpack_from('<H',d,o)[0]
    if h>>11==9:                       # Thumb ldr rX,[pc,#imm]
        l=((o+4)&~3)+(h&255)*4
        if l+4<=len(d): use.setdefault(struct.unpack_from('<I',d,l)[0],[]).append(o+B)
for lo,hi,n in R:
    print('==',n)
    for v in sorted(use):
        if lo<=v<hi: print(hex(v),len(use[v]),[hex(x) for x in use[v][:14]])
# init functions by driver-name strings
for s in (b'ILI9341\0',b'ST7789V\0',b'GC9306\0',b'NV3029G\0',b'GC9106_SUB\0',b'GC9102D_SUB\0',b'NV3021_SUB\0'):
    for m in re.finditer(re.escape(s),d[:0xcd4fc]):
        a=m.start()+B
        refs=[hex(x) for x in use.get(a,[])]; ptr=[hex(i+B) for i in range(0xa000,0xcd4fc,4) if struct.unpack_from('<I',d,i)[0]==a]
        print(s,hex(a),'code',refs[:4],'ptr',ptr[:4])
