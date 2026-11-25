#!/usr/bin/env python3
"""Phase 2 layout tool: cut the original modules into fragments and write them into the layered tree by a plan
(docs/REFACTOR.md 6.3; docs/refactor/layout-plan.txt; markers: tools/fragments.py).

usage: tools/refactor/relayout.py [--dry]     apply docs/refactor/layout-plan.txt to the tree
       tools/refactor/relayout.py csv         write docs/refactor/layout.csv (every function and data object:
                                              module, new file, fragment) from the tree as it is
                                              (the phase 2 record: no tool reads it; not rerun in phase 4 - the
                                              files made then hold @modular regions, which it does not list)

The tool reads every planned module's text as the exact build puts it together (so it can be run again on a tree it
wrote), cuts it into top-level items (tools/refactor/citems.py), and gives each item a file:
  - a function: the file the plan names for it (the module's default target unless an override matches its name);
  - an object definition (the /* BSS */ block and every initialised object): the module's definitions file;
  - preprocessor lines, declarations, comments: the file of the next function or object (the last one at the end).
Consecutive items of one module in one file form a fragment.  Twins (modules of both programs planned into one file):
the two item sequences are merged (longest common subsequence of the item texts); an item whose text is the same in
both is one shared fragment, the others stay per program.
For the modular build every file then gets, per program, what it needs to compile alone, in @modular regions ahead of
the fragment they precede, in the module's order: copies of the module's preprocessor lines and declarations that
precede its fragments and mention an identifier the file uses (transitively; #include and #pragma lines other than
`aux`, and conditional groups, always), prototypes of the module's functions defined ahead of a use in another file
(the definition's head), and extern declarations of the module's objects (the definition without its initialiser).
link/modular/<PROG>/order.txt is written as well: the code objects by layer (core, platform, res, engine, thirdparty, game,
app), then the "data spine" - every object that holds data (each module's definitions object, the assembler files,
the C library, xib) in the original link order, which keeps the data layout identical.
"""
import os, re, sys, csv, fnmatch, subprocess
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import fragments, citems
PLAN = os.path.join(ROOT, 'docs', 'refactor', 'layout-plan.txt')
LAYERS = ['core', 'platform', 'res', 'engine', 'thirdparty', 'game', 'app']

def read_plan():
    """{(prog, module): dict(target, defs, rules=[(glob, target)])} in plan order"""
    out = {}; cur = None
    for ln, l in enumerate(open(PLAN), 1):
        s = l.split('#')[0].rstrip()
        if not s.strip(): continue
        f = s.split()
        if not l[0].isspace():
            if len(f) not in (3, 4): raise SystemExit('%s:%d: PROG module target [defs]' % (PLAN, ln))
            cur = (f[0], f[1]); out[cur] = dict(target=f[2], defs=f[3] if len(f) > 3 else None, rules=[])
        else:
            if cur is None or len(f) != 2: raise SystemExit('%s:%d: override: name-glob target' % (PLAN, ln))
            out[cur]['rules'].append((f[0], f[1]))
    return out

def defs_name(target):
    d, b = os.path.split(target); b, e = os.path.splitext(b)
    return os.path.join(d, b + '_data' + e)

def split_bss_end(its):
    """an item whose leading comments hold the line '/* BSS end */' is cut behind that line (the block stays whole)"""
    out = []
    for it in its:
        k = it.text.find('/* BSS end */')
        if k > 0 and it.text[:k].strip() == '' or (k >= 0 and citems.mask(it.text[:k]).strip() == ''):
            e = it.text.index('\n', k) + 1
            if e < len(it.text):
                out.append(citems.Item('blank', it.text[:e], it.start, [])); out.append(citems.Item(it.kind, it.text[e:], it.start + e, it.names)); continue
        out.append(it)
    return out

class Unit:
    """one item of one module placed in a file"""
    def __init__(self, prog, module, pos, item, target):
        self.prog, self.module, self.pos, self.item, self.target = prog, module, pos, item, target

def assign(prog, module, text, p):
    its = split_bss_end(citems.items(text)); n = len(its); tg = [None] * n
    bss_end = next((i for i, it in enumerate(its) if '/* BSS end */' in it.text), -1)
    dfile = p['defs'] or defs_name(p['target'])
    for i, it in enumerate(its):
        if it.kind == 'func':
            nm = it.names[0] if it.names else ''
            tg[i] = next((t for g, t in p['rules'] if fnmatch.fnmatchcase(nm, g)), p['target'])
        elif it.kind == 'data' or i <= bss_end: tg[i] = dfile
    for i in range(n - 1, -1, -1):                       # context: the file of the next function / object
        if tg[i] is None and i + 1 < n: tg[i] = tg[i + 1]
    last = None
    for i in range(n):                                   # at the end of the module: the file of the one ahead
        if tg[i] is None: tg[i] = last
        last = tg[i]
    if any(t is None for t in tg): tg = [p['target']] * n
    return [Unit(prog, module, i, it, tg[i]) for i, it in enumerate(its)]

