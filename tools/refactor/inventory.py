#!/usr/bin/env python3
"""Mechanical inventory of the sources for docs/REFACTOR.md: functions, call graph, global-data access matrix,
platform services and file names per module.  Run after `make` (it reads the WLINK maps for addresses and sizes).

usage: tools/refactor/inventory.py            writes docs/refactor/{functions,calls,globals,modules}.csv
                                              (modules.csv = the measured columns + the hand-written docs/refactor/module_notes.csv)
       tools/refactor/inventory.py --stats    prints the summary numbers quoted in docs/REFACTOR.md

Sources of each column:
  functions / calls     the C text (a definition is `name(...) {` at brace depth 0; a call is a FUN_/library name in
                        the body, so calls that -oe expanded inline are included) and the assembler text (public
                        FUN_ labels; `call`/`jmp`/`offset` operands)
  addresses / sizes     build/<PROG>/link/CODE.MAP (size = distance to the next symbol of the segment)
  data objects          every DAT_ / B / VID_ / PTR_ / s_ name in a body, through the macros of the file and of
                        include/; the name's address is looked up in the map to find the defining object and module
  platform services     int386/int386x numbers, inp/outp, _dos_getvect/_dos_setvect, _disable/_enable, __interrupt,
                        `int NNh`, in/out, cli/sti, iretd in assembler
"""
import sys, os, re, csv, bisect, collections
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PROGS = {'CODE1': 'CODE.1', 'CODE2': 'CODE.2'}
OUT = os.path.join(ROOT, 'docs', 'refactor')
KEYWORDS = set('if while for switch return sizeof do else case goto int char short long unsigned signed void struct union'.split())
GLOB = re.compile(r'\b(?:DAT_[0-9a-f]{8}|B[0-9a-f]{8}_\w\w|VID_[0-9a-f]{8}|PTR_\w*?[0-9a-f]{8}|s_\w*?[0-9a-f]{8})\b')
ADDR = re.compile(r'([0-9a-f]{8})(?:_\w\w)?$')

def order(prog):
    out = []
    for l in open(os.path.join(ROOT, 'link', prog, 'order.txt')):
        l = l.split('#')[0].split(None, 2)
        if len(l) >= 2: out.append((l[0], l[1], l[2].strip() if len(l) > 2 else ''))
    return out

def readmap(prog):
    """symbols {name: (seg, off, module)}, per segment sorted [(off, name, module)], segment table"""
    syms = {}; segs = {1: [], 2: []}; mod = None; table = []
    mp = os.path.join(ROOT, 'build', prog, 'link', 'CODE.MAP')
    if not os.path.exists(mp): mp = os.path.join(ROOT, 'build', 'ref', 'src', 'build', prog, 'link', 'CODE.MAP')   # phase 3: the reference's (same layout)
    for l in open(mp, errors='replace'):
        m = re.match(r'Module: (\S+?)\.OBJ', l)
        if m: mod = m.group(1).lower(); continue
        m = re.match(r'(000[12]):([0-9a-f]{8})[*+]?\s+(\S+)', l)
        if m and mod:
            s = int(m.group(1)); o = int(m.group(2), 16); syms[m.group(3)] = (s, o, mod); segs[s].append((o, m.group(3), mod))
        m = re.match(r'(\S+)\s+(\S+)\s+(DGROUP)?\s+(000[12]):([0-9a-f]{8})\s+([0-9a-f]{8})', l)
        if m: table.append((m.group(1), int(m.group(4)), int(m.group(5), 16), int(m.group(6), 16)))
    for s in segs: segs[s].sort()
    return syms, segs, table

