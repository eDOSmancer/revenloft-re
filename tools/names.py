#!/usr/bin/env python3
"""The symbol database names/CODE1.csv, names/CODE2.csv and the name translation of the sources (docs/REFACTOR.md 0.2, 0.3).

usage: tools/names.py check  [PROG]            the database is consistent and covers every symbol of the sources
       tools/names.py apply  {new|original} [PROG] [--dry]
                                               rewrite the working tree from one name set to the other (token-exact)
       tools/names.py rename [STEP] [--dry]   apply link/modular/renames.txt (lane 4.R1): the database rows and every
                                               tracked text file except history and generated inventories (RENAME_KEEP)
       tools/names.py verify [REV] [--allow FILE]
                                               back-translate every source (to original names) and compare its code
                                               tokens with git revision REV (default: tag phase0-base); comments are
                                               not compared, so it holds as long as the code changed by renames only.
                                               --allow (phase 3, link/modular/allow.txt): a module that holds a symbol
                                               of the allow-list is not compared (its body changed on purpose), and a
                                               header that differs is reported, not a failure (gate b judges the code
                                               compiled with it); code new in phase 3 lies in @modular regions, which
                                               are not part of any module's text
       tools/names.py stats  [PROG]            counts per kind, renamed, proposed, confidence, twins
       tools/names.py seed   [--force]         (re)generate the database from the reference build's maps and
                                               docs/refactor/*.csv and docs/REFACTOR.md appendix B (identity names)

The database has one row per symbol of a program (columns: COLUMNS below).  `original` is the name the
byte-exact build needs; `new` is the name the sources use.  tools/build.py translates every `new` token back to
its `original` when it copies a source into the work directory, so the compiler sees the original text whatever
the sources are called.  This matters most for the uninitialised data: the original `B<address>_xx` names are fitted
to the compiler's symbol hash and decide the layout of _BSS (docs/BSS.md); the new names may be anything.

What a symbol is: a token of the code (not of comments; string literals only inside #pragma lines, where they
name linker symbols) that has the shape of a generated name (FUN_, DAT_, PTR_, LAB_, VID_, VIEW_, ALT_, s_
prefixes; B<8 hex digits>), or the original or new name of a database row.  `_NAME` (the cdecl label an assembler
file gives a routine) follows NAME.  Translation covers code, #pragma strings and comments; other string and
character literals are never changed.  In comments, translation back to original names leaves words without `_` or
digit alone (a new name `ticks` is also an English word); the compiler does not see comments, so the work copy can
differ from the original text there and nowhere else.

Which program a file belongs to: the fragments listed for its modules (link/exact/<PROG>/*.lst, else
src/<PROG>/<module>.c|.asm); a header in include/ belongs to every program one of whose C files includes it
(directly or through another header) - names in a shared header are looked up in the databases of all of them.
"""
import sys, os, re, csv, subprocess, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fragments as fragmod
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROGS = ('CODE1', 'CODE2')
COLUMNS = ['original', 'new', 'kind', 'module', 'addr', 'type', 'area', 'state', 'confidence', 'proposed', 'evidence',
           'twin', 'twin_status', 'testability', 'summary']
KINDS = {'func': 'C function', 'asm': 'assembler routine (public)', 'label': 'assembler label that C code names',
         'data': 'initialised data', 'bss': 'uninitialised data (fitted name, docs/BSS.md)',
         'view': 'macro naming a part of another object (STANDIN view)', 'alias': 'second declaration of a symbol (#pragma aux NAME "original")',
         'local': 'file-local symbol (static, or a name the module defines but does not export)', 'entry': 'fixed name (main)',
         'decl': 'declared, defined nowhere in the program (an unused declaration)'}
FIXED = {'main'}
GENERATED = re.compile(r'(?:FUN|DAT|PTR|LAB|VID|VIEW|ALT)_\w+|s_\w+|B[0-9a-f]{8}\w*$')
IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
# C89 keywords, Watcom extensions and the names of the C library and of Watcom's run-time the programs link
RESERVED = set('''auto break case char const continue default do double else enum extern float for goto if int long
register return short signed sizeof static struct switch typedef union unsigned void volatile while
_asm __asm _cdecl __cdecl _far __far _near __near _huge __huge _interrupt __interrupt _loadds __loadds _pascal __pascal
_saveregs __saveregs _segment __segment _segname __segname _self __self _based __based _export __export _fortran
__fortran _syscall __syscall _stdcall __stdcall __inline _Packed _Seg16 __pragma main'''.split())

def rel(p): return os.path.relpath(p, ROOT)

# ---- lexing ---------------------------------------------------------------------------------------------------------
def segments(text, lang):
    """[(kind, start, end)] covering text; kind: 'code', 'comment', 'string' (literals that are never translated).
    lang 'c': /* */ and // comments, "..." and '...' literals, except that the literals of a #pragma line are code
    (they name linker symbols).  lang 'asm': ; comments, '...' / "..." literals."""
    out = []; i = 0; n = len(text); start = 0; pragma = False; bol = True
    def flush(k, a, b):
        if a < b: out.append((k, a, b))
    while i < n:
        c = text[i]
        if c == '\n': pragma = False; bol = True; i += 1; continue
        if bol and lang == 'c' and c not in ' \t':
            bol = False
            if c == '#' and re.match(r'#\s*pragma\b', text[i:i + 40]): pragma = True
        if lang == 'c' and text.startswith('/*', i):
            j = text.find('*/', i + 2); j = n if j < 0 else j + 2
            flush('code', start, i); flush('comment', i, j); i = start = j; continue
        if (lang == 'c' and text.startswith('//', i)) or (lang == 'asm' and c == ';'):
            j = text.find('\n', i); j = n if j < 0 else j
            flush('code', start, i); flush('comment', i, j); i = start = j; continue
        if c in '"\'':
            j = i + 1
            while j < n and text[j] != c and text[j] != '\n': j += 2 if text[j] == '\\' and lang == 'c' else 1
            j = min(j + 1, n)
            if not pragma: flush('code', start, i); flush('string', i, j); start = j
            i = j; continue
        i += 1
    flush('code', start, n)
    return out

def lang_of(path): return 'asm' if path.lower().endswith('.asm') else 'c'

