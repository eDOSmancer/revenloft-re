#!/usr/bin/env python3
"""Experiments 10-12 of docs/REFACTOR.md section 5.2 (scratch clone only).

usage: split.py TREE split PROG MODULE FUNCTION NEWMODULE   cut MODULE.c ahead of FUNCTION into a second object NEWMODULE
                                                            (linked right behind it; the new file gets the #include lines)
       split.py TREE swap  PROG MODULE FUNC_A FUNC_B        exchange two adjacent functions (parts between `---- from` marks)
Used with: split CODE1 m161c0 FUN_00016320 m16320 (paragraph-aligned), ... FUN_0001633c m1633c (not aligned);
swap CODE1 m161c0 FUN_00016304 FUN_00016320, CODE2 m411e0 FUN_000412ec FUN_00041304, CODE2 m2af90 FUN_0002b394 FUN_0002b3f8."""
import sys, re, os
tree, cmd, prog, mod = sys.argv[1:5]; path = os.path.join(tree, 'src', prog, mod + '.c')
L = open(path, errors='surrogateescape').read().split('\n'); marks = [i for i, l in enumerate(L) if l.startswith('/* ---- from')] + [len(L)]
def part(fn):
    k = next(i for i, l in enumerate(L) if re.match(r'\w.*\b%s\(' % fn, l) and not l.startswith('extern'))
    a = max(m for m in marks if m <= k); return a, marks[marks.index(a) + 1]
if cmd == 'split':
    fn, new = sys.argv[5:7]; k = part(fn)[0]; inc = [l for l in L[:marks[0]] if re.match(r'\s*#\s*(include|define)', l)]
    open(path, 'w', errors='surrogateescape').write('\n'.join(L[:k]) + '\n')
    open(os.path.join(tree, 'src', prog, new + '.c'), 'w', errors='surrogateescape').write('\n'.join(inc + L[k:]))
    o = os.path.join(tree, 'link', prog, 'order.txt'); out = []
    for l in open(o):
        out.append(l)
        if l.split()[:2] == ['c', mod]: out.append(l.replace(mod, new, 1))
    open(o, 'w').write(''.join(out)); print('cut at line', k + 1)
    lst = os.path.join(tree, 'link', 'exact', prog)                     # fragment lists of the exact build (0.5)
    if os.path.isdir(lst): open(os.path.join(lst, new + '.lst'), 'w').write('src/%s/%s.c\n' % (prog, new))
elif cmd == 'swap':
    a0, a1 = part(sys.argv[5]); b0, b1 = part(sys.argv[6]); assert a1 == b0, 'not adjacent'
    open(path, 'w', errors='surrogateescape').write('\n'.join(L[:a0] + L[b0:b1] + L[a0:a1] + L[b1:]))
else: raise SystemExit(__doc__)
