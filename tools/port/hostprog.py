#!/usr/bin/env python3
"""Integration runs on the host (docs/REFACTOR.md 6.6 step 2, gate e; lane 5.C): the whole program of a manifest test
with SOURCE `program` and `backend=fake`, built natively with gcc -m32 and run natively against the same expected file
as tools/refactor/relink.py's run under DOSBox-X.  Called by tools/port/hosttest.py (`make test HOST=1`).

The program: every C object of the IMPL=c build (OBJECTS.TXT: kinds c and cref, in link order; the C references
replace the assembler routines), the text the modular build compiles (names translated back to the original ones,
as tools/port/hosttest.py does for a unit test), without
  - the objects the fake backend replaces (relink.replaced_objects: src/platform/fake files' `backend fake: replaces`),
  - the objects that define state objects (generated with a label per member, as testrun.state_asm / hosttest.py do),
  - the DOS backend's mouse callback stub (mouse_cb.c: machine code by nature; the host backend's mousecb.c delivers
    the event instead);
plus the fake backend and the test's fakes (C; fire.asm and cover.asm have host stand-ins in tools/port/host/fire.c),
the host backend (src/platform/host: VGA model, DOS file services, mouse callback), the DOS run-time stand-ins
(tools/port/host/dosshim.c) and the launcher (tools/port/host/launch.c: the configuration block, the exit code).  The
data of the assembler objects that are not built are blocks from the reference image (hosttest.Host.asm_blocks); a
function nothing defines is a stub that ends the run (exit 0x7e, its name on stderr): the AIL run-time, which the
game does not call with no sound device.  The game's main is renamed port_game_main (the launcher calls it).
The run: a fresh copy of GAMEDIR (build/port/host/<arch>/<PROG>/run/<NAME>), SOUND.CFG / INFO.DAT / LAUNCH.BLK /
SCRIPT.TXT / setup= / clear= as relink.prepare_run makes them, the CD (GAMEISO) extracted once to build/port/cd and
given as drive E: (PORT_DRIVE_E); the result text as relink.one_run makes it (exit code, FAKE.LOG, report= files,
files=, same= / cmp=), with RELINK.MAP written from the executable's symbol table (nm) so that the script's symbols
and the layout-free result lines resolve as under DOS."""
import os, re, sys, shutil, subprocess, zlib, time, filecmp
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import testrun as T, relink as R
PORT = os.path.join(ROOT, 'tools', 'port')
HOST_REPLACED = {'mousecbc': 'src/platform/host/mousecb.c'}        # DOS backend objects the host backend replaces
HOST_EXTRA = ['src/platform/host/mousecb.c']
HEAP_CALLS = ('malloc', 'free', 'calloc', 'realloc', 'strdup')       # lane 5.I: renamed to tools/port/host/heap.c's                         # host backend files compiled as game code

def cd_root():
    """the CD image's files, extracted once (build/port/cd): drive E: of the runs"""
    d = os.path.join(ROOT, 'build', 'port', 'cd'); mark = os.path.join(d, '.done')
    if os.path.exists(mark): return d
    cfg = T.config()
    if not cfg.get('GAMEISO'): return None
    os.makedirs(d, exist_ok=True)
    subprocess.run(['bsdtar', '-xf', cfg['GAMEISO'], '-C', d], check=True)
    for dp, dn, fn in os.walk(d):
        for f in fn: os.chmod(os.path.join(dp, f), 0o444)
    open(mark, 'w').write('extracted from GAMEISO by tools/port/hostprog.py\n')
    return d

