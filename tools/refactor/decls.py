#!/usr/bin/env python3
"""Declarations into headers (docs/REFACTOR.md 6.2, task 1.5).

usage: tools/refactor/decls.py scan               report: symbols with one type / several types per program
       tools/refactor/decls.py multitype          write docs/refactor/multitype.csv (symbols declared with more than one type)
       tools/refactor/decls.py gen PROG [AREA..]  write the area headers include/<prefix><area>.h of PROG (CODE1 / CODE2)
       tools/refactor/decls.py apply PROG MODULE..  include the area headers a module uses (behind its BSS block) and drop
                                                   its local declarations that have the header's type
       tools/refactor/decls.py drop PROG SYMBOL..  take symbols out of the headers (and keep them local; see SKIP below)

A declaration is every file-scope `extern` statement and prototype, split into one declarator per symbol; its type is
the text with the storage class, parameter names and white space removed.  A symbol goes into the header of its area
(names/<PROG>.csv, column `area`) only if every declaration and the definition in the sources of the program have one
type.  Symbols the compiler or the SHA-1 test rejected are listed in SKIP (tools/refactor/decls.skip)."""
import sys, os, re, csv, collections
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); import names

KW = {'extern', 'static', 'const', 'volatile', 'unsigned', 'signed', 'char', 'short', 'int', 'long', 'void', 'float',
      'double', 'struct', 'union', 'enum', '__far', '__near', '__cdecl', '__pascal', '_Packed', 'far', 'near', '__interrupt',
      '__loadds', '__saveregs', 'register', 'auto'}
TYPEDEFS = {'FARPROC', 'size_t', 'FILE', 'time_t', 'clock_t', 'div_t', 'ldiv_t', 'fpos_t', 'va_list', 'wchar_t', 'ptrdiff_t'}
PREFIX = {'CODE1': 'c1', 'CODE2': 'c2'}
# area of the database -> header name (8.3: prefix + at most 6 characters)
AREAS = [('platform', 'pf'), ('lib:ail', 'ail'), ('lib', 'lib'), ('app', 'app'), ('res', 'res'), ('resource', 'res'),
         ('engine:audio', 'snd'), ('engine (engine/audio', 'snd'), ('engine:gfx', 'gfx'), ('engine (engine/gfx', 'gfx'),
         ('engine:view', 'view'), ('engine:cine', 'cine'), ('engine:text', 'text'), ('engine:cursor', 'cursor'),
         ('engine:colormatch', 'color'), ('engine:palette', 'gfx'), ('engine', 'eng'),
         ('game:chargen', 'chgen'), ('game:automap', 'amap'), ('game:party', 'party'), ('game:advance', 'party'),
         ('game:combat', 'combat'), ('game:spellbook', 'spbook'), ('game:spellpanel', 'spbook'), ('game:spell', 'spell'),
         ('game:items', 'items'), ('game:ui/inventory', 'inv'), ('game:monster', 'mon'), ('game:world', 'world'),
         ('game:interact', 'world'), ('game:missile', 'world'), ('game:level', 'level'), ('game:script', 'script'),
         ('game:story', 'story'), ('game:save', 'save'), ('game:options', 'menu'), ('game:menu', 'menu'),
         ('game:rest', 'menu'), ('game:hud', 'hud'), ('game:frontend', 'front'), ('game:ui/credits', 'front'),
         ('game:clock', 'clock'), ('game:app', 'game'), ('game', 'game')]
SKIPFILE = os.path.join(ROOT, 'tools', 'refactor', 'decls.skip')

def hname(prog, area):
    for a, h in AREAS:
        if area.startswith(a): return PREFIX[prog] + h + '.h'
    return PREFIX[prog] + 'misc.h'

def strip(text):
    """comments and string literals blanked, line structure kept"""
    out = []
    for k, a, b in names.segments(text, 'c'):
        s = text[a:b]
        out.append(s if k == 'code' else re.sub(r'[^\n]', ' ', s) if k == 'comment' else '"' + ' ' * (len(s) - 2) + '"')
    return ''.join(out)

def split_top(s, sep=','):
    out, d, cur = [], 0, ''
    for c in s:
        if c in '([': d += 1
        elif c in ')]': d -= 1
        if c == sep and d == 0: out.append(cur); cur = ''
        else: cur += c
    out.append(cur); return out

def ident(decl):
    for t in re.findall(r'[A-Za-z_]\w*', decl):
        if t not in KW and t not in TYPEDEFS: return t
    return None

