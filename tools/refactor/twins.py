#!/usr/bin/env python3
"""Twin table of the shared library (docs/REFACTOR.md, section 5.5 "Twins"): which symbol of CODE.1 is which symbol
of CODE.2, so that ONE test source can be run against the objects of both programs.

usage: tools/refactor/twins.py            writes docs/refactor/twins.csv and prints the counts (run after inventory.py)

Source: the `twin` column of docs/refactor/modules.csv (whole-module twins only), functions.csv and globals.csv.
C functions of a twin pair are paired by aligning the two size sequences in address order (cost |ln ratio|, so a
function only one program has becomes `only1` / `only2` instead of shifting the rest); initialised and uninitialised
objects owned by the pair by position (per segment); assembler routines by aligning the two size sequences (the files were assembled by
the same assembler, so an unchanged routine has the same size; `moved` = unique equal size at another position).  Position is wrong where the two programs order things differently or one has
more: those are the OVERRIDES below (found by reading and by the twin tests), and EXTRA pairs name symbols outside
whole-module twins that twin tests need (hooks, adjacency bytes).  Column `check`: `ok` same size, `size` sizes
differ (the functions were compiled by different compilers and may differ in content: a hint, not a verdict),
`only1` / `only2` no counterpart, `override` / `extra` set by hand.
tools/refactor/testexe.py --twin reads the table: a driver written with the CODE.2 names is translated token by
token to the CODE.1 names when it is built for CODE.1."""
import sys, os, re, csv, collections, difflib, math
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); D = os.path.join(ROOT, 'docs', 'refactor')
# (module1, name1 or '', name2 or ''): fixes to the positional pairing
OVERRIDES = [('m17f50', 'FUN_000180bc', 'LAB_000408f8'),      # keyboard handler; CODE.2 has the empty function before it, CODE.1 after it
             ('m17f50', 'FUN_00018270', 'FUN_000408f4')]
# symbols outside whole-module twins: (module1, name1, module2, name2, what)
EXTRA = [('m1dde0', 'FUN_0001dde0', 'm29c80', 'FUN_00029c80', 'per-tick hook called by the timer handler (empty in CODE.1)'),
         ('m172d0', 'B000389cf_eu', 'm3f960', 'B0007b6c3_dR', 'last byte of the module linked before the key list'),
         ('m184d0', 'DAT_00032b01', 'm3e340', 'DAT_0005f0b1', 'quit request bits'),
         ('m150c0', 'FUN_000150c0', 'm29c80', 'FUN_00029d18', 'C handler behind the mouse callback stub'),
         ('a16060', 'FUN_00016104', 'a373e7', 'FUN_00037894', 'mouse callback stub')]
# object files that are not whole-module twins but hold the twin of something a test links: CODE.2 name -> CODE.1 name
MODULES = {'a373e7': 'a16060'}

def align(a, b, gap=0.6):
    """global alignment of two lists of (addr, name, size): cost of a pair = |ln(size ratio)|, of a skipped entry = gap"""
    n, m = len(a), len(b); INF = 1e9; c = [[INF] * (m + 1) for _ in range(n + 1)]; c[0][0] = 0; back = {}
    for i in range(n + 1):
        for j in range(m + 1):
            if i and j:
                v = c[i - 1][j - 1] + abs(math.log(max(a[i - 1][2], 1) / max(b[j - 1][2], 1)))
                if v < c[i][j]: c[i][j] = v; back[i, j] = (i - 1, j - 1)
            if i and c[i - 1][j] + gap < c[i][j]: c[i][j] = c[i - 1][j] + gap; back[i, j] = (i - 1, j)
            if j and c[i][j - 1] + gap < c[i][j]: c[i][j] = c[i][j - 1] + gap; back[i, j] = (i, j - 1)
    out = []; i, j = n, m
    while (i, j) != (0, 0):
        pi, pj = back[i, j]; out.append((a[i - 1] if pi < i else None, b[j - 1] if pj < j else None)); i, j = pi, pj
    return out[::-1]

