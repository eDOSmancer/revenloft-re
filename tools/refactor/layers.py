#!/usr/bin/env python3
"""Layer matrix: who calls whom and who refers to whose data, by layer, in the modular build as it is linked.

usage: tools/refactor/layers.py [--edges] [--data] [--prog CODE1|CODE2] [--build DIR] [--check]
       tools/refactor/layers.py --exit-checks [--report] [--prog P] [--build DIR]   the other two exit checks of phase 3
       tools/refactor/layers.py --inventory [--edges]       the phase-0 inventory (docs/refactor/{modules,calls}.csv)

The graph comes from the object files of the modular link (DIR/<PROG>/link, default build/modular; `make` builds
it): every FIXUPP record of a game object is one reference from the symbol (public or local, of that object) whose
extent holds the fixed-up location to the symbol it names.  A self-relative fixup to code is a CALL (call or jmp),
any other reference to code is a CODE-REF (a function address taken, or a variable kept in the code segment), a
reference into a data segment is DATA; `init-` marks a reference from initialised data.  Calls that WCC386 resolves
without a fixup (to a function of the same object) are read from the object's code bytes: E8 / E9 with a 32-bit
displacement onto a symbol of the same object, at bytes no fixup covers.

The layer of a symbol is the layer of the source file of its object (link/OBJECTS.TXT: src/platform, thirdparty,
res, core, engine, game, app; objects of the C library: clib), unless docs/refactor/reclass.csv names it: then it
counts in the layer given there (a function whose body lies in a file of the wrong layer and moves in phase 4;
calls that are upward only by file are listed separately).  Ranks: clib, platform, thirdparty, core 0; resource 1;
engine 2; game, app 3.  An UPWARD reference goes from a lower rank to a higher one.

Prints per program the call matrix (distinct caller -> callee pairs between source files), the upward calls, and with
--data the upward non-call references.  --check exits with 1 if an upward call is left (the exit check of phase 3).
--exit-checks: the other exit checks of phase 3 (docs/REFACTOR.md 6.4) - every #include of a platform header
under src/game (game_platform_includes), every call by a game-layer function of a platform-layer function
(game_platform_calls, step 3.14) and every call of a draw function by a function of the resource layer
(res_draw_calls, on the graph above), and (lane 5.N) every reference of a layer above the platform to the AIL/32
run-time other than through include/pf_audio.h (ail_refs); exit 1 if any is left, unless --report (print only).
"""
import csv, os, re, sys, struct, collections
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
D = os.path.join(ROOT, 'docs', 'refactor')
RANK = {'clib': 0, 'platform': 0, 'thirdparty': 0, 'core': 0, 'resource': 1, 'engine': 2, 'game': 3, 'app': 3}
ORDER = ['clib', 'platform', 'thirdparty', 'core', 'resource', 'engine', 'game', 'app']
DIRS = {'platform': 'platform', 'thirdparty': 'thirdparty', 'res': 'resource', 'core': 'core', 'engine': 'engine',
        'game': 'game', 'app': 'app'}


def inventory():
    """the phase-0 view: module call edges from docs/refactor/calls.csv (made before phases 2 and 3)"""
    RK = {'platform': 0, 'thirdparty': 0, 'resource': 1, 'engine': 2, 'game': 3, 'app': 3}; OR = ['platform', 'thirdparty', 'resource', 'engine', 'game', 'app']
    mods = {(r['prog'], r['module']): r for r in csv.DictReader(open(os.path.join(D, 'modules.csv')))}
    calls = list(csv.DictReader(open(os.path.join(D, 'calls.csv'))))
    for prog in ('CODE1', 'CODE2'):
        M = collections.Counter(); up = collections.Counter(); upf = collections.defaultdict(set)
        for c in calls:
            if c['prog'] != prog or c['callee_module'] == '?' or c['caller_module'] == c['callee_module']: continue
            a = mods[(prog, c['caller_module'])]['layer']; b = mods[(prog, c['callee_module'])]['layer']; M[(a, b)] += 1
            if RK[a] < RK[b]: up[(c['caller_module'], c['callee_module'])] += 1; upf[(c['caller_module'], c['callee_module'])].add('%s->%s' % (c['caller'], c['callee']))
        print('%s (inventory): cross-module call edges, caller layer (rows) -> callee layer (columns)' % prog)
        print('  %-11s' % '' + ''.join('%11s' % l for l in OR))
        for a in OR:
            if any(M[(a, b)] for b in OR): print('  %-11s' % a + ''.join('%11d' % M[(a, b)] for b in OR))
        print('  upward edges: %d of %d' % (sum(up.values()), sum(M.values())))
        for (a, b), n in sorted(up.items(), key=lambda kv: -kv[1]):
            print('    %s -> %s: %d%s' % (a, b, n, '  ' + ' '.join(sorted(upf[(a, b)])) if '--edges' in sys.argv else ''))