def tokens(text, lang, kinds=('code',)):
    for k, a, b in segments(text, lang):
        if k in kinds:
            for m in IDENT.finditer(text, a, b): yield m.group(0)

def substitute(text, lang, fn, kinds=('code', 'comment')):
    """replace every identifier token t in the segments of the given kinds by fn(t) (None: keep)"""
    out = []; last = 0
    for k, a, b in segments(text, lang):
        if k not in kinds: continue
        for m in IDENT.finditer(text, a, b):
            r = fn(m.group(0))
            if r is not None and r != m.group(0): out.append(text[last:m.start()]); out.append(r); last = m.end()
    out.append(text[last:])
    return ''.join(out)

def read(path): return open(path, encoding='latin-1', newline='').read()
def write(path, s): open(path, 'w', encoding='latin-1', newline='').write(s)

# ---- which files belong to a program --------------------------------------------------------------------------------
def order(prog):
    out = []
    for l in open(os.path.join(ROOT, 'link', prog, 'order.txt')):
        l = l.split('#')[0].strip()
        if l:
            kind, name, *rest = l.split(None, 2); out.append((kind, name, rest[0] if rest else ''))
    return out

def fragments(prog, module, kind):
    """the source files (repository-relative) that hold the module's fragments, in the order of the fragment list
    link/exact/<PROG>/<module>.lst (tools/fragments.py: generated from the markers in the files)"""
    out = []
    for f, t in fragmod.module_pieces(prog, module):
        if f not in out: out.append(f)
    return out

def pieces(prog, module):
    """[(path, text)]: the module's translation unit as the exact build puts it together (tools/fragments.py)"""
    return fragmod.module_pieces(prog, module)

def modules(prog):
    """[(kind, module, options, [fragment files])] for the compiled and assembled objects of order.txt"""
    return [(k, n, a, fragments(prog, n, k)) for k, n, a in order(prog) if k in ('c', 'asm')]

def text_of(prog, f):
    """the text of a source file as seen by prog: a file of src/ with the regions of prog only (other program's
    regions blank), a header as it is"""
    return fragmod.modular_text(prog, f) if f.startswith('src/') else read(os.path.join(ROOT, f))

def includes(text): return re.findall(r'^\s*#\s*include\s*"([^"]+)"', text, re.M)

def headers():
    """{header file name: {programs}} for include/*: the programs whose C files include it, directly or not"""
    inc = os.path.join(ROOT, 'include'); names = sorted(f for f in os.listdir(inc) if f.endswith('.h') and os.path.isfile(os.path.join(inc, f)))
    nested = {f: includes(read(os.path.join(inc, f))) for f in names}; out = {f: set() for f in names}
    for prog in PROGS:
        todo = [h for k, m, a, fr in modules(prog) if k == 'c' for f, t in pieces(prog, m) for h in includes(t)]
        todo += [h for f in modular_only_files(prog) for h in includes(text_of(prog, f))]      # files new in phase 3 (C references)
        while todo:
            h = todo.pop()
            if h in out and prog not in out[h]: out[h].add(prog); todo += nested.get(h, [])
    return out

def modular_only_files(prog):
    """the C files of link/modular/<PROG>/order.txt (kinds c and cref) that are no fragment of an original module:
    files made in phase 3, such as the C references of assembler routines"""
    p = os.path.join(ROOT, 'link', 'modular', prog, 'order.txt'); out = []
    if not os.path.exists(p): return out
    for l in open(p):
        w = l.split('#')[0].split()
        if len(w) >= 3 and w[0] in ('c', 'cref') and w[2].startswith('src/') and not fragmod.file_modules(w[2], prog): out.append(w[2])
    return out

def program_files(prog):
    """repository-relative paths of every source the build of prog reads (fragments, then the headers it includes)"""
    fs = [f for k, m, a, fr in modules(prog) for f in fr]
    return fs + ['include/' + h for h, p in sorted(headers().items()) if prog in p]

def all_files():
    """{path: {programs}} of every source file the builds read, plus every file under include/ (used or not)"""
    out = {}
    for prog in PROGS:
        for f in program_files(prog): out.setdefault(f, set()).add(prog)
    for h, p in headers().items(): out.setdefault('include/' + h, set()).update(p)
    return out

# ---- the database ---------------------------------------------------------------------------------------------------
def dbpath(prog): return os.path.join(ROOT, 'names', prog + '.csv')

def load(prog):
    with open(dbpath(prog), newline='') as f:
        rows = list(csv.DictReader(f))
    if rows and list(rows[0].keys()) != COLUMNS: raise SystemExit('%s: columns are not %s' % (rel(dbpath(prog)), ','.join(COLUMNS)))
    return rows

def save(prog, rows):
    os.makedirs(os.path.dirname(dbpath(prog)), exist_ok=True)
    with open(dbpath(prog), 'w', newline='') as f:
        w = csv.DictWriter(f, COLUMNS, lineterminator='\n'); w.writeheader(); w.writerows(rows)

class Names:
    """the name maps of one or several programs (several: a header they share; a name must mean the same in all of
    them that know it).  to_original / to_new translate one token: None if it is no name of theirs."""
    def __init__(self, progs, rows=None):
        self.progs = progs; self.n2o = []; self.o2n = []
        for p in progs:
            rs = rows[p] if rows else load(p)
            self.o2n.append({r['original']: r['new'] for r in rs}); self.n2o.append({r['new']: r['original'] for r in rs})
    def _one(self, t, maps, what):
        v = {m[t] for m in maps if t in m}
        if len(v) > 1: raise NameError('%s is %s in %s: ambiguous in a file they share' % (t, ' / '.join(sorted(v)), ','.join(self.progs)))
        return v.pop() if v else None
    def is_new(self, t): return any(t in m for m in self.n2o)
    def stale(self, t):
        """the new name of t if t is an original name that the database renames and no program uses as a new name"""
        if self.is_new(t): return None
        v = {m[t] for m in self.o2n if t in m and m[t] != t}
        return v.pop() if v else None
    def to_original(self, t):
        r = self._one(t, self.n2o, 'new')
        if r is not None: return r
        if self.stale(t): raise NameError('%s is an original name, but the database renames it to %s' % (t, self.stale(t)))
        if t[:1] == '_' and self.is_new(t[1:]): return '_' + self._one(t[1:], self.n2o, 'new')
        if GENERATED.match(t): raise NameError('%s is not in the database of %s' % (t, ','.join(self.progs)))
        return None
    def to_new(self, t):
        r = self._one(t, self.o2n, 'original')
        if r is not None: return r
        if t[:1] == '_' and any(t[1:] in m for m in self.o2n): return '_' + self._one(t[1:], self.o2n, 'original')
        return None

