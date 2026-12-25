import numpy as np
import sys, json, random, struct, re, subprocess, zlib, collections, os
from unicorn import *
from unicorn.arm_const import *
from elftools.elf.elffile import ELFFile
H=os.path.dirname(os.path.abspath(__file__))
D=os.environ.get('EMU_DIR',H+'/emu')   # target.elf, ours.elf, funcinfo.json, strong.txt
BASE=0x10000000; STACK=0x7f000000; SP0=STACK+0x80000
IMP=0x60000000; STUB=0x50000000; END=0x4ffff000
POOL0=0x20000000; NEW0=0x30000000
REG=[UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3]
DR=[UC_ARM_REG_D0,UC_ARM_REG_D1,UC_ARM_REG_D2,UC_ARM_REG_D3,UC_ARM_REG_D4,UC_ARM_REG_D5,UC_ARM_REG_D6,UC_ARM_REG_D7]
def demangle(names):
    names=list(names)
    o=subprocess.run(['c++filt'],input='\n'.join(names),capture_output=True,text=True).stdout.split('\n')
    return dict(zip(names,o))
impids={}
def impaddr(n):
    if n not in impids: impids[n]=IMP+(zlib.crc32(n.encode())&0xffff)*0x1000
    return impids[n]
strong=set(open(D+'/strong.txt').read().split())
SDEM=set(demangle(strong).values())
class Img:
    def __init__(s,path,fi=None):
        e=ELFFile(open(path,'rb')); s.seg=[]
        # Libraries and PIEs (prelinked or not) are moved to BASE, a non-PIC executable stays.
        # All addresses in Img are relative to s.lo, the address in the ELF file.
        s.lo=0 if e['e_type']=='ET_EXEC' else min(p['p_vaddr'] for p in e.iter_segments() if p['p_type']=='PT_LOAD')&~0xfff
        s.base=0 if e['e_type']=='ET_EXEC' else BASE
        prel=e.get_section_by_name('.gnu.prelink_undo') is not None
        for p in e.iter_segments():
            if p['p_type']=='PT_LOAD':
                s.seg.append([p['p_vaddr']-s.lo,bytearray(p.data()+b'\0'*(p['p_memsz']-p['p_filesz'])),p['p_flags']])
        s.sec={x.name:(x['sh_addr']-s.lo,x['sh_size']) for x in e.iter_sections()}
        s.fn={}   # addr -> demangled
        s.size={}
        s.raw={}  # mangled -> addr
        s.importn={}
        if fi:
            F=json.load(open(fi)); d=demangle(v['name'] for v in F.values())
            for k,v in F.items(): s.fn[int(k,16)-s.lo]=d[v['name']]; s.size[int(k,16)-s.lo]=v['size']; s.raw[v['name']]=int(k,16)-s.lo
        else:
            t=e.get_section_by_name('.symtab'); L=[(y['st_value'],y.name,y['st_size']) for y in t.iter_symbols() if y['st_info']['type']=='STT_FUNC' and y['st_value']]
            d=demangle(n for _,n,_ in L)
            for a,n,z in L:
                s.fn[a-s.lo]=d[n]; s.size[a-s.lo]=z; s.raw[n]=a-s.lo
        s.imp={}; s.copy=[]; got={}; s.obj=[]
        t=e.get_section_by_name('.symtab')
        if t: s.obj=sorted((y['st_value']-s.lo,y['st_size'],y.name) for y in t.iter_symbols() if y['st_info']['type']=='STT_OBJECT' and y['st_value'])
        for r in e.iter_sections():
            # .gnu.conflict and .gnu.prelink_undo hold relocations too, those must not be applied
            if r['sh_type'] not in('SHT_REL','SHT_RELA') or r.name.startswith('.gnu') or not r['sh_flags']&2: continue
            st=e.get_section(r['sh_link']); rela=r['sh_type']=='SHT_RELA'
            for x in r.iter_relocations():
                ty=x['r_info_type']; o=x['r_offset']-s.lo; y=st.get_symbol(x['r_info_sym']) if x['r_info_sym'] else None
                if ty==23: s.w(o,(x['r_addend'] if rela else s.r(o))-s.lo+s.base)
                elif ty in(21,22,2):
                    # prelink turns REL into RELA when an ABS32 has an addend, so in REL it is 0
                    add=x['r_addend'] if rela else 0 if prel or ty!=2 else s.r(o)
                    if y['st_shndx']!='SHN_UNDEF': s.w(o,y['st_value']-s.lo+s.base+add)
                    else:
                        a=impaddr(y.name); s.imp[a]=y.name; s.w(o,a+add); got[o]=y.name
                elif ty==20: s.copy.append((o,y['st_size'],y.name))
                elif ty: print('relocation type',ty,'not handled')
        # objects copied from libraries: prelink stored their contents, give both sides the same
        for o,z,n in s.copy:
            d,i=s.find(o); d[i:i+z]=(b'\1'+b'\0'*(z-1)) if z else b''
        # PLT entries, a non-PIC executable uses them as function addresses
        s.plt={}; pa,pz=s.sec.get('.plt',(0,0)); d0,i0=s.find(pa)
        for o in range(0,pz-8,4):
            a,b,c=struct.unpack_from('<3I',d0,i0+o)
            if a&0xfffff000==0xe28fc000 and b&0xfffff000==0xe28cc000 and c&0xfffff000==0xe5bcf000:
                im=lambda w:((w&255)>>2*(w>>8&15)|(w&255)<<32-2*(w>>8&15))&0xffffffff if w>>8&15 else w&255
                g=pa+o+8+im(a)+im(b)+(c&0xfff)
                if g in got: s.plt[pa+o]=got[g]
        s.dimp=demangle(s.imp.values()); s.dimp={a:s.dimp[n] for a,n in s.imp.items()}
        s.text0=[(v,bytes(d)) for v,d,f in s.seg]; dn=demangle(s.plt.values()); s.plt={a:dn[n] for a,n in s.plt.items()}
        s.byname=collections.defaultdict(list)
        for a,n in s.fn.items(): s.byname[n].append(a)
        ta,tz=s.sec['.text']; d,i0=s.find(ta); bad=0
        skip=set()
        for o in range(i0,i0+tz-3,4):
            w=struct.unpack_from('<I',d,o)[0]
            if w&0x0ff00ff0==0x01800f90 and w>>28!=14:
                skip.add(o)
                for q in range(o-4,o-40,-4):
                    if struct.unpack_from('<I',d,q)[0]&0x0ff00fff==0x01900f9f: skip.add(q); break
        for o in range(i0,i0+tz-3,4):
            if o in skip: continue
            w=struct.unpack_from('<I',d,o)[0]
            if w&0x0ff00fff==0x01900f9f: struct.pack_into('<I',d,o,(w&0xf0000000)|0x05900000|(w&0xff000))
            elif w&0x0ff00ff0==0x01800f90:
                rd=w>>12&15; struct.pack_into('<I',d,o,(w&0xf0000000)|0x05800000|(w&0xf0000)|((w&15)<<12))
                for q in range(o+4,o+24,4):
                    x=struct.unpack_from('<I',d,q)[0]
                    if x==0xe3300000|rd<<16: struct.pack_into('<I',d,q,0xe1300000|rd<<16|rd); break
                else: bad+=1; s.badrex=getattr(s,'badrex',[])+[o]
        
        s.fps={}
        for a,z in s.size.items():
            q,i=s.find(a)
            if q is not None: s.fps[a]=any((struct.unpack_from('<I',q,j)[0]>>8)&0xe in(0xa,) and (struct.unpack_from('<I',q,j)[0]>>24)&0xf in(0xc,0xd,0xe) for j in range(i,i+z-3,4))
        s.stubs={}
        for a,n in s.fn.items():
            if n in SDEM and s.size[a]>=8: s.stubs[a]=STUB+a
    def find(s,o):
        for v,d,f in s.seg:
            if v<=o<v+len(d): return d,o-v
        return None,0
    def r(s,o): d,i=s.find(o); return struct.unpack_from('<I',d,i)[0]
    def w(s,o,v): d,i=s.find(o); struct.pack_into('<I',d,i,v&0xffffffff)
