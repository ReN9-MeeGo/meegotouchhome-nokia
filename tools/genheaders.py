#!/usr/bin/env python3
"""Write the headers of the Q_OBJECT classes into src/ (flat), from the moc data
(build/meta.txt), the vtables (classinfo.json, vnames.json), the operator new sizes
(build/ctors.json) and tools/hdrspec.txt (constructors, public functions, members).
Existing headers are left alone unless --force: once a unit is being written its header is
edited by hand. Usage: genheaders.py [--force]"""
import json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
J = lambda n: json.load(open(os.path.join(HERE, n)))
CI, FI, UNITS = J('classinfo.json'), J('funcinfo.json'), J('units.json')
force = '--force' in sys.argv
only = [a for a in sys.argv[1:] if not a.startswith('--')]

def demangle(names):
    out = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True,
                         text=True).stdout.split('\n')
    return dict(zip(names, out))


# ---- moc metadata from build/meta.txt
META = {}
cur = None
for line in open(os.path.join(ROOT, 'build/meta.txt')):
    m = re.match(r'class (\S+) : (\S+)', line)
    if m:
        cur = META[m.group(1)] = dict(methods=[], props=[], cinfo=[])
        continue
    m = re.match(r'\s+(private|protected|public)\s+(method|signal|slot|constructor)\s+(.*?) (\w+)\((.*?)\)  \[params "(.*?)"', line)
    if m and cur is not None:
        cur['methods'].append(dict(access=m.group(1), kind=m.group(2), ret=m.group(3),
                                   name=m.group(4), args=m.group(5), params=m.group(6)))
        if 'flags=0x2' in line:   # cloned: a default argument of the method before
            cur['methods'][-1]['clone'] = True
        t = re.search(r'tag "(\w+)"', line)
        if t:
            cur['methods'][-1]['tag'] = t.group(1)
        continue
    m = re.match(r'\s+Q_PROPERTY\((.*) (\w+)\) flags=(\S+) (.*?) typeid', line)
    if m and cur is not None:
        cur['props'].append((m.group(1), m.group(2), m.group(4).split()))
        continue
    m = re.match(r'\s+Q_CLASSINFO\((.*)\)', line)
    if m and cur is not None:
        cur['cinfo'].append(m.group(1))

# functions of a class by name, with demangled signature
BYCLS = {}
for a, f in FI.items():
    if f.get('class') and f.get('demangled'):
        BYCLS.setdefault(f['class'], []).append(f)

RET = {'rowCount': 'int', 'data': 'QVariant', 'removeRows': 'bool', 'event': 'bool', 'eventFilter': 'bool', 'sceneEvent': 'bool', 'sceneEventFilter': 'bool',
       'boundingRect': 'QRectF', 'shape': 'QPainterPath', 'sizeHint': 'QSizeF',
       'itemChange': 'QVariant', 'inputMethodQuery': 'QVariant', 'type': 'int',
       'createStyleContainer': 'MWidgetStyleContainer *', 'styleType': 'const char *',
       'validate': 'QValidator::State', 'duration': 'int', 'isRegistered': 'bool',
       'registeredName': 'QString', 'registerService': 'bool', 'font': 'QFont',
       'contains': 'bool', 'opaqueArea': 'QPainterPath', 'focusNextPrevChild': 'bool',
       'extension': 'QVariant', 'supportsExtension': 'bool', 'collidesWithItem': 'bool',
       'collidesWithPath': 'bool', 'isObscuredBy': 'bool', 'windowFrameEvent': 'bool',
       'windowFrameSectionAt': 'Qt::WindowFrameSection', 'launch': 'int'}
PROTECTED = re.compile(r'(Event|Filter|^paint|^draw|^setupModel|^updateData|^applyStyle|'
                       r'^createContent|^retranslateUi|^notifyItemChange|^itemChange|'
                       r'^timerEvent|^childEvent|^customEvent|^connectNotify|^disconnectNotify|'
                       r'^update(CurrentTime|Direction|State)$)')


def own_method(cls, mangled):
    """(name, args, const) of mangled X::name(args) [const], or None."""
    d = DM.get(mangled, '')
    m = re.fullmatch(r'%s::(~?\w+)\((.*)\)( const)?' % re.escape(cls), d)
    return (m.group(1), m.group(2), bool(m.group(3))) if m else None


allm = set()
for d in CI.values():
    for off, sl in d.get('slots', []):
        allm.update(s for s in sl if s and s.startswith('_Z'))
DM = demangle(sorted(allm))


def primary(cls):
    d = CI.get(cls, {})
    for off, sl in d.get('slots', []):
        if off == 0:
            return sl
    return []


