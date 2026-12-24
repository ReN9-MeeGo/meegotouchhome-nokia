"""Shared by fuzz.py and conn.py: load both images, compare two traces, blocks of a function."""
import sys, json, re, collections, os
from emu import *
import capstone
args=[a for a in sys.argv[1:] if a[0]!='-']
THRU=[a[2:] for a in sys.argv if a.startswith('-t')]
T=Img(D+'/target.elf',D+'/funcinfo.json'); O=Img(D+'/ours.elf')
cs=capstone.Cs(capstone.CS_ARCH_ARM,capstone.CS_MODE_ARM)
def code(a):
    """Instructions of a target function, before the ldrex/strex patches; stops at nothing."""
    d,i=next((d,a-v) for v,d in T.text0 if v<=a<v+len(d))
    for o in range(0,T.size[a],4):
        for x in cs.disasm(d[i+o:i+o+4],a+o): yield x
def imm(x):
    m=re.match(r'.*, #(-?(?:0x)?[0-9a-f]+)$',x.op_str); return int(m.group(1),0) if m else None
def consts(a):
    c=set()
    for x in code(a):
        v=imm(x)
        if v is None: continue
        if x.mnemonic[:3] in('cmp','cmn'):
            v=-v if x.mnemonic[:3]=='cmn' else v
            if v>6 or v<0: c.add(v)
        if x.mnemonic[:3]=='tst': c.add(v)
        if x.mnemonic[:3]=='sub' and 0<v<64: c.add(v); c.add(v+1)
    return sorted(c)[:40]
def branch(x):
    """(target, conditional) of a branch, None for calls and everything else"""
    m=x.mnemonic
    if m[0]!='b' or not x.op_str.startswith('#') or (m[:2]=='bl' and m not in('ble','blt','bls','blo')): return None
    return int(x.op_str[1:],16)&0xffffffff,m!='b'
def blocks(a):
    """(blocks reachable from the entry, blocks only reachable from exception landing pads)"""
    end=a+T.size[a]; L={x.address:x for x in code(a)}; B={a}; edge=collections.defaultdict(set); lead={a}
    ends={}
    for p,x in L.items():
        b=branch(x)
        if b:
            if a<=b[0]<end:
                w=L.get(b[0])
                if x.mnemonic=='bne' and 0<x.address-b[0]<=32 and w is not None and w.mnemonic.startswith('ldrex'): continue
                lead.add(b[0])
            if p+4<end: lead.add(p+4)
            ends[p]=([b[0]] if a<=b[0]<end else [])+([p+4] if b[1] and p+4<end else [])
        elif x.op_str.startswith('pc,') and x.mnemonic[:3] in('add','ldr') and 'lsl #2' in x.op_str:
            n=next((imm(L[q]) for q in range(p-4,p-24,-4) if q in L and L[q].mnemonic=='cmp'),0) or 0
            if x.mnemonic[:3]=='add': t=[p+8+4*k for k in range(n+1)]
            else: t=[(T.r(p+8+4*k)-T.base) for k in range(n+1)]   # relocated or absolute table
            t=[q for q in t if a<=q<end]; lead.update(t); lead.add(p+4); ends[p]=t+[p+4]
        elif (x.op_str.endswith('pc}') and x.mnemonic[:3] in('pop','ldm')) or x.mnemonic in('bx',):
            ends[p]=[p+4] if x.mnemonic not in('pop','ldm','bx','ldmia','ldmib','ldmdb') and p+4<end else []
            if p+4<end and ends[p]: lead.add(p+4)
    seen=set(); todo=[a]
    while todo:
        q=todo.pop()
        if q in seen or not a<=q<end: continue
        seen.add(q); p=q
        while p<end:
            if p in ends: todo+=ends[p]; break
            p+=4
            if p in lead: todo.append(p); break
    return seen&lead,lead-seen
def soft(x,y,S):
    """Equal but for the last argument of a member call: noise when the function is static."""
    if len(x)!=len(y): return False
    for p,q in zip(x,y):
        if p==q: continue
        if p[0]!=q[0] or p[0]=='W' or '::' not in p[0] or p[:-1]!=q[:-1]: return False
        S[p[0]].append((p[-1],q[-1]))
    return True
def cmp1(x,e1,v1,y,e2,v2,SF):
    k=min(len(x),len(y)); full=e1==e2=='ret' or e1==e2=='stop'
    if (x[:k-1]!=y[:k-1] and not soft(x[:k-1],y[:k-1],SF)) or (full and x!=y and not soft(x,y,SF)):
        return 'DIFF',next((j for j in range(k) if x[j]!=y[j] and not soft(x[j:j+1],y[j:j+1],SF)),k)
    if (e1=='ret')!=(e2=='ret') and 'err' in e1+e2: return 'END',-1
    if full and v1!=v2: return 'RET',-2
    return None,0
