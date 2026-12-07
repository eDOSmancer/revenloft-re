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
import sys, os, re, csv, collections, bisect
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
# functions that name others only to take their addresses (step 3.13: sys_register_hooks, src/engine/core/hostreg.c, hands
# the handlers' logic halves to the platform): only what they call (a name followed by its argument list) counts
ADDRESS_ONLY = {'sys_register_hooks'}
def phase3_functions(prog, known, G):
    """functions made in phase 3 (from step 3.2a: the logic halves of the handlers): the C functions of the @modular
    regions of prog whose names the inventory (the original modules' fragments) does not have, read with the original
    names, as records like the inventory's; a call of one is found by its name (it has no FUN_ token), also in the
    bodies of the original functions (the shells that call it)"""
    sys.path.insert(0, os.path.join(I.ROOT, 'tools')); import fragments, names, tempfile
    tr = names.translator(prog); recs = []; incmac = {}
    for h in sorted(os.listdir(os.path.join(I.ROOT, 'include'))): I.macros(I.strip(open(os.path.join(I.ROOT, 'include', h), errors='replace').read())[0], incmac)
    syms, segs, table = I.readmap(prog)                              # the data objects of the map, as the inventory finds them
    dbase = next(int(m.group(1), 16) - o for o, nm, _ in segs[2] for m in [re.match(r'DAT_([0-9a-f]{8})$', nm)] if m)
    bss0 = dbase + next(o for nm, s_, o, z in table if nm == '_BSS'); dend = dbase + max(o + z for nm, s_, o, z in table if s_ == 2)
    daddr = [dbase + o for o, _, _ in segs[2]]
    def owner(a):
        k = bisect.bisect_right(daddr, a) - 1
        if k < 0 or not dbase <= a < dend: return None
        o, nm, mod = segs[2][k]
        if (prog, nm) not in G:
            G[(prog, nm)] = dict(prog=prog, object=nm, addr='%08x' % (dbase + o), size=(daddr[k + 1] if k + 1 < len(daddr) else dend) - dbase - o,
                                 seg='bss' if dbase + o >= bss0 else 'data', owner=mod, users=collections.defaultdict(set))
        return nm
    for f in fragments.source_files():
        if not f.endswith('.c') or not any(r.kind == 'modular' and prog in r.progs() for r in fragments.regions(f)): continue
        with tempfile.NamedTemporaryFile('w', suffix='.c', delete=False) as t: t.write(tr(f, fragments.modular_text(prog, f)))
        try: funs, mac = I.cfile(t.name, incmac)[:2]       # the whole text the modular build compiles: its macros count
        finally: os.unlink(t.name)
        for name, line, nl, body, b0, b1 in funs:
            if name in known: continue
            globs = sorted(t for t in I.expand(set(re.findall(r'\b\w+\b', body)), mac) if I.GLOB.match(t))
            objs = {}
            for t in globs:
                a = int(I.ADDR.search(t).group(1), 16)
                o = owner(a)
                if o: objs[o] = (o,)
            recs.append(dict(prog=prog, module='phase3:' + f, kind='c', name=name, calls=[], globs=globs, objs=objs, body=body))
    new = {r['name'] for r in recs}
    for r in recs: r['calls'] = sorted(t for t in set(re.findall(r'\b\w+\b' if r['name'] not in ADDRESS_ONLY else r'\b(\w+)\s*\(', r['body'])) if (re.match(r'_?FUN_[0-9a-f]{8}$', t) or t in new) and t != r['name'])
    return recs, new

def hosted(prog):
    """[(caller, registered function)]: a call through a hook table counted as a call of what is registered there -
    the platform's host table (pfhost.c's pf_host_X forwards to host_table.member, hostreg.c sets pf.member =
    function) and REGISTERED (original names where the symbol database has one)"""
    disp = dict((m.group(2), m.group(1)) for m in re.finditer(r'\b(pf_host_\w+)\([^)]*\)\s*\{[^}]*\bhost_table\.(\w+)\(',
                open(os.path.join(I.ROOT, 'src', 'platform', 'common', 'pfhost.c')).read()))
    reg = dict(re.findall(r'\bpf\.(\w+)\s*=\s*(?:\((?:[^()]|\([^)]*\))*\)\s*)?(\w+)\s*;', open(os.path.join(I.ROOT, 'src', 'engine', 'core', 'hostreg.c')).read()))
    orig = {r['new']: r['original'] for r in csv.DictReader(open(os.path.join(I.ROOT, 'names', prog + '.csv'), newline=''))}
    out = [(disp[m], orig.get(f, f)) for m, f in reg.items() if m in disp]
    # the hooks of the engine that the application registers (steps 3.3, 3.12, 3.9z): the engine clock's tick hook
    # (clock_set_tick_hook in CODE.2 game_init / CODE.1 main), the pointer's game hooks (pointer_register,
    # src/game/ui/pointer.c: held_click_ended in mouse_on_event, target_at in cursor_show)
    for caller, fn in REGISTERED[prog]: out.append((orig.get(caller, caller), orig.get(fn, fn)))
    return out
REGISTERED = {'CODE1': [('clock_on_tick', 'app_tick_hook')],
              'CODE2': [('clock_on_tick', 'clock_tick_hook'), ('mouse_on_event', 'move_reset_limits'), ('cursor_show', 'view_target_at_cursor')]}

for prog in I.PROGS:
    fs = {r['name']: r for r in allF if r['prog'] == prog}
    p3, p3names = phase3_functions(prog, set(fs), G)
    for r in p3: fs[r['name']] = r; bodies[(prog, r['name'])] = ('c', r['body'])
    for n, r in list(fs.items()):                                    # calls of the new functions from the original ones
        if r['module'].startswith('phase3:'): continue
        extra = p3names & set(re.findall(r'\b\w+\b', bodies.get((prog, n), ('c', ''))[1]))
        if extra: r['calls'] = sorted(set(r['calls']) | extra)
    # step 3.13: the platform's shells reach the engine through the host table (src/platform/common/pfhost.c): a call of a
    # dispatcher pf_host_X is a call of the function the engine registers for it (src/engine/core/hostreg.c); the same
    # for the engine's hooks that the application registers (REGISTERED)
    for disp, fn in hosted(prog):
        if disp in fs and fn in fs and fn not in fs[disp]['calls']: fs[disp]['calls'] = sorted(set(fs[disp]['calls']) | {fn})
    if p3: print('%s: phase 3 functions (@modular regions): %s' % (prog, ' '.join(sorted(p3names))))
    def closure(roots, cut=()):
        seen = set(roots); todo = list(roots)
        while todo:
            for c in fs[todo.pop()]['calls']:
                if c in fs and c not in seen and fs[c]['module'] not in cut: seen.add(c); todo.append(c)
        return seen
    H = {h: closure(r, CUT[prog] if h == 'mouse' else ()) for h, r in ROOTS[prog].items()}
    allroots = [x for r in ROOTS[prog].values() for x in r]
    # the logic half a phase 3 split took out of a root (handler) counts as the root: the main side reaches the roots
    # only through the install routines (the address of the handler), and a root is not counted on the main side
    todo = list(allroots)
    while todo:
        for c in fs[todo.pop()]['calls']:
            if c in p3names and c not in allroots: allroots.append(c); todo.append(c)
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
