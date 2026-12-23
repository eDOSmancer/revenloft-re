#!/usr/bin/env python3
"""The DOS build's facts the native test tools take, recorded and replayed (lane 6.U, docs/REFACTOR.md 6.7 "Status: 6.U";
the owner's decision of 2026-12-23: no DOS build in the routine gate).

usage: tools/port/dosfacts.py record [-j N]   the record runs (RUNS below) with the DOS build present, their records in
                                              build/dosfacts/rec/ (`make dos-facts` runs this, then `write`)
       tools/port/dosfacts.py write           the records merged into link/facts/ (committed)
       tools/port/dosfacts.py check           every fact the records hold is in link/facts/ with the same value
                                              (`make dos-facts-check`: record, then check; gate row `dos-facts`, FULL=1 only)
       tools/port/dosfacts.py show            sizes of the committed files

tools/port/sdlfacts.py does the same for the SDL program's build (link/sdl, sdlprog.py --standalone).  This module serves
the other native consumers of the lean gate: the host suite (tools/port/hosttest.py, `make [test] HOST=1 BITS=64 [FIX=...]`),
the integration runs and fake runs it and the SDL tests build (tools/port/hostprog.py), the SDL tests' backend contract and
fake runs (tools/port/sdltest.py) and the SDL program's layout audit (tools/refactor/layoutaudit.py --host).  What they take
from the DOS build (build/modular-c, build/modular-fix, build/ref, the Watcom C library) goes through a few functions;
install() wraps them:
  record  (RAVENLOFT_DOSFACTS_RECORD=DIR in the environment, the record runs) each wrapped call computes its value from the
          DOS build as before and records (function, key) -> value; every process writes its records to DIR
  replay  (--standalone: `make [test] HOST=1 STANDALONE=1`, `make sdl-test STANDALONE=1`, `make layout-audit SDL=1
          STANDALONE=1`) the values come from link/facts/; a call the files do not hold ends the run (Stale); an audit
          hook refuses any open of a file under a DOS output directory (DOS_DIRS) and any start of DOSBox-X or a Watcom tool
The facts: the IMPL=c link's object list and IMPL.TXT, the public and external names of the OMF objects asked for (the
IMPL=c build's, the reference's, the FIX build's), a few object details (symbol offsets, the addends of references to a
state object, the data of an assembler object, whether an object holds only uninitialised data), the maps (IMPL=c, the
reference, the FIX build), the STACK segment, the C library's public names, the reference configuration's link objects
of a manifest item, whether a file exists, and bytes of the two images (the reference's, the IMPL=c build's) - only the
ranges asked for, with the bytes of the Watcom C library masked as sdlfacts.py masks them (an image byte inside the map
extent of a symbol no source of the repository defines is zero; "masked" lists them).  What depends on the FIX set (the
FIX build's objects and map: hosttest.Host.fixdir) is in link/facts/fix/<set>/, the rest in link/facts/<PROG>.json.

The facts are those of the DOS build of the sources they were recorded from: a change of the game's sources that changes
the DOS build (object list, names, data layout) makes them stale.  The lean gate does not notice that (it never builds DOS);
`make dos-facts-check` (FULL=1) does, and `make dos-facts` (needs the DOS toolchain) writes them anew."""
import os, sys, json, re, atexit, subprocess, time
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FACTS = os.path.join(ROOT, 'link', 'facts')
FORMAT = 1
CHUNK = 32
MODE = []                                       # [] normal, ['record'] or ['replay']
RECDIR = os.path.join(ROOT, 'build', 'dosfacts', 'rec')
# the build directories a DOS build or DOS test run writes (replay: no file under them is opened)
DOS_DIRS = ['build/modular', 'build/modular-c', 'build/modular-fix', 'build/ref', 'build/ref3', 'build/ow2', 'build/ow2-fix',
            'build/test', 'build/test-fix', 'build/test-ow2', 'build/test-ow2-fix', 'build/dos', 'build/cache', 'build/CODE1',
            'build/CODE2', 'build/gates/b4.json']
DOS_TOOLS = ('dosbox-x', 'dosbox', 'wcc386', 'wcc', 'wlink', 'wasm', 'wlib', 'wcl386')
SET_OF = [lambda: '']                           # the FIX set of the run (hosttest.py sets it: fixes.tag(FIX))

class Stale(SystemExit): pass

def rel(p):
    return None if p is None else os.path.relpath(os.path.abspath(p), ROOT).replace(os.sep, '/')

