"""A content-addressed cache of tool outputs under build/cache/ (`CACHE=0` in the environment switches it off).

A tool run - one WCC386 or WASM compile, one WLINK link - is skipped when a run with the same inputs was done before:
the key is a SHA-1 over everything the run can read, and the cached outputs (object, executable, map, the tool's own
log) are copied into place as if the tool had written them.  What the key covers:
  - the tool: the contents of every file under the installation's BIN/ and H/ (for WLINK also LIB386/): a
    different patch level or header gives another key;
  - the command line and the DOS environment the tool sees (PATH, the mounts and their host locations do not enter:
    a run in another work directory reads the same bytes);
  - every input file by content: the source; for a compile each header it may include - every `#include` (C) or
    `include` (WASM) line, also inside comments and #if 0, resolved in every directory the compiler might search
    (the including file's own, the current one, each -i= path, the installation's H/), present or absent, and the
    headers found there in turn; for a link every `file`, `library` and `option stub=` input.
When in doubt it rebuilds: an include whose name is a macro, a command the parser does not know, an input it cannot
find - the tool simply runs.  Entries are written by rename (several runners may share build/cache/), never read
before they are complete.  The cache is an optimisation only: the outputs are those the tool wrote for these exact
inputs; tools/build.py keeps its own stamps besides (the product build's objects are checked by gate b in any case).
"""
import os, re, hashlib, shutil, threading

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIR = os.path.join(ROOT, 'build', 'cache')
_lock = threading.Lock(); _fp = {}; _stats = {'hit': 0, 'miss': 0, 'skip': 0}

def enabled(): return os.environ.get('CACHE', '1').strip() not in ('0', 'no', 'off', 'false')

def stats(): return dict(_stats)

def _sha(path):
    h = hashlib.sha1()
    with open(path, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''): h.update(b)
    return h.hexdigest()

def fingerprint(install, subdirs=('BIN', 'H')):
    """SHA-1 over the names and contents of every file under install/<subdir> (once per process)"""
    key = (os.path.abspath(install), tuple(subdirs))
    with _lock:
        if key in _fp: return _fp[key]
    h = hashlib.sha1()
    for sd in subdirs:
        top = os.path.join(install, sd)
        for dp, dn, fn in sorted(os.walk(top)):
            dn.sort()
            for f in sorted(fn):
                p = os.path.join(dp, f); h.update(os.path.relpath(p, install).upper().encode() + b'\0' + _sha(p).encode())
    with _lock: _fp[key] = h.hexdigest()
    return _fp[key]

# ------------------------------------------------------------------ DOS paths on the host
def _ci(path_dir, name):
    """the entry of directory path_dir whose name equals name ignoring case (DOSBox-X maps names that way), or None"""
    try:
        if os.path.exists(os.path.join(path_dir, name)): return os.path.join(path_dir, name)
        for e in os.listdir(path_dir):
            if e.upper() == name.upper(): return os.path.join(path_dir, e)
    except OSError: pass
    return None

def resolve(dospath, cwd, drives, soft=False):
    """host path of a DOS path (drive-qualified, rooted or relative to cwd = (drive, host dir)); None if absent
    (soft: a missing last component in an existing directory gives that directory + the name in capitals)"""
    p = dospath.replace('/', '\\')
    m = re.match(r'([A-Za-z]):(.*)', p)
    if m:
        top = drives.get(m.group(1).upper()); p = m.group(2)
        if top is None: return None
        base = top if p.startswith('\\') or m.group(1).upper() != cwd[0] else cwd[1]
    elif p.startswith('\\'): base = drives.get(cwd[0])
    else: base = cwd[1]
    if base is None: return None
    cur = base; parts = [x for x in p.split('\\') if x and x != '.']
    for k, part in enumerate(parts):
        if part == '..': cur = os.path.dirname(cur); continue
        nxt = _ci(cur, part)
        if nxt is None:
            if soft and k == len(parts) - 1 and os.path.isdir(cur): return os.path.join(cur, part.upper())
            return None
        cur = nxt
    return cur