# ---- OMF -------------------------------------------------------------------------------------------------------------
def records(b):
    o = 0
    while o + 3 <= len(b):
        t = b[o]; n = struct.unpack_from('<H', b, o + 1)[0]; yield t, b[o + 3:o + 3 + n - 1]; o += 3 + n

def idx(d, o): return (((d[o] & 0x7f) << 8) | d[o + 1], o + 2) if d[o] & 0x80 else (d[o], o + 1)

_SPLIT = None
def split_objects():
    """the objects of the module splits of link/modular/splits.txt, both programs (lane 5.W)"""
    global _SPLIT
    if _SPLIT is None:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import lediff
        _SPLIT = {x for old, news in lediff.read_splits(os.path.join(ROOT, 'link', 'modular', 'splits.txt')) for x in news}
    return _SPLIT

class Obj:
    """one object file: segments (name, class), public / local symbols, external names, references"""
    def __init__(self, path):
        self.name = os.path.splitext(os.path.basename(path))[0].lower()
        b = open(path, 'rb').read(); ln = ['']; self.segs = [None]; self.ext = [None]; self.syms = []   # (seg, off, name, public)
        self.refs = []       # (seg, off, self-relative, ('ext', name) | ('seg', segidx, offset))
        self.data = collections.defaultdict(bytearray); self.fixed = collections.defaultdict(set)
        last = None; threads = {}; easy = False
        for t, d in records(b):
            if t == 0x88 and len(d) >= 2 and d[1] == 0xAA: easy = True                # Easy OMF-386: 32-bit fields
            if easy and t in (0x98, 0xa0, 0xa2, 0x9c, 0x90, 0xb6): t += 1
            big = t & 1
            if t == 0x96:
                p = 0
                while p < len(d): ln.append(d[p + 1:p + 1 + d[p]].decode('latin1')); p += 1 + d[p]
            elif t in (0x98, 0x99):
                a = d[0] >> 5; p = 1 + (3 if a == 0 else 0); p += 4 if big else 2
                ni, p = idx(d, p); ci, p = idx(d, p); self.segs.append((ln[ni], ln[ci]))
            elif t in (0x8c, 0xb4):                                                    # EXTDEF, LEXTDEF
                p = 0
                while p < len(d): n = d[p + 1:p + 1 + d[p]].decode('latin1'); p += 1 + d[p]; _, p = idx(d, p); self.ext.append(n)
            elif t == 0xb0:                                                            # COMDEF: external names too
                p = 0
                while p < len(d):
                    n = d[p + 1:p + 1 + d[p]].decode('latin1'); p += 1 + d[p]; _, p = idx(d, p); kind = d[p]; p += 1
                    for _ in range(2 if kind == 0x61 else 1):
                        v = d[p]; p += 1 + {0x81: 2, 0x84: 3, 0x88: 4}.get(v, 0)
                    self.ext.append(n)
            elif t in (0x90, 0x91, 0xb6, 0xb7):                                        # PUBDEF, LPUBDEF
                g, p = idx(d, 0); si, p = idx(d, p)
                if si == 0: p += 2
                while p < len(d):
                    n = d[p + 1:p + 1 + d[p]].decode('latin1'); p += 1 + d[p]
                    off = struct.unpack_from('<I' if big else '<H', d, p)[0]; p += 4 if big else 2; _, p = idx(d, p)
                    self.syms.append((si, off, n, t in (0x90, 0x91)))
            elif t in (0xa0, 0xa1):
                si, p = idx(d, 0); off = struct.unpack_from('<I' if big else '<H', d, p)[0]; p += 4 if big else 2
                buf = self.data[si]
                if len(buf) < off + len(d) - p: buf.extend(bytes(off + len(d) - p - len(buf)))
                buf[off:off + len(d) - p] = d[p:]; last = (si, off)
            elif t in (0xa2, 0xa3): last = None
            elif t in (0x9c, 0x9d):
                p = 0
                while p < len(d):
                    if d[p] & 0x80:
                        rel = not d[p] & 0x40; loc = (d[p] >> 2) & 15; ro = ((d[p] & 3) << 8) | d[p + 1]; fd = d[p + 2]; p += 3
                        if not fd & 0x80 and ((fd >> 4) & 7) < 3: _, p = idx(d, p)
                        if fd & 8: method, ti = threads[fd & 3]
                        else: method = fd & 3; ti, p = idx(d, p)
                        disp = 0
                        if not fd & 4: disp = struct.unpack_from('<I' if big else '<H', d, p)[0]; p += 4 if big else 2
                        if last is None: continue
                        si, base = last; w = 4 if loc in (9, 13, 3, 11) or (easy and loc == 5) else 2
                        self.fixed[si].update(range(base + ro, base + ro + w))
                        if method == 2:                                # the addend: the fixup's displacement + the field
                            v = int.from_bytes(self.data[si][base + ro:base + ro + w], 'little', signed=True) if not rel else 0
                            tgt = ('ext', self.ext[ti], disp + v)
                        elif method == 0:
                            v = int.from_bytes(self.data[si][base + ro:base + ro + w], 'little', signed=rel)
                            tgt = ('seg', ti, disp + (v + base + ro + w if rel and ti == si else v))
                        else: continue
                        self.refs.append((si, base + ro, rel, tgt))
                    else:
                        m = (d[p] >> 2) & 7; isf = d[p] & 0x40; n = d[p] & 3; p += 1; ti = 0
                        if not isf or m < 3: ti, p = idx(d, p)
                        if not isf: threads[n] = (m & 3, ti)
        self.sorted = collections.defaultdict(list)
        for s, o, n, pub in self.syms: self.sorted[s].append((o, n))
        for s in self.sorted: self.sorted[s].sort()
    def is_code(self, si): return 0 < si < len(self.segs) and self.segs[si][1].upper() == 'CODE'
    def owner(self, si, off):
        """the symbol of this object whose extent holds (si, off): the last one at or before it in that segment"""
        best = None
        for o, n in self.sorted.get(si, ()):
            if o <= off: best = n
            else: break
        return best
    def at(self, si, off):
        for o, n in self.sorted.get(si, ()):
            if o == off: return n
        return None
    def name_local_routines(self, source):
        """an assembler object knows only its public symbols, so the code of a local routine counted as part of the
        public symbol in front of it (step 3.13: the scaled sprite drawer's helpers of a45680 behind math_abs).  Every
        target of a near call (E8 rel32, with or without a fixup) inside a code segment that is not a symbol start is
        the start of a routine of its own, named after the local label of the source at that place: the assembler
        sources name their labels after the original address (L_<address>), and the object of a module is named
        a<address> (its offset 0); a target whose label is not in the source is not taken (bytes that only look like a
        call).  Code ahead of the first symbol that no call reaches is LAB_<address> (the name gate b gives it)"""
        labels = set(re.findall(r'^(L_[0-9a-f]{8}):', source, re.M))
        try: base = int(self.name[1:], 16) if re.match(r'^a[0-9a-f]{5}$', self.name) else None
        except ValueError: base = None
        # lane 5.W: an object of a split module (link/modular/splits.txt: vmath, a45680, sprscale) does not start at the
        # address its name says, or has no such name: its original address is that of its first public routine
        # FUN_<address> less the routine's offset (for a whole module the same as the name's)
        fun = sorted((off, n) for si, off, n, pub in self.syms if pub and self.is_code(si) and re.fullmatch(r'FUN_000[0-9a-f]{5}', n))
        if fun and self.name in split_objects(): base = int(fun[0][1][4:], 16) - fun[0][0]
        if base is None: return
        for si, buf in self.data.items():
            if not self.is_code(si): continue
            starts = {o for o, n in self.sorted.get(si, ())}; tg = set(); fx = self.fixed[si]
            for i in range(len(buf) - 4):
                if buf[i] == 0xe8 and not any(k in fx for k in range(i, i + 5)): tg.add(i + 5 + int.from_bytes(buf[i + 1:i + 5], 'little', signed=True))
            for rsi, off, rel, tgt in self.refs:
                if rsi == si and rel and tgt[0] == 'seg' and tgt[1] == si and off > 0 and buf[off - 1] == 0xe8: tg.add(tgt[2])
            for t in sorted(tg - starts):
                n = 'L_%08x' % (base + t)
                if 0 <= t < len(buf) and n in labels: self.syms.append((si, t, n, False)); self.sorted[si].append((t, n)); starts.add(t)
            if 0 not in starts and buf:                                        # code ahead of the first symbol: gate b's name
                self.syms.append((si, 0, 'LAB_%08x' % base, False)); self.sorted[si].append((0, 'LAB_%08x' % base))
            self.sorted[si].sort()
    def local_calls(self):
        """calls / jumps inside a code segment that need no fixup: E8 / E9 rel32 onto a symbol start of the segment,
        on bytes no fixup covers (read from the code bytes)"""
        out = []
        for si, buf in self.data.items():
            if not self.is_code(si): continue
            starts = {o: n for o, n in self.sorted.get(si, ())}; fx = self.fixed[si]
            for i in range(len(buf) - 4):
                if buf[i] not in (0xe8, 0xe9) or any(k in fx for k in range(i, i + 5)): continue
                tgt = i + 5 + int.from_bytes(buf[i + 1:i + 5], 'little', signed=True)
                if tgt in starts and self.owner(si, i) is not None: out.append((si, i, starts[tgt]))
        return out


