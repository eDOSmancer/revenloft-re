#!/usr/bin/env python3
"""Portability probe (docs/REFACTOR.md 6.6, phase 5; report docs/refactor/port-probe.md).

usage: tools/port/probe.py [--jobs N] [--only SUBSTR] [--no-write | --csv PATH]

Compiles every C file under src/ once per program it belongs to - the text the modular build compiles
(tools/fragments.py modular_text: the regions of the program, names translated back to the original ones as
tools/build.py does; the headers of include/ the same way) - with the host's compilers, without touching a source:

  ow2-dos     Open Watcom 2 wcc386, -bt=dos -3s, its own DOS headers        (same dialect, other compiler)
  ow2-wx      the same at the highest warning level (-wx in place of -w1); EVERY diagnostic of it counts as an error
              or a warning, whatever its class (lane 4.X5: the warn gate's row for "no warning under Open Watcom 2 -wx")
  gcc32-raw   gcc -m32 -std=gnu89 -fsyntax-only, nothing added              (what the sources need as they are)
  gcc32       the same with -include tools/port/compat.h and the shim headers of tools/port/include
  gcc32-rec   gcc32 plus -include records.h (the header that defines the record structs some headers name in arrays)
  clang32     clang -m32 -std=gnu89 -fsyntax-only with compat.h and the shims
  gcc64       gcc32-rec as -m64, -Wpointer-to-int-cast -Wint-to-pointer-cast (64-bit hazards)

The C files are the ones of link/modular/<PROG>/order.txt (kinds c and cref) plus every other C file under src/
that has a region of the program (the fake backend, files of phase 3).  Every diagnostic is classified
(CLASSES below, first match on the message and the source line); the result per file and compiler goes to
docs/refactor/port-probe.csv (file, prog, layer, compiler, result, errors, warnings, first error class, classes),
the summary by class and layer is printed (Markdown) and written to build/port/probe/summary.md, every
diagnostic to build/port/probe/diags.txt.
result: ok (no error), warn (no error, some 64-bit / portability warning of a counted class), error.
Needs: gcc and clang with 32-bit support (gcc -m32), Open Watcom 2 at $WATCOM or /opt/watcom (skipped if absent).
"""
import sys, os, re, csv, shutil, subprocess, collections, concurrent.futures
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import fragments, names

PORT = os.path.join(ROOT, 'tools', 'port')
OUT = os.path.join(ROOT, 'build', 'port', 'probe')
CSV = os.path.join(ROOT, 'docs', 'refactor', 'port-probe.csv')
WATCOM = os.environ.get('WATCOM', '/opt/watcom')
PROGS = ('CODE1', 'CODE2')

