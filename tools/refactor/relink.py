#!/usr/bin/env python3
"""Integration runs of the RELINKED game (docs/REFACTOR.md, section 5.6): manifest entries with SOURCE `program`.

The relinked program is every object of the exact build in its link order (build/<PROG>/link/LINK.LNK) with the
modules named by `replace=` taken out and the test-side `fakes=` (tests/fake/...: C files compiled with the
program's own compiler, -3s -s, assembler files with WASM 10.0a) linked in at the place of the first replaced
module; the original `main` stays.  It is bound with the game's DOS/4GW Professional loader, copied as RELINK.EXE
into a fresh copy of GAMEDIR (build/test/<PROG>/run/<NAME>; the game files are only read from GAMEDIR) and started
by the test launcher tests/launch/launch.asm, which owns the configuration block, in headless DOSBox-X with the game
CD image GAMEISO mounted as E: (the copy's INFO.DAT is pointed at E:).
Options (besides those of tools/refactor/testrun.py):
  replace=M,...   modules taken out             fakes=F,...   test-side files linked in their place
  backend=fake    the fake platform backend (docs/REFACTOR.md 6.4, step 3.1): every file of src/platform/fake/ whose
                  @modular region names the program replaces the DOS file named on its line `backend fake: replaces
                  src/...` and is linked first among the fakes (compiled from the working tree in every configuration)
  script=F        tests/F copied as SCRIPT.TXT (the fakes' input script, tests/fake/script/script.h)
  block=O:V,...   configuration block bytes for LAUNCH.BLK (O hex offset, V hex byte; default: all zero)
  setup=A>B,...   before the run copy file A of the run directory (or tests/A when it starts with tests/) to B
  clear=F,...     delete F from the run directory before the run (e.g. CHARS)
  freeze          the launcher pins the BIOS tick (0040:006C = 0, IRQ0 masked)
  exit=XX         the expected exit code (hex) - a property
  files=F,...     files of the run directory whose size and CRC-32 are reported (missing: a failure)
  same=A=B,...    the property that files A and B of the run directory are identical (A=B@X: from byte X (hex) on)
  cmp=A=B,...     the same comparison, reported but not a property (a known difference is characterised)
  report=F,...    text files of the run directory copied into the result (FAKE.LOG always)
  runs=N          run N times (fresh copy each time) and require identical results: the determinism proof; with
                  testrun.py -j the runs go side by side, run k < N-1 in build/test/<PROG>/run/<NAME>.<k> (removed
                  afterwards), the last one in run/<NAME>, where other tests' setup= find its files (not for `serial`)
With testrun.py --mutate-branches=F (a mutant of an integration test): the object that holds F is copied into the work
directory, its k-th conditional jump inverted, and linked there instead of the build's (testrun.mutate_copy).
With testrun.py --perturb=N (`make test PERTURB=N`, the layout-independence gate) two perturbation objects
(tools/build.py perturb_sources) are linked into the relinked program: one ahead of the game's first object, one in the
data spine (tools/build.py perturb_positions); the result must not change.
The result text is made on the host: exit code, the reported files, the CRC lines, PASSED / FAILED.
Scripts and fakes are translated back to the original names (testrun.original_names); in the script every symbol
of RELINK.MAP becomes @<object>:<offset> (script_text).  With `testrun.py --cover` each test gets one more run with
COVER.LST (write_cover_list): the C functions that ran go to build/test/<PROG>/cover/<NAME>.txt (coverage.py).
After the runs the copied game files are removed from the run directory (trim); what the run wrote stays."""
import sys, os, re, shutil, time, zlib, struct
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build, dos, testrun

TESTS = testrun.TESTS

def lst(t, k): return [x for x in str(t.opt.get(k, '')).split(',') if x and x is not True] if t.opt.get(k) not in (None, True) else []

