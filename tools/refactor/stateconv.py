#!/usr/bin/env python3
"""Step 3.10: convert the users of globals that became members of a state struct (docs/REFACTOR.md 6.4, "Status: 3.10").

usage: tools/refactor/stateconv.py PROG NAME [NAME ...] [--dry] [--files F,...]
  PROG    CODE1 | CODE2
  NAME    the new name of a global (names/<PROG>.csv) that is a member of a state struct of include/c<n>state.h
          (the member line names it: `TYPE member[...];  /* g_name ... */`)

For every file under src/ and include/ of the program that names one of the globals in its code:
  - a definition (`int g_x[8];` outside `extern`) and every `extern` declarator of the global are removed (a statement
    left empty is removed with its line);
  - a use becomes `g->member` when the file declares the global with the member's type (an array of unknown bound counts
    as the same type), else a view that keeps the file's type: `(*(T (*)[N])&g->member)` for an array, `(*(T *)&g->member)`
    for a scalar - the instructions are the same, the relocation points at g_game + the member's offset instead of the
    old symbol (gate b, link/modular/statemap.txt);
  - a macro named like the global (`#define g_x ((unsigned *)g_x)` ... `#undef g_x`, a re-typing of the original) keeps its
    name; its body is converted and the uses inside its range are left to it;
  - `#include "c<n>state.h"` is added behind the first line of the file (the marker line) unless the file has it.
The file must not use an identifier `g` or a macro with a member's name.  --dry prints what would change.
"""
import sys, os, re
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import names as nm

IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
KEYW = {'extern', 'static', 'const', 'volatile', 'unsigned', 'signed', 'int', 'char', 'short', 'long', 'void', 'struct',
        'union', 'enum', 'register', 'far', '__far', 'near', '__near', 'float', 'double'}


def members(prog):
    """{global new name: (access path `acc->member`, base type, dims)} from include/c<n>state.h: the member lines of each
    struct, its object (`extern struct TAG OBJ;`) and the object's pointer macro (`#define acc (&OBJ)`)"""
    h = os.path.join(ROOT, 'include', 'c%sstate.h' % prog[-1]); out = {}; text = open(h).read()
    accs = {o: a for a, o in re.findall(r'#define\s+(\w+)\s+\(&(\w+)\)', text)}
    objs = {t: o for t, o in re.findall(r'extern\s+struct\s+(\w+)\s+(\w+)\s*;', text)}
    for sm in re.finditer(r'struct\s+(\w+)\s*\{(.*?)\n\};', text, re.S):
        if sm.group(1) not in objs: continue          # a struct without an object of its own (nested: lane 4.G2's view_state)
        acc = accs[objs[sm.group(1)]]
        for l in sm.group(2).split('\n'):
            m = re.match(r'\s*([A-Za-z_][\w ]*?[\w*])\s*\b([A-Za-z_]\w*)((?:\[[^\]]*\])*)\s*;\s*/\*\s*(g_\w+)', l)
            if m: out[m.group(4)] = (acc + '->' + m.group(2), ' '.join(m.group(1).split()), m.group(3).replace(' ', ''))
    return out


def masked(text):
    """the text with comments and string literals blanked (same length)"""
    out = list(text)
    for k, a, b in nm.segments(text, 'c'):
        if k != 'code':
            for i in range(a, b):
                if out[i] != '\n': out[i] = ' '
    return ''.join(out)


def split_decl(stmt):
    """'extern T a, *b[3]' -> (base text, [(declarator text, start, end)]) with offsets into stmt"""
    toks = [(m.group(0), m.start(), m.end()) for m in re.finditer(r'[A-Za-z_]\w*|\S', stmt)]
    # base: the leading keywords / type name tokens up to the first declarator (an identifier followed by [ , ; = or ) )
    k = 0; base_end = 0
    while k < len(toks):
        t = toks[k][0]
        if t in KEYW: k += 1; continue
        if k and toks[k - 1][0] in ('struct', 'union', 'enum'): k += 1; continue
        if re.match(r'[A-Za-z_]', t) and not any(re.match(r'[A-Za-z_]', x[0]) and x[0] not in KEYW for x in toks[:k] if x[0] not in ('extern', 'static')) and k + 1 < len(toks) and re.match(r'[A-Za-z_*(]', toks[k + 1][0]):
            k += 1; continue                                           # a typedef name as the base type
        break
    base_end = toks[k][1] if k < len(toks) else len(stmt)
    decls = []; depth = 0; start = base_end
    for t, a, b in toks[k:]:
        if t in '([': depth += 1
        elif t in ')]': depth -= 1
        elif t == ',' and depth == 0: decls.append((stmt[start:a], start, a)); start = b
    decls.append((stmt[start:], start, len(stmt)))
    return stmt[:base_end], decls


def declarator_name(d):
    for m in IDENT.finditer(d):
        if m.group(0) not in KEYW: return m.group(0)
    return None