def build(h, t, prog):
    """compile and link the host program of integration test t; returns (directory, notes) or (None, notes)"""
    P = T.PDIR[prog]; d = os.path.join(h.root, P, 'relink', t.name); log = []; notes = []
    if os.path.isdir(d): shutil.rmtree(d)
    os.makedirs(d)
    import hosttest as H
    objs = H.objects(prog); be = R.backend(t, prog)
    replaced = {o[:-4].lower() for o in R.replaced_objects(t, prog, be)}
    states = set(T.state_objects(prog)); smap = T.state_map(prog)
    units = []; asm = []; pubs = {}; fakes_at = None
    for o, (kind, src, opt) in objs.items():
        pubs[o] = T.names(os.path.join(T.bdir(prog), 'cc', o.upper() + '.OBJ'))[0]
        if o in replaced:
            if fakes_at is None: fakes_at = len(units)      # the fakes go where the first replaced module was (relink)
            continue
        if kind == 'asm': asm.append(o); continue
        if o in HOST_REPLACED: continue
        if pubs[o] & states: continue           # a state object's definitions file: generated below
        fn = 'g_%s.c' % o
        open(os.path.join(d, fn), 'w', encoding='latin-1').write(H.game_text(prog, src))
        extra = ['-Dmain=port_game_main'] if src.startswith('src/app/') else []
        units.append((fn, 'game', ' -j' in ' ' + opt, extra))
    for f in HOST_EXTRA:
        fn = 'h_%s' % os.path.basename(f)
        open(os.path.join(d, fn), 'w', encoding='latin-1').write(H.game_text(prog, f))
        units.append((fn, 'game', False, []))
    # the fakes: the fake backend first, then the test's (relink.build_program), at the place of the first replaced
    # module (a symbol both a fake and a later game object define: the first in link order, as WLINK takes it with its
    # warning W1027 - mouse_wait_release of CODE.1's fake mouse and src/engine/core/engwait.c); assembler fakes have
    # host stand-ins
    fk = []
    for item in [f for f, r in be] + R.lst(t, 'fakes'):
        if item.endswith('.asm'): continue
        base = 'f_' + os.path.splitext(os.path.basename(item))[0] + '.c'
        txt = T.original_names(item, R.fake_text(item, prog), prog)
        open(os.path.join(d, base), 'w', encoding='latin-1').write(txt)
        fk.append((base, 'fake', False, []))
    at = fakes_at if fakes_at is not None else len(units)
    units[at:at] = fk
    inc = h.headers(prog)
    for dp, dn, fn in os.walk(os.path.join(T.TESTS, 'fake')):                # tests/fake/<topic>/*.h
        for f in fn:
            # (lane 6.I: only when it differs - the tests of a -j run share the directory, a rewrite under a compile is a race)
            if f.endswith('.h') and not (os.path.exists(os.path.join(inc, f)) and filecmp.cmp(os.path.join(dp, f), os.path.join(inc, f), shallow=False)):
                shutil.copy(os.path.join(dp, f), os.path.join(inc, f))
    for f in ('fire.c', 'launch.c', 'heap.c'):
        units.append((os.path.join(PORT, 'host', f), 'port', False, []))
    ok = True; ofiles = []
    if h.m64: import sdlprog; sdlprog.STORAGE64.clear(); sdlprog.NATIVE64.clear()
    for fn, kind, signed, extra in units:
        src = fn if os.path.isabs(fn) else os.path.join(d, fn)
        o = os.path.join(d, os.path.splitext(os.path.basename(fn))[0] + '.o'); ofiles.append(o)
        if kind == 'game': fl = h.cflags(prog, True, signed) + extra + ['-fdata-sections']
        elif kind == 'fake': fl = h.cflags(prog, False) + ['-I', inc]
        else: fl = [h.m, '-std=gnu99', '-O1', '-w', '-fno-pie', '-I', os.path.join(PORT, 'include')]
        ok &= h.cc(fl, src, o, log)
        if ok and kind == 'game' and h.m64: ok &= h.twin64(prog, src, o, signed, log, extra + ['-fdata-sections'])   # lane 6.I
    hbo = h.backend_objects(log); sh = h.dosshim(log)
    if not ok or sh is None or hbo is None: return None, notes + log
    # lane 5.I: the heap of the DOS runs (tools/port/host/heap.c) for the game, the fakes and the library stand-ins;
    # the host backend, the launcher and the C library's own blocks keep the host's allocator
    shc = os.path.join(d, 'dosshim.o'); shutil.copy(sh, shc); sh = shc
    ren = sum((['--redefine-sym', '%s=port_heap_%s' % (n, n)] for n in HEAP_CALLS), [])
    for o, u in zip(ofiles + [sh], units + [(None, 'shim')]):
        if u[1] in ('game', 'fake', 'shim'):
            p = subprocess.run(['objcopy'] + ren + [o], capture_output=True, text=True)
            if p.returncode: return None, notes + log + ['objcopy %s: %s' % (os.path.basename(o), p.stderr.strip()[:200])]
    # the data of the assembler objects that are not built and the state objects; then what the link still misses
    have = set()
    for o in ofiles + hbo + [sh]: have |= H.nm(o)[0]
    ablocks, asmlabels = h.asm_blocks(prog, asm, pubs, have)
    st = [o for o in T.state_objects(prog) if o not in have]
    mi = T.mapinfo(prog); refmap = T.mapinfo(prog, T.reference.map_path(prog))
    exe = os.path.join(d, 'relink'); code, data = [], []
    l64 = h.link64(log)                         # lane 6.I: the 64-bit program's memory below 2 GB (tools/port/host/low64.c)
    if l64 is None: return None, notes + log
    for attempt in range(2):
        with open(os.path.join(d, 'STUBS.c'), 'w') as f:
            f.write('/* generated by tools/port/hostprog.py: what the host program does not define (a call ends the run) */\n'
                    'extern void port_unexpected(const char *name);\n')
            for n in code: f.write('void %s(void) { port_unexpected("%s"); }\n' % (n, n))
        with open(os.path.join(d, 'DATA.s'), 'w') as f:
            f.write('# generated by tools/port/hostprog.py\n.data\n')
            for n, z, b in data:
                b = b if b is not None else bytes(z)
                f.write('.section .data.%s,"aw"\n.globl %s\n%s:\n' % (n, n, n) + ''.join('    .byte %s\n' % ','.join(str(x) for x in b[k:k + 16]) for k in range(0, len(b), 16)))
            h.write_states(f, prog, st, set(), sections=True)
            h.write_asm_blocks(f, ablocks, sections=True)
            f.write('.section .note.GNU-stack,"",@progbits\n')
        ok &= h.cc([h.m, '-w', '-O1', '-fno-pie'], os.path.join(d, 'STUBS.c'), os.path.join(d, 'STUBS.o'), log)
        ok &= h.cc([h.m], os.path.join(d, 'DATA.s'), os.path.join(d, 'DATA.o'), log)
        if not ok: return None, notes + log
        # (lane 5.L: the second attempt writes the script again - the data stubs added change the distances' gaps)
        layout = data_layout(prog, d, [o for o, u in zip(ofiles, units) if u[1] == 'game'] + [os.path.join(d, 'DATA.o')], native=h.native64(prog))
        # lane 5.E: the program below 16 MB, as DOS/4GW loads it (hosttest.py: the unit tests the same)
        lk = ['gcc', h.m, '-no-pie', '-Wl,-Ttext-segment=0x400000'] + ofiles + [os.path.join(d, 'STUBS.o'), os.path.join(d, 'DATA.o')] + hbo + [sh, '-o', exe, '-lm',
              '-Wl,--allow-multiple-definition', '-Wl,-T,' + layout] + l64
        p = subprocess.run(lk, capture_output=True, text=True, errors='replace')
        if not p.returncode: break
        und = sorted(set(re.findall(r"undefined reference to `([^']+)'", p.stderr)))
        if attempt or not und:
            mult = sorted(set(re.findall(r"multiple definition of `([^']+)'", p.stderr)))
            return None, notes + ['link: ' + ('undefined: ' + ' '.join(und[:16]) if und else 'multiple: ' + ' '.join(mult[:16]) if mult else p.stderr.strip().splitlines()[-1][:300])]
        natd = {x: z_ for f_ in (h.fix or ()) for x, z_ in H.fixes.NATIVE_ONLY.get(f_, {}).get('data', {}).items()}
        for n in und:
            if n in natd and n not in mi: data.append((n, max(natd[n], 8) if h.m64 else natd[n], None)); continue   # (lane 6.I: at 64 bits at least a native pointer's 8 zero bytes: pf_pad_read, g_view_presenter are function pointers)   # lane 6.H: a switch's native-only data (tools/fixes.py NATIVE_ONLY): zeroed (pf_pad_read 0: no pad)
            s_, off, z = mi.get(n, (1, 0, 4))
            if s_ == 2: data.append((n, z, T.image_bytes(prog, h.cfg, s_, off, z) if n in refmap else None))
            else: code.append(n)
    write_map(exe, os.path.join(d, 'RELINK.MAP'))
    notes.append('%d C units, %d stubs (%s%s), %d data stubs' % (len(units), len(code), ' '.join(code[:8]), ' ...' if len(code) > 8 else '', len(data)))
    return d, notes