# (class, regex over "message || source line"); first match wins.  The order puts the specific causes first.
CLASSES = [
    ('size-check',        r"size_check_|_fits\b|Dimension cannot be 0 or negative|negative size|is negative"),
    ('incomplete-array',  r"array type has incomplete element type|incomplete element type"),
    ('include-path',      r"script\.h|Unable to open"),
    ('dos-header',        r"(i86|dos|conio|io|direct|bios)\.h: No such file|'(i86|dos|conio|io|direct)\.h' file not found"),
    ('far-interrupt',     r"__far|__interrupt|__near|__huge|_far\b"),
    ('dos-api',           r"\bREGS\b|\bSREGS\b|int386|intdos|_dos_[a-z]+|\bfind_t\b|diskfree_t|\binpw?\b|\boutpw?\b|_disable|_enable|\bsegread\b|FP_SEG|FP_OFF|\bsound\b|\bnosound\b|\bdelay\b"),
    ('watcom-lib',        r"\b_argc\b|\b_argv\b|\bitoa\b|\bltoa\b|\b_memmax\b|\bfilelength\b|\btell\b|\bstrupr\b|\bstricmp\b"),
    ('pragma',            r"#pragma|-Wunknown-pragmas|\bpragma\b"),
    ('implicit-decl',     r"implicit declaration of function|-Wimplicit-function-declaration|call to undeclared"),
    ('implicit-int',      r"type defaults to 'int'|-Wimplicit-int|type specifier missing"),
    ('ptr-int-size',      r"cast (from|to) pointer (from|to) integer of different size|-Wpointer-to-int-cast|-Wint-to-pointer-cast|to smaller integer type|-Wshorten-64-to-32|-Wvoid-pointer-to-int-cast"),
    ('ptr-int-conv',      r"-Wint-conversion|makes (pointer from integer|integer from pointer)|incompatible (integer to pointer|pointer to integer) conversion"),
    ('ptr-type',          r"pointer type mismatch|-Wincompatible-pointer-types|incompatible pointer type|incompatible-function-pointer-types|-Wpointer-sign"),
    ('multi-type',        r"Inconsistent return type|Inconsistent parameter|conflicting types for|redefinition of|redeclar|conflicting type|previous (declaration|definition)"),
    ('return-mismatch',   r"-Wreturn-mismatch|'return' with (no|a) value|non-void function .* should return|void function .* should not return"),
    ('lvalue-cast',       r"lvalue required|cast.*lvalue|assignment to cast|expression is not assignable"),
    ('int-size-long',     r"-Woverflow|integer overflow|-Wconstant-conversion|implicit conversion from .* changes value|large integer implicitly truncated|out of range"),
    ('array-bounds',      r"-Warray-bounds|past the end|array index .* is (past|before)"),
    ('packing',           r"pack|-Waddress-of-packed-member|alignment"),
    ('syntax',            r"expected|syntax error|stray|before|unknown type name|undeclared"),
]
COUNTED_WARNINGS = ('ptr-int-size', 'ptr-int-conv', 'ptr-type', 'multi-type', 'implicit-decl', 'implicit-int',
                    'return-mismatch', 'int-size-long', 'array-bounds', 'packing', 'pragma-machine-code')
COUNT_ALL = ('ow2-wx',)      # configurations whose warnings all count (not only the portability classes above)
LAYERS = ('core', 'platform/dos', 'platform/video', 'platform/fake', 'res', 'engine', 'game', 'app', 'thirdparty')

def layer(path):
    p = path[len('src/'):]
    for l in LAYERS:
        if p.startswith(l + '/'): return l
    return p.split('/')[0]

def classify(msg, line):
    t = msg + ' || ' + line
    for c, rx in CLASSES:
        if re.search(rx, t): return c
    return 'other'

HOST_ONLY = 'src/platform/host/'     # lane 5.C: the host backend, compiled by the host build alone (gcc / clang -std=gnu99,
                                     # without the prefix header: tools/port/hosttest.py, `build HOST`), never by a DOS one

def files():
    """[(repository-relative C file, program)] of every C file of src/ and the programs it is compiled for (not the host
    backend: HOST_ONLY)"""
    out = []
    for dp, dn, fn in os.walk(os.path.join(ROOT, 'src')):
        dn.sort()
        if os.path.relpath(dp, ROOT).replace(os.sep, '/') + '/' == HOST_ONLY: continue
        for f in sorted(fn):
            if not f.endswith('.c'): continue
            rel = os.path.relpath(os.path.join(dp, f), ROOT)
            for p in PROGS:
                if p in fragments.file_progs(rel): out.append((rel, p))
    return sorted(out)

def prepare(prog):
    """the translated headers (build/port/probe/<PROG>/INC) and a function returning the translated text of a file"""
    d = os.path.join(OUT, prog); inc = os.path.join(d, 'INC')
    os.makedirs(inc, exist_ok=True)
    tr = names.translator(prog); hs = names.headers()
    for f in sorted(os.listdir(os.path.join(ROOT, 'include'))):
        if not f.endswith('.h'): continue
        text = names.read(os.path.join(ROOT, 'include', f))
        if prog in hs.get(f, ()): text = tr('include/' + f, text)
        names.write(os.path.join(inc, f), text)
    def write(rel):
        dst = os.path.join(d, rel); os.makedirs(os.path.dirname(dst), exist_ok=True)
        names.write(dst, tr(rel, fragments.modular_text(prog, rel)))
        return dst
    return inc, write