def load_names(prog):
    p = os.path.join(ROOT, 'names', prog + '.csv')
    return {r['original']: r['new'] for r in csv.DictReader(open(p, newline=''))} if os.path.exists(p) else {}

def load_reclass(prog, ren):
    """{symbol (original and new name): layer} of docs/refactor/reclass.csv"""
    p = os.path.join(D, 'reclass.csv'); out = {}
    if os.path.exists(p):
        for r in csv.DictReader(open(p, newline='')):
            if r['prog'] == prog: out[r['function']] = r['layer']
    back = {v: k for k, v in ren.items()}
    return {**out, **{back[k]: v for k, v in out.items() if k in back}}

def file_layer(f): return DIRS.get(f.split('/')[1], '?') if f and f.startswith('src/') else 'clib'


def graph(prog, build):
    """edges {(kind, src, dst)}, layer and file of each symbol, names, reclassified symbols"""
    lk = os.path.join(build, prog, 'link')
    objs = {}; files = {}
    for l in open(os.path.join(lk, 'OBJECTS.TXT')):
        w = l.split()
        if w and not l.startswith('#'): files[w[0].lower()] = w[2] if len(w) > 2 else '?'
    for l in open(os.path.join(lk, 'LINK.LNK')):
        if l.lower().startswith('file '):
            f = l.split(None, 1)[1].strip(); objs[os.path.splitext(f)[0].lower()] = Obj(os.path.join(lk, f))
    for m, o in objs.items():                                                         # local routines of assembler objects
        if files.get(m, '').endswith('.asm') and os.path.exists(os.path.join(ROOT, files[m])):
            o.name_local_routines(open(os.path.join(ROOT, files[m]), encoding='latin1').read())
    defs = {}                                                                         # public name -> object
    for m, o in objs.items():
        for s, off, n, pub in o.syms:
            if pub: defs.setdefault(n, (m, o.is_code(s)))
    ren = load_names(prog); recl = load_reclass(prog, ren)
    F = {}; L = {}
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import lediff
    members = {}                                                                      # state object -> [(original, offset, size)]
    for old, (obj, off, z) in sorted(lediff.read_statemap(os.path.join(ROOT, 'link', 'modular', 'statemap.txt'), prog).items(), key=lambda x: x[1][1]):
        members.setdefault(obj, []).append((old, off, z))
    def key(m, n):
        k = n if defs.get(n, (None,))[0] == m else '%s:%s' % (m, n)
        if k not in F:                                                                # (IMPL=c: the assembler version NAME_asm counts as NAME)
            F[k] = files.get(m, 'clib'); L[k] = recl.get(n, recl.get(n[:-4]) if n.endswith('_asm') and n[:-4] in recl else file_layer(files.get(m)))
        return k
    edges = set()
    for m, o in objs.items():
        if m not in files: continue                                                   # the C library's own references
        for si, off, rel, tgt in o.refs:
            src = o.owner(si, off)
            if src is None: continue
            if tgt[0] == 'ext':
                if tgt[1] not in defs: continue
                dm, code = defs[tgt[1]]; dst = key(dm, tgt[1])
                if tgt[1] in members:                                                   # step 3.10: a reference into a
                    for old, off, z in members[tgt[1]]:                                 # state object counts as one
                        if off <= tgt[2] < off + z or old == members[tgt[1]][-1][0]:     # into its member
                            dst = '%s.%s' % (dst, old); F.setdefault(dst, F[key(dm, tgt[1])]); L.setdefault(dst, L[key(dm, tgt[1])]); break
            else:
                if not (0 < tgt[1] < len(o.segs)): continue
                code = o.is_code(tgt[1])
                if code and o.at(tgt[1], tgt[2]) is None: continue                   # a jump or a switch table inside the object's code
                n = o.owner(tgt[1], tgt[2]) or o.segs[tgt[1]][0]; dst = key(m, n)
            s = key(m, src)
            if s == dst: continue
            kind = 'call' if (code and rel) else 'code-ref' if code else 'data'
            if not o.is_code(si): kind = 'init-' + kind
            edges.add((kind, s, dst))
        for si, off, n in o.local_calls():
            s = key(m, o.owner(si, off)); d = key(m, n)
            if s != d: edges.add(('call', s, d))
    return edges, L, F, ren, recl