def table():
    mods = [r for r in csv.DictReader(open(os.path.join(D, 'modules.csv')))]
    pairs = [(r['module'], r['twin']) for r in mods if r['prog'] == 'CODE1' and re.fullmatch(r'[am][0-9a-f]{5}', r['twin'])]
    F = collections.defaultdict(list); G = collections.defaultdict(list)
    for r in csv.DictReader(open(os.path.join(D, 'functions.csv'))): F[r['prog'], r['module']].append((r['addr'], r['name'], int(r['size'] or 0)))
    for r in csv.DictReader(open(os.path.join(D, 'globals.csv'))): G[r['prog'], r['owner'], r['seg']].append((r['addr'], r['object'], int(r['size'] or 0)))
    rows = []
    for m1, m2 in pairs:
        ov = [(a, b) for m, a, b in OVERRIDES if m == m1]
        for kind, a, b in [('func', F['CODE1', m1], F['CODE2', m2])] + [(s, G['CODE1', m1, s], G['CODE2', m2, s]) for s in ('data', 'bss')]:
            a = sorted(a); b = sorted(b)
            for x, y in ov:
                ia = [t for t in a if t[1] == x]; ib = [t for t in b if t[1] == y]
                if ia and ib: a.remove(ia[0]); b.remove(ib[0]); rows.append((kind, m1, x, ia[0][2], m2, y, ib[0][2], 'override'))
            if kind == 'func' and m1[0] == 'a':            # assembler: same assembler, so equal routines have equal sizes; align on size
                sm = difflib.SequenceMatcher(None, [t[2] for t in a], [t[2] for t in b], autojunk=False); pa = set(); pb = set()
                for i, j, n in sm.get_matching_blocks():
                    for k in range(n): rows.append((kind, m1, a[i + k][1], a[i + k][2], m2, b[j + k][1], b[j + k][2], 'ok')); pa.add(i + k); pb.add(j + k)
                ra = [t for k, t in enumerate(a) if k not in pa]; rb = [t for k, t in enumerate(b) if k not in pb]
                for t in list(ra):                         # a routine at another place in the file: unique equal size
                    c = [u for u in rb if u[2] == t[2]]
                    if len(c) == 1 and sum(1 for u in ra if u[2] == t[2]) == 1: rows.append((kind, m1, t[1], t[2], m2, c[0][1], c[0][2], 'moved')); ra.remove(t); rb.remove(c[0])
                rows += [(kind, m1, t[1], t[2], m2, '', '', 'only1') for t in ra] + [(kind, m1, '', '', m2, t[1], t[2], 'only2') for t in rb]
                continue
            if kind == 'func':                             # C: other compiler, sizes differ a little; align the size sequences
                for p, q in align(a, b):
                    rows.append((kind, m1, p[1] if p else '', p[2] if p else '', m2, q[1] if q else '', q[2] if q else '',
                                 'only2' if not p else 'only1' if not q else 'ok' if p[2] == q[2] else 'size'))
                continue
            for k in range(max(len(a), len(b))):
                p = a[k] if k < len(a) else None; q = b[k] if k < len(b) else None
                rows.append((kind, m1, p[1] if p else '', p[2] if p else '', m2, q[1] if q else '', q[2] if q else '',
                             'only2' if not p else 'only1' if not q else 'ok' if p[2] == q[2] else 'size'))
    rows += [('extra', m1, a, '', m2, b, '', 'extra: ' + w) for m1, a, m2, b, w in EXTRA]
    return pairs, rows

def modules():
    """{CODE.2 module: CODE.1 module}"""
    out = dict(MODULES)
    for r in csv.reader(open(os.path.join(D, 'twins.csv'))):
        if r[0] in ('func', 'data', 'bss'): out[r[4]] = r[1]
    return out

def mapping():
    """{CODE.2 name: CODE.1 name} for every paired symbol (the C spelling of a name; assembler publics as they are)"""
    out = {}
    for r in csv.reader(open(os.path.join(D, 'twins.csv'))):
        if r[0] != 'kind' and r[2] and r[5]: out[r[5]] = r[2]
    return out

if __name__ == '__main__':
    pairs, rows = table()
    with open(os.path.join(D, 'twins.csv'), 'w', newline='') as f:
        w = csv.writer(f, lineterminator='\n'); w.writerow(['kind', 'module1', 'name1', 'size1', 'module2', 'name2', 'size2', 'check']); w.writerows(rows)
    c = collections.Counter((r[0], r[7].split(':')[0]) for r in rows)
    print('%d twin module pairs, %d rows: %s' % (len(pairs), len(rows), ', '.join('%s %s %d' % (k[0], k[1], v) for k, v in sorted(c.items()))))
    for m1, m2 in pairs:
        r = [x for x in rows if x[1] == m1 and x[0] == 'func']
        print('  %s / %s: %d functions paired, %d same size, %d unpaired' % (m1, m2, sum(1 for x in r if x[2] and x[5]), sum(1 for x in r if x[7] == 'ok'), sum(1 for x in r if x[7].startswith('only'))))