def prog_of(x):
    m = re.search(r'CODE\.?([12])', str(x))
    if not m: raise SystemExit('dosfacts: no program in %r' % (x,))
    return 'CODE' + m.group(1)

def setdep(key): return 'build/modular-fix' in str(key)

def set_name(tag):
    import fixes
    if not tag: return ''
    return 'all' if tag == fixes.tag(fixes.parse('all')) else tag.replace(',', '_')

# ------------------------------------------------------------------ the store
_F = {}                                         # (prog, set) -> {kind: {key: value}}
_IMG = {}                                       # (prog, exe) -> [(seg, off, bytes)]
_NEW = []                                       # record: [(prog, set, kind, key, value)] not yet written
_NEWIMG = []

def fact(prog, kind, key, compute, dep=None):
    """the value of (kind, key) for prog: computed (normal, record: and recorded) or replayed; JSON values"""
    s = SET_OF[0]() if (dep if dep is not None else setdep(key)) else ''
    if MODE == ['replay']:
        d = store(prog, s).get(kind, {})
        if key not in d: raise Stale('the committed facts (link/facts) do not hold %s %s of %s%s: they are stale - make dos-facts (needs the DOS build)' % (kind, key, prog, ' (FIX=%s)' % s if s else ''))
        return d[key]
    v = compute()
    if MODE == ['record']:
        if s:
            ft = os.path.join(ROOT, 'build', 'modular-fix', 'FIX.TXT')
            have = open(ft).read().strip() if os.path.exists(ft) else ''
            if have != s: raise SystemExit('dosfacts record: build/modular-fix is FIX=%s, the run FIX=%s' % (have, s))
        js = json.loads(json.dumps(v))
        d = _F.setdefault((prog, s), {}).setdefault(kind, {})
        if key not in d: d[key] = js; _NEW.append((prog, s, kind, key, js))
    return v

def store(prog, s):
    if (prog, s) not in _F:
        p = facts_path(prog, s)
        if not os.path.exists(p): raise Stale('%s missing: make dos-facts (needs the DOS build)' % rel(p))
        f = read_file(p); _F[prog, s] = f['facts']
        for exe, lst in f['image'].items(): _IMG[prog, exe] = [(sg, o, bytes.fromhex(h)) for sg, o, h in lst]
    return _F[prog, s]

def facts_path(prog, s='', d=FACTS):
    return os.path.join(d, 'fix', set_name(s), prog + '.json') if s else os.path.join(d, prog + '.json')

def image(prog, exe, seg, off, n, compute):
    if n == 0: return b''
    if MODE == ['replay']:
        store(prog, '')
        for s, o, b in _IMG.get((prog, exe), ()):
            if s == seg and o <= off and off + n <= o + len(b): return b[off - o:off - o + n]
        raise Stale('the committed facts (link/facts) do not hold %d bytes at %d:%x of %s: they are stale - make dos-facts' % (n, seg, off, exe))
    b = bytes(compute())
    if MODE == ['record']: _NEWIMG.append((prog, exe, seg, off, b))
    return b

def exists(path):
    """os.path.exists of a file of the DOS build, as a fact"""
    r = rel(path)
    return fact(prog_of(r), 'exists', r, lambda: os.path.exists(path))

