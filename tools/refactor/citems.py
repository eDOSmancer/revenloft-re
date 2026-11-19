#!/usr/bin/env python3
"""Top-level items of a C translation unit, for cutting a module into fragments (docs/REFACTOR.md 6.3, phase 2).

items(text) -> [Item]; the texts of the items concatenated are the text.  An item is one of
  'pp'    a preprocessor line (with its continuation lines)
  'decl'  a declaration up to its ';' at brace depth 0: extern / prototype / typedef / struct / enum / pragma-free
  'data'  a definition of an object: a declaration without 'extern' / 'typedef' that is not a prototype
  'func'  a function definition (header + body)
  'blank' white space and comments that are not followed by an item on the same line (end of the file)
Comments and blank lines ahead of an item belong to that item (a function's comment block goes with it).  Items
start at the beginning of a line: an item that starts behind another on the same line joins it (kind of the first
non-'pp' one; name list of both).  Item.names: the identifiers it declares or defines.
"""
import re

IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
KEYWORDS = set('''auto break case char const continue default do double else enum extern float for goto if int long
register return short signed sizeof static struct switch typedef union unsigned void volatile while _Packed __far
__near __cdecl __pascal __interrupt __loadds __saveregs __export far near cdecl pascal interrupt __based __segment
__self __huge huge __fortran fortran __syscall __stdcall _Seg16 __pragma'''.split())

class Item:
    def __init__(self, kind, text, start, names):
        self.kind, self.text, self.start, self.names = kind, text, start, names
    def __repr__(self): return '<%s %s %r>' % (self.kind, ','.join(self.names[:3]), self.text[:40])

def mask(text):
    """text with comments and string / char literals replaced by spaces (newlines kept): positions are preserved"""
    out = list(text); i = 0; n = len(text)
    while i < n:
        c = text[i]
        if text.startswith('/*', i):
            j = text.find('*/', i + 2); j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n': out[k] = ' '
            i = j; continue
        if text.startswith('//', i):
            j = text.find('\n', i); j = n if j < 0 else j
            for k in range(i, j): out[k] = ' '
            i = j; continue
        if c in '"\'':
            j = i + 1
            while j < n and text[j] != c and text[j] != '\n': j += 2 if text[j] == '\\' else 1
            j = min(j + 1, n)
            for k in range(i + 1, j - 1):
                if out[k] != '\n': out[k] = ' '
            i = j; continue
        i += 1
    return ''.join(out)

def _decl_names(m):
    """identifiers declared by a declaration / definition (masked text, without the final ';')"""
    m = re.sub(r'=\s*\{.*', '', m, flags=re.S)                       # initialiser lists
    depth = 0; parts = ['']
    for c in m:                                                       # split at top-level commas
        if c in '({[': depth += 1
        elif c in ')}]': depth -= 1
        if c == ',' and depth == 0: parts.append('')
        else: parts[-1] += c
    out = []
    for p in parts:
        p = p.split('=')[0]
        p = re.sub(r'\{[^{}]*\}', ' ', p)                             # struct bodies (one level is enough for names)
        # the declared name: the first identifier inside the innermost leading parentheses, or the last identifier
        # ahead of the first '(' / '[' at depth 0
        q = re.sub(r'\((\s*\*)', r' \1', p)
        ids = [t for t in IDENT.findall(re.split(r'[\[(]', q.replace('(*', ' '), maxsplit=1)[0]) if t not in KEYWORDS]
        mm = re.search(r'\(\s*(?:\w+\s+)*\*+\s*(?:const\s+)?([A-Za-z_]\w*)\s*\)', p)
        if mm: out.append(mm.group(1))
        elif ids: out.append(ids[-1])
    return out