def show(k, ren):
    if '.' in k and ':' not in k: o, _, s = k.partition('.'); return '%s.%s' % (o, ren.get(s, s))   # a member of a state object
    m, _, s = k.rpartition(':'); s2 = ren.get(s, s)
    return s2 if not m else '%s(local, %s)' % (s2, m)


def report(prog, build):
    edges, L, F, ren, recl = graph(prog, build)
    M = collections.Counter(); up = collections.defaultdict(set); upd = collections.defaultdict(set); byfile = collections.defaultdict(set)
    for kind, s, d in edges:
        a, b = L[s], L[d]; fa, fb = file_layer(F[s]) if F[s] != 'clib' else 'clib', file_layer(F[d]) if F[d] != 'clib' else 'clib'
        if F[s] == F[d] and (a, b) == (fa, fb): continue
        if kind == 'call': M[(a, b)] += 1
        if RANK.get(a, 9) < RANK.get(b, 9): (up if kind == 'call' else upd)[(a, b)].add((kind, s, d))
        elif kind == 'call' and RANK.get(fa, 9) < RANK.get(fb, 9): byfile[(fa, fb)].add((kind, s, d))
    print('%s: calls between source files (distinct caller -> callee), caller layer (rows) -> callee layer (columns)' % prog)
    cols = [l for l in ORDER if any(M[(a, l)] for a in ORDER)]
    print('  %-11s' % '' + ''.join('%11s' % l for l in cols))
    for a in ORDER:
        if any(M[(a, b)] for b in ORDER): print('  %-11s' % a + ''.join('%11d' % M[(a, b)] for b in cols))
    nu = sum(len(v) for v in up.values())
    print('  upward calls: %d of %d' % (nu, sum(M.values())))
    for (a, b), es in sorted(up.items(), key=lambda kv: (RANK[kv[0][0]], kv[0])):
        print('    %s -> %s: %d' % (a, b, len(es)))
        if '--edges' in sys.argv:
            for k, s, d in sorted(es, key=lambda e: (show(e[1], ren), show(e[2], ren))): print('      %s -> %s' % (show(s, ren), show(d, ren)))
    if recl:
        print('  calls upward by file only (callers / callees reclassified in docs/refactor/reclass.csv, to move in phase 4): %d'
              % sum(len(v) for v in byfile.values()))
        for (a, b), es in sorted(byfile.items()):
            print('    %s -> %s by file: %d' % (a, b, len(es)))
            if '--edges' in sys.argv:
                for k, s, d in sorted(es, key=lambda e: (show(e[1], ren), show(e[2], ren))): print('      %s -> %s' % (show(s, ren), show(d, ren)))
    if '--data' in sys.argv or '--edges' in sys.argv:
        print('  upward references other than calls (data; code-ref = address of code or a variable in the code segment; init- = from initialised data):')
        for (a, b), es in sorted(upd.items(), key=lambda kv: (RANK[kv[0][0]], kv[0])):
            ks = collections.Counter(k for k, s, d in es); tg = collections.defaultdict(set)
            for k, s, d in es: tg[(k, d)].add(show(s, ren))
            print('    %s -> %s: %d references to %d symbols (%s)' % (a, b, len(es), len({d for k, d in tg}), ', '.join('%s %d' % kv for kv in sorted(ks.items()))))
            if '--edges' in sys.argv:
                for (k, d), ss in sorted(tg.items(), key=lambda kv: (kv[0][0], show(kv[0][1], ren))): print('      %s %s <- %s' % (k, show(d, ren), ' '.join(sorted(ss))))
        st = collections.defaultdict(collections.Counter)                           # step 3.10: into the state objects
        for kind, s, d in edges:
            if '.' in d and ':' not in d and L[s] != L[d]: st[d.partition('.')[0]][L[s]] += 1
        if st:
            print('  cross-layer references into the state objects (step 3.10; distinct function -> member pairs, by the referring layer):')
            for o in sorted(st): print('    %s (%s): %s' % (o, L[o], ', '.join('%s %d' % kv for kv in sorted(st[o].items()))))
    return nu


