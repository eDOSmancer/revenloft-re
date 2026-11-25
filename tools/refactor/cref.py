#!/usr/bin/env python3
"""Which assembler routines have a C reference that passes its tests (`make cref`; docs/refactor/phase3-rules.md,
"C references of assembler routines"; the list is docs/refactor/cref.csv).

usage: tools/refactor/cref.py            compare docs/refactor/cref.csv with the current state; exit 1 on a difference or
                                         on a routine whose C reference does not pass every test that declares it
       tools/refactor/cref.py --write    rewrite the CSV from the current state (the hand-written column break_it is kept)

The current state: the routines the C references replace (build/modular-c/<PROG>/link/IMPL.TXT, written by
`make IMPL=c`), the tests whose `covers:` lines name them (tests/manifest.txt), and the verdicts of these tests on
the reference (build/test/results-reference.json: the expected files were captured from the assembler there) and in
the IMPL=c configuration (build/test/results-modular-c.json, `make test IMPL=c`).  A verdict counts only while the
test's files and expected file are those it ran with (as for the coverage gate).
Columns: prog, routine (new name), original, assembler (source file), reference (the C file), tests, reference
(ok / the verdicts), impl_c (ok / the verdicts / not run), break_it (the deliberate fault of the reference that the
tests caught, and which test line showed it)."""
import sys, os, csv, json
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(ROOT, 'tools'))
import testrun, coverage, names
CSV = os.path.join(ROOT, 'docs', 'refactor', 'cref.csv')
COLS = ['prog', 'routine', 'original', 'assembler', 'reference', 'tests', 'reference_ok', 'impl_c_ok', 'break_it']

def verdict(t, prog, res):
    r = res.get(t.name, {}).get(prog)
    if not r: return 'not run'
    exp = testrun.expected_path(t, prog)
    cur = __import__('hashlib').sha1(open(exp, 'rb').read()).hexdigest() if os.path.exists(exp) else None
    if r['files'] not in testrun.files_keys(t) or r['expected'] != cur: return 'stale'
    return r['status']

def state():
    tests = testrun.manifest(); rows = []
    res_ref = json.load(open(testrun.results_path('reference'))) if os.path.exists(testrun.results_path('reference')) else {}
    testrun.IMPL = 'c'
    res_c = json.load(open(testrun.results_path('modular'))) if os.path.exists(testrun.results_path('modular')) else {}
    for prog in ('CODE.1', 'CODE.2'):
        P = testrun.PDIR[prog]; lk = os.path.join(testrun.bdir(prog), 'link')
        if not os.path.exists(os.path.join(lk, 'IMPL.TXT')): raise SystemExit('%s missing: run make IMPL=c first' % os.path.relpath(os.path.join(lk, 'IMPL.TXT'), ROOT))
        src = {l.split()[0]: l.split()[2] for l in open(os.path.join(lk, 'OBJECTS.TXT')) if l.strip() and not l.startswith('#')}
        db = names.load(P); o2n = {r['original']: r['new'] for r in db}; originals = set(o2n)
        cover = {}
        for t in tests:
            if prog in t.progs:
                for n in coverage.targets(t, P, originals): cover.setdefault(n, []).append(t)
        for l in open(os.path.join(lk, 'IMPL.TXT')):
            w = l.split('#')[0].split()
            if len(w) < 3 or w[0] == '-': continue
            for n in w[2:]:
                ts = cover.get(n, [])
                vr = ['%s %s' % (t.name, verdict(t, prog, res_ref)) for t in ts]; vc = ['%s %s' % (t.name, verdict(t, prog, res_c)) for t in ts]
                rows.append(dict(prog=P, routine=o2n.get(n, n), original=n, assembler=src.get(w[1], w[1]), reference=src.get(w[0], w[0]),
                                 tests=' '.join(t.name for t in ts),
                                 reference_ok='ok' if ts and all(v.endswith(' ok') for v in vr) else '; '.join(vr) or 'no test',
                                 impl_c_ok='ok' if ts and all(v.endswith(' ok') for v in vc) else '; '.join(vc) or 'no test'))
    return rows

def main():
    rows = state(); old = {}
    if os.path.exists(CSV):
        for r in csv.DictReader(open(CSV, newline='')): old[r['prog'], r['original']] = r
    for r in rows: r['break_it'] = old.get((r['prog'], r['original']), {}).get('break_it', '')
    if '--write' in sys.argv:
        with open(CSV, 'w', newline='') as f:
            w = csv.DictWriter(f, COLS, lineterminator='\n'); w.writeheader(); w.writerows(rows)
        print('%s: %d routines' % (os.path.relpath(CSV, ROOT), len(rows)))
    bad = 0
    for r in rows:
        good = r['reference_ok'] == 'ok' and r['impl_c_ok'] == 'ok'
        bad += not good
        print('%-5s %s %-32s %-34s tests %-22s reference %s, IMPL=c %s%s' % ('ok' if good else 'FAIL', r['prog'], r['routine'], r['reference'], r['tests'],
              r['reference_ok'], r['impl_c_ok'], '' if r['break_it'] else '  (break_it missing)'))
    same = {(r['prog'], r['original']): {k: r[k] for k in COLS} for r in rows} == {k: {c: v.get(c, '') for c in COLS} for k, v in old.items()}
    if not same: print('docs/refactor/cref.csv is not the current state (tools/refactor/cref.py --write)')
    print('C references: %d routines, %d pass every test that declares them on the reference and in IMPL=c' % (len(rows), len(rows) - bad))
    return 0 if same and not bad and all(r['break_it'] for r in rows) else 1

if __name__ == '__main__': sys.exit(main())
