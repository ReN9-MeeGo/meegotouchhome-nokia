"""kinds.py NAME: first differences of all kept failing runs, one line each."""
import pickle,collections
import fuzz
from fuzz import *
BAD=pickle.load(open(D+'/bad.pkl','rb'))
for n in BAD:
    if args and args[0] in n:
        c=collections.Counter()
        for d,j,x,y,e1,e2,*r in BAD[n]:
            t=next(((p,q) for p,q in zip(x,y) if p!=q),(e1,e2))
            c[d,str(t[0])[:200],str(t[1])[:200]]+=1
        print('##',n)
        for k,v in c.most_common(40): print(v,k[0],'\n   T',k[1],'\n   O',k[2])