def translate(text, lang, names, direction='original', where=''):
    """text with every database name replaced (code, comments and #pragma strings; code tokens must be known names
    when direction is 'original': an unknown generated name or a stale original name is an error)"""
    errs = []
    def code(t):
        try: return names.to_original(t) if direction == 'original' else names.to_new(t)
        except NameError as e: errs.append(str(e)); return None
    def comment(t):
        if direction == 'original' and not re.search(r'[_0-9]', t): return None   # a plain word ('ticks') is prose, not a name
        try: return names.to_original(t) if direction == 'original' else names.to_new(t)
        except NameError: return None                                       # names of other programs, history: left as they are
    out = []; last = 0
    for k, a, b in segments(text, lang):
        if k == 'string': continue
        f = code if k == 'code' else comment
        for m in IDENT.finditer(text, a, b):
            r = f(m.group(0))
            if r is not None and r != m.group(0): out.append(text[last:m.start()]); out.append(r); last = m.end()
    out.append(text[last:])
    if errs:
        u = sorted(set(errs)); raise SystemExit('%s: %d name error(s):\n  %s' % (where or 'translate', len(u), '\n  '.join(u[:20])))
    return ''.join(out)

class Lenient(Names):
    """Names for test sources (tests/): a token that is no name of the database (a test's own name, a name of the
    other set) is left as it is instead of being an error, so tests may use original and new names alike"""
    def to_original(self, t):
        try: return Names.to_original(self, t)
        except NameError: return None
    def to_new(self, t):
        try: return Names.to_new(self, t)
        except NameError: return None

def test_files():
    """{path: (program,)} of the test sources that name game symbols, from tests/manifest.txt: a test's driver, its
    linked .c / .asm files, its fakes and its script.  Twin tests (PROGS 1,2) are written with CODE.2's names"""
    out = {}; mf = os.path.join(ROOT, 'tests', 'manifest.txt')
    if not os.path.exists(mf): return {}
    for l in open(mf):
        f = l.split('#')[0].split()
        if len(f) < 3: continue
        prog = 'CODE1' if f[1] == '1' else 'CODE2'
        items = [] if f[2] == 'program' else [f[2]]
        for o in f[3:]:
            k, _, v = o.partition('=')
            if k in ('link', 'fakes'): items += [x for x in v.split(',') if x.endswith(('.c', '.asm', '.h')) and not x.startswith('src/')]
            elif k == 'script': items.append(v)
        for x in items:
            if os.path.exists(os.path.join(ROOT, 'tests', x)): out.setdefault('tests/' + x, set()).add(prog)
    return {k: tuple(sorted(v)) for k, v in out.items()}

_cache = {}
def translator(prog):
    """for tools/build.py: a function (repository-relative path, text) -> text with original names for the build of prog"""
    hs = headers()
    def run(path, text):
        progs = tuple(sorted(hs.get(os.path.basename(path), {prog}))) if path.startswith('include/') else (prog,)
        if prog not in progs: progs = tuple(sorted(set(progs) | {prog}))
        if progs not in _cache: _cache[progs] = Names(progs)
        return translate(text, lang_of(path), _cache[progs], 'original', path)
    return run

# ---- check ----------------------------------------------------------------------------------------------------------
def valid_new(n): return re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]*', n) and n not in RESERVED and not re.match(r'__|_[A-Z]', n)

def check(progs, quiet=False):
    errs = []; warn = []; db = {}
    for p in PROGS:
        if not os.path.exists(dbpath(p)): raise SystemExit('%s missing (tools/names.py seed)' % rel(dbpath(p)))
        db[p] = load(p)
    libnames = set()
    for p in progs:
        rows = db[p]; seen = {}; newseen = {}; origs = {r['original'] for r in rows}
        for r in rows:
            o, n = r['original'], r['new']
            if o in seen: errs.append('%s: %s has two rows' % (p, o))
            seen[o] = r
            if r['kind'] not in KINDS: errs.append('%s: %s: unknown kind %r' % (p, o, r['kind']))
            if n in newseen: errs.append('%s: %s and %s both map to %s' % (p, newseen[n], o, n))
            newseen[n] = o
            if n != o:
                if o in FIXED or r['kind'] == 'entry': errs.append('%s: %s cannot be renamed' % (p, o))
                if not valid_new(n): errs.append('%s: %s -> %r is not a valid, unreserved C identifier (no __ or _X prefix)' % (p, o, n))
                if n in origs: errs.append('%s: %s -> %s is the original name of another symbol' % (p, o, n))
                if len(n) > 64: warn.append('%s: %s -> %s is longer than 64 characters' % (p, o, n))
            if r['confidence'] not in ('', 'certain', 'likely', 'guess'): errs.append('%s: %s: confidence %r' % (p, o, r['confidence']))
            if r['twin_status'] not in ('', 'proposed', 'confirmed'): errs.append('%s: %s: twin_status %r' % (p, o, r['twin_status']))
        # twins: the partner row exists, points back, same kind
        other = [q for q in PROGS if q != p][0]; od = {r['original']: r for r in db[other]}
        for r in rows:
            t = r['twin']
            if not t: continue
            if t not in od: errs.append('%s: %s: twin %s is not in %s' % (p, r['original'], t, other)); continue
            if od[t]['twin'] != r['original']: errs.append('%s: %s: twin %s names %r as its twin' % (p, r['original'], t, od[t]['twin']))
            if od[t]['kind'] != r['kind'] and {od[t]['kind'], r['kind']} - {'data', 'bss', 'func', 'asm', 'label'}:
                errs.append('%s: %s (%s) and its twin %s (%s) are of different kinds' % (p, r['original'], r['kind'], t, od[t]['kind']))
            if r['new'] != r['original'] and od[t]['new'] != od[t]['original'] and r['new'] != od[t]['new']:
                warn.append('twins %s / %s have different new names %s / %s' % (r['original'], t, r['new'], od[t]['new']))
    # the sources: every generated-shape code token is a database name; every database name is in the sources once
    files = all_files(); used = {p: {} for p in progs}; newnames = {p: {r['new'] for r in db[p]} for p in PROGS}
    for f, ps in sorted(files.items()):
        ps = [p for p in sorted(ps) if p in progs]
        if not ps: continue
        lang = lang_of(f)
        # a source file is read per program (its regions for that program); a header with all its programs' names
        views = [((p,), text_of(p, f)) for p in ps] if f.startswith('src/') else [(tuple(ps), read(os.path.join(ROOT, f)))]
        for vps, text in views:
            n = Names(vps, db)
            for t in set(tokens(text, lang)):
                known = n.is_new(t) or (t[:1] == '_' and n.is_new(t[1:]))
                try: n.to_original(t)
                except NameError as e: errs.append('%s: %s' % (f, e)); continue
                if known:
                    for p in vps:
                        nm = newnames[p]
                        if t in nm or t[1:] in nm: used[p].setdefault(t if t in nm else t[1:], []).append(f)
    for d in ('src', 'include'):                                            # files no build reads
        for dp, dn, fn in os.walk(os.path.join(ROOT, d)):
            for x in fn:
                f = rel(os.path.join(dp, x))
                if f not in files and not x.endswith('.md') and not fragmod.is_host(f): warn.append('%s is not a fragment of any module and not a header' % f)
    for p in progs:
        for r in db[p]:
            if r['new'] not in used[p] and r['kind'] != 'entry': warn.append('%s: %s (%s) is not used in the sources' % (p, r['new'], r['original']))
    if not quiet:
        for w in warn[:20]: print('  warning: ' + w)
        if len(warn) > 20: print('  warning: ... %d more' % (len(warn) - 20))
    for e in errs[:40]: print('  error: ' + e)
    if len(errs) > 40: print('  error: ... %d more' % (len(errs) - 40))
    print('names check: %s (%s; %d errors, %d warnings)' % ('OK' if not errs else 'FAILED', ', '.join('%s %d symbols' % (p, len(db[p])) for p in progs), len(errs), len(warn)))
    return not errs

