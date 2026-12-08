#!/usr/bin/env python3
"""Work list of phase 4 ("stand-ins out, natural C"; docs/REFACTOR.md): every construct phase 4 removes or rewrites,
per program, file, function and class, with the tests that cover the function, its branch review and its lane.

usage: tools/refactor/phase4work.py write             docs/refactor/phase4-work.csv (`make phase4-work`)
       tools/refactor/phase4work.py status [--probe | --no-probe]   what remains, from a fresh inventory (`make
                                                       phase4-status [PROBE=1 | PROBE=0]`; --probe first runs
                                                       tools/port/probe.py --no-write; by default it runs when
                                                       build/port/probe/diags.txt is absent or older than the sources,
                                                       --no-probe never: the total line says which)

docs/refactor/phase4-work.csv, one row per (prog, file, function, class), sorted by these four:
  prog      CODE1 / CODE2 / both: the programs of the region (tools/fragments.py) the construct lies in; a header of
            include/: the programs whose files include it (names.headers()); both when no program uses it
  file      repository-relative path (src/..., include/...)
  layer     from the path: core, platform, res, engine, game, app, thirdparty, include
  function  the C function the construct is in, "(file scope, before X)" / "(file scope)" outside one (the X of a
            file-scope mark is used for tests and review), or the symbol / macro / struct tag the class names below
  class     standin-view, standin-tie, standin-copy, standin-cast, standin-align, standin-dead, standin-struct,
            standin-other   STANDIN marks as tools/refactor/standins.py finds and classifies them (view, register tie,
                            copy chain, retyping cast macro, alignment, dead read, duplicate struct, other); the
                            inventory is taken in memory, docs/refactor/standins.csv is not rewritten
            multitype       a symbol declared with several types (or with a type of the file's own) x a file that declares
                            it: the rule of tools/refactor/decls.py multitype applied to the current sources in memory
                            (docs/refactor/multitype.csv is its last written state); the module:line items mapped
                            through the fragment lists to the files; function = the symbol (its new name)
            name-view       `#define NAME (*(type *)...)` / `#define NAME ((type *)...)` where NAME is a symbol of the
                            name databases (names/*.csv, new or original): an original object name made a view
            cross-object    `(char *)&X + 0x..` / `- n` address arithmetic from one object to another (not on a
                            #define line: those are name-view / standin-view)
            addr-cast       (lane 4.X5) a cast of an object's address to a pointer type, `(T *)&object` (any T, `void` too; any
                            number of `*`): the object is read or written as something its declaration does not say (a
                            word as two halves, a record as another record, a table as bytes).  One per cast in the
                            code; a macro whose text holds such a cast (directly or through another such macro) counts
                            at each of its uses, not at its #define - in the file that defines it, or in every file when
                            a header defines it.  Open wherever it lies (a cast class: scope_of rule 3)
            incomplete-array  an array of a struct type not defined at that point: from the gcc32 diagnostics of
                            build/port/probe/diags.txt (tools/port/probe.py) when present, otherwise by scanning: per
                            translation unit (the modular text of the file per program, headers followed through their
                            `#include "..."`), `struct T name[` with no `struct T {` before it
            packing         a struct defined outside a `#pragma pack(1)` region whose layout differs between byte
                            packing and natural alignment (a member off its alignment, or a size that is no multiple of
                            the largest member alignment; char 1, short 2, int / long / pointer / enum / float 4, double
                            8, typedefs, struct tags, #define numbers and enumeration constants of the sources
                            resolved: array bounds such as LEVEL_SECTIONS); a struct with a member of unknown
                            type counts too (the summary says how many); function = the tag (or the typedef name)
            open-flags      the numeric Watcom open() / creat() constants of include/pfcodes.h and every use of them, while
                            one of them is defined as a number (none once they stand for the C library's names, pf_open.h)
            inline-pragma   `#pragma aux NAME = ...` (inline machine code or assembler); function = NAME
            absolute-address  0xa0000 / 0x46c / 0x4006c literals (DOS real-mode addresses; any leading 0s, U/L suffix)
                            and the segment 0xa000) << 4, in C files and headers (not the assembler files); a
                            `#define NAME 0xa0000` is a number (16.16 distances), not counted
            ptr-int         pointer / integer casts of different size and int <-> pointer conversions in the gcc64
                            configuration of build/port/probe/diags.txt (classes ptr-int-size, ptr-int-conv; one per
                            source line); no rows when the diagnostics are absent
            libc-decl       the sources' own declaration of a C library function (LIBC below)
            dos-construct   __far, __interrupt, int386(x), _dos_*, inp / outp / inpw / outpw, union REGS / struct SREGS,
                            #include <dos.h> / <i86.h> / <conio.h> / <direct.h> / <io.h>
  count     occurrences (marks, declaration items, lines, macros, structs)
  tests     the tests of tests/manifest.txt whose `covers:` lines name the function (coverage.targets), space-separated
  review    tools/refactor/phase4check.py review_status()[(prog, original name)] when that exists, otherwise `recorded`
            when a file under tests/ holds `branch-review: NAME` (new or original name), else empty
  scope     (lane 4.X1; docs/refactor/phase4-rules.md section 8, "Platform code by design")  `open`: phase 4 work
            that is left; `dos`: a construct of the DOS backend that stays as long as DOS is a target (scope_of rule 1);
            `cref`: a DOS device access in the C reference of an assembler routine (rule 2: not open for the DOS
            target, but work of phase 5 - on a new target the C reference is the implementation).  The exit number
            of phase 4 is the `open` count; `status` prints the three and checks the rule's premises (scope_check)
  lane      lane_of(row, lanes) over docs/refactor/phase4-lanes.csv (lane,classes,files,functions,prereq,note; classes
            space-separated or `*`, files fnmatch globs (empty: any), functions names (empty: any)): the first match
Comments and string literals are not scanned (the literals of a #pragma line are).  The output is deterministic."""
import sys, os, re, csv, io, glob, json, time, fnmatch, runpy, subprocess, collections
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, HERE)
import names as N, fragments
D = os.path.join(ROOT, 'docs', 'refactor')
OUT = os.path.join(D, 'phase4-work.csv'); LANES = os.path.join(D, 'phase4-lanes.csv')
DIAGS = os.path.join(ROOT, 'build', 'port', 'probe', 'diags.txt')
COLS = ['prog', 'file', 'layer', 'function', 'class', 'count', 'tests', 'review', 'lane', 'scope']
STANDIN = {'view': 'standin-view', 'register tie': 'standin-tie', 'copy chain': 'standin-copy', 'retyping cast macro': 'standin-cast',
           'alignment': 'standin-align', 'dead read': 'standin-dead', 'duplicate struct': 'standin-struct', 'other': 'standin-other'}
