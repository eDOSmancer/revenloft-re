#!/usr/bin/env python3
"""The phase 4 gate "tested and reviewed before changed" (docs/refactor/phase4-rules.md; `make phase4-check`, also
`coverage.py --since phase3`).

usage: tools/refactor/phase4check.py [--no-history] [--strict] [--run-missing [-j N]] [-v] [NAME ...]

For every entry of the phase 4 lists link/modular/phase4/*.txt (`[CODE1:|CODE2:]NAME STEP TEST[,TEST...]  # note`,
the format of link/modular/allow.txt; STEP 4.0 or 4.<lane>) - or only the entries naming NAME - it checks:

  1. tests    every TEST is in tests/manifest.txt and declares NAME in a `covers:` line (new or original name); at least
              one of them passed, with its current files and expected file, on the reference (build of tag phase2:
              build/test/results-reference.json) or - only for a function made in phase 3, which the reference does not
              have - on the phase 3 build (`make test CONFIG=phase3`, build/test/results-phase3.json)
  2. review   one of the TESTs' own files (driver, or script of an integration test) holds a branch review block for
              NAME (format below) and it is complete:
              - at least as many `if#k` lines as the function has `if` statements, `case#k` lines as `case` / `default`
                labels, `loop#k` lines as `for` / `while` / `do` loops and `cond#k` lines as `?:` operators - counted in
                the function's text at tag phase3 (build/ref3/src, `make phase3ref`), the version the change starts from
                (and at least one line for a function with none: `none: straight-line code`);
              - every such line names a case of the test (the first token of a line of the test's expected file; a token
                ending in `*` names every case with that prefix), or says `unreached:` with a reason;
              - a `mutate-branches:` line `K of N killed` (`make mutate-branches F=NAME T=TEST`); when
                tests/mutation/ has the run (tools/refactor/mutrec.py), K and N must be those of the run with the test's current
                files, and each surviving site (`+0x..`) must be named in the block with its reason
  3. history  (git; not with --no-history) the block was committed before the entry: the first commit that has the
              entry line is a descendant of, and not the same as, the first commit whose test file has the block - or
              the entry is not committed yet and the block is.  And the function's text in the block's commit is its
              text at tag phase3 (the review was made on the unchanged function) - or, where the text differs, no
              phase-4 list of the block's commit names the function: its code was then still byte-equivalent to the
              phase 3 build by gate b4 (the type lanes changed text with identical code), which is noted
  4. later    (git; lane 4.X3) a function on the lists of two lanes: the later entry needs the later lane's part of the
              review - a line `STEP: ...` in the block or a block `branch-review: NAME CODE2 (STEP)` - first committed
              after the earlier entry's commit and before its own, on the code as it was just before its own commit
              (text and branch counts), and a mutation record (if any) of a modular configuration made after the
              earlier entry's commit; entries on parallel lines of history, or in one commit, fail
              (later_lane_check; docs/refactor/phase4-rules.md section 2a); an entry on link/modular/transition-2a.txt
              (made before rule 2a, reviewed after the fact; a closed list) is waived only the order "before its own"
  5. deleted  an entry whose note starts with `deleted` (phase4-rules, "Deleting a pass-through"; lane 4.V5): instead of
              1-4, NAME is a pass-through of tag phase3's call map, the call map has no line for it now, the modular
              build does not define it, its tests are in the manifest, and (history) the entry came in the commit that
              took the call-map line out (deleted_check)

The branch review block (a C comment in the driver; in a script file the same lines behind its comment character):

    /* branch-review: NAME [CODE1|CODE2] (STEP)
     *   if#1    <condition as in the source>: taken CASE..., not taken CASE...
     *   loop#1  exit at the bound: CASE; early exit: CASE
     *   case#1  <label>: CASE
     *   cond#1  ...: CASE / unreached: <reason>
     *   mutate-branches: K of N killed (CONFIG=reference); survivors: +0x2a jne (equivalent: ...)
     *   cases added: <case ids> (commit message names them)        -- optional
     */

The block ends at the end of its comment (`*/`) or at the next `branch-review:` line; in a script (an integration test's
`#` comments) at the first line that is not a comment.  A `mutate-branches:` line that appears more than once (a later
lane's run) counts by its last one.  Exit status 0 if every
entry passes; --strict also fails an entry whose mutation run is not on record (default: reported; a function without a
conditional jump is on record as `0 of 0` once make mutate-branches ran for it).  An entry whose tests have no current
pass on its configuration in this worktree (the entries of other lanes after a merge) is listed with the exact command
(`make test CONFIG=reference|phase3 T="..."`); --run-missing (`make phase4-check RUN=1`, and `make gates` in its
phase4-check row) runs those commands first and checks again.

review_status() (imported by tools/refactor/phase4work.py): {(PROG, original name): 'ok' | 'incomplete: ...'} for
every function a block names.
"""
import sys, os, re, json, csv, subprocess, collections
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
LISTS = os.path.join(ROOT, 'link', 'modular', 'phase4')
KINDS = ('if', 'case', 'loop', 'cond')

