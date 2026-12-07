#!/usr/bin/env python3
"""The tests of the SDL3 program (docs/REFACTOR.md 6.6 "Status: 5.F"; `make sdl-test`).

usage: tools/port/sdltest.py [--unit] [--e2e] [-v]      (default: both)

unit  tests/sdl/t_sdl.c with the machine, the mappings, the AIL adapter on the audio engine and the host backend's VGA
      and DOS file models (no SDL library): key table, mouse coordinates, timer rate, the VGA's picture with exact
      pixels, DOS names on a mounted drive, the adapter's call log.
e2e   (needs the game data, GAMEDIR / GAMEISO, and build/sdl/ravenloft: make SDL=1) the merged program started headless
      (SDL_VIDEODRIVER=dummy, SDL_AUDIODRIVER=dummy) in lock step on a copy of the game directory, its input a script of
      SDL events (src/platform/sdl/script.c), compared with what the fake backend gives natively for the same input:
        the fake runs (tools/port/hostprog.py, the host build of the integration runs) give the events with the virtual
        clock at each delivery (FAKE.LOG) and the results; the script for the SDL program is made from them;
        sdl1: R.EXE's sequence in one process - CODE.2 (no CHARS: the title menu, its screen, "create characters",
        exit 10), CODE.1 (the input of the integration test chars1: two characters, CHARS, exit 10), CODE.2 again (its
        title screen, "quit", exit 0); compared: the exit codes, CHARS (bytes and CRC: chars1's expected file), the
        shown page's CRCs at the title (the fake's `screen` lines of the same script).
Output: build/sdl/test/; a line per check, the summary line `sdl tests: ...`."""
import os, re, sys, shutil, subprocess, zlib, time
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.environ.setdefault('CONFIG', 'modular')
OUT = os.path.join(ROOT, 'build', 'sdl', 'test')
P = lambda *a: os.path.join(ROOT, *a)

def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, errors='replace', **kw)

def unit(verbose):
    d = os.path.join(OUT, 'unit'); os.makedirs(d, exist_ok=True)
    inc = ['-I', P('src/platform/sdl'), '-I', P('src/platform/audio'), '-I', P('tools/port/include')] + sh(['pkg-config', '--cflags', 'sdl3']).stdout.split()
    objs = []
    for f in ['src/platform/sdl/machine.c', 'src/platform/sdl/map.c', 'src/platform/sdl/ail.c', 'src/platform/host/vga.c', 'src/platform/host/dosfs.c', 'tests/sdl/t_sdl.c'] + \
             ['src/platform/audio/' + x for x in ('pfa.c', 'pfa_seq.c', 'pfa_fm.c', 'pfa_voc.c', 'pfa_parse.c')]:
        o = os.path.join(d, os.path.basename(f)[:-2] + '.o'); objs.append(o)
        w = ['-w'] if f.startswith('src/platform/host/') else ['-Wall', '-Wextra', '-Werror']
        p = sh(['gcc', '-m32', '-std=gnu99', '-O1', '-g', '-fno-pie'] + w + inc + ['-c', P(f), '-o', o])
        if p.returncode: print('BUILD-FAIL t_sdl: %s' % p.stderr.strip()[-800:]); return False
    for f, std in (('src/platform/audio/pfa_opl.cpp', ['-I', P('src/platform/audio'), '-isystem', P('src/thirdparty/ymfm')]),
                   ('src/thirdparty/ymfm/ymfm_opl.cpp', []), ('src/thirdparty/ymfm/ymfm_adpcm.cpp', []), ('src/thirdparty/ymfm/ymfm_pcm.cpp', [])):
        o = os.path.join(d, os.path.basename(f)[:-4] + '.o'); objs.append(o)
        if not os.path.exists(o) or os.path.getmtime(o) < os.path.getmtime(P(f)):
            p = sh(['g++', '-m32', '-std=c++14', '-O2', '-fno-pie', '-w'] + std + ['-c', P(f), '-o', o])
            if p.returncode: print('BUILD-FAIL t_sdl: %s' % p.stderr.strip()[-800:]); return False
    exe = os.path.join(d, 't_sdl')
    p = sh(['g++', '-m32', '-no-pie', '-o', exe] + objs + ['-lm', '-lpthread'])
    if p.returncode: print('BUILD-FAIL t_sdl: %s' % p.stderr.strip()[-800:]); return False
    run = os.path.join(d, 'run'); os.makedirs(run, exist_ok=True)
    p = sh([exe], cwd=run, timeout=120)
    out = p.stdout.strip().splitlines()
    for l in out:
        if verbose or not l.startswith('t_sdl:'): print('  ' + l)
    last = out[-1] if out else 'no output (%s)' % p.stderr.strip()[-300:]
    print('unit: %s' % last)
    return p.returncode == 0 and last.startswith('t_sdl:') and ' 0 failed' in last

