#!/usr/bin/env python3
"""The mutation records of `make mutate-branches` (docs/refactor/phase4-rules.md section 2, step 4), committed with
the tests (lane 4.V5): one small JSON file per test, program and function key under tests/mutation/,

    tests/mutation/<test>/<CODE1|CODE2>/<key>.json      (<key>: the F= argument or the name it resolved to;
                                                          ':' written '@' in the file name, the key itself inside)

so that a lane's records travel with its branch and two lanes' records merge without conflict (a conflict means two
runs of the same test and function: keep the one whose `files` is the test's current key, or run again).  Sorted keys,
one field per line.  Fields: test, program, function (the key), config, object, files (testrun.files_key without the
review blocks), killed, total, sites, time (seconds; when it was run), base (the commit HEAD named when it was run)
and code (lane 4.X1: testrun.code_key of the function's code that was mutated - its object bytes in the record's
configuration, relocated fields zeroed, the relocations normalised as gate b4 does).

A record is **stale** (stale() below; phase4check drops it, --strict fails the entry) when its `code` is not the key of
the function in today's build of the record's configuration, or when it has no `code` (a record of before lane 4.X1):
`files` alone does not notice that the function was changed after the run.  A record of CONFIG=reference is of the
reference's code, which never changes; a record of a modular configuration goes stale with every change of the
function's code and is run again on the changed code.

"Made after commit C" (rule 2a: the run is of the code an earlier lane left; the transition entries: of the changed
code) is decided by `base`: C is an ancestor of, or the same as, base.  A record without base (imported from a
worktree's build/test/mutate-branches.json of before lane 4.V5) is decided by its time against C's commit time, as
before.

usage: tools/refactor/mutrec.py stale [TEST ...]   the stale records, one line each with the command that reruns it
                                                   (exit 1 if any; needs the builds of the records' configurations)
       tools/refactor/mutrec.py key-reference     records of CONFIG=reference without a code key get the reference build's
       tools/refactor/mutrec.py import [FILE]     merge a build/test/mutate-branches.json (default: this worktree's)
                                                   into tests/mutation/ (a record already there with a newer time wins)
       tools/refactor/mutrec.py list [TEST ...]    one line per record
       tools/refactor/mutrec.py rekey-equiv REV    lane 6.I: records whose test files changed since REV only into the same
                                                   32-bit code (rekey_equiv: the P32 macros of the 64-bit test programs)
                                                   get the files' present key
       tools/refactor/mutrec.py rekey REV          after a rename (link/modular/renames.txt; lane 4.R1): the records of
                                                   commit REV's test files get the key of the renamed files (rekey)"""
import collections, json, os, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
STORE = os.path.join(ROOT, 'tests', 'mutation')
LEGACY = os.path.join(ROOT, 'build', 'test', 'mutate-branches.json')

def _fname(key): return key.replace(':', '@') + '.json'

def path(test, prog, key):
    """the record file of test, program (CODE1 / CODE2) and function key"""
    return os.path.join(STORE, test, prog, _fname(key))

