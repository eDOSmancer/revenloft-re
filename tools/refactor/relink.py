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
  script=F        tests/F copied as SCRIPT.TXT (the fakes' input script, tests/fake/script.h)
  block=O:V,...   configuration block bytes for LAUNCH.BLK (O hex offset, V hex byte; default: all zero)
  setup=A>B,...   before the run copy file A of the run directory (or tests/A when it starts with tests/) to B
  clear=F,...     delete F from the run directory before the run (e.g. CHARS)
  freeze          the launcher pins the BIOS tick (0040:006C = 0, IRQ0 masked)
  exit=XX         the expected exit code (hex) - a property
  files=F,...     files of the run directory whose size and CRC-32 are reported (missing: a failure)
  same=A=B,...    the property that files A and B of the run directory are identical (A=B@X: from byte X (hex) on)
  cmp=A=B,...     the same comparison, reported but not a property (a known difference is characterised)
  report=F,...    text files of the run directory copied into the result (FAKE.LOG always)
  runs=N          run N times (fresh copy each time) and require identical results: the determinism proof
The result text is made on the host: exit code, the reported files, the CRC lines, PASSED / FAILED."""
import sys, os, re, shutil, time, zlib, struct
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build, dos, testrun

TESTS = testrun.TESTS

def lst(t, k): return [x for x in str(t.opt.get(k, '')).split(',') if x and x is not True] if t.opt.get(k) not in (None, True) else []

def build_program(t, prog, cfg):
    """compile the fakes, assemble the launcher, link the relinked program; returns its work directory"""
    P = build.PROGRAMS[prog]; D = testrun.PDIR[prog]
    d = os.path.join(ROOT, 'build', 'test', D, 'relink', t.name.upper()); os.makedirs(os.path.join(d, 'INC'), exist_ok=True)
    for f in os.listdir(d):
        if f.endswith(('.OBJ', '.EXE', '.LOG', '.COM', '.MAP')): os.remove(os.path.join(d, f))
    for f in os.listdir(os.path.join(ROOT, 'include')): shutil.copy(os.path.join(ROOT, 'include', f), os.path.join(d, 'INC', f))
    for f in os.listdir(os.path.join(TESTS, 'fake')):
        if f.endswith('.h'): shutil.copy(os.path.join(TESTS, 'fake', f), os.path.join(d, 'INC', f.upper()))
    define = '-dTEST_CODE%s' % prog[-1]; cmds = []; fake_objs = []
    asm10 = 'E:\\BIN\\' if prog == 'CODE.1' else ''
    for item in lst(t, 'fakes'):
        base = os.path.splitext(os.path.basename(item))[0].upper()[:8]
        if base + '.OBJ' in fake_objs: base = (os.path.basename(os.path.dirname(item))[:3] + base)[:8].upper()
        src = testrun.original_names(item, open(os.path.join(TESTS, item), errors='replace').read(), prog)
        open(os.path.join(d, base + ('.ASM' if item.endswith('.asm') else '.C')), 'w').write(src)
        if item.endswith('.asm'):
            cmds += (['set PATH=E:\\BIN'] if asm10 else []) + ['wasm -3p -mf %s %s.ASM > %s.LOG' % (define, base, base)] + (['set PATH=C:\\BIN'] if asm10 else [])
        else:
            cmds.append('wcc386 -3s -s -w3 %s -i=D:\\INC %s.C > %s.LOG' % (define, base, base))
        fake_objs.append(base + '.OBJ')
    shutil.copy(os.path.join(TESTS, 'launch', 'launch.asm'), os.path.join(d, 'LAUNCH.ASM'))
    cmds += ['set PATH=%sBIN' % ('E:\\' if asm10 else 'C:\\'), 'wasm LAUNCH.ASM > LAUNCHA.LOG', 'wlink format dos com name LAUNCH file LAUNCH > LAUNCHL.LOG', 'set PATH=C:\\BIN']
    replace = {m.upper() + '.OBJ' for m in lst(t, 'replace')}; lines = []; placed = False
    for l in open(os.path.join(ROOT, 'build', D, 'link', 'LINK.LNK')):
        l = l.rstrip('\r\n'); m = re.match(r'file (\S+)$', l)
        if m and m.group(1) in replace:
            if not placed: lines += ['file ' + f for f in fake_objs]; placed = True
            continue
        if m: l = 'file F:\\' + m.group(1)
        if l.startswith('option stub='): l = 'option stub=F:\\STUB.EXE'
        lines.append(l.replace('option map', 'option map=RELINK.MAP'))
    if len(replace) != sum(1 for l in open(os.path.join(ROOT, 'build', D, 'link', 'LINK.LNK')) if re.match(r'file (\S+)', l) and l.split()[1] in replace):
        raise SystemExit('%s: replace= names a module that is not in the link' % t.name)
    lines = [l for l in lines if not l.startswith('name ')] + ['name RELINK']
    libs = ['3CSDL.B', '3CSDL.A', 'CLIB3S.LIB'] if prog == 'CODE.1' else ['CLIB3S.LIB']   # what the fakes use beyond the game's own library objects
    for k, l in enumerate(libs):
        if l in cfg: shutil.copy(cfg[l], os.path.join(d, 'CLIBP%d.LIB' % k)); lines.append('library CLIBP%d.LIB' % k)
        else: lines.append('library C:\\LIB386\\DOS\\' + l)
    open(os.path.join(d, 'RELINK.LNK'), 'w').write('\r\n'.join(lines) + '\r\n')
    cmds.append('wlink @RELINK.LNK > LINK.LOG')
    mounts = [('f', os.path.join(ROOT, 'build', D, 'link'), '')] + ([('e', cfg[build.ASM], '')] if asm10 else [])
    dt = testrun.session(cfg, prog, d, cmds, 120, mounts).dt
    exe = os.path.join(d, 'RELINK.EXE'); bad = testrun.logs(d)
    if not os.path.exists(exe) or not os.path.exists(os.path.join(d, 'LAUNCH.COM')):
        return None, ['relink failed'] + bad[:10]
    testrun.bind(exe, cfg)
    return d, ['build %.1f s' % dt] + [b for b in bad if 'W1027' not in b][:6]

def prepare_run(t, prog, cfg, d, k):
    run = os.path.join(ROOT, 'build', 'test', testrun.PDIR[prog], 'run', t.name.upper())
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
        open(os.path.join(run, 'SCRIPT.TXT'), 'w').write(testrun.original_names(t.opt['script'], open(os.path.join(TESTS, t.opt['script'])).read(), prog))
    for f in lst(t, 'clear'):
        if os.path.exists(os.path.join(run, f)): os.remove(os.path.join(run, f))
    for e in lst(t, 'setup'):
        a, b = e.split('>')
        src = os.path.join(ROOT, a) if a.startswith(('tests/', 'build/')) else os.path.join(run, a)
        if not os.path.exists(src): raise SystemExit('%s: setup file %s missing (made by another test?)' % (t.name, a))
        os.makedirs(os.path.dirname(os.path.join(run, b)), exist_ok=True); shutil.copy(src, os.path.join(run, b))
    return run

def one_run(t, prog, cfg, d, k):
    run = prepare_run(t, prog, cfg, d, k)
    cmds = ['LAUNCH RELINK.EXE%s > OUT.TXT' % (' T' if 'freeze' in t.opt else '')]
    pre = ['set PATH=Z:\\;Z:\\SYSTEM;Z:\\BIN;Z:\\DOS'] + ['imgmount e "%s" -t iso > MOUNTE.LOG' % os.path.abspath(cfg['GAMEISO'])] if cfg['GAMEISO'] else []
    t0 = time.time(); dos.run(cfg[build.PROGRAMS[prog]['cc']], run, pre + cmds, name='RUN', timeout=t.timeout); dt = time.time() - t0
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
    return out, ok, dt

def run_test(t, prog, cfg):
    if not cfg['GAMEDIR']: return None, ['needs GAMEDIR']
    d, notes = build_program(t, prog, cfg)
    if not d: return None, notes
    print('  %s %s: relinked (%s)' % (prog, t.name, notes[0]))
    results = []; ok = True; times = []
    for k in range(int(t.opt.get('runs', 1))):
        out, o, dt = one_run(t, prog, cfg, d, k); results.append(out); ok &= o; times.append(dt)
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
    res = '\n'.join(text + ['PASSED' if ok else 'FAILED']) + '\n'
    open(os.path.join(ROOT, 'build', 'test', testrun.PDIR[prog], 'run', t.name.upper() + '.TXT'), 'w').write(res)
    return res, []