# ------------------------------------------------------------------ end to end
BLOCK = '64:1,08:71,72:1'           # the integration runs' configuration: SOUND.CFG read, no sound device, intro done
FAKES = 'backend=fake fakes=fake/script/script.c,fake/script/prog_c2.c,fake/script/fire.asm,fake/script/cover.asm'

def fake_events(text):
    """the SDL script lines of a fake run's FAKE.LOG (events with their clocks, the commands), its exit code, its
    `screen` lines (DUMP.TXT) and `file` lines"""
    ev, screens, files, code = [], [], [], None
    for l in text.splitlines():
        m = re.match(r'exit=([0-9a-f]{2})', l)
        if m: code = m.group(1)
        if l.startswith('file '): files.append(l)
        if l.startswith('dump.txt: ') and ' shown page ' in l: screens.append(l[len('dump.txt: '):])
        if not l.startswith('fake.log: '): continue
        l = l[len('fake.log: '):]
        m = re.match(r'\d+ (r?click) (\d+) (\d+) clock (\d+)$', l)
        if m: ev.append('%s %s %s @%s' % m.groups()); continue
        m = re.match(r'\d+ key (\d+) clock (\d+)$', l)
        if m: ev.append('key %s @%s' % m.groups()); continue
        m = re.match(r'\d+ (screen \S+)$', l)
        if m: ev.append(m.group(1)); continue
    return ev, code, screens, files

