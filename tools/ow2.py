"""Open Watcom 2 for DOS: the build configuration of gate e, step 1 (docs/REFACTOR.md 5.10, 6.6; `make OW2=1`).

The native Linux tools of an Open Watcom 2 installation (build.cfg WATCOM2, default /opt/watcom: binl64/wcc386, wasm,
wlink; h/; lib386/dos/clib3s.lib) compile, assemble and link on the host; DOSBox-X only runs the programs.  The
dialect is the original's: -3s stack convention, the same per-file options as the modular build (link/modular/<PROG>/
order.txt), #pragma aux, __interrupt, int386, the DOS/4GW Professional loader.  What the original compilers did by
default and Open Watcom 2 does not is said on the command line (EXTRA):
  -bt=dos   the DOS target (the Linux-hosted compiler defaults to Linux: __DOS__, the DOS headers of h/)
  -zp1      byte packing of structures (9.5b / 10.0a default; Open Watcom 2's default is -zp8 - docs/refactor/port-probe.md)
  -zq       no banner
The C library is Open Watcom 2's lib386/dos/clib3s.lib (searched), not the original library modules that the
modular link lists one by one (`lib` lines of order.txt): the start-up, heap, file and printf code are the new
compiler's.  WASM files are assembled with Open Watcom 2's wasm, the AIL code and the loader stay as they are.

session(): the test runner and the relinked game (tools/refactor/testrun.py, relink.py) write their build steps as
DOS batch lines (wcc386 / wasm / wlink with D:\\ paths and > LOG); in this configuration the same lines are run on
the host by this interpreter: drive letters are mapped to the session's directories, file names are matched without
regard to case (DOS), each tool's output goes to its LOG file as under DOSBox-X."""
import os, re, struct, subprocess, configparser

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXTRA = ['-zq', '-bt=dos', '-zp1']
ASM_EXTRA = ['-dOW2_WASM']     # the assembler files' `ifdef OW2_WASM`: `assume ds:FLAT` - the original WASM 10.0a reached code
                               # labels through DS under -mf (self-modifying stores of the blitters); Open Watcom 2's wasm
                               # puts a CS: prefix on them under `assume ds:DGROUP` (a write through CS faults)

def root():
    """the Open Watcom 2 installation: WATCOM2 (environment, then build.cfg [paths]), else /opt/watcom"""
    v = os.environ.get('WATCOM2')
    if not v:
        cp = configparser.ConfigParser(); cp.optionxform = str; cp.read(os.path.join(ROOT, 'build.cfg'))
        v = cp['paths'].get('WATCOM2', '') if cp.has_section('paths') else ''
    v = os.path.expanduser(os.path.expandvars(v or '/opt/watcom'))
    return v if os.path.isabs(v) else os.path.join(ROOT, v)

def tool(name):
    p = os.path.join(root(), 'binl64', name)
    if not os.path.exists(p): raise SystemExit('Open Watcom 2: %s not found (build.cfg WATCOM2 or the environment variable WATCOM2)' % p)
    return p

def env():
    r = root()
    return dict(os.environ, WATCOM=r, INCLUDE=os.path.join(r, 'h'), PATH=os.path.join(r, 'binl64') + os.pathsep + os.environ.get('PATH', ''))

def le_at(image, at):
    """an executable linked by Open Watcom 2's wlink with its LE header moved to offset `at`: this wlink puts the header
    at the stub's size rounded up to 16 (0x1ec0 behind the build's 0x1eb8-byte stub), the original's directly behind the
    stub, and the DOS/4GW Professional loader finds the data pages through that distance once bound (tools/build.py
    bind: loader + image from the LE header on).  The header's file offsets (data pages, non-resident names, debug
    information; the others are relative to the header) are moved with it; the bytes between are the stub's padding"""
    le = struct.unpack_from('<I', image, 0x3c)[0]
    if image[le:le + 2] != b'LE': raise SystemExit('no LE header at %#x' % le)
    if le == at: return image
    if le < at: raise SystemExit('LE header at %#x, ahead of %#x' % (le, at))
    d = le - at; out = bytearray(image[:at] + image[le:])
    struct.pack_into('<I', out, 0x3c, at)
    for o in (0x80, 0x88, 0x98):
        v = struct.unpack_from('<I', out, at + o)[0]
        if v: struct.pack_into('<I', out, at + o, v - d)
    return bytes(out)

