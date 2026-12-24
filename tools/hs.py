# usage: hs.py < edits ; blocks '@@@ file' then 'old\n===\nnew' separated by '---'
import re,sys
for blk in re.split(r'^@@@ ',sys.stdin.read(),flags=re.M)[1:]:
    f,body=blk.split('\n',1); s=open('src/'+f.strip()).read()
    for e in re.split(r'^---\n',body,flags=re.M):
        a,b=re.split(r'^===\n',e,maxsplit=1,flags=re.M)
        a=a.rstrip('\n'); b=b.rstrip('\n')
        if s.count(a)<1: print('!! not found in',f,':',a[:80]); continue
        s=s.replace(a,b)
    open('src/'+f.strip(),'w').write(s)
