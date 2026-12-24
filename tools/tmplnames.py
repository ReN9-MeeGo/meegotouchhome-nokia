#!/usr/bin/env python3
"""Names for the template instances (QList<T>::free, QMap<K,T>::node_create ...) in the target:
instantiates every container type of src/*.h plus the types in EXTRA, compares the code with
the functions that are still FUN_ and stores unique matches in tools/manual_names.json.
Instances with equal code (QList<A*> and QList<B*>) are ambiguous: listed, not named, unless
--guess. Units with an object in build/base are searched as well. Run make rescan afterwards."""
import glob, json, os, re, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
sys.path.insert(0, H)
argv, sys.argv = sys.argv, ['x', 'no-such-unit']
_o = sys.stdout; sys.stdout = open(os.devnull, 'w')
import quickreport as Q
sys.stdout = _o
EXTRA = ['QList<QString>', 'QList<int>', 'QList<uint>', 'QMap<QString, QVariant>', 'QHash<QString, QVariant>',
         'QHash<int, int>', 'QHash<uint, int>', 'QHash<QString, int>', 'QMap<QString, QString>', 'QList<MNotification *>', 'QList<QVariant>',
         'QList<QGraphicsItem *>', 'QList<const char *>', 'QList<QObject *>', 'QList<QUrl>', 'QHash<QString, Call::EndReason>',
         'QHash<uint, Call::EndReason>', 'QHash<int, Call::EndReason>', 'QList<Tp::ContactPtr>', 'QSet<Tp::ContactPtr>', 'QSet<QString>',
         'QList<CallData *>', 'QList<CallContactPtr>', 'QList<Tp::ChannelPtr>', 'QList<QPointF>', 'QList<QSizeF>']
src = ''.join(open(h).read() for h in glob.glob(R + '/src/*.h'))
types = set(EXTRA)
for m in re.finditer(r'\bQ(?:List|Map|Hash|Set|Queue|Vector|Pointer|SharedPointer|WeakPointer|Stack|Flags)<', src):
    d, k = 0, m.end() - 1
    while True:
        d += (src[k] == '<') - (src[k] == '>'); k += 1
        if d == 0: break
    types.add(re.sub(r'\s+', ' ', src[m.start():k]))
types = sorted(types)
flags = subprocess.run(['make', '-n', '-W', 'src/container.h', 'build/base/moc_container.o'], cwd=R, capture_output=True, text=True).stdout
cc = [l for l in flags.split('\n') if ' -c ' in l and 'moc_container.cpp' in l][0].strip()
os.makedirs(R + '/build/tmpl', exist_ok=True)
inc = ''.join('#include "%s"\n' % os.path.basename(h) for h in sorted(glob.glob(R + '/src/*.h')) if 'rtcomtp' not in h)
inc += '#include <MNotification>\n#include <QUrl>\n#include <QSet>\n'


def compile(name, body):
    f = '%s/build/tmpl/%s.cpp' % (R, name)
    if not os.path.exists(f[:-3] + 'o') or open(f).read() != inc + body:
        open(f, 'w').write(inc + body)
        r = subprocess.run(cc.replace('build/base/moc_container.o', f[:-3] + 'o').replace('build/moc/moc_container.cpp', f)
                           + ' -w -Isrc', shell=True, cwd=R, capture_output=True, text=True)
        if r.returncode:
            return [e for e in r.stderr.split('\n') if 'error' in e][:2] or ['?']
    return None


F = {}
def take(o):
    for n, ins in Q.funcs(o).items():
        if re.match(r'_ZN?K?\d+Q\w+I', n): F.setdefault(n, Q.norm(ins))
for i, t in enumerate(types):
    n = re.sub(r'\W+', '_', t)[:80]
    base = t[:t.index('<')]
    if base == 'QFlags': continue
    # Q_DECLARE_TYPEINFO of the headers applies; the inline members are emitted too
    body = 'template class %s;\n' % t
    e = compile(n, body)
    if e and base in ('QList', 'QQueue'):      # no operator==: the usual members only
        e = compile(n, 'void use(%s &a, const %s &b) { a.append(b.at(0)); a = b; a.detach(); a.begin(); a.clear(); a.takeAt(0); a += b; }\n' % (t, t))
    if e: print('skipped', t, e[0][:140]); continue
    take('%s/build/tmpl/%s.o' % (R, n))
for o in glob.glob(R + '/build/base/*.o'):
    if 'rtcomtp' not in o: take(o)

T = {}
for o in glob.glob(R + '/build/target/*.o'):
    for n, ins in Q.funcs(o).items():
        if n.startswith('FUN_'): T[n] = Q.norm(ins)
known = {f['name'] for f in json.load(open(H + '/funcinfo.json')).values()}
found = {}; amb = {}


def same(a, b, link):
    if len(a) != len(b): return False
    for x, y in zip(a, b):
        if x == y: continue
        p, q = str(x).split(' ', 2), str(y).split(' ', 2)
        if len(p) == 3 and len(q) == 3 and p[:2] == q[:2] and p[2].startswith('FUN_') and q[2].startswith('_Z') and q[2] not in known:
            if found.get(p[2], q[2]) != q[2]: return False
            link[p[2]] = q[2]
        else: return False
    return True


for rnd in range(3):
    for n, a in T.items():
        if n in found or len(a) < 6: continue
        c = {}
        for m, b in F.items():
            if m in known or m in found.values(): continue
            link = {}
            if same(a, b, link): c[m] = link
        # constructor and destructor variants are one candidate
        k = sorted(c, key=lambda x: (len(x), x))
        if len(k) == 1 or (k and '--guess' in argv): found[n] = k[0]; found.update(c[k[0]])
        elif k: amb[n] = k
        if n in found: amb.pop(n, None)
MP = H + '/manual_names.json'; M = json.load(open(MP))
for n, m in found.items(): M[n[4:]] = m
json.dump(M, open(MP, 'w'), indent=1, sort_keys=True)
dem = lambda l: subprocess.run(['c++filt'], input='\n'.join(l), capture_output=True, text=True).stdout.split('\n')
for n, d in zip(found, dem(list(found.values()))): print(n, d[:130])
for n, k in amb.items(): print('ambiguous', n, len(k), ' | '.join(dem(k[:4]))[:200])
print('unnamed', len(T), 'named', len(found), 'ambiguous', len(amb))