CLASSES = list(STANDIN.values()) + ['multitype', 'name-view', 'cross-object', 'addr-cast', 'incomplete-array', 'packing', 'open-flags',
                                    'inline-pragma', 'absolute-address', 'ptr-int', 'libc-decl', 'dos-construct']
LAYERS = ['core', 'platform', 'res', 'engine', 'game', 'app', 'thirdparty', 'include']
LIBC = ('memset memcpy memmove memcmp memchr strlen strcpy strncpy strcat strncat strcmp strncmp strchr strrchr strstr strupr '
        'stricmp strdup sprintf printf fprintf vsprintf sscanf atoi atol itoa ltoa read write open close lseek tell filelength '
        'creat unlink remove rename access malloc free calloc realloc exit abort rand srand getenv fopen fclose fread fwrite '
        'fseek ftell fgets fputs fputc fgetc fflush puts putchar getch kbhit time clock qsort abs labs toupper tolower '
        'setjmp longjmp signal atexit _exit').split()
RX = {
    'name-view': re.compile(r'^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+\([ \t]*(?:\*[ \t]*)?\((?:const\s+|volatile\s+)*(?:struct\s+|union\s+)?\w+(?:\s+\w+)*\s*\*', re.M),
    'cross-object': re.compile(r'\(\s*(?:(?:un)?signed\s+)?char\s*\*\s*\)\s*&\s*\w+(?:\s*(?:\.|->)\s*\w+|\s*\[[^\]]*\])*\s*[-+]\s*(?:0x[0-9a-fA-F]+|\d+)'),
    'addr-cast': re.compile(r'\(\s*(?:(?:const|volatile|unsigned|signed|struct|union|enum)\s+)*[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)*\s*\*+\s*\)\s*&\s*[A-Za-z_(]'),
    'inline-pragma': re.compile(r'^[ \t]*#[ \t]*pragma[ \t]+aux[ \t]+(\w+)[ \t]*=', re.M),
    'absolute-address': re.compile(r'\b0[xX]0*(?:[aA]0000|46[cC]|4006[cC])[uUlL]*\b|\b0[xX][aA]000[uUlL]*\s*\)\s*<<\s*4'),
    'libc-decl': re.compile(r'(?:^|[;{}])[ \t]*(?:extern\s+)?(?:(?:const|unsigned|signed|struct\s+\w+|volatile)\s+)*(?!return\b|else\b|case\b|goto\b)'
                            r'[A-Za-z_]\w*[\s*]+\**\s*(?:__\w+\s+)?(%s)\s*\(' % '|'.join(LIBC), re.M),
    'dos-construct': re.compile(r'\b__far\b|\b__interrupt\b|\bint386x?\s*\(|\b_dos_\w+|\b(?:inp|outp|inpw|outpw)\s*\(|\bunion\s+REGS\b|\bstruct\s+SREGS\b'
                                r'|#[ \t]*include[ \t]*<(?:dos|i86|conio|direct|io)\.h>'),
}

# ---- platform code by design (lane 4.X1; docs/refactor/phase4-rules.md section 8) ---------------------------------
DOS_CLASSES = ('dos-construct', 'inline-pragma', 'absolute-address', 'ptr-int')   # what a DOS backend consists of
DOS_DIRS = ('src/platform/dos/', 'src/thirdparty/ail/')     # the DOS backend; the DOS sound library (transcribed AIL)
DOS_HEADERS = ('include/pf_dos.h', 'include/c1pfdos.h', 'include/c2pfdos.h')
# lane 5.S (owner's approval of 2026-12-07): the VGA code of the platform - the mode-X C code (pf_video_* on the VGA
# register interface: port I/O to the VGA, the video window at 0xA0000, BIOS int 10h video calls, cli / sti around the
# CRTC writes) that the DOS build and the SDL machine / direct builds (on the VGA model) both link.  Platform code by
# design like the DOS backend (scope `dos`); it may hold nothing else of DOS (VIDEO_FORBIDDEN, checked by scope_check)
VIDEO_DIRS = ('src/platform/video/',)
VIDEO_FORBIDDEN_CASES = [('int386(0x21, &r, &r);', 1), ('_dos_setvect(8, h);', 1), ('union REGS r;', 1), ('#include <dos.h>', 1),
                         ('void __interrupt h(void);', 1), ('"int 21h"', 1), ('"int 31h"', 1), ('"int 10h"', 0), ('outpw(0x3c4, m);', 0),
                         ('#include <conio.h>', 0), ('_disable(); _enable();', 0), ('p = (char *)0xa0000;', 0)]
PLATFORM_DIRS = DOS_DIRS + VIDEO_DIRS
VIDEO_FORBIDDEN = re.compile(r'\b__interrupt\b|\bint386x?\s*\(|\bintdosx?\s*\(|\b_dos_\w+|\bunion\s+REGS\b|\bstruct\s+SREGS\b'
                             r'|#[ \t]*include[ \t]*<(?:dos|direct|io)\.h>|\bint\s+2[0-9a-fA-F]h\b|\bint\s+3[13]h\b')
#   a DOS header may be included by the DOS backend and by the fake backend (which defines the same symbols for the
#   tests under DOS) only: scope_check lists every other includer as an error.  The AIL headers (c1ail.h, c2ail.h) are
#   NOT among them: engine, res and core files include them, so their __far prototypes are open (pf_audio.h, phase 5)
CREF_CLASSES = ('dos-construct', 'absolute-address')

def cref_files():
    """the C references of assembler routines: the `cref` lines of link/modular/<PROG>/order.txt (linked with IMPL=c only)"""
    out = set()
    for P in N.PROGS:
        for l in open(os.path.join(ROOT, 'link', 'modular', P, 'order.txt')):
            w = l.split('#')[0].split()
            if len(w) >= 3 and w[0] == 'cref': out.add(w[2])
    return out

def scope_of(f, cls, crefs):
    """'dos', 'cref' or 'open' for a mark of class cls in file f:
    1. dos   a class of DOS_CLASSES in a file of the DOS backend (src/platform/dos/), of the DOS sound library
             (src/thirdparty/ail/), of the platform's VGA code (src/platform/video/, lane 5.S) or in a header only the
             backends include (DOS_HEADERS; scope_check): the code that IS the
             DOS platform - interrupt handlers, DPMI and BIOS calls, VGA registers, the driver callbacks, 32-bit
             pointer arithmetic on real-mode addresses.  It stays while DOS is a target and is never built elsewhere.
    2. cref  port access / video memory addresses (CREF_CLASSES) in the C reference of an assembler routine outside
             the DOS backend (a `cref` line of order.txt under src/engine): the twin of a DOS fast path, compared with
             it on the emulated VGA (make cref).  Not open for phase 4; listed, because a new target needs it drawn
             through the video interface (phase 5).
    3. open  everything else - every stand-in, view and cast class anywhere, the own C library declarations and the
             incomplete arrays anywhere (they concern every compiler, Open Watcom 2 on DOS included), and every DOS
             construct above the platform interface (game, engine, res, app, core and the headers they include)"""
    if cls in DOS_CLASSES and (f.startswith(PLATFORM_DIRS) or f in DOS_HEADERS): return 'dos'
    if cls in CREF_CLASSES and f in crefs and not f.startswith(PLATFORM_DIRS): return 'cref'
    return 'open'

