#!/usr/bin/env python3
"""The facts of the DOS build that the SDL program's build takes, recorded and replayed (lane 6.B, docs/REFACTOR.md 6.7
"Status: 6.B"; docs/RUNNING.md "Build without the DOS toolchain").

usage: tools/port/sdlfacts.py check | write | show | compare EXE1 EXE2

tools/port/sdlprog.py builds each program from the repository's C sources (translated by tools/fragments.py and the
symbol database names/*.csv: pure Python) and takes a few things from the DOS build (make IMPL=c, make reference):
  - the object list of the IMPL=c link (build/modular-c/<PROG>/link/OBJECTS.TXT);
  - the public names of its OMF objects (which object defines a state object; the labels of an assembler object);
  - the two maps (the IMPL=c build's and the reference's: the data order, offsets and sizes; the STACK segment);
  - bytes of the two images (the assembler objects' data and the state objects' initial contents from the reference
    image, the gap bytes between placed objects from the IMPL=c image).
Every normal build records what it asked for (record(): the functions of tools/refactor/testrun.py and
tools/port/hostprog.py wrapped; save() writes <build>/facts/<PROG>.json).  `write` merges the records of the gcc
direct builds (32 and 64 bits) into link/sdl/<PROG>.json, committed; `check` (gate row `sdl-facts`) fails unless every
fact a build recorded is in the committed files with the same value.  sdlprog.py --standalone (replay()) builds with
the committed facts in place of the DOS build: no Watcom compiler, no DOSBox-X, no reference image, no game data
(`make SDL=1 BITS=64 STANDALONE=1`, the GitHub workflows).

The bytes of the Watcom C library are not in the repository (the DOS build links the library of the user's own
compiler): in the committed files an image byte that lies inside the map extent of a symbol no source of the repository
defines (no object of the link has it public, it is in neither column of the symbol database, it is no state member) is
zero, and the range is listed under "masked" with its symbol and the count of non-zero bytes it held (a build's own
record in build/ keeps them; `write` masks).  The standalone program differs from the normal one in exactly those
bytes: `compare EXE1 EXE2` (make sdl-compare) requires every loaded section identical but the programs' data blocks,
and these to differ in as many bytes as the facts mask (they lie in the gaps between placed objects, where the DOS
program has the library's variables: _iob, _fmode, the heap's and the start-up code's)."""
import os, sys, json, csv
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FACTS = os.path.join(ROOT, 'link', 'sdl')
FORMAT = 1
PROGS = ('CODE.1', 'CODE.2')
PDIR = {'CODE.1': 'CODE1', 'CODE.2': 'CODE2'}
CHUNK = 32                                  # bytes per hex line in the JSON files

def facts_path(prog, d=FACTS): return os.path.join(d, PDIR[prog] + '.json')

