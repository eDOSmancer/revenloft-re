#!/usr/bin/env python3
"""Source transformations used for the experiments of docs/REFACTOR.md section 5 (run them on a scratch clone only).

usage: xform.py TREE rename {same|free|short} [fun] [dat]   rename FUN_/DAT_ symbols in all C, assembler and header files
       xform.py TREE alias                                  free-length function names in the C files + include/names.h of #defines back
       xform.py TREE strip                                  remove every comment and blank line from the C files
       xform.py TREE banner N                               put an N-line comment at the top of every C file
       xform.py TREE locals                                 rename common local / parameter identifiers (whole-file token rename)
       xform.py TREE hoist                                  copy every file-scope extern line of a C file to its top (header simulation)
       xform.py TREE bssunfit                               give every uninitialised object B<addr>_xx the unfitted suffix _zz
       xform.py TREE unity PROG MODULE N                    cut the module into N fragment files that MODULE.c #includes
"""
import sys, os, re, hashlib

def files(tree, exts):
    for d in ('src/CODE1', 'src/CODE2', 'include'):
        for f in sorted(os.listdir(os.path.join(tree, d))):
            if f.endswith(exts): yield os.path.join(tree, d, f)

B32 = 'abcdefghijklmnopqrstuvwxyz234567'
def newname(kind, addr, mode):
    h = int(hashlib.sha1((kind + addr).encode()).hexdigest(), 16); a = int(addr, 16); core = ''
    while a: core = B32[a & 31] + core; a >>= 5
    stem = ('f' if kind == 'FUN' else 'd') + core                      # unique, 4-5 characters
    L = {'same': 12, 'free': 6 + h % 20, 'short': 5 + h % 7}[mode]     # free: 6..25 (mean 15.5), short: 5..11
    fill = ''; h //= 64
    while len(stem) + 1 + len(fill) < L: fill += B32[h % 26]; h //= 26
    return (stem + '_' + fill)[:max(L, len(stem))] if L > len(stem) else stem

def rename(tree, mode, kinds, exts=('.c', '.h', '.asm')):
    rx = re.compile(r'(?<![A-Za-z0-9])(_?)(%s)_([0-9a-f]{8})\b' % '|'.join(kinds)); n = set()
    def sub(m): n.add(m.group(3)); return m.group(1) + newname(m.group(2), m.group(3), mode)
    for p in files(tree, exts):
        s = open(p, errors='surrogateescape').read(); t = rx.sub(sub, s)
        if t != s: open(p, 'w', errors='surrogateescape').write(t)
    print('renamed %d symbols (%s)' % (len(n), mode))

def alias(tree):
    # functions only: the C files #define views under the DAT_ names themselves, so data cannot be aliased by macros
    rx = re.compile(r'(?<![A-Za-z0-9_"])(FUN)_([0-9a-f]{8})\b'); names = {}
    def sub(m): names[newname(m.group(1), m.group(2), 'free')] = m.group(0); return newname(m.group(1), m.group(2), 'free')
    for p in files(tree, ('.c', '.h')):
        s = open(p, errors='surrogateescape').read(); t = rx.sub(sub, s)
        if p.endswith('.c'): t = '#include "names.h"\n' + t
        open(p, 'w', errors='surrogateescape').write(t)
    with open(os.path.join(tree, 'include', 'names.h'), 'w') as f:
        f.write('#ifndef NAMES_H\n#define NAMES_H\n' + ''.join('#define %s %s\n' % kv for kv in sorted(names.items())) + '#endif\n')
    print('names.h: %d aliases' % len(names))

def strip_comments(text):
    out = []; i = 0; n = len(text)
    while i < n:
        c = text[i]
        if text.startswith('/*', i): j = text.find('*/', i + 2); j = n if j < 0 else j + 2; out.append(' '); i = j
        elif c in '"\'':
            j = i + 1
            while j < n and text[j] != c: j += 2 if text[j] == '\\' else 1
            out.append(text[i:j + 1]); i = j + 1
        else: out.append(c); i += 1
    return ''.join(out)

def strip(tree):
    for p in files(tree, ('.c',)):
        if '/include/' in p: continue
        s = strip_comments(open(p, errors='surrogateescape').read())
        open(p, 'w', errors='surrogateescape').write('\n'.join(l.rstrip() for l in s.split('\n') if l.strip()) + '\n')

def banner(tree, n):
    for p in files(tree, ('.c',)):
        s = open(p, errors='surrogateescape').read()
        open(p, 'w', errors='surrogateescape').write('/*\n' + ''.join(' * line %d of a file header comment that was not here before\n' % k for k in range(n)) + ' */\n' + s)