def e2e(verbose):
    import testrun as T, relink as R, hosttest as H, hostprog as HP
    cfg = T.config()
    if not cfg.get('GAMEDIR'): print('e2e: SKIP (no GAMEDIR)'); return True
    exe = P('build/sdl/ravenloft')
    if not os.path.exists(exe): print('e2e: FAIL (no build/sdl/ravenloft: make SDL=1)'); return False
    h = H.Host(); ok = True
    tests = {t.name: t for t in T.manifest()}
    # the fake runs, natively (the host build of the integration runs, tools/port/hostprog.py)
    ta = T.Test('sdl1a 2 program %s script=sdl/title1.txt block=%s freeze clear=CHARS report=DUMP.TXT data timeout=120' % (FAKES, BLOCK), 0)
    tc = T.Test('sdl1c 2 program %s script=sdl/game1.txt block=%s freeze setup=build/test/CODE1/run/CHARS1/CHARS>CHARS report=DUMP.TXT data timeout=120' % (FAKES, BLOCK), 0)
    runs = [('CODE.2', ta), ('CODE.1', tests['chars1']), ('CODE.2', tc)]
    script = ['# made by tools/port/sdltest.py from the fake runs sdl1a (tests/sdl/title1.txt), chars1, sdl1c (tests/sdl/game1.txt)']
    want_exit, want_screens, want_files = [], [], []
    for prog, t in runs:
        out, notes = HP.run(t, prog, h)
        if out is None: print('e2e: FAIL (fake run %s: %s)' % (t.name, '; '.join(notes[-3:]))); return False
        ev, code, screens, files = fake_events(out)
        if verbose: print('  fake %s %s: exit %s, %d events' % (t.name, prog, code, len(ev)))
        script += ['program %s' % prog[-1]] + ev
        want_exit.append('exit %s %s' % (prog, code)); want_screens += screens; want_files += [(prog, f) for f in files]
    if tests['chars1']:
        exp = T.expected_path(tests['chars1'], 'CODE.1')
        if os.path.exists(exp):
            g = [l for l in open(exp).read().splitlines() if l.startswith('file CHARS')]
            if g and ('CODE.1', g[0]) not in want_files: print('  note: the fake chars1 run does not give its expected %s' % g[0])
    d = os.path.join(OUT, 'e2e'); os.makedirs(d, exist_ok=True)
    sp = os.path.join(d, 'sdl1.txt'); open(sp, 'w').write('\n'.join(script) + '\n')
    run = os.path.join(d, 'run')
    if os.path.exists(run): shutil.rmtree(run)
    shutil.copytree(cfg['GAMEDIR'], run)
    for dp, dn, fn in os.walk(run):
        for f in fn: os.chmod(os.path.join(dp, f), 0o644)
    for f in ('CHARS', 'SDL.LOG'):
        if os.path.exists(os.path.join(run, f)): os.remove(os.path.join(run, f))
    p_ = os.path.join(run, 'INFO.DAT')
    if os.path.exists(p_):
        b = bytearray(open(p_, 'rb').read()); i = b.find(b':\\')
        if i > 0: b[i - 1] = ord('E'); open(p_, 'wb').write(b)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    cmd = [exe, '--game', run, '--block', BLOCK, '--lockstep', sp, '--scale', '1'] + (['--cd', HP.cd_root()] if HP.cd_root() else [])
    t0 = time.time()
    try: p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=300)
    except subprocess.TimeoutExpired: print('e2e: FAIL (the SDL program did not end in 300 s)'); return False
    log = open(os.path.join(run, 'SDL.LOG')).read().splitlines() if os.path.exists(os.path.join(run, 'SDL.LOG')) else []
    open(os.path.join(d, 'SDL.LOG'), 'w').write('\n'.join(log) + '\n')
    got_exit = [l for l in log if l.startswith('exit ')]
    got_screens = [l for l in log if ' shown page ' in l]
    got_files = [l.split(': ', 1)[1] for l in log if l.startswith('file after ')]
    def cmp(what, a, b):
        good = a == b
        print('e2e sdl1 %-14s %s%s' % (what, 'ok' if good else 'DIFF', '' if good else '\n    fake: %s\n    sdl:  %s' % (a, b)))
        if verbose and good: print('    %s' % '; '.join(a))
        return good
    ok &= cmp('exit codes', want_exit, got_exit)
    ok &= cmp('files', [f for p_, f in want_files], got_files)
    ok &= cmp('screens', want_screens, got_screens)
    print('e2e: %s (sdl1: %d script lines, the SDL program %.0f s, exit %d)' % ('PASS' if ok else 'FAIL', len(script), time.time() - t0, p.returncode))
    if not ok and p.stderr.strip(): print('  stderr: ' + p.stderr.strip()[-500:])
    return ok

def main():
    a = sys.argv[1:]; verbose = '-v' in a
    want = [x for x in ('--unit', '--e2e') if x in a] or ['--unit', '--e2e']
    t0 = time.time(); res = {}
    if '--unit' in want: res['unit'] = unit(verbose)
    if '--e2e' in want: res['e2e'] = e2e(verbose)
    ok = all(res.values())
    print('sdl tests: %s (%s) in %.0f s' % ('PASS' if ok else 'FAIL', ', '.join('%s %s' % (k, 'ok' if v else 'FAIL') for k, v in res.items()), time.time() - t0))
    return 0 if ok else 1

if __name__ == '__main__': sys.exit(main())