# ------------------------------------------------------------------ recording
class Recorder:
    def __init__(self, T, HP):
        self.T, self.HP = T, HP
        self.f = {p: {'objects': None, 'pubs': {}, 'map': {}, 'stack': None, 'image': {'ref': [], 'own': []}} for p in PROGS}
        self.orig = {}

    def own_map(self, prog): return os.path.join(self.T.bdir(prog), 'link', 'CODE.MAP')

    def install(self):
        T, HP = self.T, self.HP
        o = self.orig
        o['objects'], o['names'], o['mapinfo'], o['image'], o['stack'] = T._objects_txt, T.names, T.mapinfo, T.image_bytes, HP.map_stack
        def objects_txt(prog):
            r = o['objects'](prog)
            self.f[prog]['objects'] = [[a, k, list(s)] for a, k, s in r]
            return r
        def names(path):
            r = o['names'](path)
            for prog in PROGS:
                cc = os.path.join(self.T.bdir(prog), 'cc')
                if os.path.dirname(os.path.abspath(path)) == os.path.abspath(cc):
                    self.f[prog]['pubs'][os.path.basename(path)[:-4].lower()] = sorted(r[0])
            return r
        def mapinfo(prog, path=None):
            r = o['mapinfo'](prog, path)
            if path is not None:
                kind = 'ref' if os.path.abspath(path) == os.path.abspath(T.reference.map_path(prog)) else 'own' if os.path.abspath(path) == os.path.abspath(self.own_map(prog)) else None
                if kind is None: raise SystemExit('sdlfacts: a map the facts do not know: %s' % path)
                self.f[prog]['map'][kind] = {'seg2': {n: [off, z] for n, (s, off, z) in r.items() if s == 2}, 'seg1': sorted(n for n, (s, off, z) in r.items() if s == 1)}
            return r
        def image(prog, cfg, seg, off, n, exe=None):
            r = o['image'](prog, cfg, seg, off, n, exe)
            kind = 'ref' if exe is None or os.path.abspath(exe) == os.path.abspath(T.reference.exe(prog)) else 'own'
            self.f[prog]['image'][kind].append((seg, off, bytes(r)))
            return r
        def stack(prog):
            r = o['stack'](prog)
            self.f[prog]['stack'] = list(r) if r else None
            return r
        T._objects_txt, T.names, T.mapinfo, T.image_bytes, HP.map_stack = objects_txt, names, mapinfo, image, stack

    def save(self, outdir):
        """write <outdir>/facts/<PROG>.json (the facts this build asked for)"""
        d = os.path.join(outdir, 'facts'); os.makedirs(d, exist_ok=True)
        for prog in PROGS:
            write_file(facts_path(prog, d), finish(prog, self.f[prog]))
        return d

def merge_intervals(items):
    """[(seg, off, bytes)] -> {seg: [(off, bytes)]} merged (overlaps must agree)"""
    out = {}
    for seg, off, b in sorted(items, key=lambda x: (x[0], x[1])):
        lst = out.setdefault(seg, [])
        if lst and off <= lst[-1][0] + len(lst[-1][1]):
            o0, b0 = lst[-1]; b0 = bytearray(b0)
            for k, x in enumerate(b):
                p = off - o0 + k
                if p < len(b0):
                    if b0[p] != x: raise SystemExit('sdlfacts: two reads of one image byte differ (segment %d offset %x)' % (seg, off + k))
                else: b0.append(x)
            lst[-1] = (o0, bytes(b0))
        else: lst.append((off, bytes(b)))
    return out

def library_symbols(prog, seg2, defined):
    """the map's data symbols that no source of the repository defines: not public in an object of the link (defined),
    not in the symbol database (names/<PROG>.csv, either name), not a state member (link/modular/statemap.txt).
    {name: (offset, size)}"""
    known = set(defined) | statemap_names(prog)
    for r in csv.DictReader(open(os.path.join(ROOT, 'names', PDIR[prog] + '.csv'), newline='')): known |= {r['original'], r['new']}
    return {n: tuple(v) for n, v in seg2.items() if n not in known}

def statemap_names(prog):
    out = set()
    for l in open(os.path.join(ROOT, 'link', 'modular', 'statemap.txt')):
        w = l.split('#')[0].split()
        if not w: continue
        # PROG state-object original offset size (the names of the members and of the objects)
        for x in w: out.add(x.split(':')[-1])
    return out

def finish(prog, f):
    """the recorded facts of prog as a build's record holds them: pubs cut to the names the build uses (state names and
    the maps' data names), images merged (not masked: the record stays in build/)"""
    out = {'format': FORMAT, 'program': prog}
    out['objects'] = f['objects']
    seg2 = {}
    for kind in ('own', 'ref'):
        if kind in f['map']: seg2.update(f['map'][kind]['seg2'])
    keep = set(seg2) | statemap_names(prog)
    out['pubs'] = {o: [n for n in v if n in keep] for o, v in sorted(f['pubs'].items())}
    out['map'] = f['map']
    out['stack'] = f['stack']
    out['image'] = {kind: [[seg, off, b.hex()] for seg, ivs in sorted(merge_intervals(f['image'][kind]).items()) for off, b in ivs] for kind in ('ref', 'own')}
    out['masked'] = []
    return out

