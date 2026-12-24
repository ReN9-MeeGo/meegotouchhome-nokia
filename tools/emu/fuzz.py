import time
from cmp import *
from multiprocessing import Pool
SECS=float(next((a[2:] for a in sys.argv if a.startswith('-s')),20)); W=int(next((a[2:] for a in sys.argv if a.startswith('-w')),4))
NP=int(next((a[2:] for a in sys.argv if a.startswith('-j')),11))
def alias(n):
    """'TARGET=OURS' pairs two functions with different names (compiler clones)."""
    return n.split('=') if '=' in n and 'operator' not in n else (n,n)
def addrs(n):
    t,o=alias(n)
    if t==o and t in T.raw: return T.raw[t],O.raw[t]
    if t==o:   # the constructors and destructors of a class share a demangled name, pair the same variant
        for k,a in T.raw.items():
            if a in T.byname[t] and k in O.raw: return a,O.raw[k]
    return (int(t[1:],16)-T.lo if t[0]=='@' else T.byname[t][0]),(int(o[1:],16)-O.lo if o[0]=='@' else O.byname[o][0])
def shown(n):
    """Demangled name of an argument"""
    n=alias(n)[1] if alias(n)[1][0]!='@' else alias(n)[0]
    return T.fn[T.raw[n]] if n in T.raw else n
def work(job):
    n,w=job; R=random.Random(w*1000003+zlib.crc32(n.encode()))
    a,b=addrs(n); n=shown(n)
    c=consts(a); free='::' not in (P(n)[0] or n).replace('(anonymous namespace)::','')
    r1=Run(T,THRU+[n]); r2=Run(O,THRU+[n]); r1.free=r2.free=free
    st=collections.Counter(); SF=collections.defaultdict(list); XT=collections.defaultdict(lambda:[0,0,None]); DP=collections.Counter(); D0=[]
    bad=[]; corpus=[]; seen=set(); t0=time.time(); A=T.size[a]; m=0
    while time.time()-t0<SECS:
        if len(corpus)<5 or R.random()<.15: sd,ovm,ovr,ova=R.randrange(1<<30),{},{},{}
        else:
            sd,ovm,ovr,ova,reads,rets,pool,small,nargs=R.choice(corpus[-12:] if R.random()<.5 else corpus); ovm=dict(ovm); ovr=dict(ovr); ova=dict(ova)
            for _ in range(R.choice((1,1,2,4))):
                v=R.choice((R.choice(small),R.choice(small),R.choice(small),wide(R,c),R.choice(pool),R.choice(pool))); q=R.random()
                if q<.1: ova[R.randrange(nargs)]=v
                elif q<.6 and reads: ovm[R.choice(reads[-14:] if R.random()<.5 else reads)]=v
                elif rets:
                    k=R.choice(rets); ovr[k]=v if not BOOL.search(k[0]) else R.randrange(2)
        x,e1,v1=r1.go(a,n,sd,c,ovm,ovr,ova); E=r1.edges; lg=(list(dict.fromkeys(r1.reads[::-1]))[::-1],r1.rets,r1.pool,r1.small,r1.nargs); ins=r1.insane
        y,e2,v2=r2.go(b,n,sd,c,ovm,ovr,ova); E={(1,)+q for q in E}|{(2,)+q for q in r2.edges}
        st['runs']+=1; st[e1.split(' (')[0]]+=1; m=max(m,len(x))
        d,j=cmp1(x,e1,v1,y,e2,v2,SF)
        if d:
            if (ins|r2.insane)&2: d+='0'       # read the headers or the code of the image: noise
            elif ins|r2.insane: d+='u'      # unaligned or tiny pointers only: may be real
            st[d]+=1
            if sum(q[0]==d for q in bad)<4: bad.append((d,j,x[max(0,j-3):j+3] if j>=0 else x[-2:]+[v1],y[max(0,j-3):j+3] if j>=0 else y[-2:]+[v2],e1,e2,sd,ovm,ovr,ova))
        if d in(None,'RET','RET0','RETu'):
            for j,v in r1.xtra.items():
                if j<len(y) and x[j][0]==y[j][0]:
                    q=XT[x[j][0]]; q[0]+=1
                    if r2.xtra.get(j)!=v: q[1]+=1; q[2]=(v,r2.xtra.get(j))
            q1={v:k for k,v in r1.dm.items()}
            for k,v in r2.dm.items() if not (ins or r2.insane) else ():
                if v in q1: DP[q1[v]-r1.base,k-r2.base]+=1
            if e1==e2=='ret' and r1.d0!=r2.d0: st['D0' if r1.d0[8:]!=r2.d0[8:] else 'D0high']+=1; D0=D0 or [(sd,r1.d0,r2.d0)]
        if not E<=seen:
            seen|=E; corpus.append((sd,ovm,ovr,ova)+lg)
    return job[0],st,bad,{k:(len(v),collections.Counter(v).most_common(3)) for k,v in SF.items()},{q for b,z in r1.cov if a<=b<a+A for q in range(b,b+z,4)},dict(XT),DP,D0,m
