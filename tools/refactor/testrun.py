#!/usr/bin/env python3
"""The test runner behind `make test`, `make test-slow` and `make goldens` (docs/REFACTOR.md, sections 5.5 - 5.8).

usage: tools/refactor/testrun.py [--goldens] [--slow | --all] [--prog=CODE.1|CODE.2] [--config=modular|reference|exact] [-v] [TEST ...]
       tools/refactor/testrun.py --mutate [--prog=...] [TEST ...]     (`make mutate`; run_mutation below)
       tools/refactor/testrun.py --mutate-branches=FUNC [--config=...] TEST ...   (`make mutate-branches F=FUNC T=...`):
              one mutant per conditional jump of FUNC with its condition inverted (run_branch_mutation below; the
              branch review of docs/refactor/phase4-rules.md)
  --cover     integration tests: one more run each with the executed-function coverage armed (relink.py)
  --perturb=N (`make test PERTURB=N`) the layout-independence gate: perturbation objects linked first and behind the
              first game item, and 16 bytes of 0xa5 between two data stubs that do not touch in the program's map
              (prepare(); not for a test marked stubpack)
  -j N with --mutate / --mutate-branches: the mutants are built and run in groups side by side (run_mutants); the
              killed / survived verdicts are those of -j 1
  (default)   build and run every test of tests/manifest.txt that is not marked `slow`, compare each result with its
              expected file and print a summary; exit status 1 on any difference, failure or missing expected file
  --slow      only the tests marked `slow` (hardware-timed);  --all  both
  --goldens   write the results as the expected files instead of comparing: only with --config=reference (the
              build of tag phase2, tools/refactor/reference.py; refused unless its SHA-1 equal expected.sha1);
              with --config=modular only for tests marked modular-only, named on the command line
Configurations (--config=, or CONFIG=... in the environment; `make test` = modular):
  modular     the objects of the working tree's modular build, build/modular/<PROG> (`make`) - the product
  reference   the objects of the reference, the exact build of tag phase2 (build/ref/src/build/<PROG>, `make
              reference`): goldens are captured here, and a test must be green here before its target changes;
              drivers, fakes and scripts are the working tree's (their names are translated to the original ones,
              which the reference uses); tests marked modular-only are skipped
  exact       the objects of the working tree's exact configuration (build/<PROG>, `make exact`): diagnostic only
  phase3      the objects of the phase 3 build, the modular build of tag phase3 (build/ref3/src/build/modular, `make
              phase3ref`) with the present tests (lane 4.X2): the manifest's files and names resolved with the export's
              fragment lists, OBJECTS.TXT and state map; a test that links what tag phase3 does not have is skipped with
              the reason; goldens only for modular-only tests (`make goldens CONFIG=phase3 T=...`; without T=
              every modular-only test that can run there, lane 4.X4)
  --cc=ow2    (with modular; `make test OW2=1`) gate e, step 1 (docs/REFACTOR.md 5.10): the objects of the Open Watcom 2
              build, build/ow2/<PROG> (`make OW2=1`, tools/build.py --cc ow2), and every test-side file compiled,
              assembled and linked by Open Watcom 2's native tools with its C library (tools/ow2.py: the build session's
              batch lines run on the host); the programs run under DOSBox-X as before, against the same expected files.
              Work directories build/test-ow2/ (TROOT), verdicts build/test-ow2/results-modular-ow2.json; no goldens,
              no mutation runs from it
  --fix=SPEC  (with modular; `make test FIX=...`, phase 6, tools/fixes.py) the objects of the FIX build, build/modular-fix
              (`make FIX=...`; with --cc=ow2 build/ow2-fix), the drivers and fakes compiled with the same switches on (the
              copy of include/fixes.h); the tests of the manifest and those of tests/fixes.txt the set selects (expected
              files tests/expected-fix/, written by hand); a test of tests/fix-expect.txt whose switch is on must give
              its listed verdict (FIX-DIFF; a pass fails: the line is stale).  Work directories build/test[-ow2]-fix/;
              no goldens, mutation or coverage runs
  --impl=c[:OBJ,...]  (with modular; `make test IMPL=c`) the objects of the IMPL=c build, build/modular-c/<PROG>
              (`make IMPL=c`): a test that links an assembler object also links the C references that replace
              routines of it (link/IMPL.TXT), so the same expected files check the C versions; verdicts in
              build/test/results-modular-c.json; no goldens from it.  The drivers are compiled with -dTEST_IMPL_C
              there (a driver that reaches an assembler routine by its address names the renamed NAME_asm)
Every run records its verdicts in build/test/results-<config>.json (coverage.py --gate reads the reference's).
  TEST ...    only these tests (names of the manifest)
  -v          print the differing lines
  -j N        (`make test J=N`) N jobs at once (default: JOBS below; -j 1 = one after the other, in manifest order, as
              before): the unit tests of a program are split into groups, each built and run in its own DOSBox-X with
              its own work directory build/test/<PROG>/jobs/<k>/ (the tests' directories are moved there for the run
              and back afterwards), the integration tests run side by side (each has its own directories already; a
              test that takes files of another's run directory - setup=build/test/... - starts after it); a test
              marked `serial` (and every `slow` one) runs alone, when nothing else runs.  Verdicts, results json and
              expected files are those of the serial run; only the order of the progress lines differs.  Python work
              is done under one lock (dos.hold), so only the DOSBox-X runs overlap.
  CACHE=0     (environment) do not use the tool cache build/cache/ (tools/cache.py): by default a compile, assembly or
              link of a build session whose inputs (sources, every header it may include, options, the tool's files)
              are those of an earlier run is not run again, its outputs are copied from the cache; a session with
              nothing left to run is not started
  --calibrate one run of the fixed tiny unit test CALIB_TEST, twice: prints its slowdown against the shortest time measured
              in this worktree (make gates sets TEST_SLOWDOWN from it);  TEST_SLOWDOWN=k (environment, 1 .. 4): the unit-test
              build and run session limits are multiplied by k (a loaded machine; a hang is still caught, k times later)
  --mutate    a mutant that hangs is killed after 3 x its test's normal run time + 5 s (the normal times are measured in a first
              run of the unmutated tests; the runner polls once a second) and counts as "killed (hang)", instead of waiting for the
              session limit (20 s + the tests' timeout= values)

Manifest (tests/manifest.txt): one test per line,  NAME PROGS SOURCE OPTION ...
  NAME        at most 8 characters [a-z0-9_]; the work directory build/test/<CODE1|CODE2>/<NAME>
  PROGS       1, 2 or 1,2 (a twin test: SOURCE is written with CODE.2's names, translated for CODE.1 through
              docs/refactor/twins.csv; one expected file per program)
  SOURCE      the driver, relative to tests/ (a unit test), or `program` (kind 2, an integration run of the relinked
              game: see tools/refactor/relink.py)
  options     link=ITEM,...   linked after the driver, in this order: the game's code for a source file
                              `src/...` or for the file that defines a function / object name (the configuration
                              selects the objects: --config=exact (default; CONFIG=... in the environment, make test
                              CONFIG=modular) links the original module objects that hold the file's fragments,
                              build/<PROG>/cc/*.OBJ (a name an assembler routine and its C reference share: the
                              assembler file, which brings the C reference along with IMPL=c); modular the file's own
                              object and the definitions objects of
                              its modules, build/modular/<PROG>/cc/*.OBJ - link_objects below; in modular,
                              an object of a file made in phase 3 that defines a symbol the linked game objects
                              import is linked too: the logic half split out of a linked handler follows it),
                              a test-side C file (*.c: fakes, compiled like the driver) or an assembler fixture
                              (*.asm, WASM 10.0a), paths relative to tests/
              newlink=ITEM,...  like link=, for game files made in phase 3 (they do not exist in the reference): linked
                              in the modular configuration only, after the link= items; the reference and exact
                              configurations run the same driver without them (a function the changed code calls
                              there instead, e.g. a new pf_* platform function)
              stubs           generate STUBS.C for every symbol the linked module objects import and nothing linked
                              defines (functions: calls end in test_unexpected(); data: zero bytes of the map's size)
              init=SYM,...    data stubs initialised from the exact image instead of zero (`init=*`: all of them)
              span=A:B,...    the program's map range from data object A to the end of B laid out in the stub region
                              as in the program: the stubs in it at their distances, zero filler for the bytes no stub
                              covers (span_fills; for a test whose function reads or writes across the objects of the
                              range: a table overrun, a record transferred from its first member on - lane 4.X0)
              stubcrc[=X,...] (lane 4.X2) one more line before PASSED / FAILED: `stubdata.all crc=... size=...`, the CRC of
                              the whole data stub region at the end of the run (tests/tstub.c; the driver's t_done is
                              t_done_stubcrc) - t_crc_stubdata() covers only (size mod 64 KB) bytes of a region over 64 KB
                              (WASM's 16-bit PUBDEF offset of t_stubdata_hi); through a view of the region where the modular
                              configuration has one (the reference's size and order, PERTURB's gaps left out); the objects
                              X,... (new or original names) are left out: pointers the test stores there (heap or data
                              addresses: layout, not behaviour)
              stubpack        the test measures the packing of the data stubs itself (init): PERTURB puts no gaps
                              between its stubs (--perturb below)
              args=TEXT       command line of the test (`_` for a space);  pre=TEXT  a DOS command run just before it
                              (`_` for a space; e.g. pre=AUTOTYPE_-w_1_a_s)
              native          (lane 6.G) the test's targets exist only in the native builds (code under `#if ... &&
                              !defined(__WATCOMC__)`: FIX_B1130): the DOS runs skip it with a SKIPPED line, the host
                              runner (make test HOST=1) runs it
              modular-only    the test's targets do not exist in the reference (functions made in phase 3):
                              skipped in the reference (and exact) configuration; its expected file cannot come
                              from the reference (docs/refactor/phase3-rules.md says where it comes from)
              data            reads the game's files: GAMEDIR (build.cfg [tests] or environment) is mounted read-only
                              as G: and the test gets `G:\\` as its last argument; skipped when GAMEDIR is empty; the
                              expected file is kept under tests/expected-local/ (ignored by git)
              slow            run by `make test-slow` only (and alone: as `serial`);  serial  (with a reason in a comment) run alone, when no
                              other job runs (a test whose result depends on the load of the machine);  verdict  compare only the PASSED / FAILED line (output
                              that depends on real time; t_measure() makes that unnecessary: its output says only "within lo..hi",
              the measured value goes to MEASURE.LOG, which the runner prints and never compares);  timeout=S  seconds this test may take (default 30)
Every test executable is linked with the program's own linker and C library (CODE.1: 9.5b with the patch libraries
of levels B and A searched first), compiled `-3s -s` with -dTEST_CODE1 / -dTEST_CODE2 (and -dTEST_MODULAR in the modular configurations - with CONFIG=phase3 also TEST_PHASE3, defined by a first line of
every test-side C file, docs/refactor/phase4-rules.md 2b: wiring
that exists only there, such as registering a hook with the engine clock), bound with the game's DOS/4GW
Professional loader (build.cfg LOADER) and run under it.  All tests of a program are compiled and linked in ONE
DOSBox-X session and run in a second one; a test that hangs is reported and the rest run in a new session.
What a test program can write (lane 4.X3): in the run session D: is, for each test in turn, a wrapper directory
build/test/<PROG>[/jobs/<k>]/_W<NAME>/ that holds only the test's directory (moved there for the run; D:\\NAME as
before), the batch lies in build/dos/ mounted read-only as X:, C: (the compiler) and G: (the game data) are
read-only: a wild delete or a `..` too many (a mutant) reaches its own wrapper only.  Integration runs
(relink.py): D: is the test's run directory, a copy; the game's CD image is E:.
Every test also links tests/t.c and the generated STUBS.C, which holds the stub table (names for failure messages)
and the data regions of the linked modules for t_region() (from docs/refactor/globals.csv)."""
import sys, os, re, csv, bisect, shutil, struct, time, hashlib, json, threading
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build, dos, omflib, objdiff, twins, reference, cache, ow2, fixes

TESTS = os.path.join(ROOT, 'tests')
PDIR = {'CODE.1': 'CODE1', 'CODE.2': 'CODE2'}
AUTOTYPE = 'Z:\\BIN\\AUTOTYPE'
CONFIG = os.environ.get('CONFIG', 'modular') or 'modular'     # the build configuration whose objects the tests link
IMPL = None                                                   # --impl=c: the modular configuration with the C references
CONFIGS = ('modular', 'reference', 'exact', 'phase3')
MOD = ('modular', 'phase3')                                   # the modular configurations: the working tree's, tag phase3's
PERTURB = None                                                # --perturb=N: the layout-independence gate (perturb_files below)
JOBS = 6                                                      # -j N: DOSBox-X runs at once (run_jobs below)
OW2 = False                                                   # --cc=ow2: the Open Watcom 2 configuration (gate e, step 1)
FIX = []                                                      # --fix=SPEC: phase 6, the fixes of FIX= on (tools/fixes.py)
def TROOT(): return os.path.join(ROOT, 'build', ('test-ow2' if OW2 else 'test') + fixes.suffix(FIX))   # the tests' work directories
def troot_path(a):
    """a path of the manifest's form build/test/... (another test's run directory) in this configuration's TROOT"""
    return os.path.relpath(TROOT(), ROOT).replace(os.sep, '/') + a[len('build/test'):] if a.startswith('build/test/') else a
HOST = threading.Lock()                                       # held by a job except while its DOSBox-X runs (dos.hold)

def perturb_files(d, variant):
    """write PERTA.C and PERTB.C (tools/build.py perturb_sources) into d; returns ['PERTA', 'PERTB']"""
    out = []
    for n, txt in build.perturb_sources(variant): open(os.path.join(d, n + '.C'), 'w').write(txt); out.append(n)
    return out
MAKE = {'modular': 'make', 'reference': 'make reference', 'exact': 'make exact', 'phase3': 'make phase3ref'}

def bdir(prog, config=None):
    """the work directory of a configuration's build of prog (build/modular/CODEn, build/ref/src/build/CODEn, build/CODEn)"""
    config = config or CONFIG
    if config == 'reference': return reference.prog_dir(prog)
    if config == 'phase3':
        import phase3ref; return phase3ref.prog_dir(prog)
    if config == 'modular' and OW2: return os.path.join(ROOT, 'build', 'ow2' + fixes.suffix(FIX), PDIR[prog])
    return os.path.join(ROOT, 'build', *(['modular' + ('-c' if IMPL else '') + fixes.suffix(FIX)] if config == 'modular' else []), PDIR[prog])

def impl_crefs(prog):
    """{assembler object: [C reference objects that replace routines of it]} of the IMPL=c build (link/IMPL.TXT)"""
    out = {}
    f = os.path.join(bdir(prog), 'link', 'IMPL.TXT')
    if IMPL and os.path.exists(f):
        for l in open(f):
            w = l.split('#')[0].split()
            if len(w) >= 3 and w[0] != '-': out.setdefault(w[1], []).append(w[0])
    return out

def p3_tools():
    """(fragments, citems, names rows) of tag phase3's export (build/ref3/src, make phase3ref): CONFIG=phase3 resolves the
    manifest's source files and names to the phase 3 build's objects with them, as the reference does with ref_tools"""
    if 'p3tools' not in _cache:
        import importlib.util, phase3ref
        def load(name, path):
            sp = importlib.util.spec_from_file_location(name, path); m = importlib.util.module_from_spec(sp); sp.loader.exec_module(m); return m
        fr = load('p3_fragments', os.path.join(phase3ref.SRC, 'tools', 'fragments.py'))
        ci = load('p3_citems', os.path.join(phase3ref.SRC, 'tools', 'refactor', 'citems.py'))
        rows = {P: list(csv.DictReader(open(os.path.join(phase3ref.SRC, 'names', P + '.csv'), newline=''))) for P in ('CODE1', 'CODE2')}
        _cache['p3tools'] = (fr, ci, rows)
    return _cache['p3tools']

def tree_fragments():
    """the fragments module of the tree whose objects the configuration links: tag phase3's for CONFIG=phase3, else
    the working tree's (tools/fragments.py)"""
    if CONFIG == 'phase3': return p3_tools()[0]
    import fragments
    return fragments

def tree_root():
    if CONFIG == 'phase3':
        import phase3ref; return phase3ref.SRC
    return ROOT

def ref_tools():
    """(fragments, citems, names rows) of the reference's own tree: the modules of the export (build/ref/src),
    loaded under other names, so that a source file or a name resolves to the reference's module objects"""
    if 'reftools' not in _cache:
        import importlib.util
        def load(name, path):
            sp = importlib.util.spec_from_file_location(name, path); m = importlib.util.module_from_spec(sp); sp.loader.exec_module(m); return m
        fr = load('ref_fragments', os.path.join(reference.SRC, 'tools', 'fragments.py'))
        ci = load('ref_citems', os.path.join(reference.SRC, 'tools', 'refactor', 'citems.py'))
        rows = {P: list(csv.DictReader(open(os.path.join(reference.SRC, 'names', P + '.csv'), newline=''))) for P in ('CODE1', 'CODE2')}
        _cache['reftools'] = (fr, ci, rows)
    return _cache['reftools']

def _objects_txt(prog):
    """[(object, kind, [source files])] of the selected configuration's link (written by tools/build.py)"""
    key = ('objs', CONFIG, prog)
    if key not in _cache:
        f = os.path.join(bdir(prog), 'link', 'OBJECTS.TXT')
        if not os.path.exists(f): raise SystemExit('%s missing: build the %s configuration first (%s)' % (f, CONFIG, MAKE[CONFIG]))
        _cache[key] = [(l.split()[0], l.split()[1], l.split()[2:]) for l in open(f) if l.strip() and not l.startswith('#')]
    return _cache[key]