def build_program(t, prog, cfg):
    """compile the fakes, assemble the launcher, link the relinked program; returns its work directory"""
    P = build.PROGRAMS[prog]; D = testrun.PDIR[prog]
    d = os.path.join(testrun.TROOT(), D, 'relink', t.name.upper()); os.makedirs(os.path.join(d, 'INC'), exist_ok=True)
    for f in os.listdir(d):
        if f.endswith(('.OBJ', '.EXE', '.LOG', '.COM', '.MAP')) or f in ('PERTA.C', 'PERTB.C'): os.remove(os.path.join(d, f))
    testrun.copy_headers(prog, os.path.join(d, 'INC'))
    for dp, dn, fn in os.walk(os.path.join(TESTS, 'fake')):                    # tests/fake/<topic>/*.h
        for f in fn:
            if f.endswith('.h'): shutil.copy(os.path.join(dp, f), os.path.join(d, 'INC', f.upper()))
    define = '-dTEST_CODE%s' % prog[-1]; cmds = []; fake_objs = []
    cdef = define + (' -drand=rng_next -dsrand=rng_seed' if testrun.CONFIG in testrun.MOD else '')   # step 3.4: the modular game seeds through rng_seed
    if testrun.CONFIG in testrun.MOD: cdef += ' -dTEST_MODULAR'   # step 3.7: the fakes see the configuration as the unit drivers do (testrun.py)
    asm10 = 'E:\\BIN\\' if prog == 'CODE.1' else ''
    be = backend(t, prog)
    for item in [f for f, r in be] + lst(t, 'fakes'):
        base = os.path.splitext(os.path.basename(item))[0].upper()[:8]
        if base + '.OBJ' in fake_objs: base = (os.path.basename(os.path.dirname(item))[:3] + base)[:8].upper()
        src = testrun.original_names(item, fake_text(item, prog), prog)
        if testrun.CONFIG == 'phase3' and not item.endswith('.asm'): src = testrun.PHASE3_LINE + src   # phase4-rules 2b
        open(os.path.join(d, base + ('.ASM' if item.endswith('.asm') else '.C')), 'w').write(src)
        if item.endswith('.asm'):
            cmds += (['set PATH=E:\\BIN'] if asm10 else []) + ['wasm -3p -mf %s %s.ASM > %s.LOG' % (define, base, base)] + (['set PATH=C:\\BIN'] if asm10 else [])
        else:
            cmds.append('wcc386 -3s -s -w3 %s -i=D:\\INC %s.C > %s.LOG' % (cdef, base, base))
        fake_objs.append(base + '.OBJ')
    shutil.copy(os.path.join(TESTS, 'launch', 'launch.asm'), os.path.join(d, 'LAUNCH.ASM'))
    cmds += ['set PATH=%sBIN' % ('E:\\' if asm10 else 'C:\\'), 'wasm LAUNCH.ASM > LAUNCHA.LOG', 'wlink format dos com name LAUNCH file LAUNCH > LAUNCHL.LOG', 'set PATH=C:\\BIN']
    replace = replaced_objects(t, prog, be)
    states = {}                            # step 3.10: the objects that define state objects -> a generated equivalent with member labels
    if testrun.CONFIG in testrun.MOD and testrun.state_objects(prog):
        for o, f in testrun.phase3_objects(prog):
            pub = testrun.names(os.path.join(testrun.bdir(prog), 'cc', o.upper() + '.OBJ'))[0] & set(testrun.state_objects(prog))
            if pub:
                n = 'STATE%d' % len(states); states[o.upper() + '.OBJ'] = n + '.OBJ'
                open(os.path.join(d, n + '.ASM'), 'w').write(testrun.state_asm(prog, [x for x in testrun.state_objects(prog) if x in pub], bss=True))
                cmds += (['set PATH=E:\\BIN'] if asm10 else []) + ['wasm -3p -mf %s.ASM > %s.LOG' % (n, n)] + (['set PATH=C:\\BIN'] if asm10 else [])
    lines = []; placed = False; lnk = os.path.join(testrun.bdir(prog), 'link', 'LINK.LNK')
    # lane 4.A1: the build no longer links xib.asm (an empty paragraph-aligned XIB segment, a layout stand-in).  It was
    # also the first object to name XIB, ahead of the fakes; a fake that puts an initialiser into XI (fake/script/cover.asm)
    # would now open XI before the library's start-up objects declare XIB, XI, XIE in that order, and WLINK would place
    # the table's begin marker behind its entries.  A generated object declares the three (empty, word-aligned as the
    # library's) ahead of the fakes when the build's link has no XIB.OBJ
    xiord = not any(re.match(r'file XIB\.OBJ$', l.strip(), re.I) for l in open(lnk))
    if xiord:
        open(os.path.join(d, 'XIORD.ASM'), 'w').write('.386p\nDGROUP group XIB,XI,XIE\nXIB segment word public use32 \'DATA\'\nXIB ends\n'
            'XI segment word public use32 \'DATA\'\nXI ends\nXIE segment word public use32 \'DATA\'\nXIE ends\nend\n')
        cmds += (['set PATH=E:\\BIN'] if asm10 else []) + ['wasm -3p -mf XIORD.ASM > XIORD.LOG'] + (['set PATH=C:\\BIN'] if asm10 else [])
    for l in open(lnk):
        l = l.rstrip('\r\n'); m = re.match(r'file (\S+)$', l)
        if m and m.group(1) in replace:
            if not placed: lines += ['file ' + f for f in fake_objs]; placed = True
            continue
        if m and m.group(1) in states: lines.append('file ' + states[m.group(1)]); continue   # the same uninitialised object, with labels
        if m and getattr(t, 'mutate', None) and m.group(1).upper() == (getattr(t, 'mutate_obj', None) or '').upper():
            # testrun.py --mutate-branches: this object mutated, a copy in the work directory linked in its place
            shutil.copy(os.path.join(testrun.bdir(prog), 'link', m.group(1)), os.path.join(d, m.group(1)))
            testrun.mutate_copy(t, os.path.join(d, m.group(1)))
            lines.append('file ' + m.group(1)); continue
        if m: l = 'file F:\\' + m.group(1)
        if l.startswith('option stub='): l = 'option stub=F:\\STUB.EXE'
        lines.append(l.replace('option map', 'option map=RELINK.MAP'))
    if len(replace) != sum(1 for l in open(lnk) if re.match(r'file (\S+)', l) and l.split()[1] in replace):
        raise SystemExit('%s: replace= names a module that is not in the link' % t.name)
    lines = [l for l in lines if not l.startswith('name ')] + ['name RELINK']
    if xiord: k = next(i for i, l in enumerate(lines) if l.startswith('file ')); lines.insert(k + 1, 'file XIORD.OBJ')
    if testrun.PERTURB:                    # the layout-independence gate (testrun.perturb_files): one object ahead of the game's first
        fl = [k for k, l in enumerate(lines) if l.startswith('file ')]          # object (behind the library's istable), one in the data spine
        for p in testrun.perturb_files(d, testrun.PERTURB): cmds.insert(0, 'wcc386 -3s -s -w0 %s.C > %s.LOG' % (p, p))
        pa, pb = build.perturb_positions([lines[k].split(None, 1)[1] for k in fl], testrun.PDIR[prog])
        lines.insert(fl[pb] + 1, 'file PERTB.OBJ'); lines.insert(fl[pa] + 1, 'file PERTA.OBJ')
    libs = ['3CSDL.B', '3CSDL.A', 'CLIB3S.LIB'] if prog == 'CODE.1' and not testrun.OW2 else ['CLIB3S.LIB']   # what the fakes use beyond the game's own library objects
    for k, l in enumerate(libs):
        if l in cfg: shutil.copy(cfg[l], os.path.join(d, 'CLIBP%d.LIB' % k)); lines.append('library CLIBP%d.LIB' % k)
        else: lines.append('library C:\\LIB386\\DOS\\' + l)
    open(os.path.join(d, 'RELINK.LNK'), 'w').write('\r\n'.join(lines) + '\r\n')
    cmds.append('wlink @RELINK.LNK > LINK.LOG')
    mounts = [('f', os.path.join(testrun.bdir(prog), 'link'), '')] + ([('e', cfg[build.ASM], '')] if asm10 else [])
    dt = (testrun.native_session(cfg, prog, d, cmds, mounts) if testrun.OW2 else testrun.session(cfg, prog, d, cmds, 120, mounts)).dt
    exe = os.path.join(d, 'RELINK.EXE'); bad = testrun.logs(d)
    if not os.path.exists(exe) or not os.path.exists(os.path.join(d, 'LAUNCH.COM')):
        return None, ['relink failed'] + bad[:10]
    testrun.bind(exe, cfg)
    return d, ['build %.1f s' % dt] + [b for b in bad if 'W1027' not in b][:6]