def mask(prog, f):
    """f with the library bytes of its images masked (zero) and listed: [kind, segment, offset, length, symbol, the
    count of non-zero bytes masked] - what the committed files hold"""
    out = json.loads(json.dumps(f)); out['masked'] = []
    defined = {n for v in f['pubs'].values() for n in v}
    for kind in ('ref', 'own'):
        lib = library_symbols(prog, f['map'].get(kind, {}).get('seg2', {}), defined)
        lst = []
        for seg, off, hx in f['image'].get(kind, []):
            b = bytearray.fromhex(hx)
            if seg == 2:
                for n, (so, sz) in sorted(lib.items()):
                    lo, hi = max(off, so), min(off + len(b), so + sz)
                    if lo < hi and any(b[lo - off:hi - off]):
                        out['masked'].append([kind, seg, lo, hi - lo, n, sum(1 for x in b[lo - off:hi - off] if x)])
                        b[lo - off:hi - off] = bytes(hi - lo)
            lst.append([seg, off, bytes(b).hex()])
        out['image'][kind] = lst
    out['masked'].sort()
    return out

def write_file(path, f):
    """JSON with one map entry / one image line per line (reviewable diffs)"""
    L = ['{', '"format": %d,' % f['format'], '"program": %s,' % json.dumps(f['program']), '"objects": [']
    L += [json.dumps(x) + ',' for x in f['objects'][:-1]] + [json.dumps(x) for x in f['objects'][-1:]] + ['],', '"pubs": {']
    items = sorted(f['pubs'].items())
    L += ['%s: %s%s' % (json.dumps(k), json.dumps(v), ',' if i + 1 < len(items) else '') for i, (k, v) in enumerate(items)] + ['},', '"map": {']
    kinds = sorted(f['map'])
    for j, kind in enumerate(kinds):
        m = f['map'][kind]
        L.append('%s: {"seg1": [' % json.dumps(kind))
        L += [json.dumps(n) + (',' if i + 1 < len(m['seg1']) else '') for i, n in enumerate(m['seg1'])]
        L.append('], "seg2": {')
        s2 = sorted(m['seg2'].items(), key=lambda x: (x[1][0], x[0]))
        L += ['%s: %s%s' % (json.dumps(n), json.dumps(v), ',' if i + 1 < len(s2) else '') for i, (n, v) in enumerate(s2)]
        L.append('}}' + (',' if j + 1 < len(kinds) else ''))
    L += ['},', '"stack": %s,' % json.dumps(f['stack']), '"masked": [']
    L += [json.dumps(x) + (',' if i + 1 < len(f['masked']) else '') for i, x in enumerate(f['masked'])]
    L += ['],', '"image": {']
    for j, kind in enumerate(('own', 'ref')):
        L.append('%s: [' % json.dumps(kind))
        ivs = f['image'].get(kind, [])
        for i, (seg, off, hx) in enumerate(ivs):
            lines = [hx[k:k + 2 * CHUNK] for k in range(0, len(hx), 2 * CHUNK)] or ['']
            L.append('[%d, %d, [' % (seg, off))
            L += [json.dumps(x) + (',' if k + 1 < len(lines) else '') for k, x in enumerate(lines)]
            L.append(']]' + (',' if i + 1 < len(ivs) else ''))
        L.append(']' + (',' if j == 0 else ''))
    L += ['}', '}']
    open(path, 'w').write('\n'.join(L) + '\n')

def read_file(path):
    f = json.load(open(path))
    if f.get('format') != FORMAT: raise SystemExit('%s: format %s, this tool reads %d' % (path, f.get('format'), FORMAT))
    f['image'] = {k: [[s, o, ''.join(h) if isinstance(h, list) else h] for s, o, h in v] for k, v in f['image'].items()}
    return f

# ------------------------------------------------------------------ replay (sdlprog.py --standalone)
class Stale(SystemExit): pass