# ---- apply ----------------------------------------------------------------------------------------------------------
def apply(direction, progs, dry=False):
    """rewrite every source file of the given programs, the tool tables that name symbols (link/*/order.txt) and the
    test sources of tests/manifest.txt (test_files)"""
    files = all_files(); changed = 0
    for f, ps in sorted(files.items()):
        if not set(ps) & set(progs): continue
        n = Names(tuple(sorted(ps)))
        s = read(os.path.join(ROOT, f))
        t = translate(s, lang_of(f), n, direction, f)
        if t != s:
            changed += 1
            if not dry: write(os.path.join(ROOT, f), t)
    for f, ps in sorted(test_files().items()):                              # the tests (tests/manifest.txt)
        if not set(ps) & set(progs): continue
        s = read(os.path.join(ROOT, f)); t = translate(s, 'asm' if f.endswith(('.asm', '.txt')) else 'c', Lenient(ps), direction, f)
        if t != s:
            changed += 1
            if not dry: write(os.path.join(ROOT, f), t)
    for p in progs:                                                         # tool tables that hold names: link order
        f = os.path.join('link', p, 'order.txt'); s = read(os.path.join(ROOT, f)); n = Names((p,))
        m = n.o2n[0] if direction == 'new' else n.n2o[0]
        t = IDENT.sub(lambda x: m.get(x.group(0), x.group(0)), s)
        if t != s:
            changed += 1
            if not dry: write(os.path.join(ROOT, f), t)
    print('names apply %s: %d files %s' % (direction, changed, 'would change' if dry else 'changed'))

# ---- rename (phase 4, lane 4.R1) ------------------------------------------------------------------------------------
RENAMES = os.path.join(ROOT, 'link', 'modular', 'renames.txt')
# files a rename leaves as they are: history (REFACTOR.md's Status paragraphs, the phase 1 proposals and notes, the
# phase 2 / 3 records), the inventories the integrator regenerates or no tool reads any more, the expected files
# (never edited), the mutation records (tools/refactor/mutrec.py rekey) and the database and the rename list themselves
RENAME_KEEP = re.compile(r'^(docs/REFACTOR\.md|docs/refactor/(proposals|perfile)/|docs/refactor/(phase2-log|naming-review|phase3-rules|phase4-lanes)\.md$|'
                         r'docs/refactor/(layout|phase4-work|standins|warn-baseline|port-probe|multitype|functions|calls|globals|modules|module_notes|testability|twins)\.csv$|'
                         r'tests/expected/|tests/mutation/|names/|link/modular/renames\.txt$)')
CODE_EXT = ('.c', '.h', '.asm', '.inc')

def renames(path=None):
    """[(prog or None, old, new, step)] of link/modular/renames.txt (`[CODE1:|CODE2:]OLD NEW STEP  # note`; a line
    without a program prefix renames the symbol in both programs)"""
    out = []; p = path or RENAMES
    if not os.path.exists(p): return out
    for k, l in enumerate(open(p).read().splitlines(), 1):
        w = l.split('#')[0].split()
        if not w: continue
        pfx, _, old = w[0].rpartition(':')
        if len(w) != 3 or pfx not in ('', 'CODE1', 'CODE2') or not all(IDENT.fullmatch(x) for x in (old, w[1])):
            raise SystemExit('%s:%d: not `[CODE1:|CODE2:]OLD NEW STEP`: %s' % (rel(p), k, l))
        out.append((pfx or None, old, w[1], w[2]))
    return out

def rename_map(prog=None, lines=None):
    """{old: new} of the rename list for prog (None: every line; a name renamed differently per program is an error)"""
    m = {}
    for p, o, n, s in (renames() if lines is None else lines):
        if prog and p not in (None, prog): continue
        if m.get(o, n) != n: raise SystemExit('rename list: %s renamed to %s and %s' % (o, m[o], n))
        m[o] = n
    return m

def rename_text(text, path, m):
    """text with every identifier old of m replaced by its new name: in a source (.c / .h / .asm) the code, comments and
    #pragma strings (the cdecl label `_old` too), never another literal - a fake's log line keeps the name it printed,
    so no expected file changes; in any other text file every word old"""
    if path.endswith(CODE_EXT):
        return substitute(text, lang_of(path), lambda t: m.get(t) or ('_' + m[t[1:]] if t[:1] == '_' and t[1:] in m else None))
    return IDENT.sub(lambda x: m.get(x.group(0), x.group(0)), text)

