#!/usr/bin/env python3
"""Host build of the unit tests (docs/REFACTOR.md 6.6, phase 5, first rung; report docs/refactor/port-probe.md).

usage: tools/port/hosttest.py [--m64] [--pie] [--gaps] [--all] [-v] [TEST ...]       (`make host-test`: the tests of tests/host.txt)
  (default)  every test of tests/host.txt: NAME PROGS per line (PROGS 1, 2 or 1,2; a subset of the manifest's)
  TEST ...   only these (names of tests/manifest.txt; all their programs)
  --all      every unit test of tests/manifest.txt that is not `slow` (the probe: which build, which run, which match)
  --m64      x86-64 instead of i386 (gcc -m64);  --pie  position-independent executables (default: -no-pie)
  --long32   (with --m64) the test-side files (driver, its C files, t.c) with `long` as int (compat.h PORT_LONG32):
             the framework's CRCs and the drivers' generators assume a 32-bit long; the game's code keeps the host's
  --gaps     16 filler bytes (0xa5) between two data stubs that do not touch in the program's map: a test whose output
             depends on the stub behind an object it reads or writes past (the set of linked objects decides which
             stub that is) differs; the same expected files
  -v         the differing lines, the compiler's first errors

Each test is built as tools/refactor/testrun.py builds it for the modular configuration with the C references
(IMPL=c), but with the host's gcc into a native executable, and run natively; its output is compared with the same
expected file (tests/expected/..., tests/expected-local/... for `data` tests):
  - the driver and the test's own C files: names translated as testrun.py does (twin tests for CODE.1 through
    docs/refactor/twins.csv), -DTEST_CODEn -DTEST_MODULAR -DTEST_IMPL_C -Drand=rng_next -Dsrand=rng_seed;
  - the game's code: the source files of the objects testrun.py would link (link_objects over build/modular-c, the
    phase 3 objects that define what they import, src/core/rng.c where the generator is used), each the text the
    modular build compiles (names translated back to the original ones), with gcc -m32 -std=gnu89 -fpermissive
    -fpack-struct=1 -fwrapv -fno-strict-aliasing, -funsigned-char (-fsigned-char where the module is compiled -j),
    -include tools/port/compat.h -include records.h -Dopen=port_open and the shim headers of tools/port/include;
  - an assembler object is not built: the C references that replace its routines are (IMPL=c); its data (the
    labels the build exports) become data stubs initialised from the reference image;
  - stubs as testrun.py makes them: every game symbol the objects import and nothing defines; functions call
    test_unexpected(k), data are zero bytes of the reference map's size (init= from the reference image), all in one
    block in the program's address order (t_stubdata_lo / _hi); the region table of t_region();
  - tools/port/host/dosshim.c: the Watcom library and DOS calls (no-ops that count).
Verdicts: ok, DIFF (output differs), FAIL (ran, no PASSED / FAILED line, or exit by signal), BUILD-FAIL (compile or
link error; the first error is shown), SKIP (asm fixture / data test without GAMEDIR / no expected file).
Needs build/modular-c (make IMPL=c) and the reference (make reference) for the object lists, map sizes and image
bytes; a data test needs the local goldens (make goldens).  Output: build/port/host/<i386|x86_64>/<PROG>/<TEST>/,
summary in build/port/host/<arch>/summary.txt.  Exit status 1 if any listed test is not ok."""
import sys, os, re, shutil, subprocess, time, json
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
os.environ.setdefault('CONFIG', 'modular')
import testrun as T
import build, fragments, names

T.CONFIG = 'modular'; T.IMPL = 'c'
sys.modules.setdefault('testrun', T)
PORT = os.path.join(ROOT, 'tools', 'port')
HOSTLIST = os.path.join(ROOT, 'tests', 'host.txt')
HOST_BACKEND = ['src/platform/host/vga.c']     # linked into every host test program (genuine backend services)

def objects(prog):
    """{object: (kind, source file, options)} of the IMPL=c build (OBJECTS.TXT and link/modular/<PROG>/order.txt)"""
    opts = {o: (k, w, a) for k, o, w, a in build.modular_order(prog)}
    return {o: (k, src[0] if src else None, opts.get(o, (k, None, ''))[2]) for o, k, src in T._objects_txt(prog)}

