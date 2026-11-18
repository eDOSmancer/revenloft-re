#!/usr/bin/env python3
"""Build and run a DOS test executable in ONE headless DOSBox-X run (docs/REFACTOR.md, section 5.5; prototype of `make test`).

usage: tools/refactor/testexe.py PROG TEST.c [OBJECT | FILE.asm ...] [--stubs] [--twin] [--bind] [--pre=DOSCOMMAND] [--args=TEXT] [--timeout=S]
  PROG     CODE.1 or CODE.2: selects the compiler / linker / library the objects under test were built with
  TEST.c   the test driver (compiled with the same compiler, -3s, and -dTEST_CODE1 or -dTEST_CODE2)
  OBJECT   module objects of the byte-exact build (build/<PROG>/cc/NAME.OBJ, given as NAME) linked unmodified
  FILE.asm a test-side assembler file (thunks, data fixtures), assembled with WASM and linked at its place in the
           list: the link order is the driver, then objects and assembler files in the order given.  WASM is the one
           the build uses (10.0a for both programs; the 9.5 set has none): for CODE.1 the 10.0a installation is
           mounted as E: in the same DOSBox-X run and the assembler is run from there (-dTEST_CODE1 / -dTEST_CODE2)
  --twin   the driver and the assembler files are written with the CODE.2 names: for CODE.1 every name of
           docs/refactor/twins.csv (tools/refactor/twins.py) is replaced, token by token, by its CODE.1 twin in the
           copies that are compiled; OBJECT arguments may be given as the CODE.2 module name too
  --pre    a DOS command run just before the test (for example DOSBox-X's AUTOTYPE);  --args: arguments of the test
  --stubs  generate STUBS.C: every symbol the objects import that neither the driver, the objects nor the C library
           define becomes a stub (functions: a call lands in test_unexpected(); data: zero bytes of the size the
           program's map gives), so that one function of a large module can be linked without the rest of the game;
           STUBS.H gives each stub's number as STUB_<name> for drivers that count calls instead of failing
  --bind   run the test under the game's own extender: after the link the stub is replaced by the DOS/4GW Professional
           loader (build.cfg LOADER) exactly as tools/build.py binds the programs, and TEST.EXE is started directly in a
           second DOSBox-X run.  Without it the test runs under the DOS4GW.EXE shipped with the compiler, which for
           9.5 is an older extender: a CODE.1 test that executes `int 8` ends there silently (docs/REFACTOR.md, 5.8)
Prints the test's output, the wall time of the DOSBox-X run and the exit verdict (last line PASSED / FAILED).
The executable is run through the extender shipped with the compiler (`dos4gw test.exe`).
C library: the one the program links - for CODE.1 the 9.5 CLIB3S.LIB with the modules of patch levels A and B ahead of
it (the libraries of build.cfg, searched in the order B, A, base)."""
import sys, os, re, shutil, struct, time, bisect
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build, dos, omflib, objdiff, twins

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