def lcs(a, b):
    """pairs (i, j) of a longest common subsequence of two lists of strings"""
    n, m = len(a), len(b); L = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            L[i][j] = L[i + 1][j + 1] + 1 if a[i] == b[j] else max(L[i + 1][j], L[i][j + 1])
    out = []; i = j = 0
    while i < n and j < m:
        if a[i] == b[j]: out.append((i, j)); i += 1; j += 1
        elif L[i + 1][j] >= L[i][j + 1]: i += 1
        else: j += 1
    return out

def file_sequence(units):
    """[(cls, [units])] in file order: cls = tuple of programs; a shared step holds one unit per program"""
    byp = {}
    for u in units: byp.setdefault(u.prog, []).append(u)
    if len(byp) == 1:
        p = next(iter(byp)); return [((p,), [u]) for u in byp[p]]
    def chunks(us):                                       # context items + the function / object they precede
        out = [[]]
        for u in us:
            out[-1].append(u)
            if u.item.kind in ('func', 'data', 'whole'): out.append([])
        if not out[-1]: out.pop()
        return out
    def key(ch): return ch[-1].item.names[0] if ch[-1].item.kind in ('func', 'data') and ch[-1].item.names else None
    def merge_items(a, b):                                # item-level: equal texts become shared steps
        out = []; i = j = 0
        for x, y in lcs([u.item.text for u in a], [u.item.text for u in b]) + [(len(a), len(b))]:
            out += [(('CODE1',), [u]) for u in a[i:x]] + [(('CODE2',), [u]) for u in b[j:y]]
            if x < len(a): out.append((('CODE1', 'CODE2'), [a[x], b[y]]))
            i, j = x + 1, y + 1
        return out
    ca, cb = chunks(byp['CODE1']), chunks(byp['CODE2'])
    ka = [key(c) or '\0a%d' % i for i, c in enumerate(ca)]; kb = [key(c) or '\0b%d' % i for i, c in enumerate(cb)]
    out = []; i = j = 0
    for x, y in lcs(ka, kb) + [(len(ca), len(cb))]:
        for c in ca[i:x]: out += [(('CODE1',), [u]) for u in c]
        for c in cb[j:y]: out += [(('CODE2',), [u]) for u in c]
        if x < len(ca): out += merge_items(ca[x], cb[y])
        i, j = x + 1, y + 1
    return out

def head_of(text):
    """the head of a function definition (comments ahead of it removed): prototype text"""
    m = citems.mask(text); k = m.index('{'); s = len(m) - len(m.lstrip())
    mm = re.match(r'([^(]*\w\s*)\(\s*[A-Za-z_][\w\s,]*\)\s*[^;(){}]*;', m[s:k])
    if mm and ';' in m[s:k]: return text[s:s + mm.end(1)].rstrip() + '();'        # K&R definition: no prototype
    return text[s:k].rstrip() + ';'

def extern_of(text):
    """an extern declaration of the objects an item defines (initialisers removed)"""
    m = citems.mask(text); s = len(m) - len(m.lstrip()); e = m.rstrip().rindex(';')
    body, mb = text[s:e], m[s:e]
    if re.match(r'\s*static\b', mb): raise SystemExit('static object needed by another file: %r' % body[:60])
    parts = []; depth = 0; cur = 0; cut = None
    for k, c in enumerate(mb + ','):
        if c in '({[': depth += 1
        elif c in ')}]': depth -= 1
        elif c == '=' and depth == 0 and cut is None: cut = k
        elif c == ',' and depth == 0:
            parts.append(body[cur:cut if cut is not None else k]); cur = k + 1; cut = None
    decl = ','.join(p.rstrip() for p in parts)
    decl = re.sub(r'/\*.*?\*/', '', decl, flags=re.S)
    return 'extern ' + re.sub(r'\s+', ' ', decl).strip() + ';'

ALWAYS = re.compile(r'\s*#\s*(include|if|ifdef|ifndef|else|elif|endif|pragma\s+(?!aux\b))')

