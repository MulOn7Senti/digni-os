import re,sys
for f in sys.argv[1:]:
    b=open(f,'rb').read(); print('##',f,len(b))
    for w in ('vxp','mre','.mre','vm_','java','.jar','nes','bootlogo','.lua'):
        for enc in ('latin1','utf-16le'):
            c=[m.start() for m in re.finditer(re.escape(w.encode(enc)),b,re.I)]
            if c: print(w,enc,len(c),[(hex(x),bytes(q if 32<=q<127 else 46 for q in b[max(0,x-16):x+24])) for x in c[:4]])
