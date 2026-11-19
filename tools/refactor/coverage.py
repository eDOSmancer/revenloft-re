#!/usr/bin/env python3
"""Coverage report (docs/REFACTOR.md, section 5.5 "Coverage and the gate"; `make coverage`).

usage: tools/refactor/coverage.py [-v]       (-v: also list the tested functions per module)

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
import testrun, fragments, twins
D = os.path.join(ROOT, 'docs', 'refactor')

def source(rel, prog='CODE.2', twin=False):
    """a test file (relative to tests/) with the original names (new names of names/*.csv translated back)"""
    return testrun.original_names(rel, open(os.path.join(testrun.TESTS, rel), errors='replace').read(), prog, twin)

def declared(rel, key, prog='CODE.2', twin=False):
    t = source(rel, prog, twin)
    return set(n for m in re.finditer(r'\b%s:([^\n*]*)' % key, t) for n in re.findall(r'\b(?:(?:FUN|LAB)_[0-9a-f]{8}|main)\b', m.group(1)))

def main():
    verbose = '-v' in sys.argv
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