def mapsizes(prog):
    """{symbol: (segment, size)} from the program's WLINK map"""
    segs = {1: [], 2: []}
    for l in open(os.path.join(ROOT, 'build', build.PROGRAMS[prog]['dir'], 'link', 'CODE.MAP'), errors='replace'):
        m = re.match(r'(000[12]):([0-9a-f]{8})[*+]?\s+(\S+)', l)
        if m: segs[int(m.group(1))].append((int(m.group(2), 16), m.group(3)))
    out = {}
    for s in segs:
        segs[s].sort()
        for k, (o, n) in enumerate(segs[s]): out[n] = (s, (segs[s][k + 1][0] - o) if k + 1 < len(segs[s]) else 4)
    return out

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]; prog, test, rest = args[0], args[1], args[2:]
    opt = dict(a[2:].split('=', 1) for a in sys.argv[1:] if a.startswith('--') and '=' in a)
    tw = twins.mapping() if '--twin' in sys.argv and prog == 'CODE.1' else {}
    if tw:
        mods = twins.modules(); rest = [mods.get(a.lower(), a) for a in rest]
    rx = re.compile(r'(?<![A-Za-z0-9_])_?(%s)_?(?![A-Za-z0-9_])' % '|'.join(map(re.escape, sorted(tw, key=len, reverse=True)))) if tw else None
    def copy(src, dst):                              # with --twin for CODE.1: CODE.2 names -> CODE.1 names
        t = open(src, errors='replace').read()
        if rx: t = rx.sub(lambda m: m.group(0).replace(m.group(1), tw[m.group(1)]), t)
        open(dst, 'w').write(t); return t
    objs = [a for a in rest if not a.lower().endswith('.asm')]; define = '-dTEST_CODE%s' % prog[-1]
    cfg = build.config(); P = build.PROGRAMS[prog]; watcom = cfg[P['cc']]; T = os.path.splitext(os.path.basename(test))[0].upper()[:8]
    work = os.path.join(ROOT, 'build', 'test', P['dir'], T.lower()); os.makedirs(os.path.join(work, 'INC'), exist_ok=True)
    for f in os.listdir(os.path.join(ROOT, 'include')): shutil.copy(os.path.join(ROOT, 'include', f), os.path.join(work, 'INC', f))
    src = copy(test, os.path.join(work, T + '.C')); files = [T + '.OBJ']; cmds = ['wcc386 -3s -s -w3 %s -i=D:\\INC %s.C > CC.LOG' % (define, T)]     # -s: no stack checks, fakes may run on a handler's private stack
    libs = ['3CSDL.B', '3CSDL.A', 'CLIB3S.LIB'] if prog == 'CODE.1' else ['CLIB3S.LIB']
    asmpub = set(); asm = cfg[build.ASM]; wasm = 'wasm'; unpath = []
    if any(o.lower().endswith('.asm') for o in rest) and os.path.abspath(asm) != os.path.abspath(watcom):
        cmds += ['set PATH=Z:\\;Z:\\SYSTEM;Z:\\BIN;Z:\\DOS;C:\\BIN', 'mount e "%s" > MOUNT.LOG' % os.path.abspath(asm), 'set PATH=C:\\BIN']   # MOUNT is not on the tools' PATH
        wasm = 'set PATH=E:\\BIN\r\nwasm'; unpath = ['set PATH=C:\\BIN']             # WASM with its own extender, then back to the compiler's
    for o in rest:
        if o.lower().endswith('.asm'):
            N = os.path.splitext(os.path.basename(o))[0].upper()[:8]; t = copy(o, os.path.join(work, N + '.ASM'))
            cmds.append('%s -3p -mf %s %s.ASM > %s.LOG' % (wasm, define, N, N)); cmds += unpath; files.append(N + '.OBJ')
            if os.path.exists(os.path.join(work, N + '.OBJ')): os.remove(os.path.join(work, N + '.OBJ'))
            asmpub |= set(re.findall(r'^\s*public\s+(\w+)', t, re.M | re.I))
        else:
            shutil.copy(os.path.join(ROOT, 'build', P['dir'], 'cc', o.upper() + '.OBJ'), os.path.join(work, o.upper() + '.OBJ')); files.append(o.upper() + '.OBJ')
    if '--stubs' in sys.argv:
        lib = set()
        for m in [m for l in libs for m in omflib.modules(build.libpath(cfg, prog, l)).values()]:
            open(os.path.join(work, '_M.TMP'), 'wb').write(m); lib |= names(os.path.join(work, '_M.TMP'))[0]
        have = set(lib) | asmpub; want = []
        for o in objs:
            pub, ext = names(os.path.join(work, o.upper() + '.OBJ')); have |= pub; want += ext
        sizes = mapsizes(prog); code = []; data = []
        for n in dict.fromkeys(want):
            if n in have or re.search(r'\b%s\b' % re.escape(n.lstrip('_') if n.startswith('_FUN') else n), src): continue
            s, z = sizes.get(n, (1 if 'FUN_' in n else 2, 4))
            (code if s == 1 else data).append((n, z))
        with open(os.path.join(work, 'STUBS.C'), 'w') as f:
            f.write('extern void test_unexpected(int);\n')
            for n, z in data: f.write('char %s[%d];\n' % (n, z))
            for k, (n, z) in enumerate(code): f.write('void %s(void) { test_unexpected(%d); }\n' % (n, k))
        open(os.path.join(work, 'STUBS.TXT'), 'w').write(''.join('%d %s\n' % (k, n) for k, (n, z) in enumerate(code)))
        open(os.path.join(work, 'STUBS.H'), 'w').write(''.join('#define STUB_%s %d\n' % (n, k) for k, (n, z) in enumerate(code)) + '#define STUB_COUNT %d\n' % len(code) + '#ifdef STUB_NAMES\nstatic const char *stub_name[] = { %s 0 };\n#endif\n' % ''.join('"%s", ' % n for n, z in code))
        cmds.append('wcc386 -3s -s -w0 STUBS.C > STUBS.LOG'); files.append('STUBS.OBJ'); print('stubs: %d functions, %d data objects' % (len(code), len(data)))
    build.write_stub(os.path.join(work, 'STUB.EXE')); liblines = []
    for k, l in enumerate(libs):                     # patch libraries first: WLINK takes a module from the first library that has it
        if l in cfg: shutil.copy(cfg[l], os.path.join(work, 'CLIBP%d.LIB' % k)); liblines.append('library CLIBP%d.LIB' % k)
        else: liblines.append('library C:\\LIB386\\DOS\\' + l)
    with open(os.path.join(work, 'TEST.LNK'), 'w') as f:
        f.write('\r\n'.join(['name test', 'format os2 le', "option osname='DOS/4G'", 'option stack=16384', 'option stub=STUB.EXE', 'option map',
                             'option nodefaultlibs'] + liblines + ['file ' + n for n in files]) + '\r\n')
    if '--stubs' in sys.argv:                      # the stubs are compiled first: the driver may include STUBS.H
        cmds.insert(0, cmds.pop([k for k, c in enumerate(cmds) if 'STUBS.C' in c][0]))
    bind = '--bind' in sys.argv
    runc = ([opt['pre']] if 'pre' in opt else []) + ['%sTEST.EXE %s > RESULT.TXT' % ('' if bind else 'dos4gw ', opt.get('args', ''))]
    cmds += ['wlink @TEST.LNK > LINK.LOG'] + ([] if bind else runc)
    for f in ('TEST.EXE', 'RESULT.TXT', T + '.OBJ'):
        if os.path.exists(os.path.join(work, f)): os.remove(os.path.join(work, f))
    t0 = time.time(); dos.run(watcom, work, cmds, name='TEST', timeout=int(opt.get('timeout', 120)))
    exe = os.path.join(work, 'TEST.EXE')
    if bind and os.path.exists(exe):
        image = open(exe, 'rb').read(); le = struct.unpack_from('<I', image, 0x3c)[0]; open(exe, 'wb').write(open(cfg['LOADER'], 'rb').read() + image[le:])
        dos.run(watcom, work, runc, name='TEST', timeout=int(opt.get('timeout', 120)))
    dt = time.time() - t0
    for log in ['CC.LOG', 'LINK.LOG'] + [os.path.splitext(os.path.basename(o))[0].upper()[:8] + '.LOG' for o in rest if o.lower().endswith('.asm')]:
        t = open(os.path.join(work, log), errors='replace').read() if os.path.exists(os.path.join(work, log)) else ''
        bad = [l for l in t.splitlines() if 'rror' in l or 'arning' in l]
        if bad: print('%s:\n  %s' % (log, '\n  '.join(bad[:12])))
    res = open(os.path.join(work, 'RESULT.TXT'), errors='replace').read() if os.path.exists(os.path.join(work, 'RESULT.TXT')) else '(no result file)'
    print(res.rstrip()); print('DOSBox-X run%s (compile + link + execute): %.1f s' % ('s, bound' if bind else '', dt))
    return 0 if res.rstrip().endswith('PASSED') else 1

if __name__ == '__main__': sys.exit(main())
