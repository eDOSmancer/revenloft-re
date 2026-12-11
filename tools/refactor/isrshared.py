#!/usr/bin/env python3
"""Data shared between interrupt-level code and the rest (docs/REFACTOR.md, section 5.8): the review checklist for
the one thing the handler tests cannot show - a handler interrupting other code in the middle of an update.

usage: tools/refactor/isrshared.py              writes docs/refactor/isr_shared.csv and prints the counts (run after `make`)
       ... --path=NAME                           also prints a call path from each handler that reaches the function NAME
       tools/refactor/isrshared.py --fix=B1123  the same for the build with those switches of include/fixes.h on (phase 6,
                                                tools/fixes.py): docs/refactor/isr_shared-B1123.csv

The sources are read as the build compiles them: a conditional on a switch of include/fixes.h (#if / #elif FIX_<id>,
#else, #endif) keeps the branch of the configuration (default: every switch off) - lines of the other branch are
blanked.

Handler context = the handler and everything it calls (textual call graph), per handler:
  timer     the int 8 handler             keyboard  the int 9 handler
  mouse     the mouse driver callback; its call tree is cut at the resource manager, the memory and file modules and
            the sound modules (the cursor sprite is fetched through the resource cache: listed as one item instead)
Main context = everything reachable from main (functions called from both contexts are in both).
An object is listed if a handler-context function and a main-context function reference it.  "writes" is a text
heuristic (assignment, ++/--, compound assignment to the name; a `mov`/`inc`/`or`... with the name as destination in
assembler).  step = "single" for a scalar of at most 4 bytes (one store or one read-modify-write instruction on this
CPU; an interrupt cannot fall inside it), "multi" for arrays, records and anything larger.
Data of the phase-3 files (the @modular regions of the files the program links, link/modular/<PROG>/order.txt) that
has no original name - static data of a file (the input queue's slots, the host table, the tick hook pointer) and the
objects made after phase 2 - is listed under its own name, its size from its declaration (base types, arrays of a
literal or #defined count, structs defined in the same text; "?" otherwise, counted multi); a function of that file
(a public object: of any phase-3 file) that names it uses it.
Lane 6.D: with FIX_B1123 the drain of the input ring (input_drain) applies the logic functions that
sys_register_hooks hands input_set_appliers: counted as calls of input_drain."""
import sys, os, re, csv, collections, bisect
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import inventory as I
sys.path.insert(0, os.path.join(I.ROOT, 'tools')); import fixes as FX
FIXON = []; WHY = []
for a in sys.argv[1:]:
    if a.startswith('--fix='): FIXON = FX.parse(a[6:])
    elif a.startswith('--path='): WHY.append(a[7:])        # print a call path from each handler root to this function
    else: raise SystemExit(__doc__)

def fixfilter(text, on=None):
    """text with the conditionals on the switches of include/fixes.h resolved for the switches `on` (default FIXON):
    the lines of a branch not taken and the directives themselves blanked (line numbers kept); other conditionals
    are left as they are (their lines kept, as before)"""
    on = set(FIXON if on is None else on); out = []; st = []          # frames: [is_fix, active, taken]
    def live(): return all(f[1] for f in st)
    for l in text.split('\n'):
        m = re.match(r'\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b\s*(.*)', l)
        d = m.group(1) if m else None; cond = m.group(2).split('/*')[0].strip() if m else ''
        fx = re.fullmatch(r'FIX_(B\d+)', cond)
        if d in ('if', 'ifdef', 'ifndef'):
            if d == 'if' and fx: v = fx.group(1) in on; st.append([True, v, v]); out.append(''); continue
            st.append([False, True, True]); out.append(l if live() else ''); continue
        if d == 'elif' and st and st[-1][0]:
            f = st[-1]; v = (not f[2]) and (fx.group(1) in on if fx else True); f[1] = v; f[2] = f[2] or v; out.append(''); continue
        if d == 'else' and st and st[-1][0]:
            f = st[-1]; f[1] = not f[2]; f[2] = True; out.append(''); continue
        if d == 'endif' and st:
            f = st.pop(); out.append('' if f[0] or not live() else l); continue
        out.append(l if live() else '')
    return '\n'.join(out)
