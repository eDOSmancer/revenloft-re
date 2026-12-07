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
        shown page's CRCs at the title (the fake's `screen` lines of the same script);
        (lane 5.G) walk1, inv1, save1, menu1: the same sequence, then in the game the movement pad (forward, turns,
        strafes, back), the inventory and the character sheet, the quick save and quick load (the save files compared
        byte for byte), the game menu's spell screen and load screen and a game loaded; the shown pages at each step,
        also inside the game's own loops (`auto`: after 1000 idle polls, as the fake), the exit codes.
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
        m = re.match(r'\d+ frames to (\d+) clock \d+$', l)
        if m: ev.append('frameto %s' % m.group(1)); continue
        if re.match(r'\d+ auto ', l): ev.append('auto'); continue
        if re.match(r'auto (click|key) ', l): ev.append('note the fake gave an auto input here: not comparable'); continue
        m = re.match(r'\d+ (screen \S+)$', l)
        if m: ev.append(m.group(1)); continue
    return ev, code, screens, files

def block_opt(path):
    """block= of the manifest's form from a launcher block file (the fake launcher's LAUNCH.OUT): its non-zero bytes"""
    b = open(path, 'rb').read() if os.path.exists(path) else b''
    return ','.join('%02x:%x' % (k, v) for k, v in enumerate(b) if v) or None

def scenario(name, steps, only, verbose, h, cfg):
    """steps: [(prog, script under tests/, manifest options)] run as fake runs one after the other (each with the
    launcher block the previous one left, as R.EXE's one block; CHARS handed on), then the SDL program in lock step
    with the script made from them; compared: exit codes, CHARS after CODE.1, the screens"""
    import testrun as T, hostprog as HP
    script = ['# made by tools/port/sdltest.py (%s) from the fake runs of %s' % (name, ', '.join(s for p, s, o in steps))]
    want_exit, want_screens, want_files = [], [], []
    block, chars = (BLOCK if steps[0][0] == 'CODE.2' else None), None
    for k, (prog, sc, opts) in enumerate(steps):
        tname = '%s%s' % (name, chr(ord('a') + k))
        line = '%s %s program %s script=%s%s%s%s report=DUMP.TXT data timeout=120 %s' % (
            tname, prog[-1], FAKES.replace('prog_c2', 'prog_c%s' % prog[-1]), sc, ' block=%s' % block if block else '',
            ' setup=%s>CHARS' % chars if chars else ' clear=CHARS', ' freeze' if prog == 'CODE.2' else '', opts)
        t = T.Test(line, 0)
        out, notes = HP.run(t, prog, h)
        if out is None: print('e2e %s: FAIL (fake run %s: %s)' % (name, tname, '; '.join(notes[-3:]))); return False
        ev, code, screens, files = fake_events(out)
        # the events the fake had not finished when the program ended (a CODE.2 click is taken by the game while its
        # button is held, before the fake logs it): the rest of the script's input, without a clock
        sev = []
        for l in open(P('tests', sc)):
            w = l.split('#')[0].split()
            if not w: continue
            if w[0] in ('click', 'rclick'): sev.append(' '.join(w[:3]))
            elif w[0] == 'key': sev.append('key %d%s' % (ord(w[1][1]) if w[1].startswith("'") else int(w[1], 0), ' %s' % w[2] if len(w) > 2 else ''))
            elif w[0] == 'keys': sev += ['key %d' % ord(c) for c in w[1]]
            elif w[0] == 'enter': sev.append('key 13')
        # the shift keys of the script's key lines go with the logged keys (the fake logs the code only)
        j = 0
        for i, x in enumerate(ev):
            if x.split()[0] in ('click', 'rclick', 'key'):
                if x.startswith('key ') and j < len(sev) and len(sev[j].split()) == 3: ev[i] = x.replace(' @', ' %s @' % sev[j].split()[2], 1)
                j += 1
        ev += sev[j:]
        if any(x.startswith('note the fake gave an auto input') for x in ev):
            print('e2e %s: FAIL (fake run %s: an auto input of the fake - the script does not give the input the game waits for)' % (name, tname)); return False
        if verbose: print('  fake %s %s: exit %s, %d events' % (tname, prog, code, len(ev)))
        script += ['program %s' % prog[-1]] + ev
        want_exit.append('exit %s %s' % (prog, code)); want_screens += screens
        want_files += ['file after %s: %s' % (prog, f) for f in files if f.startswith('file CHARS')] if prog == 'CODE.1' else []
        if k == len(steps) - 1 and prog == 'CODE.2': want_files += ['file at the end: %s' % f for f in files]   # lane 5.G
        rd = os.path.join(h.root, T.PDIR[prog], 'run', tname.upper())
        block = block_opt(os.path.join(rd, 'LAUNCH.OUT'))
        if prog == 'CODE.1': chars = os.path.relpath(os.path.join(rd, 'CHARS'), ROOT).replace(os.path.relpath(h.root, ROOT), 'build/test', 1)
    d = os.path.join(OUT, name); os.makedirs(d, exist_ok=True)
    sp = os.path.join(d, 'script.txt'); open(sp, 'w').write('\n'.join(script) + '\n')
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
    first = steps[0]
    cmd = [P('build/sdl/ravenloft'), '--game', run, '--lockstep', sp, '--scale', '1'] + (['--cd', HP.cd_root()] if HP.cd_root() else []) + \
          (['--block', BLOCK] if first[0] == 'CODE.2' else []) + (['--only', only[-1]] if only else [])
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RAVENLOFT_LIMIT=os.environ.get('RAVENLOFT_LIMIT', '280'))
    t0 = time.time()
    try: p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=300, env=env)
    except subprocess.TimeoutExpired: print('e2e %s: FAIL (the SDL program did not end in 300 s)' % name); return False
    log = open(os.path.join(run, 'SDL.LOG')).read().splitlines() if os.path.exists(os.path.join(run, 'SDL.LOG')) else []
    open(os.path.join(d, 'SDL.LOG'), 'w').write('\n'.join(log) + '\n')
    got_exit = [l for l in log if l.startswith('exit ')]
    got_screens = [l for l in log if ' shown page ' in l]
    got_files = [l for l in log if l.startswith('file after ')]
    # lane 5.G: the files the last run's manifest options name (files=), as the SDL program left them
    for f in [x for x in want_files if x.startswith('file at the end: ')]:
        fn = f.split()[5]; pth = os.path.join(run, fn)
        b = open(pth, 'rb').read() if os.path.exists(pth) else None
        got_files.append('file at the end: file %s bytes=%d crc=%08x' % (fn, len(b), zlib.crc32(b)) if b is not None else 'file at the end: file %s missing' % fn)
    ok = True
    def cmp(what, a, b):
        good = a == b
        print('e2e %s %-11s %s%s' % (name, what, 'ok  ' if good else 'DIFF', ('  ' + '; '.join(a)) if good and verbose else '' if good else '\n    fake: %s\n    sdl:  %s' % (a, b)))
        return good
    ok &= cmp('exit codes', want_exit, got_exit)
    ok &= cmp('files', want_files, got_files)
    ok &= cmp('screens', want_screens, got_screens)
    print('e2e %s: %s (%d script lines, %d exit codes, %d files, %d screens compared; the SDL program %.0f s)' % (
        name, 'PASS' if ok else 'FAIL', len(script), len(want_exit), len(want_files), len(want_screens), time.time() - t0))
    if not ok and p.stderr.strip(): print('  stderr: ' + p.stderr.strip()[-500:])
    return ok, want_files

