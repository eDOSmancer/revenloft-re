#!/usr/bin/env python3
"""Coverage report (docs/REFACTOR.md, section 5.5 "Coverage and the gate"; `make coverage`).

usage: tools/refactor/coverage.py [-v]       (-v: also list the tested functions per module)
       tools/refactor/coverage.py --since phase2 [-v]      the coverage gate of phase 3 (`make coverage-gate`; gate() below)
       tools/refactor/coverage.py --since phase3 [-v]      the gate of phase 4 (`make phase4-check`): tools/refactor/phase4check.py

Joins the `covers:` declarations of the tests in tests/manifest.txt with docs/refactor/functions.csv and
testability.csv and prints, per program, module and testability class:
  tested    a function a test declares in a `covers:` line (twin tests name CODE.2's functions; the CODE.1 twins
            are taken from docs/refactor/twins.csv)
  reached   not declared, but called (textual call graph, docs/refactor/calls.csv, transitively) by a tested function
            inside the link of that test (callees that were stubs do not count)
  executed  not tested or reached, but run by an integration test: measured by `testrun.py --cover` (an extra run
            with INT 3 on the first byte of every C function, tests/fake/script/script.c; build/test/<PROG>/cover/*.txt)
  integration  only reached from an entry point an integration test drives (`reaches:` lines of its script; the
            textual call graph from main reaches most of a program, so this says little per function)
  untested  the rest
and the twin rows confirmed: pairs of docs/refactor/twins.csv whose CODE.2 symbol a twin test (run on both programs)
names (a function in `covers:` or any symbol the driver or its fixtures use) - a pair counts only through a test with assertions, which every test of the manifest has (t_check / t_prop /
the cross-program comparison of the expected files).
It reads declarations, not results: a declaration counts once its test is in the manifest; `make test` decides
whether the tests pass."""
import sys, os, re, csv, collections
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import testrun, fragments, twins, reference
D = os.path.join(ROOT, 'docs', 'refactor')
ALLOW = os.path.join(ROOT, 'link', 'modular', 'allow.txt')

def source(rel, prog='CODE.2', twin=False):
    """a test file (relative to tests/) with the original names (new names of names/*.csv translated back)"""
    return testrun.original_names(rel, open(os.path.join(testrun.TESTS, rel), errors='replace').read(), prog, twin)

def declared(rel, key, prog='CODE.2', twin=False):
    t = source(rel, prog, twin)
    return set(n for m in re.finditer(r'\b%s:([^\n*]*)' % key, t) for n in re.findall(r'\b(?:(?:FUN|LAB)_[0-9a-f]{8}|main)\b', m.group(1)))

def targets(t, prog, originals):
    """the original names of the symbols test t declares as its targets for prog (CODE1 / CODE2): every identifier of a
    `covers:` line of the driver (unit test) or of the script (integration test) that is, after translation to the
    original names, a symbol of the program's database (originals); twin tests name CODE.2's symbols"""
    rel = t.opt.get('script') if t.program else t.source
    if rel in (None, True) or not os.path.exists(os.path.join(testrun.TESTS, rel)): return set()
    txt = source(rel, t.progs[0], t.twin)
    out = {n for m in re.finditer(r'\bcovers:([^\n*]*)', txt) for n in re.findall(r'[A-Za-z_][A-Za-z0-9_]*', m.group(1))}
    if prog == 'CODE1' and t.twin: tw = twins.mapping(); out = {tw.get(n, n) for n in out}
    return out & (originals | {n for n in out if re.fullmatch(r'LAB_000[0-9a-f]{5}', n)})   # also the head of an assembler object (lediff.py)