_read0 = I._read
I._read = lambda path: fixfilter(_read0(path))       # the original modules' text (their fragments) as the build compiles it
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
        with tempfile.NamedTemporaryFile('w', suffix='.c', delete=False) as t: t.write(tr(f, fixfilter(fragments.modular_text(prog, f))))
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
    newobj_users(prog, recs, G)
    new = {r['name'] for r in recs}
    for r in recs: r['calls'] = sorted(t for t in set(re.findall(r'\b\w+\b' if r['name'] not in ADDRESS_ONLY else r'\b(\w+)\s*\(', r['body'])) if (re.match(r'_?FUN_[0-9a-f]{8}$', t) or t in new) and t != r['name'])
    return recs, new

BASE = {'char': 1, 'short': 2, 'int': 4, 'long': 4, 'unsigned': 4, 'signed': 4, 'float': 4, 'double': 8}
def decl_size(decl, text, defs):
    """the size of a file-scope object from its declaration (None: not known)"""
    if '(*' in decl: return 4                           # a function pointer
    m = re.match(r'(.*?)\b(\w+)\s*((?:\[[^\]]*\])*)\s*$', decl)
    if not m: return None
    ty, arr = m.group(1), m.group(3)
    if '(*' in decl or '*' in ty: n = 4
    else:
        sm = re.search(r'\bstruct\s+(\w+)', ty)
        if sm:
            body = re.search(r'\bstruct\s+%s\s*\{(.*?)\}\s*;' % sm.group(1), text, re.S)
            if not body: return None
            n = 0
            for mem in body.group(1).split(';'):
                mem = mem.strip()
                if not mem: continue
                parts = [x.strip() for x in mem.split(',')]
                head = parts[0]; base = re.match(r'(.*?)\b\w+\s*(?:\[[^\]]*\])*$', head)
                for k, x in enumerate(parts):
                    z = decl_size(x if k == 0 else (base.group(1) + ' ' + x if base else x), text, defs)
                    if z is None: return None
                    n += z
        else:
            words = [w for w in re.findall(r'\w+', ty) if w in BASE]
            if not words: return None
            n = 2 if 'short' in words else 1 if 'char' in words else BASE[words[-1]]
    for d in re.findall(r'\[([^\]]*)\]', arr):
        d = d.strip(); d = defs.get(d, d)
        if not re.fullmatch(r'\d+', d): return None
        n *= int(d)
    return n

