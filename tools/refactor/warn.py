#!/usr/bin/env python3
"""The warnings gate of phase 4 (docs/refactor/phase4-rules.md; `make warn`, `make warn WRITE=1`).

usage: tools/refactor/warn.py [--write] [--no-probe] [-j N] [-v]

Compiles every C file of the modular build once more, for diagnostics only, and counts errors and warnings per file,
program and compiler:

  wcc-orig   the program's original compiler (CODE.1: Watcom 9.5b, CODE.2: 10.0a) under DOSBox-X, the file's own options
             of link/modular/<PROG>/order.txt with the warning level raised to the highest (-wx instead of -w0) and
             -zs (syntax check, no object): the text the modular build compiles (build/modular/<PROG>/cc/*.C and its
             INC/, `make` first; the C references from build/modular-c, `make IMPL=c`, when that exists)
  ow2-dos    Open Watcom 2 wcc386 -bt=dos -zp1 } through tools/port/probe.py (native compilers; the counts of its
  gcc32-rec  gcc -m32 -fsyntax-only + shims   } configurations of the same names, docs/refactor/port-probe.md)
  ow2-wx     Open Watcom 2 wcc386 -bt=dos -zp1 -wx through the probe as well: EVERY diagnostic counts (lane 4.X5).  The
             two rows above count errors and the probe's portability classes only (ow2-dos at -w1); this row is the
             check of "no warning under Open Watcom 2 -wx" and was added beside them - no existing row changed

Baseline: docs/refactor/warn-baseline.csv (file, prog, compiler, errors, warnings), the counts of tag phase3 at the
start of phase 4.  The gate fails if any file has more errors or more warnings under any compiler than its baseline
row (a file without a row counts from 0: a new file must be clean); it lists the files that improved.  --write
rewrites the baseline from this run, but never raises a count (the ratchet; a file that got worse keeps its row and
the gate still fails).  Lanes do not write the baseline: it is lowered on the integration branch after a merge (merge
hygiene of docs/refactor/phase4-rules.md).  Diagnostics of this run: build/warn/<PROG>/*.WRN, build/warn/report.txt.
A compiler row that the baseline does not know at all (a check added later: ow2-wx) is introduced by --write at the
counts of that run - once: as soon as the baseline has a row of the compiler, its rows are only lowered and a new
file counts from 0, as for the others.  Without --write such a compiler's rows count from 0 (the gate fails until the
baseline is written with them).
Exit status 0 if no file got worse.
"""
import sys, os, re, csv, shutil, subprocess, collections, concurrent.futures
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dos, build
OUT = os.path.join(ROOT, 'build', 'warn')
BASE = os.path.join(ROOT, 'docs', 'refactor', 'warn-baseline.csv')
PROGS = {'CODE1': 'WATCOM95', 'CODE2': 'WATCOM10A'}
COMPILERS = ('wcc-orig', 'ow2-dos', 'gcc32-rec', 'ow2-wx')

def order(P):
    """[(kind, object, source, flags)] of the c / cref lines of link/modular/<P>/order.txt"""
    out = []
    for l in open(os.path.join(ROOT, 'link', 'modular', P, 'order.txt')):
        w = l.split('#')[0].split()
        if len(w) >= 3 and w[0] in ('c', 'cref'): out.append((w[0], w[1], w[2], ' '.join(w[3:])))
    return out

def flags_wx(f):
    return ' '.join([x for x in f.split() if not re.fullmatch(r'-w[0-9x]', x)] + ['-wx', '-zs'])

def count(log):
    t = open(log, errors='replace').read() if os.path.exists(log) else ''
    e = len(re.findall(r'\bError! E\d+', t)); w = len(re.findall(r'\bWarning! W\d+', t))
    if not t.strip(): e = -1                             # no output at all: the compile did not run
    return e, w, t

def watcom(P, jobs, verbose):
    """{(file, P, 'wcc-orig'): (errors, warnings)}"""
    cfg = build.config(); tool = cfg[PROGS[P]]
    work = os.path.join(OUT, P)
    if os.path.isdir(work): shutil.rmtree(work)
    os.makedirs(work)
    items = []
    for kind, obj, src, fl in order(P):
        cc = os.path.join(ROOT, 'build', 'modular' + ('-c' if kind == 'cref' else ''), P, 'cc')
        f = os.path.join(cc, obj.upper() + '.C')
        if not os.path.exists(f):
            if kind == 'cref': continue                 # no IMPL=c build: the C references are not counted
            raise SystemExit('%s missing: run make' % os.path.relpath(f, ROOT))
        if not os.path.isdir(os.path.join(work, 'INC')): shutil.copytree(os.path.join(cc, 'INC'), os.path.join(work, 'INC'))
        shutil.copy(f, os.path.join(work, obj.upper() + '.C')); items.append((src, obj.upper(), flags_wx(fl)))
    # one DOSBox-X run per group (a run of ~40 compiles); groups side by side
    groups = [items[k::max(1, jobs)] for k in range(max(1, jobs))]
    def go(k, g):
        d = os.path.join(work, 'g%d' % k); os.makedirs(d, exist_ok=True)
        shutil.copytree(os.path.join(work, 'INC'), os.path.join(d, 'INC'))
        for s, n, fl in g: shutil.move(os.path.join(work, n + '.C'), os.path.join(d, n + '.C'))
        dos.run(tool, d, ['wcc386 %s -i=D:\\INC %s.C > %s.WRN' % (fl, n, n) for s, n, fl in g], name='WARN%d' % k, timeout=60 + 20 * len(g))
        return d
    with concurrent.futures.ThreadPoolExecutor(max(1, jobs)) as ex: dirs = list(ex.map(lambda a: go(*a), enumerate(groups)))
    out = {}
    for k, g in enumerate(groups):
        for s, n, fl in g:
            e, w, t = count(os.path.join(dirs[k], n + '.WRN'))
            key = (s, P, 'wcc-orig')
            a = out.get(key, (0, 0)); out[key] = (max(a[0], e) if e < 0 else a[0] + e, a[1] + w)   # a shared file compiled twice (crefs): summed
            if verbose and (e or w): print('%s %s: %d errors, %d warnings' % (P, s, e, w))
    return out