def word(I,v,depth):
    v-=I.base
    if v+I.base in I.dimp: return 'I:'+I.dimp[v+I.base]
    if v in I.plt: return 'I:'+I.plt[v]
    for o,z,n in I.copy:
        if o<=v<o+max(z,1): return 'I:%s+%x'%(n,v-o)
    t,z=I.sec['.text']
    if t<=v<t+z: n=I.fn.get(v,'?'); return 'F:'+('?' if n.startswith('FUN_') else n)
    d,i=next(((d,v-q) for q,d in I.text0 if q<=v<q+len(d)),(None,0))
    if d is None: return '%x'%(v+I.base)
    s=d[i:i+200].split(b'\0')[0]
    if len(s)>2 and all(32<=c<127 for c in s): return repr(s.decode())
    if not depth: return 'P'
    return 'P'+str([word(I,I.r(v+4*k),depth-1) for k in range(2)]) if I.find(v+7)[0] is not None else 'P'
def objname(a):
    for v,z,n in O.obj:
        if v<=a<v+max(z,1): return demangle([n])[n]+('+%x'%(a-v) if a>v else ''),v+z-a
    return '?',8
def datacheck(DP):
    """Objects used at the same place by both sides must have the same contents."""
    for (t,o),k in sorted(DP.items()):
        n,z=objname(o); diff=[]
        for q in range(0,min(z,256)&~3,4):
            if T.find(t+q+3)[0] is None or O.find(o+q+3)[0] is None: break
            p1,p2=word(T,T.r(t+q),1),word(O,O.r(o+q),1)
            if p1!=p2 and '?' not in p1+p2: diff.append((q,p1,p2))
        print('   data %x %s x%d%s'%(t+T.lo,n,k,'  CONTENTS DIFFER '+str(diff[:3])[:300] if diff else ''))
if __name__=='__main__':
    names=[]
    for w in args:
        if '=' in w and 'operator' not in w or w in T.raw: names.append(w); continue
        for n in T.byname:
            if n not in names and n in O.byname and T.size[T.byname[n][0]]>8 and (n.startswith(w[1:]) if w[0]=='^' else w in n): names.append(n)
    res=collections.OrderedDict()
    for I,q in((T,'target'),(O,'ours')):
        for o in getattr(I,'badrex',[]): print('unpatched strex in',q,next((n for a,n in I.fn.items() if a<=o<a+I.size[a]),hex(o)))
    with Pool(NP,maxtasksperchild=4) as p:
        for n,st,bad,SF,cov,XT,DP,D0,m in p.imap(work,[(n,w) for n in names for w in range(W)]):
            q=res.setdefault(n,[collections.Counter(),[],{},set(),collections.defaultdict(lambda:[0,0,None]),collections.Counter(),[],0]); q[0]+=st; q[1]+=bad; q[2].update(SF); q[3]|=cov; q[5]+=DP; q[6]+=D0; q[7]=max(q[7],m)
            for k,v in XT.items(): z=q[4][k]; z[0]+=v[0]; z[1]+=v[1]; z[2]=v[2] or z[2]
    import pickle; pickle.dump({n:v[1] for n,v in res.items()},open(D+'/bad.pkl','wb'))
    for n,(st,bad,SF,cov,XT,DP,D0,m) in res.items():
        a=addrs(n)[0]; B,LP=blocks(a); un=sorted(B-cov); LP-=cov
        print('## %s [%x]\n   %s events<=%d\n   cov %d/%d, landing pads %d %s'%(n[:90],a+T.lo,dict(st),m,len(B)-len(un),len(B),len(LP),'uncovered: '+' '.join('%x'%(u+T.lo) for u in un[:60]) if un else ''))
        for k,v in SF.items(): print('   last argument differs %d x %s %s'%(v[0],k[:120],v[1][:2]))
        for k,v in XT.items():
            if v[1]: print('   extra argument differs %d/%d %s %s'%(v[1],v[0],k[:120],v[2]))
        if D0: print('   d0 at return',D0[0])
        datacheck(DP)
        count=collections.Counter()
        for b in sorted(bad,key=lambda b:(b[0]!='DIFF',b[0],abs(b[1]),len(str(b)))):
            count[b[0]]+=1
            if count[b[0]]>(3 if b[0]=='DIFF' else 2 if b[0]=='DIFFu' else 1): continue
            print('   %s seed %d event %d  %s | %s'%(b[0],b[6],b[1],b[4],b[5]))
            if b[0]!='END':
              for t in b[2]: print('      T',str(t)[:260])
              for t in b[3]: print('      O',str(t)[:260])