def _defining_file(prog, name):
    """the source file (repository-relative) that defines the function or object `name` (a database name) for prog;
    in the reference configuration the file of the reference's tree"""
    import fragments, citems
    if CONFIG in ('reference', 'phase3'):
        fragments, citems, rows = ref_tools() if CONFIG == 'reference' else p3_tools()
        o = {r['new']: r['original'] for r in __import__('names').load(PDIR[prog])}.get(name, name)     # the working tree's name -> original
        name = {r['original']: r['new'] for r in rows[PDIR[prog]]}.get(o, o)                         # -> the name that tree's sources use
    key = ('defs', prog, CONFIG if CONFIG in ('reference', 'phase3') else '')
    if key not in _cache:
        idx = {}
        # a C reference of an assembler routine (a `cref` line of order.txt) defines the routine's name too: the name
        # resolves to the assembler file, whose link brings the C references along with IMPL=c (link_objects:
        # impl_crefs) together with the assembler data they read (lane 4.X3; the C file alone links neither)
        crefs = cref_files(prog)
        srcs = fragments.source_files(); srcs = [f for f in srcs if f not in crefs] + [f for f in srcs if f in crefs]
        for f in srcs:
            if PDIR[prog] not in fragments.file_progs(f): continue
            if f.endswith('.asm'):
                for n in re.findall(r'^\s*public\s+(\w+)', fragments.modular_text(PDIR[prog], f), re.M | re.I): idx.setdefault(n.lstrip('_'), f)
                continue
            for it in citems.items(fragments.modular_text(PDIR[prog], f)):
                if it.kind in ('func', 'data') and it.names: idx.setdefault(it.names[0], f)
        _cache[key] = idx
    idx = _cache[key]
    if name not in idx and CONFIG != 'reference':
        orig = {r['new']: r['original'] for r in (p3_tools()[2][PDIR[prog]] if CONFIG == 'phase3' else __import__('names').load(PDIR[prog]))}
        back = {v: k for k, v in orig.items()}
        name = back.get(name, name)
    return idx.get(name)

def cref_files(prog):
    """the source files of the `cref` lines of link/modular/<PROG>/order.txt of the tree whose objects the configuration
    links (tag phase3's for CONFIG=phase3; none in the reference)"""
    f = os.path.join(tree_root(), 'link', 'modular', PDIR[prog], 'order.txt')
    if CONFIG == 'reference' or not os.path.exists(f): return set()
    return {l.split()[2] for l in open(f) if l.split('#')[0].split()[:1] == ['cref'] and len(l.split()) >= 3}

NEW_FILES = ('src/core/rng.c',)          # files made in phase 3 (no fragment markers): the modular configuration's own object
# lane 5.M: code moved out of a DOS backend file into the layer it belongs to (docs/refactor/native-inventory.md section
# 7).  The file's original module still holds that code (the reference links the whole module for the old file), so a
# test or a fake backend that names the old file links - or replaces - the moved file with it in the modular
# configurations (link_objects); a tree without the moved file (tag phase3) has nothing to add
MOVED_OUT = {'src/platform/dos/irq.c': ('src/engine/input/keyread.c',), 'src/platform/dos/mem.c': ('src/platform/common/heap.c',),
             'src/platform/dos/file.c': ('src/platform/common/fileio.c',)}

def rng_objects(prog):
    """[(object, None)] of src/core/rng.c (step 3.4) in the modular link of prog"""
    return [(o, None) for o, k, src in _objects_txt(prog) if src == ['src/core/rng.c']]

def link_objects(item, prog, replacing=False):
    """[(object, module or None)] for a game item of a manifest (`src/...` source file or a function / object name) in
    the selected configuration: exact - the original module objects holding the file's fragments (or the name's
    definition); modular - the file's own object plus the definitions objects of its modules (with `replacing`: only
    of the modules whose code fragments all lie in the file)"""
    fragments = tree_fragments(); P = PDIR[prog]
    f = item if item.startswith('src/') else _defining_file(prog, item)
    if CONFIG == 'reference':                                # the original module objects of the reference's own tree
        if f is None or not os.path.exists(os.path.join(reference.SRC, f)):
            raise SystemExit('%s: %r is no source file or symbol of the reference (tag %s) for %s: name a function the reference has, '
                             'or mark the test modular-only' % (prog, item, reference.TAG, P))
        mods = ref_tools()[0].file_modules(f, P)
        return [(m, m) for m in mods]
    if f is None or not os.path.exists(os.path.join(tree_root(), f)):
        raise SystemExit('%s: no source file or symbol %r for %s%s' % (prog, item, P, ' at tag phase3 (made in phase 4?)' if CONFIG == 'phase3' else ''))
    mods = fragments.file_modules(f, P)
    if not mods and f in NEW_FILES: return rng_objects(prog) if f == 'src/core/rng.c' else []     # made in phase 3: no fragments, its own object only
    if not mods and (CONFIG not in MOD or P not in fragments.file_progs(f)): return []   # a file of the other program (twin tests name both)
    if CONFIG == 'exact': return [(m, m) for m in mods]
    objs = _objects_txt(prog); out = [(o, fragments.whole_module(f, P)) for o, k, src in objs if src == [f]]
    if not out: raise SystemExit('%s: not an object of the modular link of %s' % (f, P))
    out += [(c, None) for c in impl_crefs(prog).get(out[0][0], [])]          # IMPL=c: the C references of its routines
    if not mods: return out                                  # a file made in phase 3 (only @modular regions): its own object
    moved = [g for g in MOVED_OUT.get(f, ()) if os.path.exists(os.path.join(tree_root(), g)) and P in fragments.file_progs(g)]
    out += [(o, None) for g in moved for o, k, src in objs if src == [g]]   # lane 5.M: the code moved out of it goes with it
    for m in mods:
        if out[0][1] == m: continue
        frs = {g for n, (g, r) in fragments.table().get((P, m), {}).items()}
        if replacing and {g for g in frs if not g.endswith('_data.c')} - {f} - set(moved): continue   # code of the module elsewhere: keep its data
        # (replacing a file that holds all the module's code drops its definitions object as well, as the exact
        # configuration drops the whole module: otherwise the fakes' own definitions of the module's data would be
        # ignored by WLINK as redefinitions - warning 1027 - and the game would use the original data objects)
        for o, k, src in objs:
            g = src[0]
            if g != f and g in frs and (g.endswith('_data.c') or fragments.whole_module(g, P) == m): out.append((o, m))
    return list(dict.fromkeys(out))

def state_map(prog):
    """{original name of a global: (state object, offset, size)} of link/modular/statemap.txt (step 3.10)"""
    if ('smap', prog) not in _cache:
        import lediff
        _cache['smap', prog] = lediff.read_statemap(os.path.join(tree_root(), 'link', 'modular', 'statemap.txt'), PDIR[prog])   # phase3: the tag's
    return _cache['smap', prog]

def state_objects(prog):
    """the state objects of prog in the order of link/modular/statemap.txt (the order of include/c<n>state.h, which is
    the program's: a second object such as g_view lies directly ahead of g_game there, and the unit tests' stubs and the
    relinked games lay them out in this order, one directly behind the other - lane 4.X4)"""
    return list(dict.fromkeys(o for o, off, z in state_map(prog).values()))

def state_asm(prog, objs, bss=False, init=None, cfg=None):
    """WASM source of the state objects objs with a label per member under the original global's name (the drivers,
    fakes and harnesses keep naming the originals): zero / uninitialised bytes, or the reference image's for the members
    named in init.  One segment per object (WASM writes 16-bit PUBDEF offsets: no segment may pass 64 KB).  bss: as
    _BSS (relink.py: in place of the product's object that defines them, which holds nothing else - include/c2state.h)
    Lane 4.G1: a member whose original object was initialised data with a non-zero content (CODE.1's include/c1state.h:
    the slot, the screen, the cards, the text file handle) gets that content in every case, as the product's object
    and, before the state object, the module's definitions object that the test linked gave it; an object with such a
    member is initialised data also with bss (the relinked game).  A member that was zero or uninitialised (every
    member of c2state.h) is written as before."""
    out = ['; generated by tools/refactor/testrun.py: state objects (step 3.10, link/modular/statemap.txt)', '.386p']
    smap = state_map(prog); init = init or set(); ref = mapinfo(prog, reference.map_path(prog)); cfg = cfg or config()
    # the objects in the order of the state map (state_objects), each directly behind the one ahead of it: consecutive
    # objects share a segment while they fit in 64 KB together, so that nothing (alignment, another object's segment)
    # comes between them - g_view ahead of g_game as in the program (B203, lane 4.X4).  An object with initial content
    # (lane 4.G1) is initialised data also with bss; a change of the segment's kind starts a new segment.
    objs = [o for o in state_objects(prog) if o in objs] + [o for o in objs if o not in state_objects(prog)]
    k = -1; used = 0x10000; kind = None
    for o in objs:
        mem = sorted((off, z, m) for m, (oo, off, z) in smap.items() if oo == o)
        size = mem[-1][0] + mem[-1][1]
        if size > 0xffff: raise SystemExit('state object %s is larger than 64 KB: split it (testrun.state_asm)' % o)
        content = {}
        for off, z, m in mem:
            if m not in ref: continue
            s_, o_, z_ = ref[m]; b = image_bytes(prog, cfg, s_, o_, z)
            if any(b) or m in init or '*' in init: content[m] = b
        ubss = bss and not any(any(b) for b in content.values())
        if used + size > 0xffff or ubss != kind:        # a new segment
            if k >= 0: out += ['%s ends' % seg, 'DGROUP group %s' % seg]
            k += 1; used = 0; kind = ubss; seg = '_BSS' if ubss else 'STATE%d' % k
            out += ['%s segment dword public use32 \'%s\'' % (seg, 'BSS' if ubss else 'DATA')]
        used += size
        out += ['public %s' % o, '%s label byte' % o]
        for off, z, m in mem:
            b = content.get(m)
            out += ['public %s' % m, '%s label byte' % m]
            out += ['    db %s' % ','.join(str(x) for x in b[i:i + 16]) for i in range(0, len(b), 16)] if b else ['    db %d dup(%s)' % (z, '?' if ubss else '0')]
    if k >= 0: out += ['%s ends' % seg, 'DGROUP group %s' % seg]
    return '\n'.join(out + ['end']) + '\n'

def region_objects(prog):
    """{module: {seg: [(object, extent)]}} from docs/refactor/globals.csv in address order; the extent reaches to the
    next object of the region (the bytes between belong to the region's CRC), the last object's is its size"""
    if ('regobj', prog) in _cache: return _cache['regobj', prog]
    out = {}
    for r in csv.DictReader(open(os.path.join(ROOT, 'docs', 'refactor', 'globals.csv'))):
        if r['prog'] != PDIR[prog] or r['seg'] not in ('data', 'bss'): continue
        out.setdefault(r['owner'], {}).setdefault(r['seg'], []).append((int(r['addr'], 16), r['object'], int(r['size'] or 4)))
    for m in out:
        for sg in out[m]:
            v = sorted(out[m][sg]); out[m][sg] = [(n, (v[k + 1][0] - a) if k + 1 < len(v) else z) for k, (a, n, z) in enumerate(v)]
    _cache['regobj', prog] = out
    return out

def ref_stubs(t, prog, cfg, libs, asmpub, ref_srcs):
    """the data and code stubs the reference configuration generates for test t (what its module objects import and
    nothing linked defines): the stub region of the reference, which the modular configuration describes as a view"""
    global CONFIG
    save = CONFIG; CONFIG = 'reference'
    try:
        objs = [o for item in t.link if item.startswith('src/') or not item.endswith(('.c', '.asm')) for o, m in link_objects(item, prog)]
    finally: CONFIG = save
    have = libpublics(prog, cfg, libs) | asmpub
    for x in ref_srcs + [open(os.path.join(TESTS, 't.c')).read()]: have |= defined_in_source(x)
    want = []
    for o in dict.fromkeys(objs):
        a, b = names(os.path.join(bdir(prog, 'reference'), 'cc', o.upper() + '.OBJ')); have |= a; want += b
    return [n for n in dict.fromkeys(want) if n not in have]

def gone_fillers(prog):
    """the original names of link/modular/fillers.txt for prog (lane 4.A1): objects of the reference - alignment fillers,
    objects nothing refers to - that the sources no longer define"""
    if ('gone', prog) not in _cache:
        import lediff
        _cache['gone', prog] = lediff.read_fillers(os.path.join(ROOT, 'link', 'modular', 'fillers.txt'), PDIR[prog])
    return _cache['gone', prog]

def fill_gaps(path, prog, cfg):
    """lane 4.A1: a unit test's copy of a module object, where an alignment filler of the reference is no longer defined
    (link/modular/fillers.txt): the compiler leaves the gap unwritten (zero after the link), the reference has its
    buffer's contents there, and a test's CRC of the module's data region (t_region) covers them.  For each such filler
    that lay directly behind an object P of the reference: when P is a symbol of this object file and the next symbol
    of its segment lies at least the filler's size behind P's end, the reference image's bytes of the filler are
    written there (one LEDATA record ahead of MODEND).  The region then has the reference's bytes; where the gap is
    not there (the objects were laid out otherwise) nothing is written and the region differs, as it should.
    Returns the number of fillers written"""
    gone = gone_fillers(prog)
    if not gone: return 0
    import layers
    mr = mapinfo(prog, reference.map_path(prog)); syms = layers.Obj(path).syms
    at = {n: (si, off) for si, off, n, pub in syms}
    byaddr = sorted((v[1], n) for n, v in mr.items() if v[0] == 2); addrs = [a for a, n in byaddr]
    recs = []; done = 0
    for f in sorted(gone, key=lambda n: mr.get(n, (0, 0, 0))[1]):
        if f not in mr or mr[f][0] != 2 or f in at: continue
        fa, fz = mr[f][1], mr[f][2]
        k = bisect.bisect_left(addrs, fa) - 1; skip = 0                  # the object ahead of the filler (over a run of fillers)
        while k >= 0 and byaddr[k][1] in gone and byaddr[k][1] not in at: k -= 1
        if k < 0 or byaddr[k][1] not in at: continue
        pn = byaddr[k][1]; si, po = at[pn]; skip = fa - byaddr[k][0]    # filler's distance behind P's start
        nxt = min([off for s2, off, n, pub in syms if s2 == si and off > po], default=None)
        if nxt is None or nxt < po + skip + fz: continue
        b = image_bytes(prog, cfg, 2, fa, fz)
        if not any(b): continue
        d = bytes([si]) + struct.pack('<I', po + skip) + b
        recs.append(bytes([0xa1]) + struct.pack('<H', len(d) + 1) + d + b'\0'); done += 1
    if recs:
        b = open(path, 'rb').read(); o = 0; end = None
        while o + 3 <= len(b):
            if b[o] in (0x8a, 0x8b): end = o; break
            o += 3 + struct.unpack_from('<H', b, o + 1)[0]
        if end is None: raise SystemExit('%s: no MODEND record' % path)
        open(path, 'wb').write(b[:end] + b''.join(recs) + b[end:])
    return done

def same_layout(path, objs):
    """do the region's objects [(name, extent)] lie in the object file `path` in the reference's order and distances?
    (then the region is read as it lies; else - a member moved to a state object, an object the definitions file now
    emits elsewhere - through a view)"""
    at = {n: (si, off) for si, off, n in obj_syms(path)}
    if not all(n in at for n, z in objs): return False
    for (n, z), (n2, z2) in zip(objs, objs[1:]):
        if at[n2][0] != at[n][0] or at[n2][1] - at[n][1] != z: return False
    return True

# lane 6.U: the details of an OMF object the native tools read, one function each (tools/port/dosfacts.py records and
# replays them)
def obj_syms(path):
    """[(segment index, offset, name)] of the public and local symbols of an OMF object"""
    import layers
    return [(si, off, n) for si, off, n, pub in layers.Obj(path).syms]

def obj_ext_addends(path, name):
    """the addends of the object's references to the external `name` (a state object), in record order"""
    import layers
    return [tgt[2] for si, off, rel, tgt in layers.Obj(path).refs if tgt[0] == 'ext' and tgt[1] == name]

def obj_bss_only(path):
    """True when the object holds no data but uninitialised (_BSS)"""
    sg = objdiff.load(path)['segs']
    return not any(v for k, v in sg.items() if not k.endswith('@attr') and k != '_BSS')

def state_refs(prog, objs, obj):
    """the original globals (members of state object obj) that the objects reach: a reference into a member names it, one
    computed ahead of a member (tbl[k - 1]) the member behind it - what the objects imported before step 3.10"""
    mem = sorted((off, z, m) for m, (o, off, z) in state_map(prog).items() if o == obj); out = set()
    for f in objs:
        for a in obj_ext_addends(f, obj):
            for o_, z, m in mem:
                if a < o_ + z: out.add(m); break
    return sorted(out, key=lambda m: state_map(prog)[m][1])

def phase3_objects(prog):
    """[(object, source file)] of the modular link whose source file was made in phase 3 (it holds no fragment of
    either program: only @modular regions)"""
    fragments = tree_fragments(); root = tree_root()
    objs = [(o, k, src) for o, k, src in _objects_txt(prog) if k in ('c', 'asm') and len(src) == 1 and src[0] not in NEW_FILES]
    gone = [src[0] for o, k, src in objs if not os.path.exists(os.path.join(root, src[0]))]
    if gone and ('gone', CONFIG, prog) not in _cache:     # a build of a tree that had a file this one has not (a prototype)
        _cache['gone', CONFIG, prog] = gone
        print('note: %s lists %d source file(s) the tree does not have (%s): not linked; run %s to bring the object list up to date' % (
            os.path.relpath(os.path.join(bdir(prog), 'link', 'OBJECTS.TXT'), ROOT), len(gone), ' '.join(gone[:4]) + (' ...' if len(gone) > 4 else ''), MAKE[CONFIG]))
    return [(o, src[0]) for o, k, src in objs if src[0] not in gone and not any(r.kind == 'fragment' for r in fragments.regions(src[0]))]
    # (NEW_FILES: src/core/rng.c is linked by prepare() itself, last, where the generator is used: step 3.4)

# ---------------------------------------------------------------- configuration and manifest
def config():
    cfg = build.config()
    import configparser
    cp = configparser.ConfigParser(); cp.optionxform = str; cp.read(os.path.join(ROOT, 'build.cfg'))
    g = os.environ.get('GAMEDIR', cp['tests'].get('GAMEDIR', '') if cp.has_section('tests') else '')
    g = os.path.expanduser(os.path.expandvars(g)).strip()
    cfg['GAMEDIR'] = (g if os.path.isabs(g) else os.path.join(ROOT, g)) if g else ''
    for k in ('GAMEISO',):
        v = os.environ.get(k, cp['tests'].get(k, '') if cp.has_section('tests') else '').strip()
        cfg[k] = (os.path.expanduser(v) if os.path.isabs(os.path.expanduser(v)) else os.path.join(ROOT, v)) if v else ''
    return cfg

class Test:
    def __init__(self, line, lineno):
        f = line.split()
        if len(f) < 3: raise SystemExit('tests/manifest.txt:%d: NAME PROGS SOURCE expected' % lineno)
        self.name, progs, self.source = f[0], f[1], f[2]
        if not re.fullmatch(r'[a-z0-9_]{1,8}', self.name): raise SystemExit('tests/manifest.txt:%d: bad name %r' % (lineno, self.name))
        self.progs = ['CODE.' + p for p in progs.split(',')]
        self.twin = len(self.progs) == 2
        self.opt = {}
        for o in f[3:]:
            k, _, v = o.partition('='); self.opt[k] = v if _ else True
        self.link = [x for x in str(self.opt.get('link', '')).split(',') if x]
        self.newlink = [x for x in str(self.opt.get('newlink', '')).split(',') if x]
        self.slow = 'slow' in self.opt; self.data = 'data' in self.opt; self.verdict = 'verdict' in self.opt
        self.serial = self.slow or 'serial' in self.opt
        self.modonly = 'modular-only' in self.opt
        self.native = 'native' in self.opt              # lane 6.G: the test's targets exist in the native builds only
        self.timeout = int(self.opt.get('timeout', 30))
        self.program = self.source == 'program'
        self.fix = fixes.test_ids(line)                 # tests/fixes.txt: the switches the test needs on (phase 6)

