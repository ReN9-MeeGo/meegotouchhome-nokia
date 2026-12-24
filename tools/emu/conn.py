"""conn.py NAMES-FILE: a few plain runs of long straight functions (constructors).

NAMES-FILE has one name prefix per line. Prints how many connect() call sites were reached.
"""
import sys
WANT=[l.strip() for l in open(sys.argv[1]) if l.strip()]
from fuzz import *
from multiprocessing import Pool
def w(job):
    n,sd=job; a,b=addrs(n)
    r1=Run(T,[n]); r2=Run(O,[n]); r1.free=r2.free='::' not in P(n)[0]
    c=consts(a); st=collections.Counter(); bad=[]; SF=collections.defaultdict(list); m=0
    for i in range(sd*1000,sd*1000+12):
        x,e1,v1=r1.go(a,n,i,c); y,e2,v2=r2.go(b,n,i,c); d,j=cmp1(x,e1,v1,y,e2,v2,SF); st[e1.split(' (')[0]]+=1; m=max(m,len(x))
        if d:
            d+='0' if (r1.insane|r2.insane)&2 else 'u' if r1.insane|r2.insane else ''
            st[d]+=1; bad.append((d,j,x[max(0,j-1):j+2],y[max(0,j-1):j+2]))
    return n,st,bad[:2],r1.lrs,m
if __name__=='__main__':
    names=[k for k in T.byname if any(k.startswith(x) for x in WANT) and k in O.byname]
    res={}
    with Pool(8) as p:
        for n,st,bad,lrs,m in p.imap(w,[(n,s) for n in names for s in range(8)]):
            q=res.setdefault(n,[collections.Counter(),[],set(),0]); q[0]+=st; q[1]+=bad; q[2]|=lrs; q[3]=max(q[3],m)
    for n,(st,bad,lrs,m) in res.items():
        print(n[:80],dict(st),'connect sites reached',len(lrs),'max events',m)
        for b in bad[:2]: print('    ',b[0],b[1],str(b[2])[:300],'\n        ',str(b[3])[:300])