def compilers():
    shim = ['-include', os.path.join(PORT, 'compat.h'), '-I', os.path.join(PORT, 'include')]
    gw = ['-std=gnu89', '-fsyntax-only', '-Wall', '-Wno-unused', '-Wno-parentheses', '-Wno-char-subscripts',
          '-Wno-missing-braces', '-Wno-comment', '-Wno-pointer-sign', '-Wno-format', '-Wno-unused-value', '-Wno-uninitialized',
          '-Wno-maybe-uninitialized', '-Wno-sequence-point', '-Wno-strict-aliasing', '-Wno-dangling-else', '-Wno-main',
          '-Wno-misleading-indentation', '-Wno-switch', '-Wno-address', '-Wno-unknown-pragmas', '-fmax-errors=200']
    cw = ['-std=gnu89', '-fsyntax-only', '-Wno-everything', '-Wint-conversion', '-Wincompatible-pointer-types',
          '-Wimplicit-function-declaration', '-Wimplicit-int', '-Wreturn-type', '-ferror-limit=200']
    out = {}; inc2 = lambda inc: ['-I', inc, '-I', os.path.join(ROOT, 'tests', 'fake', 'script')]   # the fake backend includes script.h
    ow = lambda zp, w='-w1', tag='ow': (lambda inc, src: [os.path.join(WATCOM, 'binl64', 'wcc386'), '-zq', '-3s', '-bt=dos', w, '-ei'] + zp +
                     ['-i=' + inc, '-i=' + os.path.join(ROOT, 'tests', 'fake', 'script'), '-i=' + os.path.join(WATCOM, 'h'), '-fo=' + src + '.%s.o' % tag, src])
    if os.path.exists(os.path.join(WATCOM, 'binl64', 'wcc386')):
        out['ow2-dos-default'] = ow([])               # OW2's own default packing
        out['ow2-dos'] = ow(['-zp1'])                 # the original compilers' default packing
        out['ow2-wx'] = ow(['-zp1'], '-wx', 'owx')    # the same, every warning (COUNT_ALL); its own object name: the runs are parallel
    pk = ['-fpack-struct=1']
    out['gcc32-raw'] = lambda inc, src: ['gcc', '-m32'] + gw + inc2(inc) + [src]
    out['gcc32'] = lambda inc, src: ['gcc', '-m32'] + gw + pk + shim + inc2(inc) + [src]
    out['gcc32-rec'] = lambda inc, src: ['gcc', '-m32'] + gw + pk + shim + ['-include', 'records.h'] + inc2(inc) + [src]
    out['clang32'] = lambda inc, src: ['clang', '-m32'] + cw + pk + shim + inc2(inc) + [src]
    out['gcc64'] = lambda inc, src: ['gcc', '-m64'] + gw + pk + ['-Wpointer-to-int-cast', '-Wint-to-pointer-cast'] + shim + ['-include', 'records.h'] + inc2(inc) + [src]
    return out

DIAG_GNU = re.compile(r'^(.*?):(\d+):(?:\d+:)? (fatal error|error|warning): (.*)$')
DIAG_OW = re.compile(r'^(.*?)\((\d+)\): (Error|Warning)! [EW](\d+): (.*)$')

def run(comp, cmd, src):
    env = dict(os.environ, WATCOM=WATCOM, INCLUDE=os.path.join(WATCOM, 'h'))
    p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', env=env, cwd=os.path.dirname(src))
    lines = {}; diags = []
    for l in (p.stdout + p.stderr).splitlines():
        m = DIAG_GNU.match(l); o = DIAG_OW.match(l)
        if m: f, n, kind, msg = m.group(1), int(m.group(2)), m.group(3), m.group(4)
        elif o: f, n, kind, msg = o.group(1), int(o.group(2)), o.group(3).lower(), o.group(5)
        else: continue
        kind = 'error' if 'error' in kind else 'warning'
        path = f if os.path.isabs(f) else os.path.join(os.path.dirname(src), f)
        if path not in lines:
            try: lines[path] = open(path, encoding='latin-1').read().splitlines()
            except OSError: lines[path] = []
        text = lines[path][n - 1] if 0 < n <= len(lines[path]) else ''
        diags.append((kind, classify(msg, text), msg, os.path.basename(path), n))
    try: os.remove(src + '.%s.o' % ('owx' if comp == 'ow2-wx' else 'ow'))
    except OSError: pass
    return p.returncode, diags