def norm_params(p):
    p = p.strip()
    if p in ('', 'void', '...'): return p
    p = re.sub(r'\(\s*\*\s*[A-Za-z_]\w*\s*\)(?=\s*\()', '(*)', p)   # a function-pointer parameter's name: (*hook)(void) -> (*)(void)
    toks = re.findall(r'[A-Za-z_]\w*|\.\.\.|\S', p)
    words = [t for t in toks if re.match(r'[A-Za-z_]', t)]
    # drop a parameter name: the last identifier that is not a type word, when a type precedes it
    for i in range(len(toks) - 1, -1, -1):
        t = toks[i]
        if re.match(r'[A-Za-z_]\w*$', t):
            if t in KW or t in TYPEDEFS: break
            prev = [x for x in toks[:i] if re.match(r'[A-Za-z_]', x)]
            if prev and not (prev[-1] in ('struct', 'union', 'enum')): toks = toks[:i] + toks[i + 1:]
            break
    return ' '.join(toks)

def norm(spec, decl):
    """the type of one declarator: specifiers + declarator without the parameter names, white space normalised"""
    def fix(m):
        return '(' + ','.join(norm_params(x) for x in split_top(m.group(1))) + ')'
    d = decl
    for _ in range(3): d = re.sub(r'\(([^()]*(?:\([^()]*\)[^()]*)*)\)(?=\s*(?:$|\[|\)|,))', fix, d) if '(' in d else d
    s = spec + ' ' + d
    s = re.sub(r'\b(extern|register)\b', '', s)
    s = re.sub(r'\s+', ' ', s).strip(); s = re.sub(r'\s*([(),\[\]*])\s*', r'\1', s)
    s = s.replace('unsigned int', 'unsigned').replace('signed int', 'int').replace('short int', 'short').replace('long int', 'long')
    return s

def statements(text):
    """(line, kind, spec, [declarators], text) of the file-scope declarations and definitions of a C text"""
    t = strip(text); out = []; depth = 0; i = 0; n = len(t); start = None
    line = 1; stmt_line = 1; buf = ''
    while i < n:
        c = t[i]
        if c == '\n': line += 1
        if depth == 0 and c == '#' and (i == 0 or t[i - 1] == '\n' or t[:i].rstrip(' \t').endswith('\n')):
            j = t.index('\n', i) if '\n' in t[i:] else n
            while t[j - 1] == '\\' and j < n: j = t.index('\n', j + 1) if '\n' in t[j + 1:] else n
            line += t[i:j].count('\n'); i = j; continue
        if depth == 0:
            if not buf.strip(): stmt_line = line
            if c == '{' and '=' in buf:                 # an initialiser: skip it, the statement ends at its ';'
                d2 = 0
                while i < n:
                    if t[i] == '{': d2 += 1
                    elif t[i] == '}': d2 -= 1
                    elif t[i] == '\n': line += 1
                    i += 1
                    if d2 == 0: break
                buf += ' {...}'; continue
            if c == '{':
                head = buf.strip(); buf = ''
                if re.search(r'\)\s*$', head) and not head.startswith(('struct', 'union', 'enum', 'typedef')) and '=' not in head:
                    out.append((stmt_line, 'def', head))
                if re.match(r'(?:typedef\s+)?(?:struct|union|enum)\s*\w*$', head):    # a type body: the declarators follow it
                    d2 = 0
                    while i < n:
                        if t[i] == '{': d2 += 1
                        elif t[i] == '}': d2 -= 1
                        elif t[i] == '\n': line += 1
                        i += 1
                        if d2 == 0: break
                    buf = head + ' {...}'; continue
                depth = 1; i += 1; continue
            if c == ';':
                out.append((stmt_line, 'decl', buf.strip())); buf = ''; i += 1; continue
            buf += c
        else:
            if c == '{': depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0: buf = ''
        i += 1
    res = []
    for ln, kind, s in out:
        s = re.sub(r'\s+', ' ', s)
        if not s or s.startswith(('typedef', '#')): continue
        if kind == 'decl' and re.match(r'(struct|union|enum)\s+\w+\s*$', s): continue
        if kind == 'decl' and re.match(r'(struct|union|enum)\s+\w*\s*\{', s) and '}' in s and not re.search(r'\}\s*\w', s): continue
        static = s.startswith('static ') or ' static ' in s.split('(')[0]
        ext = s.startswith('extern ')
        if kind == 'def':
            m = re.match(r'(.*?)\b([A-Za-z_]\w*)\s*(\(.*\))$', s)
            if not m: continue
            spec, nm, params = m.group(1), m.group(2), m.group(3)
            res.append((ln, 'fdef', static, nm, norm(spec, nm + params), s)); continue
        body = s.split('=')[0] if '=' in s and not ext else s
        m = re.match(r'((?:(?:extern|static|const|volatile|unsigned|signed|register|_Packed|__far|__near)\s+)*'
                     r'(?:struct\s+\w+|union\s+\w+|enum\s+\w+|char|short|int|long|void|float|double|unsigned|signed|'
                     + '|'.join(TYPEDEFS) + r')\b(?:\s+(?:int|char|long|short|const|volatile)\b)*)\s*(.*)$', body)
        if not m: continue
        spec, rest = m.group(1), m.group(2)
        for d in split_top(rest):
            d = d.strip()
            if not d: continue
            nm = ident(d)
            if not nm: continue
            kind2 = 'decl' if (ext or ('(' in d and not re.search(r'\(\s*\*', d))) else 'ddef'
            res.append((ln, kind2, static, nm, norm(spec, d), d))
    return res