def view(base, decl, name, member, canon):
    """the expression that replaces a use of `name` in a file that declares it `base decl`"""
    cbase, cdims = canon
    base = ' '.join(w for w in base.split() if w not in ('extern', 'static'))
    d = decl.strip()
    rest = d.replace(name, '', 1).replace(' ', '')
    if rest == '' or re.fullmatch(r'(\[[^\]]*\])+', rest):
        dims = rest
        if base == cbase and (dims == cdims or (dims.startswith('[]') and dims[2:] == cdims[cdims.find(']') + 1:] and cdims)):
            return member
        if base == cbase and dims == '' and cdims == '': return member
        if dims: return '(*(%s (*)%s)&%s)' % (base, dims, member)
        return '(*(%s *)&%s)' % (base, member)
    if re.fullmatch(r'\*+', rest):
        if base == cbase and cdims == '' and False: pass
        return '(*(%s %s*)&%s)' % (base, rest, member)
    m = re.fullmatch(r'(\*+)((?:\[[^\]]*\])+)', rest)
    if m: return '(*(%s %s(*)%s)&%s)' % (base, m.group(1), m.group(2), member)
    raise SystemExit('declarator %r of %s: not converted automatically' % (decl, name))


def convert(path, prog, targets, mem, dry=False, htypes=None, collect=False):
    text = nm.read(path); mk = masked(text)
    if not any(re.search(r'\b%s\b' % t, mk) for t in targets): return None
    present = [t for t in targets if re.search(r'\b%s\b' % t, mk)]
    for acc in {mem[t][0].split('->')[0] for t in present}:
        if re.search(r'(?<![\w.>])%s(?!\w)' % acc, mk) and 'c%sstate.h' % prog[-1] not in text:
            raise SystemExit('%s: uses an identifier %s' % (path, acc))
    for t in present:
        if re.search(r'#\s*define\s+%s\b(?!_)' % mem[t][0].split('->')[1], mk): raise SystemExit('%s: macro named like member %s' % (path, mem[t][0]))
    edits = []                                       # (start, end, replacement)
    ftype = {}                                       # global -> (base, declarator) of the file's declaration
    # file-scope statements: scan with brace depth, skipping preprocessor lines
    n = len(mk); i = 0; depth = 0; stmt_start = 0; decl_spans = []
    lines = mk.split('\n'); pos = 0; pp = []                       # preprocessor line spans
    for l in lines:
        if l.lstrip().startswith('#'):
            e = pos + len(l)
            while mk[e - 1:e] == '\\' and e < n:                    # continuation
                e2 = mk.find('\n', e + 1); e = n if e2 < 0 else e2
            pp.append((pos, e))
        pos += len(l) + 1
    ppset = []
    for a, b in pp: ppset.append((a, b))
    def in_pp(x):
        for a, b in ppset:
            if a <= x < b: return (a, b)
        return None
    i = 0; stmt_start = 0
    while i < n:
        p = in_pp(i)
        if p: i = p[1]; stmt_start = i; continue
        c = mk[i]
        if c == '{': depth += 1
        elif c == '}': depth -= 1; stmt_start = i + 1 if depth == 0 else stmt_start
        elif c == ';' and depth == 0:
            s = mk[stmt_start:i]
            decl_spans.append((stmt_start, i))
            stmt_start = i + 1
        i += 1
    removed = set()                                  # token starts that belong to removed declarators
    for a, b in decl_spans:
        s = mk[a:b]
        if not re.search(r'\b(%s)\b' % '|'.join(present), s): continue
        if re.search(r'[{}=]', s) and not re.match(r'\s*extern', s): continue     # an initialised definition: not ours
        lead = re.match(r'\s*', s).end()
        base, decls = split_decl(s[lead:])
        if not re.match(r'\s*(extern\b|struct\b|unsigned\b|signed\b|int\b|char\b|short\b|long\b|void\b|static\b|const\b|volatile\b|[A-Za-z_]\w*\s)', s[lead:]): continue
        if '(' in base: continue
        keep = []; hit = False
        for d, da, db in decls:
            dn = declarator_name(d)
            if dn in present and not re.search(r'\(\s*\w*\s*\)\s*$|\)\s*\(', d):
                ftype.setdefault(dn, (base, d)); hit = True
                for m in IDENT.finditer(mk, a + lead + da, a + lead + db): removed.add(m.start())
            else: keep.append(d)
        if not hit: continue
        if keep:
            new = base + ','.join(keep).lstrip() if not base.endswith(' ') else base + ','.join(k.strip() for k in keep)
            new = base.rstrip() + ' ' + ', '.join(k.strip() for k in keep)
            edits.append((a + lead, b, new))
        else:
            # remove the statement with its ';' and, if the line is then empty, the line
            ls = text.rfind('\n', 0, a + lead) + 1; le = text.find('\n', b); le = n if le < 0 else le
            before = mk[ls:a + lead]; after = mk[b + 1:le]
            if before.strip() == '' and after.strip() == '' and text[b + 1:le].strip() == '':
                edits.append((ls, le + 1 if le < n else le, ''))
            elif after.strip() == '' and text[b + 1:le].strip() and before.strip() == '':
                edits.append((ls, le + 1, ''))                   # a comment behind the declaration goes with it
            else: edits.append((a + lead, b + 1, ''))
    if collect: return ftype
    # types declared nowhere in the file come from the headers it includes (their original declarations), else the member's
    incs = re.findall(r'#\s*include\s+"([^"]+)"', text)
    for t in present:
        if t in ftype: continue
        for h in incs:
            if t in (htypes or {}).get(h, {}): ftype[t] = htypes[h][t]; break
        else: ftype[t] = None
    # uses
    active = set(); out_uses = 0
    pps = dict((a, b) for a, b in pp)
    tokens = [(m.start(), m.end(), m.group(0)) for m in IDENT.finditer(mk)]
    k = 0; ppend = -1; ppname = None; curpp = None
    for s, e, t in tokens:
        p = in_pp(s)
        if p != curpp:
            curpp = p; ppname = None
            if p:
                m = re.match(r'\s*#\s*(define|undef)\s+(\w+)', mk[p[0]:p[1]])
                if m and m.group(2) in present:
                    if m.group(1) == 'define': ppname = m.group(2); active.add(m.group(2))
                    else: active.discard(m.group(2)); ppname = m.group(2)
        if t not in present or s in removed: continue
        if s > 0 and mk[s - 1] in '.' or mk[max(0, s - 2):s] == '->': continue
        if p:
            m = re.match(r'\s*#\s*(define|undef)\s+(\w+)', mk[p[0]:p[1]])
            if m and m.start(2) + p[0] == s: continue           # the macro's own name
            if m and m.group(1) == 'undef': continue
            if not m and t in active: continue
        elif t in active: continue
        member, cbase, cdims = mem[t]
        ft = ftype[t]
        rep = member if ft is None else view(ft[0], ft[1], t, member, (cbase, cdims))
        amp = re.search(r'&\s*$', mk[:s]); a0 = s
        if amp and rep.startswith('(*(') and not mk[:amp.start()].endswith('&') and not re.match(r'\s*(\[|\.|->|\()', mk[e:]):
            before = mk[:amp.start()]
            if re.search(r'\(\s*(?:const\s+)?(?:unsigned\s+|signed\s+)?(?:struct\s+\w+|union\s+\w+|char|short|int|long|void|\w+)\s*\*+\s*\)\s*$', before):
                rep = '&' + member; a0 = amp.start()            # (T *)&X: the address only, the file's type does not enter
            elif re.search(r'[(,=+\-*/%!~<>?:\[{;|^]\s*$|^\s*$|\breturn\s*$', before):
                rep = '(' + rep[2:-len(')&' + member) - 1] + ')&' + member + ')'; a0 = amp.start()   # &X: the view's pointer
        edits.append((a0, e, rep)); out_uses += 1
    if not edits: return None
    edits.sort(key=lambda x: (x[0], x[1]))
    for x, y in zip(edits, edits[1:]):
        if y[0] < x[1]: raise SystemExit('%s: overlapping edits %r %r' % (path, x, y))
    new = text
    for a, b, r in reversed(edits): new = new[:a] + r + new[b:]
    inc = '#include "c%sstate.h"' % prog[-1]
    if inc not in new and out_uses:
        first = new.find('\n') + 1
        if '/* BSS end */\n' in new: first = new.find('/* BSS end */\n') + len('/* BSS end */\n')   # behind a definitions
        # file's BSS block: a declaration ahead of it would change the order in which WCC386 emits the objects (docs/BSS.md)
        if path.endswith('.h'):
            m = re.search(r'#define\s+_\w+_H\s*\n', new)
            if m: first = m.end()
        new = new[:first] + inc + '\n' + new[first:]
    if dry:
        import difflib
        sys.stdout.writelines(difflib.unified_diff(text.splitlines(True), new.splitlines(True), path, path, n=0))
    else: nm.write(path, new)
    return out_uses