def newobj_users(prog, recs, G):
    """the data of the phase-3 files of prog without an original name (see the module comment): G entries (object =
    its name, addr '', size from the declaration or '?') and the functions of recs that name them"""
    sys.path.insert(0, os.path.join(I.ROOT, 'tools')); import fragments
    files = [os.path.join(I.ROOT, l.split()[2]) for l in open(os.path.join(I.ROOT, 'link', 'modular', prog, 'order.txt'))
             if l.split() and l.split()[0] == 'c' and len(l.split()) > 2]
    pub = {}
    for f in files:
        if not os.path.exists(f) or not any(r.kind == 'modular' and prog in r.progs() for r in fragments.regions(f)): continue
        rel = os.path.relpath(f, I.ROOT).replace(os.sep, '/')
        text = I.strip(fixfilter(fragments.modular_text(prog, f)))[0]
        defs = dict(re.findall(r'^\s*#\s*define\s+(\w+)\s+(\d+)\b', text, re.M))
        flat = re.sub(r'^\s*#.*$', '', text, flags=re.M); depth = 0; stmt = ''; objs = {}; init = False
        for ch in flat:
            if ch == '{':
                if depth == 0: init = '=' in stmt         # an initialiser's braces: the declaration goes on behind them
                depth += 1; continue
            elif ch == '}':
                depth -= 1
                if depth == 0 and not init: stmt = ''
                continue
            if depth: continue
            if ch == ';':
                st_ = ' '.join(stmt.split()); stmt = ''; init = False
                if not st_ or st_.startswith(('typedef', 'extern')) or re.search(r'\w\s*\([^*]', st_.split('=')[0]): continue
                st_ = st_.split('=')[0].strip()
                if re.match(r'struct\s+\w+\s*$', st_): continue
                head = re.match(r'(.*?)\b(\w+)\s*((?:\[[^\]]*\])*)$', st_) if '(*' not in st_ else re.match(r'(.*\(\s*\*\s*)(\w+)(\s*\).*)$', st_)
                if not head: continue
                name = head.group(2)
                if I.GLOB.match(name) or name in ('void',): continue
                parts = [x.strip() for x in st_.split(',')] if '(' not in st_ else [st_]
                base = re.match(r'(.*?)\b\w+\s*(?:\[[^\]]*\])*$', parts[0])
                for k, x in enumerate(parts):
                    decl = x if k == 0 else (base.group(1) + ' ' + x if base else x)
                    nm = re.search(r'\(\s*\*\s*(\w+)', decl) if '(*' in decl else re.search(r'\b(\w+)\s*(?:\[[^\]]*\])*$', decl)
                    if not nm: continue
                    objs[nm.group(1)] = (decl_size(decl, text, defs), decl.lstrip().startswith('static'))
            else: stmt += ch
        for nm, (sz, static) in objs.items():
            key = nm if not static else '%s:%s' % (rel, nm)
            G[(prog, key)] = dict(prog=prog, object=key, addr='', size=sz if sz is not None else '?', seg='?', owner='phase3:' + rel,
                                 users=collections.defaultdict(set), pseudo=nm)
            if not static: pub[nm] = key
            for r in recs:
                if (r['module'] == 'phase3:' + rel or not static) and re.search(r'\b%s\b' % re.escape(nm), r['body']): r['objs'][key] = (key,)

def hosted(prog):
    """[(caller, registered function)]: a call through a hook table counted as a call of what is registered there -
    the platform's host table (pfhost.c's pf_host_X forwards to host_table.member, hostreg.c sets pf.member =
    function) and REGISTERED (original names where the symbol database has one)"""
    sys.path.insert(0, os.path.join(I.ROOT, 'tools')); import fragments
    disp = dict((m.group(2), m.group(1)) for m in re.finditer(r'\b(pf_host_\w+)\([^)]*\)\s*\{[^}]*\bhost_table\.(\w+)\(',
                open(os.path.join(I.ROOT, 'src', 'platform', 'common', 'pfhost.c')).read()))
    hr = fixfilter(fragments.modular_text(prog, os.path.join(I.ROOT, 'src', 'engine', 'core', 'hostreg.c')))
    for nm, val in re.findall(r'^\s*#\s*define\s+(\w+)\s+(\w+)\b', hr, re.M): hr = re.sub(r'(?<!define )\b%s\b' % nm, val, hr)
    reg = dict(re.findall(r'\bpf\.(\w+)\s*=\s*(?:\((?:[^()]|\([^)]*\))*\)\s*)?(\w+)\s*;', hr))
    orig = {r['new']: r['original'] for r in csv.DictReader(open(os.path.join(I.ROOT, 'names', prog + '.csv'), newline=''))}
    out = [(disp[m], orig.get(f, f)) for m, f in reg.items() if m in disp]
    # the hooks of the engine that the application registers (steps 3.3, 3.12, 3.9z): the engine clock's tick hook
    # (clock_set_tick_hook in CODE.2 game_init / CODE.1 main), the pointer's game hooks (pointer_register,
    # src/game/ui/pointer.c: held_click_ended in mouse_on_event, target_at in cursor_show)
    for caller, fn in REGISTERED[prog]: out.append((orig.get(caller, caller), orig.get(fn, fn)))
    # FIX_B1123: the drain of the input ring applies what sys_register_hooks hands input_set_appliers
    for args in re.findall(r'\binput_set_appliers\s*\(([^;]*)\)\s*;', hr):
        for fn in (a.strip() for a in args.split(',')):
            if re.fullmatch(r'[A-Za-z_]\w*', fn): out.append(('input_drain', orig.get(fn, fn)))
    return out