def manifest():
    out = []
    for k, l in enumerate(open(os.path.join(TESTS, 'manifest.txt')), 1):
        l = l.split('#')[0].strip()
        if l: out.append(Test(l, k))
    if len({t.name for t in out}) != len(out): raise SystemExit('tests/manifest.txt: duplicate test name')
    return out

def fix_manifest(ids=None):
    """the tests of tests/fixes.txt (phase 6, tools/fixes.py): every one, or those the FIX set ids selects"""
    out = []
    for k, l in fixes.fix_tests():
        t = Test(l, k)
        if not t.fix: raise SystemExit('tests/fixes.txt:%d: no fix= option' % k)
        if ids is None or fixes.selected(l, ids): out.append(t)
    names_ = {t.name for t in manifest()}
    if any(t.name in names_ for t in out) or len({t.name for t in out}) != len(out): raise SystemExit('tests/fixes.txt: a test name of tests/manifest.txt or a duplicate')
    return out

# ---------------------------------------------------------------- object files, map, image
def names(path):
    """(publics, externals) of an OMF object"""
    pub = set(); ext = []
    for t, d in objdiff.records(open(path, 'rb').read()):
        if t in (0x8c, 0xb4, 0xb5):
            p = 0
            while p < len(d): ext.append(d[p + 1:p + 1 + d[p]].decode('latin1')); p += 1 + d[p]; _, p = objdiff.idx(d, p)
        elif t in (0x90, 0x91, 0xb6, 0xb7):
            g, p = objdiff.idx(d, 0); si, p = objdiff.idx(d, p)
            if si == 0: p += 2
            while p + 1 < len(d):
                pub.add(d[p + 1:p + 1 + d[p]].decode('latin1')); p += 1 + d[p] + (4 if t & 1 else 2)
                if p < len(d): _, p = objdiff.idx(d, p)
    return pub, ext

_cache = {}
def mapinfo(prog, path=None):
    """{symbol: (segment, offset, size)} from a WLINK map (size = distance to the next symbol): the reference's (data
    stubs get the original sizes and contents in every configuration), with the selected configuration's own map
    behind it for symbols the reference does not have (data made in phase 3)"""
    if ('map', prog, path) in _cache: return _cache['map', prog, path]
    if path is None:
        own = os.path.join(bdir(prog), 'link', 'CODE.MAP')
        out = dict(mapinfo(prog, own)) if os.path.exists(own) and CONFIG != 'reference' else {}
        out.update(mapinfo(prog, reference.map_path(prog)))
        _cache['map', prog, path] = out
        return out
    segs = {1: [], 2: []}
    for l in open(path, errors='replace'):
        m = re.match(r'(000[12]):([0-9a-f]{8})[*+]?\s+(\S+)', l)
        if m: segs[int(m.group(1))].append((int(m.group(2), 16), m.group(3)))
    out = {}
    for s in segs:
        segs[s].sort()
        for k, (o, n) in enumerate(segs[s]): out[n] = (s, o, (segs[s][k + 1][0] - o) if k + 1 < len(segs[s]) else 4)
    _cache['map', prog, path] = out
    return out

def image_bytes(prog, cfg, seg, off, n, exe=None):
    """n bytes of LE object `seg` at offset `off` of the reference image (zero beyond the stored pages); exe: another
    bound image of prog (lane 5.L: the modular build's, tools/port/hostprog.py data_layout)"""
    exe = exe or reference.exe(prog)
    if ('img', prog, exe) not in _cache:
        img = open(exe, 'rb').read(); le = os.path.getsize(cfg['LOADER'])
        if img[le:le + 2] != b'LE': raise SystemExit('%s: no LE header behind the loader' % exe)
        _cache['img', prog, exe] = (img, le)
    img, le = _cache['img', prog, exe]
    g = lambda o: struct.unpack_from('<I', img, le + o)[0]
    npages, pagesize, lastpage, objtab = g(0x14), g(0x28), g(0x2c), g(0x40)
    page0 = len(img) - ((npages - 1) * pagesize + lastpage)
    vsize, base, flags, pidx, pcount, _ = struct.unpack_from('<6I', img, le + objtab + 24 * (seg - 1))
    out = bytearray()
    for a in range(off, off + n):
        p = a // pagesize
        fo = page0 + (pidx - 1 + p) * pagesize + a % pagesize
        out.append(img[fo] if p < pcount and fo < len(img) and (pidx - 1 + p < npages - 1 or a % pagesize < lastpage) else 0)
    return bytes(out)

def libpublics(prog, cfg, libs):
    key = os.path.join(TROOT(), PDIR[prog], 'libpub.json'); os.makedirs(os.path.dirname(key), exist_ok=True)
    path = (lambda l: ow2.clib()) if OW2 else (lambda l: build.libpath(cfg, prog, l))
    stamp = [os.path.getsize(path(l)) for l in libs]
    if os.path.exists(key):
        d = json.load(open(key))
        if d['stamp'] == stamp: return set(d['names'])
    pub = set(); tmp = key + '.tmp'
    for m in [m for l in libs for m in omflib.modules(path(l)).values()]:
        open(tmp, 'wb').write(m); pub |= names(tmp)[0]
    os.remove(tmp); json.dump({'stamp': stamp, 'names': sorted(pub)}, open(key, 'w'))
    return pub

def regions(prog):
    """{module: {seg: (first object, last object, size of last)}} from docs/refactor/globals.csv"""
    if ('reg', prog) in _cache: return _cache['reg', prog]
    out = {}
    for r in csv.DictReader(open(os.path.join(ROOT, 'docs', 'refactor', 'globals.csv'))):
        if r['prog'] != PDIR[prog] or r['seg'] not in ('data', 'bss'): continue
        out.setdefault(r['owner'], {}).setdefault(r['seg'], []).append((int(r['addr'], 16), r['object'], int(r['size'] or 4)))
    for m in out:
        for s in out[m]: v = sorted(out[m][s]); out[m][s] = (v[0][1], v[-1][1], v[-1][2])
    _cache['reg', prog] = out
    return out

# ---------------------------------------------------------------- twin translation
def translator(prog, twin):
    if not twin or prog != 'CODE.1': return None, {}
    tw = twins.mapping()
    rx = re.compile(r'(?<![A-Za-z0-9_])_?(%s)_?(?![A-Za-z0-9_])' % '|'.join(map(re.escape, sorted(tw, key=len, reverse=True))))
    return (lambda t: rx.sub(lambda m: m.group(0).replace(m.group(1), tw[m.group(1)]), t)), twins.modules()

_names = {}
def original_names(rel, text, prog, twin=False):
    """a test file's text with every new name of the symbol database (names/*.csv) translated back to its original,
    as tools/build.py does for the game's sources: tests, fakes, fixtures and scripts may use either name set
    (tools/names.py apply rewrites them too).  The database is the one of the program(s) the file is written for
    (names.test_files(); twin tests: CODE.2's); names it does not know are left as they are."""
    import names
    if 'files' not in _names: _names['files'] = names.test_files()
    progs = _names['files'].get('tests/' + rel) or (('CODE2',) if twin else (PDIR[prog],))
    if len(progs) > 1 and not twin: progs = (PDIR[prog],)       # a fake or fixture of both programs: the names of the program it is built for
    if progs not in _names: _names[progs] = names.Lenient(progs)
    return names.translate(text, 'asm' if rel.endswith(('.asm', '.txt')) else 'c', _names[progs], 'original', 'tests/' + rel)

def defined_in_source(text):
    """names a C source defines at file scope (functions and objects; not what it only declares `extern` or calls):
    identifiers at brace and parenthesis depth 0 followed by one of [ ; , = ( in a statement not starting with
    extern / typedef; comments, strings and preprocessor lines removed"""
    text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S); text = re.sub(r'//[^\n]*', ' ', text)
    text = re.sub(r'"(\\.|[^"\\])*"', '""', text); text = re.sub(r"'(\\.|[^'\\])*'", "''", text)
    text = '\n'.join(l for l in text.splitlines() if not l.lstrip().startswith('#'))
    out = set(); depth = paren = 0; stmt = ''
    for tok in re.finditer(r'[A-Za-z_]\w*|\S', text):
        x = tok.group(0)
        if x == '{': depth += 1; stmt = '' if depth == 1 else stmt; continue
        if x == '}': depth -= 1; stmt = ''; continue
        if depth: continue
        if x == '(':
            paren += 1
        elif x == ')':
            paren -= 1
        elif x == ';':
            stmt = ''; continue
        if paren == 0 or (paren == 1 and x == '('):
            if not stmt: stmt = x
            m = re.match(r'\s*([\[;,=(])', text[tok.end():])
            if re.fullmatch(r'[A-Za-z_]\w*', x) and m and stmt not in ('extern', 'typedef'): out.add(x)
    return out

# ---------------------------------------------------------------- one unit test: files and DOS commands
# CONFIG=phase3: the first line of every test-side C file (driver, its link= C files; relink.py: the fakes), so that a
# driver can call a function whose signature phase 4 changed with the signature of tag phase3 (docs/refactor/phase4-rules.md
# section 2b).  A line, not a -d option: the DOS command line has 127 characters, and the tool cache keys the text.
PHASE3_LINE = '#define TEST_PHASE3 1   /* testrun.py: CONFIG=phase3, the objects of tag phase3 */\n'
# the same for a test-side assembler file (lane 4.A1: tests/fix/adj_pf.asm defines globals that are state members in the
# working tree's build and objects of their own at tag phase3; WASM gets -dTEST_MODULAR in both)
TPAD_ASM = ('; generated by tools/refactor/testrun.py (OW2): 16 zero bytes of _DATA and _BSS behind a game item\n.386p\nDGROUP group _DATA,_BSS\n'
            "_DATA segment dword public use32 'DATA'\n    db 16 dup(0)\n_DATA ends\n_BSS segment dword public use32 'BSS'\n    db 16 dup(?)\n_BSS ends\nend\n")
