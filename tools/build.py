#!/usr/bin/env python3
"""Build CODE.1 and CODE.2 from the sources with the original Watcom tools and compare their SHA-1 with expected.sha1.

usage: tools/build.py [CODE.1|CODE.2|all] [--config exact|modular] [--impl c[:OBJ,...]] [--perturb N] [--cc ow2] [-j N]

  -j N     (`make J=N`) up to N compiles at once (each still in its own fresh DOSBox-X, in the same work directory,
           with the same command line as one after the other; default 1).  The objects are those of a serial build.
  CACHE=0  (environment) do not use the object cache build/cache/product (tools/cache.py): by default a compile or
           assembly whose source text, options, headers (all of include/, as the stamps) and tool files are those of
           an earlier compile in any configuration (modular, PERTURB, IMPL=c, exact) takes that compile's object.

Two configurations over the same sources (README.md "Two build configurations"; tools/fragments.py):
  exact    (default) every original module put together from its fragments, linked in the original order
           (link/<PROG>/order.txt): the byte-identical programs, build/CODE.1, build/CODE.2;
  modular  every source file of src/ its own object, linked in the order of link/modular/<PROG>/order.txt:
           build/modular/CODE.1, build/modular/CODE.2 (gate b against the reference: make).
  --impl c  (modular only; `make IMPL=c`) the configuration with the C references of
           assembler routines (docs/refactor/phase3-rules.md, "C references of assembler routines"): the `cref` lines
           of link/modular/<PROG>/order.txt (all of them, or only the objects named after `c:`) are compiled and
           linked, and each assembler object is assembled with the routines they define renamed to NAME_asm and the
           local data labels they use made public; output build/modular-c/ (link/IMPL.TXT says what was replaced).
           Without --impl the `cref` lines are ignored.
  --perturb N  (modular only; `make PERTURB=N`) the same link with two perturbation objects (perturb_sources below),
           output build/modular-pN (or modular-c-pN): gate b must hold on it as well - the gate does not rest on the layout.
  --fix SPEC  (modular only; `make FIX=B144,...` / `FIX=all`, phase 6, docs/REFACTOR.md 6.7 "Status: 6.A") the fixes of
           original defects named in SPEC turned on (tools/fixes.py: the build's copy of include/fixes.h): build/modular-fix
           (with --cc ow2 build/ow2-fix); no gate b / b4 (the fixed functions differ from the reference by definition).
  --cc ow2  (modular only; `make OW2=1`) the same sources and per-file options compiled, assembled and linked with Open
           Watcom 2's native tools (tools/ow2.py; docs/REFACTOR.md 5.10 gate e, step 1), its C library searched in place
           of the original library modules of order.txt, the DOS/4GW Professional loader bound as before: build/ow2/.
           Gates a / b / b4 compare with the original compilers' output and do not apply to it; the test suite does.
From phase 3 on the modular configuration is the product and the reference is the exact build of tag phase2
(tools/refactor/reference.py runs this script in an export of the tag).  The exact configuration of the working tree
stays buildable as a diagnostic: once a function body differs from the reference (link/modular/allow.txt has an
entry) its SHA-1 cannot match, and a mismatch is reported but no longer fails the build.

Per program (link/<PROG>/order.txt lists every object in link order):
  0. each module's source is put together in the work directory: its fragments (link/exact/<PROG>/<module>.lst, else
     src/<PROG>/<module>.c|.asm) concatenated, every name translated back to its original through the symbol
     database names/<PROG>.csv (tools/names.py); the headers of include/ the same way;
  1. wcc386 compiles each C module (CODE.1: Watcom 9.5b, CODE.2: 10.0a), one DOSBox-X run per file;
  2. WASM (10.0a) assembles the .asm files;
  3. the C library modules are copied out of the installation's .LIB files;
  4. WLINK (CODE.1: 9.5, CODE.2: 10.0a) links all objects in the listed order (link/<PROG>/options.lnk) behind a
     placeholder stub;
  5. the placeholder stub is replaced by the DOS/4GW Professional loader (what 4GWBIND did);
  6. the bytes of link/<PROG>/alignfix.csv are patched in;
  7. SHA-1 of the result (build/<PROG>) against expected.sha1.
Configuration: build.cfg, each entry overridable by an environment variable of the same name.
"""
import sys, os, re, csv, hashlib, shutil, struct, configparser
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import dos, omflib, names, fragments, cache, ow2, fixes
JOBS = 1                          # -j N: compiles at once (precompile)
CC = None                         # --cc ow2 (`make OW2=1`): the modular configuration built with Open Watcom 2 (tools/ow2.py)
FIX = []                          # --fix SPEC (`make FIX=...`, phase 6): the switches turned on in the build's copy of include/fixes.h (tools/fixes.py)
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import objdiff