def replaced_objects(t, prog, be=None):
    """the object file names (X.OBJ) of the build's link that the test takes out: replace= and the fake backend"""
    be = backend(t, prog) if be is None else be
    return {o.upper() + '.OBJ' for item in lst(t, 'replace') + [r for f, r in be] for o, m in testrun.link_objects(item, prog, replacing=True)}

def linked_objects(t, prog):
    """the paths of the build's objects the relinked game of t links (LINK.LNK without the replaced ones; the state
    objects' definitions included, though generated anew: they hold no code)"""
    rep = replaced_objects(t, prog); ld = os.path.join(testrun.bdir(prog), 'link')
    return [os.path.join(ld, m.group(1)) for m in (re.match(r'file (\S+)$', l.rstrip('\r\n')) for l in open(os.path.join(ld, 'LINK.LNK'))) if m and m.group(1) not in rep]

def backend(t, prog):
    """[(fake file, the DOS file it replaces)] of the fake platform backend for prog (manifest `backend=fake`): the files
    of src/platform/fake/ whose @modular region names the program, in name order"""
    v = t.opt.get('backend')
    if v in (None, True): return []
    if v != 'fake': raise SystemExit('%s: backend=%s: only backend=fake exists' % (t.name, v))
    import fragments
    out = []
    for f in sorted(os.listdir(os.path.join(ROOT, 'src', 'platform', 'fake'))):
        rel = 'src/platform/fake/' + f
        if not f.endswith(('.c', '.asm')) or testrun.PDIR[prog] not in fragments.file_progs(rel): continue
        m = re.search(r'backend fake: replaces (src/\S+)', fragments.read(os.path.join(ROOT, rel)))
        if not m: raise SystemExit('%s: no line "backend fake: replaces src/..."' % rel)
        if testrun.CONFIG == 'reference':
            import reference; tree = reference.SRC
        else: tree = testrun.tree_root()
        if not os.path.exists(os.path.join(tree, m.group(1))): continue   # lane 4.V2: the DOS file is younger than the
        # configuration's tag (src/platform/common/keyev.c, phase 4): nothing to replace there, its fake is not linked
        out.append((rel, m.group(1)))
    return out