PHASE3_ASM = 'TEST_PHASE3 equ 1   ; testrun.py: CONFIG=phase3, the objects of tag phase3\n'
def prepare(t, prog, cfg, root, libs):
    """writes the test's directory; returns the DOS commands of the build session"""
    P = build.PROGRAMS[prog]; tr, mods = translator(prog, t.twin); N = t.name.upper(); d = os.path.join(root, N)
    os.makedirs(d, exist_ok=True)
    for f in os.listdir(d):
        if f.endswith(('.OBJ', '.EXE', '.TXT', '.LOG', '.ERR')) and os.path.isfile(os.path.join(d, f)): os.remove(os.path.join(d, f))
    def copy(src, dst):
        txt = original_names(src, open(os.path.join(TESTS, src), errors='replace').read(), prog, t.twin)
        if tr: txt = tr(txt)
        open(os.path.join(d, dst), 'w').write(PHASE3_LINE + txt if CONFIG == 'phase3' and dst.endswith('.C') else PHASE3_ASM + txt if CONFIG == 'phase3' and dst.endswith('.ASM') else txt); return txt
    define = '-dTEST_CODE%s' % prog[-1] + (' -dTEST_MODULAR' if CONFIG in MOD else ''); cc = 'wcc386 -3s -s -w3 %s -i=D:\\INC' % (define + (' -drand=rng_next -dsrand=rng_seed' if CONFIG in MOD else '') + (' -dTEST_IMPL_C' if IMPL else ''))
    srcs = [copy(t.source, 'TEST.C')]; cmds = ['cd \\' + N]; files = ['TEST.OBJ', 'T.OBJ']; ref_srcs = list(srcs)
    shutil.copy(os.path.join(TESTS, 't.c'), os.path.join(d, 'T.C'))
    compile_ = ['%s TEST.C > CC.LOG' % cc, '%s T.C > T.LOG' % cc]
    if 'stubcrc' in t.opt:                            # the whole stub region's CRC before the PASSED line (tests/tstub.c): the
        # driver's t_done is t_done_stubcrc (a first line of TEST.C, not a -d option: the DOS command line has 127 characters)
        body_ = open(os.path.join(d, 'TEST.C')).read()           # as copy() wrote it (CONFIG=phase3: with PHASE3_LINE)
        open(os.path.join(d, 'TEST.C'), 'w').write('#define t_done t_done_stubcrc   /* testrun.py: manifest stubcrc (tests/tstub.c) */\n' + body_)
        shutil.copy(os.path.join(TESTS, 'tstub.c'), os.path.join(d, 'TSTUB.C')); compile_.append('%s TSTUB.C > TSTUB.LOG' % cc); files.append('TSTUB.OBJ')
    asmpub = set(); modobjs = []; ends = []; srcs_asm = []          # ends: (item, number of files after it) - where PERTURB may cut
    items = t.link + (t.newlink if CONFIG in MOD else []); npad = 0
    for ki, item in enumerate(items):
        if OW2 and ki and not items[ki - 1].endswith(('.c', '.asm')) or OW2 and ki and items[ki - 1].startswith('src/'):
            # Open Watcom 2 (gate e): its _BSS / _DATA of one object follow those of the object ahead at dword alignment,
            # where the original compilers' segments left the module's padding (the region extents of
            # docs/refactor/globals.csv reach over it: t_region).  A pad of 16 zero bytes in both behind the game's
            # objects of an item keeps another object's data out of that tail - not ahead of a fixture of tests/fix,
            # which marks or fills the tail itself
            if not item.startswith('fix/'):
                n = 'TPAD%d' % npad; npad += 1
                open(os.path.join(d, n + '.ASM'), 'w').write(TPAD_ASM); compile_.append('wasm -3p -mf %s.ASM > %s.LOG' % (n, n)); files.append(n + '.OBJ')
        base = os.path.splitext(os.path.basename(item))[0].upper()[:8]
        if item.startswith('src/'): pass                                      # the game's code: below
        elif item.endswith('.asm'):
            txt = copy(item, base + '.ASM'); asmpub |= set(re.findall(r'^\s*public\s+(\w+)', txt, re.M | re.I)); srcs_asm.append(txt)
            if prog == 'CODE.1': compile_ += ['set PATH=E:\\BIN', 'wasm -3p -mf %s %s.ASM > %s.LOG' % (define, base, base), 'set PATH=C:\\BIN']
            else: compile_.append('wasm -3p -mf %s %s.ASM > %s.LOG' % (define, base, base))
        elif item.endswith('.c'):
            srcs.append(copy(item, base + '.C')); compile_.append('%s %s.C > %s.LOG' % (cc, base, base))
            if item in t.link: ref_srcs.append(srcs[-1])
        if item.startswith('src/') or not item.endswith(('.c', '.asm')):
            for o, m in link_objects(item, prog):
                base = o.upper(); src = os.path.join(bdir(prog), 'cc', base + '.OBJ')
                if not os.path.exists(src): raise SystemExit('%s: no object %s (run %s first)' % (t.name, src, MAKE[CONFIG]))
                if base + '.OBJ' in files: continue
                shutil.copy(src, os.path.join(d, base + '.OBJ')); modobjs.append((o, m))
                mutate_copy(t, os.path.join(d, base + '.OBJ'))
                files.append(base + '.OBJ')
            ends.append((item, len(files), True))
            continue
        files.append(base + '.OBJ'); ends.append((item, len(files), False))
    if OW2 and items and (items[-1].startswith('src/') or not items[-1].endswith(('.c', '.asm'))):   # behind the last game item too
        n = 'TPAD%d' % npad; npad += 1
        open(os.path.join(d, n + '.ASM'), 'w').write(TPAD_ASM); compile_.append('wasm -3p -mf %s.ASM > %s.LOG' % (n, n)); files.append(n + '.OBJ')
    if CONFIG in MOD:
        # code that phase 3 moved out of a linked function into a file of its own (the logic half of a handler) goes
        # with it: a phase 3 object that defines a symbol the linked game objects import is linked as well (the
        # manifest names only what the reference has, so it cannot name such a file)
        # (not for what the driver or its fakes define themselves: step 3.13's host tables are filled by the driver with
        # its own fakes of the engine functions, which must not bring the engine's objects along)
        p3 = [(o, names(os.path.join(bdir(prog), 'cc', o.upper() + '.OBJ'))[0]) for o, f in phase3_objects(prog)]
        p3 = [(o, pub) for o, pub in p3 if not pub & set(state_objects(prog))]   # the state objects: a generated stub (below)
        p3 = span_skip_objects(t, prog, p3)          # lane 4.G3: a data-only definitions object inside a span: stubs there
        own = set().union(*(defined_in_source(x) for x in srcs))
        while True:
            pub_, ext_ = set(), set()
            for o, m in modobjs:
                a, b = names(os.path.join(d, o.upper() + '.OBJ')); pub_ |= a; ext_ |= set(b)
            add = [o for o, pub in p3 if o.upper() + '.OBJ' not in files and pub & (ext_ - pub_ - own)]
            if not add: break
            for o in add:
                shutil.copy(os.path.join(bdir(prog), 'cc', o.upper() + '.OBJ'), os.path.join(d, o.upper() + '.OBJ'))
                mutate_copy(t, os.path.join(d, o.upper() + '.OBJ'))
                modobjs.append((o, None)); files.append(o.upper() + '.OBJ')
    # stubs, stub table, regions
    have = libpublics(prog, cfg, libs) | asmpub; want = []
    for s in srcs + [open(os.path.join(TESTS, 't.c')).read()]: have |= defined_in_source(s)
    lastobjs = []
    # step 3.4: the game's code calls rng_seed / rng_next (src/core/rng.c) where the reference calls srand / rand; the drivers and fakes
    # keep calling srand / rand (cc: -drand=rng_next -dsrand=rng_seed).  The object is linked where the reference links the library's
    # rand, i.e. when something calls the generator (its 4 bytes of data then replace the library seed's: the addresses stay)
    uses_rng = any(re.search(r'\b(s?rand|rng_next|rng_seed|rng_draw_next|rng_draw_seed)\b', x) for x in srcs) or any(
        n.strip('_') in ('rng_next', 'rng_seed', 'rng_draw_next', 'rng_draw_seed') for o, m in modobjs for n in names(os.path.join(d, o.upper() + '.OBJ'))[1])
    if CONFIG in MOD and uses_rng:
        for o, m in rng_objects(prog):
            src = os.path.join(bdir(prog), 'cc', o.upper() + '.OBJ')
            if not os.path.exists(src): raise SystemExit('%s: no object %s (run %s first)' % (t.name, src, MAKE[CONFIG]))
            if o.upper() + '.OBJ' not in files:
                shutil.copy(src, os.path.join(d, o.upper() + '.OBJ')); modobjs.append((o, m)); lastobjs.append(o.upper() + '.OBJ')   # linked last: its data must not move the stubs' addresses
    pubs = {}
    for o, m in modobjs:
        if CONFIG in MOD and CONFIG != 'phase3': fill_gaps(os.path.join(d, o.upper() + '.OBJ'), prog, cfg)   # lane 4.A1
        pub, ext = names(os.path.join(d, o.upper() + '.OBJ')); pubs[o] = pub; have |= pub; want += ext
    code, data = [], []
    smap = state_map(prog) if CONFIG in MOD else {}; sobj = set(state_objects(prog)) if CONFIG in MOD else set()
    init = set(str(t.opt.get('init', '')).split(','))
    states = []                                       # step 3.10: the state objects this test needs (stubs with member labels)
    inline = {}                                       # lane 4.G3: first member -> state object laid out in the stub region (span_states)
    if sobj:
        toks = set(re.findall(r'[A-Za-z_]\w*', ''.join(srcs)))
        states = [o for o in state_objects(prog) if o in want or any(m in toks for m, (oo, off, z) in smap.items() if oo == o)]   # statemap order (state_asm)
        have |= set(states) | {m for m, (oo, off, z) in smap.items() if oo in states}
        states, inline, idata = span_states(t, prog, states, cfg, init)   # lane 4.G3: a state object inside a span lies there
        data += idata
    if 'stubs' in t.opt:
        mi = mapinfo(prog)
        for n in dict.fromkeys(want):
            if n in have: continue
            s, o, z = mi.get(n, (1 if 'FUN_' in n else 2, 0, 4))
            if s == 1: code.append(n)
            else: data.append((n, z, image_bytes(prog, cfg, s, o, z) if (n in init or '*' in init) and n in mapinfo(prog, reference.map_path(prog)) else None))
    gap_at = set()                                    # PERTURB: the stubs that get a gap ahead of them (STUBDATA.ASM below)
    full = None                                       # the stub region's view without the 64 KB cut (stubcrc, below)
    fill_at = {}                                      # span=: filler label -> map address (span_fills)
    def stub_addr(n): return fill_at[n] if n in fill_at else mapinfo(prog).get(n, (2, 1 << 30, 0))[1]
    def add_fills():
        if fill_at or not t.opt.get('span') or t.opt.get('span') is True: return
        for a, z in span_fills(t, prog, [(n, z) for n, z, b in data]):
            fill_at['t_fill_%05x' % a] = a; data.append(('t_fill_%05x' % a, z, None))
    with open(os.path.join(d, 'STUBS.C'), 'w') as f:
        f.write('/* generated by tools/refactor/testrun.py */\nextern void test_unexpected(int);\n')
        for k, n in enumerate(code): f.write('void %s(void) { test_unexpected(%d); }\n' % (n, k))
        f.write('const int t_stub_count = %d;\nint t_stub_hits[%d];\nconst char *const t_stub_name[] = { %s0 };\n' % (len(code), len(code) + 1, ''.join('"%s", ' % n for n in code)))
        reg = regions(prog); back = {v: k for k, v in mods.items()} if tr else {}; ent = {}
        views = []                                    # (key lo, key hi, [(name or None, size)]): tests/t.c, step 3.10
        known = set(have) | {x[0] for x in data} | {n for o, m in modobjs for n in pubs[o]}
        for o, m in modobjs:
            for seg, (lo, hi, z) in sorted(reg.get(m, {}).items()):
                objs = region_objects(prog).get(m, {}).get(seg, [])
                if CONFIG in MOD and objs and all(n in known for n, z_ in objs) and not same_layout(os.path.join(d, o.upper() + '.OBJ'), objs):
                    # modular: the region as the reference's sequence of its objects, each where it is now (the
                    # definitions object may order them otherwise, a member of a state object lies in its stub)
                    k = len(views); views.append(('&t_viewkey[%d]' % (2 * k), '&t_viewkey[%d]' % (2 * k + 1), objs))
                    for nm in sorted({m, back.get(m, m)}): ent[nm, seg] = '{ "%s.%s", &t_viewkey[%d], &t_viewkey[%d] }' % (nm, seg, 2 * k, 2 * k + 1)
                elif lo in pubs[o] and hi in pubs[o]:
                    f.write('extern unsigned char %s, %s;\n' % (lo, hi) if lo != hi else 'extern unsigned char %s;\n' % lo)
                    for nm in sorted({m, back.get(m, m)}): ent.setdefault((nm, seg), '{ "%s.%s", &%s, &%s + %d }' % (nm, seg, lo, hi, z))
        ent = list(ent.values())
        if CONFIG in MOD:
            if states and 'stubs' in t.opt:
                if t.modonly:                         # no reference link: the modular stubs, a state object as the members its importers reach
                    rs = [n for n in dict.fromkeys(want) if n not in have or n in states]
                    rs = [m for n in rs for m in ([n] if n not in states else state_refs(prog, [os.path.join(d, o.upper() + '.OBJ') for o, mm in modobjs], n))]
                else: rs = ref_stubs(t, prog, cfg, libs, asmpub, ref_srcs)
                mi = mapinfo(prog)
                rs = sorted(rs, key=lambda n: mi.get(n, (2, 1 << 30, 0))[1])
                for n in rs:                          # a stub of the reference that nothing defines here: a stub here as well
                    if n not in known:
                        s_, o_, z_ = mi.get(n, (2, 0, 4))
                        if s_ != 1: data.append((n, z_, image_bytes(prog, cfg, s_, o_, z_) if (n in init or '*' in init) and n in mapinfo(prog, reference.map_path(prog)) else None))
                # a stub of the reference that a test-side file defines as well (a fixture: `public a, b, c` lines, whose
                # names after the first the stub list does not see) was a duplicate there: its bytes in the stub region
                # stay zero (WLINK resolves the name to the fixture), so the view reads zeros for it
                testdef = {x.strip() for l in ''.join(srcs_asm).splitlines() for x in (re.match(r'\s*public\s+(.*)', l, re.I).group(1).split(',') if re.match(r'\s*public\s+', l, re.I) else [])}
                add_fills()                           # span=: the filler between the stubs of a span lies in the stub region too
                segs = [(None if n in testdef else n, mi.get(n, (2, 0, 4))[2]) for n in rs if mi.get(n, (2, 0, 4))[0] != 1]
                # span=: a stub of this link inside a span range that the reference's stub list lacks (its bytes are
                # filler there: the reference's objects do not import it) stands where the reference has its filler
                inspan = [(n, z) for n, z, b in data if n not in fill_at and n not in rs and n in mi and mi[n][0] != 1 and
                          any(lo_ <= mi[n][1] < hi_ for lo_, hi_ in span_ranges(t, prog))] if fill_at or t.opt.get('span') not in (None, True) else []
                if fill_at or inspan:                 # the filler in address order between the reference's stubs
                    at = [mi.get(n, (2, 1 << 30, 0))[1] for n in rs if mi.get(n, (2, 0, 4))[0] != 1]
                    segs = [x for a_, k_, x in sorted([(a_, k_, x) for k_, (a_, x) in enumerate(zip(at, segs))] +
                                                      [(fill_at[n], -1, (n, z)) for n, z, b in data if n in fill_at] +
                                                      [(mi[n][1], -1, (n, z)) for n, z in inspan])]
                tot = sum(z for n, z in segs); full = list(segs)
                if tot > 0xffff:
                    # WASM writes the stubs' PUBDEF offsets in 16 bits: in a stub region of more than 64 KB the label
                    # t_stubdata_hi lies at its offset modulo 64 KB (no stub label lies that far in any test), so the
                    # reference's t_crc_stubdata() covers the first (size mod 64 KB) bytes; the view does the same
                    cut = tot & 0xffff; out = []
                    for n, z in segs:
                        if cut <= 0: break
                        out.append((n, min(z, cut))); cut -= z
                    segs = out
                views.append(('t_stubdata_lo', 't_stubdata_hi', segs))
        add_fills()
        if PERTURB and 'stubpack' not in t.opt:
            # the layout-independence gate also separates the data stubs: 16 bytes of 0xa5 between two stubs that do not
            # touch in the program's map (the bytes there belong to objects the test does not link), so that a test whose
            # output depends on reading or writing past a stub into the next one of the stub list (an artefact of the stub
            # set: B202-B204, B210) differs; stubs that touch in the program stay together (as tools/port/hosttest.py --gaps).
            # The stub region's CRC and size stay the reference's: without a view of it already, one is added (the stubs
            # in address order, the gaps left out).  `stubpack` (manifest): a test that measures the packing itself
            mi = mapinfo(prog); end = None
            for n, z, b in sorted(data, key=lambda x: stub_addr(x[0])):
                inmap = n in mi or n in fill_at
                if inmap and end is not None and stub_addr(n) != end: gap_at.add(n)
                end = stub_addr(n) + z if inmap else None
            if gap_at and not any(v[0] == 't_stubdata_lo' for v in views):
                segs = [(n, z) for n, z, b in sorted(data, key=lambda x: stub_addr(x[0]))]
                tot = sum(z for n, z in segs); full = list(segs)
                if tot > 0xffff:                      # the 16-bit PUBDEF offset of t_stubdata_hi, as above
                    cut = tot & 0xffff; out = []
                    for n, z in segs:
                        if cut <= 0: break
                        out.append((n, min(z, cut))); cut -= z
                    segs = out
                views.append(('t_stubdata_lo', 't_stubdata_hi', segs))
        # the whole stub region (manifest `stubcrc`, tests/tstub.c): its size as in the reference, and - where the region
        # is read through a view (above) - a view of all of it, without the 64 KB cut and without PERTURB's gaps
        t.stubtotal = sum(z for n, z in full) if full is not None else sum(z for n, z, b in data)
        if 'stubcrc' in t.opt:
            if full is not None:
                k = len(views); views.append(('&t_viewkey[%d]' % (2 * k), '&t_viewkey[%d]' % (2 * k + 1), full))
            f.write('const unsigned long t_stubdata_total = %dUL;\nextern unsigned char t_viewkey[];\n' % t.stubtotal)
            f.write('const unsigned char *const t_stubfull_key[2] = { %s };\n' % ('&t_viewkey[%d], &t_viewkey[%d]' % (2 * k, 2 * k + 1) if full is not None else '0, 0'))
            ex = [names_lookup(prog, x) for x in str(t.opt['stubcrc']).split(',') if x] if t.opt['stubcrc'] is not True else []
            mi = mapinfo(prog)
            for x in ex:
                if x not in mi or mi[x][0] == 1: raise SystemExit('%s: stubcrc=%s: not a data object of the %s map' % (t.name, x, prog))
            f.write(''.join('extern unsigned char %s;\n' % x for x in ex) + 'struct t_stubex { const void *p; unsigned n; };\n')
            f.write('const struct t_stubex t_stubcrc_ex[] = { %s{ 0, 0 } };\nconst int t_stubcrc_nex = %d;\n' % (''.join('{ &%s, %d }, ' % (x, mi[x][2]) for x in ex), len(ex)))
        for lo_, hi_, objs in views:
            for n, z in objs:
                if n: f.write('extern unsigned char %s;\n' % n)
        f.write('extern unsigned char t_stubdata_lo[], t_stubdata_hi[];\nunsigned char t_viewkey[%d];\n' % (2 * len(views) + 2))
        f.write('struct t_viewseg { const unsigned char *p; unsigned n; };\nstruct t_viewdef { const unsigned char *lo, *hi; const struct t_viewseg *seg; };\n')
        for k, (lo_, hi_, objs) in enumerate(views):
            f.write('static const struct t_viewseg t_vs%d[] = { %s{ 0, 0 } };\n' % (k, ''.join('{ %s, %d }, ' % ('&' + n if n else '0', z) for n, z in objs if z)))
        f.write('const struct t_viewdef t_views[] = { %s{ 0, 0, 0 } };\n' % ''.join('{ %s, %s, t_vs%d }, ' % (lo_, hi_, k) for k, (lo_, hi_, objs) in enumerate(views)))
        f.write('struct t_regdef { const char *name; unsigned char *lo, *hi; };\nconst struct t_regdef t_regions[] = { %s };\n' % ''.join(e + ', ' for e in ent + ['{ 0, 0, 0 }'])[:-2])
    # data stubs: one assembler file, in the program's address order with the map's sizes, so that objects adjacent in
    # the program stay adjacent (a function may reach a neighbour through a view of a symbol, e.g. a struct over two)
    with open(os.path.join(d, 'STUBDATA.ASM'), 'w') as f:
        f.write('; generated by tools/refactor/testrun.py: data stubs\n.386p\nDGROUP group _DATA\n_DATA segment dword public use32 \'DATA\'\n')
        f.write('public t_stubdata_lo\nt_stubdata_lo label byte\n')
        mi = mapinfo(prog)
        for n, z, b in sorted(data, key=lambda x: stub_addr(x[0])):
            b = b if b is not None else bytes(z)
            if n in gap_at: f.write('    db 16 dup(0a5h)\n')          # PERTURB: not contiguous with the stub ahead in the map
            if n in inline: f.write('public %s\n%s label byte\n' % (inline[n], inline[n]))   # span_states: the object at its first member
            f.write('public %s\n%s label byte\n' % (n, n) + ''.join('    db %s\n' % ','.join(str(x) for x in b[k:k + 16]) for k in range(0, len(b), 16)))
        f.write('public t_stubdata_hi\nt_stubdata_hi label byte\n_DATA ends\nend\n')
    if states:                                        # step 3.10: the state objects as data stubs with a label per member
        open(os.path.join(d, 'STATEDAT.ASM'), 'w').write(state_asm(prog, states, init=init, cfg=cfg))
        compile_ += (['set PATH=E:\\BIN', 'wasm -3p -mf STATEDAT.ASM > STATEDAT.LOG', 'set PATH=C:\\BIN'] if prog == 'CODE.1' else ['wasm -3p -mf STATEDAT.ASM > STATEDAT.LOG'])
        files.append('STATEDAT.OBJ')
    compile_ += (['set PATH=E:\\BIN', 'wasm -3p -mf STUBDATA.ASM > STUBDATA.LOG', 'set PATH=C:\\BIN'] if prog == 'CODE.1' else ['wasm -3p -mf STUBDATA.ASM > STUBDATA.LOG'])
    files.append('STUBDATA.OBJ')
    open(os.path.join(d, 'STUBS.TXT'), 'w').write(''.join('%d %s\n' % (k, n) for k, n in enumerate(code)))
    open(os.path.join(d, 'STUBS.H'), 'w').write(''.join('#define STUB_%s %d\n' % (n, k) for k, n in enumerate(code)) + '#define STUB_COUNT %d\n' % len(code))
    compile_.insert(0, 'wcc386 -3s -s -w0 STUBS.C > STUBS.LOG'); files.append('STUBS.OBJ'); files += lastobjs
    if PERTURB:                                      # the layout-independence gate: one object first, one behind the objects of the
        # first game item of link= (its code object and its modules' definitions objects; a fixture of tests/fix that
        # keeps an object of the original directly ahead of a module - an original read across objects - stays with it)
        # and a fixture directly behind it - fix/modend.asm marks the end of the module ahead of it - stays there too)
        for p in perturb_files(d, PERTURB): compile_.insert(0, 'wcc386 -3s -s -w0 %s.C > %s.LOG' % (p, p))
        k = next((k for k, e in enumerate(ends) if e[2]), None); cut = 2
        if k is not None:
            cut = ends[k][1]
            while k + 1 < len(ends) and ends[k + 1][0].startswith('fix/'): k += 1; cut = ends[k][1]
        files.insert(cut, 'PERTB.OBJ'); files.insert(0, 'PERTA.OBJ')
    build.write_stub(os.path.join(d, 'STUB.EXE')); liblines = []
    for k, l in enumerate(libs):                     # patch libraries first: WLINK takes a module from the first library that has it
        if l in cfg: shutil.copy(cfg[l], os.path.join(d, 'CLIBP%d.LIB' % k)); liblines.append('library CLIBP%d.LIB' % k)
        else: liblines.append('library C:\\LIB386\\DOS\\' + l)
    with open(os.path.join(d, 'TEST.LNK'), 'w') as f:
        f.write('\r\n'.join(['name test', 'format os2 le', "option osname='DOS/4G'", 'option stack=16384', 'option stub=STUB.EXE', 'option map',
                             'option nodefaultlibs'] + liblines + ['file ' + n for n in files]) + '\r\n')
    t.stubinfo = (len(code), len(data))
    return cmds + compile_ + ['wlink @TEST.LNK > LINK.LOG', 'cd \\']

# ---------------------------------------------------------------- mutation (break it once)
def span_ranges(t, prog):
    """[(lo, hi)]: the map address ranges of the test's span=A:B,... (span_fills)"""
    mi = mapinfo(prog); out = []
    for pair in str(t.opt['span']).split(','):
        a, _, b = pair.partition(':'); a = names_lookup(prog, a); b = names_lookup(prog, b or a)
        if a in mi and b in mi: out.append((mi[a][1], mi[b][1] + mi[b][2]))
    return out

def span_fills(t, prog, present):
    """span=A:B,... (manifest): [(map address, size)] of the bytes of the program's map range from object A to the end of
    object B that no data stub of the test covers (present: [(name, size)]).  prepare() writes them as zero filler
    between the stubs, so that the span lies in the stub region as in the program: a function that reads or writes
    across the objects of the span (a table and the objects behind it, a record transferred from its first member on)
    reaches the same neighbours at the same distances, inside the region that t_crc_stubdata() covers, whatever the stub
    set; under PERTURB no gap goes into a span"""
    mi = mapinfo(prog); out = []
    for pair in str(t.opt['span']).split(','):
        a, _, b = pair.partition(':'); a = names_lookup(prog, a); b = names_lookup(prog, b or a)
        if a not in mi or b not in mi or mi[a][0] != 2 or mi[b][0] != 2 or mi[b][1] < mi[a][1]:
            raise SystemExit('%s: span=%s: two data objects of the %s map in address order expected' % (t.name, pair, prog))
        lo, hi = mi[a][1], mi[b][1] + mi[b][2]; pos = lo
        for s_, e_ in sorted((mi[n][1], mi[n][1] + z) for n, z in present if n in mi and lo <= mi[n][1] < hi):
            if s_ > pos: out.append((pos, s_ - pos))
            pos = max(pos, e_)
        if pos < hi: out.append((pos, hi - pos))
    return out

