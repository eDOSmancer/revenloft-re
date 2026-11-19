#!/usr/bin/env python3
"""Build CODE.1 and CODE.2 from the sources with the original Watcom tools and compare their SHA-1 with expected.sha1.

usage: tools/build.py [CODE.1|CODE.2|all] [--config exact|modular]

Two configurations over the same sources (README.md "Two build configurations"; tools/fragments.py):
  exact    (default) every original module put together from its fragments, linked in the original order
           (link/<PROG>/order.txt): the byte-identical programs, build/CODE.1, build/CODE.2;
  modular  every source file of src/ its own object, linked in the order of link/modular/<PROG>/order.txt:
           build/modular/CODE.1, build/modular/CODE.2 (gate b against the reference: make).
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
import dos, omflib, names, fragments

PROGRAMS = {'CODE.1': dict(dir='CODE1', cc='WATCOM95', link='WATCOM95'),
            'CODE.2': dict(dir='CODE2', cc='WATCOM10A', link='WATCOM10A')}
ASM = 'WATCOM10A'                 # WASM is taken from the 10.0a installation for both programs
STUB_SIZE = 0x1EB8                # size of the stub the original was linked behind (see README, "The loader")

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

def compile_c(cfg, prog, name, flags, work, text, inc_key):
    """wcc386 <flags> -i=D:\\INC NAME.C in a fresh DOSBox-X (the result of one module depends on the compiler's run-time
    environment, see README "Caveats"; each compile therefore gets its own emulator run, as the sources were matched)."""
    N = name.upper(); watcom = cfg[PROGRAMS[prog]['cc']]; obj = os.path.join(work, N + '.OBJ')
    h = hashlib.sha1(text + flags.encode() + watcom.encode() + inc_key)
    if stamp_ok(obj, h.hexdigest()): return obj
    for f in (obj, obj + '.stamp'):
        if os.path.exists(f): os.remove(f)
    open(os.path.join(work, N + '.C'), 'wb').write(text)
    dos.run(watcom, work, ['wcc386 %s -i=D:\\INC %s.C > %s.LOG' % (flags, N, N)], name=N, timeout=120)
    if not os.path.exists(obj):
        log = os.path.join(work, N + '.LOG')
        raise SystemExit('%s: compile failed\n%s' % (name, open(log, errors='replace').read() if os.path.exists(log) else '(no output)'))
    open(obj + '.stamp', 'w').write(h.hexdigest())
    return obj

def assemble(cfg, prog, files, work):
    """wasm <options> NAME.ASM for every (name, options, text), all in one DOSBox-X run"""
    watcom = cfg[ASM]; todo = []
    for name, opts, text in files:
        N = name.upper(); obj = os.path.join(work, N + '.OBJ')
        key = hashlib.sha1(text + watcom.encode() + opts.encode()).hexdigest()
        if stamp_ok(obj, key): continue
        for f in (obj, obj + '.stamp'):
            if os.path.exists(f): os.remove(f)
        open(os.path.join(work, N + '.ASM'), 'wb').write(text); todo.append((name, N, obj, key, opts))
    if todo:
        dos.run(watcom, work, ['wasm %s %s.ASM > %s.LOG' % (opts, N, N) for _, N, _, _, opts in todo], name='WASM', timeout=300)
    for name, N, obj, key, opts in todo:
        log = open(os.path.join(work, N + '.LOG'), errors='replace').read() if os.path.exists(os.path.join(work, N + '.LOG')) else '(no output)'
        if not os.path.exists(obj) or ' 0 errors' not in log: raise SystemExit('%s.asm: assembly failed\n%s' % (name, log[-2000:]))
        open(obj + '.stamp', 'w').write(key)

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

def build(prog, cfg, config='exact'):
    d = PROGRAMS[prog]['dir']; out_dir = os.path.join(ROOT, 'build') if config == 'exact' else os.path.join(ROOT, 'build', 'modular')
    work = os.path.join(out_dir, d); cc = os.path.join(work, 'cc'); lk = os.path.join(work, 'link')
    for p in (cc, lk, os.path.join(cc, 'INC')): os.makedirs(p, exist_ok=True)
    tr = names.translator(d); hs = names.headers(); inc = hashlib.sha1()
    for f in sorted(os.listdir(os.path.join(ROOT, 'include'))):
        text = names.read(os.path.join(ROOT, 'include', f))
        if d in hs.get(f, ()): text = tr('include/' + f, text)                  # headers the program does not include: as they are
        open(os.path.join(cc, 'INC', f), 'wb').write(text.encode('latin-1')); inc.update(f.encode() + b'\0' + text.encode('latin-1'))
    if config == 'exact':
        pieces = [(k, n, n, a) for k, n, a in order(prog)]
        text = lambda kind, obj, what: source(prog, kind, what, tr)
    else:
        pieces = [(k, o, w, a) if k == 'lib' else (k, o, w, a) for k, o, w, a in modular_order(prog)]
        text = lambda kind, obj, what: tr(what, fragments.modular_text(d, what)).encode('latin-1')
    files = []; objects = []
    assemble(cfg, prog, [(o, a, text(k, o, w)) for k, o, w, a in pieces if k == 'asm'], cc)
    libs = {}
    for kind, name, what, arg in pieces:
        N = name.upper() + '.OBJ'
        if kind == 'c': shutil.copy(compile_c(cfg, prog, name, arg, cc, text(kind, name, what), inc.digest()), os.path.join(lk, N))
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
    open(os.path.join(lk, 'OBJECTS.TXT'), 'w').write('# the game\'s objects of this link: object, kind, source files (tools/build.py)\n' + '\n'.join(objects) + '\n')
    opts = [l.strip() for l in open(os.path.join(ROOT, 'link', d, 'options.lnk')) if l.strip() and not l.startswith('#')]
    write_stub(os.path.join(lk, 'STUB.EXE'))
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
        print('%s  %s  %d bytes  modular (gate b against the reference: make)' % (hashlib.sha1(image).hexdigest(), prog, len(image)))
        return not bad
    rows = [(int(r['addr'], 16), int(r['byte'], 16)) for r in csv.DictReader(open(os.path.join(ROOT, 'link', d, 'alignfix.csv')))]
    image = patch(image, len(loader), rows)
    out = os.path.join(ROOT, 'build', prog); open(out, 'wb').write(image)
    sha = hashlib.sha1(image).hexdigest(); ok = sha == want[prog] and not bad
    allowed = allow_entries()
    print('%s  %s  %d bytes  %s' % (sha, prog, len(image), 'OK' if sha == want[prog] else 'MISMATCH (expected %s)%s' % (want[prog],
          '; expected while link/modular/allow.txt has entries (%d): not a failure' % allowed if allowed else '')))
    return ok or (allowed and not bad)

def allow_entries():
    """the number of entries of the allow-list link/modular/allow.txt (phase 3: function bodies changed on purpose)"""
    p = os.path.join(ROOT, 'link', 'modular', 'allow.txt')
    return sum(1 for l in open(p) if l.split('#')[0].strip()) if os.path.exists(p) else 0

if __name__ == '__main__':
    args = sys.argv[1:]; conf = 'exact'
    if '--config' in args: i = args.index('--config'); conf = args[i + 1]; del args[i:i + 2]
    if conf not in ('exact', 'modular'): raise SystemExit('--config exact|modular')
    which = next((a for a in args if not a.startswith('--')), 'all')
    if not fragments.check(quiet=True): raise SystemExit('fragments: the markers and the fragment lists disagree (tools/fragments.py lists)')
    cfg = config(); ok = True
    for p in (['CODE.1', 'CODE.2'] if which == 'all' else [which]): ok &= build(p, cfg, conf)
    sys.exit(0 if ok else 1)