def base_count(cls):
    """number of vtable slots inherited from the primary base"""
    d = CI[cls]
    if not d['bases']:
        return 0
    b = d['bases'][0][0]
    if b in CI:
        return len(primary(b))
    sl = primary(cls)
    for i, s in enumerate(sl):
        if s is None or '__vslot' in (s or ''):
            return i
    return len(sl)


VNAMES = json.load(open(os.path.join(HERE, 'vnames.json'))) if os.path.exists(os.path.join(HERE, 'vnames.json')) else {}


def nslots(cls):
    return len(primary(cls))


def introducer(cls, idx):
    cur = cls
    while True:
        b = CI[cur]['bases'][0][0] if CI[cur]['bases'] else None
        if b in CI and nslots(b) > idx:
            cur = b
        else:
            return cur


def vname(cls, i):
    """(introducing class, method name) of an unnamed vtable slot named by vslots.py"""
    intro = introducer(cls, i)
    return intro, VNAMES.get(intro, {}).get(str(i))


def meta_method(cls, name):
    for m in META.get(cls, {}).get('methods', []):
        if m['name'] == name:
            return m
    return None


def virtuals(cls):
    """[(access, decl, slot method or None)] for the destructor and the vtable entries X
    defines. Virtual slots (tools/vnames.json, from vslots.py) come with their moc method."""
    out = []
    sl = primary(cls)
    nb = base_count(cls)
    for i, s in enumerate(sl):
        if s and s.endswith(('10metaObjectEv', '11qt_metacastEPKc', '11qt_metacallEN11QMetaObject4CallEiPPv')):
            continue
        if s and re.search(r'D0Ev$', s):
            continue
        if s and re.search(r'D1Ev$', s):
            if own_method(cls, s):
                out.append(('public', 'virtual ~%s();' % cls, None))
            continue
        new = i >= nb
        own_placeholder = s is not None and s.startswith(cls + '__vslot')
        if s is None or '__vslot' in s:
            if not (new or own_placeholder):
                continue
            intro, name = vname(cls, i)
            pure = ' = 0' if s is None else ''
            if name:
                m = meta_method(cls, name)
                if m:
                    out.append(('%s slots' % m['access'], method_decl(cls, m, virtual=True, pure=pure), m))
                    continue
                for c2 in [intro] + sorted(META):   # declared as a slot in some subclass
                    m = meta_method(c2, name)
                    if m:
                        out.append(('public', method_decl(c2, m, virtual=True, pure=pure), None))
                        break
                if m:
                    continue
            out.append(('public', 'virtual void vslot%d()%s;' % (i, pure), None))
            continue
        om = own_method(cls, s)
        if not om:
            if new:
                out.append(('public', '// vtable slot %d: %s' % (i, DM.get(s, s)), None))
            continue
        name, args, const = om
        m = meta_method(cls, name)
        if m and m['kind'] == 'slot':
            out.append(('%s slots' % m['access'], method_decl(cls, m, virtual=True), m))
            continue
        ret = RET.get(name, 'void')
        acc = 'protected' if PROTECTED.search(name) else 'public'
        out.append((acc, 'virtual %s%s%s(%s)%s;' % (ret, '' if ret.endswith('*') else ' ', name,
                                                   args, ' const' if const else ''), None))
    return out


def vtable_names(cls):
    return {own_method(cls, s)[0] for s in primary(cls) if s and own_method(cls, s)}


def method_decl(cls, m, virtual=False, pure=''):
    """declaration of a signal/slot with the target's parameter types"""
    want = '%s(%s)' % (m['name'], m['args'])
    cands = [f for f in BYCLS.get(cls, []) if f.get('signal') == want or f.get('moc_sig') == want]
    names = [p for p in m['params'].split(',')] if m['params'] else []
    if cands:
        args = re.fullmatch(r'.*?\((.*)\)( const)?', cands[0]['demangled']).group(1)
        const = cands[0]['demangled'].endswith(' const')
    else:
        args, const = m['args'], False
    types = split_args(args)
    if types == ['void']:
        types = []
    parts = []
    mt = split_args(m['args'])   # moc spells the types as the header does (uint, qreal, typedefs)
    if len(mt) == len(types):
        types = [mt[k] + ' const&' if t.endswith(' const&') else mt[k] for k, t in enumerate(types)]
    for k, t in enumerate(types):
        n = names[k] if k < len(names) and names[k] else ''
        parts.append(fmt_param(t, n))
    ret = m['ret'] if m['ret'] != 'void' else 'void'
    virt = 'virtual ' if virtual else ''
    return '%s%s %s(%s)%s%s;' % (virt, ret, m['name'], ', '.join(parts), ' const' if const else '', pure)