def replay(T, HP):
    """serve the DOS build's facts from link/sdl/<PROG>.json: T._objects_txt, T.names, T.mapinfo, T.image_bytes,
    T.config, T.reference.require and HP.map_stack replaced; a fact the files do not hold ends the build (Stale)"""
    F = {}
    for prog in PROGS:
        p = facts_path(prog)
        if not os.path.exists(p): raise SystemExit('%s missing (tools/port/sdlfacts.py write after the normal builds)' % os.path.relpath(p, ROOT))
        F[prog] = read_file(p)
    def stale(what): raise Stale('the committed facts (link/sdl) do not hold %s: they are stale - run the normal builds and tools/port/sdlfacts.py write' % what)
    def objects_txt(prog): return [(a, k, list(s)) for a, k, s in F[prog]['objects']]
    def names(path):
        o = os.path.basename(path)[:-4].lower()
        for prog in PROGS:
            if os.path.dirname(os.path.abspath(path)) == os.path.abspath(os.path.join(T.bdir(prog), 'cc')):
                if o not in F[prog]['pubs']: stale('the public names of %s %s' % (prog, o))
                return set(F[prog]['pubs'][o]), []
        stale('object %s' % path)
    cache = {}
    def mapd(prog, kind):
        if (prog, kind) not in cache:
            m = F[prog]['map'].get(kind)
            if m is None: stale('the %s map of %s' % (kind, prog))
            d = {n: (2, v[0], v[1]) for n, v in m['seg2'].items()}
            for n in m['seg1']: d.setdefault(n, (1, -1, -1))
            cache[prog, kind] = d
        return cache[prog, kind]
    def mapinfo(prog, path=None):
        if path is None:
            out = dict(mapd(prog, 'own')); out.update(mapd(prog, 'ref')); return out
        if os.path.abspath(path) == os.path.abspath(T.reference.map_path(prog)): return mapd(prog, 'ref')
        if os.path.abspath(path) == os.path.abspath(os.path.join(T.bdir(prog), 'link', 'CODE.MAP')): return mapd(prog, 'own')
        stale('map %s' % path)
    ivs = {}
    for prog in PROGS:
        for kind, lst in F[prog]['image'].items():
            ivs[prog, kind] = [(s, o, bytes.fromhex(h)) for s, o, h in lst]
    def image(prog, cfg, seg, off, n, exe=None):
        kind = 'ref' if exe is None or os.path.abspath(exe) == os.path.abspath(T.reference.exe(prog)) else 'own'
        if n == 0: return b''
        for s, o, b in ivs.get((prog, kind), ()):
            if s == seg and o <= off and off + n <= o + len(b): return b[off - o:off - o + n]
        stale('%d bytes at %d:%x of the %s image of %s' % (n, seg, off, kind, prog))
    def stack(prog):
        s = F[prog]['stack']; return tuple(s) if s else None
    T._objects_txt, T.names, T.mapinfo, T.image_bytes, HP.map_stack = objects_txt, names, mapinfo, image, stack
    T.config = lambda: {'GAMEDIR': '', 'GAMEISO': ''}
    T.reference.require = lambda: None
    return F

# ------------------------------------------------------------------ merge / check
BUILDS = [os.path.join(ROOT, 'build', b) for b in ('sdl-direct', 'sdl-direct-64')]

def merged(prog, files):
    """the facts of several builds of prog in one: lists and maps must agree, images are united"""
    out = None
    for f in files:
        if out is None: out = json.loads(json.dumps(f)); continue
        for k in ('objects', 'stack'):
            if f[k] != out[k]: raise SystemExit('sdlfacts: the builds disagree on %s of %s' % (k, prog))
        for o, v in f['pubs'].items():
            if o in out['pubs'] and out['pubs'][o] != v: raise SystemExit('sdlfacts: the builds disagree on the publics of %s' % o)
            out['pubs'][o] = v
        for kind, m in f['map'].items():
            if kind in out['map'] and out['map'][kind] != m: raise SystemExit('sdlfacts: the builds disagree on the %s map of %s' % (kind, prog))
            out['map'][kind] = m
        for kind in ('ref', 'own'):
            items = [(s, o, bytes.fromhex(h)) for s, o, h in out['image'].get(kind, []) + f['image'].get(kind, [])]
            out['image'][kind] = [[s, o, b.hex()] for s, lst in sorted(merge_intervals(items).items()) for o, b in lst]
    return out