def rename(step=None, dry=False):
    """apply the lines of link/modular/renames.txt (of STEP only, if given): the database rows (new, proposed, a note
    in evidence; the summary text), then every tracked text file outside RENAME_KEEP, token-exact (rename_text).  A
    symbol made in phase 3 has no row: give it one first (phase4-rules section 4: `original` its phase 3 name).
    Idempotent: an old name that no file holds any more changes nothing."""
    lines = [r for r in renames() if step in (None, r[3])]
    if not lines: raise SystemExit('rename: no line%s in %s' % (' of ' + step if step else '', rel(RENAMES)))
    m = rename_map(None, lines); changed = 0
    for p in PROGS:
        rows = load(p); pm = rename_map(p, lines); hit = False
        for r in rows:
            if r['new'] in pm and r['kind'] != 'entry':
                o = r['new']; r['new'] = r['proposed'] = pm[o]; hit = True
                st = next(s for q, a, b, s in lines if a == o and q in (None, p))
                r['evidence'] = (r['evidence'] + '; ' if r['evidence'] else '') + '%s: renamed from %s' % (st, o)
            s2 = IDENT.sub(lambda x: pm.get(x.group(0), x.group(0)), r['summary'])
            if s2 != r['summary']: r['summary'] = s2; hit = True
        if hit:
            changed += 1
            if not dry: save(p, rows)
    files = subprocess.run(['git', 'ls-files', '-z'], cwd=ROOT, capture_output=True, text=True).stdout.split('\0')
    for f in files:
        if not f or RENAME_KEEP.match(f) or not os.path.isfile(os.path.join(ROOT, f)): continue
        s = read(os.path.join(ROOT, f))
        if '\0' in s: continue                                              # binary
        t = rename_text(s, f, m)
        if t != s:
            changed += 1
            if dry: print('  ' + f)
            else: write(os.path.join(ROOT, f), t)
    print('names rename: %d lines, %d files %s' % (len(lines), changed, 'would change' if dry else 'changed'))

# ---- verify ---------------------------------------------------------------------------------------------------------
CERTIFIED = 'Code-tokens: certified by SHA-1'

def certified(*paths):
    """the last commit that changed the code tokens of the given files on purpose (member names, types, constants,
    declarations: docs/REFACTOR.md 6.2, tasks 1.3-1.6; file composition: 6.3), each one certified by both SHA-1
    values; its message carries the trailer CERTIFIED.  None if there is none."""
    r = subprocess.run(['git', 'log', '-1', '--format=%H', '--fixed-strings', '--grep=' + CERTIFIED, '--'] + list(paths), cwd=ROOT,
                       capture_output=True, text=True).stdout.strip()
    return r or None

def _show(rev, f):
    r = subprocess.run(['git', 'show', '%s:%s' % (rev, f)], cwd=ROOT, capture_output=True)
    return None if r.returncode else r.stdout.decode('latin-1')

def module_at(rev, prog, module, kind):
    """the module's translation unit at revision rev: from its fragment list there (markers or, before phase 2, a list
    of whole files), else the file src/<PROG>/<module>.c|.asm; None if neither exists"""
    lst = _show(rev, 'link/exact/%s/%s.lst' % (prog, module))
    if lst is None:
        return _show(rev, 'src/%s/%s.%s' % (prog, module, 'asm' if kind == 'asm' else 'c'))
    out = []
    for l in lst.splitlines():
        l = l.split('#')[0].split()
        if not l: continue
        t = _show(rev, l[0])
        if t is None: return None
        if len(l) == 1: out.append(t); continue
        rs = fragmod.parse(l[0], t)
        out += [r.text for r in rs if r.kind == 'fragment' and (prog, module, int(l[1])) in r.tags]
    return ''.join(out)

# step 3.14: the headers that declare the pass-throughs for the game, and the platform headers whose include they replace
SVC_HEADERS = {'"c1svc.h"': '"c1pf.h"', '"c2svc.h"': '"c2pf.h"', '"res_svc.h"': '"pf_file.h"'}
SVC_INCLUDE = re.compile(r'(#\s*include\s*)("c1svc\.h"|"c2svc\.h"|"res_svc\.h")')

NOT_COMPARED = re.compile(r'^[ \t]*#[ \t]*(?:pragma[ \t]+pack\b|include\b)[^\n]*$', re.M)

def b4_proves(what, paths, b4, b4time):
    """phase 4: does gate b4 prove the module `PROG MODULE` (its tokens differ from the base)?  Yes when the last b4 run
    (build/gates/b4.json, tools/refactor/phase3ref.py) is newer than every file of the module and found every function,
    data object and uninitialised object of the module (names/<PROG>.csv, column module) equivalent to the phase 3
    build: the same bytes are a stronger proof than the same tokens.  No b4 verdicts, a stale run or a symbol of the
    module that b4 did not find equivalent: no (the module is compared by its tokens, as before)"""
    w = what.split()
    if len(w) != 2 or w[0] not in b4: return False
    bad_m, all_m = b4[w[0]]
    if w[1] in bad_m or w[1] not in all_m: return False
    return all(not os.path.exists(os.path.join(ROOT, f)) or os.path.getmtime(os.path.join(ROOT, f)) <= b4time for f in paths)