def split_args(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


def fmt_param(t, n):
    m = re.fullmatch(r'(.*) const&', t)
    if m:
        return 'const %s &%s' % (m.group(1), n)
    m = re.fullmatch(r'(.*) const\*', t)
    if m:
        return 'const %s *%s' % (m.group(1), n)
    if t.endswith('*') or t.endswith('&'):
        return '%s %s%s' % (t[:-1], t[-1], n)
    return '%s%s%s' % (t, ' ' if n else '', n)


def prop_decl(cls, p):
    t, n, flags = p
    s = 'Q_PROPERTY(%s %s' % (t, n)
    if 'READ' in flags:
        s += ' READ %s' % n
    if 'WRITE' in flags:
        s += ' WRITE set%s%s' % (n[0].upper(), n[1:])
    return s + ')'


MOCRANGE = {}   # class -> (start, end) of its moc unit


def prop_type(t):
    return 'const QPixmap *' if t == 'const QPixmap*' else t + ' '


# ---- tools/hdrspec.txt
SPEC = {}
cur = None
for line in open(os.path.join(HERE, 'hdrspec.txt')):
    line = line.rstrip('\n')
    if not line or line.startswith('#'):
        continue
    m = re.fullmatch(r'\[(\w+)\]', line)
    if m:
        cur = SPEC[m.group(1)] = dict(inc=[], fwd=[], pub=[], prot=[], priv=[], body=[], raw=[])
        continue
    k, rest = line.split(' ', 1)
    if k == 'inc':
        cur['inc'].append(rest)
    elif k == 'fwd':
        cur['fwd'] += rest.split()
    elif k == 'raw':
        cur['raw'].append(rest)
    elif k in ('pub', 'prot', 'priv'):
        decl, addr = rest.rsplit(' @', 1)if ' @' in rest else (rest, None)
        cur[k].append((decl, addr))
    elif k == 'macro':
        cur['body'].append((None, rest))
    elif k == 'mem':
        off, d = rest.split(' ', 1)
        cur['body'].append((int(off, 16), d))
EMPTY = dict(inc=[], fwd=[], pub=[], prot=[], priv=[], body=[], raw=[])
NEWSIZE = {c: d.get('size', []) for c, d in json.load(open(os.path.join(ROOT, 'build/ctors.json'))).items()}
MEMBERS = {}


def in_moc(cls):
    r = MOCRANGE.get(cls)
    return {f['name'] for a, f in FI.items() if r and r[0] <= int(a, 16) < r[1] and f.get('class') == cls}


def class_text(cls):
    d = CI[cls]
    sp = SPEC.get(cls, EMPTY)
    lines = []
    if NEWSIZE.get(cls):
        lines.append('// sizeof %#x (operator new)' % NEWSIZE[cls][0])
    bases = ', '.join('public %s' % b for b, off in d['bases'])
    lines += ['class %s : %s' % (cls, bases), '{']
    if 'staticMetaObject' in d:
        lines.append('    Q_OBJECT')
    meta = META.get(cls, dict(methods=[], props=[], cinfo=[]))
    for ci in meta['cinfo']:
        lines.append('    Q_CLASSINFO(%s)' % ci)
    for p in meta['props']:
        lines.append('    ' + prop_decl(cls, p))
    for o, m in sp['body']:
        if o is None and not m.startswith('M_STYLABLE'):
            lines.append('    ' + m)
    im = in_moc(cls)
    byacc = {'public': [], 'protected': [], 'private': []}
    for k, a in (('pub', 'public'), ('prot', 'protected'), ('priv', 'private')):
        for decl, addr in sp[k]:
            semi = '' if decl.endswith('}') else ';'
            byacc[a].append('    %s%s%s' % (decl, semi, '   // %s' % addr if addr and addr != '-' else ''))
    ctors = [x for x in byacc['public'] if re.match(r'\s+(explicit )?%s\(' % cls, x)]
    rest = [x for x in byacc['public'] if x not in ctors]
    lines += ['', 'public:'] + ctors
    macro = [m for o, m in sp['body'] if o is None]
    A = []
    for a_, decl, sm in virtuals(cls):
        if macro and not macro[0].startswith('M_CONTROLLER') and ('styleType()' in decl or 'createStyleContainer()' in decl):
            continue
        if any(n and re.search(r'virtual .*\b%s\(' % re.escape(n), x) for x in rest for n in [(re.search(r'(\w+)\(', decl) or [0, ''])[1]]):
            continue
        if 'vslot' in decl and cls == 'TpClientHandler':
            continue
        if decl.startswith('virtual ~'):
            if any(n.endswith('D1Ev') for n in im):
                decl = decl[:-1] + ' {}'
            lines.append('    ' + decl)
            continue
        A.append((a_, decl, sm['name'] if sm else None))
    lines += rest
    for p in meta['props']:
        t, n, flags = p
        lines.append('    %s %s() const;' % (t, n))
        if 'set%s%s' % (n[0].upper(), n[1:]) not in {m['name'] for m in meta['methods']}:
            lines.append('    void set%s%s(%s %s);' % (n[0].upper(), n[1:], t, n))
    sig = [m for m in meta['methods'] if m['kind'] == 'signal']
    if sig:
        lines += ['', 'signals:'] + ['    ' + x for x in decls(cls, sig)]
    vslotnames = {n for x, y, n in A if n}
    acc = None
    for a_, decl, n in A:
        if n:
            continue
        if a_ != acc:
            lines += ['', '%s:' % a_]
            acc = a_
        lines.append('    ' + decl)
    slots_ = [m for m in meta['methods'] if m['kind'] != 'signal']
    acc = None
    i = 0
    for m, decl in zip_decls(cls, slots_):
        a_ = '%s slots' % m['access'] if m['kind'] == 'slot' else m['access']
        if a_ != acc:
            lines += ['', '%s:' % a_]
            acc = a_
        pure = ''
        if m['name'] in vslotnames:
            v = [y for x, y, n in A if n == m['name']][0]
            decl = 'virtual ' + decl
            if v.endswith('= 0;'):
                decl = decl[:-1] + ' = 0;'
        lines.append('    ' + ('Q_INVOKABLE ' if m['kind'] == 'method' else '') + decl)
    if byacc['protected']:
        lines += ['', 'protected:'] + byacc['protected']
    if byacc['private']:
        lines += ['', 'private:'] + byacc['private']
    members = []
    for o, m in sp['body']:
        if o is None:
            if m.startswith('M_STYLABLE'):
                members += ['    ' + m, 'private:']
        else:
            t = m
            members.append('    %s;%s// %#04x' % (t, ' ' * max(1, 44 - len(t)), o))
            MEMBERS.setdefault(cls, {})[o] = re.search(r'(\w+)$', t).group(1)
    if members:
        lines += ['', 'private:' if cls not in HASDERIVED else 'protected:'] + members
    lines.append('};')
    return '\n'.join(lines)


HASDERIVED = {b for d in CI.values() for b, o in d.get('bases', [])}


def zip_decls(cls, ms):
    """moc methods with cloned ones folded into default arguments"""
    out = []
    raw = {id(m): m for m in ms}
    k = 0
    while k < len(ms):
        m = ms[k]
        n = 0
        while k + 1 < len(ms) and ms[k + 1]['name'] == m['name'] and 'clone' in ms[k + 1]:
            n += 1
            k += 1
        decl = method_decl(cls, m)
        if n:
            head, args, tail = re.fullmatch(r'(.*?\()(.*)(\)[^)]*)', decl).groups()
            al = split_args(args)
            for i in range(len(al) - n, len(al)):
                t = al[i]
                dv = '0' if '*' in t or re.match(r'(u?int|qreal)\b', t) else 'true' if t.startswith('bool') else \
                    'QString()' if 'QString' in t else re.sub(r'^const | ?&?\w+$', '', t) + '()'
                al[i] = '%s = %s' % (t, dv)
            decl = head + ', '.join(al) + tail
        if m.get('tag'):
            decl = m['tag'] + ' ' + decl
        out.append((m, decl))
        k += 1
    return out


def decls(cls, ms):
    return [d for m, d in zip_decls(cls, ms)]


def style_text(cls):
    d = CI[cls]
    model = d['bases'][0][0].endswith('Model')
    base = d['bases'][0][0]
    stem = cls.lower()
    out = ['#ifndef %s_H' % stem.upper(), '#define %s_H' % stem.upper(), '', '#include <%s>' % base.replace('MButtonModel', 'mbuttonmodel.h').replace('MButtonStyle', 'mbuttonstyle.h')]
    if not model:
        for t in ('QPixmap', 'QFont', 'QColor'):
            if any(t in p[0] for p in META[cls]['props']):
                out.append('#include <%s>' % t)
    out += ['', 'class %s : public %s' % (cls, base), '{', '    Q_OBJECT', '    %s(%s)' % ('M_MODEL_INTERNAL' if model else 'M_STYLE_INTERNAL', cls)]
    out = out[:-1] + ['    M_MODEL(%s)' % cls if model else '    M_STYLE(%s)' % cls, '']
    for t, n, flags in META[cls]['props']:
        up = n[0].upper() + n[1:]
        if model:
            out.append('    M_MODEL_PROPERTY(%s, %s, %s, true, %s)' % (t, n, up, 'false' if t == 'bool' else t + '()'))
        elif t.endswith('*'):
            out.append('    M_STYLE_PTR_ATTRIBUTE(%s, %s, %s)' % (t.replace('const ', ''), n, up))
        else:
            out.append('    M_STYLE_ATTRIBUTE(%s, %s, %s)' % (t, n, up))
    out += ['};', '']
    if not model:
        exp = 'M_EXPORT ' if cls == 'SliderWidgetStyle' else ''
        out += ['class %s%sContainer : public %sContainer' % (exp, cls, base), '{', '    M_STYLE_CONTAINER(%s)' % cls] + (['    M_STYLE_MODE(Focused)'] if cls == 'CButtonStyle' else []) + ['};', '']
    return '\n'.join(out + ['#endif', ''])


def text_sigs(cls):
    return ' '.join(m['args'] for c in cls for m in META.get(c, dict(methods=[]))['methods'])


units = [(n, r['start'], r['end']) for n, r in UNITS.items() if n.startswith('moc_')]
members, local_hdr = {}, {}
for cls, d in CI.items():
    if 'staticMetaObject' not in d:
        continue
    mo = [int(a, 16) for a, f in FI.items() if f['name'] == '_ZNK%s10metaObjectEv' % d['mangled']]
    for n, s, e in units:
        if mo and s <= mo[0] < e:
            members.setdefault(n, []).append((mo[0], cls))
            MOCRANGE[cls] = (s, e)
            local_hdr[cls] = n[4:]
written = 0
for n, s, e in units:
    stem = n[4:]
    path = os.path.join(ROOT, 'src', stem + '.h')
    cls = [c for a, c in sorted(members.get(n, []))]
    if not cls or stem.startswith('sliderwidget'):
        continue
    if re.search('style$|[^g]model$', stem) and cls[0].endswith(('Style', 'Model')):
        text = style_text(cls[0])
    else:
        incs, fwd, raw = [], [], []
        for c in cls:
            sp = SPEC.get(c, EMPTY)
            bh = []
            for b, off in CI[c]['bases']:
                h = '"%s.h"' % local_hdr[b] if b in local_hdr else '<%s>' % b.split('<')[0].replace('Tp::', 'TelepathyQt4/').replace('MDialogView', 'mdialogview.h').replace('MListItemView', 'mlistitemview.h')
                if local_hdr.get(b) != stem:
                    bh.append(h)
            sigs = ' '.join(method_decl(c, m) for m in META.get(c, dict(methods=[]))['methods'])
            if 'Call::' in sigs:
                bh.append('"call.h"')
            if 'Dialer::' in sigs:
                bh.append('<dialbutton.h>')
            incs += [h for h in bh + sp['inc'] if h not in incs]
            for t in re.findall(r'\b([A-Z]\w+(?:::\w+)?) \*', sigs):
                if t.startswith('Tp::') and '<TelepathyQt4/PendingOperation>' not in incs and t == 'Tp::PendingOperation':
                    incs.append('<TelepathyQt4/PendingOperation>')
                elif not t.startswith('Tp::'):
                    fwd.append(t)
            fwd += sp['fwd']
            raw += sp['raw']
        order = {'<': 0, '"': 1}
        incs = sorted(incs, key=lambda h: order[h[0]])
        have = {re.sub(r'\W|\.h$', '', h).lower() for h in incs} | {c.lower() for c in cls}
        fwd = sorted({f for f in fwd if f.split('::')[-1].lower() not in have and (f in local_hdr or '::' in f or f[0] in 'QMAC')})
        body = ['#ifndef %s_H' % stem.upper(), '#define %s_H' % stem.upper(), '', '#include "calluicommon.h"'] + ['#include %s' % h for h in incs] + ['']
        for f in fwd:
            body.append('namespace %s { class %s; }' % tuple(f.split('::')) if '::' in f else 'class %s;' % f)
        if 'SupplementaryServices::' in text_sigs(cls):
            body += ['using namespace Cellular;', '']
        body += raw + ([''] if fwd or raw else [])
        body += [class_text(c) + '\n' for c in cls]
        text = '\n'.join(body + ['#endif', ''])
    if os.path.exists(path) and not force:
        continue
    open(path, 'w').write(text)
    written += 1
json.dump(MEMBERS, open(os.path.join(HERE, 'members.json'), 'w'), indent=1, sort_keys=True)
print('wrote %d headers' % written)