# ------------------------------------------------------------------ the wrapped functions
def install(mode):
    """mode 'record' / 'replay' / None (nothing): wrap the functions of testrun, hostprog, hosttest (and layoutaudit when
    loaded) that read the DOS build"""
    if not mode or MODE: return
    MODE[:] = [mode]
    sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import testrun as T, reference
    o = {}
    for n in ('_objects_txt', 'names', 'mapinfo', 'image_bytes', 'impl_crefs', 'libpublics', 'link_objects', 'obj_syms', 'obj_ext_addends', 'obj_bss_only'):
        o[n] = getattr(T, n)
    T._objects_txt = lambda prog: [(a, k, list(s)) for a, k, s in fact(prog_of(prog), 'objects', rel(T.bdir(prog)), lambda: [[a, k, list(s)] for a, k, s in o['_objects_txt'](prog)])]
    def names(path):
        r = fact(prog_of(rel(path)), 'names', rel(path), lambda: (lambda x: [sorted(x[0]), list(x[1])])(o['names'](path)))
        return set(r[0]), list(r[1])
    T.names = names
    def mapinfo(prog, path=None):
        if path is None:                        # testrun.mapinfo's own rule, its two maps as facts
            own = os.path.join(T.bdir(prog), 'link', 'CODE.MAP')
            out = dict(mapinfo(prog, own)) if T.CONFIG != 'reference' and exists(own) else {}
            out.update(mapinfo(prog, reference.map_path(prog)))
            return out
        key = rel(path)
        if ('mapd', key) not in _MAPS:
            r = fact(prog_of(key), 'map', key, lambda: {n: list(v) for n, v in o['mapinfo'](prog, path).items()})
            _MAPS['mapd', key] = {n: tuple(v) for n, v in r.items()}
        return _MAPS['mapd', key]
    T.mapinfo = mapinfo
    def image_bytes(prog, cfg, seg, off, n, exe=None):
        e = rel(exe or reference.exe(prog))
        return image(prog_of(prog), e, seg, off, n, lambda: o['image_bytes'](prog, cfg, seg, off, n, exe))
    T.image_bytes = image_bytes
    T.impl_crefs = lambda prog: fact(prog_of(prog), 'impl', rel(T.bdir(prog)) + ('' if T.IMPL else ' (no IMPL)'), lambda: o['impl_crefs'](prog))
    T.libpublics = lambda prog, cfg, libs: set(fact(prog_of(prog), 'libpublics', ','.join(libs) + (' ow2' if T.OW2 else ''), lambda: sorted(o['libpublics'](prog, cfg, libs))))
    def link_objects(item, prog, replacing=False):
        if T.CONFIG != 'reference': return o['link_objects'](item, prog, replacing)
        return [tuple(x) for x in fact(prog_of(prog), 'reflink', '%s%s' % (item, ' replacing' if replacing else ''), lambda: [list(x) for x in o['link_objects'](item, prog, replacing)])]
    T.link_objects = link_objects
    T.obj_syms = lambda path: [tuple(x) for x in fact(prog_of(rel(path)), 'syms', rel(path), lambda: [list(x) for x in o['obj_syms'](path)])]
    T.obj_ext_addends = lambda path, name: fact(prog_of(rel(path)), 'addends', '%s %s' % (rel(path), name), lambda: o['obj_ext_addends'](path, name))
    T.obj_bss_only = lambda path: fact(prog_of(rel(path)), 'bssonly', rel(path), lambda: o['obj_bss_only'](path))
    import hostprog as HP
    ms = HP.map_stack
    HP.map_stack = lambda prog: (lambda v: tuple(v) if v else None)(fact(prog_of(prog), 'stack', rel(T.bdir(prog)), lambda: list(ms(prog)) if ms(prog) else None))
    import hosttest as H
    ode, odb, fxd = H.omf_data_extent, H.omf_data_bytes, H.Host.fixdir
    H.omf_data_extent = lambda path, label: (lambda v: tuple(v) if v else None)(fact(prog_of(rel(path)), 'extent', '%s %s' % (rel(path), label), lambda: list(ode(path, label)) if ode(path, label) else None))
    H.omf_data_bytes = lambda path, length: bytes.fromhex(fact(prog_of(rel(path)), 'databytes', '%s %d' % (rel(path), length), lambda: odb(path, length).hex()))
    def fixdir(self, prog):
        if not self.fix: return None
        r = fact(prog_of(prog), 'fixdir', T.PDIR[prog], lambda: rel(fxd(self, prog)), dep=True)
        return os.path.join(ROOT, r) if r else None
    H.Host.fixdir = fixdir
    SET_OF[0] = lambda: H.fixes.tag(H.FIX)
    if 'layoutaudit' in sys.modules: install_layoutaudit(sys.modules['layoutaudit'])
    if mode == 'replay':
        reference.require = lambda: None
        sys.addaudithook(_guard)
    else:
        atexit.register(flush)
        os.register_at_fork(after_in_child=_forked)
_MAPS = {}

def install_layoutaudit(LA):
    dm, rs = LA.dos_map, LA.ref_symbols
    LA.dos_map = lambda prog: fact(prog_of(prog), 'dosmap', prog, lambda: dm(prog))
    LA.ref_symbols = lambda prog: set(fact(prog_of(prog), 'refsyms', prog, lambda: sorted(rs(prog))))

def _forked():
    """a forked worker (hosttest.py -j): what the parent recorded is the parent's to write"""
    del _NEW[:]; del _NEWIMG[:]