def gate(since, verbose=False):
    """--since phase2 (`make coverage-gate`): every function that gate b reports different from the reference (or
    missing in the modular build), and every symbol of the allow-list link/modular/allow.txt, must be a declared target
    (covers:) of a test whose last run on the reference (`make test CONFIG=reference`, build/test/results-reference.json)
    passed with the test's current files and expected file.  Exit status 0 if that holds for all of them."""
    import io, contextlib, json, names, lediff
    if since != reference.TAG: raise SystemExit('coverage --since: the reference is the build of tag %s; --since %s is not available' % (reference.TAG, since))
    reference.require()
    ents = lediff.allow_entries(ALLOW, where=True); tests = testrun.manifest(); byname = {t.name: t for t in tests}
    errs = []; lines = []; nchanged = 0
    for k, p, n, st, ts in ents:
        for x in ts:
            if x not in byname: errs.append('%s: %s: test %s is not in tests/manifest.txt' % (k, n, x))
    rp = testrun.results_path('reference'); res = json.load(open(rp)) if os.path.exists(rp) else {}
    mp = testrun.results_path('modular'); resm = json.load(open(mp)) if os.path.exists(mp) else {}
    def passed(t, prog, db):
        r = db.get(t.name, {}).get(prog)
        if not r: return 'not run'
        exp = testrun.expected_path(t, prog)
        cur = __import__('hashlib').sha1(open(exp, 'rb').read()).hexdigest() if os.path.exists(exp) else None
        if r['files'] not in testrun.files_keys(t) or r['expected'] != cur: return 'stale (the test or its expected file changed since: rerun it)'
        return 'ok' if r['status'] in ('ok', 'written') else r['status']
    for P in ('CODE1', 'CODE2'):
        prog = 'CODE.' + P[-1]; rows = names.load(P); originals = {r['original'] for r in rows}; o2n = {r['original']: r['new'] for r in rows}
        allow = lediff.read_allow(ALLOW, P)
        b_exe = os.path.join(ROOT, 'build', 'modular', prog); b_map = os.path.join(ROOT, 'build', 'modular', P, 'link', 'CODE.MAP')
        if not os.path.exists(b_exe): raise SystemExit('%s missing: run make' % os.path.relpath(b_exe, ROOT))
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            r = lediff.main(reference.exe(prog), reference.map_path(prog), b_exe, b_map, allow=allow, require_layout=True,
                            statemap=lediff.read_statemap(os.path.join(ROOT, 'link', 'modular', 'statemap.txt'), P),
                            callmap=lediff.read_callmap(os.path.join(ROOT, 'link', 'modular', 'callmap.txt'), P),
                            splits=lediff.read_splits(os.path.join(ROOT, 'link', 'modular', 'splits.txt'), P))   # lane 5.W
        det = r[3]; fn = det['functions']; dt = det['data objects']
        changed = {}                                     # original name -> why it is listed
        for n, why in fn['different'] + fn['allowed_different']: changed[n] = why
        for n in fn['missing']: changed[n] = 'missing in the modular build'
        for n in fn['allowed_equivalent']: changed.setdefault(n, 'on the allow-list (equivalent)')
        data = {n: why for n, why in dt['different'] + dt['allowed_different']}
        data.update({n: 'missing in the modular build' for n in dt['missing']})
        for n in dt['allowed_equivalent']: data.setdefault(n, 'on the allow-list (equivalent)')
        for n in sorted(allow - set(changed) - set(data)): data[n] = 'on the allow-list'
        cover = {}                                       # original name -> [tests declaring it for P]
        for t in tests:
            if prog not in t.progs: continue
            for n in targets(t, P, originals): cover.setdefault(n, []).append(t)
        nchanged += len(changed)
        lines.append('%s: %d changed function(s), %d data symbol(s) on the allow-list or different, %d new symbol(s) in the modular build' % (
            P, len(changed), len(data), len(det['only_in_b'])))
        for n in sorted(changed):
            ts = cover.get(n, []); st = [(t.name, passed(t, prog, res)) for t in ts]; good = [x for x, s in st if s == 'ok']
            ok = bool(good) and (n in allow)
            lines.append('  %-6s %s (%s): %s; tests: %s' % ('ok' if ok else 'FAIL', n, o2n.get(n, n), changed[n],
                         ', '.join('%s %s on reference%s' % (x, s, '' if s != 'ok' else ' / %s on modular' % passed(byname[x], prog, resm)) for x, s in st) or 'none declares it (covers:)'))
            if not good: errs.append('%s %s (%s): no test that declares it passes on the reference' % (P, n, o2n.get(n, n)))
            if n not in allow: errs.append('%s %s (%s): differs from the reference but is not on the allow-list' % (P, n, o2n.get(n, n)))
        for n in sorted(data): lines.append('  info   %s (%s): data, %s (data is certified through the tests of the functions that use it)' % (n, o2n.get(n, n), data[n]))
        if det['only_in_b'] and verbose: lines.append('  new: ' + ' '.join(det['only_in_b']))
    for l in lines: print(l)
    for e in errs: print('  error: ' + e)
    print('coverage gate (since %s): %s (%d changed; %d errors)' % (since, 'OK' if not errs else 'FAILED', nchanged, len(errs)))
    return 0 if not errs else 1