def clib():
    return os.path.join(root(), 'lib386', 'dos', 'clib3s.lib')

def run(argv, cwd, log):
    """one tool run on the host; its output (stdout and stderr) is written to log; returns the exit status"""
    with open(log, 'w') as f:
        return subprocess.run(argv, cwd=cwd, stdout=f, stderr=subprocess.STDOUT, env=env()).returncode

def shadow(d):
    """DOS finds FOO.H for "foo.h"; the host compiler does not.  A directory outside every DOS drive (build/ow2/hinc/)
    with a lower-case link to each file of d whose name has upper-case letters; searched right after d"""
    import hashlib
    d = os.path.abspath(d); h = os.path.join(ROOT, 'build', 'ow2', 'hinc', hashlib.sha1(d.encode()).hexdigest()[:16])
    os.makedirs(h, exist_ok=True)
    for f in os.listdir(h): os.remove(os.path.join(h, f))
    for f in os.listdir(d):
        if f.lower() != f and not os.path.exists(os.path.join(d, f.lower())): os.symlink(os.path.join(d, f), os.path.join(h, f.lower()))
    return h

def cc(flags, src, obj, cwd, log, inc=()):
    """wcc386 <flags> + EXTRA, the include directories inc, then the installation's h/"""
    argv = [tool('wcc386')] + flags + EXTRA + ['-i=' + i for i in inc] + ['-i=' + os.path.join(root(), 'h'), '-fo=' + obj, src]
    return run(argv, cwd, log)

def wasm(flags, src, obj, cwd, log):
    return run([tool('wasm')] + flags + ASM_EXTRA + ['-q', '-fo=' + obj, src], cwd, log)

def wlink(directives, cwd, log):
    """wlink with a directive file (written next to it as <log>.LNK: the host's paths)"""
    lnk = os.path.splitext(log)[0] + '.HLNK'
    open(lnk, 'w').write('\n'.join(directives) + '\n')
    return run([tool('wlink'), '@' + lnk], cwd, log)

# ---------------------------------------------------------------- the DOS batch lines of the test runner, on the host
def _resolve(path, drives, cwd):
    """a DOS path (D:\\X\\Y.OBJ, X\\Y, Y) as a host path; every component matched without regard to case"""
    m = re.match(r'([A-Za-z]):(.*)$', path)
    if m:
        base = drives[m.group(1).upper()]; rest = m.group(2)
    else: base = cwd; rest = path
    p = base
    for part in [x for x in re.split(r'[\\/]', rest) if x]:
        if part == '..': p = os.path.dirname(p); continue
        cand = os.path.join(p, part)
        if not os.path.exists(cand) and os.path.isdir(p):
            hit = [f for f in os.listdir(p) if f.lower() == part.lower()]
            if hit: cand = os.path.join(p, hit[0])
        p = cand
    return p

def _args(words, drives, cwd):
    """a tool's DOS arguments with every path option or file name mapped to the host"""
    out = []
    for w in words:
        m = re.match(r'(-[ifo]=)(.*)$', w, re.I)
        if m and m.group(1).lower() == '-i=': out.append('-i=' + _resolve(m.group(2), drives, cwd)); continue
        if w.startswith('-'): out.append(w); continue
        out.append(_resolve(w, drives, cwd))
    return out