# ---- the other two exit checks of phase 3 (docs/REFACTOR.md 6.4: game includes no platform header; res calls no draw
# function) ---------------------------------------------------------------------------------------------------------
PLATFORM_HEADERS = r'pf_\w+\.h|c[12]pf\.h|i86\.h|dos\.h|conio\.h|direct\.h|bios\.h|graph\.h|dpmi\.h|io\.h|fcntl\.h|sys/\w+\.h'

def game_platform_includes():
    """(file, line number, header) for every #include of a platform header in a file under src/game: the platform
    interface (include/pf_*.h), the per-program declaration headers of the platform wrappers (c1pf.h / c2pf.h), and
    the DOS / Watcom headers of the hardware and the extender (i86.h, dos.h, conio.h, direct.h, bios.h, graph.h,
    io.h, fcntl.h, sys/*.h); farproc.h is not one since step 3.13 (it forwards to bssalign.h, no DOS construct)"""
    out = []; rx = re.compile(r'^\s*#\s*include\s*[<"](%s)[>"]' % PLATFORM_HEADERS)
    for d, _, fs in sorted(os.walk(os.path.join(ROOT, 'src', 'game'))):
        for f in sorted(fs):
            if not f.endswith(('.c', '.h', '.asm')): continue
            for k, l in enumerate(open(os.path.join(d, f), encoding='latin1'), 1):
                m = rx.match(l)
                if m: out.append((os.path.relpath(os.path.join(d, f), ROOT), k, m.group(1)))
    return out