def fake_text(item, prog):
    """the text of a fake: a src/ file as the modular build sees it for prog (its regions of the program), else tests/<item>"""
    if item.startswith('src/'):
        import fragments
        return fragments.modular_text(testrun.PDIR[prog], item)
    return open(os.path.join(TESTS, item), errors='replace').read()

def relink_map(d):
    """{symbol: (LE object, offset)} of the relinked program (RELINK.MAP)"""
    out = {}
    for l in open(os.path.join(d, 'RELINK.MAP'), errors='replace'):
        m = re.match(r'(000[123]):([0-9a-f]{8})[*+]?\s+(\S+)', l)
        if m: out[m.group(3)] = (int(m.group(1)), int(m.group(2), 16))
    # step 3.10: an original global that is a member of a state object is named by the script as before; it lies at the
    # object + the member's offset (link/modular/statemap.txt)
    for p in ('CODE1', 'CODE2'):
        for old, (obj, off, z) in testrun.state_map('CODE.' + p[-1]).items():
            if obj in out and old not in out: out[old] = (out[obj][0], out[obj][1] + off)
    return out

def script_text(t, prog, d):
    """the test's script as the fakes read it: names translated back to the original ones (names/*.csv), every
    token that is a symbol of RELINK.MAP replaced by @<object>:<offset>, an `anchor` line first (the offsets of
    fk_anchor and fk_clock, from which tests/fake/script/script.c finds the run-time base of the code and data objects)"""
    rel = t.opt['script']; txt = testrun.original_names(rel, open(os.path.join(TESTS, rel)).read(), prog)
    mp = relink_map(d); out = []
    for l in txt.splitlines():
        if l.lstrip().startswith('#'): out.append(l); continue
        w = l.split()
        if len(w) > 1 and w[0] == 'call' and w[1] in ('load', 'save', 'savelevel', 'dump', 'exit'): out.append(l); continue
        out.append(re.sub(r'(?<![@\w])[A-Za-z_]\w*', lambda m: '@%d:%x' % mp[m.group(0)] if m.group(0) in mp and l.split()[0] != m.group(0) else m.group(0), l))
    return 'anchor @1:%x @2:%x\n' % (mp['fk_anchor'][1], mp['fk_clock'][1]) + '\n'.join(out) + '\n'

