#!/usr/bin/env python3
"""Header simulation per module (docs/REFACTOR.md, experiment E8): how much of a module's code changes when the first
declaration of its externals moves to the top of the file, as a shared header would do.

usage: hoisttest.py SCRATCH_TREE REFERENCE_TREE PROG MODULE [MODULE ...]      (PROG: CODE.1 or CODE.2)
The SCRATCH_TREE must already be transformed with `xform.py TREE hoist`.  For each module: compile; while the compiler
reports errors, drop the hoisted lines the messages point at (a line of the hoisted block, or a hoisted line naming
the symbol of the message) and compile again; then compare the object with the reference build's object."""
import sys, os, re
tree, ref, prog = sys.argv[1:4]
sys.path.insert(0, os.path.join(tree, 'tools')); sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import build, objdiff
build.ROOT = os.path.abspath(tree); cfg = build.config(); d = build.PROGRAMS[prog]['dir']; work = os.path.join(build.ROOT, 'build', d, 'cc')
flags = {n: a for k, n, a in build.order(prog) if k == 'c'}
for mod in sys.argv[4:]:
    src = os.path.join(tree, 'src', d, mod + '.c'); dropped = 0
    for it in range(12):
        lines = open(src, errors='surrogateescape').read().split('\n'); h0 = next(k for k, l in enumerate(lines) if 'hoisted declarations' in l)
        h1 = h0 + 1
        while h1 < len(lines) and lines[h1].startswith('extern'): h1 += 1
        try: build.compile_c(cfg, prog, mod, flags[mod], work); break
        except SystemExit as e:
            drop = set()
            for m in re.finditer(r"\((\d+)\): Error! \w+: (.*)", str(e)):
                n = int(m.group(1)) - 1; names = re.findall(r"'(\w+)'", m.group(2))
                if h0 < n < h1: drop.add(n)
                drop |= {k for k in range(h0 + 1, h1) if any(re.search(r'\b%s\b' % re.escape(x), lines[k]) for x in names)}
            if not drop: print('%s: errors not attributable\n%s' % (mod, str(e)[-400:])); break
            dropped += len(drop); open(src, 'w', errors='surrogateescape').write('\n'.join(l for k, l in enumerate(lines) if k not in drop))
    obj = os.path.join(work, mod.upper() + '.OBJ')
    if not os.path.exists(obj): print('%-8s no object' % mod); continue
    a = objdiff.load(os.path.join(ref, 'build', d, 'cc', mod.upper() + '.OBJ')); b = objdiff.load(obj); v, why = objdiff.verdict(a, b)
    nf = ''
    if v == 'code':                                   # count the functions whose bytes differ
        x, y = a['segs']['_TEXT'], b['segs']['_TEXT']; pa = a['pubs']['_TEXT']; pb = dict((n, o) for o, n in b['pubs']['_TEXT']); bad = 0
        eb = sorted(pb.values()) + [len(y)]
        for i, (o, n) in enumerate(pa):
            e = pa[i + 1][0] if i + 1 < len(pa) else len(x)
            if n not in pb: bad += 1; continue
            o2 = pb[n]; e2 = eb[eb.index(o2) + 1]
            bad += bytes(x[o:e]) != bytes(y[o2:e2])
        nf = '  [%d of %d functions with other bytes; same-size module: %s]' % (bad, len(pa), len(x) == len(y))
    print('%-8s hoisted %3d (dropped %2d after errors)  %-7s %s%s' % (mod, h1 - h0 - 1, dropped, v, why, nf))