def provides(it):
    """identifiers a context item declares; None: always needed"""
    m = citems.mask(it.text)
    if it.kind == 'pp':
        body = m.strip()
        if ALWAYS.match(body): return None
        mm = re.match(r'#\s*pragma\s+aux\s+\(?\s*(\w+)', body)
        if mm: return {mm.group(1)}
        mm = re.match(r'#\s*(define|undef)\s+(\w+)', body)
        if mm: return {mm.group(2)}
        return None
    if it.kind == 'blank': return set()
    names = set(it.names)
    for t in re.findall(r'\b(struct|union|enum)\s+(\w+)\s*\{', m): names.add(t[1])
    if re.search(r'\benum\b[^;]*\{', m):                               # enumerators
        for body in re.findall(r'\benum\b[^{;]*\{([^}]*)\}', m): names |= set(re.findall(r'([A-Za-z_]\w*)\s*(?:=|,|$)', body))
    return names or None

def uses(text):
    m = citems.mask(text)
    return set(citems.IDENT.findall(m)) - citems.KEYWORDS

def context(units_of_module, file, prog):
    """{position: [text]} of the @modular texts the file needs from one module of prog, keyed by the position of the
    module item they stand for"""
    mine = [u for u in units_of_module if u.target == file]
    if not mine: return {}
    first, lastpos = mine[0].pos, mine[-1].pos
    if file.endswith('_data.c'): lastpos = len(units_of_module)     # a definitions file: the declarations behind the
                                                                     # block complete its types (and give the 10.0a types)
    need = set()
    for u in mine: need |= uses(u.item.text)
    others = [u for u in units_of_module if u.target != file and u.pos < lastpos]
    chosen = {}
    changed = True
    while changed:
        changed = False
        for u in others:
            if u.pos in chosen: continue
            it = u.item
            if it.kind in ('pp', 'decl'):
                pv = provides(it)
                if pv is None or pv & need:
                    # a context item only matters ahead of the file's last fragment that uses it; keep it simple: ahead of the last
                    chosen[u.pos] = it.text; need |= uses(it.text); changed = True
            elif it.kind in ('func', 'data') and set(it.names) & need:
                # a definition ahead of a use in this file
                if any(v.pos > u.pos and set(it.names) & uses(v.item.text) for v in mine) or any(p > u.pos for p in chosen):
                    t = head_of(it.text) if it.kind == 'func' else extern_of(it.text)
                    if it.kind == 'func' and re.match(r'\s*static\b', citems.mask(t)):
                        raise SystemExit('%s %s: static function %s is used in another file (%s)' % (prog, u.module, it.names, file))
                    chosen[u.pos] = t + '\n'; need |= uses(t); changed = True
    # a context item matters only if it precedes the file's last fragment
    return {p: t for p, t in chosen.items() if p < lastpos}

def strip_comments_lead(t):
    """drop leading comment blocks / blank lines of a copied context item (the copy is a declaration, not prose)"""
    m = citems.mask(t); k = len(m) - len(m.lstrip())
    ls = t.rfind('\n', 0, k) + 1 if k else 0
    return t[ls if not t[ls:k].strip() else k:]