def data_layout(prog, d, objs, script=True, fixtures=(), distances=True, native=()):
    """the data of the game's objects in the order of the DOS build's map (build/modular-c/<PROG>/link/CODE.MAP), each
    object (a section of its own: -fdata-sections) with alignment 1, as the original compilers lay data out: no gap the
    original has not.  The sources read across objects in places (STANDIN views such as (&g_move_limit)[axis], whose
    neighbours g_move_limit_1 .. _5 Watcom puts in the order opposite to their definitions; the overruns of g_text_buf,
    B120 / B261 / B550): with gcc's own order they read other objects.  Statics (not in the map) and the C library's
    data stay where the default link puts them.  Returns the linker script (INSERT AFTER .data).
    distances (lane 5.L; the whole programs: build below, tools/port/sdlprog.py): not only the map's order but its
    distances - the bytes the DOS link has between an object and the next one placed here (the gaps WCC386 leaves when
    it aligns the next object, statics, the data of objects the host build does not place: the C library's, a fake's)
    follow the object as BYTE() lines with the modular image's values, so that every placed object lies at its map
    offset from the first (5.J: B162's rows past g_encumbrance_limits read 6 bytes off without them).  An object larger
    here than its distance to the next one cannot be kept and is reported (layout.txt); tools/refactor/layoutaudit.py
    --host checks the executable.
    native (lane 5.U, the 64-bit SDL build): objects of the refactor (none of the reference image) that hold native
    pointers there: not placed in the map's order (the bytes of the modular image keep their place); the program's
    linker script puts them behind the ordered objects, inside the program's data block."""
    writable_rodata(objs)
    mp = T.mapinfo(prog, os.path.join(T.bdir(prog), 'link', 'CODE.MAP'))
    order = [n for n, (s_, off, z) in sorted(mp.items(), key=lambda x: x[1][1]) if s_ == 2 and n not in native]
    want = set(order); have = set(); bysecs = {}
    size = {}
    def sections(o):
        out = subprocess.run(['readelf', '-S', '-W', o], capture_output=True, text=True).stdout
        found = re.findall(r'\]\s+(\.(?:data|bss|rodata)\.[A-Za-z_]\w*)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)\s', out)
        for x, z in found:
            if x.split('.', 2)[2] in want: size[x.split('.', 2)[2]] = size.get(x.split('.', 2)[2], 0) + int(z, 16)
        return [x for x, z in found]
    for o in list(objs) + [f for f, p in fixtures]:
        secs = sections(o)
        if o not in [f for f, p in fixtures]: secs = [x for x in secs if x.split('.', 2)[2] in want]
        bysecs[o] = secs
        if not secs: continue
        have |= {x.split('.', 2)[2] for x in secs}
        cmd = ['objcopy']
        for x in secs: cmd += ['--set-section-alignment', '%s=1' % x]
        subprocess.run(cmd + [o], check=True)
    # an assembler fixture of a unit test (tests/fix) goes behind the data of the object ahead of it in the test's link
    # line, its initialised data behind that object's last initialised symbol, its uninitialised behind the last BSS one
    behind = {}
    for f, prev in fixtures:
        if isinstance(prev, tuple):         # lane 5.I: behind an assembler object's data block (a section of STUBDATA.o)
            behind.setdefault(None, []).append('*%s(%s)' % (os.path.basename(prev[1]), prev[2]))
            behind[None] += ['*%s(%s)' % (os.path.basename(f), x) for x in bysecs.get(f, [])]
            continue
        for x in bysecs.get(f, []):
            kind = x.split('.')[1]; cand = [y.split('.', 2)[2] for y in bysecs.get(prev, []) if y.split('.')[1] == kind or (kind == 'data' and y.startswith('.rodata'))]
            last = max(cand, key=lambda n: mp[n][1]) if cand else None
            behind.setdefault(last, []).append('*%s(%s)' % (os.path.basename(f), x))
    path = os.path.join(d, 'layout.ld')
    if script:
        with open(path, 'w') as f:
            f.write('/* generated by tools/port/hostprog.py: the game\'s data in the order of the DOS build\'s map */\nSECTIONS\n{\n  .gamedata : ALIGN(16)\n  {\n')
            for x in behind.get(None, []): f.write('    %s\n' % x)
            placed = [n for n in order if n in size] if distances else []
            pad = {}; notes = []; tail = {}
            if placed:
                img = os.path.join(os.path.dirname(T.bdir(prog)), prog)
                for a, b in zip(placed, placed[1:]):
                    gap = mp[b][1] - mp[a][1] - size[a]
                    if gap > 0: pad[a] = T.image_bytes(prog, T.config(), 2, mp[a][1] + size[a], gap, exe=img)
                    elif gap < 0: notes.append('%s: %d bytes here, %d to %s in the map: %s lies %d bytes further on' % (a, size[a], mp[b][1] - mp[a][1], b, b, -gap))
                # behind the last object the rest of DGROUP, the stack segment included, as zero bytes: what lies behind the
                # last object under DOS (the stack's unused bottom), not the host's .bss (glibc's stdout behind .gamedata).
                # Lane 5.L found it when the BSS order put g_view_cast_cells (castcell.asm) last: its host block took the
                # map's size of a last symbol (4 bytes, testrun.mapinfo), and view_cast's marks of the 2048-byte bit table
                # ran into stdout
                stk = map_stack(prog)
                last = placed[-1]
                if stk: tail[last] = max(0, stk[0] + stk[1] - mp[last][1] - size[last])
            for n in order:
                # one line per object (tools/port/sdlprog.py takes the lines starting with `*(`), its gap behind it
                f.write('    *(.data.%s .bss.%s .rodata.%s)%s%s\n' % (n, n, n, ''.join(' BYTE(%d)' % x for x in pad.get(n, b'')), (' . += %d;' % tail[n]) if tail.get(n) else ''))
                for x in behind.get(n, []): f.write('    %s\n' % x)
            f.write('  }\n}\nINSERT AFTER .data;\n')
        if distances:
            with open(os.path.join(d, 'layout.txt'), 'w') as f:
                f.write('%d objects placed at their map distances, %d gap bytes from the modular image, %d zero bytes behind the last (to the end of DGROUP)\n' % (len(placed), sum(len(x) for x in pad.values()), sum(tail.values())) + ''.join('NOT KEPT %s\n' % x for x in notes))
    return path