def _scan(text, m, j):
    """one C item from offset j of the masked text m: (end offset, kind, names)"""
    n = len(m); depth = 0; k = j; kind = None
    while k < n:
        c = m[k]
        if c in '([': depth += 1
        elif c in ')]': depth -= 1
        elif c == '{':
            if depth == 0:
                head = m[j:k]
                if re.search(r'\)\s*$', head) or re.search(r'\)\s*[^;{}()]*;\s*$', head):   # function body
                    d = 1; k += 1
                    while k < n and d:
                        if m[k] == '{': d += 1
                        elif m[k] == '}': d -= 1
                        k += 1
                    kind = 'func'; break
            depth += 1
        elif c == '}': depth -= 1
        elif c == ';' and depth == 0:
            mm = re.search(r'\w\s*\(\s*([A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*)\s*\)\s*([^;(){}]*)$', m[j:k])
            if mm and not set(re.split(r'\s*,\s*', mm.group(1).strip())) & KEYWORDS:
                # K&R definition: identifier list, then declarations of those parameters, then the body
                ids = set(re.split(r'\s*,\s*', mm.group(1).strip())); q = k + 1; ok = False
                decl_ids = set(IDENT.findall(mm.group(2)))
                while q < n:
                    while q < n and m[q] in ' \t\r\n': q += 1
                    if q < n and m[q] == '{': ok = bool(decl_ids & ids); break
                    e2 = m.find(';', q)
                    if e2 < 0 or re.search(r'[(){}=]', m[q:e2]): break
                    decl_ids |= set(IDENT.findall(m[q:e2])); q = e2 + 1
                if ok: k += 1; continue
            k += 1; kind = 'decl'; break
        k += 1
    if kind is None: raise ValueError('unterminated item at offset %d: %r' % (j, text[j:j + 60]))
    body = m[j:k]
    if kind == 'func':
        head = body[:body.find('{')]
        mm = re.match(r'[^(]*?([A-Za-z_]\w*)\s*\(', head)
        names = [mm.group(1)] if mm and mm.group(1) not in KEYWORDS else _decl_names(head)
        return k, kind, names
    s = body.rstrip()[:-1]
    mm = re.match(r'\s*(?:typedef\s+)?(struct|union|enum)\s+(\w+)\s*\{', s)
    tag = [mm.group(1) + ' ' + mm.group(2)] if mm else []
    if re.match(r'\s*typedef\b', s): return k, 'decl', _decl_names(re.sub(r'^\s*typedef', '', s)) + tag
    if re.match(r'\s*extern\b', s): return k, 'decl', _decl_names(s)
    if re.match(r'\s*(struct|union|enum)\s+\w*\s*\{.*\}\s*$', s, re.S): return k, 'decl', tag
    if re.match(r'\s*(struct|union|enum)\s+\w+\s*$', s): return k, 'decl', []
    first = s.split(',')[0] if '(' not in s else s
    proto = '=' not in s and re.search(r'\w\s*\([^()]*(\([^()]*\)[^()]*)*\)\s*(,|$)', s, re.S) and not re.search(r'\(\s*(__far\s*|__near\s*)?\*\s*\w+\s*\)\s*\[', s)
    if proto and not re.search(r'\(\s*(__far\s*)?\*\s*\w+\s*\)\s*\(', s.split('=')[0]): return k, 'decl', _decl_names(s) + tag
    return k, 'data', _decl_names(s) + tag

def items(text):
    m = mask(text); n = len(text); out = []; i = 0
    def bol(k):
        while k < n and m[k] in ' \t': k += 1
        return k
    while i < n:
        start = i
        # skip white space and comments (masked to blanks) to the next token
        j = i
        while j < n and m[j] in ' \t\r\n': j += 1
        if j >= n: out.append(Item('blank', text[start:], start, [])); break
        if m[j] == '#':                                               # preprocessor line(s)
            e = j
            while True:
                e = text.find('\n', e); e = n if e < 0 else e + 1
                if e >= n or not text[e - 2:e - 1] == '\\' and not text[e - 3:e - 1] == '\\\r': break
            line = m[j:e]; mm = re.match(r'#\s*(define|undef)\s+(\w+)', line)
            out.append(Item('pp', text[start:e], start, [mm.group(2)] if mm else [])); i = e; continue
        kind, names, e = None, [], None; j0 = j
        while True:
            k, kd, nm = _scan(text, m, j)
            if kind is None or (kind == 'decl' and kd in ('func', 'data')): kind = kd; names = nm + names   # the definition's names first
            else: names += nm
            e = text.find('\n', k); e = n if e < 0 else e + 1
            rest = m[k:e]
            if not rest.strip(): break
            j = k
            while m[j] in ' \t': j += 1
            if m[j] == '#': raise ValueError('preprocessor line behind an item at offset %d' % j)
        out.append(Item(kind, text[start:e], start, names)); i = e
    assert ''.join(x.text for x in out) == text
    return out

def used(text):
    """identifiers used in the code of text (comments and literals excluded)"""
    return set(IDENT.findall(mask(text))) - KEYWORDS

if __name__ == '__main__':
    import sys
    for f in sys.argv[1:]:
        t = open(f, encoding='latin-1', newline='').read()
        for it in items(t): print('%5d %-5s %s' % (t.count('\n', 0, it.start) + 1, it.kind, ' '.join(it.names)))