BOOL=re.compile(r'(::|^)(is[A-Z]\w*|has[A-Z]\w*|can[A-Z]\w*|contains|operator(==|!=|<|>)|startsWith|endsWith|connect|disconnect|isEmpty|isNull|isValid|isError|toBool|inherits|exists|__cxa_guard_acquire|start|open|begins|at_end|check\w*|canConvert|operator bool|blockSignals)(<.*>)?\(')
NORET=('abort','qFatal','qt_assert','__cxa_pure_virtual','__stack_chk_fail','exit','std::terminate')
# -oNAME=WORDS: size of the object that functions with NAME return ('ind@' for virtual calls)
RESW=[(a[2:].rsplit('=',1)[0],int(a.rsplit('=',1)[1])) for a in sys.argv if a.startswith('-o')]
OUTW={'QRect':4,'QRectF':4,'QPoint':2,'QPointF':2,'QSize':2,'QSizeF':2,'QModelIndex':4}   # words written to out-parameters
def params(sig):
    m=re.search(r'\(((?:[^()]|\([^()]*\))*)\)( const)?$',sig)
    if not m: return None,[]
    s=m.group(1); out=[]; dep=0; cur=''
    for c in s:
        if c in '<(': dep+=1
        if c in '>)': dep-=1
        if c==',' and dep==0: out.append(cur.strip()); cur=''
        else: cur+=c
    if cur.strip(): out.append(cur.strip())
    return sig[:m.start()],out