def program_sources(prog):
    """the program's C modules (as `module:<module>`: the translation unit the exact build puts together from its
    fragments, docs/REFACTOR.md 6.3 - the @modular copies of declarations do not count twice) and its area headers
    (a declaration moved into a header still counts), and the files made in phase 3 (phase3_files)"""
    return (['module:' + m for k, m, a in names.order(prog) if k == 'c'] + phase3_files(prog) +
            sorted('include/' + f for f in os.listdir(os.path.join(ROOT, 'include')) if re.match(PREFIX[prog] + r'\w+\.h$', f)))

def phase3_files(prog):
    """the C files of the modular build that are no fragment of an original module (made in phase 3: hostreg.c, the
    services, the format readers): link/modular/<PROG>/order.txt, the c lines whose source has no @fragment marker"""
    out = []
    for l in open(os.path.join(ROOT, 'link', 'modular', prog, 'order.txt')):
        w = l.split('#')[0].split()
        if len(w) >= 3 and w[0] == 'c' and os.path.exists(os.path.join(ROOT, w[2])):
            if '@fragment' not in open(os.path.join(ROOT, w[2]), errors='replace').read(): out.append(w[2])
    return sorted(set(out))

def source_text(prog, f):
    if f.startswith('module:'): return ''.join(t for g, t in names.pieces(prog, f[7:]))
    if f.startswith('src/'): return names.text_of(prog, f)     # a file made in phase 3: the program's regions only (lane 4.T4)
    return names.read(os.path.join(ROOT, f))

def db(prog):
    return {r['new']: r for r in csv.DictReader(open(os.path.join(ROOT, 'names', prog + '.csv'), newline=''))}

def skip():
    if not os.path.exists(SKIPFILE): return {}
    out = {}
    for l in open(SKIPFILE):
        l = l.split('#', 1)[0].split()
        if len(l) >= 2: out.setdefault(l[0], set()).add(l[1])
    return out

def passthrough_decls(prog):
    """{file: {P}}: the platform functions P that a file made in phase 3 declares for its pass-throughs E (the pairs
    `E P` of link/modular/callmap.txt whose E the file defines).  Such a file declares P with the stack's view (every
    argument one dword, the result in EAX: src/res/filesvc.c, src/engine/gfx/gfxsvc.c, src/engine/input/mousesvc.c,
    the clock_ticks pair of src/engine/core/engclock.c) on purpose and includes no header, so that the compiler
    re-pushes the argument words as they are; gate b (lediff.py --callmap) verifies from the linked code that each E
    is a pure pass-through.  These declarations are no second type of P: the inventory leaves them out (lane 4.T4)."""
    pairs = {}
    for l in open(os.path.join(ROOT, 'link', 'modular', 'callmap.txt')):
        w = l.split('#')[0].split()
        if len(w) < 2: continue
        e = w[0]
        if ':' in e:
            p, e = e.split(':', 1)
            if p != prog: continue
        pairs[e] = w[1]
    out = {}
    for f in phase3_files(prog):
        defs = {nm for ln, kind, static, nm, ty, txt in statements(source_text(prog, f)) if kind == 'fdef'}
        ps = {pairs[e] for e in defs if e in pairs}
        if ps: out[f] = ps
    return out

def inventory(prog):
    """{symbol: {type: [(file, line, kind)]}} over the program's sources (static symbols left out; the platform
    declarations of the pass-through files, passthrough_decls, left out)"""
    inv = collections.defaultdict(lambda: collections.defaultdict(list)); statics = set()
    pt = passthrough_decls(prog)
    for f in program_sources(prog):
        for ln, kind, static, nm, ty, txt in statements(source_text(prog, f)):
            if static: statics.add((f, nm)); continue
            if kind == 'decl' and nm in pt.get(f, ()): continue
            inv[nm][ty].append((f, ln, kind))
    for f, nm in statics: inv.pop(nm, None)
    return inv