def files(prog):
    out = []
    for d in ('src', 'include'):
        for r, ds, fs in os.walk(os.path.join(ROOT, d)):
            for f in sorted(fs):
                if f.endswith(('.c', '.h')) and f != 'c%sstate.h' % prog[-1]: out.append(os.path.join(r, f))
    return sorted(out)


def main():
    a = sys.argv[1:]; dry = '--dry' in a; a = [x for x in a if x != '--dry']; only = None
    if '--files' in a: k = a.index('--files'); only = a[k + 1].split(','); del a[k:k + 2]
    prog, targets = a[0], a[1:]
    mem = members(prog)
    for t in targets:
        if t not in mem: raise SystemExit('%s is no member of include/c%sstate.h' % (t, prog[-1]))
    htypes = {}                                       # header -> {global: (base, declarator)} before the conversion
    for f in files(prog):
        if f.endswith('.h'):
            r = convert(f, prog, targets, mem, htypes=None, collect=True)
            if r: htypes[os.path.basename(f)] = {k: v for k, v in r.items() if v}
    for f in (only and [os.path.join(ROOT, x) for x in only]) or files(prog):
        rel = os.path.relpath(f, ROOT)
        r = convert(f, prog, targets, mem, dry, htypes)
        if r is not None: print('%s: %d uses' % (rel, r))


if __name__ == '__main__':
    main()