LOCALS = {'i': 'index', 'j': 'inner', 'k': 'counter', 'n': 'numof', 'fd': 'handle'}
def locals_(tree):
    """whole-program token rename of the commonest local / parameter names (struct members of these names follow, which
    is consistent); comments are removed first so that apostrophes in them cannot be taken for character literals"""
    rx = re.compile(r'(?<![A-Za-z0-9_\\%])(' + '|'.join(LOCALS) + r')(?![A-Za-z0-9_])'); sites = 0
    for p in files(tree, ('.c', '.h')):
        s = strip_comments(open(p, errors='surrogateescape').read()); out = []; i = 0; n = len(s)
        while i < n:                                                    # leave string / character literals and #pragma lines alone
            if s[i] in '"\'':
                j = i + 1
                while j < n and s[j] != s[i]: j += 2 if s[j] == '\\' else 1
                out.append(s[i:j + 1]); i = j + 1
            else:
                j = i
                while j < n and s[j] not in '"\'': j += 1
                seg = s[i:j]; lines = seg.split('\n')
                for q, l in enumerate(lines):
                    if not l.lstrip().startswith('#pragma'): lines[q], c = rx.subn(lambda m: LOCALS[m.group(1)], l); sites += c
                out.append('\n'.join(lines)); i = j
        open(p, 'w', errors='surrogateescape').write(''.join(out))
    print('renamed %s at %d places' % (' '.join(sorted(LOCALS)), sites))

SYM = re.compile(r'\b(?:FUN_[0-9a-f]{8}|DAT_[0-9a-f]{8}|B[0-9a-f]{8}_\w\w|VID_[0-9a-f]{8}|PTR_\w+|s_\w+)\b')
def hoist(tree):
    """header simulation: every single-line file-scope `extern` declaration is copied to the top of the file (behind the
    BSS block and the #includes), in file order, so that the FIRST declaration of each symbol is there.  Left where
    they are: declarations that name a symbol the file also #defines (views), and symbols the file declares with more
    than one text (per-function types)."""
    total = moved = 0
    for p in files(tree, ('.c',)):
        if '/include/' in p: continue
        lines = open(p, errors='surrogateescape').read().split('\n'); depth = 0; cand = []; k0 = 0; variants = {}
        text = strip_comments('\n'.join(lines)); mac = set(re.findall(r'^[ \t]*#[ \t]*define[ \t]+(\w+)', text, re.M))
        for k, l in enumerate(lines):
            if '/* BSS end */' in l: k0 = k + 1
            c = strip_comments(l).strip()
            if depth == 0 and re.match(r'extern\b[^{}]*;$', c) and c.count('(') == c.count(')'):
                cand.append(c)
                for nm in SYM.findall(c): variants.setdefault(nm, set()).add(c)
            depth += c.count('{') - c.count('}')
        ext = []; seen = set()
        for c in cand:
            names = SYM.findall(c)
            if c in seen or not names or any(nm in mac or len(variants[nm]) > 1 for nm in names): continue
            seen.add(c); ext.append(c)
        total += len(set(cand)); moved += len(ext)
        while k0 < len(lines) and re.match(r'\s*#\s*include', lines[k0]): k0 += 1
        lines[k0:k0] = ['/* hoisted declarations (experiment) */'] + ext
        open(p, 'w', errors='surrogateescape').write('\n'.join(lines))
    print('%d of %d distinct extern lines copied to the top of their files' % (moved, total))

def bssunfit(tree):
    rx = re.compile(r'\bB([0-9a-f]{8})_(\w\w)\b'); n = set()
    for p in files(tree, ('.c', '.h', '.asm')):
        s = open(p, errors='surrogateescape').read(); t = rx.sub(lambda m: (n.add(m.group(1)), 'B' + m.group(1) + '_zz')[1], s)
        if t != s: open(p, 'w', errors='surrogateescape').write(t)
    print('%d names' % len(n))

def unity(tree, prog, module, n):
    p = os.path.join(tree, 'src', prog, module + '.c'); lines = open(p, errors='surrogateescape').read().split('\n'); depth = 0; cuts = []
    for k, l in enumerate(lines):
        c = strip_comments(l); depth += c.count('{') - c.count('}')
        if depth == 0 and l.startswith('/* ---- from') : cuts.append(k)
    step = max(1, len(cuts) // n); marks = [0] + [cuts[i] for i in range(step, len(cuts), step)][:n - 1] + [len(lines)]
    os.makedirs(os.path.join(tree, 'include'), exist_ok=True); inc = []
    for i in range(len(marks) - 1):
        name = '%s_%d.inc' % (module, i); open(os.path.join(tree, 'include', name), 'w', errors='surrogateescape').write('\n'.join(lines[marks[i]:marks[i + 1]]) + '\n'); inc.append('#include "%s"' % name)
    open(p, 'w').write('\n'.join(inc) + '\n'); print('%s: %d fragments' % (module, len(inc)))

if __name__ == '__main__':
    tree, cmd, *a = sys.argv[1:]
    if cmd == 'rename': rename(tree, a[0], [k.upper() for k in a[1:]] or ['FUN', 'DAT'])
    elif cmd == 'alias': alias(tree)
    elif cmd == 'strip': strip(tree)
    elif cmd == 'banner': banner(tree, int(a[0]))
    elif cmd == 'locals': locals_(tree)
    elif cmd == 'hoist': hoist(tree)
    elif cmd == 'bssunfit': bssunfit(tree)
    elif cmd == 'unity': unity(tree, a[0], a[1], int(a[2]))
    else: raise SystemExit(__doc__)