def strip(text):
    """comments removed; string literals returned separately and replaced by "" """
    out = []; strs = []; i = 0; n = len(text)
    while i < n:
        c = text[i]
        if text.startswith('/*', i): j = text.find('*/', i + 2); j = n if j < 0 else j + 2; out.append(' ' if '\n' not in text[i:j] else '\n' * text[i:j].count('\n')); i = j
        elif text.startswith('//', i): j = text.find('\n', i); i = n if j < 0 else j
        elif c == '"':
            j = i + 1
            while j < n and text[j] != '"': j += 2 if text[j] == '\\' else 1
            strs.append((len(''.join(out)), text[i + 1:j])); out.append('""'); i = j + 1
        elif c == "'":
            j = i + 1
            while j < n and text[j] != "'": j += 2 if text[j] == '\\' else 1
            out.append("'x'"); i = j + 1
        else: out.append(c); i += 1
    return ''.join(out), strs

def macros(text, table):
    for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)(\([^)]*\))?[ \t]*((?:.*\\\n)*.*)$', text, re.M):
        table.setdefault(m.group(1), set()).update(GLOB.findall(m.group(3)) + re.findall(r'\bFUN_[0-9a-f]{8}\b', m.group(3)))

def _read(path):
    """a module's source: src/<PROG>/<module>.c|.asm names the module's translation unit (since phase 2 put together
    from its fragments, tools/fragments.py), read with the original names (tools/names.py) as this inventory expects"""
    m = re.search(r'src/(CODE[12])/(\w+)\.(c|asm)$', path.replace(os.sep, '/'))
    if m and not os.path.exists(path):
        sys.path.insert(0, os.path.join(ROOT, 'tools')); import names
        t = ''.join(t for f, t in names.pieces(m.group(1), m.group(2)))
        return names.translator(m.group(1))('src/x.' + m.group(3), t)
    return open(path, errors='replace').read()

def cfile(path, incmac):
    """[(name, startline, nlines, body)], macro table, strings [(position, text)], stripped text"""
    raw = _read(path); text, strs = strip(raw); mac = {k: set(v) for k, v in incmac.items()}; macros(text, mac)
    funs = []; depth = 0; i = 0; n = len(text); start = None
    while i < n:
        c = text[i]
        if c == '{':
            if depth == 0:
                j = i - 1
                while j >= 0 and text[j].isspace(): j -= 1
                name = None
                if j >= 0 and text[j] == ')':
                    d = 0
                    while j >= 0:
                        if text[j] == ')': d += 1
                        elif text[j] == '(':
                            d -= 1
                            if d == 0: break
                        j -= 1
                    m = re.search(r'(\w+)\s*$', text[:j])
                    if m and m.group(1) not in KEYWORDS: name = m.group(1); start = (name, m.start(1), i)
                if not name: start = None
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0 and start:
                ls = text.rfind('\n', 0, start[1]) + 1
                funs.append((start[0], text.count('\n', 0, start[1]) + 1, text.count('\n', ls, i) + 1, text[start[2]:i + 1], start[2], i)); start = None
        i += 1
    return funs, mac, strs, text, raw

def expand(tokens, mac):
    seen = set(); todo = list(tokens)
    while todo:
        t = todo.pop()
        if t in seen: continue
        seen.add(t); todo.extend(mac.get(t, ()))
    return seen

def asmfile(path):
    """[(name, startline, nlines, text)] for the public FUN_ labels, data labels defined, whole text without comments"""
    lines = [l.split(';')[0] for l in _read(path).split('\n')]
    pub = set(re.findall(r'^\s*public\s+(\w+)', '\n'.join(lines), re.M | re.I))
    marks = [(k, m.group(1)) for k, l in enumerate(lines) for m in [re.match(r'\s*(\w+)\s*(?::|proc\b|label\b)', l, re.I)] if m and m.group(1) in pub and m.group(1).startswith(('FUN_', 'LAB_', '_FUN_'))]
    funs = [(nm, k + 1, (marks[x + 1][0] if x + 1 < len(marks) else len(lines)) - k, '\n'.join(lines[k:marks[x + 1][0] if x + 1 < len(marks) else len(lines)])) for x, (k, nm) in enumerate(marks)]
    return funs, '\n'.join(lines)

