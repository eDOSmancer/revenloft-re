#!/usr/bin/env python3
"""Inventory of the STANDIN markers: docs/refactor/standins.csv (file, function, line, kind, text)."""
import csv, glob, os, re, sys, collections
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); import names as N, fragments
RULES = [  # first match wins; the words of the marker comments
    ('retyping cast macro', r're-?typ|declared (as )?(an? )?(int|array|unsigned)|viewed as|int-returning|through an? (unsigned|signed|int)|scalar declaration'),
    ('alignment', r'compiler buffer contents|first bytes of the object|name of its own in the original image|filler|align|padding|\bpad\b|layout|fitted|hash|_BSS|\bBSS\b|reproduce the .*(placement|order of the data)'),
    ('view', r'\bviews?\b|read through|addressed through|as (a |an )?(record )?members?\b|as an array'),
    ('retyping cast macro', r'\bcasts?\b|retype|prototype|\(\*\)\(|byte-argument|K&R'),
    ('duplicate struct', r'duplicate|\bstruct\b|\btag\b|own record|record type'),
    ('copy chain', r'\bcop(y|ies|ied)\b|written out|spelled out|copy out|through a (named )?(local|temp)|built in|through one|in a local|^copy: '),
    ('dead read', r'\bdead\b|unused|never (read|used)|scratch|discarded|dropped|no effect|redundant|initiali[sz]er'),
    ('register tie', r'\bties?\b|\bslot|register|allocat|declaration order|live range|weight|\border\b|block-local|block locals|inner block|temporar|volatile|goto|loop|spell(ing|ed)|statement|stored first|named|split|closes the block|same code|computed|byte-wise|ahead of|before the'),
]
DEAD = 'dead read'
START = [  # the documented keywords a marker comment starts with (`STANDIN: view of ...`, `STANDIN: dead reads ...`)
    ('view', r'(?:(?:cast|byte|PF|record|member)\s+)?views?\b'),
    ('retyping cast macro', r'(?:prototype\s+|retyping\s+)?casts?\b|retypes?\b|local re-?typing|prototype|scalar declaration|byte-argument'),
    ('copy chain', r'cop(?:y|ies|ied)\b'),
    ('alignment', r'filler|align|padding'),
    ('register tie', r'declaration order|volatile|(?:register )?ties?\b'),
    ('duplicate struct', r'duplicate'),
]
DEAD_HEAD = r'\b(?:dead|redundant|unused)\b'
def kind(t):
    """the class of a marker, from its text behind the STANDIN mark: dead read when its first clause (up to the first
    ; : ( or ' - ') says dead / redundant / unused (`STANDIN: dead reads of ...`, `STANDIN: two dead stores into the
    helper`); else the class of the documented keyword it starts with (START); else the first rule of RULES whose words
    stand anywhere in the comment - except dead read, which only the first clause gives: a comment that explains a
    register store as 'never read' or mentions a dead reset in passing is no dead read (lane 4.X2)"""
    i = t.find('STANDIN')
    h = re.sub(r'^[\s:(\-]+', '', t[i + 7:]) if i >= 0 else ''
    if re.search(DEAD_HEAD, re.split(r'[;:(]| - ', h, maxsplit=1)[0], re.I): return DEAD
    for k, rx in START:
        if re.match(rx, h, re.I): return k
    for k, rx in RULES:
        if k != DEAD and re.search(rx, t, re.I): return k
    return 'other'
rows = []
files = [os.path.join(ROOT, f) for f in fragments.source_files()] + sorted(glob.glob(os.path.join(ROOT, 'include/*.h')))
for path in files:
    f = os.path.relpath(path, ROOT); lang = N.lang_of(f)
    s = fragments.fragment_text(f) if f.startswith('src/') else N.read(path)     # without the @modular copies
    segs = list(N.segments(s, lang))
    # function per offset: C by brace depth over code segments, asm by the last label / proc
    funcs = []
    if lang == 'c':
        depth = 0; last = ''; cur = ''; head_ = ''          # head_: the code at depth 0 since the last ; or }
        for k, a, b in segs:
            if k != 'code': continue
            pos = 0
            for m in re.finditer(r'[A-Za-z_]\w*(?=\s*\()|[{};]', s[a:b]):
                t = m.group(0)
                if depth == 0: head_ += s[a + pos:a + m.start()]
                pos = m.end()
                if t == '{':
                    if depth == 0:                       # a struct / union / enum body or an initialiser is no function
                        cur = '' if re.search(r'\b(struct|union|enum)\s*\w*\s*$|=\s*$', head_) else last
                        funcs.append((a + m.start(), cur))
                    depth += 1
                elif t == '}':
                    depth -= 1
                    if depth == 0: funcs.append((a + m.start() + 1, '')); head_ = ''
                elif t == ';':
                    if depth == 0: head_ = ''
                elif depth == 0: last = t; head_ += t
    else:
        for m in re.finditer(r'^(\w+)(?::|\s+proc\b)', s, re.M): funcs.append((m.start(), m.group(1)))
    def func_at(o):
        r = ''
        for p, n in funcs:
            if p <= o: r = n
            else: break
        return r
    for k, a, b in segs:
        if k != 'comment': continue
        for m in re.finditer(r'STANDIN', s[a:b]):
            if re.match(r'STANDIN (comments|markers?)', s[a + m.start():a + m.start() + 20]) or s[a:a + m.start()].endswith('see the '): continue
            o = a + m.start(); line = s.count('\n', 0, o) + 1
            text = re.sub(r'\s+', ' ', s[a:b]).strip()
            text = re.sub(r'^(/\*|;)\s*|\s*\*/$', '', text)
            i = text.find('STANDIN'); text = text[max(0, i - 40):i + 240]
            if text in ('STANDIN', 'STANDIN)', 'STANDIN comments.'):  # bare mark: the code line it stands on
                ln = s.split('\n')[line - 1]
                text = ln.strip()[:240]
                if re.search(r'#define \w+ \(\*\(', ln): text = 'view: ' + text
                elif re.search(r'#define (\w+) \(\(.*\(\*\)\(', ln): text = 'cast: ' + text
                elif re.search(r'\b\w+ = \w+;', ln): text = 'copy: ' + text
            fn = func_at(o)
            if not fn:  # file-scope marker: the function that follows (a view or cast defined for it)
                nxt = [n for p, n in funcs if p > o and n]
                fn = '(file scope' + (', before %s)' % nxt[0] if nxt else ')')
            rows.append({'file': f, 'function': fn, 'line': line, 'kind': kind(text), 'text': text})
out = os.path.join(ROOT, 'docs/refactor/standins.csv')
with open(out, 'w', newline='') as h:
    w = csv.DictWriter(h, ['file', 'function', 'line', 'kind', 'text'], lineterminator='\n'); w.writeheader(); w.writerows(rows)
c = collections.Counter(r['kind'] for r in rows)
print(len(rows), dict(c.most_common()))
print('files', len({r['file'] for r in rows}))
