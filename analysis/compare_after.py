"""Compares a new dump with the backup and the expected installed image. Prints addresses and counts only, never contents."""
import sys
d=open('dumps/dump1.bin','rb').read(); A=open('digni/boot/A_menu_at_0x348000.bin','rb').read(); B=open('digni/boot/B_start_at_0x00a000.bin','rb').read()
e=bytearray(d); e[0x348000:0x348000+len(A)]=A; e[0xa000:0xb000]=B; e=bytes(e)
n=open('dumps/%s.bin'%sys.argv[1],'rb').read(); assert len(n)==len(e)
R=[('bootloaders',0,0xa000),('start-up block (ours)',0xa000,0xb000),('normal phone software',0xb000,0x348000),('our menu',0x348000,0x34d000),('empty, unused',0x34d000,0x350000),('test-write block',0x350000,0x351000),('empty, unused',0x351000,0x3a9000),('0x3A9000 small table',0x3a9000,0x3aa000),('phone data and settings',0x3aa000,0x3fe000),('last 8 KB',0x3fe000,0x400000)]
for nm,a,b in R:
    x=[i for i in range(a,b) if n[i]!=e[i]]; blk=sorted({i>>12 for i in x})
    print('%-24s %06x-%06x: %s'%(nm,a,b-1,'as expected' if not x else '%d bytes differ in %d of %d blocks: %s'%(len(x),len(blk),(b-a)>>12,' '.join('%03x'%k for k in blk[:40]))))
low=[i for i in range(0x3a9000) if n[i]!=e[i]]
if low:
    up=sum(bin(n[i]&~e[i]&255).count('1') for i in low); dn=sum(bin(e[i]&~n[i]&255).count('1') for i in low); print('system area differences at',[hex(i) for i in low[:20]],'bits 0->1:',up,'1->0:',dn)
z=[k for k in range(0x3aa,0x400) if set(n[k<<12:(k+1)<<12])=={255}]; z0=[k for k in range(0x3aa,0x400) if set(d[k<<12:(k+1)<<12])=={255}]
print('erased data blocks: now',len(z),'backup',len(z0))