def _link_directives(text, drives, cwd):
    """a WLINK directive file of the test runner (DOS paths) for the host tools: file / library / stub / map paths
    mapped, the original library replaced by Open Watcom 2's (C:\\LIB386\\DOS\\CLIB3S.LIB of the original installation)"""
    out = []
    for l in text.replace('\r\n', '\n').split('\n'):
        s = l.strip()
        if not s: continue
        m = re.match(r'(file|library)\s+(\S+)$', s, re.I)
        if m:
            p = m.group(2)
            if m.group(1).lower() == 'library' and os.path.basename(p.replace('\\', '/')).upper() == 'CLIB3S.LIB': p = clib()
            else:
                q = _resolve(p, drives, cwd)
                if not os.path.exists(q) and '.' not in os.path.basename(p.replace('\\', '/')): q = _resolve(p + '.OBJ', drives, cwd)
                p = q
            out.append('%s %s' % (m.group(1), p)); continue
        m = re.match(r'name\s+(\S+)$', s, re.I)
        if m:                                       # the output's name as DOS writes it: upper case, with its extension
            name = m.group(1).upper(); out.append('name ' + (name if '.' in name else name + ('.COM' if re.search(r'format\s+dos\s+com', text, re.I) else '.EXE')))
            continue
        if re.match(r'option\s+map$', s, re.I):
            out.append('option map=' + next((x.split()[1].upper().split('.')[0] for x in text.split('\n') if re.match(r'\s*name\s+\S+', x, re.I)), 'NONAME') + '.MAP'); continue
        m = re.match(r'option\s+stub=(\S+)$', s, re.I)
        if m: out.append('option stub=' + _resolve(m.group(1), drives, cwd)); continue
        out.append(s)
    return out

def session(cmds, drives):
    """run the DOS batch lines cmds on the host (see the module text).  drives: {letter: host directory}; the
    current drive is D:.  Lines the host has no use for (set PATH=..., drive changes) are skipped.  Returns the
    list of lines that could not be run (an unknown command): empty when all ran"""
    cwd = drives['D']; bad = []
    for line in cmds:
        s = line.strip()
        if not s or re.match(r'(@?echo\b|set\s|[A-Za-z]:$)', s, re.I): continue
        m = re.match(r'cd\s+(\S+)$', s, re.I)
        if m:
            p = m.group(1); cwd = _resolve(p if re.match(r'[A-Za-z]:', p) else ('D:' + p if p.startswith('\\') else p), drives, cwd); continue
        log = None
        m = re.match(r'(.*?)\s*>\s*(\S+)$', s)
        if m: s, log = m.group(1), _resolve(m.group(2), drives, cwd)
        w = s.split(); prog = w[0].lower(); log = log or os.path.join(cwd, 'NUL.LOG')
        if prog == 'wcc386':
            src = [x for x in w[1:] if not x.startswith('-')][-1]
            obj = os.path.splitext(_resolve(src, drives, cwd))[0] + '.OBJ'
            a = _args(w[1:], drives, cwd); inc = [shadow(os.path.dirname(_resolve(src, drives, cwd)))]
            for x in a:                             # each -i= directory followed by its lower-case shadow
                if x.startswith('-i='): inc += [x[3:], shadow(x[3:])] if os.path.isdir(x[3:]) else [x[3:]]
            a = [x for x in a if not x.startswith('-i=')]
            run([tool('wcc386')] + a + EXTRA + ['-i=' + i for i in inc] + ['-i=' + os.path.join(root(), 'h'), '-fo=' + obj], cwd, log)
        elif prog == 'wasm':
            src = [x for x in w[1:] if not x.startswith('-')][-1]
            obj = os.path.splitext(_resolve(src, drives, cwd))[0] + '.OBJ'
            run([tool('wasm')] + _args(w[1:], drives, cwd) + ASM_EXTRA + ['-q', '-fo=' + obj], cwd, log)
        elif prog == 'wlink':
            if len(w) == 2 and w[1].startswith('@'):
                text = open(_resolve(w[1][1:], drives, cwd), errors='replace').read()
            else: text = ' '.join(w[1:]).replace(' file ', '\nfile ').replace(' name ', '\nname ')
            wlink(_link_directives(text, drives, cwd), cwd, log)
        else: bad.append(line)
    return bad
