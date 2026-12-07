#!/usr/bin/env python3
"""Fragments: regions of the source files of src/ from which the exact build puts each original module together
(docs/REFACTOR.md 6.3, phase 2; README.md "Two build configurations").

usage: tools/fragments.py check      markers well-formed, every module of link/<PROG>/order.txt covered by fragments
                                     1..n exactly once, the fragment lists link/exact/<PROG>/<module>.lst up to date
       tools/fragments.py lists      (re)write the fragment lists from the markers
       tools/fragments.py text PROG MODULE      print the module's translation unit as the exact build puts it together
       tools/fragments.py modular PROG FILE     print the text the modular build compiles for FILE

Markers are whole lines (C: a comment, assembler: a ';' comment):

    /* @fragment CODE2:m2c0c0:7 */                 the following lines, up to the next marker, are fragment 7 of
                                                   module m2c0c0 of CODE.2 (several tags: a fragment shared by
                                                   modules of both programs, e.g. CODE1:m161c0:3 CODE2:m411e0:3)
    /* @modular CODE2 */                           the following lines are compiled by the modular build of the
                                                   named program(s) only (declarations a file needs on its own)
    ; @fragment CODE2:a45680:1                     the same in an assembler file
    /* @host */                                    (first line only, the file has no other marker) a file of the
                                                   modern host backends (src/platform/sdl, src/platform/audio, the
                                                   app entry src/app/sdl; phase 5 lane 5.F): part of neither DOS
                                                   program - no region, not a source file of either build, never
                                                   compiled by a DOS compiler

Every line of a source file belongs to the region of the marker above it; the first line of a file is a marker. The
exact build concatenates a module's fragments in the order of their numbers, without the marker lines: that is the
module's original text.  The modular build compiles each file on its own: for program P the file with the regions
of P (fragments tagged with P, modular regions naming P); the regions of the other program become empty lines (the
line numbers stay those of the file) and the marker lines stay (they are comments).

A file whose fragments all belong to one module of one program and which has no modular region is what the modular
build compiles as that module's object, the same as the exact build.
"""
import os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROGS = ('CODE1', 'CODE2')
SRC = os.path.join(ROOT, 'src')
TAG = r'(CODE[12]):([am][0-9a-f]{5}|xib):([1-9][0-9]*)'
MARK_C = re.compile(r'/\* @(fragment|modular)((?: \S+)+) \*/\r?\n?$')
MARK_A = re.compile(r'; @(fragment|modular)((?: \S+)+)\r?\n?$')
MARK_HOST = re.compile(r'/\* @host \*/\r?\n?$')

def rel(p): return os.path.relpath(p, ROOT)
def read(path): return open(path, encoding='latin-1', newline='').read()
def lang(path): return 'asm' if path.lower().endswith('.asm') else 'c'

class Region:
    def __init__(self, kind, tags, marker, lines, line):
        self.kind, self.tags, self.marker, self.lines, self.line = kind, tags, marker, lines, line
    @property
    def text(self): return ''.join(self.lines)
    def progs(self): return {t[0] for t in self.tags} if self.kind == 'fragment' else set(self.tags)

def host_text(text):
    """True if the text is a host file's (its first line is the @host marker)"""
    return MARK_HOST.match(text.split('\n', 1)[0] + '\n') is not None

def is_host(path):
    """True if the file (path relative to ROOT) is a host file: its first line is /* @host */"""
    try:
        with open(os.path.join(ROOT, path), encoding='latin-1', newline='') as f: return host_text(f.readline())
    except OSError: return False