def span_skip_objects(t, prog, p3):
    """span= (lane 4.G3): the objects of p3 ([(object, publics)]: phase 3 / 4 objects that the link would add because
    they define a symbol the linked objects import) less those that hold only uninitialised data and define an object
    inside one of the test's span ranges.  Such a definitions file (src/engine/view/camera.c: the original's bytes in
    the middle of module m307e8) is not linked: its objects become data stubs, which the span lays out at their map
    addresses as the reference's stubs (zero bytes, as its uninitialised objects)"""
    if t.opt.get('span') in (None, True): return p3
    mi = mapinfo(prog, reference.map_path(prog)); rng = span_ranges(t, prog)
    bss_only = lambda o: obj_bss_only(os.path.join(bdir(prog), 'cc', o.upper() + '.OBJ'))
    return [(o, pub) for o, pub in p3 if not (any(n in mi and mi[n][0] == 2 and any(lo <= mi[n][1] < hi for lo, hi in rng) for n in pub) and bss_only(o))]

def span_states(t, prog, states, cfg, init):
    """span= (lane 4.G3): the state objects of `states` that lie inside one of the test's span ranges - every member at
    the map address of the original global it stands for, one behind the other in member order (the object is the
    original's objects, contiguous in the reference map) - are laid out in the stub region, where the span puts the
    reference's stubs, instead of in a segment of their own (state_asm): ([states left], {first member: object},
    [(member, size, bytes or None)] - the data stubs of the members, with the reference image's content as state_asm
    gives it)"""
    if t.opt.get('span') in (None, True) or not states: return states, {}, []
    smap = state_map(prog); mi = mapinfo(prog, reference.map_path(prog)); rng = span_ranges(t, prog)
    left, first, data = [], {}, []
    for o in states:
        mem = sorted((off, z, m) for m, (oo, off, z) in smap.items() if oo == o)
        ok = all(m in mi and mi[m][0] == 2 for off, z, m in mem)
        base = mi[mem[0][2]][1] - mem[0][0] if ok else 0
        if not (ok and all(mi[m][1] == base + off for off, z, m in mem) and
                any(lo < base + mem[-1][0] + mem[-1][1] and base < hi for lo, hi in rng)):
            left.append(o); continue
        first[mem[0][2]] = o
        for off, z, m in mem:
            b = image_bytes(prog, cfg, mi[m][0], mi[m][1], z)
            data.append((m, z, b if any(b) or m in init or '*' in init else None))
    return left, first, data

def mutate_obj(path, sym):
    """replace the first byte of public function sym in an OMF object by RET (C3); True if sym is defined there"""
    b = bytearray(open(path, 'rb').read()); recs = []; o = 0
    while o + 3 <= len(b):
        n = struct.unpack_from('<H', b, o + 1)[0]; recs.append((b[o], o + 3, o + 3 + n - 1)); o += 3 + n
    where = None
    for t, a, e in recs:
        if t in (0x90, 0x91):
            d = b[a:e]; g, p = objdiff.idx(d, 0); si, p = objdiff.idx(d, p)
            if si == 0: p += 2
            while p + 1 < len(d):
                nm = d[p + 1:p + 1 + d[p]].decode('latin1'); p += 1 + d[p]
                off = struct.unpack_from('<I' if t & 1 else '<H', d, p)[0]; p += 4 if t & 1 else 2
                _, p = objdiff.idx(d, p)
                if nm == sym: where = (si, off)
    if not where: return False
    for t, a, e in recs:
        if t in (0xa0, 0xa1):
            si, p = objdiff.idx(b, a)
            start = struct.unpack_from('<I' if t & 1 else '<H', b, p)[0]; p += 4 if t & 1 else 2
            if si == where[0] and start <= where[1] < start + (e - p):
                b[p + where[1] - start] = 0xc3; b[e] = (-sum(b[a - 3:e])) & 0xff
                open(path, 'wb').write(bytes(b)); return True
    return False

def _obj_records(b):
    recs = []; o = 0
    while o + 3 <= len(b):
        n = struct.unpack_from('<H', b, o + 1)[0]; recs.append((b[o], o + 3, o + 3 + n - 1)); o += 3 + n
    return recs

def phase3_unlinkable(t, prog):
    """why test t cannot be linked against the phase 3 build (CONFIG=phase3), or None: a link= / newlink= / replace=
    item that tag phase3 does not have (a file or function made in phase 4)"""
    import relink
    items = [x for x in t.link + t.newlink if x.startswith('src/') or not x.endswith(('.c', '.asm'))] + relink.lst(t, 'replace')
    for item in items:
        try: link_objects(item, prog, replacing=item in relink.lst(t, 'replace'))
        except SystemExit as e: return str(e)
    return None

def mutate_copy(t, path):
    """apply the mutation of a mutant test t (--mutate: the function's first byte RET; --mutate-branches: the k-th
    conditional jump of its code inverted) to the copy `path` of a linked object; with t.mutate_obj only to that
    object (a static function named in several objects, an address range).  Sets t.mutated when done"""
    if not getattr(t, 'mutate', None): return
    if getattr(t, 'mutate_obj', None) and os.path.basename(path).upper() != t.mutate_obj.upper(): return
    if getattr(t, 'mutate_k', None) is not None:
        if branch_mutate_obj(path, t.mutate, t.mutate_k): t.mutated = True
    elif mutate_obj(path, t.mutate): t.mutated = True

def _obj_syms(b, recs):
    """[(record type, segment index, name, offset)] of the PUBDEF (public) and LPUBDEF (static: Watcom writes one for a
    static function) records of an OMF object"""
    out = []
    for t, a, e in recs:
        if t in (0x90, 0x91, 0xb6, 0xb7):
            d = b[a:e]; g, p = objdiff.idx(d, 0); si, p = objdiff.idx(d, p)
            if si == 0: p += 2
            while p + 1 < len(d):
                nm = d[p + 1:p + 1 + d[p]].decode('latin1'); p += 1 + d[p]
                if p + (4 if t & 1 else 2) > len(d): break          # a record of another layout (a library object): no more names
                off = struct.unpack_from('<I' if t & 1 else '<H', d, p)[0]; p += 4 if t & 1 else 2
                if p >= len(d): out.append((t, si, nm, off)); break
                _, p = objdiff.idx(d, p)
                out.append((t, si, nm, off))
    return out

def function_code(path, sym):
    """(object bytes, segment image {offset: (file position, record start, record end)}, start, end) of function sym in
    an OMF object: a public function (PUBDEF) or a static one (LPUBDEF); its bytes run from its offset to the next
    symbol of the segment or the end of the segment's data.  sym may also be a code range (A, B) of the object's first
    segment (the code segment of a C object: _TEXT).  None if not there"""
    b = bytearray(open(path, 'rb').read()); recs = _obj_records(b); pubs = {}; where = None
    syms = _obj_syms(b, recs)
    for t, si, nm, off in syms:
        pubs.setdefault(si, []).append(off)
    if isinstance(sym, tuple): where = (1, sym[0])
    else:
        hit = [(si, off) for t, si, nm, off in syms if nm == sym and t in (0x90, 0x91)] or \
              [(si, off) for t, si, nm, off in syms if nm == sym and t in (0xb6, 0xb7)]
        where = hit[0] if hit else None
    if not where: return None
    pos = {}
    for t, a, e in recs:
        if t in (0xa0, 0xa1):
            si, p = objdiff.idx(b, a)
            start = struct.unpack_from('<I' if t & 1 else '<H', b, p)[0]; p += 4 if t & 1 else 2
            if si == where[0]:
                for k in range(e - p): pos[start + k] = (p + k, a - 3, e)
    if isinstance(sym, tuple):
        if not all(o in pos for o in range(sym[0], sym[1])) or sym[1] <= sym[0]: return None
        return b, pos, sym[0], sym[1]
    nxt = [o for o in pubs.get(where[0], []) if o > where[1]]
    end = min(nxt) if nxt else (max(pos) + 1 if pos else where[1])
    return b, pos, where[1], end

def branch_sites(path, sym):
    """[(offset in the function, instruction text, (file position of the condition byte, record start, record end))]:
    every conditional jump (jcc short / near, loop*, jecxz) of function sym (a name or a code range, function_code) in
    an OMF object, linear sweep"""
    import capstone
    r = function_code(path, sym)
    if not r: return None
    b, pos, start, end = r
    code = bytes(b[pos[o][0]] for o in range(start, end) if o in pos)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); out = []
    for ins in md.disasm(code, start):
        mn = ins.mnemonic
        if mn.startswith('j') and mn != 'jmp':
            if mn in ('jecxz', 'jcxz'): continue           # no inverse of one byte: not mutated
            op = code[ins.address - start]
            k = ins.address + (1 if op == 0x0f else 0)
            if k in pos: out.append((ins.address - start, '%s %s' % (mn, ins.op_str), pos[k]))
    return out

def branch_mutate_obj(path, sym, k):
    """invert the condition of the k-th conditional jump of sym (low bit of the jcc opcode); True if done"""
    s = branch_sites(path, sym)
    if not s or k >= len(s): return False
    b = bytearray(open(path, 'rb').read()); fp, a, e = s[k][2]
    b[fp] ^= 1; b[e] = (-sum(b[a:e])) & 0xff
    open(path, 'wb').write(bytes(b)); return True

def mutation_target(func):
    """the --mutate-branches=F argument: (object base name or None, name or code range (A, B)):  NAME (a public or static
    function; its new or original name), OBJ:NAME (NAME in the object OBJ only: a static name several objects have), or
    OBJ:A-B (the bytes A up to B of OBJ's code segment, hexadecimal offsets: code without a symbol of its own)"""
    obj, _, rest = func.rpartition(':')
    m = re.fullmatch(r'(?:0x)?([0-9a-fA-F]+)-(?:0x)?([0-9a-fA-F]+)', rest)
    if m:
        if not obj: raise SystemExit('--mutate-branches=%s: a code range needs its object: OBJ:A-B' % func)
        return obj.upper(), (int(m.group(1), 16), int(m.group(2), 16))
    if not re.fullmatch(r'[A-Za-z_]\w*', rest): raise SystemExit('--mutate-branches=%s: NAME, OBJ:NAME or OBJ:A-B' % func)
    return (obj.upper() or None), rest

FIX_SIZE = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2, 9: 4, 11: 6, 13: 4}     # OMF fixup location type: bytes of the field

def code_key(path, sym, prog=None, states=None):
    """the key of a function's code in an OMF object (lane 4.X1; docs/refactor/phase4-rules.md section 2, step 4): SHA-1
    over the bytes of function sym (function_code: a public or static name, or a code range) with every relocated
    field zeroed, and over each relocation of it as (offset in the function, kind, target) - the target normalised as
    gate b4 does on the linked image: a symbol of the state map `states` ({original: (state object, offset, size)},
    testrun.state_map) is the member's original name + the offset inside the member, so a member that moves inside or
    between state objects keeps the key; another external symbol is its name + addend; a target inside the object's
    own segments (a literal, a static object, a jump table) is the segment's name alone, since its offset moves with
    every other literal of the file.  None when sym is not in the object.  A mutation record carries the key of the
    code it mutated (`code`); phase4check compares it with the key of today's build in the record's configuration"""
    r = function_code(path, sym)
    if not r: return None
    b, pos, start, end = r
    o = objdiff.load(path); recs = _obj_records(b)
    if isinstance(sym, tuple): si = 1
    else:
        syms = _obj_syms(b, recs)
        hit = [s for t, s, nm, off in syms if nm == sym and t in (0x90, 0x91)] or [s for t, s, nm, off in syms if nm == sym and t in (0xb6, 0xb7)]
        si = hit[0]
    seg = o['segnames'][si]
    code = bytearray(b[pos[x][0]] if x in pos else 0 for x in range(start, end))
    members = {}
    for orig, (so, off, z) in (states or {}).items(): members.setdefault(so, []).append((off, z, orig))
    for v in members.values(): v.sort()
    h = hashlib.sha1(); fx = []
    for s, off, d in o['fix']:
        if s != seg or not start <= off < end: continue
        loc, rel, tg = d.split('/', 2); tg, _, disp = tg.rpartition('+'); n = FIX_SIZE.get(int(loc), 4)
        k = off - start; field = bytes(code[k:k + n]); code[k:k + n] = bytes(len(field))
        add = (int.from_bytes(field[:4], 'little') + int(disp, 16)) & 0xffffffff
        if tg.startswith('ext:'):
            nm = tg[4:]
            if nm in members:
                m = [(mo, z, orig) for mo, z, orig in members[nm] if mo <= add < mo + max(z, 1)]
                if not m and rel == '1': m = [x for x in members[nm] if x[0] > add][:1]     # an address ahead of a member (tbl[k - 1])
                if m: tg = 'member:%s' % m[0][2]; add = (add - m[0][0]) & 0xffffffff
            tg = '%s+%x' % (tg, add if rel == '1' else 0)       # a self-relative field (call, jmp) holds no addend of its own
        fx.append('%x/%s/%s/%s' % (k, loc, rel, tg))
    h.update(bytes(code)); h.update('\n'.join(fx).encode())
    return h.hexdigest()

def mutation_object(t, prog, func):
    """(object path or None, the name or code range n, label) of --mutate-branches=func for test t and prog in the
    current configuration (CONFIG, IMPL): the object of the test's link (a unit test) or of the relinked game (an
    integration test) that holds the function"""
    obj, target = mutation_target(func)
    n = names_lookup(prog, target) if isinstance(target, str) else target
    if prog == 'CODE.1' and t.twin and isinstance(n, str): n = twins.mapping().get(n, n)
    if t.program:
        import relink
        paths = relink.linked_objects(t, prog)
        objpath = _find_code(paths, obj, n, 'the relinked game of %s' % t.name)
    else:
        paths = []
        for item in t.link + (t.newlink if CONFIG in MOD else []):
            if item.startswith('src/') or not item.endswith(('.c', '.asm')):
                try: paths += [os.path.join(bdir(prog), 'cc', o.upper() + '.OBJ') for o, m in link_objects(item, prog)]
                except SystemExit: pass
        paths += [os.path.join(bdir(prog), 'cc', o.upper() + '.OBJ') for o, f in phase3_objects(prog)] if CONFIG in MOD else []
        objpath = _find_code(paths, obj, n, t.name)
    return objpath, n, ('%s (%s)' % (func, n) if isinstance(n, str) else func)

def record_code_key(t, prog, key, config):
    """the code key (code_key) of the function a mutation record of test t is about, in the build of the record's
    configuration (`modular`, `reference`, `phase3`, `modular IMPL=c`) as it is now; (key or None, why not)"""
    global CONFIG, IMPL
    w = str(config or 'modular').split(); save = CONFIG, IMPL
    try:
        CONFIG = w[0]; IMPL = next((x[5:] for x in w[1:] if x.startswith('IMPL=')), None)
        if CONFIG not in CONFIGS: return None, 'configuration %s unknown' % config
        try: objpath, n, _ = mutation_object(t, prog, key)
        except (SystemExit, OSError) as e: return None, str(e)
        if not objpath: return None, 'the function is in no object the test links in the %s build (not built: %s%s?)' % (config, MAKE.get(CONFIG, 'make'), ' IMPL=%s' % IMPL if IMPL else '')
        return code_key(objpath, n, prog, state_map(prog) if CONFIG == 'modular' else None), None
    finally: CONFIG, IMPL = save

def _find_code(paths, obj, n, what):
    """the one object of paths that holds n (or the given object); SystemExit when n is in several of them"""
    hit = [p for p in paths if (not obj or os.path.splitext(os.path.basename(p))[0].upper() == obj) and os.path.exists(p) and function_code(p, n)]
    hit = list(dict.fromkeys(hit))
    if len(hit) > 1:
        raise SystemExit('--mutate-branches: %s is in %d objects %s links (%s): name the object, F=OBJ:%s' % (
            n if isinstance(n, str) else 'the range', len(hit), what, ', '.join(os.path.basename(p) for p in hit), n))
    return hit[0] if hit else None

