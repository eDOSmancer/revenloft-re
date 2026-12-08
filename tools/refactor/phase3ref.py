#!/usr/bin/env python3
"""The second reference of phase 4: the modular build of tag `phase3` (docs/refactor/phase4-rules.md; `make phase3ref`,
`make check-b4`, `make test CONFIG=phase3`, `make goldens CONFIG=phase3 T=...`).

usage: tools/refactor/phase3ref.py build [-j N]       export tag phase3 (git archive) into build/ref3/src and build its
                                                      modular configuration there with the export's own tools; nothing
                                                      to do when that is already the case
       tools/refactor/phase3ref.py status             built or not (exit status 0 if built)
       tools/refactor/phase3ref.py b4 [--list] [PROG] gate b4: every function, data object, uninitialised object and
                                                      constant of the phase 3 build is equivalent in the working tree's
                                                      modular build (build/modular, `make`) except the symbols of the
                                                      phase 4 lists link/modular/phase4/*.txt; writes build/gates/b4.json.
                                                      The state map of gate b on both sides (lane 4.X4): A's state objects
                                                      by tag phase3's statemap.txt, B's by the working tree's - a
                                                      relocation into a member compares as its original global + the
                                                      offset inside it (lediff.py --statemap-a; self-test b4rule.py first)
       tools/refactor/phase3ref.py test [--goldens] [-j N] [TEST ...]
                                                      run the tests (all that can run there without names) against the
                                                      phase 3 build: the working tree's runner, manifest and tests with
                                                      the phase 3 build's objects (testrun.py --config=phase3, lane
                                                      4.X2); verdicts go to build/test/results-phase3.json; --goldens
                                                      (only tests marked modular-only, by name) writes their expected
                                                      files from the phase 3 build

Why: phase 4 changes functions without byte equivalence, certified by tests (docs/REFACTOR.md 6.5).  Goldens of
everything that existed at tag phase2 still come from the reference (`make reference`, tools/refactor/reference.py);
a function made in phase 3 (on_tick, a pf_* backend function, the codecs of 3.5) has no reference there, so its tests
take their expected values from the build of tag phase3 instead - the same code the phase 4 change starts from.  The
same build is the base of gate b4: what no phase 4 list names must still be the machine code of tag phase3 (gate b
with the phase 3 build as A), so the byte gate keeps guarding the untouched rest and its count of equivalent
functions goes down as phase 4 proceeds.

The export is pristine (the tag's files); its `build/ref` is a symbolic link to the working tree's reference
(build/ref, `make reference`), which its own tools require.  Tool locations come from the working tree's build.cfg
and environment (as for the reference).  A test run there (CONFIG=phase3) is the present test - the working tree's runner,
manifest, drivers, fakes, headers, expected files and names (translated to the original names, which both builds'
objects use) - linked with the objects of the phase 3 build: the manifest's source files and names are resolved with the
export's fragment lists, OBJECTS.TXT and state map (the objects' own); a test that links a file or names a function
made in phase 4 is skipped there with the reason.  (Until lane 4.X2 the export's own runner ran a copy of tests/: it
lacked the later runner options, span= among them.)
"""
import sys, os, json, shutil, subprocess, hashlib
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
TAG = 'phase3'
SRC = os.path.join(ROOT, 'build', 'ref3', 'src')         # the export of the tag
BUILD = os.path.join(SRC, 'build', 'modular')            # its modular build (CODE.1, CODE.2, CODEn/link, CODEn/cc)
STAMP = os.path.join(ROOT, 'build', 'ref3', 'src.commit')
DONE = os.path.join(ROOT, 'build', 'ref3', 'built.commit')
PDIR = {'CODE.1': 'CODE1', 'CODE.2': 'CODE2', 'CODE1': 'CODE1', 'CODE2': 'CODE2'}
LISTS = os.path.join(ROOT, 'link', 'modular', 'phase4')

def prog_dir(prog): return os.path.join(BUILD, PDIR[prog])
def exe(prog): return os.path.join(BUILD, 'CODE.' + PDIR[prog][-1])
def map_path(prog): return os.path.join(prog_dir(prog), 'link', 'CODE.MAP')