# ------------------------------------------------------------------ keys
INC_C = re.compile(r'^[ \t]*#[ \t]*include\b(.*)$', re.M)
INC_ASM = re.compile(r'^[ \t]*include[ \t]+(\S+)', re.M | re.I)

def _includes(text, asm):
    """the names text may include, or None if one of them is not a literal name"""
    out = []
    if asm:
        return [m.group(1).strip('"\'<>') for m in INC_ASM.finditer(text)]
    for m in INC_C.finditer(text):
        r = m.group(1).strip()
        mm = re.match(r'[<"]([^>"]+)[>"]', r)
        if not mm: return None
        out.append(mm.group(1))
    return out

def _scan(h, label, path, dirs, asm, seen, depth=0):
    """hash a source and, recursively, every header it may include (dirs: [(label, host dir)] searched)"""
    data = open(path, 'rb').read(); h.update(b'F' + label.encode() + b'\0' + hashlib.sha1(data).digest())
    if depth > 40: return False
    names = _includes(data.decode('latin-1'), asm)
    if names is None: return False
    own = (label.rsplit('\\', 1)[0] if '\\' in label else '.', os.path.dirname(path))
    for n in names:
        if re.match(r'[A-Za-z]:|[\\/]', n): return False          # a drive or rooted path: not followed
        for dl, dd in [own] + dirs:
            q = resolve(n, ('X', dd), {}) if dd else None
            lab = dl + '\\' + n.upper().replace('/', '\\')
            if q is None or not os.path.isfile(q): h.update(b'A' + lab.encode() + b'\0'); continue
            if (lab, q) in seen: h.update(b'S' + lab.encode() + b'\0'); continue
            seen.add((lab, q))
            if not _scan(h, lab, q, dirs, asm, seen, depth + 1): return False
    return True

def compile_key(tool, flags, src, cwd, drives, install, asm=False, env=''):
    """key of `wcc386 flags src` / `wasm flags src` run in cwd = (drive, host dir) by the tool of installation
    `install`, with C: (drives['C']) the installation whose H/ is INCLUDE; None: do not cache"""
    p = resolve(src, cwd, drives)
    if p is None or not os.path.isfile(p) or 'C' not in drives: return None
    h = hashlib.sha1(('%s\0%s\0%s\0%s\0%s\0%s\0' % (tool, fingerprint(install), fingerprint(drives['C']), flags, src.upper(), env)).encode())
    dirs = []
    for d in re.findall(r'-i=(\S+)', flags, re.I):
        for x in d.split(';'):
            q = resolve(x, cwd, drives); dirs.append((x.upper(), q if q and os.path.isdir(q) else None))
    dirs.append(('C:\\H', os.path.join(drives['C'], 'H')))
    dirs = [('.', cwd[1])] + dirs
    return h.hexdigest() if _scan(h, '.\\' + src.upper(), p, dirs, asm, set()) else None

def _wlink_directives(text):
    """[(directive, [arguments])] of WLINK directives (a command line or a directive file)"""
    out = []
    for line in text.replace('\r', '').split('\n'):
        line = line.split('#')[0].strip()
        if not line: continue
        toks = re.findall(r"'[^']*'|[^\s,]+", line)
        k = 0
        while k < len(toks):
            w = toks[k].lower(); args = []; k += 1
            while k < len(toks) and toks[k].lower() not in ('name', 'format', 'option', 'file', 'library', 'debug', 'system', 'op', 'lib', 'f', 'n', 'form'):
                args.append(toks[k]); k += 1
            out.append((w, args))
    return out