def game_text(prog, path):
    tr = names.translator(T.PDIR[prog])
    return tr(path, fragments.modular_text(T.PDIR[prog], path))

def nm(path):
    """(defined, undefined) global symbols of an object (nm -P)"""
    out = subprocess.run(['nm', '-P', '-g', path], capture_output=True, text=True).stdout
    d, u = set(), set()
    for l in out.splitlines():
        w = l.split()
        if len(w) < 2: continue
        (u if w[1] in ('U', 'w', 'v') else d).add(w[0])
    return d, u

class Host:
    def __init__(self, m64=False, pie=False, verbose=False, long32=False, gaps=False):
        self.long32 = long32; self.gaps = gaps
        self.arch = 'x86_64' if m64 else 'i386'; self.m = '-m64' if m64 else '-m32'; self.pie = pie; self.verbose = verbose
        self.root = os.path.join(ROOT, 'build', 'port', 'host', self.arch); self.cfg = T.config(); self.inc = {}
    def headers(self, prog):
        if prog in self.inc: return self.inc[prog]
        d = os.path.join(self.root, T.PDIR[prog], 'INC'); os.makedirs(d, exist_ok=True)
        T.copy_headers(prog, d)
        shutil.copy(os.path.join(T.TESTS, 't.h'), os.path.join(d, 't.h'))
        for f in os.listdir(os.path.join(T.TESTS, 'include')): shutil.copy(os.path.join(T.TESTS, 'include', f), os.path.join(d, f))
        if os.path.exists(os.path.join(d, 'STATE.H')):         # step 3.10: tests/state.h (copy_headers writes it as DOS sees it)
            os.replace(os.path.join(d, 'STATE.H'), os.path.join(d, 'state.h'))
        self.inc[prog] = d; return d
    def cflags(self, prog, game, signed=False):
        f = [self.m, '-std=gnu89', '-fpermissive', '-w', '-O1', '-g', '-fwrapv', '-fno-strict-aliasing', '-fno-common',
             '-fno-delete-null-pointer-checks', '-fpack-struct=1', '-fsigned-char' if signed else '-funsigned-char',
             '-include', os.path.join(PORT, 'compat.h'), '-I', os.path.join(PORT, 'include'), '-I', self.headers(prog)]
        if not self.pie: f += ['-fno-pie']
        if game: f += ['-include', 'records.h', '-Dopen=port_open']     # Watcom's open() flag values (dosshim.c)
        else: f += (['-DPORT_LONG32'] if self.long32 else []) + ['-DTEST_CODE%s' % prog[-1], '-DTEST_MODULAR', '-DTEST_IMPL_C', '-Drand=rng_next', '-Dsrand=rng_seed']
        return f
    def cc(self, flags, src, obj, log):
        p = subprocess.run(['gcc'] + flags + ['-c', src, '-o', obj], capture_output=True, text=True, errors='replace')
        if p.returncode:
            log.append('%s: %s' % (os.path.basename(src), next((l for l in p.stderr.splitlines() if 'error' in l), p.stderr.strip()[:300])))
            return False
        return True

    def build(self, t, prog):
        """returns (executable or None, notes)"""
        P = T.PDIR[prog]; d = os.path.join(self.root, P, t.name); notes = []
        if os.path.isdir(d):
            for f in os.listdir(d):
                if os.path.isfile(os.path.join(d, f)): os.remove(os.path.join(d, f))
        os.makedirs(d, exist_ok=True)
        tr, mods = T.translator(prog, t.twin); objs = objects(prog); log = []
        def copy(src, dst):
            txt = T.original_names(src, open(os.path.join(T.TESTS, src), errors='replace').read(), prog, t.twin)
            if tr: txt = tr(txt)
            open(os.path.join(d, dst), 'w').write(txt); return txt
        srcs = [copy(t.source, 'TEST.c')]; units = [('TEST.c', False, False)]; ref_srcs = list(srcs)
        shutil.copy(os.path.join(T.TESTS, 't.c'), os.path.join(d, 't.c')); units.append(('t.c', False, False))
        if 'stubcrc' in t.opt:                       # the whole stub region's CRC (testrun.prepare, tests/tstub.c)
            open(os.path.join(d, 'TEST.c'), 'w').write('#define t_done t_done_stubcrc\n' + srcs[0])
            shutil.copy(os.path.join(T.TESTS, 'tstub.c'), os.path.join(d, 'tstub.c')); units.append(('tstub.c', False, False))
        modobjs = []; asm = []
        for item in t.link + t.newlink:
            base = os.path.splitext(os.path.basename(item))[0]
            if item.startswith('src/') or not item.endswith(('.c', '.asm')):
                for o, m in T.link_objects(item, prog):
                    if o not in [x for x, _ in modobjs]: modobjs.append((o, m))
            elif item.endswith('.asm'):
                return None, ['asm fixture %s (WASM syntax: no host build)' % item]
            else:
                srcs.append(copy(item, 'tc_' + base + '.c')); units.append(('tc_' + base + '.c', False, False))
                if item in t.link: ref_srcs.append(srcs[-1])
        # phase 3 objects that define what the linked game objects import (testrun.prepare does the same)
        p3 = [(o, T.names(os.path.join(T.bdir(prog), 'cc', o.upper() + '.OBJ'))[0]) for o, f in T.phase3_objects(prog)]
        p3 = [(o, pub) for o, pub in p3 if not pub & set(T.state_objects(prog))]   # the state objects: generated (below)
        p3 = T.span_skip_objects(t, prog, p3)        # lane 4.G3: a data-only definitions object inside a span: stubs there
        own = set().union(*(T.defined_in_source(x) for x in srcs))
        while True:
            pub_, ext_ = set(), set()
            for o, m in modobjs:
                a, b = T.names(os.path.join(T.bdir(prog), 'cc', o.upper() + '.OBJ')); pub_ |= a; ext_ |= set(b)
            add = [o for o, pub in p3 if o not in [x for x, _ in modobjs] and pub & (ext_ - pub_ - own)]
            if not add: break
            modobjs += [(o, None) for o in add]
        uses_rng = any(re.search(r'\b(s?rand|rng_next|rng_seed)\b', x) for x in srcs) or any(
            n.strip('_') in ('rng_next', 'rng_seed') for o, m in modobjs for n in T.names(os.path.join(T.bdir(prog), 'cc', o.upper() + '.OBJ'))[1])
        if uses_rng:
            for o, m in T.rng_objects(prog):
                if o not in [x for x, _ in modobjs]: modobjs.append((o, m))
        asmdata = set(); pubs = {}
        for o, m in modobjs:
            kind, src, opt = objs[o]
            pubs[o] = T.names(os.path.join(T.bdir(prog), 'cc', o.upper() + '.OBJ'))[0]
            if kind == 'asm': asm.append(o); asmdata |= pubs[o]; continue
            fn = 'g_%s.c' % o
            open(os.path.join(d, fn), 'w', encoding='latin-1').write(game_text(prog, src))
            units.append((fn, True, ' -j' in ' ' + opt))
        if asm: notes.append('assembler objects not built: %s' % ' '.join(asm))
        # compile
        ok = True; ofiles = []
        for fn, game, signed in units:
            o = os.path.join(d, fn[:-2] + '.o'); ofiles.append(o)
            ok &= self.cc(self.cflags(prog, game, signed), os.path.join(d, fn), o, log)
        sh = os.path.join(self.root, 'dosshim%s.o' % ('-pie' if self.pie else '')); hbo = []
        if not os.path.exists(sh) or os.path.getmtime(sh) < os.path.getmtime(os.path.join(PORT, 'host', 'dosshim.c')):
            ok &= self.cc([self.m, '-std=gnu99', '-O1', '-w', '-I', os.path.join(PORT, 'include')] + ([] if self.pie else ['-fno-pie']),
                          os.path.join(PORT, 'host', 'dosshim.c'), sh, log)
        for hb in HOST_BACKEND:                     # the host backend (src/platform/host): the VGA model, ...
            ho = os.path.join(self.root, 'hb_%s%s.o' % (os.path.splitext(os.path.basename(hb))[0], '-pie' if self.pie else ''))
            if not os.path.exists(ho) or os.path.getmtime(ho) < os.path.getmtime(os.path.join(ROOT, hb)):
                ok &= self.cc([self.m, '-std=gnu99', '-O1', '-w', '-fno-strict-aliasing'] + ([] if self.pie else ['-fno-pie']), os.path.join(ROOT, hb), ho, log)
            hbo.append(ho)
        if not ok: return None, notes + log
        # stubs (testrun.prepare)
        have, want = set(), []
        for o in ofiles + [sh] + hbo:
            a, b = nm(o); have |= a; want += sorted(b)
        # the stub numbers in the order testrun.py gives them (the imports of the linked objects in link order: the
        # stub report prints in that order), then what only the host objects import
        dos = [n for o, m in modobjs for n in T.names(os.path.join(T.bdir(prog), 'cc', o.upper() + '.OBJ'))[1]]
        want = dos + [n for n in want if n not in set(dos)]
        mi = T.mapinfo(prog); refmap = T.mapinfo(prog, T.reference.map_path(prog)); init = set(str(t.opt.get('init', '')).split(','))
        code, data = [], []
        # step 3.10: the state objects this test needs, generated with a label per member under the original global's
        # name (testrun.state_asm): what the game objects import or the test-side files name
        smap = T.state_map(prog); toks = set(re.findall(r'[A-Za-z_]\w*', ''.join(srcs)))
        states = [o for o in T.state_objects(prog) if o in dos or any(m in toks for m, (oo, off, z) in smap.items() if oo == o)]   # statemap order
        have |= set(states) | {m for m, (oo, off, z) in smap.items() if oo in states}
        states, inline, idata = T.span_states(t, prog, states, self.cfg, init)   # lane 4.G3: a state object inside a span lies there
        data += idata
        libs = ['3CSDL.B', '3CSDL.A', 'CLIB3S.LIB'] if prog == 'CODE.1' else ['CLIB3S.LIB']
        os.makedirs(os.path.join(ROOT, 'build', 'test', P), exist_ok=True)
        lib = T.libpublics(prog, self.cfg, libs)            # the Watcom C library's names: the host C library / dosshim.c has them
        # the data of an assembler object that is not built (its C references are): one block per object, every data
        # label at its distance from the first as the object lays them out (the IMPL=c build's map: the labels inside
        # a block such as g_vga_state are public there only), the bytes from the reference image (lane 5.C: before, each
        # label was a stub of its own, placed by the reference's map where it had one, so that a label the reference
        # does not name could land elsewhere - vga4 / vga5 read the clip variables from g_vga_state + 0x29)
        own = T.mapinfo(prog, os.path.join(T.bdir(prog), 'link', 'CODE.MAP')); ablocks = []; asmlabels = set()
        for o in asm:
            labs = sorted((own[n][1], n) for n in pubs[o] - have if n in own and own[n][0] == 2)
            if not labs: continue
            lo = labs[0][0]; hi = max(own[n][1] + own[n][2] for _, n in labs)
            anchor = next(((off, n) for off, n in labs if n in refmap and refmap[n][0] == 2), None)
            b_ = T.image_bytes(prog, self.cfg, 2, refmap[anchor[1]][1] - (anchor[0] - lo), hi - lo) if anchor else bytes(hi - lo)
            ablocks.append(([(n, off - lo) for off, n in labs], b_)); asmlabels |= {n for _, n in labs}
        if 'stubs' in t.opt or asmdata:
            for n in dict.fromkeys(want):
                if n in have or n in lib or n in asmlabels or n.startswith(('t_stub', 't_regions')): continue
                if n not in mi and 'FUN_' not in n and n not in asmdata: continue          # the host C library's
                if 'stubs' not in t.opt and n not in asmdata: continue
                s, off, z = mi.get(n, (1 if 'FUN_' in n else 2, 0, 4))
                if s == 1 and n not in asmdata: code.append(n)
                else:
                    b = T.image_bytes(prog, self.cfg, s, off, z) if (n in init or '*' in init or n in asmdata) and n in refmap else None
                    data.append((n, z, b))
        # the data of an assembler object that is not built: all of its labels, in address order, from the image (the
        # C references and t_region() read it as the DOS build has it)
        for n in sorted(asmdata - have - asmlabels - {x[0] for x in data}):
            if n in refmap and refmap[n][0] == 2:
                s_, off, z = mi.get(n); data.append((n, z, T.image_bytes(prog, self.cfg, s_, off, z)))
        fill_at = {}                                    # span=: filler between the stubs of a span (testrun.span_fills)
        def add_fills():
            if fill_at or t.opt.get('span') in (None, True): return
            for a_, z_ in T.span_fills(t, prog, [(n, z) for n, z, b in data]): fill_at['t_fill_%05x' % a_] = a_; data.append(('t_fill_%05x' % a_, z_, None))
        addr = lambda n: fill_at[n] if n in fill_at else mi.get(n, (2, 1 << 30, 0))[1]
        full = None                                     # the stub region's view without the 64 KB cut (stubcrc)
        with open(os.path.join(d, 'STUBS.c'), 'w') as f:
            f.write('/* generated by tools/port/hosttest.py */\nextern void test_unexpected(int);\n')
            for k, n in enumerate(code): f.write('void %s(void) { test_unexpected(%d); }\n' % (n, k))
            f.write('const int t_stub_count = %d;\nint t_stub_hits[%d];\nconst char *const t_stub_name[] = { %s0 };\n' % (len(code), len(code) + 1, ''.join('"%s", ' % n for n in code)))
            reg = T.regions(prog); back = {v: k for k, v in mods.items()} if tr else {}; ent = {}
            # the regions and the views of tests/t.c as testrun.prepare makes them for the modular configuration (step 3.10):
            # a region whose objects do not lie in the DOS object as in the reference is the reference's sequence of its
            # objects, each read where it is; with state objects the stub region is the reference's stub list
            views = []; known = set(have) | {x[0] for x in data} | {n for o in pubs for n in pubs[o]}
            for o, m in modobjs:
                for seg, (lo, hi, z) in sorted(reg.get(m, {}).items()):
                    robj = T.region_objects(prog).get(m, {}).get(seg, [])
                    if robj and all(n in known for n, z_ in robj) and not T.same_layout(os.path.join(T.bdir(prog), 'cc', o.upper() + '.OBJ'), robj):
                        k = len(views); views.append(('&t_viewkey[%d]' % (2 * k), '&t_viewkey[%d]' % (2 * k + 1), robj))
                        for nm_ in {m, back.get(m, m)}: ent[nm_, seg] = '{ "%s.%s", &t_viewkey[%d], &t_viewkey[%d] }' % (nm_, seg, 2 * k, 2 * k + 1)
                    elif lo in pubs[o] and hi in pubs[o]:
                        f.write('extern unsigned char %s, %s;\n' % (lo, hi) if lo != hi else 'extern unsigned char %s;\n' % lo)
                        for nm_ in {m, back.get(m, m)}: ent.setdefault((nm_, seg), '{ "%s.%s", &%s, &%s + %d }' % (nm_, seg, lo, hi, z))
            if states and 'stubs' in t.opt:
                if t.modonly:
                    # as testrun.prepare: what the linked objects import and nothing linked defines - the DOS objects'
                    # own publics count as defined, their static symbols (LPUBDEF / LEXTDEF) included, which nm of the
                    # host objects does not list and no stub may name (lane 4.X3)
                    dospub = set().union(*pubs.values()) if pubs else set()
                    rs = [n for n in dict.fromkeys(dos) if (n not in have and n not in dospub) or n in states]
                    rs = [x for n in rs for x in ([n] if n not in states else T.state_refs(prog, [os.path.join(T.bdir(prog), 'cc', o.upper() + '.OBJ') for o, mm in modobjs], n))]
                else: rs = T.ref_stubs(t, prog, self.cfg, libs, set(), ref_srcs)
                rs = sorted(rs, key=lambda n: mi.get(n, (2, 1 << 30, 0))[1]); late = []
                for n in rs:                          # a stub of the reference that nothing defines here: a stub here as well
                    if n not in known and n not in lib:
                        s_, o_, z_ = mi.get(n, (2, 0, 4))
                        if s_ != 1: late.append((n, z_, T.image_bytes(prog, self.cfg, s_, o_, z_) if (n in init or '*' in init) and n in refmap else None))
                data += late
                add_fills()
                segs = [(n, mi.get(n, (2, 0, 4))[2]) for n in rs if mi.get(n, (2, 0, 4))[0] != 1 and n not in lib]
                inspan = [(n, z) for n, z, b in data if n not in fill_at and n not in rs and n in mi and mi[n][0] != 1 and
                          any(lo_ <= mi[n][1] < hi_ for lo_, hi_ in T.span_ranges(t, prog))] if t.opt.get('span') not in (None, True) else []
                if fill_at or inspan:                 # as testrun.prepare: the filler and this link's stubs of a span in address order
                    at = [mi.get(n, (2, 1 << 30, 0))[1] for n in rs if mi.get(n, (2, 0, 4))[0] != 1 and n not in lib]
                    segs = [x for a_, k_, x in sorted([(a_, k_, x) for k_, (a_, x) in enumerate(zip(at, segs))] +
                                                      [(fill_at[n], -1, (n, z)) for n, z, b in data if n in fill_at] + [(mi[n][1], -1, (n, z)) for n, z in inspan])]
                tot = sum(z for n, z in segs); full = list(segs)
                if tot > 0xffff:                      # the reference's 16-bit PUBDEF offset of t_stubdata_hi (testrun.prepare)
                    cut = tot & 0xffff; out = []
                    for n, z in segs:
                        if cut <= 0: break
                        out.append((n, min(z, cut))); cut -= z
                    segs = out
                views.append(('t_stubdata_lo', 't_stubdata_hi', segs))
            add_fills()
            if 'stubcrc' in t.opt:                    # tests/tstub.c's region: size, view key, objects left out (testrun.prepare)
                if full is None and self.gaps: full = [(n, z) for n, z, b in sorted(data, key=lambda x: addr(x[0]))]
                total = sum(z for n, z in full) if full is not None else sum(z for n, z, b in data)
                if full is not None: k = len(views); views.append(('&t_viewkey[%d]' % (2 * k), '&t_viewkey[%d]' % (2 * k + 1), full))
                ex = [T.names_lookup(prog, x) for x in str(t.opt['stubcrc']).split(',') if x] if t.opt['stubcrc'] is not True else []
                f.write('const unsigned long t_stubdata_total = %dUL;\nextern unsigned char t_viewkey[];\n' % total)
                f.write('const unsigned char *const t_stubfull_key[2] = { %s };\n' % ('&t_viewkey[%d], &t_viewkey[%d]' % (2 * k, 2 * k + 1) if full is not None else '0, 0'))
                f.write(''.join('extern unsigned char %s;\n' % x for x in ex) + 'struct t_stubex { const void *p; unsigned n; };\n')
                f.write('const struct t_stubex t_stubcrc_ex[] = { %s{ 0, 0 } };\nconst int t_stubcrc_nex = %d;\n' % (''.join('{ &%s, %d }, ' % (x, mi[x][2]) for x in ex), len(ex)))
            ent = list(ent.values())
            for lo_, hi_, vo in views:
                for n, z in vo:
                    if n: f.write('extern unsigned char %s;\n' % n)
            f.write('extern unsigned char t_stubdata_lo[], t_stubdata_hi[];\nunsigned char t_viewkey[%d];\n' % (2 * len(views) + 2))
            f.write('struct t_viewseg { const unsigned char *p; unsigned n; };\nstruct t_viewdef { const unsigned char *lo, *hi; const struct t_viewseg *seg; };\n')
            for k, (lo_, hi_, vo) in enumerate(views):
                f.write('static const struct t_viewseg t_vs%d[] = { %s{ 0, 0 } };\n' % (k, ''.join('{ %s, %d }, ' % ('&' + n if n else '0', z) for n, z in vo if z)))
            f.write('const struct t_viewdef t_views[] = { %s{ 0, 0, 0 } };\n' % ''.join('{ %s, %s, t_vs%d }, ' % (lo_, hi_, k) for k, (lo_, hi_, vo) in enumerate(views)))
            f.write('struct t_regdef { const char *name; unsigned char *lo, *hi; };\nconst struct t_regdef t_regions[] = { %s };\n' % ''.join(e + ', ' for e in ent + ['{ 0, 0, 0 }'])[:-2])
        with open(os.path.join(d, 'STUBDATA.s'), 'w') as f:
            f.write('# generated by tools/port/hosttest.py: data stubs in the program\'s address order, the map\'s sizes\n.data\n.balign 16\n.globl t_stubdata_lo\nt_stubdata_lo:\n')
            end = None
            for n, z, b in sorted(data, key=lambda x: addr(x[0])):
                b = b if b is not None else bytes(z)
                # --gaps: a filler between two stubs that do not touch in the program (the bytes there belong to objects
                # the test does not link): a test that reads or writes past a stub into its neighbour in the stub list
                # (an artefact of the stub set) changes its output; stubs that touch in the program stay together
                inmap = n in mi or n in fill_at
                if self.gaps and inmap and end is not None and addr(n) != end: f.write('    .fill 16,1,0xa5\n')
                end = addr(n) + z if inmap else None
                if n in inline: f.write('.globl %s\n%s:\n' % (inline[n], inline[n]))   # testrun.span_states: the object at its first member
                f.write('.globl %s\n%s:\n' % (n, n) + ''.join('    .byte %s\n' % ','.join(str(x) for x in b[k:k + 16]) for k in range(0, len(b), 16)))
            f.write('.globl t_stubdata_hi\nt_stubdata_hi:\n')
            # step 3.10: the state objects (testrun.state_asm): one block each, a label per member, zero bytes or the
            # reference image's for the members named in init= and, as state_asm does since lane 4.G1, for a member
            # whose original object has a non-zero content in the image (lane 4.A1c: the tables that are state objects)
            # in the order of the state map, each directly behind the one ahead of it (g_view ahead of g_game, B203)
            for k, o in enumerate(states):
                f.write(('.balign 16\n' if k == 0 else '') + '.globl %s\n%s:\n' % (o, o))
                for off, z, m in sorted((off, z, m) for m, (oo, off, z) in smap.items() if oo == o):
                    b = T.image_bytes(prog, self.cfg, *refmap[m][:2], z) if m in refmap else None
                    if b is not None and not (any(b) or m in init or '*' in init): b = None
                    f.write('.globl %s\n%s:\n' % (m, m) + (''.join('    .byte %s\n' % ','.join(str(x) for x in b[k:k + 16]) for k in range(0, len(b), 16)) if b else '    .zero %d\n' % z))
            for labs, b_ in ablocks:                  # the assembler objects' data blocks (above)
                f.write('.balign 16\n'); at = {}
                for n, off in labs: at.setdefault(off, []).append(n)
                for k in range(len(b_)):
                    for n in at.get(k, []): f.write('.globl %s\n%s:\n' % (n, n))
                    f.write('    .byte %d\n' % b_[k])
            f.write('.section .note.GNU-stack,"",@progbits\n')
        open(os.path.join(d, 'STUBS.TXT'), 'w').write(''.join('%d %s\n' % (k, n) for k, n in enumerate(code)))
        ok &= self.cc([self.m, '-w', '-O1'] + ([] if self.pie else ['-fno-pie']), os.path.join(d, 'STUBS.c'), os.path.join(d, 'STUBS.o'), log)
        ok &= self.cc([self.m], os.path.join(d, 'STUBDATA.s'), os.path.join(d, 'STUBDATA.o'), log)
        if not ok: return None, notes + log
        exe = os.path.join(d, 'test')
        lk = ['gcc', self.m] + (['-pie'] if self.pie else ['-no-pie']) + ofiles + [os.path.join(d, 'STUBS.o'), os.path.join(d, 'STUBDATA.o'), sh] + hbo + [
              '-o', exe, '-lm', '-Wl,--allow-multiple-definition']
        p = subprocess.run(lk, capture_output=True, text=True, errors='replace')
        if p.returncode:
            und = sorted(set(re.findall(r"undefined reference to `([^']+)'", p.stderr)))
            return None, notes + ['link: ' + ('undefined: ' + ' '.join(und[:12]) if und else p.stderr.strip().splitlines()[-1][:300])]
        t.hoststubs = (len(code), len(data))
        return exe, notes

    def run(self, t, prog, exe):
        a = str(t.opt.get('args', '')).replace('_', ' ').split() if t.opt.get('args') not in (None, True) else []
        if t.data: a.append(os.path.join(self.cfg['GAMEDIR'], ''))
        try:
            p = subprocess.run([exe] + a, cwd=os.path.dirname(exe), capture_output=True, timeout=max(30, t.timeout), env=dict(os.environ, PORT_SHIM_LOG='1'))
            out, err, rc = p.stdout.decode('latin-1'), p.stderr.decode('latin-1'), p.returncode
        except subprocess.TimeoutExpired as e:
            out, err, rc = (e.stdout or b'').decode('latin-1'), 'timeout', 'timeout'
        open(os.path.join(os.path.dirname(exe), 'RESULT.TXT'), 'w').write(out)
        return out, err, rc