def write_cover_list(prog, d, run):
    """COVER.LST for the executed-function coverage (tests/fake/script/script.c): the code offsets of the game's C functions
    (names/<PROG>.csv kind func) in the relinked program, those the fakes define excluded"""
    import names
    mp = relink_map(d); fns = {r['original'] for r in names.load(testrun.PDIR[prog]) if r['kind'] == 'func'}
    fake = set()
    for f in os.listdir(d):
        if f.endswith('.C'): fake |= testrun.defined_in_source(open(os.path.join(d, f), errors='replace').read())
    offs = sorted({mp[n][1] for n in fns if n in mp and mp[n][0] == 1 and n not in fake})
    open(os.path.join(run, 'COVER.LST'), 'w').write('anchor %x %d\n' % (mp['fk_anchor'][1], len(offs)) + ''.join('%x\n' % o for o in offs))

def covered(prog, d, run):
    """names of the functions COVER.TXT says ran"""
    p = os.path.join(run, 'COVER.TXT')
    if not os.path.exists(p): return None
    back = {o: n for n, (s, o) in relink_map(d).items() if s == 1}
    return sorted(back.get(int(x, 16), '?%s' % x) for x in open(p).read().split())

def run_dir(t, prog, k=None):
    """build/test/<PROG>/run/<NAME> (k: the directory of a run that goes beside the last one, NAME.k)"""
    return os.path.join(testrun.TROOT(), testrun.PDIR[prog], 'run', t.name.upper() + ('.%d' % k if k is not None else ''))

def prepare_run(t, prog, cfg, d, k, run=None):
    run = run or run_dir(t, prog)
    if os.path.exists(run): shutil.rmtree(run)
    shutil.copytree(cfg['GAMEDIR'], run)
    for f in ('RELINK.EXE', 'LAUNCH.COM'): shutil.copy(os.path.join(d, f), os.path.join(run, f))
    p = os.path.join(run, 'SOUND.CFG')                      # no sound device
    if os.path.exists(p):
        b = bytearray(open(p, 'rb').read()); b[8:10] = b'\x71\x00'; b[20:22] = b'\x00\x00'; open(p, 'wb').write(b)
    p = os.path.join(run, 'INFO.DAT')                       # the CD path on E:
    if os.path.exists(p):
        b = bytearray(open(p, 'rb').read()); i = b.find(b':\\')
        if i > 0: b[i - 1] = ord('E'); open(p, 'wb').write(b)
    blk = bytearray(256)
    for e in lst(t, 'block'):
        o, v = e.split(':'); blk[int(o, 16)] = int(v, 16)
    if lst(t, 'block'): open(os.path.join(run, 'LAUNCH.BLK'), 'wb').write(blk)
    if t.opt.get('script') not in (None, True):
        open(os.path.join(run, 'SCRIPT.TXT'), 'w').write(script_text(t, prog, d))
    if getattr(t, 'cover', False): write_cover_list(prog, d, run)
    for f in lst(t, 'clear'):
        if os.path.exists(os.path.join(run, f)): os.remove(os.path.join(run, f))
    for e in lst(t, 'setup'):
        a, b = e.split('>')
        if testrun.OW2 and a.startswith('build/test/'): a = os.path.relpath(testrun.TROOT(), ROOT) + a[len('build/test'):]   # another test's run of this configuration
        src = os.path.join(ROOT, a) if a.startswith(('tests/', 'build/')) else os.path.join(run, a)
        if not os.path.exists(src): raise SystemExit('%s: setup file %s missing (made by another test?)' % (t.name, a))
        os.makedirs(os.path.dirname(os.path.join(run, b)), exist_ok=True); shutil.copy(src, os.path.join(run, b))
    return run