_ROOTS = None
def _guard(event, args):
    global _ROOTS
    if event == 'open' and args and isinstance(args[0], (str, bytes, os.PathLike)):
        p = os.fsdecode(args[0])
        if _ROOTS is None: _ROOTS = [os.path.join(ROOT, d) for d in DOS_DIRS]
        a = os.path.abspath(p)
        if any(a == r or a.startswith(r + os.sep) for r in _ROOTS) and not (args[1:2] and isinstance(args[1], str) and args[1][:1] in 'wa'):
            raise RuntimeError('dosfacts: the replay opened %s, a file of the DOS build' % rel(a))
    elif event == 'subprocess.Popen' and args:
        a = args[1] if len(args) > 1 else None
        first = args[0] or (a.split()[0] if isinstance(a, str) and a.split() else a[0] if isinstance(a, (list, tuple)) and a else '')
        exe = os.path.basename(os.fsdecode(first)) if first else ''
        if exe.lower() in DOS_TOOLS: raise RuntimeError('dosfacts: the replay started %s' % exe)

def flush():
    """record: the new records of this process to RECDIR/<pid>-<n>.json"""
    if not _NEW and not _NEWIMG: return
    d = os.environ.get('RAVENLOFT_DOSFACTS_RECORD') or RECDIR; os.makedirs(d, exist_ok=True)
    k = 0
    while os.path.exists(os.path.join(d, '%d-%d.json' % (os.getpid(), k))): k += 1
    p = os.path.join(d, '%d-%d.json' % (os.getpid(), k))
    json.dump({'facts': [list(x) for x in _NEW], 'image': [[a, b, s, o, x.hex()] for a, b, s, o, x in _NEWIMG]}, open(p + '.tmp', 'w'))
    os.replace(p + '.tmp', p)
    del _NEW[:]; del _NEWIMG[:]

def auto(argv=()):
    """the mode a tool's command line and environment ask for: --standalone replay, RAVENLOFT_DOSFACTS_RECORD record"""
    if '--standalone' in argv: install('replay')
    elif os.environ.get('RAVENLOFT_DOSFACTS_RECORD'): install('record')

# ------------------------------------------------------------------ files
def merge_intervals(items):
    import sdlfacts
    return sdlfacts.merge_intervals(items)

def write_file(path, f):
    """JSON, one fact per line, one image line of CHUNK bytes per line (reviewable diffs)"""
    L = ['{', '"format": %d,' % FORMAT, '"program": %s,' % json.dumps(f['program']), '"set": %s,' % json.dumps(f['set']), '"facts": {']
    kinds = sorted(f['facts'])
    for j, kind in enumerate(kinds):
        items = sorted(f['facts'][kind].items())
        L.append('%s: {' % json.dumps(kind))
        L += ['%s: %s%s' % (json.dumps(k), json.dumps(v, sort_keys=True), ',' if i + 1 < len(items) else '') for i, (k, v) in enumerate(items)]
        L.append('}' + (',' if j + 1 < len(kinds) else ''))
    L += ['},', '"masked": [']
    L += [json.dumps(x) + (',' if i + 1 < len(f['masked']) else '') for i, x in enumerate(f['masked'])]
    L += ['],', '"image": {']
    exes = sorted(f['image'])
    for j, exe in enumerate(exes):
        L.append('%s: [' % json.dumps(exe)); ivs = f['image'][exe]
        for i, (seg, off, hx) in enumerate(ivs):
            lines = [hx[k:k + 2 * CHUNK] for k in range(0, len(hx), 2 * CHUNK)] or ['']
            L.append('[%d, %d, [' % (seg, off))
            L += [json.dumps(x) + (',' if k + 1 < len(lines) else '') for k, x in enumerate(lines)]
            L.append(']]' + (',' if i + 1 < len(ivs) else ''))
        L.append(']' + (',' if j + 1 < len(exes) else ''))
    L += ['}', '}']
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w').write('\n'.join(L) + '\n')

def read_file(path):
    f = json.load(open(path))
    if f.get('format') != FORMAT: raise SystemExit('%s: format %s, this tool reads %d' % (path, f.get('format'), FORMAT))
    f['image'] = {e: [[s, o, ''.join(h) if isinstance(h, list) else h] for s, o, h in v] for e, v in f['image'].items()}
    return f