def load_list():
    out = []
    for l in open(HOSTLIST):
        w = l.split('#')[0].split()
        if w: out.append((w[0], ['CODE.' + p for p in (w[1] if len(w) > 1 else '1,2').split(',')]))
    return out

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('-')]; flags = [a for a in sys.argv[1:] if a.startswith('-')]
    h = Host('--m64' in flags, '--pie' in flags, '-v' in flags, '--long32' in flags, '--gaps' in flags)
    for p in ('CODE.1', 'CODE.2'):
        if not os.path.exists(os.path.join(T.bdir(p), 'link', 'OBJECTS.TXT')): raise SystemExit('%s missing: run make IMPL=c first' % os.path.relpath(T.bdir(p), ROOT))
    T.reference.require()
    tests = {t.name: t for t in T.manifest()}
    if args: todo = [(n, tests[n].progs) for n in args]
    elif '--all' in flags: todo = [(t.name, t.progs) for t in tests.values() if not t.program and not t.slow]
    else: todo = load_list()
    t0 = time.time(); counts = {}; lines = []; bad = 0
    for name, progs in todo:
        t = tests[name]
        for prog in [p for p in progs if p in t.progs]:
            exp = T.expected_path(t, prog); notes = []
            if t.data and not h.cfg['GAMEDIR']: st, notes = 'SKIP', ['data test: GAMEDIR not set']
            elif not os.path.exists(exp): st, notes = 'SKIP', ['no expected file %s' % os.path.relpath(exp, ROOT)]
            else:
                exe, notes = h.build(t, prog)
                if exe is None: st = 'SKIP' if notes and notes[-1].startswith('asm fixture') else 'BUILD-FAIL'
                else:
                    out, err, rc = h.run(t, prog, exe)
                    a, b = T.body(open(exp).read()), T.body(out)
                    if t.verdict: a, b = a[-1:], b[-1:]
                    shim = [l for l in err.splitlines() if l.startswith('dosshim:')]
                    if a == b and b[-1:] == ['PASSED']: st = 'ok'
                    elif not T.finished(out): st = 'FAIL'; notes.append('no PASSED / FAILED line (exit %s)%s' % (rc, '; ' + err.strip().splitlines()[-1][:200] if err.strip() else ''))
                    else:
                        st = 'DIFF'; diff = [k for k in range(max(len(a), len(b))) if (a[k] if k < len(a) else None) != (b[k] if k < len(b) else None)]
                        notes.append('%d of %d lines differ, first at line %d' % (len(diff), len(a), diff[0] + 1))
                        if h.verbose:
                            for k in diff[:6]: notes.append('  expected: %s\n      got: %s' % (a[k] if k < len(a) else '(none)', b[k] if k < len(b) else '(none)'))
                    notes += shim
            counts[st] = counts.get(st, 0) + 1
            if st != 'ok': bad += 1
            line = '%-10s %-8s %s%s' % (st, name, prog, ('  ' + '; '.join(notes if h.verbose or st != 'ok' else [])) if notes and (h.verbose or st != 'ok') else '')
            print(line); lines.append(line); sys.stdout.flush()
    summ = 'host tests (%s, gcc %s%s%s%s) in %.0f s: %s' % (h.arch, h.m, ' pie' if h.pie else '', ' long32' if h.long32 else '', ' gaps' if h.gaps else '', time.time() - t0, ', '.join('%d %s' % (v, k) for k, v in sorted(counts.items())))
    print('\n' + summ)
    os.makedirs(h.root, exist_ok=True); open(os.path.join(h.root, 'summary.txt'), 'w').write('\n'.join(lines + ['', summ]) + '\n')
    return 1 if bad else 0

if __name__ == '__main__': sys.exit(main())