def build_files(plan):
    """{path: text} of every planned file"""
    units = {}; texts = {}
    for (prog, module), p in plan.items():
        kind = next((k for k, n, a in fragments.order(prog) if n == module), None)
        if kind is None: raise SystemExit('plan: %s %s is not in link/%s/order.txt' % (prog, module, prog))
        text = fragments.module_text(prog, module); texts[(prog, module)] = text
        if kind == 'asm' or p['target'].endswith('.asm') or (p['defs'] == '-'):
            units[(prog, module)] = [Unit(prog, module, 0, citems.Item('whole', text, 0, []), p['target'])]
        else: units[(prog, module)] = assign(prog, module, text, p)
    # a string literal used by functions of one module in two files becomes two constants (gate b: constants)
    for key, us in units.items():
        where = {}
        for u in us:
            if u.item.kind not in ('func', 'data'): continue
            for lit in re.findall(r'"(?:[^"\\\n]|\\.)*"', u.item.text if '/*' not in u.item.text else re.sub(r'/\*.*?\*/', '', u.item.text, flags=re.S)):
                where.setdefault(lit, {}).setdefault(u.target, []).append(u.item.names[0])
        for lit, fs in where.items():
            if len(fs) > 1: print('  warning: %s %s: string %s in %s' % (key[0], key[1], lit[:30], '; '.join('%s (%s)' % (f, ' '.join(n)) for f, n in fs.items())))
    files = {}
    for key, us in units.items():
        for u in us: files.setdefault(u.target, []).append(u)
    out = {}
    for f, us in files.items():
        progs = {u.prog for u in us}
        mods = {}
        for u in us: mods.setdefault(u.prog, set()).add(u.module)
        if any(len(v) > 1 for v in mods.values()): raise SystemExit('%s: fragments of several modules of one program %s' % (f, mods))
        seq = file_sequence(us)
        ctx = {p: context(units[(p, next(iter(mods[p])))], f, p) for p in progs}
        asm = f.endswith('.asm')
        mk_f = (lambda tags: '; @fragment %s\n' % tags) if asm else (lambda tags: '/* @fragment %s */\n' % tags)
        mk_m = (lambda ps: '; @modular %s\n' % ps) if asm else (lambda ps: '/* @modular %s */\n' % ps)
        # fragment numbering: per module, in module order, over all files: done after (needs all files) -> placeholder
        parts = []                                       # (kind, tags-or-progs, [units] or text)
        for cls, step in seq:
            for u in step:
                pend = sorted((pp, t) for pp, t in ctx[u.prog].items() if pp < u.pos)
                if pend:
                    txt = ''.join(strip_comments_lead(t) for pp, t in pend)
                    for pp, t in pend: del ctx[u.prog][pp]
                    if parts and parts[-1][0] == 'modular' and parts[-1][1] == (u.prog,): parts[-1][2].append(txt)
                    else: parts.append(('modular', (u.prog,), [txt]))
            # a fragment continues while class and module contiguity hold
            last = parts[-1] if parts else None
            if last and last[0] == 'fragment' and last[1] == cls and all(
                    v.pos == w.pos + 1 for v, w in zip(step, last[2][-1])):
                last[2].append(step)
            else: parts.append(('fragment', cls, [step]))
        for p in sorted(progs):                         # what is left: behind the file's last fragment
            pend = sorted(ctx[p].items())
            if pend: parts.append(('modular', (p,), [''.join(strip_comments_lead(t) for pp, t in pend)]))
        out[f] = (parts, mk_f, mk_m)
    # number the fragments of each module in module order
    firsts = {}
    for f, (parts, mk_f, mk_m) in out.items():
        for part in parts:
            if part[0] == 'fragment':
                for u in part[2][0]: firsts.setdefault((u.prog, u.module), []).append((u.pos, f, id(part)))
    num = {}
    for key, l in firsts.items():
        for i, (pos, f, pid) in enumerate(sorted(l), 1): num[(key, pid)] = i
    res = {}
    for f, (parts, mk_f, mk_m) in out.items():
        s = []
        for part in parts:
            if part[0] == 'modular':
                s.append(mk_m(' '.join(part[1]))); s.append(''.join(part[2]))
            else:
                tags = ' '.join('%s:%s:%d' % (u.prog, u.module, num[((u.prog, u.module), id(part))]) for u in part[2][0])
                s.append(mk_f(tags)); s.append(''.join(step[0].item.text for step in part[2]))
        t = ''.join(s)
        if not t.endswith('\n'): pass
        res[f] = t
    # check: every module's fragments in order give its text
    return res, texts

def objname(path, used):
    b = re.sub(r'[^a-z0-9_]', '_', os.path.splitext(os.path.basename(path))[0].lower())[:8]
    n = b; i = 2
    while n in used: n = b[:8 - len(str(i))] + str(i); i += 1
    used.add(n); return n