def scope_check():
    """[problems] with the premises of scope_of (the self-check; `status` prints them and exits 1): a DOS header is
    included only by files of the DOS backend, the fake backend or another DOS header; the rule's own cases (a mark above the interface is open whatever its class; a stand-in is open
    everywhere; a cref mark is not `dos`; an address cast is open everywhere), and the self-check of the class addr-cast (addr_cast_check)"""
    errs = []
    for f in c_files():
        if f in DOS_HEADERS: continue
        try: txt = open(os.path.join(ROOT, f), encoding='latin-1').read()
        except OSError: continue
        for m in re.finditer(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', txt, re.M):
            h = 'include/' + m.group(1)
            if h not in DOS_HEADERS: continue
            if not f.startswith(DOS_DIRS + ('src/platform/fake/',)): errs.append('%s includes the DOS backend header %s: its marks are not "by design" while code above the platform interface sees them' % (f, h))
        if f.startswith(VIDEO_DIRS):             # lane 5.S: the VGA code holds no other DOS service
            for m in VIDEO_FORBIDDEN.finditer(blank(txt)): errs.append('%s: %s is no VGA code (src/platform/video holds the VGA register interface only)' % (f, m.group(0)))
    crefs = {'src/engine/gfx/misc.c', 'src/platform/video/vga_modex.c'}
    cases = [(('src/platform/dos/irq.c', 'dos-construct'), 'dos'), (('src/platform/dos/mem.c', 'ptr-int'), 'dos'),
             (('src/platform/dos/file.c', 'libc-decl'), 'open'), (('src/platform/dos/mouse.c', 'standin-tie'), 'open'),
             (('src/engine/core/sys.c', 'dos-construct'), 'open'), (('src/game/ui/menu.c', 'inline-pragma'), 'open'),
             (('src/engine/gfx/misc.c', 'absolute-address'), 'cref'), (('src/engine/gfx/misc.c', 'ptr-int'), 'open'),
             (('src/platform/video/vga_modex.c', 'dos-construct'), 'dos'), (('include/c2pf.h', 'dos-construct'), 'open'),
             (('src/platform/video/vga_modex.c', 'inline-pragma'), 'dos'), (('src/platform/video/vga_modex.c', 'standin-view'), 'open'),
             (('src/platform/video/vga_modex.c', 'libc-decl'), 'open'), (('src/platform/video/x.c', 'absolute-address'), 'dos'),   # lane 5.S
             (('include/pf_dos.h', 'dos-construct'), 'dos'), (('include/c2ail.h', 'dos-construct'), 'open'), (('src/platform/fake/irq_c2.c', 'dos-construct'), 'open'),
             (('src/engine/view/raycast.c', 'dos-construct'), 'open'),        # not in this crefs set: open
             (('src/game/party/move.c', 'addr-cast'), 'open'), (('src/platform/dos/mem.c', 'addr-cast'), 'open')]   # lane 4.X5: a cast class is open everywhere
    for t, want in VIDEO_FORBIDDEN_CASES:
        if len(VIDEO_FORBIDDEN.findall(t)) != want: errs.append('scope rule self-check: VIDEO_FORBIDDEN finds %d in %r, expected %d' % (len(VIDEO_FORBIDDEN.findall(t)), t, want))
    for (f, c), want in cases:
        got = scope_of(f, c, crefs)
        if got != want: errs.append('scope rule self-check: %s %s is %s, expected %s' % (f, c, got, want))
    return errs + addr_cast_check()

DEFINE = re.compile(r'^[ \t]*#[ \t]*define[ \t]+(\w+)((?:[^\n\\]|\\\n|\\)*)', re.M)
PPLINE = re.compile(r'^[ \t]*#(?:[^\n\\]|\\\n|\\)*', re.M)

def addr_cast_macros(codes):
    """{macro name: {files that define it}} of the macros whose text holds an address cast, directly or through another
    such macro (codes: {file: text without comments and literals})"""
    defs = [(f, m.group(1), m.group(2)) for f, c in codes.items() for m in DEFINE.finditer(c)]
    out = {}
    for f, n, body in defs:
        if RX['addr-cast'].search(body): out.setdefault(n, set()).add(f)
    while True:
        more = [(f, n) for f, n, body in defs if f not in out.get(n, ()) and any(
            t in out and (f in out[t] or any(h.startswith('include/') for h in out[t])) for t in re.findall(r'[A-Za-z_]\w*', body))]
        if not more: return out
        for f, n in more: out.setdefault(n, set()).add(f)

def addr_casts(f, code, macros):
    """[offset] of the address casts of file f (code: its text without comments and literals): each `(T *)&object`
    outside a preprocessor line, and each use outside a preprocessor line of a macro of `macros` (addr_cast_macros)
    that f defines or a header defines"""
    pp = [(m.start(), m.end()) for m in PPLINE.finditer(code)]
    inpp = lambda o: any(a <= o < b for a, b in pp)
    out = [m.start() for m in RX['addr-cast'].finditer(code) if not inpp(m.start())]
    for m in re.finditer(r'[A-Za-z_]\w*', code):
        fs = macros.get(m.group(0))
        if fs and (f in fs or any(h.startswith('include/') for h in fs)) and not inpp(m.start()): out.append(m.start())
    return sorted(out)

def addr_cast_check():
    """[problems]: the self-check of the class addr-cast (run by `status` with scope_check): fixed texts with the number
    of casts they hold - the forms that must count and the look-alikes that must not"""
    cases = [('x = *(short *)&g_pos;', 1), ('p = (struct map_cell *)&g->map[k];', 1), ('q = (unsigned char **)&ptr;', 1),
             ('f((void *)&r, (volatile unsigned char *)&g_flag);', 2), ('lo = *(unsigned short *)&(m)->pos;', 1),
             ('n = (a * b) & c;', 0), ('y = (int)&x;', 0), ('z = (struct T *)p;', 0), ('w = (char *)buf + 2;', 0), ('if ((a) && b) c = &d;', 0),
             ('#define V(k) (*(short *)&tbl[k])\nint f(void) { return V(1) + V(2); }', 2),                     # the uses, not the #define
             ('#define V(k) (*(short *)&tbl[k])\n#define W(k) (V(k) + 1)\nint f(void) { return W(1); }\n#undef V', 1),   # through another macro
             ('#define N 3\nint f(void) { return N; }', 0)]
    errs = []
    for text, want in cases:
        code = blank(text); got = len(addr_casts('src/x.c', code, addr_cast_macros({'src/x.c': code})))
        if got != want: errs.append('addr-cast self-check: %r counts %d, expected %d' % (text, got, want))
    hm = addr_cast_macros({'include/h.h': blank('#define HV(m) (*(int *)&(m)->x)'), 'src/a.c': blank('#define LV (*(char *)&g)')})
    if len(addr_casts('src/b.c', blank('int f(void) { return HV(p) + LV; }'), hm)) != 1: errs.append('addr-cast self-check: a header macro counts in every file, a file\'s macro in that file only')
    return errs

def rel(p): return os.path.relpath(p, ROOT)
def layer(f): return 'include' if f.startswith('include/') else f.split('/')[1] if f.startswith('src/') else '?'
def c_files():
    return [f for f in fragments.source_files() if f.endswith('.c')] + sorted(rel(p) for p in glob.glob(os.path.join(ROOT, 'include', '*.h')))

def blank(s):
    """the C text with comments and literals (not those of #pragma lines) as blanks, line breaks kept"""
    return ''.join(s[a:b] if k == 'code' else re.sub(r'[^\n]', ' ', s[a:b]) for k, a, b in N.segments(s, 'c'))

class Src:
    """one C file / header: its text, the text without comments and literals, functions and programs per line"""
    _hdr = None
    def __init__(self, f):
        self.f = f; self.s = N.read(os.path.join(ROOT, f)); s = self.s
        self.code = blank(s)
        self.starts = [0] + [m.end() for m in re.finditer('\n', s)]
        self.funcs = []; depth = 0; last = ''; seg = 0          # (offset, name): a function body starts / ends ('')
        for m in re.finditer(r'[A-Za-z_]\w*(?=\s*\()|[{};]', self.code):
            t = m.group(0)
            if t == '{':
                if depth == 0:
                    head = self.code[seg:m.start()]
                    fn = last if not re.search(r'\b(struct|union|enum)\s*\w*\s*$|=\s*$', head) else None
                    self.funcs.append((m.start(), fn or ''))
                depth += 1
            elif t == '}':
                depth = max(depth - 1, 0)
                if depth == 0: self.funcs.append((m.end(), '')); seg = m.end()
            elif t == ';':
                if depth == 0: seg = m.end()
            elif depth == 0: last = t
        if f.startswith('src/'):
            self.regs = [(r.line, r.line + len(r.lines), r.progs()) for r in fragments.regions(f)]
        else:
            if Src._hdr is None: Src._hdr = N.headers()
            self.hprogs = Src._hdr.get(os.path.basename(f), set())
    def line(self, o): return self.s.count('\n', 0, o) + 1
    def offset(self, line): return self.starts[min(max(line, 1), len(self.starts)) - 1]
    def func(self, o):
        r = ''
        for p, n in self.funcs:
            if p <= o: r = n
            else: break
        if r: return r
        nxt = [n for p, n in self.funcs if p > o and n]
        return '(file scope' + (', before %s)' % nxt[0] if nxt else ')')
    def prog(self, line):
        if self.f.startswith('src/'):
            ps = next((p for a, b, p in self.regs if a <= line <= b), set())
        else: ps = self.hprogs
        return next(iter(ps)) if len(ps) == 1 else 'both'

def standin_rows():
    """the rows of tools/refactor/standins.py, run in memory (its CSV write goes to a buffer)"""
    def fake_open(path, mode='r', *a, **k):
        if 'w' in mode and os.path.abspath(path) == os.path.join(D, 'standins.csv'): return io.StringIO()
        return open(path, mode, *a, **k)
    out = io.StringIO(); old = sys.stdout; sys.stdout = out
    try: g = runpy.run_path(os.path.join(HERE, 'standins.py'), init_globals={'open': fake_open})
    finally: sys.stdout = old
    return g['rows']

def multitype_rows(srcs):
    """[(prog, file, symbol, line)]: the declarations of the symbols decls.py multitype lists, mapped to the files"""
    pieces = {}
    def where(prog, mod, ln):
        if (prog, mod) not in pieces:
            lst = fragments.listpath(prog, mod); acc = []
            if os.path.exists(lst):
                for l in open(lst):
                    w = l.split('#')[0].split()
                    if not w: continue
                    r = [r for r in fragments.regions(w[0]) if r.kind == 'fragment' and (prog, mod, int(w[1])) in r.tags]
                    if r: acc.append((w[0], r[0].line, len(r[0].lines)))
            pieces[prog, mod] = acc
        k = ln
        for f, mline, n in pieces[prog, mod]:
            if k <= n: return f, mline + k
            k -= n
        return None, None
    import decls                                            # the current declarations (decls.py multitype, in memory)
    out = []; new = {p: {r['original']: r['new'] for r in N.load(p) if r['new']} for p in N.PROGS}
    for prog in N.PROGS:
        inv = decls.inventory(prog); d = decls.db(prog); sk = decls.skip().get(prog, set())
        for nm in sorted(inv):
            if nm not in d: continue
            tys = inv[nm]; one = next(iter(tys)) if len(tys) == 1 else None
            filetype = one is not None and d[nm]['kind'] in ('func', 'asm', 'data', 'bss', 'label') and (   # decls.py multitype's rule
                any(t not in decls.HEADER_TAGS for t in re.findall(r'\b(?:struct|union|enum)\s+(\w+)', one)))
            if not (len(tys) > 1 or nm in sk or filetype): continue
            for ty, items in sorted(tys.items()):
                for f, ln, k in sorted(set(items)):
                    if f.startswith('module:'): g, l2 = where(prog, f[7:], ln)
                    else: g, l2 = f, ln
                    out.append((prog, g or '(module %s)' % f[7:], new[prog].get(nm, nm), l2))
    return out

def diag_lines(compilers, classes):
    """{(file, line, msg)} of build/port/probe/diags.txt for the compilers and probe classes; None without the file"""
    if not os.path.exists(DIAGS): return None
    out = set()
    for l in open(DIAGS, errors='replace'):
        w = l.rstrip('\n').split(' ', 5)
        if len(w) < 6 or w[0] not in compilers: continue
        cls, _, msg = w[5].partition(': ')
        if cls not in classes: continue
        base, _, ln = w[4].rpartition(':')
        f = w[2] if base == os.path.basename(w[2]) else 'include/' + base if os.path.exists(os.path.join(ROOT, 'include', base)) else None
        if f is None:
            c = os.path.join(os.path.dirname(w[2]), base); f = c if os.path.exists(os.path.join(ROOT, c)) else None
        if f: out.add((f, int(ln), msg))
    return out

def struct_defs(code):
    """[(offset, tag, body)] of the struct definitions in code (typedef struct { } NAME: the typedef name)"""
    out = []
    for m in re.finditer(r'\bstruct\s+(\w*)\s*\{', code):
        i = m.end(); d = 1
        while i < len(code) and d:
            d += {'{': 1, '}': -1}.get(code[i], 0); i += 1
        tag = m.group(1)
        if not tag:
            t = re.match(r'\s*(\w+)', code[i:]); tag = t.group(1) if t and re.search(r'\btypedef\s+$', code[max(0, m.start() - 20):m.start()]) else '(anonymous)'
        out.append((m.start(), tag, code[m.end():i - 1]))
    return out

BASE = {'char': (1, 1), 'short': (2, 2), 'int': (4, 4), 'long': (4, 4), 'unsigned': (4, 4), 'signed': (4, 4), 'float': (4, 4), 'double': (8, 8)}
TYPE = re.compile(r'\s*(?:(?:const|volatile)\s+)*((?:struct|union|enum)\s+\w+|(?:(?:unsigned|signed|short|long|char|int|float|double|void)\b\s*)+|\w+)(.*)$', re.S)
def base_size(ty, types, tags):
    w = ty.split()
    if w[0] in ('struct', 'union'): return tags.get(w[1])
    if w[0] == 'enum': return (4, 4)
    if w[0] in BASE or w[0] == 'void': return None if w == ['void'] else BASE['char'] if 'char' in w else BASE['short'] if 'short' in w else BASE['double'] if 'double' in w else (4, 4)
    return types.get(w[0])

def split_top(s, sep):
    out = []; d = 0; cur = ''
    for ch in s:
        d += (ch in '([') - (ch in ')]')
        if ch == sep and d == 0: out.append(cur); cur = ''
        else: cur += ch
    return out + [cur]

P32_BASIC = {'char': 'char', 'uchar': 'unsigned char', 'short': 'short', 'ushort': 'unsigned short', 'int': 'int', 'void': 'void'}
def p32_plain(d):
    """lane 5.U: a declaration with include/p32.h's slot macros as the plain C they are for the original compilers"""
    d = re.sub(r'\bP32T\(\s*(\w+)\s*\)', lambda m: P32_BASIC.get(m.group(1), m.group(1)) + ' *', d)
    d = re.sub(r'\bP32S\(\s*(\w+)\s*\)', r'struct \1 *', d)
    d = re.sub(r'\bP32SP\(\s*(\w+)\s*\)', r'struct \1 **', d)
    d = re.sub(r'\bP32_FN\(\s*([^,]+?)\s*,\s*([^,]+?)\s*,\s*(\([^)]*\))\s*,\s*\w+\s*\)', r'\2 (*\1) \3', d)
    return re.sub(r'\*\s+(?=\*)', '*', d)

def layout_of(body, types, tags, macros):
    """('changes' | 'same', (size, alignment)) for a struct body, byte packing against natural alignment; 'unknown'"""
    off = 0; amax = 1; bad = False; unit = None                        # unit: the open bit-field unit (size, bits used)
    if '{' in body: return 'unknown'
    for d in split_top(body, ';'):
        if not d.strip(): continue
        d = p32_plain(d)
        m = TYPE.match(d)
        if not m: return 'unknown'
        size = base_size(m.group(1), types, tags)
        for dcl in split_top(m.group(2), ','):
            bw = re.search(r':\s*(\w+)\s*$', dcl); dcl = dcl[:bw.start()] if bw else dcl
            dm = re.match(r'\s*(\**)\s*(\(\s*\*+\s*\w*\s*(?:\[[^\]]*\]\s*)*\)\s*\(.*\)|\w+)?\s*((?:\[[^\]]*\]\s*)*)$', dcl, re.S)
            if not dm: return 'unknown'
            sz = (4, 4) if dm.group(1) or (dm.group(2) or '').startswith('(') else size
            if sz is None: return 'unknown'
            n = 1
            for e in re.findall(r'\[([^\]]*)\]', dm.group(3)):
                e = re.sub(r'[A-Za-z_]\w*', lambda x: macros.get(x.group(0), x.group(0)), e)
                if not e.strip(): n = 0; continue
                if not re.fullmatch(r'[\s0-9a-fA-FxX+*()/-]+', e): return 'unknown'
                try: n *= int(eval(e, {}))
                except Exception: return 'unknown'
            s, a = sz
            if bw:
                w = int(bw.group(1), 0) if re.fullmatch(r'\d+|0x[0-9a-fA-F]+', bw.group(1)) else 8 * s
                if unit and unit[0] == s and unit[1] + w <= 8 * s: unit = (s, unit[1] + w); continue
                unit = (s, w)
            else: unit = None
            if off % a: bad = True
            off += s * n; amax = max(amax, a)
    return ('changes' if bad or off % amax else 'same'), (off, amax)

def pack_regions(code):
    """[(start, end)] of the #pragma pack(1) regions"""
    out = []; on = None
    for m in re.finditer(r'^[ \t]*#[ \t]*pragma[ \t]+pack[ \t]*\(([^)]*)\)', code, re.M):
        a = m.group(1).replace(' ', '')
        if a in ('1', 'push,1'):
            if on is None: on = m.start()
        elif on is not None: out.append((on, m.start())); on = None
    if on is not None: out.append((on, len(code)))
    return out

def incomplete_scan(srcs):
    """[(file, offset, array)] of `struct T name[` before any `struct T {` in its translation unit (regex fallback)"""
    deftags = lambda code: set(re.findall(r'\bstruct\s+(\w+)\s*\{', code))
    hdr = {}
    def htags(h, seen):                                     # tags a header defines, with its own includes
        if h in seen or not os.path.exists(os.path.join(ROOT, 'include', h)): return set()
        seen.add(h); s = srcs.get('include/' + h) or Src('include/' + h)
        return deftags(s.code) | set().union(set(), *(htags(i, seen) for i in N.includes(s.s)))
    out = set()
    def scan(f, code, raw):                                 # raw: the text with its literals (the include names)
        tags = set()
        ev = sorted([(m.start(), 'i', m.group(1)) for m in re.finditer(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', raw, re.M)] +
                    [(m.start(), 'd', m.group(1)) for m in re.finditer(r'\bstruct\s+(\w+)\s*\{', code)] +
                    [(m.start(), 'a', (m.group(1), m.group(2))) for m in re.finditer(r'\bstruct\s+(\w+)\s+(\w+)\s*\[', code)])
        for o, k, v in ev:
            if k == 'i': tags |= hdr.setdefault(v, htags(v, set()))
            elif k == 'd': tags.add(v)
            elif v[0] not in tags: out.add((f, o, v[1]))
    for f, s in srcs.items():
        if f.startswith('include/'):
            scan(f, s.code, s.s)
        else:
            for p in sorted(fragments.file_progs(f)):
                t = fragments.modular_text(p, f)
                scan(f, blank(t), t)
    return sorted(out)

def inventory():
    """{(prog, file, function, class): count} and notes (what the heuristics saw)"""
    inv = collections.Counter(); notes = {}
    srcs = {f: Src(f) for f in c_files()}
    def add(f, o, cls, fn=None, n=1, line=None):
        s = srcs.get(f)
        if s is None: inv['both', f, fn or '(file)', cls] += n; return
        ln = line or s.line(o); o = s.offset(ln) if o is None else o
        inv[s.prog(ln), f, fn or s.func(o), cls] += n
    for r in standin_rows():
        s = srcs.get(r['file']); ln = int(r['line'])
        p = s.prog(ln) if s else ('both' if r['file'].startswith('include/') else
                                  (lambda ps: next(iter(ps)) if len(ps) == 1 else 'both')(fragments.file_progs(r['file'])))
        inv[p, r['file'], r['function'], STANDIN[r['kind']]] += 1
    for prog, f, sym, ln in multitype_rows(srcs): inv[prog, f, sym, 'multitype'] += 1
    known = set()
    for p in N.PROGS:
        for r in N.load(p): known.add(r['original']); known.add(r['new'])
    types = {}; tags = {}; pk = collections.Counter()
    for f, s in srcs.items():                                # typedefs of basic types, for the packing check
        for m in re.finditer(r'\btypedef\s+((?:unsigned|signed|short|long|char|int)(?:\s+(?:unsigned|signed|short|long|char|int))*)\s+(\w+)\s*;', s.code):
            t = m.group(1).split(); types[m.group(2)] = BASE['char'] if 'char' in t else BASE['short'] if 'short' in t else (4, 4)
    macros = {m.group(1): m.group(2) for s in srcs.values() for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+\(?(0x[0-9a-fA-F]+|\d+)\)?[ \t]*$', s.code, re.M)}
    for s in srcs.values():                                 # enumeration constants (array bounds such as LEVEL_SECTIONS)
        for m in re.finditer(r'\benum\s*\w*\s*\{([^{}]*)\}', s.code):
            v = 0
            for item in m.group(1).split(','):
                im = re.match(r'\s*([A-Za-z_]\w*)\s*(?:=\s*(0x[0-9a-fA-F]+|-?\d+)\s*)?$', item)
                if not im: break
                if im.group(2): v = int(im.group(2), 0)
                macros.setdefault(im.group(1), str(v)); v += 1
    for _ in range(3):                                      # struct sizes, nested tags resolved over a few passes
        for f, s in sorted(srcs.items()):
            for o, tag, body in struct_defs(s.code):
                r = layout_of(body, types, tags, macros)
                if r != 'unknown': tags.setdefault(tag, (r[1][0], r[1][1]))
    numeric_open = any(re.search(r'^[ \t]*#[ \t]*define[ \t]+(?:OPEN_READ_BINARY|OPEN_RDWR_BINARY|CREATE_PERMISSIONS)[ \t]+\(?[ \t]*(?:0x[0-9a-fA-F]+|\d+)[ \t]*\)?[ \t]*$', x.code, re.M)
                       for x in srcs.values())
    amac = addr_cast_macros({f: s.code for f, s in srcs.items()})      # lane 4.X5
    for f, s in sorted(srcs.items()):
        c = s.code
        for m in RX['name-view'].finditer(c):
            if m.group(1) in known: add(f, m.start(), 'name-view', m.group(1))
        for k in ('cross-object', 'absolute-address', 'dos-construct'):
            for m in RX[k].finditer(c):
                ln = c[c.rfind('\n', 0, m.start()) + 1:c.find('\n', m.start())]
                if k == 'cross-object' and re.match(r'\s*#\s*define\b', ln): continue      # a view macro: name-view
                if k == 'absolute-address' and re.match(r'\s*#\s*define\s+\w+\s+0[xX]\w+\s*$', ln): continue   # a number (16.16)
                add(f, m.start(), k)
        for m in RX['inline-pragma'].finditer(c): add(f, m.start(), 'inline-pragma', m.group(1))
        for o in addr_casts(f, c, amac): add(f, o, 'addr-cast')
        for m in RX['libc-decl'].finditer(c):
            st = c.rfind("\n", 0, m.start(1)) + 1
            if not c[st:m.start(1)].lstrip().startswith("#"): add(f, m.start(1), "libc-decl")
        if numeric_open:                                     # only while the modes are Watcom's numbers (lane 4.T0: the
            for m in re.finditer(r'\b(OPEN_READ_BINARY|OPEN_RDWR_BINARY|CREATE_PERMISSIONS)\b', c):   # library's names, pf_open.h)
                add(f, m.start(), 'open-flags', m.group(1) if f in ('include/pfcodes.h', 'include/pf_open.h') else None)
        packed = pack_regions(c)
        for o, tag, body in struct_defs(c):
            if any(a <= o < b for a, b in packed): pk['packed'] += 1; continue
            r = layout_of(body, types, tags, macros); r = r if r == 'unknown' else r[0]; pk[r] += 1
            if r != 'same': add(f, o, 'packing', tag)
    d = diag_lines(('gcc32',), ('incomplete-array',))
    if d is None:
        notes['incomplete-array'] = 'regex scan (no build/port/probe/diags.txt)'
        for f, o, arr in incomplete_scan(srcs):
            s = srcs[f]; ln = s.code.count('\n', 0, o) + 1; add(f, None, 'incomplete-array', arr, line=ln)
    else:
        notes['incomplete-array'] = 'gcc32 diagnostics of build/port/probe/diags.txt'
        for f, ln, msg in sorted({(f, ln) + ('',) for f, ln, msg in d}):
            m = re.search(r'struct\s+\w+\s+(\w+)\s*\[', srcs[f].s.split('\n')[ln - 1]) if f in srcs else None
            add(f, None, 'incomplete-array', m.group(1) if m else None, line=ln)
    d = diag_lines(('gcc64',), ('ptr-int-size', 'ptr-int-conv'))
    notes['ptr-int'] = 'gcc64 diagnostics of build/port/probe/diags.txt' if d is not None else 'no rows: build/port/probe/diags.txt absent'
    for f, ln in sorted({(f, ln) for f, ln, msg in d or ()}): add(f, None, 'ptr-int', line=ln)
    notes['packing'] = 'structs outside pack(1): %d change layout, %d with a member of unknown size (counted), %d same; %d inside pack(1)' % (
        pk['changes'], pk['unknown'], pk['same'], pk['packed'])
    return inv, notes

def load_lanes():
    if not os.path.exists(LANES): return []
    return list(csv.DictReader(open(LANES, newline='')))

def lane_of(row, lanes):
    """the lane of a work row (dict with class, file, function): the first line of docs/refactor/phase4-lanes.csv whose
    classes (space-separated or *), files (fnmatch globs; empty: any) and functions (empty: any; `area=GLOB` matches
    the symbol's area column of names/*.csv, e.g. area=engine:gfx*) all match; '' if none"""
    for l in lanes:
        cl = (l.get('classes') or '*').split(); fs = (l.get('files') or '').split(); fn = (l.get('functions') or '').split()
        if '*' not in cl and row['class'] not in cl: continue
        if fs and not any(fnmatch.fnmatchcase(row['file'], g) for g in fs): continue
        if fn and not any(fnmatch.fnmatchcase(row.get('area', ''), x[5:]) if x.startswith('area=') else x in (row['function'], row.get('original')) for x in fn): continue
        return l.get('lane', '')
    return ''

def key_name(fn):
    m = re.fullmatch(r'\(file scope, before (\w+)\)', fn)
    return m.group(1) if m else fn

def reviews():
    """{(prog, original name): status}, from phase4check.review_status() or the `branch-review:` lines of tests/"""
    try:
        import phase4check
        if hasattr(phase4check, 'review_status'): return phase4check.review_status(), True
    except ImportError: pass
    out = {}; orig = {p: {r['new']: r['original'] for r in N.load(p) if r['new']} for p in N.PROGS}
    for dp, dn, fn in os.walk(os.path.join(ROOT, 'tests')):
        dn.sort()
        for f in sorted(fn):
            try: t = open(os.path.join(dp, f), encoding='latin-1').read()
            except OSError: continue
            for n in re.findall(r'branch-review:\s*(\w+)', t):
                for p in N.PROGS: out[p, orig[p].get(n, n)] = 'recorded'
    return out, False

def write():
    t0 = time.time(); inv, notes = inventory()
    import testrun, coverage
    orig = {p: {r['new']: r['original'] for r in N.load(p) if r['new']} for p in N.PROGS}
    alln = {p: {r['original'] for r in N.load(p)} for p in N.PROGS}
    areas = {(p, r['original']): r.get('area', '') for p in N.PROGS for r in N.load(p)}
    tests = collections.defaultdict(set)
    for t in testrun.manifest():
        for p in t.progs:
            P = testrun.PDIR[p]
            for n in coverage.targets(t, P, alln[P]): tests[P, n].add(t.name)
    rev, _ = reviews(); lanes = load_lanes(); rows = []; crefs = cref_files()
    for (prog, f, fn, cls), n in sorted(inv.items()):
        ps = N.PROGS if prog == 'both' else (prog,); k = key_name(fn)
        on = {p: orig[p].get(k, k) for p in ps}
        ts = sorted(set().union(*(tests.get((p, on[p]), set()) for p in ps)))
        rv = [rev.get((p, on[p]), '') for p in ps]; rv = rv[0] if len(set(rv)) == 1 else ' '.join('%s:%s' % (p, v) for p, v in zip(ps, rv) if v)
        row = dict(prog=prog, file=f, layer=layer(f), function=fn, original=on[ps[0]], area=next((areas[p, on[p]] for p in ps if areas.get((p, on[p]))), ''), **{'class': cls})
        rows.append(dict(row, count=n, tests=' '.join(ts), review=rv, lane=lane_of(row, lanes), scope=scope_of(f, cls, crefs)))
    rows.sort(key=lambda r: (r['prog'], r['file'], r['function'], r['class']))
    with open(OUT, 'w', newline='') as h:
        w = csv.DictWriter(h, COLS, extrasaction='ignore', lineterminator='\n'); w.writeheader(); w.writerows(rows)
    c = collections.Counter()
    for r in rows: c[r['class']] += r['count']
    print('%s: %d rows in %.1f s' % (rel(OUT), len(rows), time.time() - t0))
    print('  ' + ', '.join('%s %d' % (k, c[k]) for k in CLASSES))
    sc = collections.Counter()
    for r in rows: sc[r['scope']] += r['count']
    print('  scope: open %d, dos (the DOS backend, by design) %d, cref (C references of DOS fast paths) %d' % (sc['open'], sc['dos'], sc['cref']))
    for k, v in sorted(notes.items()): print('  %s: %s' % (k, v))

def listfile(path):
    """[(prog, name, step)] of an allow-list style file: [CODE1:|CODE2:]NAME STEP TEST[,TEST...]  # comment"""
    out = []
    for l in open(path):
        w = l.split('#')[0].split()
        if not w: continue
        p, _, n = w[0].rpartition(':'); out.append((p or 'both', n, w[1] if len(w) > 1 else ''))
    return out

def probe_state():
    """'fresh', 'stale' or 'absent': build/port/probe/diags.txt against the newest file of src/, include/ and tools/port/
    (the sources it diagnoses and the probe's own headers and code)"""
    if not os.path.exists(DIAGS): return 'absent'
    t = os.path.getmtime(DIAGS)
    for top in ('src', 'include', os.path.join('tools', 'port')):
        for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
            if any(os.path.getmtime(os.path.join(dp, f)) > t for f in fn): return 'stale'
    return 'fresh'

def status(probe):
    """probe: True (PROBE=1) runs tools/port/probe.py first; None (default) runs it when its diagnostics are absent or
    older than the sources (probe_state), so that the totals always count the probe classes (ptr-int, and
    incomplete-array from the gcc32 diagnostics) and are comparable from run to run; False (PROBE=0) never - the
    total line then says what it does not count (lane 4.X3)"""
    t0 = time.time(); st = probe_state(); ran = False
    if probe or (probe is None and st != 'fresh'):
        r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'port', 'probe.py'), '--no-write'], capture_output=True, text=True)
        print('probe (tools/port/probe.py --no-write, %s): exit %d in %.0f s' % ('PROBE=1' if probe else 'diagnostics %s' % st, r.returncode, time.time() - t0))
        ran = True; st = probe_state()
    when = lambda: time.strftime('%Y-%m-%d %H:%M', time.localtime(os.path.getmtime(DIAGS))) if os.path.exists(DIAGS) else '?'
    probe_note = {'fresh': 'probe classes counted: build/port/probe/diags.txt %s' % ('written now' if ran else 'of ' + when()),
                  'stale': 'probe data STALE (older than the sources; PROBE=0): ptr-int / incomplete-array as of %s - not comparable' % when(),
                  'absent': 'NO probe data (PROBE=0): ptr-int not counted, incomplete-array by regex scan - not comparable'}[st]
    inv, notes = inventory()
    cls = collections.Counter(); lay = collections.defaultdict(collections.Counter); crefs = cref_files()
    scp = collections.defaultdict(collections.Counter); openf = collections.defaultdict(collections.Counter)
    for (p, f, fn, c), n in inv.items():
        cls[c] += n; lay[layer(f)][c] += n; sc = scope_of(f, c, crefs); scp[sc][c] += n
        if sc != 'dos': openf[sc, c][f] += n
    print('\nremaining marks per class (fresh inventory):')
    print('  ' + ', '.join('%s %d' % (k, cls[k]) for k in CLASSES if cls[k]) + '   total %d   (%s)' % (sum(cls.values()), probe_note))
    for k, v in sorted(notes.items()): print('  %s: %s' % (k, v))
    errs = scope_check()
    print('\nby scope (docs/refactor/phase4-rules.md section 8, "Platform code by design"; the exit number of phase 4 is OPEN):')
    for sc, what in (('open', 'OPEN'), ('cref', 'cref (C references of DOS fast paths: phase 5)'), ('dos', 'dos  (the DOS backend, by design)')):
        print('  %-52s %4d   %s' % (what, sum(scp[sc].values()), ', '.join('%s %d' % (k, scp[sc][k]) for k in CLASSES if scp[sc][k]) or '-'))
    for (sc, c), fs in sorted(openf.items(), key=lambda kv: (kv[0][0] != 'open', CLASSES.index(kv[0][1]))):
        print('  %-5s %-17s %s' % (sc, c, ', '.join('%s %d' % (f.replace('src/', '', 1), n) for f, n in sorted(fs.items()))))
    for e in errs: print('  SCOPE RULE BROKEN: ' + e)
    status.rc = 1 if errs else 0
    AB = {'multitype': 'multi', 'name-view': 'nview', 'cross-object': 'xobj', 'incomplete-array': 'incarr', 'packing': 'pack',
          'addr-cast': 'acast', 'open-flags': 'open', 'inline-pragma': 'pragma', 'absolute-address': 'abs', 'ptr-int': 'ptrint', 'libc-decl': 'libc',
          'dos-construct': 'dos'}
    ab = lambda c: AB.get(c, c.replace('standin-', 's-'))
    cs = [k for k in CLASSES if cls[k]]; wd = [max(len(ab(k)), 5) for k in cs]
    print('\nper layer x class:')
    print('  %-10s' % 'layer' + ''.join(' %*s' % (w, ab(k)) for w, k in zip(wd, cs)) + '  total')
    for l in LAYERS:
        print('  %-10s' % l + ''.join(' %*d' % (w, lay[l][k]) for w, k in zip(wd, cs)) + '  %5d' % sum(lay[l].values()))
    grep = 0
    for top in ('src', 'include'):
        for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
            for f in fn: grep += sum(1 for l in open(os.path.join(dp, f), encoding='latin-1') if 'STANDIN' in l)
    print('\nSTANDIN: %d lines (grep -c over src/ include/), %d marks (tools/refactor/standins.py)' % (grep, sum(cls[k] for k in STANDIN.values())))
    allow = os.path.join(ROOT, 'link', 'modular', 'allow.txt'); ph4 = sorted(glob.glob(os.path.join(ROOT, 'link', 'modular', 'phase4', '*.txt')))
    p4 = [e for f in ph4 for e in listfile(f)]
    print('outside the byte-equivalence set: allow.txt (phase 3) %d entries; link/modular/phase4/*.txt %d entries in %d files' % (
        len(listfile(allow)) if os.path.exists(allow) else 0, len(p4), len(ph4)))
    b4 = os.path.join(ROOT, 'build', 'gates', 'b4.json')
    if os.path.exists(b4):
        try:
            j = json.load(open(b4))
            print('  build/gates/b4.json: ' + '; '.join('%s %s' % (k, ', '.join('%s %s' % kv for kv in v.items() if not isinstance(kv[1], list)) if isinstance(v, dict) else v) for k, v in j.items()))
        except (ValueError, AttributeError) as e: print('  build/gates/b4.json: unreadable (%s)' % e)
    print('  phase-4 entries per lane (STEP): ' + (', '.join('%s %d' % kv for kv in sorted(collections.Counter(s for p, n, s in p4).items())) or 'none'))
    hl = [l.split('#')[0].split() for l in open(os.path.join(ROOT, 'tests', 'host.txt'))]; hl = [w for w in hl if w]
    print('\nhost tests: %d listed in tests/host.txt (%d test x program units)' % (len(hl), sum(len((w[1] if len(w) > 1 else '1,2').split(',')) for w in hl)))
    for arch in ('i386', 'x86_64'):
        sp = os.path.join(ROOT, 'build', 'port', 'host', arch, 'summary.txt')
        if not os.path.exists(sp): print('  %s: not run' % arch); continue
        ls = open(sp).read().splitlines(); st = collections.Counter(l.split()[0] for l in ls if l.strip() and not l.startswith('host tests'))
        print('  %s (last run, %s): %s' % (arch, time.strftime('%Y-%m-%d %H:%M', time.localtime(os.path.getmtime(sp))), ', '.join('%s %d' % kv for kv in sorted(st.items()))))
    src = os.path.join(ROOT, 'build', 'port', 'probe', 'summary.md') if ran else os.path.join(D, 'port-probe.csv')
    print('\nsyntax pass per configuration (%s): ok / warn / error units' % rel(src))
    if ran:
        for l in open(src):
            m = re.match(r'\| (\S+) \| (\d+) \| (\d+) \| (\d+) \| (\d+) \|$', l.strip())
            if m: print('  %-16s %s / %s / %s  of %s' % (m.group(1), m.group(3), m.group(4), m.group(5), m.group(2)))
    else:
        pc = collections.defaultdict(collections.Counter)
        for r in csv.DictReader(open(src, newline='')): pc[r['compiler']][r['result']] += 1
        for c, v in pc.items(): print('  %-16s %d / %d / %d  of %d' % (c, v['ok'], v['warn'], v['error'], sum(v.values())))
    rev, real = reviews()
    print('\nbranch reviews recorded: %d functions (%s)' % (len({k for k, v in rev.items() if v}),
          'phase4check.review_status' if real else '`branch-review:` lines under tests/'))
    print('(%.1f s)' % (time.time() - t0))

if __name__ == '__main__':
    a = sys.argv[1:]
    if a == ['write']: write()
    elif a[:1] == ['status'] and set(a[1:]) <= {'--probe', '--no-probe'} and len(a) <= 2: status(True if '--probe' in a else False if '--no-probe' in a else None); sys.exit(getattr(status, 'rc', 0))
    else: print(__doc__); sys.exit(2)