def head():
    r = subprocess.run(['git', 'rev-parse', 'HEAD'], cwd=ROOT, capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else None

def write(test, prog, key, rec):
    """one record (a dict as testrun.run_branch_mutation builds it); test, program and key are put into it"""
    p = path(test, prog, key); os.makedirs(os.path.dirname(p), exist_ok=True)
    r = dict(rec, test=test, program=prog, function=key)
    with open(p, 'w') as f: f.write(json.dumps(r, indent=1, sort_keys=True) + '\n')
    return p

def load():
    """every record: {test: {program: {key: record}}} (the form build/test/mutate-branches.json had)"""
    d = {}
    if not os.path.isdir(STORE): return d
    for tn in sorted(os.listdir(STORE)):
        td = os.path.join(STORE, tn)
        if not os.path.isdir(td): continue
        for P in sorted(os.listdir(td)):
            pd = os.path.join(td, P)
            if not os.path.isdir(pd): continue
            for f in sorted(os.listdir(pd)):
                if not f.endswith('.json'): continue
                try: r = json.load(open(os.path.join(pd, f)))
                except ValueError: continue
                d.setdefault(r.get('test', tn), {}).setdefault(r.get('program', P), {})[r.get('function', f[:-5].replace('@', ':'))] = r
    return d

def is_ancestor(a, b):
    return subprocess.run(['git', 'merge-base', '--is-ancestor', a, b], cwd=ROOT, capture_output=True).returncode == 0

def known(c):
    return subprocess.run(['git', 'cat-file', '-e', c + '^{commit}'], cwd=ROOT, capture_output=True).returncode == 0

def made_after(rec, commit, commit_time):
    """True if the run of rec was made on a tree that holds commit (rule 2a's "after the earlier lane's change"):
    by its base commit when it has one this repository knows, else by its time (records of before lane 4.V5)"""
    b = rec.get('base')
    if b and known(b): return is_ancestor(commit, b)
    return rec.get('time', 0) >= commit_time(commit)

def when(rec):
    import time
    s = time.strftime('%Y-%m-%d %H:%M', time.localtime(rec.get('time', 0)))
    return s + (' on %s' % rec['base'][:10] if rec.get('base') else '')

def stale(rec, t, prog, key):
    """None if record rec (of test object t, program 'CODE.n', function key) is of the function's code as today's
    build of the record's configuration has it, else the reason (lane 4.X1)"""
    import testrun
    if not rec.get('code'): return 'the mutation run on record carries no code key (made before lane 4.X1): rerun make mutate-branches'
    k2 = key if ':' in key or not rec.get('object') else '%s:%s' % (os.path.splitext(rec['object'])[0], key)
    k, why = testrun.record_code_key(t, prog, k2, rec.get('config'))
    if k is None: return 'the code of the mutation run on record cannot be compared with the %s build: %s' % (rec.get('config'), why)
    if k != rec['code']: return 'the mutation run on record (%s, CONFIG=%s) is of other code than the build has now: the function changed since; rerun make mutate-branches' % (when(rec), rec.get('config'))
    return None

def stale_list(only=()):
    import testrun
    tests = {t.name: t for t in testrun.manifest()}; n = bad = 0
    for tn, v in sorted(load().items()):
        if only and tn not in only: continue
        for P, fs in sorted(v.items()):
            for key, r in sorted(fs.items()):
                n += 1; t = tests.get(tn)
                why = 'test %s is not in tests/manifest.txt' % tn if not t else stale(r, t, 'CODE.' + P[-1], key)
                if not why and r.get('files') not in testrun.files_keys(t, reviews=None): why = 'the record is for other test files'
                if why:
                    bad += 1; w = str(r.get('config', 'modular')).split()
                    print('%-8s %s %-34s %s\n    make mutate-branches F=%s T=%s CONFIG=%s%s' % (tn, P, key, why, key, tn, w[0], ''.join(' ' + x for x in w[1:])))
    print('mutrec stale: %d of %d record(s) stale' % (bad, n)); return 1 if bad else 0

def key_reference():
    """a record of CONFIG=reference without `code` gets the key of the function in the reference build (lane 4.X1, once:
    the reference is the build of tag phase2 and does not change, so the code its run mutated is the code that build
    has; a record of a modular configuration cannot be keyed after the fact - it is run again)"""
    import testrun
    tests = {t.name: t for t in testrun.manifest()}; n = 0
    for tn, v in sorted(load().items()):
        for P, fs in sorted(v.items()):
            for key, r in sorted(fs.items()):
                if r.get('code') or r.get('config') != 'reference' or tn not in tests: continue
                k2 = key if ':' in key or not r.get('object') else '%s:%s' % (os.path.splitext(r['object'])[0], key)
                k, why = testrun.record_code_key(tests[tn], 'CODE.' + P[-1], k2, 'reference')
                if not k: print('mutrec key-reference: %s %s %s: %s' % (tn, P, key, why)); continue
                write(tn, P, key, dict(r, code=k)); n += 1
    print('mutrec key-reference: %d record(s) keyed' % n)

def import_json(p):
    d = json.load(open(p)); n = new = 0
    for tn, v in sorted(d.items()):
        for P, fs in sorted(v.items()):
            for key, rec in sorted(fs.items()):
                n += 1; q = path(tn, P, key)
                if os.path.exists(q):
                    try: old = json.load(open(q))
                    except ValueError: old = {}
                    if old.get('time', 0) >= rec.get('time', 0): continue
                write(tn, P, key, rec); new += 1
    print('mutrec: %d record(s) in %s, %d written to %s' % (n, os.path.relpath(p, ROOT), new, os.path.relpath(STORE, ROOT)))

def key_files(t, root):
    """[repository-relative path] of the files testrun.files_key hashes for test t, with the tree at root"""
    fs = [t.source] if not t.program else []
    for k in ('link', 'fakes', 'script'):
        v = t.opt.get(k)
        if v not in (None, True): fs += [x for x in str(v).split(',') if x and not x.startswith('src/') and x.endswith(('.c', '.asm', '.h', '.txt'))]
    out = ['tests/' + f for f in fs + ['t.c', 't.h'] + (['tstub.c'] if 'stubcrc' in t.opt else []) if os.path.exists(os.path.join(root, 'tests', f))]
    if t.opt.get('backend') == 'fake':
        d = os.path.join(root, 'src', 'platform', 'fake'); out += ['src/platform/fake/' + f for f in sorted(os.listdir(d))]
    return out

def rekey(rev):
    """after a rename (link/modular/renames.txt, tools/names.py rename; lane 4.R1): a record whose `files` is its test's
    key at commit REV gets the test's key of the working tree when the test's files now are exactly its files at REV
    with the renames applied (names.rename_text, file by file, and the test's manifest options) - the record stays
    the run of the same test; a record keyed by an old function name moves to the new name (file and `function`).
    A test whose files changed otherwise keeps its records as they are (stale: run make mutate-branches again)."""
    import io, tarfile, testrun, names
    rev = subprocess.run(['git', 'rev-parse', rev], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    tmp = os.path.join(ROOT, 'build', 'rekey', rev[:12])
    if not os.path.isdir(tmp):
        arc = subprocess.run(['git', 'archive', rev, 'tests', 'src/platform/fake'], cwd=ROOT, capture_output=True, check=True).stdout
        tf = tarfile.open(fileobj=io.BytesIO(arc))
        try: tf.extractall(tmp, filter='data')
        except TypeError: tf.extractall(tmp)                               # a Python without extraction filters
    variants = [(r, lg) for r in (True, False) for lg in (False, True)]
    save = testrun.TESTS, testrun.ROOT
    try:
        testrun.TESTS, testrun.ROOT = os.path.join(tmp, 'tests'), tmp
        old = {t.name: t for t in testrun.manifest()}
        okeys = {n: {v: testrun.files_key(t, *v) for v in variants} for n, t in old.items()}
    finally: testrun.TESTS, testrun.ROOT = save
    new = {t.name: t for t in testrun.manifest()}
    nkeys = {n: {v: testrun.files_key(t, *v) for v in variants} for n, t in new.items()}
    m = names.rename_map(); opts = lambda t: ' '.join('%s=%s' % kv for kv in sorted(t.opt.items(), key=str))
    def same(n):
        """None if test n's files now are its files at REV renamed, else what differs otherwise"""
        a, b = old.get(n), new.get(n)
        if a is None or b is None: return 'the test is not in both manifests'
        fa, fb = key_files(a, tmp), key_files(b, ROOT)
        if fa != fb: return 'its set of files'
        if names.rename_text(opts(a), 'manifest.txt', m) != opts(b): return 'its manifest options'
        for f in fa:
            if names.rename_text(names.read(os.path.join(tmp, f)), f, m) != names.read(os.path.join(ROOT, f)): return f
        return None
    cache = {}; counts = collections.Counter()
    for tn, v in sorted(load().items()):
        for P, fs in sorted(v.items()):
            pm = names.rename_map(P)
            for key, r in sorted(fs.items()):
                q = path(tn, P, key); r2 = dict(r)
                obj, colon, fn = key.rpartition(':')
                k2 = obj + colon + pm[fn] if fn in pm else key
                var = next((x for x, k in okeys.get(tn, {}).items() if k == r.get('files')), None)
                if r.get('files') in nkeys.get(tn, {}).values(): pass                     # current already
                elif var is None:
                    counts['not current at REV (left)'] += 1
                    print('mutrec rekey: %s %s %s: not the key of the test at %s (left as it is)' % (tn, P, key, rev[:10])); continue
                else:
                    if tn not in cache: cache[tn] = same(tn)
                    if cache[tn]:
                        counts['changed by more than the renames (left)'] += 1
                        print('mutrec rekey: %s %s %s: %s changed by more than the renames (left as it is)' % (tn, P, key, cache[tn])); continue
                    r2['files'] = nkeys[tn][var]; counts['re-keyed'] += 1
                if k2 != key: counts['moved to the new name'] += 1; os.remove(q)
                if r2 != r or k2 != key: write(tn, P, k2, r2)
    print('mutrec rekey (%s): %s' % (rev[:10], ', '.join('%s %d' % kv for kv in sorted(counts.items())) or 'nothing to do'))

def _asm32(t, prog, rel, text, d):
    """lane 6.I: the 32-bit host assembly (gcc -m32 -S, the flags of the 32-bit host test build: tools/port/hosttest.py) of
    test t's file rel (tests/...) with the text `text`, translated as the test build translates it; None on an error"""
    import testrun
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'port'))
    import hosttest as H
    if 'h' not in _ASM: _ASM['h'] = H.Host()
    h = _ASM['h']; inc = h.headers(prog)
    tr, mods = testrun.translator(prog, t.twin)
    txt = testrun.original_names(rel[len('tests/'):], text, prog, t.twin)
    if tr: txt = tr(txt)
    if t.program:                                           # a fake of an integration test: hostprog.build's -I and headers
        for dp, dn, fn in os.walk(os.path.join(ROOT, 'tests', 'fake')):
            for f in fn:
                if f.endswith('.h') and not os.path.exists(os.path.join(inc, f)): import shutil; shutil.copy(os.path.join(dp, f), os.path.join(inc, f))
    src = os.path.join(d, 'x.c'); open(src, 'w', encoding='latin-1').write(txt)
    fl = h.cflags(prog, False) + (['-I', inc] if t.program else [])
    r = subprocess.run(['gcc'] + fl + ['-g0', '-fno-asynchronous-unwind-tables', '-S', src, '-o', '-'], capture_output=True, text=True, errors='replace')
    if r.returncode: return None
    return '\n'.join(l for l in r.stdout.splitlines() if not l.lstrip().startswith(('.file', '.ident')))