def git(*a):
    r = subprocess.run(['git'] + list(a), cwd=ROOT, capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else None

# ------------------------------------------------------------------ the function's text at tag phase3
_p3 = {}
def p3_tools():
    if 'm' not in _p3:
        import importlib.util, phase3ref
        if not os.path.isdir(phase3ref.SRC): raise SystemExit('the phase 3 export is missing: run make phase3ref')
        def load(name, path):
            sp = importlib.util.spec_from_file_location(name, path); m = importlib.util.module_from_spec(sp); sp.loader.exec_module(m); return m
        _p3['m'] = (load('p3_fragments', os.path.join(phase3ref.SRC, 'tools', 'fragments.py')), load('p3_citems', os.path.join(phase3ref.SRC, 'tools', 'refactor', 'citems.py')))
    return _p3['m']

def functions_in(text, citems):
    """{name: text} of the function definitions in a translation unit's text"""
    return {it.names[0]: it.text for it in citems.items(text) if it.kind == 'func' and it.names}

_defs = {}
def p3_function(P, names_):
    """(file, text) of the first of names_ defined in tag phase3's modular text of program P, or (None, None)"""
    fr, ci = p3_tools()
    if P not in _defs:
        idx = {}
        for f in fr.source_files():
            if not f.endswith('.c') or P not in fr.file_progs(f): continue
            for n, t in functions_in(fr.modular_text(P, f), ci).items(): idx.setdefault(n, (f, t))
        _defs[P] = idx
    for n in names_:
        if n in _defs[P]: return _defs[P][n]
    return None, None

def _ws(s, i):
    while i < len(s) and s[i].isspace(): i += 1
    return i

def _group(s, i):
    """the index behind the bracket group that opens at s[i] ( `(`, `[` or `{` )"""
    if i >= len(s) or s[i] not in '([{': raise ValueError('no group at %d' % i)
    d = 0
    while i < len(s):
        if s[i] in '([{': d += 1
        elif s[i] in ')]}':
            d -= 1
            if d == 0: return i + 1
        i += 1
    raise ValueError('unclosed group')

def _statement_end(s, i):
    """the index behind the C statement that starts at s[i] (masked text): a compound statement, do ... while (...);,
    if (...) S [else S], for / while / switch (...) S, a labelled statement, or an expression / declaration up to its
    `;` (brackets balanced)"""
    i = _ws(s, i)
    if i >= len(s): raise ValueError('end of text')
    if s[i] == '{': return _group(s, i)
    m = re.match(r'(do|if|for|while|switch)\b', s[i:])
    if m:
        kw = m.group(1); j = _ws(s, i + len(kw))
        if kw == 'do':
            j = _ws(s, _statement_end(s, j))
            if not re.match(r'while\b', s[j:]): raise ValueError('do without while')
            j = _ws(s, _group(s, _ws(s, j + 5)))
            return j + 1 if j < len(s) and s[j] == ';' else j
        j = _statement_end(s, _group(s, j))
        if kw == 'if':
            k = _ws(s, j)
            if re.match(r'else\b', s[k:]): j = _statement_end(s, k + 4)
        return j
    m = re.match(r'(?:case\b[^:;{}]*|default|[A-Za-z_]\w*)\s*:(?!:)', s[i:])
    if m: return _statement_end(s, i + m.end())
    while i < len(s) and s[i] != ';':
        if s[i] in '([{': i = _group(s, i)
        elif s[i] in ')]}': raise ValueError('unbalanced')
        else: i += 1
    return i + 1

def do_while_terminators(body):
    """how many `while (...)` of the masked text end a `do` statement (those are not loops of their own): the while
    behind each do's body statement, braced or not (lane 4.X4: `do x; while (c);` without braces counted as two loops
    before - only a `} while (` was recognised)"""
    n = 0
    for m in re.finditer(r'\bdo\b', body):
        try:
            j = _ws(body, _statement_end(body, m.end()))
            if re.match(r'while\b', body[j:]): n += 1
        except ValueError:                               # not parsable here: the old rule for this do (a `}` ahead of the while)
            n += bool(re.match(r'[^;]*?\}\s*while\s*\(', body[m.end():], re.S))
    return n

def branch_counts(text, citems):
    """{'if': n, 'case': n, 'loop': n, 'cond': n} of a function's text (comments and literals masked); a loop is a `for`,
    a `while` that does not end a do statement, or a `do`"""
    m = citems.mask(text); body = m[m.find('{'):] if '{' in m else m
    body = re.sub(r'^\s*#.*$', '', body, flags=re.M)
    return {'if': len(re.findall(r'\bif\s*\(', body)), 'case': len(re.findall(r'\bcase\b', body)) + len(re.findall(r'\bdefault\s*:', body)),
            'loop': len(re.findall(r'\b(?:for|while)\s*\(', body)) - do_while_terminators(body) + len(re.findall(r'\bdo\b', body)),
            'cond': body.count('?')}

# ------------------------------------------------------------------ review blocks
def blocks_full(text):
    """[(name, prog or None, step or None, header line, [lines])] of the branch review blocks of a test file's text
    (step: the `(STEP)` of the header line, `branch-review: NAME CODE2 (4.V3)`).  A C block ends at its `*/` or at the
    next `branch-review:` line; a block in a script (its header line a `#` comment) at the first line that is not a
    `#` comment"""
    out = []; cur = None; script = False
    for l in text.splitlines():
        m = re.search(r'branch-review:\s*([A-Za-z_]\w*)(?:\s+(CODE[12]))?(?:\s*\(([45]\.[A-Za-z0-9]+)\))?', l)
        if m:
            cur = (m.group(1), m.group(2), m.group(3), l.strip(), []); out.append(cur); script = l.lstrip().startswith('#'); continue
        if cur is not None:
            if script and not l.lstrip().startswith('#'): cur = None; continue     # a script's block: its run of `#` lines
            if '*/' in l: cur[4].append(l.split('*/')[0]); cur = None; continue
            cur[4].append(l)
    return out

def blocks(text):
    """[(name, prog or None, [lines])] of the branch review blocks of a test file's text"""
    return [(n, p, ls) for n, p, s, h, ls in blocks_full(text)]

def step_line(lines, step):
    """the first line of a block that starts with `STEP:` (a later lane's part of the block: `*   4.V3: ...`), or None"""
    rx = re.compile(r'^\s*(?:\*|#|;|//)?\s*%s:' % re.escape(step))
    return next((l.strip() for l in lines if rx.match(l)), None)

def case_ids(t, prog):
    import testrun
    p = testrun.expected_path(t, prog)
    if not os.path.exists(p): return set()
    return {l.split()[0].split('=')[0] for l in testrun.body(open(p).read()) if l.split() and l not in ('PASSED', 'FAILED')}   # `case.crc=1234` names the case `case.crc`

PUNCT = '.,;:()[]`\'"'

def names_case(tok, ids):
    """does the token of a review line name a case: the first token of an expected line, both taken without the
    punctuation around them (a case id `left,` - its line `left, 3 ...` - is named `left,` or `left`)"""
    tok = tok.strip(PUNCT)
    if not tok: return False
    idn = {i.strip(PUNCT) for i in ids} | set(ids)
    if tok.endswith('*') and len(tok) > 1: return any(i.startswith(tok[:-1]) for i in idn)
    return tok in idn

ITEM = re.compile(r'(?:(?:if|case|loop|cond)#\d|none:|mutate-branches:|source:|unreached:|cases added:|device:)')

def review_lines(lines):
    """the block's lines with each wrapped continuation joined to the line it continues: a line whose text starts
    further right than the block's items (the column of its first `if#` / `none:` / `mutate-branches:` / `source:` ...
    line) belongs to the line above, whatever it starts with (`*           loop#1 left the map ...` inside a survivor's
    reason is no loop line)"""
    pre = lambda l: re.match(r'^\s*(\*|#|;|//)?\s*', l).end()
    cols = [pre(l) for l in lines if ITEM.match(l[pre(l):])]
    base = min(cols) if cols else None; out = []
    for l in lines:
        k = pre(l); txt = l[k:].rstrip()
        if not txt: continue
        if out and base is not None and k > base: out[-1] = out[-1] + ' ' + txt
        else: out.append(txt)
    return out

def check_block(lines, counts, ids, mut):
    """[problems] of one block against the branch counts, the test's case ids and the mutation record (or None)"""
    errs = []; have = collections.Counter(); text = '\n'.join(lines)
    for s in review_lines(lines):
        m = re.match(r'(if|case|loop|cond)#(\d+)\b(.*)$', s)
        if not m: continue
        have[m.group(1)] += 1
        rest = m.group(3)
        if 'unreached:' in rest:
            if not re.search(r'unreached:\s*\S', rest): errs.append('%s#%s: unreached without a reason' % (m.group(1), m.group(2)))
        elif not any(names_case(x, ids) for x in rest.split()):
            errs.append('%s#%s names no case of the test (first tokens of the expected file)' % (m.group(1), m.group(2)))
    for k in KINDS:
        if have[k] < counts.get(k, 0): errs.append('%d %s line(s) for %d in the function' % (have[k], k, counts[k]))
    if not sum(counts.values()) and not re.search(r'^\s*(\*|#|;|//)?\s*none:', text, re.M): errs.append('no branch: a `none:` line is expected')
    mm = ([None] + list(re.finditer(r'mutate-branches:\s*(\d+)\s+of\s+(\d+)\s+killed', text)))[-1]   # the last one: a later lane's run
    if not mm: errs.append('no `mutate-branches: K of N killed` line')
    elif mut:
        if (int(mm.group(1)), int(mm.group(2))) != (mut['killed'], mut['total']):
            errs.append('mutate-branches: the block says %s of %s, the run on record %d of %d' % (mm.group(1), mm.group(2), mut['killed'], mut['total']))
        for off, ins, st in mut['sites']:
            if not st.startswith('killed') and off not in text: errs.append('surviving branch mutant %s (%s) is not named in the block' % (off, ins))
    return errs

# ------------------------------------------------------------------ the check
def own_files(t):
    if t.program: return [t.opt['script']] if t.opt.get('script') not in (None, True) else []
    return [t.source] + [x for x in t.link if not x.startswith('src/') and x.endswith(('.c', '.h'))]

def entries(only=()):
    import lediff
    if not os.path.isdir(LISTS): return []
    return [e for e in lediff.allow_entries(LISTS, where=True) if not only or e[2] in only]

def first_commit_with(path, text):
    """the oldest commit (in HEAD's history) whose version of path contains text, or None"""
    out = git('log', '--format=%H', '--reverse', '-S', text, '--', path)
    if not out: return None
    for c in out.split():
        t = git('show', '%s:%s' % (c, path))
        if t is not None and text in t: return c
    return None

_ec = {}
def entry_commit(where):
    """the first commit that has the list line at `where` (`link/modular/phase4/<lane>.txt:<line>`), or None (not committed);
    a line whose NAME a rename changed (link/modular/renames.txt) is followed back to the line with the old name"""
    if where not in _ec:
        lf = where.rsplit(':', 1)[0]; line = open(os.path.join(ROOT, lf)).read().splitlines()[int(where.rsplit(':', 1)[1]) - 1].split('#')[0].strip()
        w = line.split(); pfx, colon, n = w[0].rpartition(':') if w else ('', '', '')
        variants = [line] + [line.replace(w[0], pfx + colon + o, 1) for P in ([pfx] if pfx else ['CODE1', 'CODE2']) for o in aliases(P, n)]
        _ec[where] = first_commit_any(lf, variants)
    return _ec[where]

def first_commit_any(path, texts):
    """the oldest of the first commits that have one of texts in path (first_commit_with), or None"""
    cs = [c for c in dict.fromkeys(first_commit_with(path, t) for t in texts) if c]
    return next((c for c in cs if all(c == d or is_ancestor(c, d) for d in cs)), cs[0] if cs else None)

# ------------------------------------------------------------------ renames (lane 4.R1; link/modular/renames.txt)
_al = {}
def aliases(P, n):
    """the earlier names of n in program P by link/modular/renames.txt (a rename changes no code: the entry, its
    review block and the function's text are followed across it), oldest last"""
    if P not in _al:
        import names
        back = collections.defaultdict(list)
        for o, nw in names.rename_map(P).items(): back[nw].append(o)
        _al[P] = back
    out, todo = [], list(_al[P].get(n, []))
    while todo:
        o = todo.pop(0)
        if o not in out and o != n: out.append(o); todo += _al[P].get(o, [])
    return out

def renamed(text, P):
    """text with the old names of the renames of program P replaced by the new ones (texts compared across a rename)"""
    import names
    m = names.rename_map(P)
    return re.sub(r'[A-Za-z_][A-Za-z0-9_]*', lambda x: m.get(x.group(0), x.group(0)), text) if m else text

def same_text(a, b, P, ci):
    """the two function texts are the same up to comments, literals, layout and the renames of program P"""
    return renamed(ci.mask(a), P).split() == renamed(ci.mask(b), P).split()

def rename_check():
    """[(place, problem)] of the lines of link/modular/renames.txt: OLD was a name of the program at tag phase3 (its
    names database, or a function of its modular text), NEW is one now (names database, or a definition), and no
    source of the working tree (src/, include/) has OLD as a code token any more - so a line can only follow a name
    that is gone, never make two live functions the same"""
    import names
    out = []
    if not os.path.exists(names.RENAMES): return out
    lines = []
    for k, l in enumerate(open(names.RENAMES).read().splitlines(), 1):
        if l.split('#')[0].split(): lines.append((k, l))
    rows3 = {P: {r['new'] for r in csv.DictReader((git('show', 'phase3:names/%s.csv' % P) or '').splitlines())} for P in ('CODE1', 'CODE2')}
    rows = {P: {r['new'] for r in names.load(P)} for P in ('CODE1', 'CODE2')}
    for (k, l), (pfx, o, n, s) in zip(lines, names.renames()):
        where = '%s:%d' % (os.path.relpath(names.RENAMES, ROOT), k)
        for P in ([pfx] if pfx else ['CODE1', 'CODE2']):
            if o not in rows3[P] and p3_function(P, [o])[1] is None: out.append((where, '%s: %s is no name of the phase 3 build' % (P, o)))
            if n not in rows[P] and current_file(P, [n]) is None: out.append((where, '%s: %s is no name of the working tree' % (P, n)))
        for f in (git('grep', '-lw', o, '--', 'src', 'include') or '').split():
            if o in names.tokens(names.read(os.path.join(ROOT, f)), names.lang_of(f)) or ('_' + o) in names.tokens(names.read(os.path.join(ROOT, f)), names.lang_of(f)):
                out.append((where, '%s still holds %s as a code token' % (f, o)))
    return out

def code_key_check(tests, mutdb):
    """[problems]: the self-check of the mutation records' code key (lane 4.X1; mutrec.stale, testrun.code_key), run with
    every check on the first record of a modular configuration whose function has a conditional jump and is built:
    the record must be accepted with the key of today's object; a record with the key of a mutant of that object (one
    jump inverted in a copy: other code, the same test files) must be refused, as must one without a key; the key
    must not depend on where the object's other functions lie (the copy's key before the mutation is the object's)"""
    import testrun, mutrec, shutil
    for tn, v in sorted(mutdb.items()):
        t = tests.get(tn)
        for P, fs in sorted(v.items() if t else ()):
            prog = 'CODE.' + P[-1]
            for key, r in sorted(fs.items()):
                if not str(r.get('config', '')).startswith('modular') or not r.get('total') or not r.get('object'): continue
                k2 = key if ':' in key else '%s:%s' % (os.path.splitext(r['object'])[0], key)
                good, why = testrun.record_code_key(t, prog, k2, r['config'])
                if not good: continue
                save = testrun.CONFIG, testrun.IMPL
                try:
                    w = r['config'].split(); testrun.CONFIG = w[0]; testrun.IMPL = 'c' if len(w) > 1 else None
                    objpath, n, _ = testrun.mutation_object(t, prog, k2); sm = testrun.state_map(prog) if w[0] == 'modular' else None
                finally: testrun.CONFIG, testrun.IMPL = save
                d = os.path.join(ROOT, 'build', 'test', 'codekey'); os.makedirs(d, exist_ok=True)
                cp = os.path.join(d, os.path.basename(objpath)); shutil.copyfile(objpath, cp)
                errs = []
                if testrun.code_key(cp, n, prog, sm) != good: errs.append('a copy of %s gives another key for %s' % (os.path.basename(objpath), key))
                if not testrun.branch_mutate_obj(cp, n, 0): errs.append('%s: no jump to invert in %s' % (key, os.path.basename(objpath)))
                bad = testrun.code_key(cp, n, prog, sm)
                if bad == good: errs.append('a mutant of %s (one jump inverted) has the key of the original' % key)
                if mutrec.stale(dict(r, code=good), t, prog, key): errs.append('a record of today\'s code of %s is called stale' % key)
                if not mutrec.stale(dict(r, code=bad), t, prog, key): errs.append('NEGATIVE CASE PASSED: a record with the key of a mutant of %s is accepted' % key)
                nk = dict(r); nk.pop('code', None)
                if not mutrec.stale(nk, t, prog, key): errs.append('NEGATIVE CASE PASSED: a record of %s without a code key is accepted' % key)
                return errs
    return []          # no record of a built modular function: nothing to check with

# ------------------------------------------------------------------ the code a listed function has today (lane 4.X5)
SNAPSHOT = os.path.join(ROOT, 'link', 'modular', 'codekeys.txt')

def snapshot_lines(text):
    """[(PROG, original name, key)] of the text of link/modular/codekeys.txt: `PROG ORIGINAL KEY  # new name, test`"""
    out = []
    for l in text.splitlines():
        w = l.split('#')[0].split()
        if len(w) == 3 and w[0] in ('CODE1', 'CODE2') and re.fullmatch(r'[0-9a-f]{40}', w[2]): out.append((w[0], w[1], w[2]))
        elif w: out.append((None, l.strip(), None))             # not a line of the format: closed_check refuses it
    return out

def snapshot():
    """{(PROG, original name): key} of link/modular/codekeys.txt, the snapshot of lane 4.X5: the code key (testrun.code_key)
    that the modular build had on the day the check was introduced for each listed function whose mutation record is of
    CONFIG=reference - a record that says nothing about the function's code after its lane's change"""
    if not os.path.exists(SNAPSHOT): return {}
    return {(P, n): k for P, n, k in snapshot_lines(open(SNAPSHOT).read()) if P}

def closed_check(lines, first):
    """[problems]: the snapshot is closed - every line of it now (lines) is a line of the commit that introduced the file
    (first, its lines then; None while the file is not committed: nothing to compare with).  A line can only go
    (the function got a mutation run on its modular code), never come or change: a changed function cannot be given
    a new key by editing the file"""
    errs = ['not a snapshot line: %s' % n for P, n, k in lines if P is None]
    if first is not None:
        was = set(first)
        errs += ['%s %s: a line the snapshot did not have when it was introduced (the list is closed: a changed function needs a mutation run on '
                 'the modular build, make mutate-branches CONFIG=modular, not a new key)' % (P, n) for P, n, k in lines if P and (P, n, k) not in was]
    seen = collections.Counter((P, n) for P, n, k in lines if P)
    errs += ['%s %s: %d lines' % (P, n, c) for (P, n), c in sorted(seen.items()) if c > 1]
    return errs

def snapshot_first():
    """the lines of link/modular/codekeys.txt in the commit that added it, or None (not committed)"""
    rel = os.path.relpath(SNAPSHOT, ROOT)
    c = (git('log', '--diff-filter=A', '--format=%H', '--', rel) or '').split()
    if not c: return None
    t = git('show', '%s:%s' % (c[-1], rel))
    return snapshot_lines(t) if t is not None else None

def modular_key(t, prog, mut, name):
    """(key or None, why not): testrun.code_key of the function of mutation record mut in today's modular build (the
    product: CONFIG=modular without IMPL) - whatever configuration the record is of.  A record keyed OBJ:NAME names
    the object of its own configuration; the modular build is asked for NAME"""
    import testrun
    key = mut.get('function') or name
    if ':' in key:
        fn = key.rpartition(':')[2]
        if not re.fullmatch(r'[A-Za-z_]\w*', fn): return None, 'the record is of a code range (%s)' % key
        key = fn
    return testrun.record_code_key(t, prog, key, 'modular')

def code_current(config, today, snap):
    """None, or why the code of a listed function is not covered by its accepted mutation record (lane 4.X5; pure, so
    that the self-check can feed it).  config: the record's configuration; today: the function's code key in the
    modular build; snap: its key in the snapshot or None.
    - a record of a modular configuration that the check accepted is of today's code (mutrec.stale compared its key);
    - a record of CONFIG=reference (or phase3) is of the code before the first change and says nothing about the code
      the build has now: the function must have the key the snapshot holds for it.  No line, or another key: the
      function was changed and no mutation run saw the changed code"""
    if str(config or '').startswith('modular'): return None
    if today is None: return 'its code in the modular build cannot be keyed'
    if snap is None: return ('its only mutation run is of CONFIG=%s (the code before the change) and link/modular/codekeys.txt has no line for it: '
                             'run make mutate-branches on the changed code (CONFIG=modular)' % config)
    if snap != today: return ('its code is not the code of its line in link/modular/codekeys.txt and its only mutation run is of CONFIG=%s: the function '
                              'changed since and no run saw the changed code; run make mutate-branches CONFIG=modular' % config)
    return None

def snapshot_check(tests, mutdb, snap, n2o):
    """[problems]: the self-check of the rule above, run with every check.  The closed list: a line added to the lines of
    the introducing commit, a line with another key and a malformed line must each be refused.  The decision: with the
    first snapshot line whose function has a record of CONFIG=reference and is built - its key today must be accepted;
    the key of a one-jump mutant of today's object (another code, testrun.branch_mutate_obj on a copy), a missing
    line and an unkeyed function must each be refused; a modular record is accepted without a line"""
    import testrun, shutil
    errs = []
    L = [('CODE2', 'FUN_a', 'a' * 40), ('CODE1', 'FUN_b', 'b' * 40)]
    if closed_check(L, L): errs.append('the unchanged list is refused')
    if closed_check(L[:1], L): errs.append('a list that lost a line is refused')
    if not closed_check(L + [('CODE2', 'FUN_c', 'c' * 40)], L): errs.append('NEGATIVE CASE PASSED: a line added to the closed list is accepted')
    if not closed_check([('CODE2', 'FUN_a', 'd' * 40), L[1]], L): errs.append('NEGATIVE CASE PASSED: a line with a new key is accepted')
    if not closed_check(snapshot_lines('CODE2 FUN_a 1234\n'), None): errs.append('NEGATIVE CASE PASSED: a malformed line is accepted')
    if code_current('modular', 'x', None) or code_current('modular IMPL=c', None, None): errs.append('a record of a modular configuration needs a line')
    if not code_current('reference', 'x', None): errs.append('NEGATIVE CASE PASSED: a reference record without a snapshot line is accepted')
    if not code_current('reference', None, 'x'): errs.append('NEGATIVE CASE PASSED: a function that cannot be keyed is accepted')
    if not code_current('phase3', 'x', 'y'): errs.append('NEGATIVE CASE PASSED: a phase3 record with another key is accepted')
    for tn, v in sorted(mutdb.items()):
        t = tests.get(tn)
        for P, fs in sorted(v.items() if t else ()):
            prog = 'CODE.' + P[-1]
            for key, r in sorted(fs.items()):
                if r.get('config') != 'reference' or ':' in key or not r.get('total') or (P, n2o[P].get(key, key)) not in snap: continue
                good, why = modular_key(t, prog, r, key)
                if not good: continue
                save = testrun.CONFIG, testrun.IMPL
                try:
                    testrun.CONFIG = 'modular'; testrun.IMPL = None
                    objpath, n, _ = testrun.mutation_object(t, prog, key)
                finally: testrun.CONFIG, testrun.IMPL = save
                d = os.path.join(ROOT, 'build', 'test', 'codekey'); os.makedirs(d, exist_ok=True)
                cp = os.path.join(d, 'S' + os.path.basename(objpath)); shutil.copyfile(objpath, cp)
                if not testrun.branch_mutate_obj(cp, n, 0): continue
                bad = testrun.code_key(cp, n, prog, testrun.state_map(prog))
                if bad == good: errs.append('a mutant of %s has the key of the original' % key)
                if code_current('reference', good, good): errs.append('today\'s code of %s with its own key is refused' % key)
                if not code_current('reference', bad, good): errs.append('NEGATIVE CASE PASSED: a mutant of %s (one jump inverted) is accepted with the snapshot key of the original' % key)
                return errs
    return errs       # no snapshot line with a reference record that is built: only the fixed cases ran

def snapshot_write():
    """`phase4check.py --snapshot`: link/modular/codekeys.txt from today's build - one line per listed function whose
    accepted mutation record is not of a modular configuration.  Only when the file does not exist (the introduction,
    lane 4.X5): afterwards the list is closed and lines can only be removed by hand, when the function has a modular run"""
    import testrun, names, mutrec
    if os.path.exists(SNAPSHOT): raise SystemExit('%s exists: the snapshot is closed (a changed function needs make mutate-branches CONFIG=modular)' % os.path.relpath(SNAPSHOT, ROOT))
    tests = {t.name: t for t in testrun.manifest()}; mutdb = mutrec.load(); out = []; bad = 0
    rows = {P: names.load(P) for P in ('CODE1', 'CODE2')}; n2o = {P: {r['new']: r['original'] for r in rows[P]} for P in rows}; o2n = {P: {r['original']: r['new'] for r in rows[P]} for P in rows}
    for where, pfx, name, step, tl in entries():
        if list_note(where).startswith('deleted'): continue
        for P in ([pfx] if pfx else ['CODE1', 'CODE2']):
            orig = n2o[P].get(name, name); new = o2n[P].get(orig, name); prog = 'CODE.' + P[-1]
            nm_ = tuple(dict.fromkeys((name, new, orig) + tuple(aliases(P, name)) + tuple(aliases(P, new))))
            for x in tl:
                t = tests.get(x)
                mut = next((mutdb.get(x, {}).get(P, {}).get(n) for n in nm_ if mutdb.get(x, {}).get(P, {}).get(n)), None) if t and prog in t.progs else None
                if not mut: continue
                if str(mut.get('config') or '').startswith('modular'): break
                k, why = modular_key(t, prog, mut, name)
                if not k: print('snapshot: %s %s (%s): %s' % (P, name, x, why)); bad += 1
                else: out.append('%s %-14s %s  # %s, %s (%s)' % (P, orig, k, new, x, step))
                break
    out = sorted(dict.fromkeys(out))
    with open(SNAPSHOT, 'w') as f:
        f.write('# Code keys (testrun.code_key) of the modular build of 2026-12-01 for the phase-4-listed functions whose mutation record is of\n'
                '# CONFIG=reference: the code their lanes left, which no mutation run saw (lane 4.X5; docs/refactor/phase4-rules.md section 2,\n'
                '# "The code a listed function has today").  make phase4-check fails (STRICT=1) a function whose key in the build differs\n'
                '# from its line here unless it has a mutation run of a modular configuration on today\'s code.  The list is CLOSED: a line\n'
                '# may be removed (when the function has such a run), never added or changed - the check compares with the commit that\n'
                '# added this file.   PROG ORIGINAL KEY  # new name, test (STEP)\n' + '\n'.join(out) + '\n')
    print('snapshot: %d line(s) written to %s; %d function(s) not keyed' % (len(out), os.path.relpath(SNAPSHOT, ROOT), bad))
    return 1 if bad else 0

def is_ancestor(a, b): return subprocess.run(['git', 'merge-base', '--is-ancestor', a, b], cwd=ROOT).returncode == 0

def commit_time(c): return int(git('show', '-s', '--format=%ct', c).strip())

def first_commit_block(path, names_, P, pred):
    """the oldest commit (in HEAD's history) whose version of path has a review block for one of names_ (program P)
    for which pred(step, lines) holds, or None"""
    for c in (git('log', '--format=%H', '--reverse', '--', path) or '').split():
        t = git('show', '%s:%s' % (c, path))
        if t is not None and any(bn in names_ and bp in (None, P) and pred(bs, bl) for bn, bp, bs, bh, bl in blocks_full(t)): return c
    return None

_cur = {}
def current_file(P, names_):
    """the working tree's file that defines the first of names_ for program P (tools/fragments.py: a function moved in
    phase 4 is found where it is now), or None"""
    if P not in _cur:
        import fragments, citems
        idx = {}
        for f in fragments.source_files():
            if f.endswith('.c') and P in fragments.file_progs(f):
                for n in functions_in(fragments.modular_text(P, f), citems): idx.setdefault(n, f)
        _cur[P] = idx
    return next((_cur[P][n] for n in names_ if n in _cur[P]), None)

def text_at(commit, path, names_):
    """the text of the first of names_ defined in path at commit (a commit or `HASH^`), or None when the file or the
    function is not there"""
    t = git('show', '%s:%s' % (commit, path))
    if t is None: return None
    fs = functions_in(t, p3_tools()[1])
    return next((fs[n] for n in names_ if n in fs), None)

# ------------------------------------------------------------------ the transition list of rule 2a
TRANSITION = os.path.join(ROOT, 'link', 'modular', 'transition-2a.txt')
RULE_2A = '681d2c6'          # the commit that introduced rule 2a (later_lane_check); the transition list is closed at it

def transition_lines():
    """[(line number, PROG, name, STEP)] of link/modular/transition-2a.txt (`PROG name STEP`, `#` comments), and
    [(line number, problem)] of the lines not in that form"""
    out, bad = [], []
    if not os.path.exists(TRANSITION): return out, bad
    for k, l in enumerate(open(TRANSITION).read().splitlines(), 1):
        w = l.split('#')[0].split()
        if not w: continue
        if len(w) != 3 or w[0] not in ('CODE1', 'CODE2') or not re.fullmatch(r'4\.[A-Za-z0-9]+', w[2]): bad.append((k, 'not `PROG name STEP`: %s' % l.strip()))
        else: out.append((k, w[0], w[1], w[2]))
    return out, bad

def transition_refusal(where, earlier_found):
    """None if an entry (list place `where`) may be on the transition list, else the reason it may not: the list holds
    only entries of a function of two lanes whose later change was committed before rule 2a existed (commit RULE_2A:
    not a descendant of it, and not after it in time)"""
    if not earlier_found: return 'not a function changed by a second lane (rule 2a does not apply to it)'
    ce = entry_commit(where)
    if not ce: return 'the entry is not committed: a change made now follows rule 2a'
    if is_ancestor(RULE_2A, ce) or commit_time(ce) > commit_time(RULE_2A):
        return 'the change (commit %s) is not older than rule 2a (commit %s): the list is closed, the change follows rule 2a' % (ce[:10], RULE_2A)
    return None

def later_lane_check(P, name, names_, step, where, tl, tests, prog, earlier, mutdb, strict, transition=False):
    """(errors, notes) for an entry of a function that an earlier lane's list names as well (phase4-rules section 2,
    "A function changed by a second lane").  earlier: (list place, STEP, commit) of the latest earlier entry, whose
    commit is an ancestor of this entry's.  The review of the code as the earlier lane left it: a block of this test
    whose header carries this STEP (`branch-review: NAME CODE2 (4.V3)`) or a line `STEP: ...` inside the existing
    block, first committed after the earlier entry's commit and before this entry's; the function's text at that
    commit is its text just before this entry's commit; the block's lines cover the branches of that text; the mutation
    run on record (if any) was made after the earlier entry's commit and on a modular configuration (the reference
    mutates the original code, not the earlier lane's).
    transition: the entry is on link/modular/transition-2a.txt (made before rule 2a existed, reviewed after the fact).
    Waived is only the order "the review part committed before the change": the part must then be committed after the
    change, the function's text at that commit be its text as the change left it, the block's lines cover the
    branches of the text before and after the change, and a mutation record of a modular configuration made after the
    change's commit must exist (also without --strict)"""
    import testrun
    errs, notes = [], []; w1, s1, c1 = earlier; ce = entry_commit(where)
    found = None
    for x in tl:
        t = tests.get(x)
        if not t or prog not in t.progs: continue
        for f in own_files(t):
            p = os.path.join(testrun.TESTS, f)
            if not os.path.exists(p): continue
            for bn, bp, bs, bh, bl in blocks_full(open(p, errors='replace').read()):
                if bn in names_ and bp in (None, P) and (bs == step or step_line(bl, step)): found = (t, f, bs == step, bl); break
            if found: break
        if found: break
    if not found:
        return ['on the list of %s before (%s): the review needs a line `%s: ...` in the block of %s, or a block `branch-review: %s %s (%s)`, '
                'committed before this change (phase4-rules section 2a)' % (s1, w1, step, name, name, P, step)], notes
    t, f, own, bl = found
    pred = lambda bs, lines: bs == step or bool(step_line(lines, step))
    c = first_commit_block('tests/' + f, names_, P, pred)
    if not c: return ['the %s part of the review of %s (tests/%s) is not committed (commit the test first)' % (step, name, f)], notes
    if c == c1 or not is_ancestor(c1, c):
        errs.append('the %s review of %s (commit %s) is not after the change of the earlier lane %s (commit %s): review the code that lane left' % (step, name, c[:10], s1, c1[:10]))
    if transition:
        if not ce or ce == c or not is_ancestor(ce, c):
            errs.append('%s is on the transition list (%s): its %s review (commit %s) must be committed after the change (commit %s)' % (
                name, os.path.relpath(TRANSITION, ROOT), step, c[:10], ce[:10] if ce else '-'))
    elif ce and (ce == c or not is_ancestor(c, ce)):
        errs.append('the %s review of %s (commit %s) is not committed before the entry (commit %s): the test first' % (step, name, c[:10], ce[:10]))
    mut = next((mutdb.get(t.name, {}).get(P, {}).get(n) for n in names_ if mutdb.get(t.name, {}).get(P, {}).get(n)), None)
    if mut and mut.get('files') not in testrun.files_keys(t, reviews=None): mut = None
    if mut:
        import mutrec
        why = mutrec.stale(mut, t, prog, mut.get('function') or name)
        if why: notes.append(why); mut = None
    cf = current_file(P, names_)
    if cf:
        tc = text_at(c, cf, names_); tb = text_at((ce + '^') if ce else 'HEAD', cf, names_)
        ta = text_at(ce, cf, names_) if transition and ce else None      # the text as the change left it
        ci = p3_tools()[1]
        if tc is None or tb is None or (transition and ta is None): notes.append('%s: %s not found at the %s review commit or before the change: text not compared' % (cf, name, step))
        else:
            if transition:
                if not same_text(tc, ta, P, ci):
                    errs.append('%s changed between the change %s and the after-the-fact %s review commit %s: the review must see the code the change made' % (name, ce[:10], step, c[:10]))
                cb, ca = branch_counts(tb, ci), branch_counts(ta, ci)
                counts = {k: max(cb[k], ca[k]) for k in KINDS}
            else:
                if not same_text(tc, tb, P, ci):
                    errs.append('%s changed between the %s review commit %s and the change %s: the review must see the code the change starts from' % (name, step, c[:10], ce[:10] if ce else 'in the working tree'))
                counts = branch_counts(tc, ci)
            for e in check_block(bl, counts, case_ids(t, prog), mut if own else None):
                if re.match(r'\d+ \w+ line\(s\) for|no branch:', e) or own: errs.append('%s review: %s (the text at %s)' % (step, e, c[:10]))
    else: notes.append('%s: no current file defines it: the %s review not compared with its text' % (name, step))
    if not mut: (errs if strict or transition else notes).append('no mutation run on record for the %s review (make mutate-branches F=%s T=%s CONFIG=modular)' % (step, name, t.name))
    else:
        import mutrec
        if transition and ce and not mutrec.made_after(mut, ce, commit_time):
            errs.append('the mutation run on record for %s is older than the change of %s (commit %s): a transition entry needs a run on the changed code (CONFIG=modular)' % (name, step, ce[:10]))
        if not str(mut.get('config', '')).startswith('modular'):
            errs.append('the mutation run on record for %s is CONFIG=%s: after %s it must mutate the working tree\'s code (CONFIG=modular)' % (name, mut.get('config'), s1))
        if not mutrec.made_after(mut, c1, commit_time):
            errs.append('the mutation run on record for %s (%s) is older than the change of %s (commit %s): rerun make mutate-branches CONFIG=modular' % (
                name, mutrec.when(mut), s1, c1[:10]))
    return errs, notes

def listed_at(commit, P, names_):
    """True if a phase-4 list (link/modular/phase4/*.txt) of `commit` names one of names_ for program P"""
    d = os.path.relpath(LISTS, ROOT).replace(os.sep, '/')
    out = git('ls-tree', '--name-only', commit, d + '/')
    for f in (out or '').split():
        if not f.endswith('.txt'): continue
        for line in (git('show', '%s:%s' % (commit, f)) or '').splitlines():
            w = line.split('#')[0].split()
            if not w: continue
            pfx, _, n = w[0].rpartition(':')
            if n in names_ and pfx in ('', P): return True
    return False

def list_note(where):
    """the note (the text after '#') of the list line at `where`"""
    lf, k = where.rsplit(':', 1)
    line = open(os.path.join(ROOT, lf)).read().splitlines()[int(k) - 1]
    return line.split('#', 1)[1].strip() if '#' in line else ''

def callmap_names(text, P):
    """the pass-through names E of a link/modular/callmap.txt text for program P"""
    out = set()
    for l in (text or '').splitlines():
        w = l.split('#')[0].split()
        if len(w) < 2: continue
        pfx, _, e = w[0].rpartition(':')
        if pfx in ('', P): out.add(e)
    return out

def deleted_check(P, name, where, tl, tests, history):
    """(errors, notes) for an entry `# deleted: ...` (phase4-rules, "Deleting a pass-through"; lane 4.V5): NAME is a
    pass-through of tag phase3's call map for program P, the working tree's call map no longer has its line, the
    working tree's modular build (its map) no longer defines it, and its tests are tests of the manifest (the test
    whose cases went with it); with history, the commit of the entry is the one that took the call-map line out"""
    errs, notes = [], []
    if name not in callmap_names(git('show', 'phase3:link/modular/callmap.txt'), P):
        errs.append('%s is not a pass-through of the call map at tag phase3 (only those are deleted with this note)' % name)
    cur = open(os.path.join(ROOT, 'link', 'modular', 'callmap.txt')).read()
    if name in callmap_names(cur, P): errs.append('the call map (link/modular/callmap.txt) still has the line of %s' % name)
    mp = os.path.join(ROOT, 'build', 'modular', 'CODE' + P[-1], 'link', 'CODE.MAP')
    if not os.path.exists(mp): notes.append('no modular build (make): the map not checked')
    elif re.search(r'^000[12]:[0-9a-f]{8}[*+]?\s+%s\s*$' % re.escape(name), open(mp, errors='replace').read(), re.M):
        errs.append('%s is still defined in the modular build (%s)' % (name, os.path.relpath(mp, ROOT)))
    for x in tl:
        if x not in tests: errs.append('test %s is not in tests/manifest.txt' % x)
    if history:
        ce = entry_commit(where)
        if ce:
            if name in callmap_names(git('show', '%s:link/modular/callmap.txt' % ce), P) or name not in callmap_names(git('show', '%s^:link/modular/callmap.txt' % ce), P):
                errs.append('the entry (commit %s) is not in the commit that deleted the call-map line of %s' % (ce[:10], name))
    notes.append('deleted with its call-map line (no caller left); its cases of %s went with it' % ','.join(tl))
    return errs, notes

def run(only=(), history=True, strict=False, verbose=False, run_missing=False):
    import testrun, coverage, names, reference, phase3ref
    tests = {t.name: t for t in testrun.manifest()}
    res = {c: json.load(open(testrun.results_path(c))) if os.path.exists(testrun.results_path(c)) else {} for c in ('reference', 'phase3')}
    import mutrec; mutdb = mutrec.load()          # the committed mutation records, tests/mutation/ (lane 4.V5)
    snap = snapshot()                             # lane 4.X5: the code keys of the functions with a reference record only
    rows = {P: names.load(P) for P in ('CODE1', 'CODE2')}
    n2o = {P: {r['new']: r['original'] for r in rows[P]} for P in rows}; o2n = {P: {r['original']: r['new'] for r in rows[P]} for P in rows}
    fr, ci = p3_tools()
    ok_all = True; report = []; status = {}; missing = {}     # missing: {config: tests without a current pass there}
    # a function on the lists of two lanes: the later entry (its commit a descendant of the earlier's) is checked
    # against the code the earlier lane left (later_lane_check); two entries in no such order cannot both be reviewed
    group = collections.defaultdict(list)
    for where, pfx, name, step, tl in entries():
        for P in ([pfx] if pfx else ['CODE1', 'CODE2']): group[P, n2o[P].get(name, name)].append((where, step))
    earlier = {}; unordered = {}
    for key, es in group.items():
        if len({w.rsplit(':', 1)[0] for w, s in es}) < 2 or not history: continue
        cs = {w: entry_commit(w) for w, s in es}
        for w, s in es:
            pre = []
            for w1, s1 in es:
                if w1.rsplit(':', 1)[0] == w.rsplit(':', 1)[0]: continue
                c1, c2 = cs[w1], cs[w]
                if c1 and (c2 is None or (c1 != c2 and is_ancestor(c1, c2))): pre.append((w1, s1, c1))
                elif c1 and c1 == c2: unordered.setdefault((key, w), []).append('%s (%s) came in the same commit %s: one lane after the other, each review before its change' % (s1, w1, c1[:10]))
                elif c1 is None and c2 is None: unordered.setdefault((key, w), []).append('%s (%s) is not committed either: commit the earlier lane\'s change first' % (s1, w1))
                elif c1 and c2 and not is_ancestor(c2, c1): unordered.setdefault((key, w), []).append(
                    'also changed by %s (%s, commit %s) on a parallel line of history: neither review saw the other lane\'s code' % (s1, w1, c1[:10]))
            if pre: earlier[key, w] = next(p for p in pre if all(q[2] == p[2] or is_ancestor(q[2], p[2]) for q in pre))
    # the transition list of rule 2a (link/modular/transition-2a.txt): entries made before the rule existed, reviewed
    # after the fact; a line the list may not hold is refused (a failing row of its own) and waives nothing
    trans = {}
    if history:
        tlines, tbad = transition_lines(); tw = os.path.relpath(TRANSITION, ROOT)
        for k, msg in tbad: report.append((False, '%s:%d' % (tw, k), '-', 'transition', [msg]))
        for k, TP, tn, ts in tlines:
            to = n2o[TP].get(tn, tn)
            hit = [w for w, pfx, n, s, tl in entries() if s == ts and pfx in ('', None, TP) and n2o[TP].get(n, n) == to]
            why = transition_refusal(hit[0], ((TP, to), hit[0]) in earlier) if hit else 'no entry %s %s %s on a phase-4 list' % (TP, tn, ts)
            if why: report.append((False, '%s:%d' % (tw, k), TP, tn, ['transition list (rule 2a): refused - ' + why]))
            else: trans[(TP, to), hit[0]] = k
    for where, pfx, name, step, tl in entries(only):
        for P in ([pfx] if pfx else ['CODE1', 'CODE2']):
            orig = n2o[P].get(name, name); new = o2n[P].get(orig, name); prog = 'CODE.' + P[-1]
            in_ref = orig in o2n[P]                       # a database name: it exists in the reference
            if list_note(where).startswith('deleted'):    # a pass-through deleted without a caller (lane 4.V5)
                errs, notes = deleted_check(P, name, where, tl, tests, history)
                ok_all = ok_all and not errs; status[P, orig] = 'ok' if not errs else 'incomplete: ' + errs[0]
                report.append((not errs, where, P, name, errs + (['note: ' + n for n in notes] if verbose or errs else [])))
                continue
            al = tuple(a for a in dict.fromkeys(aliases(P, name) + aliases(P, new)) if a not in (name, new, orig))
            nm_ = (name, new, orig) + al              # with the names before a rename (link/modular/renames.txt)
            f3, t3 = p3_function(P, [new, orig, name] + list(al))
            if not in_ref and not t3:
                if pfx: report.append((False, where, P, name, ['not a function of the reference nor of the phase 3 build']))
                continue                                  # a shared line for a name this program does not have
            errs = []; notes = []; good = []; cand = []
            for x in tl:
                t = tests.get(x)
                if not t: errs.append('test %s is not in tests/manifest.txt' % x); continue
                if prog not in t.progs: continue
                if orig not in coverage.targets(t, P, {r['original'] for r in rows[P]} | {name, new}) and name not in coverage.targets(t, P, {name, new}):
                    errs.append('test %s does not declare %s (covers:)' % (x, name)); continue
                cand.append(x)
                for cfg in (('reference',) if in_ref else ('phase3',)):
                    r = res[cfg].get(x, {}).get(prog); exp = testrun.expected_path(t, prog)
                    cur = __import__('hashlib').sha1(open(exp, 'rb').read()).hexdigest() if os.path.exists(exp) else None
                    if r and r['files'] in testrun.files_keys(t) and r['expected'] == cur and r['status'] in ('ok', 'written'): good.append((x, cfg))
            if not good and cand: missing.setdefault('reference' if in_ref else 'phase3', set()).update(cand)
            if not good: errs.append('no test of the entry passed on the %s with its current files (a pass counts for the files it ran with - '
                                     'an edit of a review line too); run: make test CONFIG=%s T="%s"' % ('reference' if in_ref else 'phase 3 build',
                                     'reference' if in_ref else 'phase3', ' '.join(cand or [x for x in tl if x in tests])))
            # the review block
            blk = None
            for x in tl:
                t = tests.get(x)
                if not t or prog not in t.progs: continue
                for f in own_files(t):
                    p = os.path.join(testrun.TESTS, f)
                    if not os.path.exists(p): continue
                    for bn, bp, bl in blocks(open(p, errors='replace').read()):
                        if bn in nm_ and (bp in (None, P)): blk = (t, f, bl); break
                    if blk: break
                if blk: break
            if not blk: errs.append('no branch-review block for %s in the files of %s' % (name, ','.join(tl)))
            else:
                t, f, bl = blk
                counts = branch_counts(t3, ci) if t3 else {}
                if not t3: notes.append('function text at phase3 not found: branch counts not checked')
                mut = next((mutdb.get(t.name, {}).get(P, {}).get(n) for n in nm_ if mutdb.get(t.name, {}).get(P, {}).get(n)), None)
                if mut and mut.get('files') not in testrun.files_keys(t, reviews=None): notes.append('the mutation run on record is for other test files: rerun make mutate-branches'); mut = None
                if mut:                               # lane 4.X1: the record is of the function's code as built today
                    why = mutrec.stale(mut, t, prog, mut.get('function') or name)
                    if why: notes.append(why); mut = None
                if not mut: (errs if strict else notes).append('no mutation run on record (make mutate-branches F=%s T=%s CONFIG=%s)' % (name, t.name, 'reference' if in_ref else 'modular'))
                elif not str(mut.get('config') or '').startswith('modular'):      # lane 4.X5: a record of the code before the change
                    today, _ = modular_key(t, prog, mut, name)
                    why = code_current(mut.get('config'), today, snap.get((P, orig)))
                    if why: (errs if strict else notes).append('%s: %s (F=%s T=%s)' % (name, why, name, t.name))
                errs += check_block(bl, counts, case_ids(t, prog), mut)
                if history:
                    tf = 'tests/' + f
                    src = open(os.path.join(testrun.TESTS, f), errors='replace').read()
                    bname = next(n for n in nm_ if re.search(r'branch-review:\s*%s\b' % re.escape(n), src))
                    m = re.search(r'branch-review:\s*%s\b[^\n]*' % re.escape(bname), src)
                    mark = m.group(0).strip()
                    cb = first_commit_any(tf, [mark] + [mark.replace(bname, a, 1) for a in nm_ if a != bname])
                    ce = entry_commit(where)
                    if not cb: errs.append('the review block of %s is not committed (commit the test first)' % name)
                    elif ce:
                        if ce == cb: errs.append('entry and review block came in the same commit %s (the test first, in its own commit)' % ce[:10])
                        elif subprocess.run(['git', 'merge-base', '--is-ancestor', cb, ce], cwd=ROOT).returncode: errs.append('the review commit %s is not an ancestor of the entry commit %s' % (cb[:10], ce[:10]))
                    if cb and t3 and f3:
                        tcb = git('show', '%s:%s' % (cb, f3))
                        if tcb is not None:
                            fcb = functions_in(tcb, ci)
                            body = next((fcb[n] for n in nm_ if n in fcb), None)
                            if body is not None and not same_text(body, t3, P, ci):
                                # text differs from tag phase3.  A lane of wave A (types) may have changed the text
                                # with identical code: the function was then on no phase-4 list, and gate b4, which
                                # every commit passes, held it byte-equivalent to the phase 3 build.  So the review was
                                # still made on unchanged code if no list named the function at the review commit.
                                if listed_at(cb, P, nm_):
                                    errs.append('at the review commit %s %s already differs from tag phase3 and is on a phase-4 list there (review before the change)' % (cb[:10], name))
                                else:
                                    notes.append('text at the review commit %s differs from tag phase3; on no phase-4 list there (gate b4: code unchanged)' % cb[:10])
                        else: notes.append('%s not in the review commit (moved?): text not compared' % f3)
                    errs += unordered.get(((P, orig), where), [])
                    if ((P, orig), where) in earlier:
                        e2, n2 = later_lane_check(P, name, nm_, step, where, tl, tests, prog, earlier[(P, orig), where], mutdb, strict,
                                                  transition=((P, orig), where) in trans)
                        errs += e2; notes += n2
                        if ((P, orig), where) in trans: notes.append('on the transition list of rule 2a (%s:%d): reviewed after the change' % (os.path.relpath(TRANSITION, ROOT), trans[(P, orig), where]))
                        notes.append('changed after %s (%s): reviewed again for %s' % (earlier[(P, orig), where][1], earlier[(P, orig), where][0], step))
            st = 'ok' if not errs else 'incomplete: ' + errs[0]
            status[P, orig] = st
            ok_all = ok_all and not errs
            report.append((not errs, where, P, name, errs + (['note: ' + n for n in notes] if verbose or errs else [])))
    for where, msg in rename_check(): report.append((False, where, '-', 'rename', ['rename list: ' + msg]))
    for msg in code_key_check(tests, mutdb): report.append((False, 'tools/refactor/mutrec.py', '-', 'code key', ['self-check of the records\' code key: ' + msg]))
    sw = os.path.relpath(SNAPSHOT, ROOT)
    if os.path.exists(SNAPSHOT):
        for msg in closed_check(snapshot_lines(open(SNAPSHOT).read()), snapshot_first() if history else None): report.append((False, sw, '-', 'code snapshot', ['closed list: ' + msg]))
    for msg in snapshot_check(tests, mutdb, snap, n2o): report.append((False, sw, '-', 'code snapshot', ['self-check of the listed functions\' code check: ' + msg]))
    for good, where, P, name, msgs in report:
        print('%-6s %s %s (%s)%s' % ('ok' if good else 'FAIL', P, name, where, ''.join('\n         ' + m for m in msgs)))
    n = len(report); ok_all = ok_all and all(r[0] for r in report)     # a refused transition line fails as well
    for cfg, ts in sorted(missing.items()):              # what to run for the entries whose tests have no current pass here
        print('no current pass on the %s for %d test(s) (not run here, or their files changed since - a review line too); run:  make test CONFIG=%s T="%s"%s' % (
            'reference' if cfg == 'reference' else 'phase 3 build', len(ts), cfg, ' '.join(sorted(ts)),
            '' if run_missing else '   (or make phase4-check RUN=1: runs them, then checks again)'))
    run.missing = missing
    print('phase 4 check: %s (%d entries checked, %d failing)' % ('OK' if ok_all else 'FAILED', n, sum(1 for r in report if not r[0])))
    return 0 if ok_all else 1, status

def run_missing_tests(missing, jobs):
    """make test CONFIG=<config> T=... for the tests phase4check found without a current pass (--run-missing):
    the entries of other lanes after a merge, whose tests this worktree has not run on that configuration"""
    rc = 0
    for cfg, ts in sorted(missing.items()):
        cmd = ['make', '-j1', '--no-print-directory', 'test', 'CONFIG=%s' % cfg, 'T=%s' % ' '.join(sorted(ts)), 'J=%d' % jobs]
        print('==== phase4-check: %s' % ' '.join(cmd[3:]), flush=True)
        env = {k: v for k, v in os.environ.items() if k not in ('MAKEFLAGS', 'MAKELEVEL', 'MFLAGS', 'CONFIG', 'T')}
        rc |= subprocess.run(cmd, cwd=ROOT, env=env).returncode
    return rc

def review_status():
    """{(PROG, original name): status} of every function named by a branch review block in a test's own files"""
    import testrun, names
    out = {}
    import io, contextlib
    try:
        with contextlib.redirect_stdout(io.StringIO()): _, st = run(history=False) if entries() else (0, {})
    except SystemExit: st = {}
    out.update(st)
    for t in testrun.manifest():
        for f in own_files(t):
            p = os.path.join(testrun.TESTS, f)
            if not os.path.exists(p): continue
            for bn, bp, bl in blocks(open(p, errors='replace').read()):
                for prog in t.progs:
                    P = testrun.PDIR[prog]; o = {r['new']: r['original'] for r in names.load(P)}.get(bn, bn)
                    out.setdefault((P, o), 'recorded')
    return out

def main(a):
    """--run-missing [-j N]: the tests without a current pass on the configuration an entry needs are run first (make
    test CONFIG=... T=...), then the check runs again"""
    jobs = 6
    if a == ['--snapshot']: return snapshot_write()
    if '-j' in a: i = a.index('-j'); jobs = int(a[i + 1]); del a[i:i + 2]
    kw = dict(only=[x for x in a if not x.startswith('-')], history='--no-history' not in a, strict='--strict' in a, verbose='-v' in a)
    rm = '--run-missing' in a
    rc, _ = run(run_missing=rm, **kw)
    if rc and rm and getattr(run, 'missing', None):
        run_missing_tests(run.missing, jobs)
        print('==== phase4-check: again, with the results of these runs', flush=True)
        rc, _ = run(run_missing=rm, **kw)
    return rc

if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
