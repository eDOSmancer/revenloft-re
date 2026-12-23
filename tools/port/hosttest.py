#!/usr/bin/env python3
"""Host build of the unit tests (docs/REFACTOR.md 6.6, phase 5, first rung; report docs/refactor/port-probe.md).

usage: tools/port/hosttest.py [-j N] [--m64] [--pie] [--gaps] [--linear] [--all | --suite | --build] [--cc=gcc|clang] [-v] [TEST ...]
  (default)  every test of tests/host.txt: NAME PROGS per line (PROGS 1, 2 or 1,2; a subset of the manifest's)
             (`make host-test`)
  TEST ...   only these (names of tests/manifest.txt; all their programs; an integration run - SOURCE `program` - is
             built and run as tools/port/hostprog.py says)
  --all      every unit test of tests/manifest.txt that is not `slow` (the probe: which build, which run, which match)
  --suite    (`make test HOST=1`, lane 5.C) every test of the manifest that is not `slow`, unit tests and integration
             runs, against the same expected files; tests/host-skip.txt (host_skips): a listed test with its listed
             verdict is SKIP-HOST, with another verdict or passing a failure; summary line `tests (modular HOST ...)`
  --build    (`make HOST=1`) both whole programs with the fake backend (build_programs)
  --cc=clang the host compiler (default gcc; work directories build/port/host/<arch>-clang)
  --fix=SPEC (phase 6, `make HOST=1 FIX=...`, `make test HOST=1 FIX=...`; tools/fixes.py) the switches of SPEC on in the
             copy of include/fixes.h every program is compiled with; --suite runs the tests of tests/fixes.txt the set
             selects too (expected files tests/expected-fix/) and holds the tests of tests/fix-expect.txt to their
             verdicts (FIX-DIFF); work directories build/port/host/<arch>[-clang][-linear]-fix
  --linear   (lane 5.O, `make test HOST=1 VIDEO=linear`) the video of the SDL direct build: the VGA model with its
             linear storage (src/platform/host/vga.c PF_VGA_LINEAR, one byte per pixel) and the game's objects compiled
             with PF_VIDEO_LINEAR (the linear implementations of drawing routines, docs/refactor/native-inventory.md
             section 9); the same expected files, the same tests/host-skip.txt (work directories <arch>[-clang]-linear)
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
import build, fragments, names, fixes, dosfacts
FIX = []            # --fix=SPEC (phase 6, tools/fixes.py): the switches every Host of this process turns on (sdlprog.py, sdltest.py set it too)
# lane 6.F: --harden (sdlprog.py, sdltest.py; `make SDL=1 ... HARDEN=1`, `make ci-test ... HARDEN=1`): every C / C++ compile
# of the process with a distribution's hardening flags, appended last (-O2 overrides the build's -O1), its outputs in
# directories of their own (Host.root -hardened).  The first CI run found what no local gate saw: Ubuntu's gcc fortifies
# by default (tests/sdl/t_locate.c, 0f058cd1)
HARDEN = []
# lane 6.I: ROOT_TAG, appended to every Host's work directory of the process (sdltest.py: one per SDL build tested, sdlprog.py
# --sanitize): builds and tests of different configurations that `make gates` runs side by side never share a directory
# (the copied headers of INC, dosshim.o, the fake runs' build and run directories)
ROOT_TAG = []
HARDEN_C = ['-O2', '-U_FORTIFY_SOURCE', '-D_FORTIFY_SOURCE=3', '-fstack-protector-strong']
HARDEN_CXX = HARDEN_C + ['-D_GLIBCXX_ASSERTIONS']
def harden(cmd):
    """cmd (a compiler command) with the hardening flags when HARDEN is on and it compiles (-c / -S): C++ by the driver's
    name (g++, clang++) or a .cpp source"""
    if not HARDEN or not ('-c' in cmd or '-S' in cmd): return cmd
    cxx = os.path.basename(cmd[0]).endswith('++') or any(str(x).endswith('.cpp') for x in cmd)
    return list(cmd) + (HARDEN_CXX if cxx else HARDEN_C)

T.CONFIG = 'modular'; T.IMPL = 'c'
sys.modules.setdefault('testrun', T)
if __name__ == '__main__': sys.modules.setdefault('hosttest', sys.modules['__main__'])   # lane 6.I: one module (FIX, ROOT_TAG) for sdlprog.py / hostprog.py too
PORT = os.path.join(ROOT, 'tools', 'port')
HOSTLIST = os.path.join(ROOT, 'tests', 'host.txt')
HOST_BACKEND = ['src/platform/host/vga.c', 'src/platform/host/dosfs.c']     # linked into every host test program (genuine backend services)

def objects(prog):
    """{object: (kind, source file, options)} of the IMPL=c build (OBJECTS.TXT and link/modular/<PROG>/order.txt)"""
    opts = {o: (k, w, a) for k, o, w, a in build.modular_order(prog)}
    return {o: (k, src[0] if src else None, opts.get(o, (k, None, ''))[2]) for o, k, src in T._objects_txt(prog)}

def game_text(prog, path):
    tr = names.translator(T.PDIR[prog])
    return tr(path, fragments.modular_text(T.PDIR[prog], path))

def omf_data_extent(path, label):
    """(offset of the public label in its segment, that segment's length) in an OMF object, or None (lane 5.I: the end of
    an assembler object's data, its private bytes behind the last public label included)"""
    sys.path.insert(0, os.path.join(ROOT, 'tools')); import alignpin, struct
    b = open(path, 'rb').read(); ln = ['']; segs = [None]; easy = False
    for t, d in alignpin.records(b):
        if t == 0x88 and len(d) >= 2 and d[1] == 0xAA: easy = True
        if t == 0x96:
            p = 0
            while p < len(d): ln.append(d[p + 1:p + 1 + d[p]].decode('latin1')); p += 1 + d[p]
        elif t in (0x98, 0x99):
            big = t == 0x99 or easy; a = d[0] >> 5; p = 1 + (3 if a == 0 else 0)
            segs.append(struct.unpack_from('<I' if big else '<H', d, p)[0])
        elif t in (0x90, 0x91, 0xb6, 0xb7):
            big = t in (0x91, 0xb7) or easy; gi, p = alignpin.idx(d, 0); si, p = alignpin.idx(d, p)
            if si == 0: p += 2
            while p < len(d):
                n = d[p + 1:p + 1 + d[p]].decode('latin1'); p += 1 + d[p]
                off = struct.unpack_from('<I' if big else '<H', d, p)[0]; p += 4 if big else 2
                _, p = alignpin.idx(d, p)
                if n == label and si < len(segs): return off, segs[si]
    return None

def omf_data_bytes(obj, length):
    """the initial bytes of the object's _DATA segment of that length (zero where no record writes; lane 6.U: a function of its
    own, tools/port/dosfacts.py records and replays it)"""
    import alignpin
    img = bytearray(length)
    for sg in alignpin.segments(obj):
        if sg[1] == length and sg[0].upper() == '_DATA':
            for off_, by, n_ in sg[3]:
                if by: img[off_:off_ + len(by)] = by
    return bytes(img)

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
    def fixdir(self, prog):
        """lane 6.D: the DOS build of this FIX set (build/modular-fix/CODEn, its FIX.TXT this set), or None: the imports,
        publics and map entries of the switched sources (functions only a switch defines) come from it"""
        if not self.fix: return None
        fd = os.path.join(ROOT, 'build', 'modular' + fixes.suffix(self.fix), T.PDIR[prog]); ft = os.path.join(os.path.dirname(fd), 'FIX.TXT')
        ok = os.path.exists(os.path.join(fd, 'link', 'CODE.MAP')) and os.path.exists(ft) and open(ft).read().strip() == fixes.tag(self.fix)
        return fd if ok else None
    def objpath(self, prog, o):
        """the DOS object whose names (publics, imports) stand for the host object o: the FIX build's when there is one
        (its switched sources import what the default objects do not), else the configuration's"""
        fd = self.fixdir(prog); p = os.path.join(fd, 'cc', o.upper() + '.OBJ') if fd else None
        if p and dosfacts.exists(p) and o.lower() in self.c_objects(prog): return p     # C objects only (assembler ones: their C references)
        return os.path.join(T.bdir(prog), 'cc', o.upper() + '.OBJ')
    def c_objects(self, prog):
        if prog not in self._cobjs:
            self._cobjs[prog] = {l.split()[1].lower() for l in open(os.path.join(ROOT, 'link', 'modular', T.PDIR[prog], 'order.txt'))
                                 if len(l.split()) > 2 and l.split()[0] == 'c'}
        return self._cobjs[prog]
    def __init__(self, m64=False, pie=False, verbose=False, long32=False, gaps=False, cc='gcc', linear=False, fix=None):
        self.long32 = long32; self.gaps = gaps; self.compiler = cc; self.linear = linear
        self._cobjs = {}
        self.fix = list(FIX if fix is None else fix)        # phase 6: the switches on (the copy of include/fixes.h in INC)
        self.arch = 'x86_64' if m64 else 'i386'; self.m = '-m64' if m64 else '-m32'; self.pie = pie; self.verbose = verbose
        self.m64 = m64
        self.root = os.path.join(ROOT, 'build', 'port', 'host', self.arch + ('' if cc == 'gcc' else '-' + cc) + ('-linear' if linear else '') + fixes.suffix(self.fix) + ('-hardened' if HARDEN else '') + ''.join(ROOT_TAG)); self.cfg = T.config(); self.inc = {}
    def cdrive(self):
        """an empty directory: drive C: of the DOS file model (src/platform/host/dosfs.c), as the DOS runs have one"""
        d = os.path.join(self.root, 'drive-c'); os.makedirs(d, exist_ok=True); return d
    def dosshim(self, log):
        """tools/port/host/dosshim.c compiled once (None on an error)"""
        os.makedirs(self.root, exist_ok=True)       # lane 6.F: a configuration whose directory nothing made yet (-hardened)
        sh = os.path.join(self.root, 'dosshim%s.o' % ('-pie' if self.pie else ''))
        if not os.path.exists(sh) or os.path.getmtime(sh) < os.path.getmtime(os.path.join(PORT, 'host', 'dosshim.c')):
            if not self.cc([self.m, '-std=gnu99', '-O1', '-w', '-I', os.path.join(PORT, 'include')] + ([] if self.pie else ['-fno-pie']),
                           os.path.join(PORT, 'host', 'dosshim.c'), sh, log): return None
        return sh
    def backend_objects(self, log):
        """the host backend (HOST_BACKEND, src/platform/host) compiled once (None on an error)"""
        out = []
        for hb in HOST_BACKEND:
            ho = os.path.join(self.root, 'hb_%s%s.o' % (os.path.splitext(os.path.basename(hb))[0], '-pie' if self.pie else ''))
            if not os.path.exists(ho) or os.path.getmtime(ho) < os.path.getmtime(os.path.join(ROOT, hb)):
                lin = ['-DPF_VGA_LINEAR'] if self.linear and hb == 'src/platform/host/vga.c' else []     # lane 5.O
                # lane 6.I: at 64 bits the VGA model with the game's 32-bit long (its functions take the game's unsigned long:
                # docs/refactor/bits64-inventory.md section 4, item 1)
                if self.m64 and hb == 'src/platform/host/vga.c': lin += ['-include', os.path.join(PORT, 'compat.h'), '-I', os.path.join(PORT, 'include'), '-DPORT_LONG32']
                if not self.cc([self.m, '-std=gnu99', '-O1', '-w', '-fno-strict-aliasing'] + lin + ([] if self.pie else ['-fno-pie']), os.path.join(ROOT, hb), ho, log): return None
            out.append(ho)
        return out
    def asm_blocks(self, prog, asm, pubs, have):
        """the data of the assembler objects asm that are not built (their C references are): one block per object,
        every data label at its distance from the first as the object lays them out (the IMPL=c build's map: the labels
        inside a block such as g_vga_state are public there only), the bytes from the reference image (lane 5.C:
        before, each label was a stub of its own, placed by the reference's map where it had one, so that a label the
        reference does not name could land elsewhere - vga4 / vga5 read the clip variables from g_vga_state + 0x29).
        Returns ([(labels [(name, offset)], bytes)], {label})"""
        own = T.mapinfo(prog, os.path.join(T.bdir(prog), 'link', 'CODE.MAP')); refmap = T.mapinfo(prog, T.reference.map_path(prog))
        ablocks = []; asmlabels = set()
        for o in asm:
            labs = sorted((own[n][1], n) for n in pubs[o] - have if n in own and own[n][0] == 2)
            if not labs: continue
            lo = labs[0][0]; hi = max(own[n][1] + own[n][2] for _, n in labs)
            anchor = next(((off, n) for off, n in labs if n in refmap and refmap[n][0] == 2), None)
            b_ = T.image_bytes(prog, self.cfg, 2, refmap[anchor[1]][1] - (anchor[0] - lo), hi - lo) if anchor else bytes(hi - lo)
            ablocks.append(([(n, off - lo) for off, n in labs], b_)); asmlabels |= {n for _, n in labs}
        return ablocks, asmlabels
    @staticmethod
    def write_asm_blocks(f, ablocks, sections=False):
        """sections: each block in a section of its own, .data.<first label> (tools/port/hostprog.py lays the program's
        data out in the order of the DOS build's map)"""
        for labs, b_ in ablocks:
            f.write('.section .data.%s,"aw"\n' % labs[0][0] if sections else '.balign 16\n'); at = {}
            for n, off in labs: at.setdefault(off, []).append(n)
            for k in range(len(b_)):
                for n in at.get(k, []): f.write('.globl %s\n%s:\n' % (n, n))
                f.write('    .byte %d\n' % b_[k])
    def write_states(self, f, prog, states, init, sections=False):
        """step 3.10: the state objects (testrun.state_asm): one block each, a label per member, zero bytes or the
        reference image's for the members named in init= and, as state_asm does since lane 4.G1, for a member whose
        original object has a non-zero content in the image (lane 4.A1c: the tables that are state objects), in the
        order of the state map, each directly behind the one ahead of it (g_view ahead of g_game, B203)"""
        smap = T.state_map(prog); refmap = T.mapinfo(prog, T.reference.map_path(prog))
        for k, o in enumerate(states):
            f.write(('.section .data.%s,"aw"\n' % o if sections else '.balign 16\n' if k == 0 else '') + '.globl %s\n%s:\n' % (o, o))
            for off, z, m in sorted((off, z, m) for m, (oo, off, z) in smap.items() if oo == o):
                b = T.image_bytes(prog, self.cfg, *refmap[m][:2], z) if m in refmap else None
                if b is not None and not (any(b) or m in init or '*' in init): b = None
                f.write('.globl %s\n%s:\n' % (m, m) + (''.join('    .byte %s\n' % ','.join(str(x) for x in b[k:k + 16]) for k in range(0, len(b), 16)) if b else '    .zero %d\n' % z))
    def headers(self, prog):
        if prog in self.inc: return self.inc[prog]
        d = os.path.join(self.root, T.PDIR[prog], 'INC'); os.makedirs(d, exist_ok=True)
        T.copy_headers(prog, d)
        fixes.write_header(d, self.fix)                     # phase 6: FIX= (no-op without)
        shutil.copy(os.path.join(T.TESTS, 't.h'), os.path.join(d, 't.h'))
        for f in os.listdir(os.path.join(T.TESTS, 'include')): shutil.copy(os.path.join(T.TESTS, 'include', f), os.path.join(d, f))
        if os.path.exists(os.path.join(d, 'STATE.H')):         # step 3.10: tests/state.h (copy_headers writes it as DOS sees it)
            os.replace(os.path.join(d, 'STATE.H'), os.path.join(d, 'state.h'))
        self.inc[prog] = d; return d
    def cflags(self, prog, game, signed=False):
        f = [self.m, '-std=gnu89', '-fpermissive', '-w', '-O1', '-g', '-fwrapv', '-fno-strict-aliasing', '-fno-common',
             '-fno-delete-null-pointer-checks', '-fno-builtin-malloc', '-fpack-struct=1', '-fsigned-char' if signed else '-funsigned-char',
             '-include', os.path.join(PORT, 'compat.h'), '-I', os.path.join(PORT, 'include'), '-I', self.headers(prog)]
        if not self.pie: f += ['-fno-pie']
        # lane 5.E: a test may define a function of a game object it links (its fake wins, the first definition in link
        # order, as under WLINK): calls inside the object must go through the symbol - clang inlines at -O1 what gcc calls
        if game and self.compiler == 'clang': f += ['-fno-inline']
        # the game's objects of a module in the order and at the distances the original compilers lay them out (a
        # module's data in definition order, zero-initialised ones not moved to .bss, no extra alignment of arrays):
        # the original's overruns of one object land on the next one as in the program (g_text_buf, B120 / B261 / B550)
        if game: f += ['-include', 'records.h', '-fno-toplevel-reorder', '-fno-zero-initialized-in-bss', '-malign-data=abi', '-fdata-sections']
        else: f += (['-DPORT_LONG32'] if self.long32 else []) + ['-DTEST_CODE%s' % prog[-1], '-DTEST_MODULAR', '-DTEST_IMPL_C', '-Drand=rng_next', '-Dsrand=rng_seed']
        # lane 6.I: at 64 bits the game's 32-bit data model (tools/port/sdlprog.py B64_GAME: `long` 32 bits, stored pointers
        # 4-byte slots, include/p32.h) for the game's objects and the test-side files alike (they share the records)
        if self.m64: f += ['-DPORT_LONG32', '-DPF_P32_SLOTS']
        if game and self.linear: f += ['-DPF_VIDEO_LINEAR']      # lane 5.O: the linear implementations of drawing routines
        if game and getattr(self, 'native', False): f += ['-DPF_VIDEO_NATIVE', '-DPF_MOUSE_PIXELS']   # lane 5.T: the SDL direct build (tools/port/sdlprog.py): no VGA; 5.X: the mouse's column range in pixels (include/pf_input.h)
        return f
    def cc(self, flags, src, obj, log):
        if self.compiler == 'clang':                  # what clang does not take: -fpermissive (C), gcc's data alignment option
            flags = [f for f in flags if f not in ('-fpermissive', '-malign-data=abi', '-fno-toplevel-reorder')] + ['-Wno-everything', '-fno-builtin']
        p = subprocess.run(harden([self.compiler] + flags + ['-c', src, '-o', obj]), capture_output=True, text=True, errors='replace')
        if p.returncode:
            log.append('%s: %s' % (os.path.basename(src), next((l for l in p.stderr.splitlines() if 'error' in l), p.stderr.strip()[:300])))
            return False
        return True

    def twin64(self, prog, src, o, signed, log, extra=()):
        """lane 6.I: a game unit of a 64-bit test program as the 64-bit SDL program has it (tools/port/sdlprog.py bits64_twin):
        its initialised pointer slots from its 32-bit compile, every data object of the original the size it has there (a
        stored pointer not converted: a build failure, as `make SDL=1 BITS=64` fails)"""
        import sdlprog, io, contextlib
        with contextlib.redirect_stdout(io.StringIO()):       # its line per unit with slots: the SDL build's report, not the suite's
            ok = sdlprog.bits64_twin(self, prog, src, o, signed, list(extra), log)
        bad = sdlprog.STORAGE64.get(prog, [])
        if bad: log.append('64-bit storage not converted (include/p32.h): %s' % '; '.join(bad)); sdlprog.STORAGE64.clear(); return False
        return ok
    def native64(self, prog):
        """the refactor's own objects that hold native pointers in this 64-bit link (twin64; placed behind the ordered data)"""
        if not self.m64: return ()
        import sdlprog; return sdlprog.bits64_native(prog, None)
    def low64(self, log):
        """lane 6.I: tools/port/host/low64.c compiled once (the 64-bit programs' memory below 2 GB), or None"""
        lo = os.path.join(self.root, 'low64.o')
        if not os.path.exists(lo) or os.path.getmtime(lo) < os.path.getmtime(os.path.join(PORT, 'host', 'low64.c')):
            if not self.cc([self.m, '-std=gnu99', '-O1', '-w', '-fno-pie'], os.path.join(PORT, 'host', 'low64.c'), lo, log): return None
        return lo
    def link64(self, log):
        """the link options of a 64-bit test program: low64.o and main wrapped, or [] at 32 bits; None on an error"""
        if not self.m64: return []
        lo = self.low64(log)
        return None if lo is None else [lo, '-Wl,--wrap=main']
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
        modobjs = []; asm = []; fixpub = set(); fixtxt = []   # fixpub: the names an assembler fixture declares public (any branch)
        seq = []                                     # the game objects and fixtures in link order (data layout)
        for item in t.link + t.newlink:
            base = os.path.splitext(os.path.basename(item))[0]
            if item.startswith('src/') or not item.endswith(('.c', '.asm')):
                for o, m in T.link_objects(item, prog):
                    if o not in [x for x, _ in modobjs]: modobjs.append((o, m)); seq.append(('obj', o))
            elif item.endswith('.asm'):                # an assembler fixture of tests/fix: GNU assembler (wasm2gas.py)
                import wasm2gas
                txt = T.original_names(item, open(os.path.join(T.TESTS, item), errors='replace').read(), prog, t.twin)
                if tr: txt = tr(txt)
                try: gas = wasm2gas.convert(txt, ['TEST_CODE%s' % prog[-1], 'TEST_MODULAR'], base)
                except ValueError as e: return None, ['asm fixture %s: %s (no host build)' % (item, e)]
                open(os.path.join(d, 'fx_%s.s' % base), 'w').write(gas); seq.append(('fix', 'fx_%s' % base))
                fixpub |= set(re.findall(r'^\s*public\s+(\w+)', txt, re.M | re.I))   # as testrun.prepare's asmpub (lane 5.E)
                fixtxt.append(txt)
            else:
                srcs.append(copy(item, 'tc_' + base + '.c')); units.append(('tc_' + base + '.c', False, False))
                if item in t.link: ref_srcs.append(srcs[-1])
        # phase 3 objects that define what the linked game objects import (testrun.prepare does the same)
        p3 = [(o, T.names(self.objpath(prog, o))[0]) for o, f in T.phase3_objects(prog)]
        p3 = [(o, pub) for o, pub in p3 if not pub & set(T.state_objects(prog))]   # the state objects: generated (below)
        p3 = T.span_skip_objects(t, prog, p3)        # lane 4.G3: a data-only definitions object inside a span: stubs there
        own = set().union(*(T.defined_in_source(x) for x in srcs))
        while True:
            pub_, ext_ = set(), set()
            for o, m in modobjs:
                a, b = T.names(self.objpath(prog, o)); pub_ |= a; ext_ |= set(b)
            add = [o for o, pub in p3 if o not in [x for x, _ in modobjs] and pub & (ext_ - pub_ - own)]
            if not add: break
            modobjs += [(o, None) for o in add]; seq += [('obj', o) for o in add]
        uses_rng = any(re.search(r'\b(s?rand|rng_next|rng_seed|rng_draw_next|rng_draw_seed)\b', x) for x in srcs) or any(
            n.strip('_') in ('rng_next', 'rng_seed', 'rng_draw_next', 'rng_draw_seed') for o, m in modobjs for n in T.names(self.objpath(prog, o))[1])
        if uses_rng:
            for o, m in T.rng_objects(prog):
                if o not in [x for x, _ in modobjs]: modobjs.append((o, m)); seq.append(('obj', o))
        asmdata = set(); pubs = {}
        for o, m in modobjs:
            kind, src, opt = objs[o]
            pubs[o] = T.names(self.objpath(prog, o))[0]
            if kind == 'asm': asm.append(o); asmdata |= pubs[o]; continue
            import hostprog
            if o in hostprog.HOST_REPLACED:            # the DOS backend's mouse callback stub: the host backend's callback
                src = hostprog.HOST_REPLACED[o]; notes.append('%s: %s' % (o, src))
            fn = 'g_%s.c' % o
            open(os.path.join(d, fn), 'w', encoding='latin-1').write(game_text(prog, src))
            units.append((fn, True, ' -j' in ' ' + opt))
        if asm: notes.append('assembler objects not built: %s' % ' '.join(asm))
        # compile
        ok = True; ofiles = []
        if self.m64: import sdlprog; sdlprog.STORAGE64.clear(); sdlprog.NATIVE64.clear()
        for fn, game, signed in units:
            o = os.path.join(d, fn[:-2] + '.o'); ofiles.append(o)
            ok &= self.cc(self.cflags(prog, game, signed), os.path.join(d, fn), o, log)
            if ok and game and self.m64: ok &= self.twin64(prog, os.path.join(d, fn), o, signed, log)
        for kind_, x in seq:                          # the fixtures
            if kind_ == 'fix':
                o = os.path.join(d, x + '.o'); ofiles.append(o); ok &= self.cc([self.m], os.path.join(d, x + '.s'), o, log)
        sh = self.dosshim(log); hbo = self.backend_objects(log); ok &= sh is not None and hbo is not None
        if not ok: return None, notes + log
        # stubs (testrun.prepare)
        have, want = set(), []
        for o in ofiles + [sh] + hbo:
            a, b = nm(o); have |= a; want += sorted(b)
        # the stub numbers in the order testrun.py gives them (the imports of the linked objects in link order: the
        # stub report prints in that order), then what only the host objects import
        dos = [n for o, m in modobjs for n in T.names(self.objpath(prog, o))[1]]
        want = dos + [n for n in want if n not in set(dos)]
        mi = T.mapinfo(prog); refmap = T.mapinfo(prog, T.reference.map_path(prog)); init = set(str(t.opt.get('init', '')).split(','))
        fd = self.fixdir(prog)                          # lane 6.D: what only a switched source defines is in the DOS FIX build's map
        if fd: mi = dict(T.mapinfo(prog, os.path.join(fd, 'link', 'CODE.MAP')), **mi)
        # phase 6 (lane 6.C): a fix may call a game function the default objects do not (the names above are the default DOS
        # build's): the DOS FIX build's map names it, and it gets a generated stub as the DOS runner gives it (lane 6.U: the
        # FIX build of this set only, fixdir - before, build/modular-fix's map whatever set it held)
        mfix = T.mapinfo(prog, os.path.join(fd, 'link', 'CODE.MAP')) if fd else {}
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
        ablocks, asmlabels = self.asm_blocks(prog, asm, pubs, have)
        # lane 6.G: what a switch of the set adds to the native builds only (tools/fixes.py NATIVE_ONLY; no DOS map names
        # it): a function stub, a zeroed data stub of the size given there
        natc = {n for x in (self.fix or ()) for n in fixes.NATIVE_ONLY.get(x, {}).get('code', ())}
        natd = {n: (max(z_, 8) if self.m64 else z_) for x in (self.fix or ()) for n, z_ in fixes.NATIVE_ONLY.get(x, {}).get('data', {}).items()}   # lane 6.I: a native pointer's 8 bytes at 64 bits
        if 'stubs' in t.opt or asmdata:
            for n in dict.fromkeys(want):
                if n in have or n in lib or n in asmlabels or n.startswith(('t_stub', 't_regions')): continue
                if n not in mi and n not in mfix and 'FUN_' not in n and n not in asmdata and n not in natc and n not in natd: continue   # the host C library's
                if 'stubs' not in t.opt and n not in asmdata: continue
                s, off, z = mi.get(n, mfix.get(n, (1, 0, 4) if n in natc else (2, 0, natd[n]) if n in natd else (1 if 'FUN_' in n else 2, 0, 4)))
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
                else: rs = T.ref_stubs(t, prog, self.cfg, libs, fixpub, ref_srcs)
                rs = sorted(rs, key=lambda n: mi.get(n, (2, 1 << 30, 0))[1]); late = []
                for n in rs:                          # a stub of the reference that nothing defines here: a stub here as well
                    if n not in known and n not in lib:
                        s_, o_, z_ = mi.get(n, (2, 0, 4))
                        if s_ != 1: late.append((n, z_, T.image_bytes(prog, self.cfg, s_, o_, z_) if (n in init or '*' in init) and n in refmap else None))
                data += late
                add_fills()
                # as testrun.prepare (lane 5.E): a stub of the reference that a fixture's `public a, b, c` line names after
                # its first name was a duplicate there, its bytes in the stub region stay zero: the view reads zeros for it
                testdef = {x.strip() for l in ''.join(fixtxt).splitlines() for x in (re.match(r'\s*public\s+(.*)', l, re.I).group(1).split(',') if re.match(r'\s*public\s+', l, re.I) else [])}
                segs = [(None if n in testdef else n, mi.get(n, (2, 0, 4))[2]) for n in rs if mi.get(n, (2, 0, 4))[0] != 1 and n not in lib]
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
            self.write_states(f, prog, states, init)
            # lane 5.I: an assembler object that a fixture follows in the link line (tests/fix: a label behind the module's
            # data) has its block in a section of its own, which the layout puts directly ahead of the fixture's data
            # (a C reference, IMPL=c, follows its assembler object in the link line and has no data of its own: skipped)
            fixasm, last = set(), None
            for k_, x in seq:
                if k_ == 'fix' and last in asm: fixasm.add(last)
                if k_ == 'fix' or objs[x][0] != 'cref': last = x
            for o in fixasm:                           # the block ends where the object's data ends (its private bytes too)
                for k_, (labs, b_) in enumerate(ablocks):
                    if not any(n in pubs[o] for n, _ in labs): continue
                    obj = os.path.join(T.bdir(prog), 'cc', o.upper() + '.OBJ'); ext = omf_data_extent(obj, labs[0][0])
                    if not ext: continue
                    z = ext[1] - ext[0]; rm = T.mapinfo(prog, T.reference.map_path(prog))
                    if labs[0][0] in rm: b_ = T.image_bytes(prog, self.cfg, 2, rm[labs[0][0]][1], z)
                    else:                              # a label the reference's map does not name: the object's own bytes
                        b_ = omf_data_bytes(obj, ext[1])[ext[0]:]
                    ablocks[k_] = ([(n, off) for n, off in labs if off < z], b_)
            self.write_asm_blocks(f, [b for b in ablocks if not any(n in pubs[o] for o in fixasm for n, _ in b[0])])
            for o in fixasm:
                for b in ablocks:
                    if any(n in pubs[o] for n, _ in b[0]): self.write_asm_blocks(f, [b], sections=True)
            f.write('.section .note.GNU-stack,"",@progbits\n')
        open(os.path.join(d, 'STUBS.TXT'), 'w').write(''.join('%d %s\n' % (k, n) for k, n in enumerate(code)))
        # (lane 6.I: packed as the test-side files are - tests/t.c reads its view and region tables with -fpack-struct=1; at
        # 64 bits a {pointer, unsigned} record is 12 bytes there, 16 unpacked)
        ok &= self.cc([self.m, '-w', '-O1', '-fpack-struct=1'] + ([] if self.pie else ['-fno-pie']), os.path.join(d, 'STUBS.c'), os.path.join(d, 'STUBS.o'), log)
        ok &= self.cc([self.m], os.path.join(d, 'STUBDATA.s'), os.path.join(d, 'STUBDATA.o'), log)
        if not ok: return None, notes + log
        exe = os.path.join(d, 'test')
        import hostprog                                # the game objects' data in the order of the DOS build's map
        objo = {o: os.path.join(d, 'g_%s.o' % o) for o, m in modobjs}
        fixtures, prev = [], None
        blk = {o: next((b[0][0][0] for b in ablocks if any(n in pubs[o] for n, _ in b[0])), None) for o in asm}
        for k_, x in seq:
            if k_ == 'fix': fixtures.append((os.path.join(d, x + '.o'), prev))
            elif objs[x][0] == 'cref': continue
            elif x in asm: prev = ('section', os.path.join(d, 'STUBDATA.o'), '.data.%s' % blk[x]) if blk[x] else prev   # lane 5.I
            elif os.path.exists(objo[x]): prev = objo[x]
        layout = hostprog.data_layout(prog, d, [o for o, u in zip(ofiles, units) if u[1]], fixtures=fixtures, distances=False, native=self.native64(prog))
        l64 = self.link64(log)
        if l64 is None: return None, notes + log
        # lane 5.E: the program below 16 MB, as DOS/4GW loads it (text1: the high byte of a pointer is read as a glyph width)
        lk = ['gcc', self.m] + (['-pie'] if self.pie else ['-no-pie', '-Wl,-Ttext-segment=0x400000']) + ofiles + [os.path.join(d, 'STUBS.o'), os.path.join(d, 'STUBDATA.o'), sh] + hbo + [
              '-o', exe, '-lm', '-Wl,--allow-multiple-definition', '-Wl,-T,' + layout] + l64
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
            p = subprocess.run([exe] + a, cwd=os.path.dirname(exe), capture_output=True, timeout=max(30, t.timeout), env=dict(os.environ, PORT_SHIM_LOG='1', PORT_DRIVE_D=os.path.dirname(os.path.dirname(exe)), PORT_DRIVE_C=self.cdrive()))   # D:\\NAME, as the DOS runs
            out, err, rc = p.stdout.decode('utf-8', 'replace'), p.stderr.decode('latin-1'), p.returncode   # as testrun.py reads RESULT.TXT
        except subprocess.TimeoutExpired as e:
            out, err, rc = (e.stdout or b'').decode('utf-8', 'replace'), 'timeout', 'timeout'
        open(os.path.join(os.path.dirname(exe), 'RESULT.TXT'), 'w').write(out)
        return out, err, rc

SKIPLIST = os.path.join(ROOT, 'tests', 'host-skip.txt')
VERDICTS = ('DIFF', 'FAIL', 'BUILD-FAIL', 'SKIP')
def host_skips(compiler='gcc', bits=32):
    """{(name, prog): (verdict, reason)} of tests/host-skip.txt: the tests that cannot pass in the host configuration
    with the expected files of the original compilers' build (docs/REFACTOR.md 6.6 "Status: 5.C"; the mechanism of
    tests/ow2-skip.txt, stricter: the line names the verdict).  Under --suite a listed test with that verdict is
    SKIP-HOST, with another verdict a failure, a pass a failure (the line is stale).  VERDICT may name the host
    compiler the line is for (gcc:DIFF, clang:DIFF); without one it holds for both"""
    out = {}
    if os.path.exists(SKIPLIST):
        for l in open(SKIPLIST):
            if not l.strip() or l.lstrip().startswith('#') or l[0] in ' \t': continue
            w = l.split(None, 3); q = w[2].split(':') if len(w) > 2 else ['']; v = q[-1]; q = q[:-1]
            cc = [x for x in q if x in ('gcc', 'clang')]; wd = [x for x in q if x in ('32', '64')]   # lane 6.I: 64: / 32: the width
            if len(w) < 4 or w[1] not in ('1', '2') or v not in VERDICTS or len(cc) > 1 or len(wd) > 1 or len(cc) + len(wd) != len(q):
                raise SystemExit('tests/host-skip.txt: NAME 1|2 [gcc:|clang:][32:|64:]VERDICT REASON expected: %s' % l.strip())
            reason = w[3].strip()
            # continuation lines (indented) belong to the reason
            if cc in ([], [compiler]) and wd in ([], [str(bits)]): out[w[0], 'CODE.' + w[1]] = (v, reason)
    return out

def build_programs(h):
    """`make HOST=1`: both whole programs natively with the fake backend, as the integration runs build them (the fakes
    of the first integration test of each program); prints a line per program, returns the number of failures"""
    import hostprog
    bad = 0
    for prog in ('CODE.1', 'CODE.2'):
        t = next(t for t in T.manifest() if t.program and prog in t.progs and t.opt.get('backend') == 'fake')
        t0 = time.time(); d, notes = hostprog.build(h, t, prog)
        if d is None: bad += 1; print('host program %s: BUILD-FAIL  %s' % (prog, '; '.join(notes[-3:])))
        else:
            exe = os.path.join(d, 'relink')
            print('host program %s: %d bytes  %s  (%s, %s, %.0f s)' % (prog, os.path.getsize(exe), notes[-1], h.compiler, t.name, time.time() - t0))
    return bad

def load_list():
    out = []
    for l in open(HOSTLIST):
        w = l.split('#')[0].split()
        if w: out.append((w[0], ['CODE.' + p for p in (w[1] if len(w) > 1 else '1,2').split(',')]))
    return out

_ONE = []                                       # lane 6.I: the suite's per-test function, for the forked workers
def _one_unit(u):
    r = _ONE[0](*u)
    dosfacts.flush()                            # lane 6.U: a worker's records (record runs; a no-op otherwise)
    return r

def warm(h):
    """lane 6.I: what every test of a -j run shares, made once ahead of the workers (they would write it at once)"""
    log = []
    for prog in ('CODE.1', 'CODE.2'):
        h.headers(prog)
        T.libpublics(prog, h.cfg, ['3CSDL.B', '3CSDL.A', 'CLIB3S.LIB'] if prog == 'CODE.1' else ['CLIB3S.LIB'])
    h.dosshim(log); h.backend_objects(log); h.cdrive()
    if h.m64:
        h.low64(log)
        import sdlprog                                # the 32-bit twins' host (sdlprog.bits64_twin) and its headers
        k = (h.compiler, h.linear)
        if k not in sdlprog._H32: sdlprog._H32[k] = Host(cc=h.compiler, linear=h.linear)
        for prog in ('CODE.1', 'CODE.2'): sdlprog._H32[k].headers(prog)
    import hostprog
    if h.cfg.get('GAMEISO'): hostprog.cd_root()
    for prog in ('CODE.1', 'CODE.2'):                 # the fakes' headers (hostprog.build copies them too, when they differ)
        for dp, dn, fn in os.walk(os.path.join(T.TESTS, 'fake')):
            for f in fn:
                if f.endswith('.h'): shutil.copy(os.path.join(dp, f), os.path.join(h.headers(prog), f))

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('-') and not (a.isdigit() and sys.argv[sys.argv.index(a) - 1] == '-j')]; flags = [a for a in sys.argv[1:] if a.startswith('-')]
    cc = next((f.split('=', 1)[1] for f in flags if f.startswith('--cc=')), 'gcc')
    jobs = int(sys.argv[sys.argv.index('-j') + 1]) if '-j' in sys.argv else 1     # lane 6.I
    FIX[:] = fixes.parse(next((f.split('=', 1)[1] for f in flags if f.startswith('--fix=')), ''))
    dosfacts.auto(flags)                        # lane 6.U: --standalone, the DOS build's facts from link/facts (or recorded)
    h = Host('--m64' in flags, '--pie' in flags, '-v' in flags, '--long32' in flags, '--gaps' in flags, cc, '--linear' in flags)
    if dosfacts.MODE != ['replay']:
        for p in ('CODE.1', 'CODE.2'):
            if not os.path.exists(os.path.join(T.bdir(p), 'link', 'OBJECTS.TXT')): raise SystemExit('%s missing: run make IMPL=c first' % os.path.relpath(T.bdir(p), ROOT))
    T.reference.require()
    if '--build' in flags:
        fixes.stamp(h.root, h.fix); return 1 if build_programs(h) else 0
    tests = {t.name: t for t in T.manifest() + (T.fix_manifest(h.fix) if h.fix else [])}; suite = '--suite' in flags; skips = host_skips(h.compiler, 64 if h.m64 else 32) if suite else {}
    fexp = fixes.expectations(h.fix, 'host') if suite else {}
    for n, p in fexp:
        if n not in tests: raise SystemExit('tests/fix-expect.txt: no test %s in the manifest' % n)
    for n, p in skips:
        if n not in tests: raise SystemExit('tests/host-skip.txt: no test %s in the manifest' % n)
    if suite and not h.cfg['GAMEDIR']: raise SystemExit('--suite: needs the game data (GAMEDIR), as make test')
    if args: todo = [(n, tests[n].progs) for n in args]
    elif suite: todo = [(t.name, t.progs) for t in tests.values() if not t.slow]
    elif '--all' in flags: todo = [(t.name, t.progs) for t in tests.values() if not t.program and not t.slow]
    else: todo = load_list()
    t0 = time.time(); counts = {}; lines = []; bad = 0
    def one(name, prog):
        """(verdict, line) of test name on prog"""
        t = tests[name]
        exp = T.expected_path(t, prog); notes = []
        if t.data and not h.cfg['GAMEDIR']: st, notes = 'SKIP', ['data test: GAMEDIR not set']
        elif not os.path.exists(exp): st, notes = 'SKIP', ['no expected file %s' % os.path.relpath(exp, ROOT)]
        else:
            if t.program:                      # an integration run: the whole program (tools/port/hostprog.py)
                import hostprog
                try: out, notes = hostprog.run(t, prog, h); exe = out is not None; err, rc = '', 0
                except SystemExit as e: out, notes, exe, err, rc = None, ['%s' % e], None, '', 0   # (lane 6.I: a verdict, also in a -j worker)
            else: exe, notes = h.build(t, prog)
            if not exe: st = 'SKIP' if notes and notes[-1].startswith('asm fixture') else 'BUILD-FAIL'
            else:
                if not t.program: out, err, rc = h.run(t, prog, exe)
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
        if (name, prog) in fexp:                 # phase 6: a test that pins a switched defect (tests/fix-expect.txt)
            st, why = fixes.judge(st, (name, prog), fexp); notes = [why] + notes[:1]
        elif (name, prog) in skips:
            v, why = skips[name, prog]
            if st == 'ok': st = 'FAIL'; notes = ['listed in tests/host-skip.txt but passes: remove the line']
            elif st == v: st = 'SKIP-HOST'; notes = ['tests/host-skip.txt: ' + why] + notes[:1]
            else: notes = ['tests/host-skip.txt lists %s, the verdict is %s' % (v, st)] + notes
        return st, '%-10s %-8s %s%s' % (st, name, prog, ('  ' + '; '.join(notes if h.verbose or st != 'ok' else [])) if notes and (h.verbose or st != 'ok') else '')
    units = [(name, prog) for name, progs in todo for prog in [p for p in progs if p in tests[name].progs]]
    # lane 6.I: -j N (make test HOST=1 J=N) runs N tests at once, each in a process of its own and in its own directories,
    # in waves: a test that takes files of another test's run directory (setup=build/test/<PROG>/run/<NAME>/...) runs in a
    # wave after its producer's (tools/refactor/testrun.py makes it wait for its producer).  What the tests share is made
    # first (warm): the headers, the DOS run-time stand-ins and backend objects, the C library's names, the CD's files.
    # The verdicts are printed wave by wave, the summary file lists them in the order of the serial run
    def producers(n):
        v = tests[n].opt.get('setup')
        return set(re.findall(r'build/test/[^/]+/run/([^/]+)/', str(v) if v not in (None, True) else ''))
    wave = {}
    def wave_of(n, depth=0):
        if n not in wave:
            wave[n] = 0 if depth > 20 else 1 + max([wave_of(x.lower(), depth + 1) for x in producers(n) if x.lower() in tests] + [-1])
        return wave[n]
    results = {}
    if jobs > 1 and len(units) > 1:
        warm(h); _ONE[:] = [one]
        import multiprocessing
        for w in sorted({wave_of(u[0]) for u in units}):
            part = [u for u in units if wave_of(u[0]) == w]
            with multiprocessing.get_context('fork').Pool(jobs) as pool:
                for u, r in zip(part, pool.imap(_one_unit, part)):
                    results[u] = r; print(r[1]); sys.stdout.flush()
    for u in units:
        if u not in results: results[u] = one(*u); print(results[u][1]); sys.stdout.flush()
    for u in units:
        st, line = results[u]; lines.append(line); counts[st] = counts.get(st, 0) + 1
        if st not in ('ok', 'SKIP-HOST', 'FIX-DIFF', 'FIX-FAIL'): bad += 1
    summ = '%s (%s%s, %s %s%s%s%s%s%s) in %.0f s: %s' % ('tests' if suite else 'host tests', 'modular HOST ' if suite else '', h.arch, h.compiler, h.m, ' pie' if h.pie else '', ' long32' if h.long32 else '', ' gaps' if h.gaps else '', ' linear video' if h.linear else '', (' FIX=' + fixes.tag(h.fix)) if h.fix else '', time.time() - t0, ', '.join('%d %s' % (v, k) for k, v in sorted(counts.items())))
    print('\n' + summ)
    os.makedirs(h.root, exist_ok=True); open(os.path.join(h.root, 'summary.txt'), 'w').write('\n'.join(lines + ['', summ]) + '\n')
    return 1 if bad else 0

if __name__ == '__main__': sys.exit(main())