def link_plan(cmdargs, cwd, drives, soft=False):
    """(inputs [host paths], outputs [DOS names], directive text) of `wlink cmdargs`; None if not understood"""
    text = cmdargs
    if cmdargs.startswith('@'):
        p = resolve(cmdargs[1:], cwd, drives)
        if p is None: return None
        text = open(p, 'rb').read().decode('latin-1')
    name = None; fmt = []; mapf = None; ins = []
    for w, args in _wlink_directives(text):
        if w in ('name', 'n') and args: name = args[0]
        elif w in ('format', 'form'): fmt = [a.lower() for a in args]
        elif w in ('file', 'f', 'library', 'lib'):
            for a in args:
                q = resolve(a if w in ('library', 'lib') or '.' in a.rsplit('\\', 1)[-1] else a + '.OBJ', cwd, drives, soft)
                if q is None: return None
                ins.append(q)
        elif w in ('option', 'op'):
            for a in args:
                al = a.lower()
                if al.startswith('stub='):
                    q = resolve(a[5:], cwd, drives, soft)
                    if q is None: return None
                    ins.append(q)
                elif al == 'map': mapf = True
                elif al.startswith('map='): mapf = a[4:]
                elif al.startswith(('osname=', 'stack=', 'nodefaultlibs', 'quiet', 'caseexact')): pass
                else: return None
        elif w in ('debug', 'system'): return None
        else: return None
    if not name or not fmt: return None
    exe = name + ('.COM' if fmt[:2] == ['dos', 'com'] else '.EXE')
    outs = [exe] + ([name + '.MAP'] if mapf is True else [mapf] if mapf else [])
    return ins, outs, text

def link_key(cmdargs, cwd, drives, install, env=''):
    plan = link_plan(cmdargs, cwd, drives)
    if plan is None: return None, None
    ins, outs, text = plan
    if not all(os.path.isfile(q) for q in ins): return None, plan
    h = hashlib.sha1(('wlink\0%s\0%s\0%s\0' % (fingerprint(install, ('BIN', 'LIB386')), text, env)).encode())
    for q in ins: h.update(_sha(q).encode())
    return h.hexdigest(), plan

# ------------------------------------------------------------------ entries
def _entry(ns, key): return os.path.join(DIR, ns, key[:2], key)

def fetch(ns, key, dst, outs):
    """copy the cached outputs (DOS names) of key into dst; True on a hit"""
    e = _entry(ns, key)
    if not os.path.isdir(e) or not all(os.path.exists(os.path.join(e, o.upper())) for o in outs): return False
    for o in outs:
        q = resolve(o, ('X', dst), {})
        shutil.copyfile(os.path.join(e, o.upper()), q or os.path.join(dst, o.upper()))
    _stats['hit'] += 1
    return True

def store(ns, key, src, outs):
    """keep the outputs (DOS names) a tool wrote into src under key; nothing if one is missing"""
    files = [resolve(o, ('X', src), {}) for o in outs]
    if any(f is None for f in files): return False
    e = _entry(ns, key); tmp = e + '.tmp%d.%d' % (os.getpid(), threading.get_ident())
    os.makedirs(tmp, exist_ok=True)
    for o, f in zip(outs, files): shutil.copyfile(f, os.path.join(tmp, o.upper()))
    try: os.rename(tmp, e)
    except OSError: shutil.rmtree(tmp, ignore_errors=True)       # another runner stored it first
    return True

# ------------------------------------------------------------------ a DOSBox-X batch
TOOL = re.compile(r'^(wcc386|wasm)\s+(.*?)\s*(\S+\.(?:C|ASM))\s*>\s*(\S+)\s*$', re.I)
LINK = re.compile(r'^wlink\s+(.*?)\s*>\s*(\S+)\s*$', re.I)

def _debug(*a):
    if os.environ.get('CACHE_DEBUG'): print('  cache:', *a)