PROGRAMS = {'CODE.1': dict(dir='CODE1', cc='WATCOM95', link='WATCOM95'),
            'CODE.2': dict(dir='CODE2', cc='WATCOM10A', link='WATCOM10A')}
ASM = 'WATCOM10A'                 # WASM is taken from the 10.0a installation for both programs
STUB_SIZE = 0x1EB8                # size of the stub the original was linked behind (see README, "The loader")

# The layout-independence gate (docs/refactor/phase3-rules.md section 4): perturbation objects linked FIRST (ahead of
# every game object, behind the library's istable: everything behind them moves, and so do the stack and the heap) and
# in the MIDDLE of the data spine (the distances between unrelated objects change).  `make PERTURB=N` builds the product
# so (build/modular-pN) and runs gate b on it; `make test PERTURB=N` (tools/refactor/testrun.py --perturb) links them
# into every test program and relinked game.  Sizes per variant: (_DATA bytes, _BSS bytes, CONST bytes, code terms)
# for A and B, odd, so that every alignment behind them changes too.
PERTURB_SIZES = {'1': ((301, 517, 37, 5), (203, 389, 19, 3)), '2': ((1023, 4093, 61, 9), (77, 2051, 7, 1))}

def perturb_sources(variant):
    """[('PERTA', C text), ('PERTB', C text)]: initialised data (a non-zero pattern), uninitialised data, a constant and
    a little code"""
    if variant not in PERTURB_SIZES: raise SystemExit('PERTURB=%s: one of %s' % (variant, ', '.join(sorted(PERTURB_SIZES))))
    out = []
    for k, (nd, nb, nc, ni) in zip('ab', PERTURB_SIZES[variant]):
        pat = ','.join(str((x * 73 + 41 + ord(k)) & 0xff or 1) for x in range(nd))
        out.append(('PERT' + k.upper(), ('/* generated by tools/build.py (PERTURB=%s): data, a constant and code that move what is linked behind them */\n'
               'unsigned char t_perturb_%s_data[%d] = { %s };\nunsigned char t_perturb_%s_bss[%d];\nconst char t_perturb_%s_const[] = "%s";\n'
               'int t_perturb_%s_code(int x) { return %s t_perturb_%s_data[x & 7] + t_perturb_%s_bss[x & 3] + t_perturb_%s_const[x & 3]; }\n') % (
               variant, k, nd, pat, k, nb, k, 'P' * (nc - 1), k, ''.join('x * %d + ' % (j + 3) for j in range(ni)), k, k, k)))
    return out