def probe():
    """{(file, P, compiler): (errors, warnings)} for ow2-dos and gcc32-rec from tools/port/probe.py (a fresh run)"""
    csvp = os.path.join(OUT, 'probe.csv')
    r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'port', 'probe.py'), '--csv', csvp], cwd=ROOT, capture_output=True, text=True)
    if r.returncode or not os.path.exists(csvp):
        raise SystemExit('tools/port/probe.py --csv failed:\n' + r.stdout[-2000:] + r.stderr[-2000:])
    out = {}
    for row in csv.DictReader(open(csvp)):
        if row['compiler'] in COMPILERS: out[row['file'], row['prog'], row['compiler']] = (int(row['errors'] or 0), int(row['warnings'] or 0))
    return out

def load_base():
    if not os.path.exists(BASE): return None
    return {(r['file'], r['prog'], r['compiler']): (int(r['errors']), int(r['warnings'])) for r in csv.DictReader(open(BASE))}

def write_base(d):
    with open(BASE, 'w', newline='') as h:
        w = csv.writer(h, lineterminator='\n'); w.writerow(['file', 'prog', 'compiler', 'errors', 'warnings'])
        for k in sorted(d): w.writerow(list(k) + list(d[k]))

def main():
    a = sys.argv[1:]; jobs = 6; verbose = '-v' in a
    if '-j' in a: i = a.index('-j'); jobs = int(a[i + 1]); del a[i:i + 2]
    os.makedirs(OUT, exist_ok=True)
    cur = {}
    for P in PROGS: cur.update(watcom(P, jobs, verbose))
    if '--no-probe' not in a: cur.update(probe())
    base = load_base(); worse = []; better = []; report = []
    for k in sorted(cur):
        e, w = cur[k]; b = base.get(k, (0, 0)) if base is not None else (e, w)
        if e < 0: worse.append('%s %s %s: the compile did not run' % k); continue
        if e > b[0] or w > b[1]: worse.append('%s %s %s: %d errors, %d warnings (baseline %d, %d)' % (k + (e, w) + b))
        elif (e, w) < b or e < b[0] or w < b[1]: better.append('%s %s %s: %d errors, %d warnings (baseline %d, %d)' % (k + (e, w) + b))
        report.append('%s,%s,%s,%d,%d' % (k + (e, w)))
    tot = collections.defaultdict(lambda: [0, 0, 0, 0])
    for (f, P, c), (e, w) in cur.items():
        t = tot[c]; t[0] += max(e, 0); t[1] += w; t[2] += 1; t[3] += 1 if (e == 0 and w == 0) else 0
    open(os.path.join(OUT, 'report.txt'), 'w').write('\n'.join(report) + '\n')
    for c in COMPILERS:
        if c in tot: print('warn %-10s %4d units, %4d clean, %5d errors, %5d warnings' % (c, tot[c][2], tot[c][3], tot[c][0], tot[c][1]))
    for l in better[:40]: print('  better: ' + l)
    for l in worse: print('  WORSE:  ' + l)
    if '--write' in a:                                   # the ratchet: rows only lowered; files that no longer exist dropped
        known = {k[2] for k in base} if base is not None else set()    # a compiler without any row: introduced at this run's counts
        added = sorted({k[2] for k in cur} - known) if base is not None else []
        new = {k: v for k, v in cur.items() if v[0] >= 0} if base is None else \
              {k: (min(v[0], base[k][0]), min(v[1], base[k][1])) if k in base else (v if k[2] not in known else (0, 0)) for k, v in cur.items() if v[0] >= 0}
        for c in added: print('warn: compiler row %s introduced at this run\'s counts (%d units, %d errors, %d warnings)' % (c, tot[c][2], tot[c][0], tot[c][1]))
        write_base(new); print('warn: baseline %s written (%d rows; counts only lowered)' % (os.path.relpath(BASE, ROOT), len(new)))
    if base is None and '--write' not in a: print('warn: no baseline (%s): run make warn WRITE=1 once' % os.path.relpath(BASE, ROOT)); return 1
    print('warn: %s (%d units compared, %d worse, %d better)' % ('PASS' if not worse else 'FAIL', len(cur), len(worse), len(better)))
    return 1 if worse else 0

if __name__ == '__main__': sys.exit(main())