def verify(rev, allow_file=None):
    """the back-translated code tokens of every module's translation unit (and of every header) equal those at rev, or
    at the last commit that changed them with both SHA-1 values OK (see certified())"""
    if subprocess.run(['git', 'rev-parse', '-q', '--verify', rev + '^{commit}'], cwd=ROOT, capture_output=True).returncode:
        print('names verify: no revision %s - skipped' % rev); return True
    tr = {p: translator(p) for p in PROGS}; bad = []; n = 0; info = []
    skip = set()                                         # (prog, module) holding an allow-listed symbol
    skip4 = set(); b4 = {}; b4time = 0                   # phase 4 (docs/refactor/phase4-rules.md section 8)
    if allow_file:
        sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor')); import lediff
        for p in PROGS:
            al = lediff.read_allow(allow_file, p)
            skip |= {(p, r['module']) for r in load(p) if r['original'] in al}
        lists = os.path.join(ROOT, 'link', 'modular', 'phase4')
        if os.path.isdir(lists):                         # a module holding a symbol of a phase 4 list: reported only
            for p in PROGS:
                al = lediff.read_allow(lists, p)
                skip4 |= {(p, r['module']) for r in load(p) if r['original'] in al}
        bj = os.path.join(ROOT, 'build', 'gates', 'b4.json')   # gate b4's verdicts per symbol (tools/refactor/phase3ref.py)
        try:
            j = json.load(open(bj)); b4time = os.path.getmtime(bj)
            for p in PROGS:
                if isinstance(j.get(p, {}).get('nonequivalent'), list):
                    bad_m = {r['module'] for r in load(p) if r['original'] in set(j[p]['nonequivalent'])}
                    b4[p] = (bad_m, {r['module'] for r in load(p)})
        except (OSError, ValueError): pass
    # step 3.14: a call of a pass-through E of link/modular/callmap.txt counts as the call of the platform function P it
    # stands for (gate b verifies from the linked code that E is a pure pass-through to P and maps the calls the same way),
    # and an include of a header of SVC_HEADERS as the include of the platform header it replaces
    callmap = {}; callmap_rx = {}
    if allow_file:
        sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor')); import lediff
        for p in PROGS:
            callmap[p] = lediff.read_callmap(os.path.join(ROOT, 'link', 'modular', 'callmap.txt'), p)
            if callmap[p]: callmap_rx[p] = re.compile(r'\b(%s)\b' % '|'.join(sorted(callmap[p], key=len, reverse=True)))
    units = []
    for prog in PROGS:
        for kind, m, a, fr in modules(prog):
            old = 'src/%s/%s.%s' % (prog, m, 'asm' if kind == 'asm' else 'c')
            units.append(('%s %s' % (prog, m), [old, 'link/exact/%s/%s.lst' % (prog, m)] + fr, (prog,),
                          lambda prog=prog, m=m: ''.join(tr[prog](f, t) for f, t in pieces(prog, m)),
                          lambda r, prog=prog, m=m, kind=kind: module_at(r, prog, m, kind), 'asm' if kind == 'asm' else 'c'))
    for f, ps in sorted(all_files().items()):
        if f.startswith('include/'):
            units.append((f, [f], tuple(sorted(ps)), lambda f=f: read(os.path.join(ROOT, f)), lambda r, f=f: _show(r, f), lang_of(f)))
    for what, paths, ps, cur, at, lang in units:
        if not what.startswith('include/') and tuple(what.split()) in skip: info.append(what + ' (holds an allow-listed symbol)'); continue
        if not what.startswith('include/') and tuple(what.split()) in skip4: info.append(what + ' (holds a phase 4 symbol)'); continue
        base = certified(*paths) or rev
        o = at(base)
        if o is None:
            if allow_file and what.startswith('include/'): info.append(what + ' (new header, phase 3)'); continue   # no original to compare with (3.1, 3.9a)
            bad.append(what + ' (not in %s)' % base[:12]); continue
        t = cur(); n += 1
        if allow_file and callmap.get(ps[0] if ps else None):
            t = callmap_rx[ps[0]].sub(lambda m: callmap[ps[0]][m.group(0)], t)
            if not what.startswith('include/'): t = SVC_INCLUDE.sub(lambda m: m.group(1) + SVC_HEADERS[m.group(2)], t)
        if allow_file and not what.startswith('include/') and any(os.path.exists(os.path.join(ROOT, f)) and re.search(r'#include "c[12]state\.h"|; state member g_', read(os.path.join(ROOT, f))) for f in paths[2:]):
            # step 3.10: the module reaches globals through a state object (a file of it includes c2state.h, or names a
            # member as `g_name equ g_game+...  ; state member`): g->member instead of the global, declarations removed - its
            # tokens differ by design; gate b with link/modular/statemap.txt is the check of its code
            info.append(what + ' (state struct, gate b)'); continue
        if what.startswith('include/') and ps: t = tr[ps[0]](what, t)
        if base != rev and ps: o = tr[ps[0]](what if what.startswith('include/') else 'src/x.' + lang, o)
        if allow_file and lang == 'c':                   # phase 4: #pragma pack and #include lines are not compared
            t, o = NOT_COMPARED.sub('', t), NOT_COMPARED.sub('', o)
        if list(tokens(t, lang, ('code', 'string'))) != list(tokens(o, lang, ('code', 'string'))):
            if allow_file and what.startswith('include/'): info.append(what + ' (header changed)')
            elif allow_file and b4_proves(what, paths, b4, b4time): info.append(what + ' (tokens differ; gate b4: every symbol equivalent)')
            else: bad.append(what)
    for b in bad[:20]: print('  differs from %s: %s' % (rev, b))
    if info: print('  not compared / reported only: ' + ', '.join(info[:20]) + (' ... %d more' % (len(info) - 20) if len(info) > 20 else ''))
    print('names verify: %s (%d modules and headers back-translated, %d differ from %s outside comments%s)' % ('OK' if not bad else 'FAILED', n, len(bad), rev,
          '; %d skipped or reported only (allow-list, phase 4 lists, gate b4)' % len(info) if info else ''))
    return not bad

# ---- seed -----------------------------------------------------------------------------------------------------------
def _csv(name): return list(csv.DictReader(open(os.path.join(ROOT, 'docs', 'refactor', name), newline='')))

def _mapsyms(prog):
    """{name: (linear address, module)} of the public symbols of the game's objects in the reference build's map"""
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor')); import lediff
    exe = os.path.join(ROOT, 'build', 'CODE.' + prog[-1]); mp = os.path.join(ROOT, 'build', prog, 'link', 'CODE.MAP')
    if not os.path.exists(mp): raise SystemExit('seed needs the reference build (make): %s' % rel(mp))
    objs = lediff.LE(exe).objs; game = {n for k, n, a in order(prog) if k in ('c', 'asm')}; out = {}; bss = None
    for s, o, n, m in lediff.readmap(mp):
        if m in game: out[n] = (objs[s - 1][1] + o, m, s)
    for l in open(mp):
        x = re.match(r'_BSS\s+BSS\s+DGROUP\s+(000[12]):([0-9a-f]{8})', l)
        if x: bss = objs[int(x.group(1)) - 1][1] + int(x.group(2), 16)
    return out, bss