def map_stack(prog):
    """(offset, length) of the STACK segment of DGROUP in the IMPL=c build's map, or None (lane 6.B: a function of its
    own, so that tools/port/sdlfacts.py can record and replay it)"""
    stk = re.search(r'^STACK\s+STACK\s+DGROUP\s+0002:([0-9a-f]{8})\s+([0-9a-f]{8})', open(os.path.join(T.bdir(prog), 'link', 'CODE.MAP'), errors='replace').read(), re.M)
    return (int(stk.group(1), 16), int(stk.group(2), 16)) if stk else None

def writable_rodata(objs):
    """the game objects' read-only data (string literals, const objects) made writable data: DOS/4GW's flat memory has no
    read-only part, and the game writes into a literal it was handed (B1081: gfx_draw_text_wrapped cuts its text in
    place, a 0 at each line end, then puts the byte back; the dialogue hands it a string literal).  .rodata* -> .data*"""
    for o in objs:
        out = subprocess.run(['readelf', '-S', '-W', o], capture_output=True, text=True).stdout
        secs = sorted(set(m.group(1) for m in re.finditer(r'\]\s+(\.rodata[\w.]*)\s', out)))
        if not secs: continue
        cmd = ['objcopy']
        for x in secs: cmd += ['--rename-section', '%s=.data%s,alloc,load,data,contents' % (x, x[len('.rodata'):] or '.rodata')]
        subprocess.run(cmd + [o], check=True)