def single(prog):
    """{symbol: type} of the symbols with one type that the database knows (functions and data of the program)"""
    inv = inventory(prog); d = db(prog); sk = skip().get(prog, set()); out = {}
    for nm, tys in inv.items():
        if nm not in d or nm in sk or d[nm]['kind'] not in ('func', 'asm', 'data', 'bss', 'label'): continue
        if len(tys) == 1:
            ty = next(iter(tys))
            if any(t in TYPEDEFS for t in re.findall(r'\w+', ty)): continue      # needs a system header / farproc.h
            if any(t not in HEADER_TAGS for t in re.findall(r'\b(?:struct|union|enum)\s+(\w+)', ty)): continue   # a file's own record type
            out[nm] = ty
    return out, inv

# the record types of the shared headers: records.h, world.h and (phase 4, lane 4.T2a) every other header of include/ (the
# area headers <prefix><area>.h, where a type lane puts a record type that only its area uses, docs/refactor/phase4-rules.md
# section 4, and the area's own headers such as vmode.h)
# (lane 4.T4: union and enum tags too) and the record types of the C library headers the platform headers include
# (<i86.h>: union REGS, struct SREGS; <dos.h>: struct find_t)
LIB_TAGS = {'REGS', 'SREGS', 'find_t'}
HEADER_TAGS = {m for h in ['records.h', 'world.h'] + sorted(f for f in os.listdir(os.path.join(ROOT, 'include')) if f.endswith('.h') and f not in ('records.h', 'world.h'))
               for m in re.findall(r'(?:struct|union|enum)\s+(\w+)\s*\{', open(os.path.join(ROOT, 'include', h)).read())} | LIB_TAGS

def decl_text(ty, nm):
    return 'extern ' + ty + ';'

def cmd_scan():
    for prog in ('CODE1', 'CODE2'):
        s, inv = single(prog); d = db(prog)
        multi = [n for n, t in inv.items() if n in d and len(t) > 1]
        print('%s: %d symbols declared, %d with one type, %d with several' % (prog, len([n for n in inv if n in d]), len(s), len(multi)))

def cmd_multitype():
    rows = []
    for prog in ('CODE1', 'CODE2'):
        inv = inventory(prog); d = db(prog); sk = skip().get(prog, set())
        for nm in sorted(inv):
            if nm not in d: continue
            tys = inv[nm]
            one = next(iter(tys)) if len(tys) == 1 else None
            # a type of the C library (FILE, size_t, ...) or of farproc.h is a header's type: a multi-type symbol is
            # one with several types or a record type of a file's own (lane 4.T4; `gen` still leaves the typedefs out)
            filetype = one is not None and d[nm]['kind'] in ('func', 'asm', 'data', 'bss', 'label') and (
                any(t not in HEADER_TAGS for t in re.findall(r'\b(?:struct|union|enum)\s+(\w+)', one)))
            if len(tys) > 1 or nm in sk or filetype:
                for ty, where in sorted(tys.items()):
                    rows.append((prog, nm, 'types' if len(tys) > 1 else 'rejected' if nm in sk else 'file type', ty,
                                 ' '.join(sorted({'%s:%d' % (f.split('/')[-1], ln) for f, ln, k in where}))))
    with open(os.path.join(ROOT, 'docs', 'refactor', 'multitype.csv'), 'w', newline='') as fh:
        w = csv.writer(fh); w.writerow(['program', 'symbol', 'why', 'type', 'declared at'])
        w.writerows(rows)
    print('%d symbols, %d rows' % (len({(r[0], r[1]) for r in rows}), len(rows)))

def cmd_gen(prog, only=()):
    s, inv = single(prog); d = db(prog); groups = collections.defaultdict(list)
    for nm, ty in s.items():
        h = hname(prog, d[nm]['area'])
        if only and h not in only: continue
        first = min((f, ln) for f, ln, k in inv[nm][ty])
        groups[h].append((d[nm]['kind'] in ('data', 'bss'), first, nm, ty))
    for h, items in sorted(groups.items()):
        guard = '_' + h.upper().replace('.', '_')
        lines = ['/* %s: the functions and data of %s that every file declares with one type (generated by' % (h, prog.replace('CODE', 'CODE.')),
                 '   tools/refactor/decls.py gen %s from the sources; areas: names/%s.csv).  Included behind the BSS block of' % (prog, prog),
                 '   a file (docs/BSS.md: the first declarations decide the layout of _BSS). */',
                 '#ifndef %s' % guard, '#define %s' % guard]
        for isdata, first, nm, ty in sorted(items, key=lambda x: (x[0], x[2])):
            lines.append(decl_text(ty, nm))
        lines.append('#endif')
        open(os.path.join(ROOT, 'include', h), 'w').write('\n'.join(lines) + '\n')
        print(h, len(items))

