#!/usr/bin/env python3
"""Testability classes of every function (docs/REFACTOR.md, section 5.4), from docs/refactor/{functions,calls,globals,modules}.csv.

usage: tools/refactor/testability.py          writes docs/refactor/testability.csv and prints the counts

  class 4  hardware: the function itself uses a hardware / DOS service (int386, inline int, port I/O, cli/sti, interrupt
           handler, vector calls, video memory) or calls a C library function that does file, directory or DOS work
  class 3  needs the platform seam: not class 4, but its transitive callees reach a class 4 function or a blocking
           wait (it draws, reads input, opens files, waits for the timer, plays sound)
  class 2  state transforming: reaches no hardware; it or its callees reference more than MAXPURE data objects
  class 1  pure or nearly pure: reaches no hardware; at most MAXPURE data objects in the whole call tree

Calls into the fatal-error functions are not followed (a test replaces them by "fail the test").  The call graph is
textual (calls through function pointers are missing), and reading a platform-owned variable (tick counter, key
state, mouse record) is not "hardware": a test sets the variable.  Column `rand` says whether the call tree uses the
random generator (the test pins it with srand).  Assembler routines are classified by the same text rules, which
is weak for them (a routine that writes video memory through a pointer without port I/O counts as class 1 or 2);
the AIL run-time and driver loader (a1e3b4, m1f750, lines 338-1902 of a45680.asm) are class 4 as a whole.

Class 4 is split by the way it can be tested (column `sub`):
  handler     interrupt handlers and their install / restore / state functions (m40700, m17f50): fired by software
  callback    the mouse driver callback stub and its install call: entered through an assembler thunk
  device      talks to a device or to DOS (video ports and memory, DPMI, int 33h polls, file calls): runs for real on
              the emulated machine inside a DOS test executable
  thirdparty  the AIL sound library: not tested; kept quiet by configuration"""
import csv, os, collections
D = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'docs', 'refactor')
MAXPURE = 2
IOLIB = set('open creat close read write lseek unlink access chdir mkdir getcwd exit getenv sound nosound inp outp fputc fflush int386 int386x '
            '_dos_findfirst _dos_findnext _dos_findclose _dos_setdrive _dos_getdrive _dos_getdiskfree _dos_setvect _dos_getvect _dos_allocmem '
            '_dos_freemem _harderr _disable _enable _memmax'.split())
HARD = ('int386', 'int ', 'inp', 'outp', 'in:', 'out:', 'cli/sti', 'iret', 'setvect', 'getvect', '__interrupt', 'pragma-code', '0xA0000', 'sound()', 'dosmem', '10h', '21h')
FATAL = {'CODE1': {'FUN_00019814', 'FUN_00017184'}, 'CODE2': {'FUN_0003f580'}}          # fatal error exits (CODE.2's memory twin is added by position)
BLOCK = {'CODE1': {'FUN_000187d8', 'FUN_000182c0'}, 'CODE2': {'FUN_0003e614', 'FUN_00040aec'}}   # busy-waits on the tick counter / the keyboard handler
F = list(csv.DictReader(open(os.path.join(D, 'functions.csv')))); C = list(csv.DictReader(open(os.path.join(D, 'calls.csv'))))
G = list(csv.DictReader(open(os.path.join(D, 'globals.csv')))); M = {(r['prog'], r['module']): r for r in csv.DictReader(open(os.path.join(D, 'modules.csv')))}
rows = []
for prog in ('CODE1', 'CODE2'):
    fs = {f['name']: f for f in F if f['prog'] == prog}
    a = [f['name'] for f in F if f['prog'] == 'CODE1' and f['module'] == 'm16f10']; b = [f['name'] for f in F if f['prog'] == 'CODE2' and f['module'] == 'm40d80']
    if prog == 'CODE2' and len(a) == len(b): FATAL[prog].add(b[a.index('FUN_00017184')])
    callees = collections.defaultdict(set)
    for c in C:
        if c['prog'] == prog and c['callee'] in fs and c['callee'] not in FATAL[prog]: callees[c['caller']].add(c['callee'])
    objs = collections.defaultdict(set)
    for g in G:
        if g['prog'] != prog: continue
        pass
    # objects per function: globals.csv has them per module only as counts, so take the function's own count and close over callees
    own = {n: int(f['nglobals']) for n, f in fs.items()}
    hard = {}
    for n, f in fs.items():
        sv = [s.split(':')[0] for s in f['services'].split()]
        h = [s for s in sv if s not in ('rep-string', 'selfmod', '__far')] + [l for l in f['libcalls'].split() if l in IOLIB]
        if n in BLOCK[prog]: h.append('blocking wait')
        if f['module'] in ('a1e3b4', 'm1f750') or (f['module'] == 'a45680' and 338 <= int(f['line']) <= 1902): h.insert(0, 'sound driver (AIL)')
        if h: hard[n] = h[0]
    def closure(n):
        seen = {n}; todo = [n]
        while todo:
            for c in callees[todo.pop()]:
                if c not in seen: seen.add(c); todo.append(c)
        return seen
    for n, f in fs.items():
        cl = closure(n); rand = any('rand' in fs[c]['libcalls'].split() or 'srand' in fs[c]['libcalls'].split() for c in cl); nobj = sum(own[c] for c in cl)
        if n in hard and n not in BLOCK[prog]: k = 4; why = hard[n]
        else:
            via = next((c for c in sorted(cl) if c in hard), None)
            if via: k = 3; why = 'reaches %s (%s: %s)' % (via, fs[via]['module'], hard[via])
            elif nobj > MAXPURE: k = 2; why = '%d data object references in the call tree' % nobj
            else: k = 1; why = '%d data object references' % nobj
        sub = ''
        if k == 4:                                   # how a class 4 function can be tested (docs/REFACTOR.md, section 5.8)
            if why.startswith('sound driver'): sub = 'thirdparty'
            elif f['module'] in ('m40700', 'm17f50'): sub = 'handler'
            elif n in ('FUN_00037894', 'FUN_00016104', 'FUN_0002a064', 'FUN_00015230'): sub = 'callback'
            else: sub = 'device'
        rows.append(dict(prog=prog, module=f['module'], kind=f['kind'], name=n, size=f['size'], cls=k, sub=sub, rand=int(rand), calltree=len(cl) - 1, why=why, layer=M[(prog, f['module'])]['layer']))