def run_branch_mutation(tests, cfg, only, func, named=()):
    """--mutate-branches=F: for each named test that links F, one mutant per conditional jump of F (its condition
    inverted); each must be killed (DIFF, FAILED, crash, hang).  A survivor is a branch the test does not decide - the
    branch review of docs/refactor/phase4-rules.md lists it with its reason (equivalent mutant, unreachable) or the test
    gets a case.  F: NAME, OBJ:NAME or OBJ:A-B (mutation_target; static functions included; with --impl=c the C
    references the test links through link/IMPL.TXT too).  A unit test: the mutated object copy is linked by
    prepare(); an integration test (`program`): the object is copied into the relinked game's directory, mutated and
    linked there in place of the build's (relink.build_program), each mutant one run of the test with its own
    options (runs=, timeout=: a run that hangs is killed after the test's timeout= and its result differs).  Every
    named test gets a line: its result, or why it was not mutated.  Results: one file per test, program and function
    under tests/mutation/ (tools/refactor/mutrec.py; committed with the test)"""
    t0 = time.time(); summary = {}; rc = 0; told = set()
    obj, target = mutation_target(func)
    import mutrec; base = mutrec.head()            # the commit the run was made on (rule 2a: "after the change")
    for t in tests:
        for prog in t.progs:
            if only and prog != only: continue
            if not os.path.exists(expected_path(t, prog)):
                print('%-8s %s  not mutated: no expected file %s%s' % (t.name, prog, os.path.relpath(expected_path(t, prog), ROOT),
                      ' (a data test: make goldens with GAMEDIR set)' if t.data else '')); told.add(t.name); rc = 1; continue
            if (t.data or t.program) and not cfg['GAMEDIR']:
                print('%-8s %s  not mutated: needs the game data (GAMEDIR%s)' % (t.name, prog, ' and GAMEISO' if t.program else '')); told.add(t.name); rc = 1; continue
            if t.modonly and CONFIG not in MOD:
                print('%-8s %s  not mutated: modular-only (its targets are not in the %s configuration; CONFIG=modular)' % (t.name, prog, CONFIG)); told.add(t.name); rc = 1; continue
    tw = twins.mapping()
    for prog in ('CODE.1', 'CODE.2'):
        if only and prog != only: continue
        mine = [t for t in tests if prog in t.progs and t.name not in told]
        if not mine: continue
        P = PDIR[prog]
        for t in mine:
            objpath, n, label = mutation_object(t, prog, func)
            if not objpath:
                why = 'not in an object the relinked game links (a module replace= / backend= takes out?)' if t.program else \
                      'not in an object the test links' + ('' if IMPL else ' (a C reference of an assembler routine: IMPL=c)')
                print('%-8s %s  %s %s' % (t.name, prog, label, why)); rc = 1; continue
            sites = branch_sites(objpath, n); ms = []
            ob = os.path.basename(objpath).upper()
            for k, (off, txt, _) in enumerate(sites):
                m = Test(' '.join(['b%03d' % k, ','.join(p[-1] for p in t.progs), t.source] + ['%s=%s' % (kk, v) if v is not True else kk for kk, v in t.opt.items()]), 0)
                m.mutate = n; m.mutate_k = k; m.mutate_obj = ob; m.parent = t; ms.append(m)
            rec = dict(files=files_key(t, reviews=False), config=CONFIG + (' IMPL=%s' % IMPL if IMPL else ''), object=ob, time=int(time.time()), base=base,
                       code=code_key(objpath, n, prog, state_map(prog) if CONFIG == 'modular' else None))   # the code mutated (lane 4.X1)
            keys = [func] + ([target] if obj and isinstance(target, str) else [])
            if not ms:                               # nothing to invert: recorded as 0 of 0 (phase4check --strict accepts it)
                print('%-8s %s  %s in %s: no conditional jump: 0 of 0 conditional jumps killed (recorded)' % (t.name, prog, label, ob))
                for key in keys: summary.setdefault(t.name, {}).setdefault(P, {})[key] = dict(rec, killed=0, total=0, sites=[])
                continue
            a = body(open(expected_path(t, prog)).read())
            if t.program: res = run_program_mutants(t, ms, prog, cfg)
            else:
                pt = {}; run_unit([t], prog, cfg, False, times=pt)
                budgets = {m.name: 3 * max(1.0, pt.get(t.name, t.timeout)) + 5 for m in ms}
                res = run_mutants(ms, prog, cfg, budgets)
            if res is None: rc = 1; continue
            rows = []
            for m, (off, txt, _) in zip(ms, sites):
                out, problems = res.get(m.name, (None, ['not run']))
                hang = (problems[:1] and problems[0].startswith('hang')) or (t.program and out is not None and 'killed after' in out)
                st = 'NOT-PATCHED' if not getattr(m, 'mutated', False) else 'NOT-RUN' if out is None and problems[:1] in (['no executable'], ['not run']) else \
                     'SURVIVED' if (out is not None and not problems and body(out) == a) else 'killed (hang)' if hang else 'killed'
                rows.append(('+0x%x' % off, txt, st))
            k = sum(1 for r in rows if r[2].startswith('killed')); rc |= k != len(rows)
            print('%-8s %s  %s in %s: %d of %d conditional jumps killed' % (t.name, prog, label, ob, k, len(rows)))
            for r in rows: print('    %-8s %-28s %s' % r)
            for key in keys: summary.setdefault(t.name, {}).setdefault(P, {})[key] = dict(rec, killed=k, total=len(rows), sites=rows)
    import mutrec                                  # the committed record store tests/mutation/ (lane 4.V5)
    written = [mutrec.write(tn, P, key, r) for tn, v in sorted(summary.items()) for P, fs in sorted(v.items()) for key, r in sorted(fs.items())]
    if not summary: print('\nbranch mutation of %s: nothing mutated (see the lines above)' % func); return 1
    print('\nbranch mutation of %s in %.0f s (records, to commit with the test: %s)' % (func, time.time() - t0, ' '.join(os.path.relpath(p, ROOT) for p in written)))
    return 1 if rc else 0

def run_program_mutants(t, ms, prog, cfg):
    """the mutants ms of integration test t, each a relinked game with the mutated object (relink.run_test), JOBS at
    once (dos.SLOTS, Python under HOST as in run_jobs); first the unmutated test, which must be ok.  Returns {mutant
    name: (result text, problems)}, or None when the unmutated test is not ok.  The mutants' directories (relink/Bnnn,
    run/Bnnn) are removed afterwards"""
    import relink
    base, probs = relink.run_test(t, prog, cfg)
    if probs or base is None or body(base) != body(open(expected_path(t, prog)).read()):
        print('%-8s %s  not mutated: the unmutated test is not ok here (%s)' % (t.name, prog, '; '.join(probs) or 'its result differs from the expected file'))
        return None
    res = {}; lock = threading.Lock(); todo = list(ms); err = []
    def worker(wid):
        threading.current_thread().wid = wid
        while True:
            with lock:
                if not todo or err: return
                m = todo.pop(0)
            try:
                with dos.hold(HOST): r = relink.run_test(m, prog, cfg)
            except BaseException as e:
                with lock: err.append(e)
                return
            with lock: res[m.name] = r
    dos.SLOTS = threading.Semaphore(max(1, JOBS))
    try:
        ts = [threading.Thread(target=worker, args=('p%s' % chr(ord('a') + k),), daemon=True) for k in range(max(1, min(JOBS, len(ms))))]
        for x in ts: x.start()
        for x in ts: x.join()
    finally:
        dos.SLOTS = None
        for m in ms:
            for d in (os.path.join(TROOT(), PDIR[prog], 'relink', m.name.upper()), relink.run_dir(m, prog)):
                if os.path.isdir(d): shutil.rmtree(d)
            f = relink.run_dir(m, prog) + '.TXT'
            if os.path.exists(f): os.remove(f)
    if err: raise err[0]
    return res

def names_lookup(prog, n):
    """the original name of n (new or original) for prog"""
    import names as N
    for r in N.load(PDIR[prog]):
        if r['new'] == n or r['original'] == n: return r['original']
    return n

def made_functions(prog):
    """the functions of prog defined in the configuration's tree that have no row in its symbol database: made in phase
    3 or 4 (their objects carry the name itself; the database's functions are FUN_ names there)"""
    key = ('made', CONFIG, prog)
    if key not in _cache:
        P = PDIR[prog]
        if CONFIG == 'phase3': fr, ci, rows = p3_tools(); rows = rows[P]
        else:
            import fragments as fr, citems as ci, names as N; rows = N.load(P)
        known = {r['new'] for r in rows} | {r['original'] for r in rows}; out = set()
        for f in fr.source_files():
            if f.endswith('.c') and P in fr.file_progs(f):
                out |= {it.names[0] for it in ci.items(fr.modular_text(P, f)) if it.kind == 'func' and it.names and it.names[0] not in known}
        _cache[key] = out
    return _cache[key]

def mutants(tests, prog):
    """one mutant per function a unit test declares (covers:) and links: a copy of the test named m<k>, the
    function's first byte RET.  The database's functions (FUN_ names); in a modular configuration also the declared
    functions made in phase 3 or 4 (made_functions: no database row, so declared() does not see them - lane 4.V6)"""
    import coverage
    tw = twins.mapping(); out = []
    for t in tests:
        if t.program or not os.path.exists(expected_path(t, prog)): continue
        fs = sorted(n for n in coverage.declared(t.source, 'covers', prog, t.twin) if n.startswith('FUN_'))
        if CONFIG in MOD:
            txt = coverage.source(t.source, prog, t.twin)
            cov = {n for m in re.finditer(r'\bcovers:([^\n*]*)', txt) for n in re.findall(r'[A-Za-z_][A-Za-z0-9_]*', m.group(1))}
            fs += sorted(cov & made_functions(prog))
        for n in fs:
            m = Test(' '.join(['m%03d' % len(out), ','.join(p[-1] for p in t.progs), t.source] + ['%s=%s' % (k, v) if v is not True else k for k, v in t.opt.items()]), 0)
            m.mutate = tw.get(n, n) if (prog == 'CODE.1' and t.twin and n.startswith('FUN_')) else n; m.parent = t; out.append(m)
    return out

def run_mutation(tests, cfg, only):
    """--mutate: every test must notice a broken target.  (1) comparison self-check: each expected file with one
    case line changed must compare unequal; (2) for every covered function linked into a unit test, rebuild the test
    with that function's first instruction replaced by RET and run it: the result must differ from the expected
    file (DIFF, FAILED, crash or hang = killed) - a mutant that survives is a function the test does not observe"""
    t0 = time.time(); total = killed = 0; flips = 0
    for t in tests:
        for prog in t.progs:
            exp = expected_path(t, prog)
            if not os.path.exists(exp): continue
            a = body(open(exp).read()); k = next((i for i, l in enumerate(a) if l.strip() and l not in ('PASSED', 'FAILED')), None)
            if k is None: print('VACUOUS      %-8s %s  no case line in the expected file' % (t.name, prog)); continue
            b = list(a); b[k] = b[k] + ' mutated'
            if a == b: print('COMPARE-BAD  %s' % t.name)
            flips += 1
    print('comparison self-check: %d expected files, one line flipped in each: all compare unequal' % flips)
    for prog in ('CODE.1', 'CODE.2'):
        if only and prog != only: continue
        cand = [t for t in tests if prog in t.progs and not t.slow and not (t.data and not cfg['GAMEDIR'])]
        ms = mutants(cand, prog)
        for t in cand:                               # a test without a mutant: say why instead of a silent "0 of 0"
            if not t.program and os.path.exists(expected_path(t, prog)) and not any(m.parent is t for m in ms):
                print('%-8s %s  no mutant: no declared (covers:) function %s%s' % (t.name, prog,
                      'of the symbol database or made in phase 3 / 4' if CONFIG in MOD else 'of the symbol database (functions made in phase 3 / 4: CONFIG=modular)',
                      '; branch mutation: make mutate-branches F=NAME T=%s' % t.name))
        if not ms: continue
        pt = {}; base = [t for t in tests if prog in t.progs and not t.slow and not (t.data and not cfg['GAMEDIR']) and os.path.exists(expected_path(t, prog))]
        run_mutants([t for t in base if any(m.parent is t for m in ms)], prog, cfg, None, times=pt)      # normal run times
        # a mutant that hangs is killed after 3 x its test's normal run time + 5 s (session() adds 10 s to the first item: DOSBox-X starts)
        budgets = {m.name: 3 * max(1.0, pt.get(m.parent.name, m.parent.timeout)) + 5 for m in ms}
        res = run_mutants(ms, prog, cfg, budgets)
        per = {}
        for m in ms:
            txt, problems = res.get(m.name, (None, ['not run']))
            if not getattr(m, 'mutated', False): st = 'NOT-PATCHED'
            else:
                a = body(open(expected_path(m.parent, prog)).read())
                st = 'NOT-RUN' if txt is None and problems[:1] in (['no executable'], ['not run']) else \
                     'SURVIVED' if (txt is not None and not problems and body(txt) == a) else 'killed (hang)' if problems[:1] and problems[0].startswith('hang') else 'killed'
            per.setdefault(m.parent.name, []).append((m.mutate, st))
        for n, v in per.items():
            k = sum(1 for _, s in v if s.startswith('killed')); total += len(v); killed += k
            print('%-8s %s  mutants killed %d of %d%s' % (n, prog, k, len(v), ''.join('  %s %s' % (f, s) for f, s in v if s != 'killed')))
    print('\nmutation in %.0f s: %d of %d mutants killed' % (time.time() - t0, killed, total))
    return 0 if killed == total else 1

def logs(d):
    out = []
    for f in sorted(os.listdir(d)):
        if f.endswith('.LOG'):
            for l in open(os.path.join(d, f), errors='replace'):
                if re.search(r'\b[1-9]\d* (warnings?|errors?)\b|Error!|Warning!', l) and 'W1027' not in l: out.append('%s: %s' % (f, l.strip()))
    return out

def bind(exe, cfg):
    image = open(exe, 'rb').read()
    if OW2: image = ow2.le_at(image, build.STUB_SIZE)            # the LE header where the original's wlink puts it
    le = struct.unpack_from('<I', image, 0x3c)[0]
    open(exe, 'wb').write(open(cfg['LOADER'], 'rb').read() + image[le:])

def runline(t, cfg):
    a = str(t.opt.get('args', '')).replace('_', ' ') if t.opt.get('args') not in (None, True) else ''
    if t.data: a = (a + ' G:\\').strip()
    out = []
    if t.opt.get('pre') not in (None, True):
        p = t.opt['pre'].replace('_', ' ')
        if p.upper().startswith('AUTOTYPE'): p = AUTOTYPE + p[8:]
        out.append(p)
    return out + ['TEST.EXE %s > RESULT.TXT' % a]

class Session:
    """one headless DOSBox-X run.  The commands go into a batch file in the work directory (the configuration's
    AUTOEXEC section holds only the mounts and one CALL: DOSBox-X does not start at all when the section is longer
    than about 4 KB - 190 short lines - which is what broke sessions of more than ~10 tests); the batch writes a
    marker as its last line, so a session that never ran or was killed is told apart from a test without output.
    File names carry the process id: two runners in one work tree do not share the configuration or the batch."""
    def __init__(self, dt, ended): self.dt, self.ended = dt, ended
    def __float__(self): return self.dt

def native_session(cfg, prog, root, cmds, mounts=()):
    """OW2: a build session's batch lines run on the host by Open Watcom 2's tools (tools/ow2.py session)"""
    t0 = time.time(); drives = {'C': ow2.root(), 'D': root}; drives.update({l.upper(): p for l, p, o in mounts})
    bad = ow2.session(cmds, drives)
    if bad: raise SystemExit('Open Watcom 2 session: no host equivalent of %s' % bad[0])
    s = Session(time.time() - t0, True); s.times = []; s.hung = False; return s

def session(cfg, prog, root, cmds, timeout, mounts=(), watch=None, boost=False, ctl=False):
    """watch: [(done file, seconds)] in the order the batch writes the done files; the session is killed when the
    first unfinished item takes longer than its seconds (counted from the previous item; the DOSBox-X start counts
    for the first).  The times (seconds from the start, 1 s resolution) at which the done files were seen are left in Session.times.
    ctl: the batch lies outside the work directory, in build/dos/<tag>/ mounted read-only as X: (the run session of
    the unit tests, whose programs - mutants among them - must not reach it: _run_unit)"""
    pre = []
    tag = 'R%05d%s' % (os.getpid() % 100000, _wid()); mark = os.path.join(root, tag + '.END')
    if ctl:
        cd = os.path.join(dos.CONFDIR, tag + '-%d' % threading.get_ident()); os.makedirs(cd, exist_ok=True)
        mounts = list(mounts) + [('x', cd, '-ro ')]; bat = os.path.join(cd, tag + '.BAT')
    else: bat = os.path.join(root, tag + '.BAT')
    if mounts: pre = ['set PATH=Z:\\;Z:\\SYSTEM;Z:\\BIN;Z:\\DOS;C:\\BIN'] + ['mount %s "%s" %s> %s' % (l, os.path.abspath(p), o, 'NUL' if l == 'x' else 'MOUNT%s.LOG' % l.upper()) for l, p, o in mounts] + ['set PATH=C:\\BIN']
    drives = {'C': cfg[build.PROGRAMS[prog]['cc']], 'D': root}; drives.update({l.upper(): p for l, p, o in mounts})
    cmds, pending = cache.filter_batch(cmds, drives, {'C': drives['C'], **({'E': drives['E']} if 'E' in drives else {})}, 'test', ('D', root))
    if not watch and not cache.busy(cmds):               # every tool run came from the cache: no DOSBox-X needed
        s = Session(0.0, True); s.times = []; s.hung = False; return s
    with open(bat, 'w') as f: f.write('\r\n'.join(['@echo off'] + cmds + ['echo end> D:\\%s.END' % tag]) + '\r\n')
    if os.path.exists(mark): os.remove(mark)
    st = {'k': 0, 'last': time.time(), 't0': time.time(), 'hung': False, 'up': False}; times = []
    def stop():
        if not st['up']: st['up'] = True; st['t0'] = st['last'] = dos.started() or st['t0']   # from the DOSBox-X start (-j: after its wait for a place)
        while watch and st['k'] < len(watch) and os.path.exists(watch[st['k']][0]):
            m = time.time(); times.append(m - st['t0']); st['last'] = m; st['k'] += 1      # seen by the poll (the done files' own mtimes are too coarse)
        if watch and st['k'] < len(watch) and time.time() - st['last'] > watch[st['k']][1] + (10 if st['k'] == 0 else 0): st['hung'] = True; return True
        return False
    try: dos.run(cfg[build.PROGRAMS[prog]['cc']], root, pre + ['D:', 'cd \\', 'call %s:\\%s.BAT' % ('X' if ctl else 'D', tag)], name='T%d%s' % (os.getpid(), _wid()), timeout=timeout, stop=stop if watch else None, boost=boost)
    finally:
        ended = os.path.exists(mark)
        if ended and pending: cache.store_pending('test', pending)    # only what a session that reached its end wrote
        if watch: stop()
        for f in (bat, mark) + tuple(w[0] for w in watch or ()):
            if os.path.exists(f): os.remove(f)
        if ctl and os.path.isdir(os.path.dirname(bat)): os.rmdir(os.path.dirname(bat))
    s = Session(time.time() - (dos.started() or st['t0']), ended); s.times = times; s.hung = st['hung']
    if not ended and not s.hung and s.dt < timeout - 1: print('  %s: the DOSBox-X session ended after %.1f s without reaching the end of its batch (did not start, or a program exited DOSBox-X)' % (prog, s.dt))
    return s

def _wid():
    """'' in the main thread, else the job thread's letter (run_jobs): file names of a session stay apart"""
    return getattr(threading.current_thread(), 'wid', '').upper()     # DOS writes the names in capitals

def result(root, t):
    p = os.path.join(root, t.name.upper(), 'RESULT.TXT')
    return open(p, errors='replace').read().replace('\r\n', '\n') if os.path.exists(p) else None

def finished(txt): return txt is not None and txt.rstrip().splitlines()[-1:] in (['PASSED'], ['FAILED'])

def copy_headers(prog, dst):
    """include/ into dst: the headers the program includes with original names (as tools/build.py gives them to the game's
    sources: the headers use the new names of the symbol database), the others as they are"""
    import names as nm
    htr = nm.translator(PDIR[prog]); hs = nm.headers()
    for f in os.listdir(os.path.join(ROOT, 'include')):
        if f.endswith('.h') and PDIR[prog] in hs.get(f, ()): nm.write(os.path.join(dst, f), htr('include/' + f, nm.read(os.path.join(ROOT, 'include', f))))
        else: shutil.copy(os.path.join(ROOT, 'include', f), os.path.join(dst, f))
    fixes.write_header(dst, FIX)                         # phase 6: the switches of FIX= on (no-op without)
    st = os.path.join(TESTS, 'state.h')                  # step 3.10: the state accessors, translated like the drivers
    if os.path.exists(st): nm.write(os.path.join(dst, 'STATE.H'), original_names('state.h', nm.read(st), prog))