def data_layout_link(prog, d, objs):
    """the unit tests' layout (tools/port/hosttest.py): objs in the test's link order (game objects and the assembler
    fixtures, tests/fix, as tools/port/wasm2gas.py makes them), their data as WLINK lays out DGROUP for that link: the
    initialised data (class DATA: .data, .rodata) of every object in link order, then the uninitialised (BSS) of every
    object; inside an object the symbols in the order of the DOS build's map (the original compiler's order: source order
    for initialised data, the opposite for uninitialised), statics behind them in the object's own order.  Alignment 1,
    as data_layout.  Returns the linker script."""
    writable_rodata(objs)
    mp = T.mapinfo(prog, os.path.join(T.bdir(prog), 'link', 'CODE.MAP'))
    keyed = []
    for k, o in enumerate(objs):
        out = subprocess.run(['readelf', '-S', '-W', o], capture_output=True, text=True).stdout
        secs = [m.group(1) for m in re.finditer(r'\]\s+(\.(?:data|bss|rodata)\.[A-Za-z_]\w*)\s', out)]
        if not secs: continue
        cmd = ['objcopy']
        for x in secs: cmd += ['--set-section-alignment', '%s=1' % x]
        subprocess.run(cmd + [o], check=True)
        for j, x in enumerate(secs):
            n = x.split('.', 2)[2]; m = mp.get(n)
            keyed.append(((1 if x.startswith('.bss') else 0, k, 0 if m and m[0] == 2 else 1, m[1] if m and m[0] == 2 else j), x, o))
    path = os.path.join(d, 'layout.ld')
    with open(path, 'w') as f:
        f.write('/* generated by tools/port/hostprog.py: the test\'s data as the DOS link lays it out */\nSECTIONS\n{\n  .gamedata : ALIGN(16)\n  {\n')
        for key, x, o in sorted(keyed): f.write('    *%s(%s)\n' % (os.path.basename(o), x))
        f.write('  }\n}\nINSERT AFTER .data;\n')
    return path