def same_but_data(a, b):
    """two results equal except the CRC of the whole data segment, which holds the fakes' own data (the coverage
    run's tables) and heap addresses"""
    f = lambda r: [re.sub(r'data crc [0-9a-f]+', 'data crc -', l) for l in r]
    return f(a) == f(b)

def trim(prog, cfg, t):
    """remove the copied game files from the run directory (about 20 MB); what the run wrote stays (other tests
    take WORK files from it)"""
    run = run_dir(t, prog)
    for f in os.listdir(cfg['GAMEDIR']):
        p = os.path.join(run, f)
        if os.path.isfile(p) and os.path.isfile(os.path.join(cfg['GAMEDIR'], f)) and f.upper() not in ('CHARS',) and \
           os.path.getsize(p) == os.path.getsize(os.path.join(cfg['GAMEDIR'], f)) and os.path.getsize(p) > 4096: os.remove(p)

def one_run(t, prog, cfg, d, k, cover=False, run=None):
    t.cover = cover
    run = prepare_run(t, prog, cfg, d, k, run)
    cmds = ['LAUNCH RELINK.EXE%s > OUT.TXT' % (' T' if 'freeze' in t.opt else '')]
    pre = ['set PATH=Z:\\;Z:\\SYSTEM;Z:\\BIN;Z:\\DOS'] + ['imgmount e "%s" -t iso > MOUNTE.LOG' % os.path.abspath(cfg['GAMEISO'])] if cfg['GAMEISO'] else []
    t0 = time.time(); dos.run(cfg[build.PROGRAMS[prog]['cc']], run, pre + cmds, name='RUN', timeout=t.timeout); dt = time.time() - (dos.started() or t0)
    out = []; ok = True
    txt = open(os.path.join(run, 'OUT.TXT'), errors='replace').read() if os.path.exists(os.path.join(run, 'OUT.TXT')) else ''
    m = re.search(r'exit=([0-9a-f]{2})', txt); code = m.group(1) if m else None
    out.append('exit=%s' % (code or 'none (killed after %d s)' % t.timeout))
    if t.opt.get('exit') not in (None, True) and code != t.opt['exit'].lower(): ok = False; out.append('property failed: exit code %s, expected %s' % (code, t.opt['exit']))
    for f in ['FAKE.LOG'] + lst(t, 'report'):
        p = os.path.join(run, f)
        if os.path.exists(p):
            for l in open(p, errors='replace').read().splitlines(): out.append('%s: %s' % (f.lower(), l.rstrip()))
    for f in lst(t, 'files'):
        p = os.path.join(run, f)
        if os.path.exists(p): b = open(p, 'rb').read(); out.append('file %s bytes=%d crc=%08x' % (f, len(b), zlib.crc32(b)))
        else: ok = False; out.append('property failed: no file %s' % f)
    for e in lst(t, 'same') + ['?' + x for x in lst(t, 'cmp')]:   # A=B[@hex]: identical from byte hex on; cmp: reported only
        info = e.startswith('?'); a, b = e.lstrip('?').split('='); b, _, skip = b.partition('@'); skip = int(skip or '0', 16)
        pa, pb = os.path.join(run, a), os.path.join(run, b)
        da = open(pa, 'rb').read() if os.path.exists(pa) else None; db = open(pb, 'rb').read() if os.path.exists(pb) else None
        eq = da is not None and db is not None and da[skip:] == db[skip:]
        diff = '' if eq or da is None or db is None else ' (sizes %d / %d; first differing offsets %s)' % (len(da), len(db), ', '.join(
            '%x' % k for k in [k for k in range(skip, min(len(da), len(db))) if da[k] != db[k]][:8]))
        out.append('same %s %s%s: %s%s' % (a, b, ' from byte %x' % skip if skip else '', 'yes' if eq else 'NO', diff))
        if not eq and not info: ok = False
    return layout_free(out, d), ok, dt