_p={}
def P(sig):
    if sig not in _p: _p[sig]=params(sig)
    return _p[sig]
def wide(R,consts=()):
    "integers around the constants of the function, and larger ones"
    x=R.random()
    if x<.4 and consts: return R.choice(consts)*R.choice((1,1,1,2,10))+R.choice((-1,0,1))
    return R.choice((-1,-2,R.randrange(-10,130),R.randrange(130),R.randrange(5000),R.randrange(100000)))
FL=[struct.unpack('<I',struct.pack('<f',v))[0] for v in (0,1,-1,.5,2,3.7,10,24,100.25,480,854,-20)]
def fpval(R):
    "a D register: one double or two floats (qreal is float on ARM)"
    return struct.unpack('<Q',struct.pack('<d',R.choice((0.0,1.0,-1.0,10.0,100.0,480.0,854.0,0.5))))[0] if R.random()<.3 else R.choice(FL)|R.choice(FL)<<32
class V(str):
    """Shown value with the raw one. Equal raw values are equal too: in a non-PIC executable a random
    number may be the address of something in one image only."""
    __hash__=str.__hash__
    def __new__(c,t,raw): s=str.__new__(c,t); s.raw=raw; return s
    def __getnewargs__(s): return str(s),s.raw
    def __eq__(s,o): return str.__eq__(s,o) or isinstance(o,V) and s.raw==o.raw
    def __ne__(s,o): return not s==o