NOT_DRAW = {'pf_video_sprite_data_size': 'the byte size of the pixel data of n sprites (vga_modex.asm): arithmetic, no video access'}

def is_draw(f, n):
    """a draw function: one of the drawing code (src/engine/gfx, the mode-X module src/platform/dos/vga_modex.asm and its
    C code src/platform/video/vga_modex.c) or
    named as one (gfx_*, pf_video_*, vga_*: the draw wrappers wherever their fragment lies), except NOT_DRAW"""
    if n in NOT_DRAW: return False
    return f.startswith('src/engine/gfx/') or f.startswith(('src/platform/dos/vga_modex', 'src/platform/video/')) or re.match(r'(gfx|pf_video|vga)_', n) is not None

def res_draw_calls(prog, build):
    edges, L, F, ren, recl = graph(prog, build)
    return sorted((show(s, ren), show(d, ren)) for k, s, d in edges
                  if k == 'call' and L[s] == 'resource' and is_draw(F[d], ren.get(d.rpartition(':')[2], d.rpartition(':')[2])))

def game_platform_calls(prog, build):
    """(caller, callee) for every call by a function of the game layer (not app: main wires the layers) of a function of the
    platform layer (by file or reclass.csv), sorted; and the C library functions the game layer calls, for the report
    (the C library is not the platform interface of 4.3: string, memory and formatting functions)"""
    edges, L, F, ren, recl = graph(prog, build)
    pf = sorted({(show(s, ren), show(d, ren)) for k, s, d in edges if k == 'call' and L[s] == 'game' and L[d] == 'platform'})
    lib = sorted({show(d, ren) for k, s, d in edges if k == 'call' and L[s] == 'game' and L[d] == 'clib'})
    return pf, lib

DOS_LIB = r'(int386x?|intdosx?|intr|segread|_dos_\w+|_bios_\w+|inp[wd]?|outp[wd]?|_disable|_enable|_harderr\w*|_chain_intr|open|read|write|close|lseek|creat|unlink|access|mkdir|chdir|getcwd|_getdrive|_chdrive|sound|nosound|delay|getenv|fopen|fclose|fread|fwrite|fputc|fflush)$'

