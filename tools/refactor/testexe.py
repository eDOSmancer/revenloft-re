#!/usr/bin/env python3
"""Build and run a DOS test executable in ONE headless DOSBox-X run (docs/REFACTOR.md, section 5.5; prototype of `make test`).

usage: tools/refactor/testexe.py PROG TEST.c OBJECT [OBJECT ...] [--stubs] [--keep]
  PROG     CODE.1 or CODE.2: selects the compiler / linker / library the objects under test were built with
  TEST.c   the test driver (compiled with the same compiler, -3s)
  OBJECT   module objects of the byte-exact build (build/<PROG>/cc/NAME.OBJ, given as NAME) linked unmodified
  --stubs  generate STUBS.C: every symbol the objects import that neither the driver, the objects nor the C library
           define becomes a stub (functions: a call lands in test_unexpected(); data: zero bytes of the size the
           program's map gives), so that one function of a large module can be linked without the rest of the game
Prints the test's output, the wall time of the DOSBox-X run and the exit verdict (last line PASSED / FAILED).
The executable is run through the extender shipped with the compiler (`dos4gw test.exe`)."""
import sys, os, re, shutil, struct, time, bisect
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build, dos, omflib, objdiff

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
    args = [a for a in sys.argv[1:] if not a.startswith('--')]; prog, test, objs = args[0], args[1], args[2:]
    cfg = build.config(); P = build.PROGRAMS[prog]; watcom = cfg[P['cc']]; T = os.path.splitext(os.path.basename(test))[0].upper()[:8]
    work = os.path.join(ROOT, 'build', 'test', T.lower()); os.makedirs(os.path.join(work, 'INC'), exist_ok=True)
    for f in os.listdir(os.path.join(ROOT, 'include')): shutil.copy(os.path.join(ROOT, 'include', f), os.path.join(work, 'INC', f))
    shutil.copy(test, os.path.join(work, T + '.C')); files = [T + '.OBJ']; cmds = ['wcc386 -3s -w3 -i=D:\\INC %s.C > CC.LOG' % T]
    for o in objs:
        shutil.copy(os.path.join(ROOT, 'build', P['dir'], 'cc', o.upper() + '.OBJ'), os.path.join(work, o.upper() + '.OBJ')); files.append(o.upper() + '.OBJ')
    if '--stubs' in sys.argv:
        lib = set()
        for m in omflib.modules(build.libpath(cfg, prog, 'CLIB3S.LIB')).values():
            open(os.path.join(work, '_M.TMP'), 'wb').write(m); lib |= names(os.path.join(work, '_M.TMP'))[0]
        have = set(lib); want = []
        for o in objs:
            pub, ext = names(os.path.join(work, o.upper() + '.OBJ')); have |= pub; want += ext
        src = open(test, errors='replace').read(); sizes = mapsizes(prog); code = []; data = []
        for n in dict.fromkeys(want):
            if n in have or re.search(r'\b%s\b' % re.escape(n.lstrip('_') if n.startswith('_FUN') else n), src): continue
            s, z = sizes.get(n, (1 if 'FUN_' in n else 2, 4))
            (code if s == 1 else data).append((n, z))
        with open(os.path.join(work, 'STUBS.C'), 'w') as f:
            f.write('extern void test_unexpected(int);\n')
            for n, z in data: f.write('char %s[%d];\n' % (n, z))
            for k, (n, z) in enumerate(code): f.write('void %s(void) { test_unexpected(%d); }\n' % (n, k))
        open(os.path.join(work, 'STUBS.TXT'), 'w').write(''.join('%d %s\n' % (k, n) for k, (n, z) in enumerate(code)))
        cmds.append('wcc386 -3s -w0 STUBS.C > STUBS.LOG'); files.append('STUBS.OBJ'); print('stubs: %d functions, %d data objects' % (len(code), len(data)))
    build.write_stub(os.path.join(work, 'STUB.EXE'))
    with open(os.path.join(work, 'TEST.LNK'), 'w') as f:
        f.write('\r\n'.join(['name test', 'format os2 le', "option osname='DOS/4G'", 'option stack=16384', 'option stub=STUB.EXE', 'option map',
                             'option nodefaultlibs', 'library C:\\LIB386\\DOS\\CLIB3S.LIB'] + ['file ' + n for n in files]) + '\r\n')
    cmds += ['wlink @TEST.LNK > LINK.LOG', 'dos4gw TEST.EXE > RESULT.TXT']
    for f in ('TEST.EXE', 'RESULT.TXT', T + '.OBJ'):
        if os.path.exists(os.path.join(work, f)): os.remove(os.path.join(work, f))
    t0 = time.time(); dos.run(watcom, work, cmds, name='TEST', timeout=120); dt = time.time() - t0
    for log in ('CC.LOG', 'LINK.LOG'):
        t = open(os.path.join(work, log), errors='replace').read() if os.path.exists(os.path.join(work, log)) else ''
        bad = [l for l in t.splitlines() if 'rror' in l or 'arning' in l]
        if bad: print('%s:\n  %s' % (log, '\n  '.join(bad[:12])))
    res = open(os.path.join(work, 'RESULT.TXT'), errors='replace').read() if os.path.exists(os.path.join(work, 'RESULT.TXT')) else '(no result file)'
    print(res.rstrip()); print('DOSBox-X run (compile + link + execute): %.1f s' % dt)
    return 0 if res.rstrip().endswith('PASSED') else 1

if __name__ == '__main__': sys.exit(main())
