#!/usr/bin/env python3
"""Data shared between interrupt-level code and the rest (docs/REFACTOR.md, section 5.8): the review checklist for
the one thing the handler tests cannot show - a handler interrupting other code in the middle of an update.

usage: tools/refactor/isrshared.py        writes docs/refactor/isr_shared.csv and prints the counts (run after `make`)

Handler context = the handler and everything it calls (textual call graph), per handler:
  timer     the int 8 handler             keyboard  the int 9 handler
  mouse     the mouse driver callback; its call tree is cut at the resource manager, the memory and file modules and
            the sound modules (the cursor sprite is fetched through the resource cache: listed as one item instead)
Main context = everything reachable from main (functions called from both contexts are in both).
An object is listed if a handler-context function and a main-context function reference it.  "writes" is a text
heuristic (assignment, ++/--, compound assignment to the name; a `mov`/`inc`/`or`... with the name as destination in
assembler).  step = "single" for a scalar of at most 4 bytes (one store or one read-modify-write instruction on this
CPU; an interrupt cannot fall inside it), "multi" for arrays, records and anything larger."""
import sys, os, re, csv, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import inventory as I
ROOTS = {'CODE1': dict(timer=['LAB_00017f5c'], keyboard=['FUN_000180bc'], mouse=['FUN_00016104']),
         'CODE2': dict(timer=['LAB_00040708'], keyboard=['LAB_000408f8'], mouse=['FUN_00037894'])}
CUT = {'CODE1': ('m184d0', 'm172d0', 'm161c0', 'm16f10', 'm1b060', 'm1c2d0', 'a1e3b4', 'm1f750', 'a1db80', 'm1e0d0', 'm1e190', 'm10010', 'm15d90', 'm1ede0'),
       'CODE2': ('m3e340', 'm3f960', 'm411e0', 'm40d80', 'm38210', 'm37d20', 'a45680', 'a476f0', 'm474e0', 'm47590')}
WRITE = r'(?:\b%s\b\s*(?:\[[^\]]*\]|\.\w+|->\w+)*\s*(?:=(?!=)|\+\+|--|[-+*/|&^%%]=|<<=|>>=)|(?:\+\+|--)\s*\(?\s*\b%s\b)'
AWRITE = r'^\s*(?:mov|inc|dec|add|sub|or|and|xor|xchg|not|neg|shl|shr|stos\w*)\s+(?:byte|word|dword)?\s*(?:ptr)?\s*\[?[^,;\n]*\b%s\b'
# the paths below are logical module names (src/<PROG>/<module>.c|.asm); inventory._read assembles each module from its
# fragments in the phase 2 tree and applies the original names, so no direct src/<PROG>/ file is needed
allF, allM, G = I.run(); rows = []
bodies = {}
for prog in I.PROGS:
    inc = {}
    for kind, mod, flags in I.order(prog):
        if kind == 'c':
            funs = I.cfile(os.path.join(I.ROOT, 'src', prog, mod + '.c'), inc)[0]
            for name, line, nl, body, b0, b1 in funs: bodies[(prog, name)] = ('c', body)
        elif kind == 'asm' and mod != 'xib':
            for name, line, nl, body in I.asmfile(os.path.join(I.ROOT, 'src', prog, mod + '.asm'))[0]: bodies[(prog, name)] = ('asm', body)
for prog in I.PROGS:
    fs = {r['name']: r for r in allF if r['prog'] == prog}
    def closure(roots, cut=()):
        seen = set(roots); todo = list(roots)
        while todo:
            for c in fs[todo.pop()]['calls']:
                if c in fs and c not in seen and fs[c]['module'] not in cut: seen.add(c); todo.append(c)
        return seen
    H = {h: closure(r, CUT[prog] if h == 'mouse' else ()) for h, r in ROOTS[prog].items()}
    allroots = [x for r in ROOTS[prog].values() for x in r]
    main = closure(['main'])
    def writes(fn, tokens):
        kind, body = bodies.get((prog, fn), ('c', ''))
        return any(re.search((AWRITE if kind == 'asm' else WRITE % (re.escape(t), re.escape(t))) if kind == 'c' else AWRITE % re.escape(t), body, re.M) for t in tokens)
    for h, hset in H.items():
        objs = collections.defaultdict(lambda: [set(), set()])
        for n in hset:
            for obj in fs[n]['objs']: objs[obj][0].add(n)
        for n in main:
            for obj in fs[n]['objs']: 
                if obj in objs: objs[obj][1].add(n)
        for obj, (hf, mf) in sorted(objs.items()):
            only_main = mf - set(allroots)
            if not only_main: continue
            g = G[(prog, obj)]; size = int(g['size'])
            tok = lambda f: [t for t in fs[f]['globs'] if I.ADDR.search(t) and g['addr'] <= I.ADDR.search(t).group(1) < '%08x' % (int(g['addr'], 16) + max(size, 1))]
            hw = sorted(f for f in hf if writes(f, tok(f))); mw = sorted(f for f in only_main if writes(f, tok(f)))
            rows.append([prog, h, obj, g['addr'], size, g['owner'], 'single' if size <= 4 else 'multi', len(hf), len(hw), len(only_main), len(mw),
                         ' '.join(sorted(hf)[:8]), ' '.join(sorted(only_main)[:8])])
    print('%s: handler context functions: %s' % (prog, ', '.join('%s %d' % (h, len(s)) for h, s in H.items())))
with open(os.path.join(I.OUT, 'isr_shared.csv'), 'w', newline='') as f:
    w = csv.writer(f, lineterminator='\n'); w.writerow('prog handler object addr size owner step handler_functions handler_writers main_functions main_writers handler_users main_users'.split()); w.writerows(rows)
for prog in I.PROGS:
    for h in ('timer', 'keyboard', 'mouse'):
        r = [x for x in rows if x[0] == prog and x[1] == h]
        wr = [x for x in r if x[8] or x[10]]
        print('%s %-8s shared objects %3d; written on at least one side %3d (single-step %d, multi-step %d); written by the handler side %d' % (
            prog, h, len(r), len(wr), sum(x[6] == 'single' for x in wr), sum(x[6] == 'multi' for x in wr), sum(1 for x in r if x[8])))
print('distinct objects: %s' % ', '.join('%s %d' % (p, len({x[2] for x in rows if x[0] == p})) for p in I.PROGS))