def engine_platform_report(prog, build):
    """the check one level down (reported only, step 3.14): the engine reaches the machine only through the platform
    interface of step 3.1 - (a) #include of a DOS / Watcom system header by a file under src/engine, (b) calls by
    engine-layer functions of C library functions that are DOS or BIOS services (DOS_LIB), (c) calls by engine-layer
    functions of platform functions that do not carry a pf_ name (the wrappers of the present code: irq_*, kbd_*,
    mouse_*, mem_*, gfx_* of the mode-X module; include/pf_*.h lists them as present wrappers)"""
    rx = re.compile(r'^\s*#\s*include\s*[<"](i86\.h|dos\.h|conio\.h|direct\.h|bios\.h|graph\.h|dpmi\.h|io\.h|fcntl\.h|sys/\w+\.h)[>"]')
    inc = []
    for d, _, fs in sorted(os.walk(os.path.join(ROOT, 'src', 'engine'))):
        for f in sorted(fs):
            if f.endswith(('.c', '.h')):
                for k, l in enumerate(open(os.path.join(d, f), encoding='latin1'), 1):
                    m = rx.match(l)
                    if m: inc.append((os.path.relpath(os.path.join(d, f), ROOT), k, m.group(1)))
    edges, L, F, ren, recl = graph(prog, build)
    lib = sorted({(show(s, ren), show(d, ren)) for k, s, d in edges if k == 'call' and L[s] == 'engine' and L[d] == 'clib' and re.match(DOS_LIB, show(d, ren).lstrip('_') if show(d, ren).startswith('__') else show(d, ren))})
    old = sorted({(show(s, ren), show(d, ren)) for k, s, d in edges if k == 'call' and L[s] == 'engine' and L[d] == 'platform' and not show(d, ren).startswith('pf_')})
    new = sorted({(show(s, ren), show(d, ren)) for k, s, d in edges if k == 'call' and L[s] == 'engine' and L[d] == 'platform' and show(d, ren).startswith('pf_')})
    return inc, lib, old, new

AIL_DIR = 'src/thirdparty/ail/'
ABOVE = ('core', 'resource', 'engine', 'game', 'app')

def audio_interface():
    """the names of the sound interface (include/pf_audio.h: its declarations and the two it lists with their contract)"""
    return set(re.findall(r'\bpf_audio_\w+', open(os.path.join(ROOT, 'include', 'pf_audio.h'), encoding='latin1').read()))

def ail_refs(prog, build, iface=None):
    """lane 5.N, the AIL rule: (referrer, symbol) for every reference (call, address, data) from a function or object of
    a layer above the platform (core, res, engine, game, app; by file or reclass.csv) to the AIL/32 run-time other than
    through the sound interface: a symbol whose name starts with ail_ (or its cdecl label _ail_), or a symbol of
    src/thirdparty/ail that is not a name of include/pf_audio.h (on DOS the run-time's entry points carry the
    interface's names).  (Until lane 5.W a symbol the names database gives to another area was let through: the
    engine's fixed-point and scaled-sprite code of CODE.2's module a45680, now in src/engine/view/x86/vmath.asm and
    sprscale.asm - ail_contents checks that none is left in the run-time's files)"""
    edges, L, F, ren, recl = graph(prog, build)
    area = {r['original']: r['area'] for r in csv.DictReader(open(os.path.join(ROOT, 'names', prog + '.csv'), newline=''))}
    iface = audio_interface() if iface is None else iface; out = set()
    for k, s, d in edges:
        if L[s] not in ABOVE or F[s].startswith(AIL_DIR) or F[s].startswith('src/platform/'): continue
        n = d.rpartition(':')[2]; base = n[1:] if n.startswith('_') and n[1:] in ren else n
        new = ren.get(base, base)
        if new.startswith('ail_'): out.add((show(s, ren), new)); continue
        if F[d].startswith(AIL_DIR) and new not in iface: out.add((show(s, ren), new))
    return sorted(out)

def ail_contents(prog, build, area_of=None):
    """lane 5.W, the AIL rule's other half: (file, symbol, area) for every public symbol an object of src/thirdparty/ail
    defines that the names database does not give to the AIL run-time (area lib:*) - no engine or game code in the
    audio module.  A public symbol the names database does not know counts as well; local routine labels (L_<address>,
    LAB_<address>) are the run-time's own.  area_of: {original name: area} in place of the database (self-check)"""
    lk = os.path.join(build, prog, 'link'); files = {}
    for l in open(os.path.join(lk, 'OBJECTS.TXT')):
        w = l.split()
        if w and not l.startswith('#') and len(w) > 2: files[w[0].lower()] = w[2]
    area = {r['original']: r['area'] for r in csv.DictReader(open(os.path.join(ROOT, 'names', prog + '.csv'), newline=''))}
    area.update(area_of or {}); out = set()
    for l in open(os.path.join(lk, 'LINK.LNK')):
        if not l.lower().startswith('file '): continue
        f = l.split(None, 1)[1].strip(); m = os.path.splitext(f)[0].lower()
        if not files.get(m, '').startswith(AIL_DIR): continue
        for si, off, n, pub in Obj(os.path.join(lk, f)).syms:
            if not pub: continue
            base = n[1:] if n.startswith('_') and n[1:] in area else n
            if not area.get(base, '?').startswith('lib'): out.add((files[m], base, area.get(base, 'not in the names database')))
    return sorted(out)