SERV_C = [('int386(0x%s)', r'\bint386x?\s*\(\s*0x([0-9a-fA-F]+)'), ('int386(%s)', r'\bint386x?\s*\(\s*(\d+)\b'), ('inp', r'\b(inpw?)\s*\('), ('outp', r'\b(outpw?)\s*\('),
          ('setvect', r'\b(_dos_setvect)\b'), ('getvect', r'\b(_dos_getvect)\b'), ('cli/sti', r'\b(_disable|_enable)\s*\('), ('__interrupt', r'\b(__interrupt)\b'),
          ('__far', r'\b(__far)\b'), ('pragma-code', r'#\s*pragma\s+aux\s+\w+\s*=()'), ('sound()', r'\b(sound|nosound)\s*\('), ('dosmem', r'\b(_dos_allocmem|_dos_freemem)\b')]
SERV_A = [('int %sh', r'^\s*int\s+(?:0x)?([0-9a-fA-F]+)h?\s*$'), ('in', r'^\s*(in)\s+(?:al|ax|eax)\s*,'), ('out', r'^\s*(out)\s+'), ('cli/sti', r'^\s*(cli|sti)\s*$'),
          ('iret', r'^\s*(iretd?)\s*$'), ('rep-string', r'^\s*(rep)\w*\s+(?:movs|stos)'), ('0xA0000', r'(0a0000h|0xa0000)'), ('selfmod', r'mov\s+(?:byte|word|dword)\s+ptr\s+(?:cs:)?\[?(L_|FUN_)')]

def services(text, table, asm=False):
    c = collections.Counter()
    for label, rx in table:
        for m in re.finditer(rx, text, re.M | re.I):
            c[label % m.group(1).lower() if '%s' in label else label] += 1
    return c

def analyse(prog):
    syms, segs, table = readmap(prog); d = os.path.join(ROOT, 'src', prog)
    incmac = {}
    for f in sorted(os.listdir(os.path.join(ROOT, 'include'))): macros(strip(open(os.path.join(ROOT, 'include', f), errors='replace').read())[0], incmac)
    dbase = None
    for o, nm, _ in segs[2]:
        m = re.match(r'DAT_([0-9a-f]{8})$', nm)
        if m: dbase = int(m.group(1), 16) - o; break
    base = {1: 0x10000, 2: dbase}
    daddr = [base[2] + o for o, _, _ in segs[2]]; bss0 = base[2] + next(o for nm, s, o, z in table if nm == '_BSS'); dend = base[2] + max(o + z for nm, s, o, z in table if s == 2)
    def owner(addr):
        k = bisect.bisect_right(daddr, addr) - 1
        if k < 0: return None
        o, nm, mod = segs[2][k]; return nm, mod, base[2] + o, (daddr[k + 1] if k + 1 < len(daddr) else dend) - base[2] - o
    def size(nm):
        if nm not in syms: return ''
        s, o, _ = syms[nm]; k = bisect.bisect_right(segs[s], (o, '\x7f', '')); return (segs[s][k][0] if k < len(segs[s]) else o) - o
    lib = {nm for nm, (s, o, mod) in syms.items() if not re.match(r'[ma][0-9a-f]{5}$|xib$', mod)}
    F = []; M = []
    for kind, mod, flags in order(prog):
        if kind == 'lib' or mod == 'xib': continue
        if kind == 'c':
            funs, mac, strs, text, raw = cfile(os.path.join(d, mod + '.c'), incmac); rec = []
            for name, line, nl, body, b0, b1 in funs:
                toks = expand(set(re.findall(r'\b\w+\b', body)), mac)
                calls = sorted(t for t in toks if re.match(r'_?FUN_[0-9a-f]{8}$', t) and t != name)
                libs = sorted(t for t in toks if t in lib and not t.startswith(('FUN_', 'DAT_', '_FUN')) and re.search(r'\b%s\s*\(' % re.escape(t), body))
                rec.append(dict(prog=prog, module=mod, kind='c', name=name, line=line, lines=nl, calls=calls, libs=libs, globs=sorted(t for t in toks if GLOB.match(t)),
                                strings=[s for p, s in strs if b0 <= p <= b1 + 2 * 0], serv=services(body, SERV_C), standin=0))
            # STANDIN marks per function, by line
            for k, l in enumerate(raw.split('\n')):
                if 'STANDIN' in l:
                    for r in rec:
                        if r['line'] <= k + 1 < r['line'] + r['lines']: r['standin'] += 1
            # strings: position is in the stripped text built so far; recompute by scanning the stripped text
            pos = [m.start() for m in re.finditer(r'""', text)]
            for r in rec: r['strings'] = []
            for (p, s), q in zip(strs, pos):
                for r, f in zip(rec, funs):
                    if f[4] <= q <= f[5]: r['strings'].append(s)
            modserv = services(text, SERV_C); nstand = raw.count('STANDIN'); nlines = raw.count('\n')
            allstr = [s for _, s in strs]
        else:
            funs, text = asmfile(os.path.join(d, mod + '.asm')); rec = []
            for name, line, nl, body in funs:
                toks = set(re.findall(r'\b\w+\b', body))
                rec.append(dict(prog=prog, module=mod, kind='asm', name=name, line=line, lines=nl, calls=sorted(t for t in toks if re.match(r'_?FUN_[0-9a-f]{8}$', t) and t != name),
                                libs=sorted(t for t in toks if t in lib and not t.startswith(('FUN_', 'DAT_', '_FUN'))), globs=sorted(t for t in toks if GLOB.match(t)), strings=[], serv=services(body, SERV_A), standin=0))
            modserv = services(text, SERV_A); nstand = 0; nlines = text.count('\n'); allstr = []
        for r in rec:
            r['addr'] = '%08x' % (base[1] + syms[r['name']][1]) if r['name'] in syms and syms[r['name']][0] == 1 else ''
            r['size'] = size(r['name']) if r['addr'] else ''
            g = {}
            for t in r['globs']:
                m = ADDR.search(t)
                if not m: continue
                a = int(m.group(1), 16); ow = owner(a) if base[2] <= a < dend else None
                if ow: g[ow[0]] = ow
            r['objs'] = g
        F += rec; M.append(dict(prog=prog, module=mod, kind=kind, flags=flags, lines=nlines, standin=nstand, serv=modserv, strings=allstr))
    return F, M, syms, segs, base, bss0, owner