def write_map(exe, path):
    """RELINK.MAP in WLINK's form (`000S:OOOOOOOO  name`) from the executable's symbols: code 1, data 2, the offset
    from the lowest symbol of the kind (as an LE object's offsets run from its start: the script's fk_addr finds the
    base from the anchor line).  Offsets, not addresses: the script's lines hold @S:hex in place of a symbol, and a
    line longer than the fake's line buffer (tests/fake/script/script.c: 160 bytes) is cut where the DOS run cuts it
    only if the numbers are as long (view1's note naming FUN_0002b4f8)"""
    out = subprocess.run(['nm', '-P', exe], capture_output=True, text=True).stdout; syms = []
    for l in out.splitlines():
        w = l.split()
        if len(w) < 3 or w[1] in ('U', 'w', 'v'): continue
        seg = 1 if w[1] in 'Tt' else 2 if w[1] in 'DdBbRrGgSs' else 0
        if seg: syms.append((seg, int(w[2], 16), w[0]))
    base = {k: min(a for s_, a, n in syms if s_ == k) for k in (1, 2)}
    with open(path, 'w') as f:
        for seg, a, n in syms: f.write('%04d:%08x  %s\n' % (seg, a - base[seg], n))

def prepare(t, prog, h, d, run):
    """the run directory, as relink.prepare_run makes it (the host's runs for setup= files of other tests)"""
    cfg = h.cfg
    if os.path.exists(run): shutil.rmtree(run)
    shutil.copytree(cfg['GAMEDIR'], run)
    for dp, dn, fn in os.walk(run):
        for f in fn: os.chmod(os.path.join(dp, f), 0o644)
    p = os.path.join(run, 'SOUND.CFG')
    if os.path.exists(p):
        b = bytearray(open(p, 'rb').read()); b[8:10] = b'\x71\x00'; b[20:22] = b'\x00\x00'; open(p, 'wb').write(b)
    p = os.path.join(run, 'INFO.DAT')
    if os.path.exists(p):
        b = bytearray(open(p, 'rb').read()); i = b.find(b':\\')
        if i > 0: b[i - 1] = ord('E'); open(p, 'wb').write(b)
    blk = bytearray(256)
    for e in R.lst(t, 'block'):
        o, v = e.split(':'); blk[int(o, 16)] = int(v, 16)
    if R.lst(t, 'block'): open(os.path.join(run, 'LAUNCH.BLK'), 'wb').write(blk)
    if t.opt.get('script') not in (None, True):
        open(os.path.join(run, 'SCRIPT.TXT'), 'w').write(R.script_text(t, prog, d))
    for f in R.lst(t, 'clear'):
        if os.path.exists(os.path.join(run, f)): os.remove(os.path.join(run, f))
    for e in R.lst(t, 'setup'):
        a, b = e.split('>')
        if a.startswith('build/test/'): a = os.path.relpath(h.root, ROOT) + a[len('build/test'):]
        src = os.path.join(ROOT, a) if a.startswith(('tests/', 'build/')) else os.path.join(run, a)
        if not os.path.exists(src): raise SystemExit('%s: setup file %s missing (made by another test?)' % (t.name, a))
        os.makedirs(os.path.dirname(os.path.join(run, b)), exist_ok=True); shutil.copy(src, os.path.join(run, b))
    return run