def parse(path, text):
    """[Region] of the text of a source file ([] for a host file); SystemExit on a malformed or misplaced marker"""
    mark = MARK_A if lang(path) == 'asm' else MARK_C; out = []
    if host_text(text):
        for i, l in enumerate(text.splitlines(True)[1:], 2):
            if '@fragment' in l or '@modular' in l or '@host' in l: raise SystemExit('%s:%d: a host file has no other marker' % (path, i))
        return []
    for i, l in enumerate(text.splitlines(True), 1):
        m = mark.match(l)
        if m:
            kind, args = m.group(1), m.group(2).split()
            if kind == 'fragment':
                tags = []
                for a in args:
                    t = re.fullmatch(TAG, a)
                    if not t: raise SystemExit('%s:%d: bad fragment tag %r (PROG:module:n)' % (path, i, a))
                    tags.append((t.group(1), t.group(2), int(t.group(3))))
                if len({t[0] for t in tags}) != len(tags): raise SystemExit('%s:%d: two tags of one program' % (path, i))
            else:
                if not args or any(a not in PROGS for a in args): raise SystemExit('%s:%d: @modular names programs (CODE1 / CODE2)' % (path, i))
                tags = args
            out.append(Region(kind, tags, l, [], i)); continue
        if '@fragment' in l or '@modular' in l: raise SystemExit('%s:%d: marker not on a line of its own / malformed' % (path, i))
        if '@host' in l: raise SystemExit('%s:%d: the @host marker is the first line of a host file' % (path, i))
        if not out: raise SystemExit('%s:1: the first line of a source file is a marker' % path)
        out[-1].lines.append(l)
    if not out: raise SystemExit('%s: no marker' % path)
    return out

_parsed = {}
def regions(path):
    """[Region] of a source file (path relative to ROOT); SystemExit on a malformed or misplaced marker"""
    full = os.path.join(ROOT, path); st = os.stat(full); key = (path, st.st_mtime_ns, st.st_size)
    if _parsed.get(path, (None,))[0] == key: return _parsed[path][1]
    out = parse(path, read(full))
    _parsed[path] = (key, out)
    return out

def source_files():
    """the C and assembler files of src/ that are sources of the DOS programs (host files left out)"""
    out = []
    for dp, dn, fn in os.walk(SRC):
        dn.sort()
        for f in sorted(fn):
            if f.endswith(('.c', '.asm')) and not is_host(rel(os.path.join(dp, f))): out.append(rel(os.path.join(dp, f)))
    return out

def selftest():
    """the host marker's rules on made-up texts (run by check): [error]"""
    errs = []
    def fails(text):
        try: parse('selftest.c', text)
        except SystemExit: return True
        return False
    if parse('selftest.c', '/* @host */\nint x;\n') != [] or not host_text('/* @host */\r\nint x;\n'): errs.append('a host file is not recognised')
    if not fails('/* @modular CODE1 */\n/* @host */\n'): errs.append('a @host marker below the first line is accepted')
    if not fails('/* @host */\n/* @modular CODE1 */\nint x;\n'): errs.append('a host file with a region marker is accepted')
    if host_text('/* @modular CODE1 CODE2 */\n') or host_text('int x; /* @host */\n'): errs.append('a file that is no host file is taken for one')
    return ['fragments selftest: ' + e for e in errs]

def table():
    """{(prog, module): {n: (path, region)}} over all source files; SystemExit on a duplicate"""
    out = {}
    for f in source_files():
        for r in regions(f):
            if r.kind != 'fragment': continue
            for p, m, n in r.tags:
                d = out.setdefault((p, m), {})
                if n in d: raise SystemExit('%s:%d: fragment %s:%s:%d also in %s:%d' % (f, r.line, p, m, n, d[n][0], d[n][1].line))
                d[n] = (f, r)
    return out

def order(prog):
    out = []
    for l in open(os.path.join(ROOT, 'link', prog, 'order.txt')):
        l = l.split('#')[0].strip()
        if l:
            kind, name, *rest = l.split(None, 2); out.append((kind, name, rest[0] if rest else ''))
    return out

def listpath(prog, module): return os.path.join(ROOT, 'link', 'exact', prog, module + '.lst')

def list_text(prog, module, frs):
    return ('# fragments of %s %s in order (generated by tools/fragments.py lists from the markers; do not edit)\n' % (prog, module) +
            ''.join('%s %d\n' % (frs[n][0], n) for n in sorted(frs)))