def _types(prog):
    """{name: declared type} from the definitions in the program's C files (best effort: one definition per name)"""
    out = {}
    for f in program_files(prog):
        if lang_of(f) != 'c': continue
        t = ''.join(read(os.path.join(ROOT, f))[a:b] if k != 'comment' else ' ' for k, a, b in segments(read(os.path.join(ROOT, f)), 'c'))
        for m in re.finditer(r'^[ \t]*((?:static[ \t]+)?[A-Za-z_][\w \t\*]*?)[ \t\*]*\b((?:FUN|DAT|PTR|LAB|VID)_\w+|s_\w+|B[0-9a-f]{8}\w*|main)[ \t]*\(([^;{}()]*(?:\([^;{}()]*\)[^;{}()]*)*)\)[ \t\n]*\{', t, re.M):
            ret = re.sub(r'\s+', ' ', m.group(1)).strip(); stars = re.search(r'\**$', t[m.start(1):m.start(2)].rstrip()).group(0)
            if not ret.startswith(('extern', 'typedef', 'return', 'else')): out.setdefault(m.group(2), '%s%s (%s)' % (ret, stars, re.sub(r'\s+', ' ', m.group(3)).strip()))
        for m in re.finditer(r'^[ \t]*((?:static[ \t]+|volatile[ \t]+|const[ \t]+|unsigned[ \t]+|signed[ \t]+|struct[ \t]+\w+[ \t]+|union[ \t]+\w+[ \t]+)*(?:char|short|int|long|void|float|double|unsigned|signed|struct[ \t]+\w+|\w+_t|[A-Z]\w*)[ \t]*(?:\*[ \t]*)*)\b((?:DAT|PTR|VID)_\w+|s_\w+|B[0-9a-f]{8}\w*)[ \t]*((?:\[[^\]]*\][ \t]*)*)[ \t]*[=;,]', t, re.M):
            if not m.group(1).lstrip().startswith(('extern', 'typedef', 'return')):
                out.setdefault(m.group(2), re.sub(r'\s+', ' ', (m.group(1) + m.group(3).replace(' ', ''))).strip())
    return out

def _proposals(text):
    """(program or None, original, proposed name, confidence) from docs/REFACTOR.md appendix B.2"""
    sec = text[text.index('### B.2'):text.index('### B.3')]; out = []
    if '\nCODE.2 game:' not in sec: return []                                     # B.2 now points to the database itself
    lib, game2, code1 = sec.split('\nCODE.2 game:')[0], sec.split('\nCODE.2 game:')[1].split('\nCODE.1:')[0], sec.split('\nCODE.1:')[1]
    def items(part): return [x.strip() for x in re.sub(r'\s+', ' ', part).split(' · ')]
    for it in items(lib.split('Library (CODE.1 name / CODE.2 twin where known):')[1]):
        m = re.match(r'`(FUN_[0-9a-f]{8})`(?: / `(FUN_[0-9a-f]{8})`)? (\w+\??)\.?$', it)
        if m:
            if m.group(2): out += [('CODE1', m.group(1), m.group(3)), ('CODE2', m.group(2), m.group(3))]
            else: out.append((None, m.group(1), m.group(3)))
    for it in items(game2):
        names = re.findall(r'`(\w+)`', it); words = re.sub(r'`\w+`|/', ' ', it).split()
        full = ['FUN_' + names[0][4:8] + n if not n.startswith('FUN_') else n for n in names]
        if len(names) == 1 and len(words) == 1: out.append(('CODE2', names[0], words[0].rstrip('.')))
        elif len(words) == 1: out += [('CODE2', n, words[0].rstrip('.')) for n in full]
        elif len(words) == len(names) + 1: out += [('CODE2', n, words[0] + '_' + w.rstrip('.')) for n, w in zip(full, words[1:])]
        elif len(words) == len(names): out += [('CODE2', n, w.rstrip('.')) for n, w in zip(full, words)]
        else: raise SystemExit('appendix B.2: cannot read %r' % it)
    for it in items(code1):
        m = re.match(r'`(FUN_[0-9a-f]{8})` (\w+\??)\.?$', it)
        if m: out.append(('CODE1', m.group(1), m.group(2)))
    return [(p, o, n.rstrip('?'), 'guess' if n.endswith('?') else 'likely') for p, o, n in out]

STATE = {'Game state, saved': 'game-saved', 'Game state, not saved': 'game', 'Static game data': 'static-data',
         'Engine / view state': 'engine', 'Platform state': 'platform'}
def _states(text):
    """{original: state class} of CODE.2 objects from docs/REFACTOR.md appendix B.3"""
    sec = text[text.index('### B.3'):text.index('## Appendix C')]; out = {}
    for m in re.finditer(r'\*\*([^*]+)\*\*:(.*?)(?=\n- \*\*|\Z)', sec, re.S):
        for n in re.findall(r'`\*?((?:DAT_|B)[0-9a-f]{8}\w*)`', m.group(2)): out.setdefault(n, STATE[m.group(1)])
    return out