def exit_checks(build, progs, strict):
    inc = game_platform_includes(); n = len(inc)
    print('game includes no platform header: %d includes in %d files%s' % (n, len({f for f, k, h in inc}), '' if n else ' - OK'))
    for f, k, h in inc: print('    %s:%d  %s' % (f, k, h))
    for p in progs:
        gc, lib = game_platform_calls(p, build); n += len(gc)
        print('%s: game calls no platform function: %d calls (distinct caller -> callee) by %d functions%s' % (p, len(gc), len({s for s, d in gc}), '' if gc else ' - OK'))
        for s, d in gc: print('    %s -> %s' % (s, d))
        print('    (C library functions the game calls, not counted: %s)' % (' '.join(lib) or 'none'))
    if '--engine' in sys.argv:                                                   # one level down: reported only
        for p in progs:
            inc, lib, old, new = engine_platform_report(p, build)
            if p == progs[0]:
                print('engine includes no DOS header (reported only): %d includes in %d files' % (len(inc), len({f for f, k, h in inc})))
                for f, k, h in inc: print('    %s:%d  %s' % (f, k, h))
            print('%s: engine calls the platform only through pf_ functions (reported only): %d calls of pf_ functions; '
                  '%d of DOS / BIOS services of the C library by %d functions; %d of platform functions with old names (%d names) by %d functions'
                  % (p, len(new), len(lib), len({s for s, d in lib}), len(old), len({d for s, d in old}), len({s for s, d in old})))
            for s, d in lib: print('    library: %s -> %s' % (s, d))
            for s, d in old: print('    old name: %s -> %s' % (s, d))
    for p in progs:
        ar = ail_refs(p, build); n += len(ar)
        print('%s: no layer above the platform reaches the AIL run-time but through pf_audio.h: %d references%s' % (p, len(ar), '' if ar else ' - OK'))
        for s, d in ar: print('    %s -> %s' % (s, d))
        # self-check: with a name the game calls taken out of the interface (and the same entry given its AIL name),
        # the rule must find its callers
        iface = audio_interface()
        for drop in ('pf_audio_sequence_status', 'pf_audio_load_driver'):
            if not ail_refs(p, build, iface - {drop}):
                n += 1; print('%s: AIL RULE BROKEN: %s taken out of the interface, and no reference found' % (p, drop))
        ac = ail_contents(p, build); n += len(ac)
        print("%s: the AIL run-time's files define no code or data of another layer: %d symbols%s" % (p, len(ac), '' if ac else ' - OK'))
        for f, s_, a_ in ac: print('    %s: %s (%s)' % (f, s_, a_))
        if p == 'CODE2':                             # self-check: an AIL entry given to the engine must be found
            if not ail_contents(p, build, {'FUN_00046254': 'engine:view'}):
                n += 1; print('%s: AIL CONTENTS RULE BROKEN: FUN_00046254 given to engine:view, and not found' % p)
    for p in progs:
        rd = res_draw_calls(p, build); n += len(rd)
        print('%s: res calls no draw function: %d calls%s' % (p, len(rd), '' if rd else ' - OK'))
        for s, d in rd: print('    %s -> %s' % (s, d))
    return 1 if n and strict else 0


if __name__ == '__main__':
    if '--inventory' in sys.argv: inventory(); sys.exit(0)
    if '--exit-checks' in sys.argv:
        a = sys.argv[1:]; build = a[a.index('--build') + 1] if '--build' in a else os.path.join(ROOT, 'build', 'modular')
        sys.exit(exit_checks(build, [a[a.index('--prog') + 1]] if '--prog' in a else ['CODE1', 'CODE2'], '--report' not in a))
    a = sys.argv[1:]
    build = a[a.index('--build') + 1] if '--build' in a else os.path.join(ROOT, 'build', 'modular')
    progs = [a[a.index('--prog') + 1]] if '--prog' in a else ['CODE1', 'CODE2']
    n = sum(report(p, build) for p in progs)
    if '--check' in a:
        print('layers: %d upward calls' % n)
        sys.exit(1 if n else 0)