def perturb_positions(files, prog_dir):
    """indices into the link's file list after which PERTA and PERTB go: behind the first file (the library's istable),
    and behind file n // 6 (in the data spine of both programs' modular links) or the next file after which no pair of
    link/modular/adjacent.txt (objects the original reads across at run time: they must stay where they are) is cut
    apart; the objects of the pairs come from the map of the unperturbed modular build"""
    n = len(files); base = [os.path.basename(f.replace('\\', '/')).upper() for f in files]; forbidden = set()
    mp = os.path.join(ROOT, 'build', 'modular', prog_dir, 'link', 'CODE.MAP')
    if os.path.exists(mp):
        sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor')); import lediff
        where = {nm: m.upper() + '.OBJ' for seg, off, nm, m in lediff.readmap(mp)}
        for f, g, d in lediff.read_adjacent(os.path.join(ROOT, 'link', 'modular', 'adjacent.txt'), prog_dir):
            if where.get(f) in base and where.get(g) in base:
                i, j = sorted((base.index(where[f]), base.index(where[g])))
                forbidden |= set(range(i, j))
    pb = max(1, n // 6)
    while pb in forbidden and pb + 1 < n: pb += 1
    return 0, pb

def config():
    cp = configparser.ConfigParser(); cp.optionxform = str
    cp.read(os.path.join(ROOT, 'build.cfg'))
    c = {k: os.environ.get(k, v) for k, v in cp['paths'].items()}
    c = {k: os.path.expanduser(os.path.expandvars(v)) for k, v in c.items()}
    return {k: v if os.path.isabs(v) else os.path.join(ROOT, v) for k, v in c.items()}   # relative: to the repository root

def order(prog):
    out = []
    for l in open(os.path.join(ROOT, 'link', PROGRAMS[prog]['dir'], 'order.txt')):
        l = l.split('#')[0].strip()
        if not l: continue
        kind, name, *rest = l.split(None, 2)
        out.append((kind, name, rest[0] if rest else ''))
    return out

def stamp_ok(path, key):
    return os.path.exists(path) and os.path.exists(path + '.stamp') and open(path + '.stamp').read() == key

def source(prog, kind, name, tr):
    """the text the tool gets for a module: its fragments concatenated, names translated back to the original ones"""
    return ''.join(tr(f, t) for f, t in names.pieces(PROGRAMS[prog]['dir'], name)).encode('latin-1')

def modular_order(prog):
    """[(kind, object, source path or library, options)] of link/modular/<PROG>/order.txt"""
    out = []; seen = set()
    for l in open(os.path.join(ROOT, 'link', 'modular', PROGRAMS[prog]['dir'], 'order.txt')):
        l = l.split('#')[0].strip()
        if not l: continue
        kind, obj, what, *rest = l.split(None, 3)
        if not re.fullmatch(r'[a-z_][a-z0-9_]{0,7}', obj) or obj in seen: raise SystemExit('link/modular order.txt: bad or repeated object name %s' % obj)
        seen.add(obj); out.append((kind, obj, what, rest[0] if rest else ''))
    return out

def impl_selection(impl):
    """--impl / IMPL: None (the assembler everywhere), or the set of `cref` objects to take (empty set: all of them)"""
    if not impl: return None
    kind, _, objs = impl.partition(':')
    if kind != 'c': raise SystemExit('--impl c[:OBJ,...] (IMPL=c): unknown implementation %r' % impl)
    return {o for o in objs.split(',') if o}

def omf_names(path):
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

def asm_for_impl(text, crefs):
    """the assembler text of one object for the IMPL=c configuration: every routine a C reference defines is renamed
    NAME_asm (label and public line; it stays in the image, public, so that the extents of its neighbours do not
    change) and every local data label a C reference uses is made public.  crefs: {cref object: (publics, externals)}.
    Returns (text, {cref object: [renamed]}, [exported])."""
    t = text.decode('latin-1')
    labels = set(re.findall(r'^([A-Za-z_$?@][\w$?@]*):', t, re.M)); data = set(re.findall(r'^([A-Za-z_$?@][\w$?@]*)\s+label\s', t, re.M | re.I))
    pubs = {x.lower() for x in re.findall(r'^\s*public\s+(\S+)', t, re.M | re.I)}
    renamed = {o: sorted(labels & pub) for o, (pub, ext) in crefs.items()}; ren = set().union(*renamed.values()) if renamed else set()
    exported = sorted({n for o, (pub, ext) in crefs.items() for n in ext if n in data and n.lower() not in pubs})
    for n in sorted(ren):
        t = re.sub(r'^%s:' % re.escape(n), n + '_asm:', t, flags=re.M)
        t = re.sub(r'^(\s*public\s+)%s\s*$' % re.escape(n), r'\g<1>%s_asm' % n, t, flags=re.M | re.I)
        if re.search(r'(?<![\w$?@])%s(?![\w$?@])' % re.escape(n), re.sub(r';[^\n]*', '', t)):
            raise SystemExit('IMPL=c: %s is still referenced inside its assembler file after the rename (a local caller): '
                             'replace the caller too or keep %s in assembler' % (n, n))
    if exported:
        k = t.rfind('\nend'); t = t[:k + 1] + ''.join('public %s\n' % n for n in exported) + t[k + 1:]
    return t.encode('latin-1'), {o: v for o, v in renamed.items() if v}, exported

def compile_c(cfg, prog, name, flags, work, text, inc_key):
    """wcc386 <flags> -i=D:\\INC NAME.C in a fresh DOSBox-X (the result of one module depends on the compiler's run-time
    environment, see README "Caveats"; each compile therefore gets its own emulator run, as the sources were matched)."""
    N = name.upper(); watcom = cfg[PROGRAMS[prog]['cc']]; obj = os.path.join(work, N + '.OBJ')
    if CC == 'ow2': return compile_ow2(name, flags, work, text, inc_key)
    h = hashlib.sha1(text + flags.encode() + watcom.encode() + inc_key)
    if stamp_ok(obj, h.hexdigest()): return obj
    for f in (obj, obj + '.stamp'):
        if os.path.exists(f): os.remove(f)
    open(os.path.join(work, N + '.C'), 'wb').write(text)
    key = hashlib.sha1(('cc\0%s\0%s\0' % (h.hexdigest(), cache.fingerprint(watcom))).encode()).hexdigest()   # the stamp + the tool's files
    if cache.enabled() and cache.fetch('product', key, work, [N + '.OBJ', N + '.LOG']):
        open(obj + '.stamp', 'w').write(h.hexdigest()); return obj
    dos.run(watcom, work, ['wcc386 %s -i=D:\\INC %s.C > %s.LOG' % (flags, N, N)], name=N, timeout=120)
    if not os.path.exists(obj):
        log = os.path.join(work, N + '.LOG')
        raise SystemExit('%s: compile failed\n%s' % (name, open(log, errors='replace').read() if os.path.exists(log) else '(no output)'))
    open(obj + '.stamp', 'w').write(h.hexdigest())
    if cache.enabled(): cache.store('product', key, work, [N + '.OBJ', N + '.LOG'])
    return obj

def compile_ow2(name, flags, work, text, inc_key):
    """--cc ow2: the native Open Watcom 2 wcc386 with the file's options (tools/ow2.py adds -bt=dos -zp1)"""
    N = name.upper(); obj = os.path.join(work, N + '.OBJ')
    h = hashlib.sha1(b'ow2\0' + text + flags.encode() + ow2.tool('wcc386').encode() + str(os.path.getmtime(ow2.tool('wcc386'))).encode() + inc_key)
    if stamp_ok(obj, h.hexdigest()): return obj
    for f in (obj, obj + '.stamp'):
        if os.path.exists(f): os.remove(f)
    open(os.path.join(work, N + '.C'), 'wb').write(text)
    rc = ow2.cc(flags.split(), N + '.C', N + '.OBJ', work, os.path.join(work, N + '.LOG'), inc=[os.path.join(work, 'INC')])
    if rc != 0 or not os.path.exists(obj):
        raise SystemExit('%s: compile failed (Open Watcom 2)\n%s' % (name, open(os.path.join(work, N + '.LOG'), errors='replace').read()))
    open(obj + '.stamp', 'w').write(h.hexdigest())
    return obj

def precompile(cfg, prog, todo, work, inc_key):
    """-j N: compile_c for every (name, flags, text) of todo, N at a time (the build's loop then finds them stamped)"""
    if JOBS <= 1 or len(todo) < 2: return
    import concurrent.futures
    with concurrent.futures.ThreadPoolExecutor(JOBS) as ex:
        for f in [ex.submit(compile_c, cfg, prog, n, a, work, t, inc_key) for n, a, t in todo]: f.result()

def assemble(cfg, prog, files, work):
    """wasm <options> NAME.ASM for every (name, options, text), all in one DOSBox-X run"""
    watcom = cfg[ASM]; todo = []
    if CC == 'ow2':                              # --cc ow2: Open Watcom 2's wasm on the host
        for name, opts, text in files:
            N = name.upper(); obj = os.path.join(work, N + '.OBJ'); open(os.path.join(work, N + '.ASM'), 'wb').write(text)
            rc = ow2.wasm(opts.split(), N + '.ASM', N + '.OBJ', work, os.path.join(work, N + '.LOG'))
            if rc != 0 or not os.path.exists(obj): raise SystemExit('%s.asm: assembly failed (Open Watcom 2)\n%s' % (name, open(os.path.join(work, N + '.LOG'), errors='replace').read()[-2000:]))
        return
    for name, opts, text in files:
        N = name.upper(); obj = os.path.join(work, N + '.OBJ')
        key = hashlib.sha1(text + watcom.encode() + opts.encode()).hexdigest()
        if stamp_ok(obj, key): continue
        for f in (obj, obj + '.stamp'):
            if os.path.exists(f): os.remove(f)
        open(os.path.join(work, N + '.ASM'), 'wb').write(text)
        ck = hashlib.sha1(('asm\0%s\0%s\0%s\0' % (key, N, cache.fingerprint(watcom))).encode()).hexdigest()
        if cache.enabled() and cache.fetch('product', ck, work, [N + '.OBJ', N + '.LOG']): open(obj + '.stamp', 'w').write(key); continue
        todo.append((name, N, obj, key, opts))
    if todo:
        dos.run(watcom, work, ['wasm %s %s.ASM > %s.LOG' % (opts, N, N) for _, N, _, _, opts in todo], name='WASM', timeout=300)
    for name, N, obj, key, opts in todo:
        log = open(os.path.join(work, N + '.LOG'), errors='replace').read() if os.path.exists(os.path.join(work, N + '.LOG')) else '(no output)'
        if not os.path.exists(obj) or ' 0 errors' not in log: raise SystemExit('%s.asm: assembly failed\n%s' % (name, log[-2000:]))
        open(obj + '.stamp', 'w').write(key)
        if cache.enabled(): cache.store('product', hashlib.sha1(('asm\0%s\0%s\0%s\0' % (key, N, cache.fingerprint(watcom))).encode()).hexdigest(), work, [N + '.OBJ', N + '.LOG'])

def libpath(cfg, prog, lib):
    if lib in cfg: return cfg[lib]
    return os.path.join(cfg[PROGRAMS[prog]['link']], 'LIB386', 'DOS', lib)

def write_stub(path):
    """a DOS MZ program of STUB_SIZE bytes; only its size reaches the linked image (the LE header's page offset)"""
    h = bytearray(STUB_SIZE)
    struct.pack_into('<2s13H', h, 0, b'MZ', STUB_SIZE % 512, (STUB_SIZE + 511) // 512, 0, 4, 0, 0xffff, 0, 0xb8, 0, 0, 0, 0x40, 0)
    h[0x40:0x45] = bytes([0xb8, 0x01, 0x4c, 0xcd, 0x21])
    open(path, 'wb').write(h)

def patch(image, le, rows):
    """rows: (linear address, byte) -> patched into the pages of the LE image whose header is at offset le"""
    g = lambda o: struct.unpack_from('<I', image, le + o)[0]
    npages, pagesize, lastpage, objtab, nobj = g(0x14), g(0x28), g(0x2c), g(0x40), g(0x44)
    page0 = len(image) - ((npages - 1) * pagesize + lastpage)
    out = bytearray(image)
    for addr, byte in rows:
        for i in range(nobj):
            vsize, base, flags, pidx, pcount, _ = struct.unpack_from('<6I', image, le + objtab + 24 * i)
            if base <= addr < base + vsize: out[page0 + (pidx - 1) * pagesize + addr - base] = byte; break
        else: raise SystemExit('alignfix: address %08x is in no object' % addr)
    return bytes(out)

def out_dir_of(config='exact', impl=None, perturb=None):
    """build/ (exact), build/modular[-c][-pN], build/ow2 (--cc ow2), build/modular-fix / build/ow2-fix (--fix)"""
    if config == 'exact': return os.path.join(ROOT, 'build')
    if CC == 'ow2': return os.path.join(ROOT, 'build', 'ow2' + fixes.suffix(FIX))
    return os.path.join(ROOT, 'build', ('modular' if impl is None else 'modular-c') + ('-p' + perturb if perturb else '') + fixes.suffix(FIX))

def build(prog, cfg, config='exact', impl=None, perturb=None):
    d = PROGRAMS[prog]['dir']; out_dir = out_dir_of(config, impl, perturb)
    work = os.path.join(out_dir, d); cc = os.path.join(work, 'cc'); lk = os.path.join(work, 'link')
    for p in (cc, lk, os.path.join(cc, 'INC')): os.makedirs(p, exist_ok=True)
    fixes.stamp(out_dir, FIX)
    tr = names.translator(d); hs = names.headers(); inc = hashlib.sha1()
    for f in sorted(os.listdir(os.path.join(ROOT, 'include'))):
        text = names.read(os.path.join(ROOT, 'include', f))
        if d in hs.get(f, ()): text = tr('include/' + f, text)                  # headers the program does not include: as they are
        if f == 'fixes.h' and FIX: text = fixes.header_text(text, FIX)          # phase 6: the switches of --fix on
        open(os.path.join(cc, 'INC', f), 'wb').write(text.encode('latin-1')); inc.update(f.encode() + b'\0' + text.encode('latin-1'))
    if config == 'exact':
        pieces = [(k, n, n, a) for k, n, a in order(prog)]
        text = lambda kind, obj, what: source(prog, kind, what, tr)
    else:
        pieces = [(k, o, w, a) for k, o, w, a in modular_order(prog)
                  if k != 'cref' or (impl is not None and (not impl or o in impl))]       # cref: only in the IMPL=c configuration
        if CC == 'ow2': pieces = [x for x in pieces if x[0] != 'lib']         # Open Watcom 2's C library is searched instead
        text = lambda kind, obj, what: tr(what, fragments.modular_text(d, what)).encode('latin-1')
    files = []; objects = []; crefs = {}
    precompile(cfg, prog, [(n, a, text(k, n, w)) for k, n, w, a in pieces if k == 'cref'], cc, inc.digest())
    for kind, name, what, arg in pieces:                       # the C references first: their names decide the assembler texts
        if kind == 'cref': crefs[name] = omf_names(compile_c(cfg, prog, name, arg, cc, text(kind, name, what), inc.digest()))
    asm = []; impl_lines = []
    for k, o, w, a in pieces:
        if k != 'asm': continue
        t = text(k, o, w)
        if crefs:
            t, ren, exp = asm_for_impl(t, crefs)
            impl_lines += ['%s %s %s' % (c, o, ' '.join(v)) for c, v in sorted(ren.items())] + (['- %s exported %s' % (o, ' '.join(exp))] if exp else [])
        asm.append((o, a, t))
    assemble(cfg, prog, asm, cc)
    precompile(cfg, prog, [(n, a, text(k, n, w)) for k, n, w, a in pieces if k == 'c'], cc, inc.digest())
    if impl is not None:
        open(os.path.join(lk, 'IMPL.TXT'), 'w').write('# IMPL=c (tools/build.py --impl): C reference object, assembler object, the routines it replaces there '
                                                      '(renamed NAME_asm in the assembler object); "-" lines: local data labels made public\n' + '\n'.join(impl_lines) + '\n')
    libs = {}
    for kind, name, what, arg in pieces:
        N = name.upper() + '.OBJ'
        if kind in ('c', 'cref'): shutil.copy(compile_c(cfg, prog, name, arg, cc, text(kind, name, what), inc.digest()), os.path.join(lk, N))
        elif kind == 'asm': shutil.copy(os.path.join(cc, N), os.path.join(lk, N))
        elif kind == 'lib':
            lib = arg if config == 'exact' else what
            if lib not in libs: libs[lib] = omflib.modules(libpath(cfg, prog, lib))
            if name.lower() not in libs[lib]: raise SystemExit('%s: no module %s' % (libpath(cfg, prog, lib), name))
            open(os.path.join(lk, N), 'wb').write(libs[lib][name.lower()])
        else: raise SystemExit('order.txt: unknown kind ' + kind)
        files.append(N)
        if kind != 'lib':
            src = [f for f, t in names.pieces(d, what)] if config == 'exact' else [what]
            objects.append('%s %s %s' % (name, kind, ' '.join(dict.fromkeys(src))))
    if perturb:                                  # the layout-independence gate: not game objects (not in OBJECTS.TXT)
        pa, pb = perturb_positions(files, d); per = []
        for n, t in perturb_sources(perturb): shutil.copy(compile_c(cfg, prog, n.lower(), '-3s -s -w0', cc, t.encode('latin-1'), b''), os.path.join(lk, n + '.OBJ')); per.append(n + '.OBJ')
        files.insert(pb + 1, per[1]); files.insert(pa + 1, per[0])
    open(os.path.join(lk, 'OBJECTS.TXT'), 'w').write('# the game\'s objects of this link: object, kind, source files (tools/build.py)\n' + '\n'.join(objects) + '\n')
    opts = [l.strip() for l in open(os.path.join(ROOT, 'link', d, 'options.lnk')) if l.strip() and not l.startswith('#')]
    write_stub(os.path.join(lk, 'STUB.EXE'))
    if CC == 'ow2': return link_ow2(prog, cfg, opts, files, lk, out_dir)
    with open(os.path.join(lk, 'LINK.LNK'), 'w') as f:
        f.write('\r\n'.join(opts + ['option stub=STUB.EXE', 'option map'] + ['file ' + n for n in files]) + '\r\n')
    for f in ('CODE.EXE', 'CODE.MAP', 'LINK.LOG'):
        if os.path.exists(os.path.join(lk, f)): os.remove(os.path.join(lk, f))
    dos.run(cfg[PROGRAMS[prog]['link']], lk, ['wlink @LINK.LNK > LINK.LOG'], name='LINK', timeout=300)
    exe = os.path.join(lk, 'CODE.EXE'); log = open(os.path.join(lk, 'LINK.LOG'), errors='replace').read() if os.path.exists(os.path.join(lk, 'LINK.LOG')) else ''
    bad = [l.strip() for l in log.splitlines() if 'rror' in l or 'arning' in l]
    for l in bad[:30]: print('  wlink: ' + l)
    if not os.path.exists(exe): raise SystemExit('%s: WLINK wrote no executable\n%s' % (prog, log[-2000:]))
    image = open(exe, 'rb').read(); le = struct.unpack_from('<I', image, 0x3c)[0]
    if le != STUB_SIZE or image[le:le + 2] != b'LE': raise SystemExit('%s: no LE header behind the stub' % prog)
    loader = open(cfg['LOADER'], 'rb').read()
    want = dict(l.split()[::-1] for l in open(os.path.join(ROOT, 'expected.sha1')) if l.strip())
    if hashlib.sha1(loader).hexdigest() != want['LOADER']: raise SystemExit('%s is not the expected loader (SHA-1 %s)' % (cfg['LOADER'], want['LOADER']))
    image = loader + image[le:]                                    # bind
    if config == 'modular':                      # no alignment bytes: they are pinned for the exact layout only
        out = os.path.join(out_dir, prog); open(out, 'wb').write(image)
        print('%s  %s  %d bytes  %s' % (hashlib.sha1(image).hexdigest(), prog, len(image), 'modular FIX=%s (fixes on: no gate b)' % fixes.tag(FIX) if FIX else 'modular (gate b against the reference: make)'))
        return not bad
    rows = [(int(r['addr'], 16), int(r['byte'], 16)) for r in csv.DictReader(open(os.path.join(ROOT, 'link', d, 'alignfix.csv')))]
    image = patch(image, len(loader), rows)
    out = os.path.join(ROOT, 'build', prog); open(out, 'wb').write(image)
    sha = hashlib.sha1(image).hexdigest(); ok = sha == want[prog] and not bad
    allowed = allow_entries()
    print('%s  %s  %d bytes  %s' % (sha, prog, len(image), 'OK' if sha == want[prog] else 'MISMATCH (expected %s)%s' % (want[prog],
          '; expected while link/modular/allow.txt has entries (%d): not a failure' % allowed if allowed else '')))
    return ok or (allowed and not bad)

def link_ow2(prog, cfg, opts, files, lk, out_dir):
    """--cc ow2: Open Watcom 2's wlink on the host, its clib3s.lib searched after the objects; LINK.LNK keeps the
    directives with the plain file names (the relinked game of the integration tests reads it: tools/refactor/relink.py)"""
    lines = opts + ['option stub=STUB.EXE', 'option map'] + ['file ' + n for n in files] + ['library CLIB3S.LIB']
    open(os.path.join(lk, 'LINK.LNK'), 'w').write('\r\n'.join(lines) + '\r\n')
    for f in ('CODE.EXE', 'CODE.MAP', 'LINK.LOG'):
        if os.path.exists(os.path.join(lk, f)): os.remove(os.path.join(lk, f))
    ow2.session(['wlink @LINK.LNK > LINK.LOG'], {'D': lk})
    exe = os.path.join(lk, 'CODE.EXE'); log = open(os.path.join(lk, 'LINK.LOG'), errors='replace').read() if os.path.exists(os.path.join(lk, 'LINK.LOG')) else ''
    bad = [l.strip() for l in log.splitlines() if re.search(r'\b(Error|Warning)!', l)]
    for l in bad[:30]: print('  wlink: ' + l)
    if not os.path.exists(exe): raise SystemExit('%s: wlink (Open Watcom 2) wrote no executable\n%s' % (prog, log[-2000:]))
    image = ow2.le_at(open(exe, 'rb').read(), STUB_SIZE); open(exe, 'wb').write(image); le = STUB_SIZE   # as the original's wlink lays it out
    loader = open(cfg['LOADER'], 'rb').read()
    want = dict(l.split()[::-1] for l in open(os.path.join(ROOT, 'expected.sha1')) if l.strip())
    if hashlib.sha1(loader).hexdigest() != want['LOADER']: raise SystemExit('%s is not the expected loader (SHA-1 %s)' % (cfg['LOADER'], want['LOADER']))
    image = loader + image[le:]                                    # bind (what 4GWBIND did)
    out = os.path.join(out_dir, prog); open(out, 'wb').write(image)
    print('%s  %s  %d bytes  Open Watcom 2%s (gate e: make test OW2=1)' % (hashlib.sha1(image).hexdigest(), prog, len(image), ' FIX=%s' % fixes.tag(FIX) if FIX else ''))
    return not bad

def allow_entries():
    """the number of entries of the allow-list link/modular/allow.txt (phase 3: function bodies changed on purpose)"""
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor')); import lediff        # with the phase 4 lists link/modular/phase4/
    return len(lediff.allow_entries(os.path.join(ROOT, 'link', 'modular', 'allow.txt')))

if __name__ == '__main__':
    args = sys.argv[1:]; conf = 'exact'; impl = ''; perturb = None
    if '-j' in args: i = args.index('-j'); JOBS = int(args[i + 1] or 1); del args[i:i + 2]
    if '--perturb' in args: i = args.index('--perturb'); perturb = args[i + 1] or None; del args[i:i + 2]
    if '--config' in args: i = args.index('--config'); conf = args[i + 1]; del args[i:i + 2]
    if '--impl' in args: i = args.index('--impl'); impl = args[i + 1]; del args[i:i + 2]
    if '--fix' in args: i = args.index('--fix'); FIX = fixes.parse(args[i + 1]); del args[i:i + 2]
    if FIX and (conf != 'modular' or impl or perturb): raise SystemExit('--fix: only with --config modular, without --impl / --perturb')
    if '--cc' in args:
        i = args.index('--cc'); CC = args[i + 1] or None; del args[i:i + 2]
        if CC not in (None, 'ow2'): raise SystemExit('--cc ow2')
        if CC and (conf != 'modular' or impl or perturb): raise SystemExit('--cc ow2: only with --config modular, without --impl / --perturb')
    if conf not in ('exact', 'modular'): raise SystemExit('--config exact|modular')
    impl = impl_selection(impl)
    if impl:                                                    # every named cref object is a line of one program at least
        known = {o for p in PROGRAMS for k, o, w, a in modular_order(p) if k == 'cref'}
        if impl - known: raise SystemExit('--impl c:%s: no such cref line in link/modular/*/order.txt' % ','.join(sorted(impl - known)))
    if impl is not None and conf != 'modular': raise SystemExit('--impl: only with --config modular')
    if perturb and conf != 'modular': raise SystemExit('--perturb: only with --config modular')
    which = next((a for a in args if not a.startswith('--')), 'all')
    if not fragments.check(quiet=True): raise SystemExit('fragments: the markers and the fragment lists disagree (tools/fragments.py lists)')
    cfg = config(); ok = True
    for p in (['CODE.1', 'CODE.2'] if which == 'all' else [which]): ok &= build(p, cfg, conf, impl, perturb)
    sys.exit(0 if ok else 1)