def compare(prog, have, want):
    """the problems of `have` (a build's record) against `want` (the committed facts)"""
    bad = []
    if have['objects'] != want['objects']: bad.append('object list')
    if have['stack'] != want['stack']: bad.append('stack segment')
    for o, v in have['pubs'].items():
        if want['pubs'].get(o) != v: bad.append('publics of %s' % o)
    for kind, m in have['map'].items():
        if want['map'].get(kind) != m: bad.append('%s map' % kind)
    for kind in ('ref', 'own'):
        wiv = [(s, o, bytes.fromhex(h)) for s, o, h in want['image'].get(kind, [])]
        for s, o, h in have['image'].get(kind, []):
            b = bytes.fromhex(h)
            if not any(ws == s and wo <= o and o + len(b) <= wo + len(wb) and wb[o - wo:o - wo + len(b)] == b for ws, wo, wb in wiv):
                bad.append('%s image %d:%x (%d bytes)' % (kind, s, o, len(b)))
    return bad

def records():
    out = {}
    for b in BUILDS:
        for prog in PROGS:
            p = facts_path(prog, os.path.join(b, 'facts'))
            if os.path.exists(p): out.setdefault(prog, []).append((os.path.relpath(b, ROOT), read_file(p)))
    return out

def sections(exe):
    """{name: (address, bytes)} of the loaded sections of an ELF executable that hold contents (readelf, objcopy)"""
    import subprocess, tempfile
    out = subprocess.run(['readelf', '-S', '-W', exe], capture_output=True, text=True).stdout
    res = {}
    with tempfile.TemporaryDirectory() as td:
        for m in __import__('re').finditer(r'\]\s+(\S+)\s+(PROGBITS|INIT_ARRAY|FINI_ARRAY|NOBITS)\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)\s+\S+\s+(\S*A\S*)', out):
            name, typ, addr, size = m.group(1), m.group(2), int(m.group(3), 16), int(m.group(4), 16)
            if typ == 'NOBITS': res[name] = (addr, size); continue
            f = os.path.join(td, 's.bin')
            subprocess.run(['objcopy', '-O', 'binary', '-j', name, exe, f], check=True)
            res[name] = (addr, open(f, 'rb').read())
    return res

def symbols(exe):
    import subprocess
    out = subprocess.run(['nm', '-n', exe], capture_output=True, text=True).stdout
    return [(int(w[0], 16), w[2]) for w in (l.split() for l in out.splitlines()) if len(w) == 3]

def masked_nonzero():
    """{'.pfprogN': the count of non-zero bytes the committed facts of CODE.N mask} (what a standalone build may differ in)"""
    out = {}
    for prog in PROGS:
        f = read_file(facts_path(prog))
        out['.pfprog' + prog[-1]] = sum(x[5] for x in f['masked'] if x[0] == 'own')
        if any(x[0] != 'own' for x in f['masked']): out['.pfprog' + prog[-1]] = None   # a masked byte of the reference image: not expected
    return out

