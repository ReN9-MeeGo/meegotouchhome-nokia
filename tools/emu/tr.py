# tr.py SET NAME IDX ADDR: who writes ADDR
import sys
name,idx,ad=sys.argv[1:4]; sys.argv=['x','zz']
from one import *
import one
BAD=pickle.load(open(D+'/bad.pkl','rb')); n=next(q for q in BAD if name in q); ad=int(ad,16)
b=sorted(BAD[n],key=lambda b:(b[0]!='DIFF',b[0],abs(b[1]),len(str(b))))[int(idx)]; a1,a2=addrs(n); f=shown(n); c=consts(a1)
for I,a in((T,a1),(O,a2)):
    r=Run(I,THRU+[f]); r.free='::' not in P(f)[0]; log=[]
    r.uc.hook_add(UC_HOOK_MEM_WRITE,lambda uc,acc,p,s,v,u,r=r: log.append('%x@%x lr %x ev%d'%(v&0xffffffff,uc.reg_read(UC_ARM_REG_PC)-r.base+I.lo,uc.reg_read(UC_ARM_REG_LR)-r.base+I.lo,len(r.trace))),begin=ad,end=ad+3)
    r.go(a,f,b[6],c,*b[7:10]); print(log[:30])