def run_unit(tests, prog, cfg, verbose, budgets=None, times=None, work=None):
    """build all tests of one program in one session, run them in another; returns {name: (text or None, problems)}
    times: a dict that receives the measured run time of each test (name -> seconds; from the done files the batch writes);
    budgets: {name: seconds} a test may take (mutation runs): a longer one is a hang, the session is killed and the rest runs anew
    work: a job's own directory (run_jobs): the sessions run there (D:), the tests' directories build/test/<PROG>/<NAME>
    are moved into it for the run and back at the end, so that every file is where a run without -j leaves it"""
    home = os.path.join(TROOT(), PDIR[prog]); root = work or home
    os.makedirs(os.path.join(root, 'INC'), exist_ok=True)
    copy_headers(prog, os.path.join(root, 'INC'))
    shutil.copy(os.path.join(TESTS, 't.h'), os.path.join(root, 'INC', 'T.H'))
    for f in os.listdir(os.path.join(TESTS, 'include')) if os.path.isdir(os.path.join(TESTS, 'include')) else []:
        shutil.copy(os.path.join(TESTS, 'include', f), os.path.join(root, 'INC', f.upper()))
    if work:
        for t in tests:
            a, b = os.path.join(home, t.name.upper()), os.path.join(root, t.name.upper())
            if os.path.isdir(b): shutil.rmtree(b)            # left by a run that was interrupted
            if os.path.isdir(a): os.rename(a, b)
    try: return _run_unit(tests, prog, cfg, verbose, budgets, times, root, home)
    finally:
        if work:
            for t in tests:
                a, b = os.path.join(home, t.name.upper()), os.path.join(root, t.name.upper())
                if os.path.isdir(b): os.rename(b, a)

def _run_unit(tests, prog, cfg, verbose, budgets, times, root, home):
    libs = ['3CSDL.B', '3CSDL.A', 'CLIB3S.LIB'] if prog == 'CODE.1' and not OW2 else ['CLIB3S.LIB']    # OW2: its own clib3s
    cmds = []
    for t in tests: cmds += prepare(t, prog, cfg, root, libs)
    mounts = [('e', cfg[build.ASM], '-ro ')] if prog == 'CODE.1' else []
    blimit = int((60 + 5 * len(tests)) * slowdown())
    ss = native_session(cfg, prog, root, cmds, mounts) if OW2 else session(cfg, prog, root, cmds, blimit, mounts); dt = ss.dt
    print('  %s: %d tests compiled and linked in one %s, %.1f s' % (prog, len(tests), 'host session (Open Watcom 2)' if OW2 else 'DOSBox-X session', dt))
    if not ss.ended: print('  %s: the build session did not finish (%.1f s of %d s allowed): the tests below have no executable' % (prog, dt, blimit))
    out = {}; runnable = []
    for t in tests:
        d = os.path.join(root, t.name.upper()); exe = os.path.join(d, 'TEST.EXE'); bad = logs(d)
        if not os.path.exists(exe): out[t.name] = (None, ['no executable'] + bad[:8]); continue
        bind(exe, cfg); runnable.append(t)
        if bad and verbose: print('    %s: %s' % (t.name, '; '.join(bad[:4])))
    todo = runnable
    while todo:
        mounts = [('g', cfg['GAMEDIR'], '-ro ')] if any(t.data for t in todo) and cfg['GAMEDIR'] else []
        # each test runs with D: its own wrapper directory root/_W<NAME>, which holds only its directory (moved there for the
        # run): a program that deletes or writes with a wildcard or past its directory (a mutant: `..` then the FCB
        # delete of save_quick_load) reaches only that wrapper, never the batch (X:, read-only), the other tests or
        # the session's files; the paths it sees (D:\\NAME) are those of before.  C: and G: are read-only.
        wrap = {t.name: os.path.join(root, '_W' + t.name.upper()) for t in todo}
        zpath = 'set PATH=Z:\\;Z:\\SYSTEM;Z:\\BIN;Z:\\DOS;C:\\BIN'
        remount = lambda p: [zpath, 'X:', 'mount -u d > NUL', 'mount d "%s" > NUL' % os.path.abspath(p), 'set PATH=C:\\BIN', 'D:']
        cmds = []
        for t in todo: cmds += remount(wrap[t.name]) + ['cd \\' + t.name.upper()] + runline(t, cfg) + ['cd \\', 'echo x> D:\\%s.DON' % t.name.upper()]
        cmds += remount(root) + ['cd \\']
        limit = int((20 + sum(t.timeout for t in todo)) * slowdown())     # TEST_SLOWDOWN (make gates' calibration): at most 4 x
        if budgets: limit = max(limit, 20 + int(sum(budgets[t.name] for t in todo)))   # a mutant's hang is seen by its budget, not cut short by the session limit
        watch = [(os.path.join(wrap[t.name], t.name.upper() + '.DON'), budgets[t.name] if budgets else 1e9) for t in todo] if (budgets or times is not None) else None
        for t in todo:
            if os.path.isdir(wrap[t.name]): shutil.rmtree(wrap[t.name])     # left by an interrupted run
            os.makedirs(wrap[t.name]); os.rename(os.path.join(root, t.name.upper()), os.path.join(wrap[t.name], t.name.upper()))
        try: ss = session(cfg, prog, root, cmds, limit, mounts, watch, boost=all(t.slow for t in todo), ctl=True); dt = ss.dt   # hardware-timed: dos.run boost
        finally:
            for t in todo:                            # back; what a program left in its wrapper (beside its directory) goes
                w = os.path.join(wrap[t.name], t.name.upper())
                if os.path.isdir(w): os.rename(w, os.path.join(root, t.name.upper()))
                else: os.makedirs(os.path.join(root, t.name.upper()), exist_ok=True)   # removed by the program itself
                shutil.rmtree(wrap[t.name], ignore_errors=True)
        if times is not None:
            prev = 0.0
            for t, x in zip(todo, ss.times): times[t.name] = x - prev; prev = x
        print('  %s: %d tests run in one DOSBox-X session, %.1f s' % (prog, len(todo), dt))
        rest = []; t_start = time.time() - dt
        for k, t in enumerate(todo):
            txt = result(root, t)
            ml = os.path.join(root, t.name.upper(), 'MEASURE.LOG')     # measured values (t_measure): shown, never compared
            if os.path.exists(ml):
                print('    %s %s measured (%s):' % (prog, t.name, os.path.relpath(os.path.join(home, t.name.upper(), 'MEASURE.LOG'), ROOT)))
                for l in open(ml, errors='replace'): print('      ' + l.rstrip())
            if finished(txt): out[t.name] = (txt, [])
            elif ss.ended or (dt < limit - 1 and not ss.hung): out[t.name] = (txt, ['ended without a PASSED / FAILED line (crashed?)'])
            else:                                       # the session was killed: the first test without an end hung it
                out[t.name] = (txt, ['hang: no PASSED / FAILED line within %.0f s (3 x the normal run time + 5 s)' % budgets[t.name]] if ss.hung else ['timeout: no PASSED / FAILED line after %.0f s of the session (limit %d s = 20 + the tests\' timeout= values%s; output so far kept: %d lines)' % (dt, limit, ' x %.2f (TEST_SLOWDOWN)' % slowdown() if slowdown() > 1 else '', len((txt or '').splitlines()))])
                rest = todo[k + 1:]; break
        todo = rest
    return out

def slowdown():
    """the factor of the unit-test session limits: TEST_SLOWDOWN in the environment (make gates sets it from its
    calibration run, calibrate() below), between 1 and 4; 1 without it.  A real hang is still caught: at most 4 x the limit"""
    try: return min(4.0, max(1.0, float(os.environ.get('TEST_SLOWDOWN') or 1)))
    except ValueError: return 1.0

CALIB_TEST = 'rng1'                                           # a fixed tiny unit test (no game objects, no data)
CALIB = os.path.join(ROOT, 'build', 'test', 'calibrate.json')

def calibrate(cfg):
    """--calibrate: run CALIB_TEST (CODE.2, reference configuration) twice and take the shorter run time (from the
    DOSBox-X start to its done file); its baseline is the shortest time this worktree ever measured (build/test/
    calibrate.json; the first run sets it).  Prints and returns k = time / baseline (the slowdown of the machine now)"""
    global CONFIG
    t = next(x for x in manifest() if x.name == CALIB_TEST); CONFIG = 'reference'; ts = []
    for _ in range(2):
        tm = {}; r = run_unit([t], 'CODE.2', cfg, False, times=tm)
        if r.get(t.name, (None, ['?']))[1] or t.name not in tm: raise SystemExit('calibration: %s did not run: %s' % (t.name, r.get(t.name)))
        ts.append(tm[t.name])
    x = max(0.05, min(ts)); d = {}
    try: d = json.load(open(CALIB))
    except (OSError, ValueError): pass
    base = min(x, d.get('base', x)); k = x / base
    os.makedirs(os.path.dirname(CALIB), exist_ok=True); json.dump({'base': base, 'last': x, 'time': int(time.time())}, open(CALIB, 'w'))
    print('calibration: %s ran in %.2f s (baseline %.2f s): slowdown %.2f' % (t.name, x, base, k))
    return k

def run_mutants(tests, prog, cfg, budgets, times=None):
    """run_unit for the mutation runs (--mutate, --mutate-branches) with -j N: the tests (mutants, or the unmutated tests
    whose run times set the budgets) are split into groups (greedy by budget, at most 3 x JOBS), each built and run by
    run_unit in a work directory of its own (build/test/<PROG>/jobs/mut<k>), at most JOBS DOSBox-X processes at once, the
    Python work under HOST as in run_jobs.  A mutant reported as a hang is queued once more, alone and with twice its
    budget (it runs beside the remaining groups), so that a mutant that only ran slowly beside the others is not counted
    as killed; a real hang hangs again and stays "killed (hang)".  Returns what run_unit returns for the whole list, as
    -j 1 (run_unit itself) does"""
    if JOBS <= 1 or len(tests) <= 1: return run_unit(tests, prog, cfg, False, budgets=budgets, times=times)
    k = min(len(tests), 3 * JOBS); groups = [[] for _ in range(k)]; load = [0.0] * k
    w = lambda t: (budgets or {}).get(t.name, t.timeout)
    for t in sorted(tests, key=lambda t: -w(t)):
        i = load.index(min(load)); groups[i].append(t); load[i] += w(t)
    for g in groups: g.sort(key=tests.index)
    todo = [(g, budgets, False) for g in groups if g]          # (tests, budgets, a confirmation run)
    res = {}; cond = threading.Condition(); st = {'running': 0, 'n': 0, 'err': None, 'again': 0}
    def worker(wid):
        threading.current_thread().wid = wid
        while True:
            with cond:
                while not todo and st['running'] and not st['err']: cond.wait()
                if not todo or st['err']: return
                g, bud, again = todo.pop(0); st['running'] += 1; k_ = st['n']; st['n'] += 1
            d = os.path.join(TROOT(), PDIR[prog], 'jobs', 'mut%d' % k_); t_ = {}
            try:
                with dos.hold(HOST):
                    os.makedirs(d, exist_ok=True)
                    r = run_unit(g, prog, cfg, False, budgets={t.name: bud[t.name] for t in g} if bud else None, times=t_, work=d)
            except BaseException as e:
                with cond: st['err'] = st['err'] or e; st['running'] -= 1; cond.notify_all()
                return
            with cond:
                res.update(r)
                if times is not None and not again: times.update(t_)
                if bud and not again:
                    for t in g:
                        if r.get(t.name, (None, ['']))[1][:1] and r[t.name][1][0].startswith('hang'):
                            todo.append(([t], {t.name: 2 * bud[t.name]}, True)); st['again'] += 1
                st['running'] -= 1; cond.notify_all()
    dos.SLOTS = threading.Semaphore(JOBS)
    try:
        ts = [threading.Thread(target=worker, args=('m%s' % chr(ord('a') + k_),), daemon=True) for k_ in range(JOBS)]
        for x in ts: x.start()
        for x in ts: x.join()
    finally: dos.SLOTS = None
    if st['err']: raise st['err']
    if st['again']: print('  %s: %d mutant(s) hung beside the others: run once more alone with twice the time' % (prog, st['again']))
    return res

# ---------------------------------------------------------------- -j: jobs side by side
HINTS = os.path.join(ROOT, 'build', 'test', 'times.json')     # run times of the last runs: the order of the jobs only

def load_hints():
    try: return json.load(open(HINTS))
    except (OSError, ValueError): return {}

def save_hints(h, tm):
    for k, v in tm.items():
        if isinstance(k, tuple): h['%s %s' % (k[1], k[0])] = round(v, 1)
    try: os.makedirs(os.path.dirname(HINTS), exist_ok=True); json.dump(h, open(HINTS, 'w'), indent=0, sort_keys=True)
    except OSError: pass

class Job:
    def __init__(self, kind, prog, tests, serial, est):
        self.kind, self.prog, self.tests, self.serial, self.est = kind, prog, tests, serial, est
        self.deps = []; self.after = []; self.state = 'wait'