def layout_free(lines, d):
    """the result lines without what depends on where the linker put things (phase 3: the modular build and the
    reference link the same code at other addresses): a script address @<object>:<offset> (the script's own
    translation of a symbol, echoed by the fakes' log) becomes the symbol of RELINK.MAP it falls in (+offset), and
    the CRC of the game's whole data segment, which holds code and constant pointers and heap addresses, is not
    part of the result (`data crc -`; the party, flag, palette, file and page CRCs stay)"""
    import bisect
    mp = relink_map(d); objs = {}; so = {x for p in ('CODE.1', 'CODE.2') for x in testrun.state_objects(p)}
    for n, (o, off) in mp.items():
        # a state object is named by its members (step 3.10); Open Watcom 2's wlink adds markers of the initialiser
        # tables (_Start_XI, _End_YI, ...) that may share an address with a game object: never a name for it
        if n not in so and not re.fullmatch(r'_(Start|End)_[XY][IB]?\w*', n): objs.setdefault(o, []).append((off, n))
    for o in objs: objs[o].sort()
    keys = {o: [a for a, n in v] for o, v in objs.items()}
    def sym(m):
        o, off = int(m.group(1)), int(m.group(2), 16)
        k = bisect.bisect_right(keys.get(o, []), off) - 1
        if k < 0: return m.group(0)
        a, n = objs[o][k]
        return n if a == off else '%s+%x' % (n, off - a)
    return [re.sub(r'data crc [0-9a-f]+', 'data crc -', re.sub(r'@([123]):([0-9a-f]+)\b', sym, l)) for l in lines]

def run_test(t, prog, cfg):
    if not cfg['GAMEDIR']: return None, ['needs GAMEDIR']
    for e in lst(t, 'setup'):                     # a file another test makes: missing when that test failed - this one fails
        a = e.split('>')[0]
        if testrun.OW2 and a.startswith('build/test/'): a = os.path.relpath(testrun.TROOT(), ROOT) + a[len('build/test'):]
        if a.startswith('build/') and not os.path.exists(os.path.join(ROOT, a)): return None, ['setup file %s missing (made by another test, which failed?)' % a]
    d, notes = build_program(t, prog, cfg)
    if not d: return None, notes
    print('  %s %s: relinked (%s)' % (prog, t.name, notes[0]))
    results = []; ok = True; times = []; n = int(t.opt.get('runs', 1))
    if n > 1 and testrun.JOBS > 1 and not t.serial:          # -j: the runs side by side, each in a directory of its own
        rs = dos.parallel([(lambda k=k: one_run(t, prog, cfg, d, k, run=None if k == n - 1 else run_dir(t, prog, k))) for k in range(n)])
        for k in range(n - 1):
            if os.path.isdir(run_dir(t, prog, k)): shutil.rmtree(run_dir(t, prog, k))
    else: rs = [one_run(t, prog, cfg, d, k) for k in range(n)]
    for out, o, dt in rs: results.append(out); ok &= o; times.append(dt)
    print('  %s %s: %d run(s), %s s' % (prog, t.name, len(results), ', '.join('%.1f' % x for x in times)))
    text = results[0]
    if len(results) > 1:
        same = all(r == results[0] for r in results)
        text = text + ['runs: %d, identical results: %s' % (len(results), 'yes' if same else 'NO')]
        if not same:
            ok = False
            for r in results[1:]:
                for a, b in zip(results[0], r):
                    if a != b: text.append('  run 1: %s\n  run n: %s' % (a, b)); break
    if getattr(t, 'want_cover', False):                     # one more run with the coverage armed: same result, functions that ran
        t0 = time.time(); out, o, dt = one_run(t, prog, cfg, d, 9, cover=True)
        names_ = covered(prog, d, run_dir(t, prog))
        cd = os.path.join(testrun.TROOT(), testrun.PDIR[prog], 'cover'); os.makedirs(cd, exist_ok=True)
        if names_ is not None: open(os.path.join(cd, t.name + '.txt'), 'w').write(''.join(n + '\n' for n in names_))
        print('  %s %s: coverage run %.1f s: %s functions ran; result %s the first run\'s' % (prog, t.name, dt,
              'no COVER.TXT:' if names_ is None else len(names_), 'equal to' if same_but_data(out, results[0]) else 'DIFFERENT from'))
        t.cover_result = (names_, same_but_data(out, results[0]), dt)
    trim(prog, cfg, t)
    res = '\n'.join(text + ['PASSED' if ok else 'FAILED']) + '\n'
    open(os.path.join(testrun.TROOT(), testrun.PDIR[prog], 'run', t.name.upper() + '.TXT'), 'w').write(res)
    return res, []
