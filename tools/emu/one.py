"""Replay a failing run of the last fuzz.py: one.py NAME INDEX [-eEVENTS] [-b]   (-b: block trace)"""
import pickle
import fuzz
from fuzz import *
def replay(n,k):
    b=sorted(BAD[n],key=lambda b:(b[0]!='DIFF',b[0],abs(b[1]),len(str(b))))[k]; a1,a2=addrs(n); f=shown(n)
    c=consts(a1); out=[]
    for I,a in((T,a1),(O,a2)):
        r=Run(I,THRU+[f]); r.free='::' not in P(f)[0].replace('(anonymous namespace)::',''); r.path=[]
        r.uc.hook_add(UC_HOOK_BLOCK,lambda uc,p,s,u,r=r: r.path.append(p-r.base+r.img.lo))
        out.append((r,)+r.go(a,f,b[6],c,*b[7:10]))
    return b,out
if __name__=='__main__':
    BAD=pickle.load(open(D+'/bad.pkl','rb')); n=next(q for q in BAD if args[0] in q); fuzz.BAD=BAD
    b,((r1,x,e1,v1),(r2,y,e2,v2))=replay(n,int(args[1])); N=int(next((a[2:] for a in sys.argv if a.startswith('-e')),6))
    print(b[0],b[1],e1,'|',e2,v1,v2,'insane',r1.insane,r2.insane)
    j=next((j for j in range(min(len(x),len(y))) if x[j]!=y[j]),min(len(x),len(y)))
    for t,z in(('T',x),('O',y)):
        for i,q in enumerate(z[max(0,j-N):j+3],max(0,j-N)): print(t,i,str(q)[:400])
    if '-b' in sys.argv:
        for r in(r1,r2): print(' '.join('%x'%p for p in r.path[-60:]))
