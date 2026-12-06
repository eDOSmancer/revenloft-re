#!/usr/bin/env python3
"""The runner of `make audio-test` (lane 5.D; tests/audio/audio.mk builds the programs first).

usage: tests/audio/run.py OUT [--update]

1. t_audio from the four builds (gcc / clang, -m32 / -m64): every check passes, the four outputs are identical, and
   equal to tests/audio/expected/t_audio.txt (hand-written expectations are in the program; the file pins the whole
   output, PCM hashes included).
2. t_audio_replay from the four builds: the request lists of tests/expected/code2/snd.txt replayed into the engine;
   the four outputs identical and equal to tests/audio/expected/t_audio_replay.txt.
3. with the game data (GAMEDIR, and GAMEISO for the speech: build.cfg [tests] or the environment) t_audio_data from
   gcc64: its intrinsic checks pass and its report equals the local golden tests/expected-local/audio/gamedata.txt
   (git-ignored; written by --update); without the game data it is skipped, as the suite's data tests are.
--update rewrites the expected files and the local golden from this run (review `git diff` before committing).
The last line is the summary `audio tests (...): ...` that tools/refactor/gates.py shows."""
import os, sys, subprocess, configparser, difflib, struct

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BUILDS = ['gcc32', 'gcc64', 'clang32', 'clang64']
EXPECTED = os.path.join(ROOT, 'tests', 'audio', 'expected')
GOLDEN = os.path.join(ROOT, 'tests', 'expected-local', 'audio', 'gamedata.txt')

def game_paths():
    """GAMEDIR and GAMEISO as tools/refactor/testrun.py reads them (environment over build.cfg [tests])"""
    cp = configparser.ConfigParser(); cp.optionxform = str; cp.read(os.path.join(ROOT, 'build.cfg'))
    out = {}
    for k in ('GAMEDIR', 'GAMEISO'):
        v = os.environ.get(k, cp['tests'].get(k, '') if cp.has_section('tests') else '')
        v = os.path.expanduser(os.path.expandvars(v)).strip()
        out[k] = (v if os.path.isabs(v) else os.path.join(ROOT, v)) if v else ''
    return out

def iso_file(iso, path):
    """(offset, size) of a file in an ISO 9660 image, read in place; path like 'RLOFT/RES10'; None if absent"""
    with open(iso, 'rb') as f:
        f.seek(16 * 2048); pvd = f.read(2048)
        if pvd[1:6] != b'CD001': return None
        ext, size = struct.unpack_from('<I', pvd, 156 + 2)[0], struct.unpack_from('<I', pvd, 156 + 10)[0]
        for part in path.split('/'):
            f.seek(ext * 2048); d = f.read(size); p = 0; hit = None
            while p < len(d):
                n = d[p]
                if n == 0: p = (p // 2048 + 1) * 2048; continue
                name = d[p + 33:p + 33 + d[p + 32]].decode('latin-1').split(';')[0].rstrip('.')
                if name.upper() == part.upper(): hit = struct.unpack_from('<I', d, p + 2)[0], struct.unpack_from('<I', d, p + 10)[0]; break
                p += n
            if not hit: return None
            ext, size = hit
        return ext * 2048, size

def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace')
    return r.returncode, r.stdout + r.stderr

def compare(name, text, path, update):
    """'' when equal (or written); else a short diff"""
    if update:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'w') as f: f.write(text)
        return ''
    if not os.path.isfile(path): return '%s: no expected file %s (make audio-test UPDATE=1 writes it)' % (name, os.path.relpath(path, ROOT))
    want = open(path).read()
    if want == text: return ''
    d = list(difflib.unified_diff(want.splitlines(), text.splitlines(), 'expected', 'got', lineterm='', n=1))
    return '%s differs from %s:\n%s' % (name, os.path.relpath(path, ROOT), '\n'.join(d[:40]))

def main():
    out = sys.argv[1]; update = '--update' in sys.argv
    problems = []; summary = []
    for prog, args in (('t_audio', []), ('t_audio_replay', [os.path.join(ROOT, 'tests', 'expected', 'code2', 'snd.txt')])):
        outs = {}
        for b in BUILDS:
            rc, text = run([os.path.join(out, b, prog)] + args)
            outs[b] = text
            if rc: problems.append('%s (%s) failed, exit %d:\n%s' % (prog, b, rc, '\n'.join(l for l in text.splitlines() if l.startswith('FAIL') or l.startswith(' ') or l.startswith('-'))[:3000]))
        same = len(set(outs.values())) == 1
        if not same:
            a, b = BUILDS[0], next(x for x in BUILDS if outs[x] != outs[BUILDS[0]])
            d = list(difflib.unified_diff(outs[a].splitlines(), outs[b].splitlines(), a, b, lineterm='', n=0))
            problems.append('%s: the builds differ:\n%s' % (prog, '\n'.join(d[:20])))
        p = compare(prog, outs[BUILDS[0]], os.path.join(EXPECTED, prog + '.txt'), update and same)
        if p: problems.append(p)
        last = outs[BUILDS[0]].strip().splitlines()[-1] if outs[BUILDS[0]].strip() else '(no output)'
        summary.append('%s %s' % (last, '4 builds equal' if same else 'BUILDS DIFFER'))
        print('\n'.join('  ' + l for l in [last]), flush=True)
    g = game_paths()
    if g['GAMEDIR'] and os.path.isdir(g['GAMEDIR']):
        cmd = [os.path.join(out, 'gcc64', 't_audio_data'), g['GAMEDIR']]
        speech = iso_file(g['GAMEISO'], 'RLOFT/RES10') if g['GAMEISO'] and os.path.isfile(g['GAMEISO']) else None
        if speech: cmd += [g['GAMEISO'], str(speech[0]), str(speech[1])]
        rc, text = run(cmd)
        if rc: problems.append('t_audio_data failed, exit %d:\n%s' % (rc, '\n'.join(l for l in text.splitlines() if l.startswith('FAIL'))[:3000]))
        p = compare('t_audio_data', text, GOLDEN, update and rc == 0)
        if p: problems.append(p)
        summary.append('game data: %s%s' % (text.strip().splitlines()[-1] if text.strip() else '(no output)', '' if speech else ' (no CD image: speech not read)'))
        for l in text.splitlines():
            if l.startswith('inventory: '): print('  ' + l)
    else:
        summary.append('game data: skipped (no GAMEDIR)')
    for p in problems: print(p)
    print('audio tests (%s): %s; %s' % ('updated' if update else 'checked', 'PASS' if not problems else 'FAIL (%d problems)' % len(problems), '; '.join(summary)))
    return 1 if problems else 0

if __name__ == '__main__':
    sys.exit(main())