def records(d=RECDIR):
    """{(prog, set): {'facts': {kind: {key: value}}, 'image': {exe: [(seg, off, bytes)]}}} of the record files"""
    out = {}
    if not os.path.isdir(d): return out
    for fn in sorted(os.listdir(d)):
        if not fn.endswith('.json'): continue
        r = json.load(open(os.path.join(d, fn)))
        for prog, s, kind, key, v in r['facts']:
            e = out.setdefault((prog, s), {'facts': {}, 'image': {}})['facts'].setdefault(kind, {})
            if key in e and e[key] != v: raise SystemExit('dosfacts: two records of %s %s of %s differ (%s)' % (kind, key, prog, fn))
            e[key] = v
        for prog, exe, seg, off, hx in r['image']:
            out.setdefault((prog, ''), {'facts': {}, 'image': {}})['image'].setdefault(exe, []).append((seg, off, bytes.fromhex(hx)))
    return out

def finish(prog, s, rec):
    """a record as the committed file holds it: images merged and the C library's bytes masked"""
    import sdlfacts
    f = {'format': FORMAT, 'program': prog, 'set': s, 'facts': rec['facts'], 'masked': [], 'image': {}}
    defined = set()
    for kind in ('names',):
        for k, v in rec['facts'].get(kind, {}).items(): defined |= set(v[0])
    for exe, items in sorted(rec['image'].items()):
        mp = '%s/%s/link/CODE.MAP' % (os.path.dirname(exe), prog)
        seg2 = {n: (v[1], v[2]) for n, v in (rec['facts'].get('map', {}).get(mp) or map_of(prog, mp)).items() if v[0] == 2}
        lib = sdlfacts.library_symbols('CODE.' + prog[-1], seg2, defined)
        lst = []
        for seg, ivs in sorted(merge_intervals(items).items()):
            for off, b in ivs:
                b = bytearray(b)
                if seg == 2:
                    for n, (so, sz) in sorted(lib.items()):
                        lo, hi = max(off, so), min(off + len(b), so + sz)
                        if lo < hi and any(b[lo - off:hi - off]):
                            f['masked'].append([exe, seg, lo, hi - lo, n, sum(1 for x in b[lo - off:hi - off] if x)])
                            b[lo - off:hi - off] = bytes(hi - lo)
                lst.append([seg, off, bytes(b).hex()])
        f['image'][exe] = lst
    f['masked'].sort()
    return f

def map_of(prog, mp):
    """the map mp of the DOS build (write / check: an image whose map no consumer asked for)"""
    sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
    import testrun as T
    return {n: list(v) for n, v in T.mapinfo('CODE.' + prog[-1], os.path.join(ROOT, mp)).items()}

def compare(have, want):
    """the problems of a record (finished) against the committed file"""
    bad = []
    for kind, d in have['facts'].items():
        w = want['facts'].get(kind, {})
        for k, v in d.items():
            if k not in w: bad.append('%s %s: not committed' % (kind, k))
            elif w[k] != v: bad.append('%s %s: differs' % (kind, k))
    for exe, ivs in have['image'].items():
        wiv = [(s, o, bytes.fromhex(h)) for s, o, h in want['image'].get(exe, [])]
        for s, o, h in ivs:
            b = bytes.fromhex(h)
            if not any(ws == s and wo <= o and o + len(b) <= wo + len(wb) and wb[o - wo:o - wo + len(b)] == b for ws, wo, wb in wiv):
                bad.append('image %s %d:%x (%d bytes)' % (exe, s, o, len(b)))
    return bad

# ------------------------------------------------------------------ the record runs
def runs(jobs):
    """the commands whose DOS facts the lean gate replays (tools/refactor/gates.py LEAN), as normal runs against the DOS
    build (make IMPL=c, make FIX=all, the reference): the host suite and its programs (default and FIX=all, 64 bits), the
    64-bit SDL program's tests (default, FIX=release, FIX=all: their backend contract and fake runs) on the normal SDL builds,
    and its layout audit"""
    j = 'J=%d' % jobs
    return [['make', 'all', 'HOST=1', 'BITS=64'], ['make', 'test', 'HOST=1', 'BITS=64', j],
            ['make', 'all', 'HOST=1', 'BITS=64', 'FIX=all'], ['make', 'test', 'HOST=1', 'BITS=64', 'FIX=all', j],
            ['make', 'all', 'SDL=1', 'BACKEND=direct', 'BITS=64'], ['make', 'layout-audit', 'SDL=1', 'BACKEND=direct', 'BITS=64'],
            ['make', 'sdl-test', 'T=--unit --e2e', 'BACKEND=direct', 'BITS=64'],
            ['make', 'all', 'SDL=1', 'BACKEND=direct', 'BITS=64', 'FIX=release'], ['make', 'sdl-test', 'T=--unit --e2e --fix-dos=saved', 'BACKEND=direct', 'BITS=64', 'FIX=release'],
            ['make', 'all', 'SDL=1', 'BACKEND=direct', 'BITS=64', 'FIX=all'], ['make', 'sdl-test', 'T=--unit --e2e --fix-dos=saved', 'BACKEND=direct', 'BITS=64', 'FIX=all']]