def compare_exe(a, b):
    """the loaded sections of two builds of the program: every section of the same size at the same address, the
    differing bytes counted and attributed to the symbol ahead of them (lane 6.B: the standalone build against the
    normal one: they may differ only in the masked library bytes, inside the programs' data blocks .pfprog1 / .pfprog2)"""
    sa, sb = sections(a), sections(b); syms = symbols(b); ok = True; lines = []; allowed = masked_nonzero()
    import bisect
    addrs = [x for x, n in syms]
    for name in sorted(set(sa) | set(sb), key=lambda n: sa.get(n, sb.get(n))[0]):
        if name not in sa or name not in sb: lines.append('%s: only in %s' % (name, 'the first' if name in sa else 'the second')); ok = False; continue
        (aa, ba), (ab, bb) = sa[name], sb[name]
        if isinstance(ba, int) or isinstance(bb, int):
            same = aa == ab and ba == bb
            lines.append('%-14s %s (no contents, %s bytes)' % (name, 'same' if same else 'DIFFERENT address or size', bb)); ok &= same; continue
        if aa != ab or len(ba) != len(bb): lines.append('%-14s DIFFERENT address or size (%x %d / %x %d)' % (name, aa, len(ba), ab, len(bb))); ok = False; continue
        diff = [k for k in range(len(ba)) if ba[k] != bb[k]]
        where = {}
        for k in diff:
            i = bisect.bisect_right(addrs, ab + k) - 1
            n = syms[i][1] if i >= 0 else '?'
            where[n] = where.get(n, 0) + 1
        lines.append('%-14s %8d bytes, %s' % (name, len(ba), 'identical' if not diff else '%d differ: %s' % (len(diff), ', '.join('%s %d' % x for x in sorted(where.items())))))
        if diff and not name.startswith('.pfprog'): ok = False
        if name.startswith('.pfprog') and len(diff) != (allowed.get(name) if allowed.get(name) is not None else -1):
            lines.append('%-14s FAIL: %d bytes differ, the facts mask %s non-zero library bytes' % (name, len(diff), allowed.get(name))); ok = False
    return ok, lines

def main():
    a = sys.argv[1:]
    cmd = a[0] if a else 'check'
    recs = records()
    if cmd == 'write':
        missing = [os.path.relpath(b, ROOT) for b in BUILDS if not all(os.path.exists(facts_path(p, os.path.join(b, 'facts'))) for p in PROGS)]
        if missing: raise SystemExit('sdlfacts write: no record of %s (make SDL=1 and make SDL=1 BITS=64 first)' % ', '.join(missing))
        os.makedirs(FACTS, exist_ok=True)
        for prog in PROGS:
            f = mask(prog, merged(prog, [r for b, r in recs[prog]]))
            write_file(facts_path(prog), f)
            print('sdl facts %s: %s written (%d objects, %d image ranges, %d masked ranges)' % (prog, os.path.relpath(facts_path(prog), ROOT), len(f['objects']),
                  sum(len(v) for v in f['image'].values()), len(f['masked'])))
        return 0
    if cmd == 'show':
        for prog in PROGS:
            f = read_file(facts_path(prog))
            nb = {k: sum(len(h) // 2 for s, o, h in v) for k, v in f['image'].items()}
            print('%s: %d objects, %d with publics, maps %s, %d ref image bytes, %d own image bytes, %d masked ranges (%d bytes): %s' % (
                prog, len(f['objects']), len(f['pubs']), '/'.join(sorted(f['map'])), nb.get('ref', 0), nb.get('own', 0), len(f['masked']),
                sum(x[3] for x in f['masked']), ', '.join(sorted({x[4] for x in f['masked']}))))
        return 0
    if cmd == 'check':
        ok = True
        if not recs: print('sdl facts: FAIL no build recorded facts (make SDL=1 / make SDL=1 BITS=64)'); return 1
        for prog in PROGS:
            p = facts_path(prog)
            if not os.path.exists(p): print('sdl facts %s: FAIL %s missing' % (prog, os.path.relpath(p, ROOT))); ok = False; continue
            want = read_file(p)
            for b, r in recs.get(prog, []):
                bad = compare(prog, mask(prog, r), want)
                print('sdl facts %s (%s): %s' % (prog, b, 'current' if not bad else 'STALE: ' + '; '.join(bad[:8]) + (' ...' if len(bad) > 8 else '')))
                ok &= not bad
        print('sdl facts: %s%s' % ('PASS' if ok else 'FAIL', '' if ok else ' (tools/port/sdlfacts.py write after make SDL=1 and make SDL=1 BITS=64)'))
        return 0 if ok else 1
    if cmd == 'compare' and len(a) == 3:
        ok, lines = compare_exe(a[1], a[2])
        for l in lines: print('  ' + l)
        print('sdl compare: %s' % ('PASS (every loaded section identical but the masked library bytes in the programs\' data blocks)' if ok else 'FAIL'))
        return 0 if ok else 1
    raise SystemExit(__doc__)

if __name__ == '__main__': sys.exit(main())