def e2e(verbose):
    import testrun as T, hosttest as H
    cfg = T.config()
    if not cfg.get('GAMEDIR'): print('e2e: SKIP (no GAMEDIR)'); return True
    if not os.path.exists(P('build/sdl/ravenloft')): print('e2e: FAIL (no build/sdl/ravenloft: make SDL=1)'); return False
    h = H.Host(); res = []
    # chars: CODE.1 alone with the input of the integration test chars1 (a zero block, as there): CHARS as the fake gives
    # it and as chars1's expected file holds it
    r = scenario('chars', [('CODE.1', 'integ/chars1.txt', 'files=CHARS')], 'CODE.1', verbose, h, cfg)
    ok = r and r[0]
    if r:
        exp = T.expected_path(next(t for t in T.manifest() if t.name == 'chars1'), 'CODE.1')
        g = [l for l in open(exp).read().splitlines() if l.startswith('file CHARS')] if os.path.exists(exp) else []
        if g:
            good = r[1] == ['file after CODE.1: ' + g[0]]
            print('e2e chars golden      %s  (tests/expected-local/code1/chars1.txt: %s)' % ('ok  ' if good else 'DIFF', g[0]))
            ok &= good
    res.append(ok)
    # sdl1: R.EXE's sequence in one process: CODE.2 without CHARS (the title menu, "create characters": exit 10),
    # CODE.1 (chars1's input: CHARS, exit 10), CODE.2 with that CHARS (the start-up messages, two screens, a step)
    r = scenario('sdl1', [('CODE.2', 'sdl/title1.txt', ''), ('CODE.1', 'integ/chars1.txt', 'files=CHARS'), ('CODE.2', 'sdl/game1.txt', '')], None, verbose, h, cfg)
    res.append(bool(r and r[0]))
    # lane 5.G: beyond the start screen, each from R.EXE's sequence (title menu, character creation, the game)
    save_files = 'files=SAVE00/SAVE.DAT,WORK/SAVE.DAT'
    for nm, sc, opts in (('walk1', 'sdl/walk1.txt', ''), ('inv1', 'sdl/inv1.txt', ''), ('save1', 'sdl/save1.txt', save_files),
                         ('menu1', 'sdl/menu1.txt', '')):
        r = scenario(nm, [('CODE.2', 'sdl/title1.txt', ''), ('CODE.1', 'integ/chars1.txt', 'files=CHARS'), ('CODE.2', sc, opts)], None, verbose, h, cfg)
        res.append(bool(r and r[0]))
    print('e2e: %s (%d of %d scenarios)' % ('PASS' if all(res) else 'FAIL', sum(res), len(res)))
    return all(res)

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