def one_run(t, prog, h, d, run):
    prepare(t, prog, h, d, run)
    env = dict(os.environ, PORT_DRIVE_C=h.cdrive())
    cd = cd_root()
    if cd: env['PORT_DRIVE_E'] = cd
    args = [os.path.join(d, 'relink')] + (['T'] if 'freeze' in t.opt else [])
    t0 = time.time()
    with open(os.path.join(run, 'OUT.TXT'), 'wb') as out:
        # the manifest's timeout is DOSBox-X's; natively a run takes a fraction of it (a third leaves room)
        try:
            p = subprocess.run(args, cwd=run, stdout=out, stderr=subprocess.PIPE, timeout=max(20, t.timeout // 3), env=env); err = p.stderr.decode('latin-1')
            if p.returncode < 0: err += '\nended by signal %d' % -p.returncode
        except subprocess.TimeoutExpired: err = 'timeout after %d s' % max(20, t.timeout // 3)
    dt = time.time() - t0
    txt = open(os.path.join(run, 'OUT.TXT'), errors='replace').read()
    m = re.search(r'exit=([0-9a-f]{2})', txt); code = m.group(1) if m else None
    out = ['exit=%s' % (code or 'none (%s)' % (err.strip().splitlines()[-1][:200] if err.strip() else 'no exit line'))]
    ok = True
    if t.opt.get('exit') not in (None, True) and code != t.opt['exit'].lower(): ok = False; out.append('property failed: exit code %s, expected %s' % (code, t.opt['exit']))
    for f in ['FAKE.LOG'] + R.lst(t, 'report'):
        p = os.path.join(run, f)
        if os.path.exists(p):
            for l in open(p, errors='replace').read().splitlines(): out.append('%s: %s' % (f.lower(), l.rstrip()))
    for f in R.lst(t, 'files'):
        p = os.path.join(run, f)
        if os.path.exists(p): b = open(p, 'rb').read(); out.append('file %s bytes=%d crc=%08x' % (f, len(b), zlib.crc32(b)))
        else: ok = False; out.append('property failed: no file %s' % f)
    for e in R.lst(t, 'same') + ['?' + x for x in R.lst(t, 'cmp')]:
        info = e.startswith('?'); a, b = e.lstrip('?').split('='); b, _, skip = b.partition('@'); skip = int(skip or '0', 16)
        pa, pb = os.path.join(run, a), os.path.join(run, b)
        da = open(pa, 'rb').read() if os.path.exists(pa) else None; db = open(pb, 'rb').read() if os.path.exists(pb) else None
        eq = da is not None and db is not None and da[skip:] == db[skip:]
        diff = '' if eq or da is None or db is None else ' (sizes %d / %d; first differing offsets %s)' % (len(da), len(db), ', '.join(
            '%x' % k for k in [k for k in range(skip, min(len(da), len(db))) if da[k] != db[k]][:8]))
        out.append('same %s %s%s: %s%s' % (a, b, ' from byte %x' % skip if skip else '', 'yes' if eq else 'NO', diff))
        if not eq and not info: ok = False
    return R.layout_free(out, d), ok, dt, err

def run(t, prog, h):
    """build and run t (runs= times); returns (result text or None, notes)"""
    if not h.cfg['GAMEDIR']: return None, ['needs GAMEDIR']
    d, notes = build(h, t, prog)
    if not d: return None, notes
    n = int(t.opt.get('runs', 1)); results = []; ok = True; errs = []
    base = os.path.join(h.root, T.PDIR[prog], 'run', t.name.upper())
    for k in range(n):
        out, o, dt, err = one_run(t, prog, h, d, base if k == n - 1 else base + '.%d' % k)
        results.append(out); ok &= o; errs.append(err)
        if k < n - 1: shutil.rmtree(base + '.%d' % k)
        if not o: break                         # a failed run: the result is FAILED whatever the next one gives
    text = results[0]
    if n > 1 and len(results) == n:
        same = all(r == results[0] for r in results)
        text = text + ['runs: %d, identical results: %s' % (n, 'yes' if same else 'NO')]
        if not same:
            ok = False
            for r in results[1:]:
                for a, b in zip(results[0], r):
                    if a != b: text.append('  run 1: %s\n  run n: %s' % (a, b)); break
    trim(prog, h.cfg, base)
    stderr = [l for l in errs[-1].splitlines() if l.strip()][:5]
    return '\n'.join(text + ['PASSED' if ok else 'FAILED']) + '\n', notes + stderr

def trim(prog, cfg, run):
    """the copied game files out of the run directory (relink.trim); what the run wrote stays"""
    for f in os.listdir(cfg['GAMEDIR']):
        p = os.path.join(run, f)
        if os.path.isfile(p) and os.path.isfile(os.path.join(cfg['GAMEDIR'], f)) and f.upper() not in ('CHARS',) and \
           os.path.getsize(p) == os.path.getsize(os.path.join(cfg['GAMEDIR'], f)) and os.path.getsize(p) > 4096: os.remove(p)