def seed(force=False):
    if any(os.path.exists(dbpath(p)) for p in PROGS) and not force: raise SystemExit('the database exists (--force to regenerate)')
    doc = open(os.path.join(ROOT, 'docs', 'REFACTOR.md'), encoding='utf-8').read(); props = _proposals(doc); states = _states(doc)
    funcs = {(r['prog'], r['name']): r for r in _csv('functions.csv')}
    glob = {(r['prog'], r['object']): r for r in _csv('globals.csv')}
    test = {(r['prog'], r['name']): r for r in _csv('testability.csv')}
    notes = {(r['prog'], r['module']): r for r in _csv('module_notes.csv')}
    twins = {}
    for r in _csv('twins.csv'):
        if r['kind'] in ('func', 'data', 'bss') and r['name1'] and r['name2']:
            twins[('CODE1', r['name1'])] = r['name2']; twins[('CODE2', r['name2'])] = r['name1']
    db = {}; maps = {p: _mapsyms(p) for p in PROGS}
    for prog in PROGS:
        (syms, bss), other = maps[prog], maps[[x for x in PROGS if x != prog][0]][0]; types = _types(prog); toks = {}; defs = {}; alias = set(); local = set()
        for f in program_files(prog):
            t = read(os.path.join(ROOT, f))
            for x in tokens(t, lang_of(f)):
                if GENERATED.match(x) or x in FIXED and x in syms: toks.setdefault(x, f)
            for d in re.findall(r'^[ \t]*#[ \t]*define[ \t]+(\w+)', t, re.M): defs.setdefault(d, f)
            alias |= set(re.findall(r'#[ \t]*pragma[ \t]+aux[ \t]+(\w+)[ \t]+"', t))
            if lang_of(f) == 'asm': local |= set(re.findall(r'^[ \t]*(\w+)(?::|[ \t]+(?:label|db|dw|dd|df|dq|dt|proc|equ)\b)', t, re.M | re.I))
            else: local |= {n for l in re.findall(r'^[ \t]*static\b[^;{]*', t, re.M) for n in IDENT.findall(l)}
        rows = []
        for n, f in toks.items():
            if n[:1] == '_' and n[1:] in toks: continue                                  # cdecl label of an assembler routine
            if f.startswith('include/') and n not in syms and n in other and not any(
                    n in tokens(read(os.path.join(ROOT, g)), lang_of(g)) for g in program_files(prog) if not g.startswith('include/')):
                continue                                                                 # the other program's symbol in a shared header
            mod = os.path.splitext(os.path.basename(f))[0]; addr = ''
            if n in syms:
                a, mod, seg = syms[n]; addr = '%08x' % a; fr = funcs.get((prog, n))
                if seg == 1: kind = 'entry' if n in FIXED else 'label' if n.startswith('LAB_') else 'asm' if (fr and fr['kind'] == 'asm') or mod.startswith('a') else 'func'
                else: kind = 'bss' if bss is not None and a >= bss else 'data'
            elif n in defs: kind = 'view'; mod = os.path.splitext(os.path.basename(defs[n]))[0]
            elif n in alias: kind = 'alias'
            elif n in local: kind = 'local'
            else: kind = 'decl'
            rows.append(dict(original=n, new=n, kind=kind, module=mod, addr=addr, type=types.get(n, ''), area='', state='',
                             confidence='', proposed='', evidence='', twin='', twin_status='', testability='', summary=''))
        # code symbols first in address order, then data, then the rest by name
        rank = {'entry': 0, 'func': 0, 'asm': 0, 'label': 0, 'data': 1, 'bss': 2, 'view': 3, 'alias': 4, 'local': 5, 'decl': 6}
        rows.sort(key=lambda r: (rank[r['kind']], r['addr'] or 'z', r['original']))
        for r in rows:
            n = r['original']; nt = notes.get((prog, r['module']))
            if nt: r['area'] = nt['layer'] + (' (%s)' % nt['target'] if nt['target'] else '')
            t = test.get((prog, n))
            if t: r['testability'] = t['class'] + ('/' + t['sub'] if t['sub'] else '')
            if (prog, n) in twins: r['twin'] = twins[(prog, n)]; r['twin_status'] = 'proposed'
            if prog == 'CODE2' and n in states: r['state'] = states[n]
            g = glob.get((prog, n))
            if g and not r['type']: r['type'] = '%s bytes' % g['size']
        db[prog] = rows
    by = {p: {r['original']: r for r in db[p]} for p in PROGS}
    for p, o, n, c in props:
        for q in ([p] if p else [q for q in PROGS if o in by[q]]):
            if o not in by[q]: raise SystemExit('appendix B.2 names %s, which %s does not have' % (o, q))
            r = by[q][o]; r['proposed'] = n; r['confidence'] = c; r['evidence'] = 'docs/REFACTOR.md B.2 (read-through)'
    for p in PROGS:                                                          # the twin of a proposed function: the same name, a guess
        q = [x for x in PROGS if x != p][0]
        for r in db[p]:
            t = by[q].get(r['twin'])
            if r['proposed'] and t and not t['proposed'] and t['twin'] == r['original'] and r['evidence'].startswith('docs/'):
                t['proposed'] = r['proposed']; t['confidence'] = 'guess'; t['evidence'] = 'twin of %s (docs/refactor/twins.csv)' % r['original']
    for p in PROGS:
        for r in db[p]:
            if r['twin'] and r['twin'] not in by[[x for x in PROGS if x != p][0]]: r['twin'] = ''; r['twin_status'] = ''
        save(p, db[p]); print('%s: %d rows' % (rel(dbpath(p)), len(db[p])))

# ---- stats ----------------------------------------------------------------------------------------------------------
def stats(progs):
    from collections import Counter
    for p in progs:
        rows = load(p); k = Counter(r['kind'] for r in rows)
        print('%s: %d symbols (%s)' % (p, len(rows), ', '.join('%s %d' % kv for kv in sorted(k.items()))))
        print('  renamed %d, proposed %d (%s), twins %d (%d confirmed), with testability class %d' % (
            sum(r['new'] != r['original'] for r in rows), sum(bool(r['proposed']) for r in rows),
            ', '.join('%s %d' % kv for kv in sorted(Counter(r['confidence'] for r in rows if r['proposed']).items())),
            sum(bool(r['twin']) for r in rows), sum(r['twin_status'] == 'confirmed' for r in rows), sum(bool(r['testability']) for r in rows)))

if __name__ == '__main__':
    argv = sys.argv[1:]; allow_file = None
    if '--allow' in argv:
        i = argv.index('--allow'); allow_file = argv[i + 1] if i + 1 < len(argv) else None; del argv[i:i + 2]
    a = [x for x in argv if not x.startswith('--')]; cmd = a[0] if a else ''
    sel = lambda xs: tuple(x for x in xs if x in PROGS) or PROGS
    if cmd == 'check': sys.exit(0 if check(sel(a[1:]), '--quiet' in sys.argv) else 1)
    elif cmd == 'apply' and len(a) > 1 and a[1] in ('new', 'original'): apply(a[1], sel(a[2:]), '--dry' in sys.argv)
    elif cmd == 'rename': rename(a[1] if len(a) > 1 else None, '--dry' in sys.argv)
    elif cmd == 'verify': sys.exit(0 if verify(a[1] if len(a) > 1 else 'phase0-base', allow_file) else 1)
    elif cmd == 'stats': stats(sel(a[1:]))
    elif cmd == 'seed':
        seed('--force' in sys.argv)
    else: raise SystemExit(__doc__)