def header_syms():
    out = {}
    for h in os.listdir(os.path.join(ROOT, 'include')):
        if re.match(r'c[12]\w+\.h$', h) and h not in ('chars.h',):
            for l in open(os.path.join(ROOT, 'include', h)):
                m = re.match(r'extern (.*);$', l.strip())
                if m:
                    ty = m.group(1); out[(h, ident_of(ty))] = ty
    return out

def ident_of(ty):
    return ident(re.sub(r'^(?:(?:const|volatile|unsigned|signed|_Packed|__far|__near)\s+)*(?:struct\s+\w+|union\s+\w+|enum\s+\w+|char|short|int|long|void|float|double|unsigned|signed|' + '|'.join(TYPEDEFS) + r')\b(?:\s+(?:int|char|long|short|const|volatile)\b)*', '', ty))

def cmd_apply(prog, mods):
    hs = header_syms(); bysym = {}
    for (h, nm), ty in hs.items():
        if h.startswith(PREFIX[prog]): bysym[nm] = (h, ty)
    for mod in mods:
        f = 'src/%s/%s.c' % (prog, mod)
        if not os.path.exists(os.path.join(ROOT, f)): raise SystemExit('decls apply works on the layout before phase 2 (src/<PROG>/<module>.c); edit the fragments instead')
        text = names.read(os.path.join(ROOT, f)); lines = text.split('\n')
        toks = set(re.findall(r'[A-Za-z_]\w*', strip(text)))
        need = sorted({bysym[t][0] for t in toks if t in bysym})
        if not need: continue
        # drop local declarators whose type is the header's
        drop = collections.defaultdict(list)
        for ln, kind, static, nm, ty, txt in statements(text):
            if kind == 'decl' and not static and nm in bysym and bysym[nm][1] == ty: drop[ln].append(txt)
        removed = 0
        for ln, decls in drop.items():
            k = ln - 1
            # the statement starts on line ln and (here) must end on it: single-line statements only
            l = lines[k]; code = strip(l)
            m = re.match(r'(\s*)extern\s+(.*?);(.*)$', code)
            if not m or code.count(';') != 1 or '{' in code: continue
            stmt = l[len(m.group(1)):l.index(';') + 1]; tail = l[l.index(';') + 1:]
            spec_rest = re.match(r'extern\s+((?:(?:const|volatile|unsigned|signed|_Packed|__far|__near)\s+)*(?:struct\s+\w+|union\s+\w+|enum\s+\w+|char|short|int|long|void|float|double|unsigned|signed|' + '|'.join(TYPEDEFS) + r')\b(?:\s+(?:int|char|long|short|const|volatile)\b)*)\s*(.*);$', strip(stmt))
            if not spec_rest: continue
            parts = [p.strip() for p in split_top(stmt[len('extern ') + len(spec_rest.group(1)):-1].strip())]
            keep = [p for p in parts if p not in [x.strip() for x in decls]]
            if len(keep) == len(parts): continue
            removed += len(parts) - len(keep)
            new = (m.group(1) + 'extern ' + spec_rest.group(1).strip() + ' ' + ', '.join(keep) + ';' if keep else m.group(1).rstrip())
            lines[k] = (new + tail).rstrip() if (new + tail).strip() else ''
        # include behind the BSS block, else behind the leading #include lines
        at = next((i + 1 for i, l in enumerate(lines) if '/* BSS end */' in l), None)
        if at is None:
            at = 0
            while at < len(lines) and re.match(r'\s*#\s*include', lines[at]): at += 1
        lines[at:at] = ['#include "%s"' % h for h in need]
        open(os.path.join(ROOT, f), 'w', encoding='latin-1').write('\n'.join(lines))
        print('%s: %s; %d local declarators dropped' % (mod, ' '.join(need), removed))

if __name__ == '__main__':
    a = sys.argv[1:]
    if not a: print(__doc__); sys.exit(1)
    if a[0] == 'scan': cmd_scan()
    elif a[0] == 'multitype': cmd_multitype()
    elif a[0] == 'gen': cmd_gen(a[1], set(a[2:]))
    elif a[0] == 'apply': cmd_apply(a[1], a[2:])