def main():
    verbose = '-v' in sys.argv
    if '--since' in sys.argv:
        i = sys.argv.index('--since')
        if i + 1 >= len(sys.argv): raise SystemExit('--since REV')
        if sys.argv[i + 1] == 'phase3':                  # phase 4: tested and reviewed before changed (tools/refactor/phase4check.py)
            import phase4check; sys.exit(phase4check.run(verbose=verbose)[0])
        sys.exit(gate(sys.argv[i + 1], verbose))
    tw = twins.mapping()                                 # CODE.2 name -> CODE.1 name
    tested = {'CODE1': set(), 'CODE2': set()}; entry = {'CODE1': set(), 'CODE2': set()}; twin_named = set(); ntests = 0; linked = []
    for t in testrun.manifest():
        progs = [testrun.PDIR[p] for p in t.progs]; ntests += 1
        if t.program:
            s = t.opt.get('script')
            names = declared(s, 'reaches', t.progs[0]) if s not in (None, True) else set()
            for p in progs: entry[p] |= names
            continue
        names = declared(t.source, 'covers', t.progs[0], t.twin)
        if 'CODE2' in progs: tested['CODE2'] |= names
        if 'CODE1' in progs: tested['CODE1'] |= {tw.get(n, n) for n in names} if t.twin else names
        for p in progs:                                  # the modules whose code the test links (its src/ files)
            ms = {m for i in t.link if i.startswith('src/') for m in fragments.file_modules(i, p)}
            linked.append((p, {tw.get(n, n) for n in names} if (p == 'CODE1' and t.twin) else names, ms))
        if t.twin:                                       # every symbol the driver and its fixtures name: functions and data
            for f in [t.source] + [i for i in t.link if i.endswith(('.c', '.asm')) and not i.startswith('src/')]:
                twin_named |= set(re.findall(r'\b(?:FUN|LAB|DAT|PTR)_[0-9a-f]{8}\b|\bB[0-9a-f]{8}_\w\w\b', source(f, 'CODE.2', True)))
    executed = {'CODE1': set(), 'CODE2': set()}; runs = {'CODE1': [], 'CODE2': []}   # measured: relink.py --cover
    for p in executed:
        cd = os.path.join(ROOT, 'build', 'test', p, 'cover')
        for f in sorted(os.listdir(cd)) if os.path.isdir(cd) else []:
            v = set(open(os.path.join(cd, f)).read().split()); executed[p] |= v; runs[p].append('%s %d' % (f[:-4], len(v)))
    F = {}; mod = {}
    for r in csv.DictReader(open(os.path.join(D, 'functions.csv'))): F[r['prog'], r['name']] = r; mod[r['prog'], r['name']] = r['module']
    cls = {(r['prog'], r['name']): r['class'] for r in csv.DictReader(open(os.path.join(D, 'testability.csv')))}
    calls = collections.defaultdict(set)
    for r in csv.DictReader(open(os.path.join(D, 'calls.csv'))): calls[r['prog'], r['caller']].add(r['callee'])
    def closure(prog, start, within=None):
        seen = set(); todo = list(start)
        while todo:
            n = todo.pop()
            for c in calls.get((prog, n), ()):
                if c not in seen and (within is None or mod.get((prog, c)) in within): seen.add(c); todo.append(c)
        return seen
    total = collections.Counter(); rows = []
    for prog in ('CODE1', 'CODE2'):
        reached = set().union(*[closure(prog, n, ms) for p, n, ms in linked if p == prog]); integ = closure(prog, entry[prog]) | entry[prog]
        per = collections.defaultdict(collections.Counter)
        for (p, n), r in F.items():
            if p != prog: continue
            st = 'tested' if n in tested[prog] else 'reached' if n in reached else 'executed' if n in executed[prog] else 'integration' if n in integ else 'untested'
            c = cls.get((p, n), '?'); per[r['module']][st] += 1; per[r['module']]['n'] += 1
            total[prog, c, st] += 1; total[prog, c, 'n'] += 1
        unknown = sorted(n for n in tested[prog] if (prog, n) not in F)
        print('%s: functions tested / reached by a tested function / executed by an integration run (measured) / reachable from an integration entry (static only) / untested, per class' % prog)
        ks = ('tested', 'reached', 'executed', 'integration', 'untested', 'n')
        for c in ('1', '2', '3', '4'):
            print('  class %s: %4d / %4d / %4d / %4d / %4d  of %4d' % ((c,) + tuple(total[prog, c, k] for k in ks)))
        print('  all    : %4d / %4d / %4d / %4d / %4d  of %4d' % tuple(sum(total[prog, c, k] for c in '1234?') for k in ks))
        print('  integration runs measured (testrun.py --cover; functions that ran): %s' % (', '.join(runs[prog]) or 'none - run `make coverage-run`'))
        if unknown: print('  declared but not in functions.csv: %s' % ' '.join(unknown))
        print('  per module (tested/reached/all), modules with a tested function:')
        line = []
        for m in sorted(per):
            if per[m]['tested']: line.append('%s %d/%d/%d' % (m, per[m]['tested'], per[m]['reached'], per[m]['n']))
        for k in range(0, len(line), 6): print('    ' + '   '.join(line[k:k + 6]))
        if verbose:
            for m in sorted(per):
                names = sorted(n for (p, n) in F if p == prog and F[p, n]['module'] == m and n in tested[prog])
                if names: print('    %s: %s' % (m, ' '.join(names)))
        print()
    rows = [r for r in csv.DictReader(open(os.path.join(D, 'twins.csv'))) if r['name1'] and r['name2']]
    conf = [r for r in rows if r['name2'] in twin_named]
    print('twin rows (docs/refactor/twins.csv) confirmed by a twin test: %d of %d paired rows (%s)' % (
        len(conf), len(rows), ', '.join('%s %d' % kv for kv in sorted(collections.Counter(r['kind'] for r in conf).items()))))
    if verbose: print('  ' + ' '.join('%s=%s' % (r['name2'], r['name1']) for r in conf))
    print('%d tests in the manifest' % ntests)

if __name__ == '__main__': main()