def _commit():
    r = subprocess.run(['git', 'rev-parse', '-q', '--verify', TAG + '^{commit}'], cwd=ROOT, capture_output=True, text=True)
    if r.returncode: raise SystemExit('phase3ref: no tag %s in this repository' % TAG)
    return r.stdout.strip()

def built():
    return os.path.exists(DONE) and open(DONE).read().strip() == _commit() and all(os.path.exists(exe(p)) and os.path.exists(map_path(p)) for p in ('CODE.1', 'CODE.2'))

def require():
    if not built(): raise SystemExit('the phase 3 build is missing (run make phase3ref)')

def env():
    import build
    e = dict(os.environ); e.update(build.config())
    for k in ('MAKEFLAGS', 'MAKELEVEL', 'MFLAGS', 'CONFIG'): e.pop(k, None)
    return e

def export(commit):
    if os.path.isdir(SRC): shutil.rmtree(SRC)               # a stale export (build/ref3 is ours)
    os.makedirs(SRC)
    git = subprocess.Popen(['git', 'archive', '--format=tar', commit], cwd=ROOT, stdout=subprocess.PIPE)
    tar = subprocess.run(['tar', '-x', '-C', SRC], stdin=git.stdout); git.stdout.close()
    if git.wait() or tar.returncode: raise SystemExit('phase3ref: git archive %s failed' % TAG)
    os.makedirs(os.path.join(SRC, 'build'), exist_ok=True)
    os.symlink(os.path.join('..', '..', '..', 'ref'), os.path.join(SRC, 'build', 'ref'))   # the export's build/ref = ours
    open(STAMP, 'w').write(commit + '\n')

def build_p3(jobs=6):
    import reference
    commit = _commit()
    if built():
        for p in ('CODE.1', 'CODE.2'): print('%s  %s  phase 3 build (tag %s %s), up to date' % (hashlib.sha1(open(exe(p), 'rb').read()).hexdigest(), p, TAG, commit[:12]))
        return 0
    reference.require()                                  # the export's tools read the reference (data stub sizes, ...)
    if not (os.path.exists(STAMP) and open(STAMP).read().strip() == commit and os.path.isdir(SRC)):
        print('phase3ref: exporting tag %s (%s) to %s' % (TAG, commit[:12], os.path.relpath(SRC, ROOT))); export(commit)
    r = subprocess.run([sys.executable, os.path.join(SRC, 'tools', 'build.py'), 'all', '--config', 'modular', '-j', str(jobs)], cwd=SRC, env=env())
    if r.returncode or not all(os.path.exists(exe(p)) for p in ('CODE.1', 'CODE.2')):
        print('phase3ref: the modular build of tag %s failed' % TAG); return 1
    open(DONE, 'w').write(commit + '\n')
    print('phase3ref: tag %s built in %s' % (TAG, os.path.relpath(BUILD, ROOT)))
    return 0

