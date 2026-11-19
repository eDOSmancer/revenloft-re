#!/usr/bin/env python3
"""The reference build of phase 3 (docs/REFACTOR.md 6.4, docs/refactor/phase3-rules.md; `make reference`).

usage: tools/refactor/reference.py [build]     export tag phase2 (git archive) into build/ref/src, build its exact
                                               configuration there with the export's own tools and build.cfg, check
                                               both SHA-1; nothing is done when that is already the case
       tools/refactor/reference.py status      say whether the reference is built (exit status 0 if it is)

From phase 3 on the modular build of the working tree is the product and the exact build of tag `phase2` is the
reference: every expected test value is captured from it (`make goldens`), every function not on the allow-list
link/modular/allow.txt must stay equivalent to it (gate b, `make`), and a function may be changed only if tests
naming it pass on it (`make test CONFIG=reference`, `make coverage-gate`).

The export is pristine: the files of the tag, nothing of the working tree.  Its build.cfg has relative tool paths
(tools/watcom, tools/dos4gw are not part of the repository); they are given to the export's build as environment
variables with the absolute locations the working tree's build.cfg (and environment) resolves, which tools/build.py
lets override build.cfg.  The result is the `build/` of the export:

    build/ref/src/build/CODE.1, CODE.2               the two programs (SHA-1 = expected.sha1)
    build/ref/src/build/CODEn/link/                   CODE.MAP, LINK.LNK, OBJECTS.TXT and the linked objects
    build/ref/src/build/CODEn/cc/                     the compiled module objects (what unit tests link)
    build/ref/src.commit                              the commit the export was made from
"""
import sys, os, hashlib, subprocess, shutil
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
TAG = 'phase2'
SRC = os.path.join(ROOT, 'build', 'ref', 'src')          # the export of the tag
BUILD = os.path.join(SRC, 'build')                       # its build directory (tools/build.py of the export writes there)
STAMP = os.path.join(ROOT, 'build', 'ref', 'src.commit')
PDIR = {'CODE.1': 'CODE1', 'CODE.2': 'CODE2', 'CODE1': 'CODE1', 'CODE2': 'CODE2'}

def prog_dir(prog):
    """build/ref/src/build/CODEn: the reference's work directory of a program (cc/, link/)"""
    return os.path.join(BUILD, PDIR[prog])

def exe(prog):
    """build/ref/src/build/CODE.n"""
    return os.path.join(BUILD, 'CODE.' + PDIR[prog][-1])

def map_path(prog): return os.path.join(prog_dir(prog), 'link', 'CODE.MAP')

def _want():
    return dict(l.split()[::-1] for l in open(os.path.join(ROOT, 'expected.sha1')) if l.strip())

def _commit():
    r = subprocess.run(['git', 'rev-parse', '-q', '--verify', TAG + '^{commit}'], cwd=ROOT, capture_output=True, text=True)
    if r.returncode: raise SystemExit('reference: no tag %s in this repository' % TAG)
    return r.stdout.strip()

def sha_ok():
    """(True, None) if both reference programs exist with the SHA-1 of expected.sha1, else (False, what is wrong)"""
    want = _want()
    for p in ('CODE.1', 'CODE.2'):
        f = exe(p)
        if not os.path.exists(f): return False, '%s missing' % os.path.relpath(f, ROOT)
        if hashlib.sha1(open(f, 'rb').read()).hexdigest() != want[p]: return False, '%s: SHA-1 differs from expected.sha1' % os.path.relpath(f, ROOT)
        for x in ('CODE.MAP', 'OBJECTS.TXT', 'LINK.LNK'):
            if not os.path.exists(os.path.join(prog_dir(p), 'link', x)): return False, '%s missing' % os.path.relpath(os.path.join(prog_dir(p), 'link', x), ROOT)
    return True, None

def built():
    """True if the reference is built from the tag's current commit and both SHA-1 match"""
    return os.path.exists(STAMP) and open(STAMP).read().strip() == _commit() and sha_ok()[0]

def require():
    """SystemExit unless the reference is built (tools that read it call this)"""
    ok, why = sha_ok()
    if not ok: raise SystemExit('the reference build is missing or not verified (%s): run make reference' % why)

def export(commit):
    if os.path.isdir(SRC): shutil.rmtree(SRC)               # a stale export of another commit (build/ref is ours)
    os.makedirs(SRC)
    git = subprocess.Popen(['git', 'archive', '--format=tar', commit], cwd=ROOT, stdout=subprocess.PIPE)
    tar = subprocess.run(['tar', '-x', '-C', SRC], stdin=git.stdout); git.stdout.close()
    if git.wait() or tar.returncode: raise SystemExit('reference: git archive %s failed' % TAG)
    open(STAMP, 'w').write(commit + '\n')

def build_ref():
    commit = _commit()
    if built():
        for p in ('CODE.1', 'CODE.2'): print('%s  %s  reference (tag %s %s) OK, up to date' % (hashlib.sha1(open(exe(p), 'rb').read()).hexdigest(), p, TAG, commit[:12]))
        return 0
    if not (os.path.exists(STAMP) and open(STAMP).read().strip() == commit and os.path.isdir(SRC)):
        print('reference: exporting tag %s (%s) to %s' % (TAG, commit[:12], os.path.relpath(SRC, ROOT))); export(commit)
    import build                                             # the working tree's tool locations, absolute
    env = dict(os.environ); env.update(build.config())
    r = subprocess.run([sys.executable, os.path.join(SRC, 'tools', 'build.py'), 'all', '--config', 'exact'], cwd=SRC, env=env)
    ok, why = sha_ok()
    if r.returncode or not ok:
        print('reference: the build of tag %s failed%s' % (TAG, ' (%s)' % why if why else '')); return 1
    print('reference: tag %s built in %s, both SHA-1 OK' % (TAG, os.path.relpath(BUILD, ROOT)))
    return 0

if __name__ == '__main__':
    a = sys.argv[1:] or ['build']
    if a == ['build']: sys.exit(build_ref())
    if a == ['status']:
        ok = built(); print('reference: %s' % ('built, both SHA-1 OK' if ok else 'not built (make reference)')); sys.exit(0 if ok else 1)
    print(__doc__); sys.exit(2)