def run_jobs(plan, cfg, verbose, hints, tm):
    """-j N: the jobs of plan [(prog, unit tests, integration tests)] with at most JOBS DOSBox-X processes at once
    (dos.SLOTS).  A program's unit tests not marked serial are split into groups (about 30 s of run time each by the
    hints, at most 4 x JOBS), each a job with its own directory build/test/<PROG>/jobs/<k>; every integration test is
    a job; a serial test is a job that starts when nothing else runs, and nothing starts beside it.  A job that needs
    another's run directory (setup=build/test/<PROG>/run/<NAME>/...) waits for it.  Python runs under HOST (dos.hold):
    only the DOSBox-X runs overlap.  Returns {(name, prog): (text, problems)} as the serial run."""
    import relink
    dos.SLOTS = threading.Semaphore(JOBS)
    est = lambda t, prog: hints.get('%s %s' % (prog, t.name), (30.0 * int(t.opt.get('runs', 1))) if t.program else min(t.timeout, 60) / 10.0)
    jobs = []; byname = {}
    for prog, unit, integ in plan:
        par = [t for t in unit if not t.serial]
        if par:
            tot = sum(est(t, prog) + 1.0 for t in par); k = max(1, min(4 * JOBS, len(par), int(tot / 30.0 + 0.999)))
            groups = [[] for _ in range(k)]; load = [0.0] * k
            for t in sorted(par, key=lambda t: -est(t, prog)):           # longest first into the least loaded group
                i = load.index(min(load)); groups[i].append(t); load[i] += est(t, prog) + 1.0
            for g, w in zip(groups, load):
                g.sort(key=par.index); jobs.append(Job('unit', prog, g, False, w))
        for t in unit:
            if t.serial: jobs.append(Job('unit', prog, [t], True, est(t, prog)))
        for t in integ:
            j = Job('prog', prog, [t], t.serial, est(t, prog)); jobs.append(j); byname[t.name.upper(), PDIR[prog]] = j
    for j in jobs:
        if j.kind != 'prog': continue
        for e in relink.lst(j.tests[0], 'setup'):
            m = re.match(r'build/test/(CODE[12])/run/([^/]+)/', e.split('>')[0])
            if m and (m.group(2).upper(), m.group(1)) in byname and byname[m.group(2).upper(), m.group(1)] is not j:
                d = byname[m.group(2).upper(), m.group(1)]; j.deps.append(d); d.after.append(j)
    def rank(j, seen=()):                                # the longest chain of work that starts with j
        if not hasattr(j, 'rank'): j.rank = j.est + max([rank(a) for a in j.after] or [0.0])
        return j.rank
    for k, j in enumerate(jobs): j.wid = chr(ord('a') + k % 26) + ('' if k < 26 else str(k // 26)); j.dir = os.path.join(TROOT(), PDIR[j.prog], 'jobs', str(k))
    res = {}; cond = threading.Condition(); st = {'running': 0, 'serial': False, 'err': None}
    def ready(j): return j.state == 'wait' and all(d.state == 'done' for d in j.deps)
    def pick():
        if st['serial'] or st['err']: return None
        r = [j for j in jobs if ready(j)]
        par = [j for j in r if not j.serial]
        if par: return max(par, key=rank)
        ser = [j for j in r if j.serial]
        return ser[0] if ser and st['running'] == 0 else None
    def do(j):
        if j.kind == 'unit':
            os.makedirs(j.dir, exist_ok=True)
            t_ = {}
            for n, v in run_unit(j.tests, j.prog, cfg, verbose, times=t_, work=j.dir).items(): res[n, j.prog] = v
            for n, v in t_.items(): tm[n, j.prog] = v
        else:
            t = j.tests[0]; t1 = time.time(); res[t.name, j.prog] = relink.run_test(t, j.prog, cfg); tm[t.name, j.prog] = time.time() - t1
    def worker():
        while True:
            with cond:
                while True:
                    if st['err'] or all(j.state != 'wait' for j in jobs): return
                    j = pick()
                    if j: break
                    cond.wait()
                j.state = 'run'; st['running'] += 1; st['serial'] = j.serial
            threading.current_thread().wid = j.wid
            try:
                with dos.hold(HOST): do(j)
            except BaseException as e:
                with cond: st['err'] = st['err'] or e
            with cond:
                j.state = 'done'; st['running'] -= 1
                if j.serial: st['serial'] = False
                cond.notify_all()
    ts = [threading.Thread(target=worker, daemon=True) for _ in range(JOBS)]
    for x in ts: x.start()
    for x in ts: x.join()
    dos.SLOTS = None
    if st['err']: raise st['err']
    return res

# ---------------------------------------------------------------- goldens
def expected_path(t, prog):
    if getattr(t, 'fix', None): return os.path.join(TESTS, 'expected-fix', PDIR[prog].lower(), t.name + '.txt')   # phase 6: written by hand
    return os.path.join(TESTS, 'expected-local' if t.data else 'expected', PDIR[prog].lower(), t.name + '.txt')

def body(txt): return [l.rstrip() for l in txt.replace('\r\n', '\n').splitlines() if not l.startswith('#')]

def header(t, prog):
    sha = lambda p: hashlib.sha1(open(p, 'rb').read()).hexdigest()[:12]
    src = 'program' if t.program else sha(os.path.join(TESTS, t.source))
    if CONFIG in MOD:
        return '# %s %s: expected output of a modular-only test, written from the %s (CODE.1 %s, CODE.2 %s); driver %s\n' % (
            t.name, prog, 'phase 3 build (tag phase3)' if CONFIG == 'phase3' else 'modular build',
            sha(os.path.join(bdir('CODE.1'), '..', 'CODE.1')), sha(os.path.join(bdir('CODE.2'), '..', 'CODE.2')), src)
    return '# %s %s: expected output, captured from the exact build (CODE.1 %s, CODE.2 %s); driver %s\n' % (
        t.name, prog, sha(reference.exe('CODE.1')), sha(reference.exe('CODE.2')), src)

REVIEW_BLOCK = re.compile(rb'/\* branch-review:.*?\*/\r?\n?|^#[ \t]*branch-review:[^\n]*(?:\n#[^\n]*)*\n?', re.S | re.M)
# (the second form: a review block in an integration test's script, its run of `#` lines - lane 4.X3)

KEY_EXEMPT = ('serial', 'stubpack', 'timeout')          # manifest options that are not part of files_key (below)

def files_key(t, reviews=True, legacy=False):
    """SHA-1 over the test's own files (driver or script, test-side link files, fakes): what a recorded verdict depends
    on besides the objects; reviews=False: with the branch review comment blocks (docs/refactor/phase4-rules.md)
    taken out, so that a mutation run recorded before the block was written still counts.
    The manifest options are in the key - every option that changes the program built or what is compared (link=,
    newlink=, stubs, init=, span=, args=, pre=, data, verdict, slow, modular-only, replace=, fakes=, script=, backend=,
    block=, setup=, clear=, freeze, exit=, files=, same=, cmp=, report=, runs=, ...) - except KEY_EXEMPT: serial (when
    the test runs, not what), stubpack (PERTURB only) and timeout= (how long a run may take; a hang is a verdict of its
    own and a longer limit does not change an ok).  legacy=True: the key as it was before timeout= left it (lane 4.X2),
    so that records written then stay valid (files_keys)"""
    h = hashlib.sha1(); fs = [t.source] if not t.program else []
    for k in ('link', 'fakes', 'script'):
        v = t.opt.get(k)
        if v not in (None, True): fs += [x for x in str(v).split(',') if x and not x.startswith('src/') and x.endswith(('.c', '.asm', '.h', '.txt'))]
    for f in fs + ['t.c', 't.h'] + (['tstub.c'] if 'stubcrc' in t.opt else []):
        p = os.path.join(TESTS, f)
        if os.path.exists(p): h.update(f.encode() + b'\0' + (open(p, 'rb').read() if reviews else REVIEW_BLOCK.sub(b'', open(p, 'rb').read())))
    if t.opt.get('backend') == 'fake':                  # the fake platform backend, compiled from the working tree
        d = os.path.join(ROOT, 'src', 'platform', 'fake')
        for f in sorted(os.listdir(d)): h.update(f.encode() + b'\0' + open(os.path.join(d, f), 'rb').read())
    h.update(' '.join('%s=%s' % kv for kv in sorted(t.opt.items(), key=str) if kv[0] not in (('serial', 'stubpack') if legacy else KEY_EXEMPT)).encode())
    return h.hexdigest()

def files_keys(t, reviews=True):
    """the keys a recorded verdict of t may carry and still be current: files_key and its legacy form (a record of an
    older runner, with timeout= in the key: it is valid when timeout= is unchanged since, which its key then shows);
    reviews=None: with and without the review blocks (mutation records)"""
    return {files_key(t, r, lg) for r in ((True, False) if reviews is None else (reviews,)) for lg in (False, True)}

OW2_SKIP = os.path.join(TESTS, 'ow2-skip.txt')
def ow2_skips():
    """{(name, prog): reason} of tests/ow2-skip.txt: the tests whose expected files hold what the original compilers' build
    did where the C language leaves it open (a layout, a register, the C library's heap) - they cannot pass under Open
    Watcom 2 without another expected file (docs/REFACTOR.md 6.6 "Status: 5.A").  Under --cc=ow2 such a test still runs:
    a DIFF is reported as SKIP-OW2 with the reason (not a failure), a FAIL stays one, a pass fails (the line is stale)"""
    out = {}
    if os.path.exists(OW2_SKIP):
        last = None
        for l in open(OW2_SKIP):
            if l.startswith('#') or not l.strip(): continue
            if l[0].isspace() and last: out[last] += ' ' + l.strip(); continue      # the reason goes on
            w = l.split(None, 2)
            if len(w) != 3 or w[1] not in ('1', '2'): raise SystemExit('tests/ow2-skip.txt: NAME 1|2 REASON expected: %s' % l.strip())
            last = (w[0], 'CODE.' + w[1]); out[last] = w[2].strip()
    return out

def results_path(config): return os.path.join(TROOT(), 'results-%s%s%s%s%s.json' % (config, '-c' if IMPL and config == 'modular' else '', '-ow2' if OW2 and config == 'modular' else '', '-perturb%s' % PERTURB if PERTURB else '', '-fix' if FIX else ''))

def record(verdicts, tests):
    """merge this run's verdicts into build/test/results-<CONFIG>.json: {test: {prog: {status, files, expected}}}"""
    p = results_path(CONFIG); d = {}
    if os.path.exists(p):
        try: d = json.load(open(p))
        except ValueError: d = {}
    byname = {t.name: t for t in tests}
    for (name, prog), status in verdicts.items():
        t = byname[name]; exp = expected_path(t, prog)
        d.setdefault(name, {})[prog] = dict(status=status, files=files_key(t), time=int(time.time()),
                                            expected=hashlib.sha1(open(exp, 'rb').read()).hexdigest() if os.path.exists(exp) else None)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    json.dump(d, open(p, 'w'), indent=1, sort_keys=True)

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('-')]; flags = [a for a in sys.argv[1:] if a.startswith('-')]
    goldens = '--goldens' in flags; verbose = '-v' in flags
    global CONFIG, IMPL, PERTURB, JOBS, OW2, FIX
    for k, a in enumerate(sys.argv[1:]):
        if a.startswith(('-j', '--jobs=')):
            v = a.split('=', 1)[1] if a.startswith('--jobs=') else a[2:] or (sys.argv[k + 2] if k + 2 < len(sys.argv) else '')
            if not v.isdigit() or int(v) < 1: raise SystemExit('-j N: N a number of jobs (1 or more)')
            JOBS = int(v)
            if a == '-j': args.remove(v)
    CONFIG = next((a.split('=', 1)[1] for a in flags if a.startswith('--config=')), CONFIG)
    PERTURB = next((a.split('=', 1)[1] for a in flags if a.startswith('--perturb=')), None) or None
    if PERTURB and goldens: raise SystemExit('--perturb: a check against the expected files, no goldens from it')
    if PERTURB: build.perturb_sources(PERTURB)        # checks the variant
    IMPL = next((a.split('=', 1)[1] for a in flags if a.startswith('--impl=')), None) or None
    if CONFIG == 'phase3' and PERTURB: raise SystemExit('--config=phase3: no PERTURB (the layout gate runs on the working tree\'s build)')
    if CONFIG == 'phase3':
        import phase3ref; phase3ref.require()
    if IMPL and (CONFIG != 'modular' or goldens): raise SystemExit('--impl=c: only with --config=modular, and no goldens (expected files come from the reference)')
    if IMPL: build.impl_selection(IMPL); MAKE['modular'] = 'make IMPL=%s' % IMPL
    cc_ = next((a.split('=', 1)[1] for a in flags if a.startswith('--cc=')), None) or None
    if cc_ not in (None, 'ow2'): raise SystemExit('--cc=ow2')
    if cc_:
        OW2 = True; MAKE['modular'] = 'make OW2=1'
        if CONFIG != 'modular' or IMPL or PERTURB or goldens or '--mutate' in flags or any(a.startswith('--mutate-branches') for a in flags) or '--cover' in flags:
            raise SystemExit('--cc=ow2: only with --config=modular; no IMPL, PERTURB, goldens, mutation or coverage runs (the expected files come from the reference)')
    FIX = fixes.parse(next((a.split('=', 1)[1] for a in flags if a.startswith('--fix=')), ''))
    if FIX:                                              # phase 6: the FIX build (tools/fixes.py), its own work directories
        MAKE['modular'] = 'make %sFIX=%s' % ('OW2=1 ' if OW2 else '', fixes.tag(FIX))
        if CONFIG != 'modular' or IMPL or PERTURB or goldens or '--mutate' in flags or any(a.startswith('--mutate-branches') for a in flags) or '--cover' in flags:
            raise SystemExit('--fix: only with --config=modular; no IMPL, PERTURB, goldens, mutation or coverage runs')
    sys.modules.setdefault('testrun', sys.modules[__name__])   # relink.py imports `testrun`: this module, not a second copy with
                                                               # its own CONFIG (that copy took CONFIG from the environment only)
    if CONFIG not in CONFIGS: raise SystemExit('--config=' + '|'.join(CONFIGS))
    if goldens and CONFIG == 'exact': raise SystemExit('make goldens: expected files come from the reference (--config=reference), not from the working tree\'s exact build')
    only = next((a.split('=', 1)[1] for a in flags if a.startswith('--prog=')), None)
    cfg = config()
    if '--calibrate' in flags: reference.require(); calibrate(cfg); return 0
    tests = manifest() + (fix_manifest(FIX) if FIX else [])
    natskip = [t for t in tests if t.native]           # lane 6.G: run by the host runner (tools/port/hosttest.py) only
    tests = [t for t in tests if not t.native]
    mb = next((a.split('=', 1)[1] for a in flags if a.startswith('--mutate-branches=')), None)
    if mb:
        if not args: raise SystemExit('--mutate-branches=FUNC: name the tests')
        unknown = [a for a in args if a not in {t.name for t in tests}]
        if unknown: raise SystemExit('--mutate-branches: unknown test(s) %s (names of tests/manifest.txt)' % ' '.join(unknown))
        if IMPL and goldens: raise SystemExit('--impl=c: no goldens')
        return run_branch_mutation([t for t in tests if t.name in args], cfg, only, mb)
    if '--mutate' in flags:
        if args: tests = [t for t in tests if t.name in args]
        return run_mutation(tests, cfg, only)
    if args:
        unknown = set(args) - {t.name for t in tests}
        if unknown: raise SystemExit('unknown test(s): ' + ' '.join(sorted(unknown)))
        sel = [t for t in tests if t.name in args]
        # an integration test that takes a file of another test's run directory (setup=build/test/<PROG>/run/<NAME>/...)
        # that is not there yet (a fresh worktree: cine1 needs chars1's CHARS) brings that test along; run_jobs waits for
        # it, the serial order runs it first (CODE.1 before CODE.2, then manifest order)
        while True:
            have = {t.name for t in sel}; more = []
            for t in sel:
                for e in (str(t.opt['setup']).split(',') if t.opt.get('setup') not in (None, True) else []):
                    m = re.match(r'build/test/(CODE[12])/run/([^/]+)/', e.split('>')[0])
                    if m and not os.path.exists(os.path.join(ROOT, troot_path(e.split('>')[0]))):
                        p = next((x for x in tests if x.name.upper() == m.group(2).upper()), None)
                        if p is not None and p.name not in have and p not in more:
                            print('%s needs %s (its setup file %s is missing): %s is run as well' % (t.name, p.name, e.split('>')[0], p.name)); more.append(p)
            if not more: break
            sel += more
        tests = [t for t in tests if t in sel]
    elif '--all' not in flags: tests = [t for t in tests if t.slow == ('--slow' in flags)]
    if goldens and CONFIG == 'phase3' and not args:   # `make goldens CONFIG=phase3` without T=: every modular-only test that
        tests = [t for t in manifest() if t.modonly]     # can run on the phase 3 build (the others are skipped with the reason)
    elif goldens and CONFIG in MOD:
        bad = [t.name for t in tests if not t.modonly]
        if not args or bad: raise SystemExit('goldens from the modular build: only for tests marked modular-only, named on the command line%s' % (
            (' (not modular-only: %s)' % ' '.join(bad[:10])) if args and bad else ''))
    reference.require()                                  # data stub sizes and contents, goldens: the reference's
    for p in ('CODE.1', 'CODE.2'):
        if not os.path.exists(os.path.join(bdir(p), 'link', 'CODE.MAP')): raise SystemExit('%s missing: run %s first' % (os.path.relpath(bdir(p), ROOT), MAKE[CONFIG]))
    if FIX: fixes.require(os.path.dirname(bdir('CODE.1')), FIX, 'the FIX build')
    t0 = time.time(); res = {}; skipped = []; modskip = []; plan = []; p3skip = []
    for prog in ('CODE.1', 'CODE.2'):
        if only and prog != only: continue
        mine = [t for t in tests if prog in t.progs]
        if CONFIG not in MOD:
            modskip += [(t, prog) for t in mine if t.modonly]; mine = [t for t in mine if not t.modonly]
        if CONFIG == 'phase3':                           # the present tests against the phase 3 build: a test that links a
            for t in list(mine):                         # file or names a function made in phase 4 cannot run there
                why = phase3_unlinkable(t, prog)
                if why: p3skip.append((t, prog, why)); mine.remove(t)
        for t in mine:
            if t.data and not cfg['GAMEDIR']: skipped.append((t, prog))
        mine = [t for t in mine if not (t.data and not cfg['GAMEDIR'])]
        for t in mine: t.want_cover = '--cover' in flags
        plan.append((prog, [t for t in mine if not t.program], [t for t in mine if t.program]))
    hints = load_hints(); tm = {}
    if JOBS <= 1:                                        # one after the other, in manifest order
        for prog, unit, integ in plan:
            if unit:
                t_ = {}
                for n, v in run_unit(unit, prog, cfg, verbose, times=t_).items(): res[n, prog] = v
                tm.update({(n, prog): v for n, v in t_.items()})
            for t in integ:
                import relink; t1 = time.time(); res[t.name, prog] = relink.run_test(t, prog, cfg); tm[t.name, prog] = time.time() - t1
    else: res = run_jobs(plan, cfg, verbose, hints, tm)
    save_hints(hints, tm)
    if cache.enabled() and sum(cache.stats().values()): print('tool cache (build/cache, CACHE=0 to bypass): %(hit)d runs taken from it, %(miss)d run, %(skip)d not cacheable' % cache.stats())
    print()
    bad = 0; counts = {}; verdicts = {}; skips = ow2_skips() if OW2 else {}
    fexp = fixes.expectations(FIX) if FIX else {}        # phase 6: tests/fix-expect.txt, the tests that pin a switched defect
    for n, p in fexp:
        if n not in {t.name for t in manifest()}: raise SystemExit('tests/fix-expect.txt: no test %s in the manifest' % n)
    for n, p in skips:
        if n not in {t.name for t in manifest()}: raise SystemExit('tests/ow2-skip.txt: no test %s in the manifest' % n)
    for t in tests:
        for prog in t.progs:
            if (t.name, prog) not in res: continue
            txt, problems = res[t.name, prog]; exp = expected_path(t, prog); status = 'ok'
            if txt is None: status = 'FAIL'
            elif goldens:
                if problems or not finished(txt) or txt.rstrip().splitlines()[-1] != 'PASSED':
                    status = 'FAIL'; problems = problems + ['not PASSED: no expected file written']
                else:
                    os.makedirs(os.path.dirname(exp), exist_ok=True)
                    open(exp, 'w').write(header(t, prog) + '\n'.join(body(txt)) + '\n'); status = 'written'
            else:
                if problems: status = 'FAIL'
                elif not os.path.exists(exp): status = 'NO-EXPECTED'; problems = ['no expected file %s (make goldens)' % os.path.relpath(exp, ROOT)]
                else:
                    a, b = body(open(exp).read()), body(txt)
                    if t.verdict: a, b = a[-1:], b[-1:]
                    if a != b:
                        status = 'DIFF'; diff = [k for k in range(max(len(a), len(b))) if (a[k] if k < len(a) else None) != (b[k] if k < len(b) else None)]
                        problems = ['%d lines differ, first at line %d' % (len(diff), diff[0] + 1)]
                        if verbose:
                            for k in diff[:10]: problems.append('  expected: %s\n      got: %s' % (a[k] if k < len(a) else '(none)', b[k] if k < len(b) else '(none)'))
                    elif b[-1:] != ['PASSED']: status = 'FAIL'; problems = ['last line is not PASSED']
                if OW2 and (t.name, prog) in skips and not (t.name, prog) in fexp:
                    if status == 'ok': status = 'FAIL'; problems = ['listed in tests/ow2-skip.txt but passes: remove the line']
                    elif status == 'DIFF': status = 'SKIP-OW2'; problems = ['tests/ow2-skip.txt: ' + skips[t.name, prog]] + problems[:1]
            if (t.name, prog) in fexp:
                status, note = fixes.judge(status, (t.name, prog), fexp)
                problems = [note] + problems[:1]
            counts[status] = counts.get(status, 0) + 1; verdicts[t.name, prog] = status
            if status not in ('ok', 'written', 'SKIP-OW2', 'FIX-DIFF', 'FIX-FAIL'): bad += 1
            print('%-12s %-8s %s%s' % (status, t.name, prog, ('  ' + '; '.join(problems)) if problems else ''))
    for t, prog in skipped:
        print('%-12s %-8s %s  needs the game files: set GAMEDIR in build.cfg [tests]' % ('SKIPPED', t.name, prog)); counts['SKIPPED'] = counts.get('SKIPPED', 0) + 1
    for t, prog, why in p3skip:
        print('%-12s %-8s %s  not in the phase 3 build: %s' % ('SKIPPED', t.name, prog, why)); counts['SKIPPED phase 4 only'] = counts.get('SKIPPED phase 4 only', 0) + 1
    for t, prog in modskip:
        print('%-12s %-8s %s  modular-only: its targets do not exist in the %s configuration (run it with CONFIG=modular)' % ('SKIPPED', t.name, prog, CONFIG))
        counts['SKIPPED modular-only'] = counts.get('SKIPPED modular-only', 0) + 1
    for t in natskip:
        for prog in t.progs:
            if only and prog != only: continue
            print('%-12s %-8s %s  native: its targets exist in the native builds only (make test HOST=1, make sdl-test)' % ('SKIPPED', t.name, prog))
            counts['SKIPPED native'] = counts.get('SKIPPED native', 0) + 1
    record(verdicts, tests)
    for t in tests:                                    # twin differences: the two expected files of a twin test
        if t.twin and not goldens and all(os.path.exists(expected_path(t, p)) for p in t.progs):
            a, b = body(open(expected_path(t, 'CODE.1')).read()), body(open(expected_path(t, 'CODE.2')).read())
            n = sum(1 for k in range(max(len(a), len(b))) if (a[k:k + 1]) != (b[k:k + 1]))
            if verbose or n: print('twin %-8s CODE.1 / CODE.2 expected files differ in %d lines' % (t.name, n))
    print('\n%s (%s) in %.0f s: %s' % ('goldens' if goldens else 'tests', CONFIG + (' OW2' if OW2 else '') + (' FIX=' + fixes.tag(FIX) if FIX else '') + (' IMPL=' + IMPL if IMPL else '') + (' PERTURB=' + PERTURB if PERTURB else ''), time.time() - t0, ', '.join('%d %s' % (v, k) for k, v in sorted(counts.items()))))
    return 1 if bad else 0

if __name__ == '__main__': sys.exit(main())