_ASM = {}

def rekey_equiv(rev):
    """lane 6.I: after the test-side files took include/p32.h's macros (the 64-bit test programs, tools/port/hosttest.py
    --m64): a record whose `files` is its test's key at commit REV gets the test's key of the working tree when every file
    of the test that differs from REV compiles, for each of the test's programs, to the same 32-bit assembly as at REV
    (gcc -m32 -S with the 32-bit host test flags; in the 32-bit and DOS builds every P32 macro is the plain expression it
    stands for) and the manifest options and the set of files are the same.  Any other record is left as it is."""
    import io, tarfile, testrun
    rev = subprocess.run(['git', 'rev-parse', rev], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    tmp = os.path.join(ROOT, 'build', 'rekey', rev[:12])
    if not os.path.isdir(tmp):
        arc = subprocess.run(['git', 'archive', rev, 'tests', 'src/platform/fake'], cwd=ROOT, capture_output=True, check=True).stdout
        tf = tarfile.open(fileobj=io.BytesIO(arc))
        try: tf.extractall(tmp, filter='data')
        except TypeError: tf.extractall(tmp)
    variants = [(r, lg) for r in (True, False) for lg in (False, True)]
    save = testrun.TESTS, testrun.ROOT
    try:
        testrun.TESTS, testrun.ROOT = os.path.join(tmp, 'tests'), tmp
        old = {t.name: t for t in testrun.manifest()}
        okeys = {n: {v: testrun.files_key(t, *v) for v in variants} for n, t in old.items()}
    finally: testrun.TESTS, testrun.ROOT = save
    new = {t.name: t for t in testrun.manifest()}
    nkeys = {n: {v: testrun.files_key(t, *v) for v in variants} for n, t in new.items()}
    opts = lambda t: ' '.join('%s=%s' % kv for kv in sorted(t.opt.items(), key=str))
    work = os.path.join(ROOT, 'build', 'rekey', 'asm'); os.makedirs(work, exist_ok=True)
    def same(n):
        a, b = old.get(n), new.get(n)
        if a is None or b is None: return 'the test is not in both manifests'
        fa, fb = key_files(a, tmp), key_files(b, ROOT)
        if fa != fb: return 'its set of files'
        if opts(a) != opts(b): return 'its manifest options'
        for f in fa:
            ta, tb = open(os.path.join(tmp, f), 'rb').read(), open(os.path.join(ROOT, f), 'rb').read()
            if ta == tb: continue
            if not f.endswith('.c') or f in ('tests/t.c', 'tests/tstub.c') or f.startswith('src/'): return f + ' (not a test-side C file)'
            for prog in b.progs:
                xa = _asm32(b, prog, f, ta.decode('latin-1'), work); xb = _asm32(b, prog, f, tb.decode('latin-1'), work)
                if xa is None or xb is None: return f + ' (does not compile for %s)' % prog
                if xa != xb: return f + ' (other 32-bit code for %s)' % prog
        return None
    cache = {}; counts = collections.Counter()
    for tn, v in sorted(load().items()):
        for P, fs in sorted(v.items()):
            for key, r in sorted(fs.items()):
                if r.get('files') in nkeys.get(tn, {}).values(): continue
                var = next((x for x, k in okeys.get(tn, {}).items() if k == r.get('files')), None)
                if var is None: counts['not current at REV (left)'] += 1; continue
                if tn not in cache: cache[tn] = same(tn)
                if cache[tn]:
                    counts['changed otherwise (left)'] += 1
                    print('mutrec rekey-equiv: %s %s %s: %s (left as it is)' % (tn, P, key, cache[tn])); continue
                write(tn, P, key, dict(r, files=nkeys[tn][var])); counts['re-keyed'] += 1
    print('mutrec rekey-equiv (%s): %s' % (rev[:10], ', '.join('%s %d' % kv for kv in sorted(counts.items())) or 'nothing to do'))

def main():
    a = sys.argv[1:]
    if a[:1] == ['rekey-equiv'] and len(a) == 2: rekey_equiv(a[1]); return 0
    if a[:1] == ['import']: import_json(a[1] if len(a) > 1 else LEGACY); return 0
    if a[:1] == ['rekey'] and len(a) == 2: rekey(a[1]); return 0
    if a[:1] == ['key-reference']: key_reference(); return 0
    if a[:1] == ['stale']: return stale_list(a[1:])
    if a[:1] == ['list']:
        for tn, v in sorted(load().items()):
            if a[1:] and tn not in a[1:]: continue
            for P, fs in sorted(v.items()):
                for key, r in sorted(fs.items()):
                    print('%-8s %s %-34s %3d of %-3d %-18s %s' % (tn, P, key, r.get('killed', 0), r.get('total', 0), r.get('config'), when(r)))
        return 0
    print(__doc__); return 2

if __name__ == '__main__': sys.exit(main())