def run():
    allF = []; allM = []; G = {}
    for prog in PROGS:
        F, M, syms, segs, base, bss0, owner = analyse(prog); allF += F; allM += M
        where = {r['name']: r['module'] for r in F}
        for r in F:
            r['callmods'] = sorted({where[c] for c in r['calls'] if c in where and where[c] != r['module']})
            for nm, (onm, omod, oaddr, osz) in r['objs'].items():
                g = G.setdefault((prog, onm), dict(prog=prog, object=onm, addr='%08x' % oaddr, size=osz, seg='bss' if oaddr >= bss0 else 'data', owner=omod, users=collections.defaultdict(set)))
                g['users'][r['module']].add(r['name'])
    return allF, allM, G

def write(allF, allM, G):
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'functions.csv'), 'w', newline='') as f:
        w = csv.writer(f, lineterminator='\n'); w.writerow('prog module kind name addr size line lines standin ncalls nglobals services libcalls'.split())
        for r in allF: w.writerow([r['prog'], r['module'], r['kind'], r['name'], r['addr'], r['size'], r['line'], r['lines'], r['standin'], len(r['calls']), len(r['objs']),
                                   ' '.join('%s:%d' % kv for kv in sorted(r['serv'].items())), ' '.join(r['libs'])])
    with open(os.path.join(OUT, 'calls.csv'), 'w', newline='') as f:
        w = csv.writer(f, lineterminator='\n'); w.writerow('prog caller_module caller callee_module callee'.split())
        for prog in PROGS:
            where = {r['name']: r['module'] for r in allF if r['prog'] == prog}
            for r in allF:
                if r['prog'] != prog: continue
                for c in r['calls']: w.writerow([prog, r['module'], r['name'], where.get(c, '?'), c])
    with open(os.path.join(OUT, 'globals.csv'), 'w', newline='') as f:
        w = csv.writer(f, lineterminator='\n'); w.writerow('prog object addr size seg owner nmodules nfunctions users'.split())
        for k in sorted(G, key=lambda k: (k[0], G[k]['addr'])):
            g = G[k]; w.writerow([g['prog'], g['object'], g['addr'], g['size'], g['seg'], g['owner'], len(g['users']), sum(len(v) for v in g['users'].values()),
                                  ' '.join('%s:%d' % (m, len(v)) for m, v in sorted(g['users'].items()))])
    notes = {(r['prog'], r['module']): r for r in csv.DictReader(open(os.path.join(OUT, 'module_notes.csv')))}
    with open(os.path.join(OUT, 'modules.csv'), 'w', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow('prog module kind layer mixed_with twin target does flags lines functions code_bytes standin calls_out_modules called_by_modules shared_objects_used own_objects_used_elsewhere services libcalls files'.split())
        for m in allM:
            fs = [r for r in allF if r['prog'] == m['prog'] and r['module'] == m['module']]
            out = collections.Counter(c for r in fs for c in r['callmods'])
            inn = collections.Counter(r['module'] for r in allF if r['prog'] == m['prog'] and m['module'] in r['callmods'])
            used = {(o, g[1]) for r in fs for o, g in r['objs'].items() if g[1] != m['module']}
            own = [g for g in G.values() if g['prog'] == m['prog'] and g['owner'] == m['module'] and set(g['users']) - {m['module']}]
            files = sorted({s for s in m['strings'] if re.fullmatch(r'[A-Za-z0-9_%\\./:]{2,}', s) and (re.search(r'\.(DAT|dat|BNK|CFG|cfg|DLL|EXE|[0-9])$', s) or re.fullmatch(r'[A-Z]{3,8}[0-9]?|[A-Z]+\\[A-Z%.0-9a-z]*', s))})
            nt = notes.get((m['prog'], m['module']), {})
            w.writerow([m['prog'], m['module'], m['kind'], nt.get('layer', ''), nt.get('mixed_with', ''), nt.get('twin', ''), nt.get('target', ''), nt.get('does', ''), m['flags'], m['lines'], len(fs), sum(r['size'] or 0 for r in fs), m['standin'],
                        ' '.join('%s:%d' % kv for kv in sorted(out.items())), ' '.join('%s:%d' % kv for kv in sorted(inn.items())),
                        len(used), len(own), ' '.join('%s:%d' % kv for kv in sorted(m['serv'].items())), ' '.join(sorted({l for r in fs for l in r['libs']})), ' '.join(files)])

def stats(allF, allM, G):
    for prog in PROGS:
        fs = [r for r in allF if r['prog'] == prog]; gs = [g for g in G.values() if g['prog'] == prog]
        print('%s: %d C modules, %d asm modules, %d C functions, %d asm routines, %d code bytes, %d STANDIN marks' % (
            prog, sum(m['prog'] == prog and m['kind'] == 'c' for m in allM), sum(m['prog'] == prog and m['kind'] == 'asm' for m in allM),
            sum(r['kind'] == 'c' for r in fs), sum(r['kind'] == 'asm' for r in fs), sum(r['size'] or 0 for r in fs), sum(m['standin'] for m in allM if m['prog'] == prog)))
        print('   call edges %d (cross-module %d); data objects referenced %d (bss %d), private to one module %d, used by >=5 modules %d' % (
            sum(len(r['calls']) for r in fs), sum(1 for r in fs for c in r['calls'] if c not in {x['name'] for x in fs if x['module'] == r['module']}),
            len(gs), sum(g['seg'] == 'bss' for g in gs), sum(len(g['users']) == 1 for g in gs), sum(len(g['users']) >= 5 for g in gs)))
        top = sorted(gs, key=lambda g: -len(g['users']))[:12]
        print('   most shared: ' + ', '.join('%s(%d mod, %d fn)' % (g['object'], len(g['users']), sum(len(v) for v in g['users'].values())) for g in top))

if __name__ == '__main__':
    allF, allM, G = run()
    if '--stats' in sys.argv: stats(allF, allM, G)
    else: write(allF, allM, G); stats(allF, allM, G)