def write_order(prog):
    """link/modular/<PROG>/order.txt from the tree: code objects by layer, then the data spine in the original order"""
    flags = {n: a for k, n, a in fragments.order(prog) if k in ('c', 'asm')}
    libs = {n for k, n, a in fragments.order(prog) if k == 'lib'}
    used = set(libs); code = []; spine = {}
    files = [f for f in fragments.source_files() if prog in fragments.file_progs(f)]
    for f in files:
        mods = fragments.file_modules(f, prog)
        if not mods: continue
        m = mods[0]; k = 'asm' if f.endswith('.asm') else 'c'
        whole = fragments.whole_module(f, prog)
        if k == 'asm' or whole is not None or f.endswith('_data.c'):          # holds data: the spine
            name = m if whole else 'd' + m[1:]
            if name in used: name = objname(f, used)
            else: used.add(name)
            spine[m] = (k, name, f, flags[m])
        else:
            layer = f.split('/')[1]
            code.append((LAYERS.index(layer) if layer in LAYERS else 99, f, k, objname(f, used), flags[m]))
    lines = ['# Link order of the modular configuration of %s (generated by tools/refactor/relayout.py; README.md,' % prog,
             '# "Two build configurations").  kind  object  source / library  options',
             '# 1. the data spine: every object that holds data or a whole module - the definitions objects of the cut',
             '#    modules, the uncut modules, the assembler files, the C library - in the original link order (this keeps',
             '#    the data layout of the exact build)']
    for k, n, a in fragments.order(prog):
        if k == 'lib': lines.append('%-4s %-8s %s' % ('lib', n, a))
        elif n in spine:
            kk, o, f, fl = spine[n]; lines.append('%-4s %-8s %-44s %s' % (kk, o, f, fl))
        elif k == 'asm': raise SystemExit('%s: assembler module %s has no file' % (prog, n))
    lines.append('# 2. the code objects of the cut modules, by layer: core, platform, res, engine, thirdparty, game, app')
    for lay, f, k, o, a in sorted(code): lines.append('%-4s %-8s %-44s %s' % (k, o, f, a))
    p = os.path.join(ROOT, 'link', 'modular', prog, 'order.txt'); os.makedirs(os.path.dirname(p), exist_ok=True)
    open(p, 'w').write('\n'.join(lines) + '\n')

def has_data(prog, module):
    return any(it.kind == 'data' for it in citems.items(fragments.module_text(prog, module)))

def main(dry):
    plan = read_plan()
    res, texts = build_files(plan)
    olds = {}
    for (prog, module) in plan:
        for f, t in fragments.module_pieces(prog, module): olds.setdefault(f, set()).add((prog, module))
    # files that hold fragments of unplanned modules too cannot be replaced
    for f in olds:
        rest = {(t[0], t[1]) for r in fragments.regions(f) if r.kind == 'fragment' for t in r.tags} - set(plan)
        if rest: raise SystemExit('%s also holds %s: plan them together' % (f, sorted(rest)))
    if dry:
        for f in sorted(res): print('%6d %s' % (len(res[f]), f))
        return
    keep = {'src/' + x for x in res}
    for f in sorted(olds):
        if f in keep: continue
        tracked = not subprocess.run(['git', 'ls-files', '--error-unmatch', f], cwd=ROOT, capture_output=True).returncode
        if tracked: subprocess.run(['git', 'rm', '-q', '-f', f], cwd=ROOT, check=True)
        else: os.remove(os.path.join(ROOT, f))
    for f, t in res.items():
        p = os.path.join(ROOT, 'src', f); os.makedirs(os.path.dirname(p), exist_ok=True)
        open(p, 'w', encoding='latin-1', newline='').write(t)
    fragments._parsed.clear()
    if not fragments.check(write=True): raise SystemExit('fragments check failed')
    bad = [k for k, t in texts.items() if fragments.module_text(*k) != t]
    if bad: raise SystemExit('the fragments do not give the module text back: %s' % bad)
    for prog in fragments.PROGS: write_order(prog)
    print('relayout: %d modules, %d files written; every module text reproduced' % (len(plan), len(res)))

def layout_csv():
    rows = []
    for prog in fragments.PROGS:
        for k, m, a in fragments.order(prog):
            if k not in ('c', 'asm'): continue
            for f, t in fragments.module_pieces(prog, m):
                n = next(r for r in fragments.regions(f) if r.kind == 'fragment' and any(x[0] == prog and x[1] == m and r.text == t for x in r.tags))
                fr = next(x[2] for x in n.tags if x[0] == prog and x[1] == m)
                shared = ' '.join('%s:%s' % (x[0], x[1]) for x in n.tags if x[0] != prog)
                if k == 'asm':
                    rows.append([prog, m, 'asm', '(whole file)', f, fr, shared]); continue
                for it in citems.items(t):
                    if it.kind in ('func', 'data'):
                        for nm in it.names: rows.append([prog, m, it.kind, nm, f, fr, shared])
    with open(os.path.join(ROOT, 'docs', 'refactor', 'layout.csv'), 'w', newline='') as fh:
        w = csv.writer(fh, lineterminator='\n'); w.writerow(['prog', 'module', 'kind', 'name', 'file', 'fragment', 'shared_with'])
        w.writerows(rows)
    print('docs/refactor/layout.csv: %d rows' % len(rows))

if __name__ == '__main__':
    if sys.argv[1:] == ['csv']: layout_csv()
    else: main('--dry' in sys.argv)