def record(jobs):
    import shutil
    if os.path.isdir(RECDIR): shutil.rmtree(RECDIR)
    os.makedirs(RECDIR)
    ft = os.path.join(ROOT, 'build', 'modular-fix', 'FIX.TXT')
    sys.path.insert(0, os.path.join(ROOT, 'tools')); import fixes
    if not os.path.exists(ft) or open(ft).read().strip() != fixes.tag(fixes.parse('all')):
        raise SystemExit('dosfacts record: build/modular-fix is not the FIX=all build (make FIX=all first)')
    env = {k: v for k, v in os.environ.items() if k not in ('MAKEFLAGS', 'MAKELEVEL', 'MFLAGS')}
    env['RAVENLOFT_DOSFACTS_RECORD'] = RECDIR
    logs = os.path.join(ROOT, 'build', 'dosfacts'); bad = []
    for k, cmd in enumerate(runs(jobs)):
        t0 = time.time(); log = os.path.join(logs, 'run%02d.log' % k)
        with open(log, 'w') as f: rc = subprocess.run(['make', '-j1', '--no-print-directory'] + cmd[1:], cwd=ROOT, env=env, stdout=f, stderr=subprocess.STDOUT).returncode
        print('dosfacts record: %-70s exit %d in %.0f s (%s)' % (' '.join(cmd), rc, time.time() - t0, rel(log)), flush=True)
        if rc: bad.append(' '.join(cmd))
    # the runs record what they ask whatever their verdicts; a run that failed may have asked less than the gate will
    if bad: print('dosfacts record: %d run(s) failed (%s): the records may be incomplete' % (len(bad), '; '.join(bad)))
    return 1 if bad else 0

def main():
    a = sys.argv[1:]; cmd = a[0] if a else 'show'
    sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    if cmd == 'record':
        jobs = int(a[a.index('-j') + 1]) if '-j' in a else 6
        return record(jobs)
    if cmd in ('write', 'check'):
        recs = records()
        if not recs: print('dos facts: FAIL no records in %s (tools/port/dosfacts.py record)' % rel(RECDIR)); return 1
        ok = True
        if cmd == 'write':
            for (prog, s), r in sorted(recs.items()):
                f = finish(prog, s, r); p = facts_path(prog, s); write_file(p, f)
                print('dos facts %s%s: %s written (%d facts, %d image ranges, %d masked ranges)' % (prog, ' FIX=%s' % set_name(s) if s else '', rel(p),
                      sum(len(v) for v in f['facts'].values()), sum(len(v) for v in f['image'].values()), len(f['masked'])))
            return 0
        for (prog, s), r in sorted(recs.items()):
            p = facts_path(prog, s)
            if not os.path.exists(p): print('dos facts %s: FAIL %s missing' % (prog, rel(p))); ok = False; continue
            bad = compare(finish(prog, s, r), read_file(p))
            print('dos facts %s%s: %s' % (prog, ' FIX=%s' % set_name(s) if s else '', 'current' if not bad else 'STALE: ' + '; '.join(bad[:8]) + (' ... (%d)' % len(bad) if len(bad) > 8 else '')))
            ok &= not bad
        print('dos facts: %s%s' % ('PASS' if ok else 'FAIL', '' if ok else ' (make dos-facts)'))
        return 0 if ok else 1
    if cmd == 'show':
        for dp, dn, fn in sorted(os.walk(FACTS)):
            for x in sorted(fn):
                f = read_file(os.path.join(dp, x))
                print('%s: %d bytes, %s; %d image bytes, %d masked ranges' % (rel(os.path.join(dp, x)), os.path.getsize(os.path.join(dp, x)),
                      ', '.join('%s %d' % (k, len(v)) for k, v in sorted(f['facts'].items())), sum(len(h) // 2 for v in f['image'].values() for s, o, h in v), len(f['masked'])))
        return 0
    raise SystemExit(__doc__)

if __name__ == '__main__': sys.exit(main())