class Run:
    def __init__(s,img,thru=()):
        s.img=img; s.thru=set(thru)
        s.uc=uc=Uc(UC_ARCH_ARM,UC_MODE_ARM)
        uc.reg_write(UC_ARM_REG_C1_C0_2,uc.reg_read(UC_ARM_REG_C1_C0_2)|(0xf<<20)); uc.reg_write(UC_ARM_REG_FPEXC,0x40000000)
        lo=0; hi=max(v+len(d) for v,d,f in img.seg); hi=(hi+0xfff)&~0xfff; B=s.base=img.base; lo=min(v for v,d,f in img.seg)&~0xfff; s.lo=B+lo
        s.hi=B+hi; uc.mem_map(B+lo,hi-lo)
        for v,d,f in img.seg: uc.mem_write(B+v,bytes(d))
        # code stays read-only, or one stray write would spoil all later runs
        for v,d,f in img.seg:
            if not f&2: uc.mem_protect(B+(v&~0xfff),(v&0xfff)+len(d)+0xfff&~0xfff,UC_PROT_READ|UC_PROT_EXEC)
        s.rw=[(v,bytes(d)) for v,d,f in img.seg if f&2]
        for a,t in img.stubs.items():
            if img.fn[a] not in s.thru: uc.mem_write(B+a,struct.pack('<II',0xe51ff004,t))
        uc.mem_map(STACK,0x100000,UC_PROT_READ|UC_PROT_WRITE)
        uc.hook_add(UC_HOOK_MEM_READ_UNMAPPED|UC_HOOK_MEM_WRITE_UNMAPPED,s.unm)
        uc.hook_add(UC_HOOK_MEM_READ,s.rdh,begin=0,end=s.lo-1)
        uc.hook_add(UC_HOOK_MEM_READ,s.rdh,begin=s.hi,end=STACK-1)
        t0=img.sec['.text']
        # reads of the ELF headers and symbol tables mean a wild pointer
        uc.hook_add(UC_HOOK_MEM_READ,s.wild,begin=s.lo,end=B+(min([img.sec['.text'][0]]+[img.sec[q][0] for q in('.plt','.init') if q in img.sec]) if B else img.sec['.text'][0])-1); uc.hook_add(UC_HOOK_MEM_READ,s.wild,begin=B+t0[0],end=B+t0[0]+t0[1]-1)
        # non-PIC: small random numbers are addresses here, the constants behind .text are only passed on
        if not B:
            e=max(img.sec[q][0]+img.sec[q][1] for q in('.rodata','.ARM.extab','.ARM.exidx','.eh_frame') if q in img.sec)
            uc.hook_add(UC_HOOK_MEM_READ,s.wild,begin=t0[0]+t0[1],end=e-1)
        uc.hook_add(UC_HOOK_MEM_WRITE,s.wr,begin=0,end=s.lo-1)
        uc.hook_add(UC_HOOK_MEM_WRITE,s.wr,begin=s.hi,end=STACK-1)
        uc.hook_add(UC_HOOK_MEM_WRITE,s.wrd,begin=s.lo,end=s.hi-1)
        s.cov=set(); s.fps=img.fps
        uc.hook_add(UC_HOOK_BLOCK,s.blk)
        s.pages=[]; s.lrs=set()
        t=img.sec['.text']; s.text=(B+t[0],B+t[0]+t[1]); s.code0=min(s.text[0],B+img.sec.get('.plt',t)[0])
        r=img.sec['.rodata']; s.ro=(B+r[0],B+r[0]+r[1])
    def blk(s,uc,a,sz,ud):
        s.insane|=2 if s.lo<=a<s.hi and not s.code0<=a<s.text[1] else 0   # a wild call into .init or data
        s.cov.add((a-s.base,sz)); s.edges.add((s.prev,a)); s.prev=a; s.nb+=1
        if s.nb>s.maxb: s.lim=1; uc.emu_stop()
    def unm(s,uc,acc,addr,size,val,ud):
        pg=addr&~0xfff
        for q in {pg,(addr+size-1)&~0xfff}:
            if q in s.pages: continue
            if q==0xfffff000: return False
            uc.mem_map(q,0x1000,UC_PROT_READ|UC_PROT_WRITE); s.pages.append(q)
            R=np.random.Generator(np.random.SFC64([s.seed,q]))
            x=R.random(1024); W=np.where(x<s.psmall,s.nsmall[R.integers(0,len(s.nsmall),1024)],s.npool[R.integers(0,len(s.npool),1024)]).astype(np.uint32)
            if len(s.chars):   # text made of the characters the function looks for, as char or QChar
                m=R.random(64)<.08
                for o in np.nonzero(m)[0]:
                    x=s.chars[R.integers(0,len(s.chars),64)].astype(np.uint8 if R.random()<.5 else np.uint16)
                    x=np.frombuffer(x.tobytes(),np.uint32); W[o*16:o*16+len(x)]=x[:len(W)-o*16]
            if q>>28==2:
                m=R.random(16)<s.plist; o=np.nonzero(m)[0]*64
                b=R.integers(0,3,len(o)); W[o+2]=b; W[o+3]=b+np.array((0,1,1,2,2,3))[R.integers(0,6,len(o))]; W[o+4]=R.random(len(o))<.8
            for ad,vv in s.ovm.items():
                if ad&~0xfff==q: W[(ad&0xfff)>>2]=vv&0xffffffff
            uc.mem_write(q,W.tobytes())
        return True
    def val(s,R):
        x=R.random()
        if x<s.psmall: return R.choice(s.small)
        return R.choice(s.pool)
    def wild(s,uc,acc,addr,size,val,ud):
        # .text is read near the pc only (literal pools)
        pc=uc.reg_read(UC_ARM_REG_PC)
        if addr<s.text[0] or abs(addr-pc)>5000: s.insane|=2
        elif not s.base and struct.unpack('<I',uc.mem_read(pc,4))[0]>>16&15!=15: s.insane|=2   # not a literal
    def rdh(s,uc,acc,addr,size,val,ud):
        if addr&(size-1) and size<=4: s.insane|=1
        if STACK<=addr<STACK+0x100000: return
        if len(s.reads)<3000: s.reads.append(addr&~3)
    def wr(s,uc,acc,addr,size,val,ud):
        if addr<0x100000 and not s.lo<=addr<s.hi or addr&(size-1): s.insane|=1
        if STACK<=addr<STACK+0x100000: return
        s.pend[(addr,size)]=val&((1<<(8*size))-1); s.rec.append(addr-8); 
    def wrd(s,uc,acc,addr,size,val,ud): s.pend[('D',s.data(addr),size)]=val&((1<<(8*size))-1)
    def cpy(s,a):
        for o,z,n in s.img.copy:
            if o<=a-s.base<o+max(z,1): return 'I:%s+%x'%(n,a-s.base-o)
    def data(s,a):
        if s.cpy(a): return s.cpy(a)
        if a not in s.dm: s.dm[a]=len(s.dm)
        return 'D%d'%s.dm[a]
    def norm(s,v,deref=0):
        t=s.norm1(v,deref)
        if s.base: return t
        v&=0xffffffff
        return V(t,tuple(s.rd(v+4*i) for i in range(deref)) if t[:2]=='S{' else 'S' if t=='S' else v)
    def norm1(s,v,deref=0):
        v&=0xffffffff
        if STACK<=v<STACK+0x100000:
            if deref: return 'S{'+','.join(s.norm(s.rd(v+4*i)) for i in range(deref))+'}'
            return 'S'
        if s.lo<=v<s.hi:
            if s.text[0]<=v<s.text[1]: 
                n=s.img.fn.get(v-s.base)
                # non-PIC: a random number inside .text is the same on both sides
                if n is None and not s.base and v-s.base not in s.img.plt: return '%x'%v
                return 'F:'+(n if n and not n.startswith('FUN_') else '?')
            if v-s.base in s.img.plt: return 'F:'+s.img.plt[v-s.base]
            if s.cpy(v): return s.cpy(v)
            if s.ro[0]<=v<s.ro[1]:
                b=bytes(s.uc.mem_read(v,min(200,s.ro[1]-v))); 
                # vtables and meta objects of a non-PIC executable are here too
                if not s.base and sum(s.lo+0x1000<=q<s.hi for q in struct.unpack('<4I',b[-v&3:][:16].ljust(16,b'\0')))>1: return s.data(v)
                t=b.split(b'\0')[0]
                if t and all(32<=c<127 or c in(9,10) or c>=0x80 for c in t): return repr(re.sub('^/.*/(sysroots/[^/]*|build/compat|MeeGo/telephony-headers)/','/',t.decode('latin1')))
                return 'ro:'+b[:16].hex()
            return s.data(v)
        if v>>28==STUB>>28: return 'F'
        return '%x'%v
    def rd(s,a):
        try: return struct.unpack('<I',s.uc.mem_read(a,4))[0]
        except UcError:
            s.unm(s.uc,0,a,4,0,0); return struct.unpack('<I',s.uc.mem_read(a,4))[0]
    def flush(s):
        if s.pend:
            L=[V(('%x'%k[0] if k[0]!='D' else k[1])+':%d'%k[-1]+'='+s.norm(v),(k,getattr(s.norm(v),'raw',v))) for k,v in s.pend.items()]
            L.sort(key=lambda q:str(q))
            s.trace.append(('W',)+tuple(L)); s.pend={}
    def go(s,addr,sig,seed,consts,ovm={},ovr={},ova={},maxb=int(os.environ.get('MAXB',1500)),maxev=int(os.environ.get('MAXEV',150))):
        uc=s.uc; s.seed=seed; s.nb=0; s.lim=0; s.fp=s.fps.get(addr); s.ovm=ovm; s.reads=[]; s.rets=[]; s.insane=0; s.edges=set(); s.prev=0; s.maxb=maxb
        for q in s.pages: uc.mem_unmap(q,0x1000)
        s.pages=[]
        for v,d in s.rw: uc.mem_write(s.base+v,d)
        uc.mem_write(SP0-0x4000,b'\0'*0x5000)
        R=random.Random(seed*7919+1)
        s.pool=[POOL0+R.randrange(0x10000)*0x100 for _ in range(R.choice((12,40,200)))]
        s.small=[0,0,0,1,1,1,2,2,3,4,5,6]+consts+(FL if s.fp else []); s.plist=R.choice((.2,.5,.9)); s.psmall=R.choice((.4,.6,.75))
        s.chars=np.array([v for v in consts if 32<=v<127]) if R.random()<.6 else ()
        s.nsmall=np.array([q&0xffffffff for q in s.small],dtype=np.uint64); s.npool=np.array(s.pool,dtype=np.uint64)
        s.pend={}; s.rec=[]; s.dm={}; s.xtra={}; s.trace=[]; cnt=collections.Counter(); nnew=0
        _,ps=P(sig)
        args=[R.choice(s.pool)] if '::' in sig.split('(')[0] or 1 else []
        for p in ps:
            if p in('double','float','qreal'): continue
            if p=='bool': args.append(R.randrange(2))
            elif p[-1] in '*&' : args.append(R.choice(s.pool))
            elif p.startswith(('Q','Tp')) and not p.startswith(('Qt::','QtMsg')): args.append(R.choice(s.pool))
            else: args.append(R.choice(s.small) if R.random()<.7 else wide(R,consts))
        if s.free and seed&1: args=args[1:] 
        elif not s.free and R.random()<.4: args=[R.choice(s.pool)]+args   # hidden result pointer
        while len(args)<8: args.append(R.choice(s.pool))
        for i,vv in ova.items(): args[i]=vv
        s.nargs=len(args)
        for i in range(4): uc.reg_write(REG[i],args[i]&0xffffffff)
        uc.mem_write(SP0,struct.pack('<4I',*[a&0xffffffff for a in args[4:8]]))
        for r in DR: uc.reg_write(r,fpval(R))
        uc.reg_write(UC_ARM_REG_SP,SP0); uc.reg_write(UC_ARM_REG_LR,END)
        for r in(UC_ARM_REG_R4,UC_ARM_REG_R5,UC_ARM_REG_R6,UC_ARM_REG_R7,UC_ARM_REG_R8,UC_ARM_REG_R9,UC_ARM_REG_R10,UC_ARM_REG_R11,UC_ARM_REG_R12): uc.reg_write(r,0)
        # unpatch the function under test
        a0=s.base+addr; d,i=s.img.find(addr); uc.mem_write(a0,bytes(d[i:i+8]))
        uc.ctl_remove_cache(a0,a0+8)
        pc=a0; s.end='?'; ret=None
        while True:
            try: uc.emu_start(pc,END)
            except UcError as e:
                pc=uc.reg_read(UC_ARM_REG_PC)
                if s.lo<=pc<s.hi: s.end='err %s @%x'%(e,pc-s.base+s.img.lo); s.insane|=0 if s.text[0]<=pc<s.text[1] else 2; break
            else:
                pc=uc.reg_read(UC_ARM_REG_PC)
                if s.lim: s.end='limit'; break
            if pc==END: s.end='ret'; ret=uc.reg_read(UC_ARM_REG_R0); s.d0='%016x'%uc.reg_read(UC_ARM_REG_D0); break
            # a stub call
            if pc>=IMP and (pc&~3) in s.img.dimp: n=s.img.dimp[pc&~3]
            elif pc>>28==STUB>>28 and pc-STUB in s.img.fn: n=s.img.fn[pc-STUB]
            else: n='ind@%x'%pc
            r=list(uc.reg_read_batch(REG)); sp=uc.reg_read(UC_ARM_REG_SP); lr=uc.reg_read(UC_ARM_REG_LR)
            cnt[n]+=1; k=cnt[n]
            if 'QObject::connect(' in n or 'invokeMethod' in n: s.lrs.add(lr-s.base)
            R2=random.Random('%d/%s/%d'%(seed,n,k))
            nm,pp=P(n)
            s.flush()
            if nm is None or n.startswith('ind@'): a=[s.norm(r[0])] ; na=1
            else:
                ip=[p for p in pp if p not in('double','float','...')]; nf=len(pp)-len(ip)
                na=len(ip)+(1 if '::' in nm and not nm.startswith(('Qt::',)) else 0)
                a=[]
                off=na-len(ip)
                vals=r+[s.rd(sp+4*j) for j in range(max(0,na-4))]
                for j in range(na):
                    p=ip[j-off] if j>=off else ''
                    de=1 if p.endswith('const&') else 0
                    if de and p.startswith(('QPointF','QSizeF')): de=4
                    if de and p.startswith(('QRectF',)): de=8
                    x=s.norm(vals[j],de)
                    if p=='bool': x=s.norm(vals[j]&0xff)
                    a.append(x)
                nw=sum(2 if p=='double' else 1 for p in pp if p in('double','float'))
                a+= ['%08x'%(uc.reg_read(DR[j//2])>>32*(j&1)&0xffffffff) for j in range(nw) if j<16]
            # the argument after the declared ones: real for a hidden result pointer, else noise
            j=1 if nm is None or n.startswith('ind@') else na
            s.xtra[len(s.trace)]=s.norm(r[j] if j<4 else s.rd(sp+4*(j-4)))
            s.trace.append((n,)+tuple(a))
            if any(n.split('(')[0]==q for q in NORET) or len(s.trace)>maxev: s.end='stop'; break
            x=R2.random()
            if n.startswith(('operator new','malloc')): v=NEW0+nnew*0x1000; nnew+=1
            elif 'nextNode' in n and x<.6 and s.rec: v=R2.choice(s.rec[-4:])
            elif BOOL.search(n): v=R2.randrange(2)
            elif x<.2: v=0
            elif x<.35: v=1
            elif x<.55: v=R2.choice(s.small)
            else: v=R2.choice(s.pool)
            # objects returned on the stack get one word, -o tells the size of larger ones
            nw=next((z for q,z in RESW if q in n),1 if nm is not None and not n.startswith('ind@') else 0)
            if STACK<=r[0]<STACK+0x100000 and '~' not in n and nw:
                uc.mem_write(r[0]&~3,struct.pack('<%dI'%nw,*[s.val(R2)&0xffffffff for _ in range(nw)]))
                if '::operator=' in n or n.split('(')[0].split('::')[-1] in n.split('::')[0:1]: v=r[0]
            # results through pointers: C functions get two words, a non-const reference or pointer one
            # or the size of the class
            if '(' not in n: outs=[(q,2) for q in r[1:]]
            elif nm is not None: outs=[(vals[j],OUTW.get(ip[j-off].rstrip('*&'),1)) for j in range(na) if j>=off and ip[j-off][-1] in '*&' and 'const' not in ip[j-off]]
            else: outs=[]
            for q,w in outs:
                if STACK<=q<STACK+0x100000 and not q&3 and R2.random()<.6:
                    uc.mem_write(q,struct.pack('<%dI'%w,*[(wide(R2,consts) if R2.random()<.5 else s.val(R2))&0xffffffff for _ in range(w)]))
            if n.startswith(('QListData::detach_grow(','QListData::append(')):
                d=s.rd(r[0]); b,e=s.rd(d+8),s.rd(d+12); m=e-b
                if not 0<=m<20 or b>1000: b,e,m=0,0,0; uc.mem_write(d+8,struct.pack('<I',0))
                uc.mem_write(d+12,struct.pack('<I',e+1)); v=d+20+4*b
                if 'grow' in n: uc.mem_write(r[1],struct.pack('<I',m))
                else: v=d+20+4*e
            if (n,k) in ovr and 'QListData' not in n: v=ovr[n,k]
            s.rets.append((n,k))
            uc.reg_write(UC_ARM_REG_R0,v&0xffffffff)
            uc.reg_write(REG[1],s.pool[k%len(s.pool)]); uc.reg_write(REG[2],s.pool[(k+1)%len(s.pool)]); uc.reg_write(REG[3],s.pool[0]); uc.reg_write(UC_ARM_REG_R12,0xdead0000)
            for q in (DR if s.fp else ()): uc.reg_write(q,fpval(R2))
            pc=lr
        s.flush()
        # restore the patch
        if addr in s.img.stubs and s.img.fn[addr] not in s.thru:
            uc.mem_write(a0,struct.pack('<II',0xe51ff004,s.img.stubs[addr])); uc.ctl_remove_cache(a0,a0+8)
        return s.trace,s.end,None if ret is None else s.norm(ret)