def check(write=False, quiet=False):
    errs = selftest(); t = table(); want = {}
    for prog in PROGS:
        for kind, name, arg in order(prog):
            if kind not in ('c', 'asm'): continue
            frs = t.pop((prog, name), None)
            if not frs: errs.append('%s %s: no fragment' % (prog, name)); continue
            if sorted(frs) != list(range(1, len(frs) + 1)): errs.append('%s %s: fragments %s, not 1..%d' % (prog, name, sorted(frs), len(frs)))
            for n, (f, r) in frs.items():
                if lang(f) != ('asm' if kind == 'asm' else 'c'): errs.append('%s %s: fragment %d in %s (another language)' % (prog, name, n, f))
            want[listpath(prog, name)] = list_text(prog, name, frs)
    for (p, m) in t: errs.append('%s %s: fragments of a module that is not in link/%s/order.txt' % (p, m, p))
    stale = [f for f, s in want.items() if not os.path.exists(f) or read(f) != s]
    for prog in PROGS:
        d = os.path.join(ROOT, 'link', 'exact', prog)
        for f in sorted(os.listdir(d)) if os.path.isdir(d) else []:
            if os.path.join(d, f) not in want: stale.append(os.path.join(d, f))
    if write:
        for f in stale:
            if f in want:
                os.makedirs(os.path.dirname(f), exist_ok=True); open(f, 'w', newline='').write(want[f])
            else: os.remove(f)
        if stale and not quiet: print('fragments: %d lists written' % len(stale))
        stale = []
    for f in stale: errs.append('%s is not up to date (tools/fragments.py lists)' % rel(f))
    for e in errs[:40]: print('  error: ' + e)
    if not quiet or errs:
        print('fragments check: %s (%d modules, %d files, %d errors)' % ('OK' if not errs else 'FAILED', len(want), len(source_files()), len(errs)))
    return not errs

def module_pieces(prog, module):
    """[(path, text)] whose concatenation is the module's translation unit (from its fragment list)"""
    lst = listpath(prog, module)
    if not os.path.exists(lst): raise SystemExit('%s missing (tools/fragments.py lists)' % rel(lst))
    out = []
    for l in open(lst):
        l = l.split('#')[0].split()
        if not l: continue
        f, n = l[0], int(l[1])
        r = [r for r in regions(f) if r.kind == 'fragment' and (prog, module, n) in r.tags]
        if len(r) != 1: raise SystemExit('%s: fragment %d not in %s (tools/fragments.py check)' % (rel(lst), n, f))
        out.append((f, r[0].text))
    return out

def module_text(prog, module): return ''.join(t for f, t in module_pieces(prog, module))

def modular_text(prog, path):
    """the text the modular build compiles for the file: the regions of prog, those of the other program blanked"""
    out = []
    for r in regions(path):
        if prog in r.progs(): out.append(r.marker); out.append(r.text)
        else: out.append('\n' * (1 + len(r.lines)))
    return ''.join(out)

def fragment_text(path):
    """the file with its @modular regions blanked (line numbers kept): the text that belongs to the original modules"""
    return ''.join(r.marker + r.text if r.kind == 'fragment' else '\n' * (1 + len(r.lines)) for r in regions(path))

def file_progs(path): return set().union(*(r.progs() for r in regions(path)))

def file_modules(path, prog):
    """the modules of prog whose fragments the file holds, in the order they appear"""
    out = []
    for r in regions(path):
        for p, m, n in (r.tags if r.kind == 'fragment' else ()):
            if p == prog and m not in out: out.append(m)
    return out

def whole_module(path, prog):
    """the module if the file holds every fragment of one module of prog and nothing else of prog but @modular
    regions, else None"""
    mods = set(file_modules(path, prog))
    if len(mods) != 1: return None
    m = mods.pop(); frs = table().get((prog, m), {})
    return m if all(f == path for f, r in frs.values()) else None

if __name__ == '__main__':
    a = sys.argv[1:]
    if a == ['check']: sys.exit(0 if check() else 1)
    elif a == ['lists']: sys.exit(0 if check(write=True) else 1)
    elif len(a) == 3 and a[0] == 'text': sys.stdout.write(module_text(a[1], a[2]))
    elif len(a) == 3 and a[0] == 'modular': sys.stdout.write(modular_text(a[1], a[2]))
    else: print(__doc__); sys.exit(2)