def b4(progs=('CODE1', 'CODE2'), verbose=False):
    """gate b4; returns 0 if it holds for every program"""
    import lediff, io, contextlib
    require()
    import b4rule                                        # the state-map rule's own cases first (lane 4.X4): a broken rule fails b4
    bad, n = b4rule.run()
    for l in bad: print('  FAIL ' + l)
    print('gate b4 state-map rule self-test: %s (%d cases, tools/refactor/b4rule.py)' % ('OK' if not bad else 'FAILED', n))
    out = {}; ok = not bad
    for P in progs:
        prog = 'CODE.' + P[-1]
        b_exe = os.path.join(ROOT, 'build', 'modular', prog); b_map = os.path.join(ROOT, 'build', 'modular', P, 'link', 'CODE.MAP')
        if not os.path.exists(b_exe): raise SystemExit('%s missing: run make' % os.path.relpath(b_exe, ROOT))
        allow = lediff.read_allow(LISTS, P) if os.path.isdir(LISTS) else set()
        # the state-map rule of gate b on both sides (lane 4.X4): A's state objects by tag phase3's statemap.txt and names
        # table, B's by the working tree's; a relocation into a member compares as its original global + the offset
        # inside it (lediff.py --statemap-a / --statemap)
        sm_a = lediff.read_statemap(os.path.join(SRC, 'link', 'modular', 'statemap.txt'), P, os.path.join(SRC, 'names', P + '.csv'))
        sm_b = lediff.read_statemap(os.path.join(ROOT, 'link', 'modular', 'statemap.txt'), P)
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            r = lediff.main(exe(prog), map_path(prog), b_exe, b_map, verbose=verbose, allow=allow, statemap=sm_b, statemap_a=sm_a,
                            fillers=lediff.read_fillers(os.path.join(ROOT, 'link', 'modular', 'fillers.txt'), P),   # lane 4.A1
                            splits=lediff.read_splits(os.path.join(ROOT, 'link', 'modular', 'splits.txt'), P))       # lane 5.W
        txt = buf.getvalue()
        print('gate b4 %s (A = tag %s modular build, B = build/modular; allowed: the phase 4 lists, %d symbols)' % (P, TAG, len(allow)))
        for l in txt.splitlines():
            if l.startswith(('b   ', '    ', 'gate b')) or verbose: print('  ' + l.replace('gate b:', 'gate b4:'))
        fn = r[3]['functions']; good = bool(r[2]); ok = ok and good
        out[P] = dict(result='PASS' if good else 'FAIL', listed=len(allow), equivalent=fn.get('equivalent', None) if isinstance(fn, dict) else None,
                      different=len(fn['different']), allowed_different=len(fn['allowed_different']), allowed_equivalent=len(fn['allowed_equivalent']),
                      missing=len(fn['missing']))
        # per symbol (original names): every function, data object or uninitialised object that is not equivalent, also
        # the allowed ones - tools/names.py verify treats a module none of whose symbols is here as proven by b4
        out[P]['nonequivalent'] = sorted({n for k in ('functions', 'data objects', 'uninitialised') for n in
                                          [x[0] for x in r[3][k]['different'] + r[3][k]['allowed_different']] + list(r[3][k]['missing'])})
        for l in txt.splitlines():                       # the count line of the functions: "(N symbols of the game's objects equivalent, ...)"
            if l.startswith('b   functions:'):
                import re
                m = re.search(r'\((\d+) symbols', l); out[P]['equivalent'] = int(m.group(1)) if m else None
    os.makedirs(os.path.join(ROOT, 'build', 'gates'), exist_ok=True)
    json.dump(out, open(os.path.join(ROOT, 'build', 'gates', 'b4.json'), 'w'), indent=1, sort_keys=True)
    print('gate b4: %s  (%s)' % ('PASS' if ok else 'FAIL', '; '.join('%s %s equivalent, %s allowed to differ, %s different' % (
        P, v['equivalent'], v['allowed_different'], v['different']) for P, v in out.items())))
    return 0 if ok else 1

def test(names, goldens=False, jobs=6):
    """the present tests against the phase 3 build: the working tree's runner, manifest, drivers, fakes and expected files
    with the objects of the phase 3 build (tools/refactor/testrun.py --config=phase3; verdicts in
    build/test/results-phase3.json, which testrun.py writes itself); --goldens only for tests marked modular-only"""
    require()
    cmd = [sys.executable, os.path.join(ROOT, 'tools', 'refactor', 'testrun.py'), '-j', str(jobs), '--config=phase3'] + (['--goldens'] if goldens else []) + list(names)
    return subprocess.run(cmd, cwd=ROOT).returncode

if __name__ == '__main__':
    a = sys.argv[1:] or ['build']; jobs = 6
    if '-j' in a: i = a.index('-j'); jobs = int(a[i + 1]); del a[i:i + 2]
    if a[0] == 'build': sys.exit(build_p3(jobs))
    if a[0] == 'status':
        ok = built(); print('phase 3 build: %s' % ('built' if ok else 'not built (make phase3ref)')); sys.exit(0 if ok else 1)
    if a[0] == 'b4': sys.exit(b4(tuple(x for x in a[1:] if x in ('CODE1', 'CODE2')) or ('CODE1', 'CODE2'), '--list' in a))
    if a[0] == 'test': g = '--goldens' in a; sys.exit(test([x for x in a[1:] if not x.startswith('--')], g, jobs))
    print(__doc__); sys.exit(2)