REGISTERED = {'CODE1': [('clock_on_tick', 'app_tick_hook')],
              'CODE2': [('clock_on_tick', 'clock_tick_hook'), ('mouse_on_event', 'move_reset_limits'), ('mouse_on_click', 'move_reset_limits'),
                        ('cursor_show', 'view_target_at_cursor')]}

for prog in I.PROGS:
    fs = {r['name']: r for r in allF if r['prog'] == prog}
    p3, p3names = phase3_functions(prog, set(fs), G)
    for r in p3: fs[r['name']] = r; bodies[(prog, r['name'])] = ('c', r['body'])
    for key, g in list(G.items()):                                  # a public new object named by an original function too
        if key[0] != prog or not g.get('pseudo') or ':' in g['object']: continue
        for n, r in fs.items():
            if not r['module'].startswith('phase3:') and re.search(r'\b%s\b' % re.escape(g['pseudo']), bodies.get((prog, n), ('c', ''))[1]): r['objs'][g['object']] = (g['object'],)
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
    for want in WHY:
        for h, r in ROOTS[prog].items():
            prev = {x: None for x in r}; todo = list(r); cut = CUT[prog] if h == 'mouse' else ()
            while todo and want not in prev:
                n = todo.pop(0)
                for c in fs[n]['calls']:
                    if c in fs and c not in prev and fs[c]['module'] not in cut: prev[c] = n; todo.append(c)
            if want in prev:
                path = [want]
                while prev[path[-1]] is not None: path.append(prev[path[-1]])
                print('%s %s reaches %s: %s' % (prog, h, want, ' -> '.join(reversed(path))))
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
            g = G[(prog, obj)]; size = int(g['size']) if g['size'] != '?' else 0
            if g.get('pseudo'): tok = lambda f: [g['pseudo']]
            else: tok = lambda f: [t for t in fs[f]['globs'] if I.ADDR.search(t) and g['addr'] <= I.ADDR.search(t).group(1) < '%08x' % (int(g['addr'], 16) + max(size, 1))]
            hw = sorted(f for f in hf if writes(f, tok(f))); mw = sorted(f for f in only_main if writes(f, tok(f)))
            rows.append([prog, h, obj, g['addr'], g['size'] if g['size'] == '?' else size, g['owner'], 'single' if g['size'] != '?' and size <= 4 else 'multi', len(hf), len(hw), len(only_main), len(mw),
                         ' '.join(sorted(hf)[:8]), ' '.join(sorted(only_main)[:8])])
    print('%s: handler context functions: %s' % (prog, ', '.join('%s %d' % (h, len(s)) for h, s in H.items())))
if FIXON: print('switches on: %s' % ', '.join(FIXON))
with open(os.path.join(I.OUT, 'isr_shared%s.csv' % ('-' + '_'.join(FIXON) if FIXON else '')), 'w', newline='') as f:
    w = csv.writer(f, lineterminator='\n'); w.writerow('prog handler object addr size owner step handler_functions handler_writers main_functions main_writers handler_users main_users'.split()); w.writerows(rows)
for prog in I.PROGS:
    for h in ('timer', 'keyboard', 'mouse'):
        r = [x for x in rows if x[0] == prog and x[1] == h]
        wr = [x for x in r if x[8] or x[10]]
        print('%s %-8s shared objects %3d; written on at least one side %3d (single-step %d, multi-step %d); written by the handler side %d' % (
            prog, h, len(r), len(wr), sum(x[6] == 'single' for x in wr), sum(x[6] == 'multi' for x in wr), sum(1 for x in r if x[8])))
print('distinct objects: %s' % ', '.join('%s %d' % (p, len({x[2] for x in rows if x[0] == p})) for p in I.PROGS))