with open(os.path.join(D, 'testability.csv'), 'w', newline='') as f:
    w = csv.writer(f, lineterminator='\n'); w.writerow('prog module kind name size class sub rand calltree why'.split())
    for r in rows: w.writerow([r['prog'], r['module'], r['kind'], r['name'], r['size'], r['cls'], r['sub'], r['rand'], r['calltree'], r['why']])
for kind in ('c', 'asm'):
    for prog in ('CODE1', 'CODE2'):
        c = collections.Counter(r['cls'] for r in rows if r['prog'] == prog and r['kind'] == kind)
        b = collections.Counter(); 
        for r in rows:
            if r['prog'] == prog and r['kind'] == kind: b[r['cls']] += int(r['size'] or 0)
        print('%s %-3s functions per class 1..4: %s  (bytes: %s)' % (prog, kind, ' '.join('%4d' % c[k] for k in (1, 2, 3, 4)), ' '.join('%6d' % b[k] for k in (1, 2, 3, 4))))
for prog in ('CODE1', 'CODE2'):
    for lay in ('game', 'app', 'engine', 'resource', 'platform', 'thirdparty'):
        c = collections.Counter(r['cls'] for r in rows if r['prog'] == prog and r['layer'] == lay and r['kind'] == 'c')
        if c: print('%s C functions of layer %-10s class 1..4: %s' % (prog, lay, ' '.join('%4d' % c[k] for k in (1, 2, 3, 4))))
    c = collections.Counter(r['cls'] for r in rows if r['prog'] == prog and r['kind'] == 'c' and r['rand'])
    print('%s C functions whose call tree uses rand/srand, class 1..4: %s' % (prog, ' '.join('%4d' % c[k] for k in (1, 2, 3, 4))))
for prog in ('CODE1', 'CODE2'):
    c = collections.Counter((r['kind'], r['sub']) for r in rows if r['prog'] == prog and r['cls'] == 4)
    print('%s class 4 by way of testing (C / asm): %s' % (prog, ', '.join('%s %d / %d' % (x, c[('c', x)], c[('asm', x)]) for x in ('handler', 'callback', 'device', 'thirdparty'))))
print('per module (class 1 / 2 / 3 / 4):')
for (prog, mod), m in M.items():
    c = collections.Counter(r['cls'] for r in rows if r['prog'] == prog and r['module'] == mod)
    print('  %s %-7s %-10s %3d %3d %3d %3d   %s' % (prog, mod, m['layer'], c[1], c[2], c[3], c[4], m['does'][:70]))
