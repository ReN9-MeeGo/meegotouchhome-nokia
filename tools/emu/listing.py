"""listing.py t|o NAME|ADDR [BYTES]: named listing of a function of the target or of ours, from the same input files."""
from fuzz import *
def show(I,a,z):
    ab=lambda v:'%x'%(v+I.lo)
    for v,d in I.text0:
        if v<=a<v+len(d): break
    lit={}; out=[]
    stub={}
    for o in range(a,a+z,4):
        w=struct.unpack_from('<I',d,o-v)[0]; x=next(cs.disasm(d[o-v:o-v+4],o),None)
        if x is None: out.append((o,'.word %x'%w)); continue
        t='%s %s'%(x.mnemonic,x.op_str); m=re.search(r'\[pc, #(-?0x[0-9a-f]+|-?\d+)\]',x.op_str)
        if m and x.mnemonic.startswith(('ldr','vldr')):
            q=o+8+int(m.group(1),0); c=struct.unpack_from('<I',d,q-v)[0]; g=I.sec['.got'][0]
            t+='  ; =%x'%c
            for b,nm in((g,'got'),(0,'abs')):
                p=(c+b)&0xffffffff
                if nm=='abs' and I.base: continue
                if I.find(p)[0] is not None and p>0x1000: 
                    t+=' '+nm+':'+word(I,p+I.base,1)
                    s=[n for a1,z1,n in I.obj if a1<=p<a1+max(z1,1)]
                    if s: t+=' '+s[0]
                    if I.find(p+3)[0] is not None: t+=' ->'+word(I,I.r(p),0)
        b=re.search(r'#(0x[0-9a-f]+)$',x.op_str)
        if x.mnemonic[0]=='b' and b and x.mnemonic not in('bic','bics'):
            p=int(b.group(1),16)&0xffffffff
            if not a<=p<a+z: t+='  ; '+(I.plt.get(p) or I.fn.get(p) or '?')
        out.append((o,t))
    for o,t in out: print(ab(o),t)
if __name__=='__main__':
    I=T if args[0]=='t' else O
    try: a=int(args[1],16)-I.lo; z=int(args[2]) if len(args)>2 else I.size[a]
    except ValueError: a=I.byname[next(n for n in I.byname if args[1] in n)][0]; z=I.size[a]
    show(I,a,z)