def filter_batch(cmds, drives, installs, ns, start=('D', None)):
    """the batch without the tool runs whose outputs come from the cache; returns (commands, pending) where pending
    are the runs to store after the session (store_pending).  drives: {letter: host dir}; installs: {letter: tool
    installation} for the PATH directories (C:\\BIN, E:\\BIN); the batch's cd / set PATH lines are followed."""
    if not enabled(): return cmds, []
    cwd = (start[0], start[1] or drives[start[0]]); path = 'C'; out = []; pending = []; made = set(); dcwd = start[0] + ':\\'
    for c in cmds:
        s = c.strip()
        if re.match(r'[A-Za-z]:$', s): return cmds, []           # a change of drive: not followed
        m = re.match(r'cd\s+(\S+)$', s, re.I)
        if m:
            q = resolve(m.group(1), cwd, drives); out.append(c)
            if q is None or ':' in m.group(1): return cmds, []    # not understood: no cache in this batch
            x = m.group(1).replace('/', '\\'); dcwd = (cwd[0] + ':' + x) if x.startswith('\\') else dcwd.rstrip('\\') + '\\' + x
            cwd = (cwd[0], q); continue
        m = re.match(r'set\s+PATH=([A-Z]):\\BIN$', s, re.I)
        if m: path = m.group(1).upper(); out.append(c); continue
        mt = TOOL.match(s); ml = LINK.match(s)
        if not (mt or ml) or path not in installs:
            out.append(c)
            if mt or ml or re.match(r'(wcc386|wasm|wlink)\b', s, re.I): _stats['skip'] += 1
            continue
        env = 'PATH=%s:\\BIN CWD=%s' % (path, dcwd.upper())     # the objects name the source by its full DOS path
        if mt:
            tool, flags, src, log = mt.group(1).lower(), mt.group(2), mt.group(3), mt.group(4)
            obj = re.sub(r'\.\w+$', '.OBJ', src)
            key = compile_key(tool, flags, src, cwd, drives, installs[path], asm=(tool == 'wasm'), env=env)
            outs = [obj, log]
            if key and fetch(ns, key, cwd[1], outs): continue
            if key: _stats['miss'] += 1; pending.append((key, cwd[1], outs)); _debug('miss', dcwd, s)
            else: _stats['skip'] += 1
            made |= {(cwd[1], o.upper()) for o in outs}; out.append(c); continue
        args, log = ml.group(1), ml.group(2)
        plan = link_plan(args, cwd, drives, soft=True)
        if plan is None: _stats['skip'] += 1; out.append(c); continue
        ins, outs, text = plan; outs = outs + [log]
        if not any((os.path.dirname(q), os.path.basename(q).upper()) in made for q in ins):
            key, _ = link_key(args, cwd, drives, installs[path], env)
            if key and fetch(ns, key, cwd[1], outs): continue
        pending.append(('link', (args, cwd, dict(drives), installs[path], env), outs)); _stats['miss'] += 1; _debug('miss', dcwd, s)
        made |= {(cwd[1], o.upper()) for o in outs}; out.append(c)
    return out, pending

def _log_ok(path, link):
    """the tool's log says it finished without an error (a compile / assembly: its summary line with 0 errors; a
    link: no error message and the last step reached)"""
    try: t = open(path, errors='replace').read()
    except OSError: return False
    if link: return not re.search(r'\bError\b', t) and re.search(r'creating an? .*executable', t) is not None
    return re.search(r'^\S+: \d+ lines, .*\b0 errors\s*$', t, re.M) is not None

def store_pending(ns, pending):
    """after the session: keep what the tools of the batch wrote (a link's key over the inputs it read); a run whose
    log does not show a clean finish is not kept"""
    for key, where, outs in pending:
        if key == 'link':
            args, cwd, drives, install, env = where
            log = resolve(outs[-1], ('X', cwd[1]), {})
            if not log or not _log_ok(log, True): continue
            k, plan = link_key(args, cwd, drives, install, env)
            if k: store(ns, k, cwd[1], outs)
        else:
            log = resolve(outs[-1], ('X', where), {})
            if log and _log_ok(log, False): store(ns, key, where, outs)

def busy(cmds):
    """does the batch still run a DOS program (anything but cd / set / echo lines)?"""
    return any(not re.match(r'(cd|set|echo|@echo|rem)\b', c.strip(), re.I) for c in cmds if c.strip())