def main():
    args = sys.argv[1:]; jobs = os.cpu_count() or 4; only = None; write = True
    if '--jobs' in args: i = args.index('--jobs'); jobs = int(args[i + 1]); del args[i:i + 2]
    if '--only' in args: i = args.index('--only'); only = args[i + 1]; del args[i:i + 2]
    if '--no-write' in args: args.remove('--no-write'); write = False
    csvp = CSV
    if '--csv' in args: i = args.index('--csv'); csvp = args[i + 1]; del args[i:i + 2]; write = True   # the CSV elsewhere (tools/refactor/warn.py)
    todo = [(f, p) for f, p in files() if not only or only in f]
    comps = compilers(); prep = {p: prepare(p) for p in PROGS}
    srcs = {(f, p): prep[p][1](f) for f, p in todo}
    work = [(f, p, c) for f, p in todo for c in comps]
    rows = []; detail = []
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        futs = {ex.submit(run, c, comps[c](prep[p][0], srcs[f, p]), srcs[f, p]): (f, p, c) for f, p, c in work}
        for fu in concurrent.futures.as_completed(futs):
            f, p, c = futs[fu]; rc, diags = fu.result()
            detail += ['%s %s %s %s %s:%d %s' % (c, p, f, d[0], d[3], d[4], d[1] + ': ' + d[2]) for d in diags]
            errs = [d for d in diags if d[0] == 'error']; warns = [d for d in diags if d[0] == 'warning' and (d[1] in COUNTED_WARNINGS or c in COUNT_ALL)]
            res = 'error' if errs or rc != 0 else ('warn' if warns else 'ok')
            cls = collections.Counter(d[1] + ('' if d[0] == 'error' else '(w)') for d in errs + warns)
            rows.append(dict(file=f, prog=p, layer=layer(f), compiler=c, result=res, errors=len(errs), warnings=len(warns),
                             first_error_class=errs[0][1] if errs else ('exit-%d' % rc if rc else ''),
                             first_error=(errs[0][2][:120] if errs else ''),
                             classes=' '.join('%s:%d' % kv for kv in sorted(cls.items()))))
    rows.sort(key=lambda r: (r['file'], r['prog'], list(comps).index(r['compiler'])))
    if write:
        with open(csvp, 'w', newline='') as fh:
            w = csv.DictWriter(fh, ['file', 'prog', 'layer', 'compiler', 'result', 'errors', 'warnings', 'first_error_class', 'first_error', 'classes'])
            w.writeheader(); w.writerows(rows)
    summary = report(rows, list(comps))
    os.makedirs(OUT, exist_ok=True); open(os.path.join(OUT, 'summary.md'), 'w').write(summary)
    open(os.path.join(OUT, 'diags.txt'), 'w').write('\n'.join(sorted(detail)) + '\n')
    print(summary)

def report(rows, comps):
    out = []
    out.append('### Files per compiler (file x program units)\n')
    out.append('| compiler | units | ok | warn | error |\n|---|---|---|---|---|')
    for c in comps:
        r = [x for x in rows if x['compiler'] == c]; n = collections.Counter(x['result'] for x in r)
        out.append('| %s | %d | %d | %d | %d |' % (c, len(r), n['ok'], n['warn'], n['error']))
    for c in comps:
        r = [x for x in rows if x['compiler'] == c]
        out.append('\n### %s: units with an error, by first error class and layer\n' % c)
        firsts = collections.Counter(x['first_error_class'] for x in r if x['result'] == 'error')
        lays = [l for l in LAYERS if any(x['layer'] == l for x in r)]
        out.append('| first error class | total | ' + ' | '.join(lays) + ' |\n|---|---' + '|---' * len(lays) + '|')
        for k, v in firsts.most_common():
            out.append('| %s | %d | ' % (k, v) + ' | '.join(str(sum(1 for x in r if x['result'] == 'error' and x['first_error_class'] == k and x['layer'] == l)) for l in lays) + ' |')
        tot = collections.Counter(); units = collections.Counter()
        for x in r:
            for kv in x['classes'].split():
                k, v = kv.rsplit(':', 1); tot[k] += int(v); units[k] += 1
        if tot:
            out.append('\nall diagnostics of %s by class ((w): warning of a counted class): ' % c +
                       ', '.join('%s %d in %d units' % (k, v, units[k]) for k, v in tot.most_common()))
    return '\n'.join(out) + '\n'

if __name__ == '__main__':
    main()
