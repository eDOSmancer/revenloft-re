#!/usr/bin/env python3
"""Layout audit (lane 5.H): does any access of the original code reach bytes whose place the modular build changed?

usage: tools/refactor/layoutaudit.py [--prog CODE1|CODE2] [--ref DIR] [--mod DIR] [--reviewed FILE] [--near N]
                                     [--list] [--boundaries] [--self-check] [--no-self-check] [--ow2]
       tools/refactor/layoutaudit.py --host EXE      (lane 5.J: the host program's data order, host_pairs)
       tools/refactor/layoutaudit.py --host-build [--cc=clang]   (lane 5.L: the two programs of `make HOST=1`)
       tools/refactor/layoutaudit.py --host EXE --native   (lane 5.P: the direct SDL program, its backend's own data)

Gates b / b4 compare every object by its name, and the filler rule (phase4-rules section 8) drops an object only when
no relocation points INTO it.  Neither sees a read that reaches an object's neighbour through the object ahead of it:
lane 4.A1 removed the "unreferenced" second word of the mouse status record (g_mouse_unused / g_pad_00038a62), but
pf_mouse_read_status returns the address of g_mouse_status_buttons and its callers read that address as short[4]
(lane 5.G found it).  This tool looks for that class of error from the REFERENCE (the byte-exact build, whose code is
the original's), not from the C sources' declared types:

1. The window of every data object X of the reference (CONST / CONST2 constants included, matched to the modular
   build's by content and order): the largest address range around X in which every byte the reference has at
   X + k the modular build has at X' + k (X' = X's address there; state members by their original names, as gates b /
   b4 map them): the same object at the same offset, or a gap / removed filler with the same content and no object of
   the modular build starting in it.  A "layout difference" is an edge of a window that is not the edge of the data.
2. Every relocation of the reference into data, classified by the instruction that holds it (capstone):
   fixed   a memory operand without base / index register: it reads / writes [t, t + operand size).  Outside the window
           of its object: a FINDING (the access reaches other bytes in the modular build), never reviewable away.
   index   a memory operand with a base or index register: the range is not known from the instruction.
   addr    the address itself (lea, mov reg / push imm32, a pointer in data): whatever uses it is not known here.
   block   an addr whose instruction neighbourhood (up to 8 instructions back, to the next call forward) holds a
           constant length L (push imm, mov reg imm) with t + L past the window's end: a block copy / fill / file
           read candidate.
   index / addr are CANDIDATES when the window's edge lies within N bytes (--near, default 16) of the end (or start) of
   the object X they point into; block whatever the distance.  A candidate is cleared only by a line of the reviewed
   list (link/modular/layoutaudit.txt) stating why the access stays inside the window - read from the reference code -
   or, starting with OPEN, naming an access that does reach other bytes (an original defect whose target the modular
   layout changed, registered in docs/refactor/original-bugs.md): accepted, and printed with every run.
3. The gate: exit 1 when there is a finding, a candidate without a reviewed line, or a reviewed line that matches no
   candidate any more (stale), or the self-check fails.

The reviewed list: `PROG KIND SRC -> TARGET  # reason` per line, SRC the reference symbol + offset of the relocated
field, TARGET the object + offset (original names: the reference never changes, so a line stays valid until the
modular layout around its object changes).

Self-check (every run, unless --no-self-check): the regression of lane 4.A1 re-created on the modular build's symbol
table - g_mouse_unused (CODE2) / g_pad_00038a62 (CODE1) removed and the objects behind it in its part moved up by its
size - must give an unreviewed candidate for the relocation of g_mouse_status_buttons in pf_mouse_read_status
(FUN_00043cd4 / its CODE.1 twin), and a fixed access re-created past a window must be a finding.

--ow2 (lane 5.J; `make layout-audit OW2=1`, gate row `layout-audit OW2`): the same window comparison against the Open
Watcom 2 build (build/ow2), which orders a module's objects by its own rules - the hazard of lane 5.J: seven mouse words
read through two addresses lay in another order there.  The reviewed lines are those of link/modular/layoutaudit.txt
plus link/modular/layoutaudit-ow2.txt (the candidates of the OW2 layout only).  A line of the first list that matches
no candidate of the OW2 build is not stale here (its layout is the Watcom one), and its `*N` line covers a group only
when N is the OW2 count too; the second list's lines are checked as the first list's are in the default run.  The
accesses of the C library are left out on both ends (a relocation from or into a library object): the OW2 build links
Open Watcom 2's own C library, whose objects are not the reference's.  No self-check in this mode (it re-creates a
modular build's regression).

Assumption of the N window: an index / pointer access that would run past an object X and through a whole object
behind it before reaching a changed byte is a cross-object read of an unchanged pair (link/modular/adjacent.txt or a
defect the suite shows); the candidate set covers the objects whose own end (or start) lies within N bytes of a
changed byte.  `--near` raises N for a wider audit (reported counts per N in the lane report of 5.H).
"""
import sys, os, re, bisect, difflib, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lediff

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
REVIEWED = os.path.join(ROOT, 'link', 'modular', 'layoutaudit.txt')
REVIEWED_OW2 = os.path.join(ROOT, 'link', 'modular', 'layoutaudit-ow2.txt')   # lane 5.J: --ow2
MAXLEN = 0x10000                     # the longest constant taken as a block length

def cs():
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True; md.skipdata = True
    return md, capstone

class Side:
    """the data pieces of a build: [(start, end, identity)] sorted; identity = an original symbol name, a constant
    'const_K' (K-th constant of A, matched to B by content), or None for a gap"""
    def __init__(self, build):
        self.b = build
        self.data0 = build.code_end
        self.dataend = max(base + len(m) for base, m in build.mem)

def pieces_a(A):
    """[(start, end, identity)] of A's data in address order: the data symbols with their extents, the constants (CONST,
    CONST2: cut at every relocation target as gate b cuts them) as their content - a string to its zero - with the
    alignment bytes behind them, and every other byte, as gaps (identity None)"""
    out = []
    consts = sorted(A.items.items())
    for a, n, m in A.syms:
        if a < A.code_end or any(c0 <= a < c1 for c0, c1 in A.const): continue
        out.append((a, A.extent(n)[1], n))
    for k, (s, (x, e)) in enumerate(consts): out.append((s, s + len(x), 'const_%d' % k))
    out.sort()
    res = []; prev = None
    for s, e, n in out:                               # gaps between pieces (alignment, the linker's bytes)
        if prev is not None and s > prev: res.append((prev, s, None))
        res.append((s, e, n)); prev = max(prev or 0, e)
    return res

def const_match(A, B):
    """{A constant start: B constant start}: the constants of the two builds paired by content, in address order within
    each content (gate b compares them as a multiset; WCC386 orders a module's literals by its own rules, so the order of
    B's constants is not A's)"""
    from collections import defaultdict
    bb = defaultdict(list)
    for s, (x, e) in sorted(B.items.items()): bb[x].append(s)
    out = {}; used = defaultdict(int)
    for s, (x, e) in sorted(A.items.items()):
        if used[x] < len(bb[x]): out[s] = bb[x][used[x]]; used[x] += 1
    return out

def is_string(x):
    """a constant that is a C string: printable bytes (and tab / CR / LF) up to one terminating zero"""
    return len(x) >= 1 and x[-1] == 0 and all(32 <= c < 127 or c in (9, 10, 13) or c >= 0x80 for c in x[:-1])

class Layout:
    def __init__(self, A, B, bpos=None):
        """bpos: {identity: B address} (default: from B's symbols and the constant match); used by the self-check"""
        self.A, self.B = A, B
        self.P = pieces_a(A)
        self.starts = [p[0] for p in self.P]
        cm = const_match(A, B); ka = sorted(A.items)
        if bpos is None:
            bpos = {n: a for a, n, m in B.syms if a >= B.code_end}
            for k, s in enumerate(ka):
                if s in cm: bpos['const_%d' % k] = cm[s]
        self.bpos = bpos
        bstarts = sorted(set(bpos.values()))
        self.bstarts = bstarts
        self.blen = {}
        # B extents: up to the next B start (and the B extent rule)
        for n, a in bpos.items():
            if n.startswith('const_'):
                s0 = ka[int(n[6:])]; self.blen[n] = len(A.items[s0][0])          # matched by its content
            elif n in B.byname:
                try: self.blen[n] = B.extent(n)[1] - a
                except Exception: self.blen[n] = 0
            else:
                k = bisect.bisect_right(bstarts, a); self.blen[n] = (bstarts[k] - a) if k < len(bstarts) else 0
        self.link = self._links()
        self.runs = self._runs()
    def bstart_in(self, b0, b1):
        k = bisect.bisect_left(self.bstarts, b0)
        return k < len(self.bstarts) and self.bstarts[k] < b1
    def _links(self):
        """link[i]: piece i and piece i + 1 lie at the same distance in B, with the same bytes where they are no object"""
        P = self.P; A, B = self.A, self.B; out = []
        # the B address of each piece: its own (an object B has) or derived from the piece ahead (a gap, a removed filler)
        self.pb = [None] * len(P)
        for i, (s, e, n) in enumerate(P):
            if n is not None and n in self.bpos: self.pb[i] = self.bpos[n]
            elif i and self.pb[i - 1] is not None and self.same_bytes(i, self.pb[i - 1] + (s - P[i - 1][0])): self.pb[i] = self.pb[i - 1] + (s - P[i - 1][0])
        for i in range(len(P) - 1):
            s, e, n = P[i]; s2, e2, n2 = P[i + 1]
            ok = self.pb[i] is not None and self.pb[i + 1] is not None and self.pb[i + 1] - self.pb[i] == s2 - s
            if ok and n is not None and n in self.bpos and self.blen.get(n, 0) < e - s: ok = False    # shorter in B
            if ok and n is not None and n in self.bpos and self.blen.get(n, 0) > e - s:
                # longer in B: bytes of B behind A's end up to the next piece belong to n: fine only if the next piece is
                # at the same distance (checked) - the extra bytes lie between and are n's in B, a gap in A
                if not self.same_content(s + (e - s), self.pb[i] + (e - s), s2 - e): ok = False
            out.append(ok)
        return out
    def same_bytes(self, i, b0):
        """piece i (a gap or an object B does not have) has the same bytes at b0 in B, and no B object starts inside"""
        s, e, n = self.P[i]
        if n is not None and n in self.bpos: return False
        if self.bstart_in(b0 + 1, b0 + (e - s)) or b0 in self.bstarts: return False
        return self.A.bytes(s, e - s) == self.B.bytes(b0, e - s)
    def same_content(self, a, b, n):
        return n <= 0 or self.A.bytes(a, n) == self.B.bytes(b, n)
    def _runs(self):
        """run[i] = (first piece, last piece) of the chain of linked pieces holding piece i"""
        out = [None] * len(self.P); i = 0
        while i < len(self.P):
            j = i
            while j < len(self.link) and self.link[j]: j += 1
            for k in range(i, j + 1): out[k] = (i, j)
            i = j + 1
        return out
    def piece(self, addr):
        k = bisect.bisect_right(self.starts, addr) - 1
        return k if k >= 0 and addr < self.P[k][1] else None
    def window(self, k):
        """[w0, w1) of piece k in A addresses: the bytes the modular build has at the same distance from it"""
        if self.pb[k] is None: return (self.P[k][0], self.P[k][0])                # an object B does not have at all
        i, j = self.runs[k]
        return (self.P[i][0], self.P[j][1])
    def boundaries(self):
        """[(A address, piece ahead, piece behind)] of the edges of the windows inside the data"""
        out = []
        for i, ok in enumerate(self.link):
            if not ok: out.append((self.P[i + 1][0], self.P[i][2], self.P[i + 1][2], i))
        return out

def decode(A):
    """{address of a relocated field: (instruction, kind, access size)} for the code of A"""
    md, capstone = cs(); X86 = capstone.x86
    code = [(a, n) for a, n, m in A.syms if a < A.code_end]; out = {}; insns = {}
    for a, n in code:
        a0, a1 = A.extent(n); x = A.bytes(a0, a1 - a0); lst = []
        for ins in md.disasm(x, a0):
            if ins.id == 0: continue                                  # skipped data
            lst.append(ins)
            try: ops = ins.operands
            except Exception: continue
            for op in ops:
                if op.type == X86.X86_OP_MEM and ins.disp_size == 4 and ins.address + ins.disp_offset in A.rel:
                    reg = op.mem.base != 0 or op.mem.index != 0
                    kind = 'addr' if ins.mnemonic == 'lea' else ('index' if reg else 'fixed')
                    out[ins.address + ins.disp_offset] = (ins, kind, op.size or 4)
                elif op.type == X86.X86_OP_IMM and ins.imm_size == 4 and ins.address + ins.imm_offset in A.rel:
                    out[ins.address + ins.imm_offset] = (ins, 'addr', 0)
        insns[n] = lst
    return out, insns

def lengths(insns, ins, rel=()):
    """constants that may be the length of a block operation on the address that ins takes: (1) the immediates pushed as
    arguments of the same call (the pushes after the call ahead, at most 12 instructions back, to the call that follows, the address
    pushed among them - directly or from the register it was loaded into); (2) `mov ecx, imm` ahead of a `rep` string
    instruction within 12 instructions after ins"""
    lst = insns; k = next((i for i, x in enumerate(lst) if x.address == ins.address), None)
    if k is None: return []
    out = []
    j = next((i for i in range(k, min(len(lst), k + 16)) if lst[i].mnemonic == 'call'), None)
    if j is not None:
        reg = None
        if ins.mnemonic in ('mov', 'lea'): reg = ins.op_str.split(',')[0].strip()
        i0 = next((i + 1 for i in range(k - 1, max(-1, k - 13), -1) if lst[i].mnemonic == 'call'), max(0, k - 12))
        pushes = [x for x in lst[i0:j] if x.mnemonic == 'push']          # the arguments of this call only
        if ins.mnemonic == 'push' or any(x.op_str == reg for x in pushes if x.address > ins.address):
            for x in pushes:
                if re.fullmatch(r'0x[0-9a-f]+|\d+', x.op_str) and x.address + x.imm_offset not in rel:
                    v = int(x.op_str, 0)
                    if 1 < v <= MAXLEN: out.append(v)
    ecx = None
    for x in lst[k + 1:k + 12]:
        m = re.fullmatch(r'ecx, (0x[0-9a-f]+|\d+)', x.op_str) if x.mnemonic == 'mov' and x.address + x.imm_offset not in rel else None
        if m: ecx = int(m.group(1), 0)
        if x.mnemonic.startswith('rep') and ecx:
            w = 4 if x.mnemonic.endswith('d') else 2 if x.mnemonic.endswith('w') else 1
            out.append(ecx * w); break
    return out

def audit(A, B, near=16, layout=None, dec=None):
    """(findings, candidates, layout): findings [(key, text)], candidates {key: text}"""
    L = layout or Layout(A, B)
    D, insns = dec or decode(A)
    fnd = []; cand = {}
    for src, tgt in sorted(A.rel.items()):
        if tgt < A.code_end: continue
        fsym, foff = A.sym(src)
        k = L.piece(tgt)
        if k is None: continue
        s, e, n = L.P[k]
        if n is None and k + 1 < len(L.P):                       # an address in a gap: computed ahead of the next object
            k += 1; s, e, n = L.P[k]
        elif k + 1 < len(L.P) and L.P[k + 1][2] in L.bpos and n in L.bpos and fsym in B.byname:
            # an address inside an object that the modular build's same instruction computes ahead of the NEXT object
            # (tbl[i - 1] with i from 1: gate b's `ahead` rule): it belongs to the next object, at a negative offset
            tb = B.rel.get(B.byname[fsym] + foff); s2, e2, n2 = L.P[k + 1]
            if tb is not None and tb != L.bpos[n] + (tgt - s) and tb == L.bpos[n2] + (tgt - s2): k += 1; s, e, n = s2, e2, n2
        if n is None: continue
        w0, w1 = L.window(k)
        if src < A.code_end:
            if src not in D: kind, size, text = 'addr', 0, '(not decoded)'
            else:
                ins, kind, size = D[src]; text = '%s %s' % (ins.mnemonic, ins.op_str)
        else: kind, size, text = 'addr', 0, '(pointer in data)'
        key = (kind, '%s+0x%x' % (fsym, foff), '%s%+#x' % (n, tgt - s))
        where = 'window [%s%+#x, %s%+#x)' % (n, w0 - s, n, w1 - s)
        if kind == 'fixed':
            if tgt < w0 or tgt + size > w1: fnd.append((key, '%s  %d bytes at %s; %s' % (text, size, key[2], where)))
            continue
        if kind == 'addr' and src < A.code_end and src in D:
            for v in lengths(insns.get(fsym, []), D[src][0], A.rel):
                if tgt + v > w1:
                    cand[('block',) + key[1:]] = '%s  length %#x from %s reaches past the window; %s' % (text, v, key[2], where); break
        if n.startswith('const_') and is_string(A.items[L.P[k][0]][0]): continue   # a string: read to its zero
        if w1 - max(e, tgt + 1) <= near or tgt < w0: cand[key] = '%s  %s; %s' % (text, key[2], where)
    return fnd, cand, L

def read_reviewed(path, prog):
    """{(kind, src, target): (line, reason)} of the reviewed list for prog.  A line names one site (`SRC -> OBJ+0xK`), or
    every site of a kind into one object, with their number (`*N -> OBJ`): the object's argument covers all its uses
    of that kind, and a change of their number (a site more or less) fails the line until it is reviewed again"""
    out = {}
    if not os.path.exists(path): return out
    for k, l in enumerate(open(path), 1):
        body = l.split('#')[0].strip()
        if not body: continue
        m = re.match(r'(CODE[12])\s+(index|addr|block)\s+(\S+)\s+->\s+(\S+)$', body)
        if not m or (m.group(3).startswith('*') and not re.fullmatch(r'\*\d+', m.group(3))) or (m.group(3).startswith('*') and not re.fullmatch(r'[A-Za-z_@.$][\w@.$]*', m.group(4))):
            raise SystemExit('%s:%d: not `PROG KIND SRC -> TARGET  # reason` (or `PROG KIND *N -> OBJECT  # reason`): %r' % (path, k, l.rstrip()))
        if '#' not in l or not l.split('#', 1)[1].strip(): raise SystemExit('%s:%d: a reviewed line needs its reason' % (path, k))
        if m.group(1) == prog: out[(m.group(2), m.group(3), m.group(4))] = (k, l.split('#', 1)[1].strip())
    return out

def target_object(t):
    return re.match(r'(.+?)[+-]0x', t).group(1)

def match_reviewed(cand, rev):
    """(unreviewed candidate keys, stale reviewed keys with the reason): a candidate is reviewed by its own line or by
    the `*N` line of its kind and object, whose N must be the number of such candidates"""
    groups = {}
    for key in cand: groups.setdefault((key[0], target_object(key[2])), []).append(key)
    unrev = []; used = set()
    for key in cand:
        if key in rev: used.add(key); continue
        g = (key[0], target_object(key[2])); w = [r for r in rev if r[0] == g[0] and r[2] == g[1] and r[1].startswith('*')]
        if w: used.add(w[0]); continue
        unrev.append(key)
    stale = []
    for r in rev:
        if r[1].startswith('*'):
            n = len(groups.get((r[0], r[2]), []))
            if n != int(r[1][1:]): stale.append((r, '%d sites of this kind now, the line says %s' % (n, r[1][1:])))
        elif r not in used: stale.append((r, 'no such candidate'))
    return sorted(unrev), sorted(stale)

def match_two(cand, base, own):
    """--ow2: (unreviewed, stale) with the lines of the default list (base) and of the OW2 list (own): a base line clears
    its candidate, its `*N` line a group of exactly N; only own's lines can be stale"""
    groups = {}
    for key in cand: groups.setdefault((key[0], target_object(key[2])), []).append(key)
    ok = {r for r in base if not r[1].startswith('*')} | {r for r in base if r[1].startswith('*') and len(groups.get((r[0], r[2]), [])) == int(r[1][1:])}
    rest = [k for k in cand if k not in ok and not any(r[1].startswith('*') and r in ok and r[0] == k[0] and r[2] == target_object(k[2]) for r in ok)]
    unrev, stale = match_reviewed({k: cand[k] for k in rest}, own)
    return unrev, stale

def game_symbol(prog):
    """--ow2: is a reference symbol the game's (names/<PROG>.csv, its constants and assembler modules), not the C
    library's"""
    import csv
    orig = {r['original'] for r in csv.DictReader(open(os.path.join(ROOT, 'names', prog + '.csv'), newline=''))}
    return lambda x: x in orig or x.startswith('const_') or bool(re.match(r'@a[0-9a-f]{5}\.|(DAT|B000|PTR|FUN|LAB)_', x))

def regress(L, A, B, name):
    """the B positions of L with the object `name` removed and the objects behind it in its part moved up by its size
    (the 4.A1 regression, re-created on the symbol table)"""
    pos = dict(L.bpos)
    if name not in pos: return None
    a = pos.pop(name); z = L.blen.get(name, 2)
    part = next(((b0, b1) for b0, b1, m, sg in B.parts if b0 <= a < b1), None)
    for n, b in list(pos.items()):
        if b > a and (part is None or b < part[1]): pos[n] = b - z
    return pos

SELF = {'CODE1': ('g_pad_00038a62', 'g_mouse_status_buttons'), 'CODE2': ('g_mouse_unused', 'g_mouse_status_buttons')}
SELF_FIXED = {'CODE2': ('DAT_0005cf51', 'DAT_0005cf50')}     # B330: the dword test of the one-byte door count

def self_check(A, B, prog, near, dec, L0):
    """([errors], [notes]): (1) the regression of lane 4.A1 re-created on the modular build's symbol table (the second
    word of the mouse status record removed, the objects behind it in its part moved up) must give an unreviewed
    candidate at g_mouse_status_buttons (pf_mouse_read_status returns its address; the callers read it as short[4]);
    (2) CODE2: B330's three bytes behind the door count removed the same way must make the dword test a FINDING (a fixed
    operand past the window); (3) the reviewed list must not cover the re-created candidate"""
    errs = []; notes = []
    rev = read_reviewed(REVIEWED, prog)
    import csv
    n2o = {r['new']: r['original'] for r in csv.DictReader(open(os.path.join(ROOT, 'names', prog + '.csv'), newline=''))}
    filler, rec = (n2o.get(x, x) for x in SELF[prog])
    pos = regress(L0, A, B, filler)
    if pos is None: return ['self-check: %s is not an object of the modular build (restored by lane 5.G)' % filler], notes
    f1, c1, L1 = audit(A, B, near, Layout(A, B, bpos=pos), dec)
    un, _ = match_reviewed(c1, rev)
    hit = [k for k in un if target_object(k[2]) == rec]
    if not hit: errs.append('self-check: the 4.A1 regression (%s removed) gives no unreviewed candidate at %s' % (filler, rec))
    else: notes.append('%s removed: %d unreviewed candidates at %s (%s)' % (filler, len(hit), rec, ', '.join('%s %s -> %s' % k for k in hit)))
    if prog in SELF_FIXED:
        gone, obj = SELF_FIXED[prog]
        pos = regress(L0, A, B, gone)
        if pos is None: errs.append('self-check: %s is not an object of the modular build' % gone)
        else:
            f2, c2, _ = audit(A, B, near, Layout(A, B, bpos=pos), dec)
            hit = [k for k, t in f2 if target_object(k[2]) == obj]
            if not hit: errs.append('self-check: %s removed gives no finding at %s (B330)' % (gone, obj))
            else: notes.append('%s removed: %d findings at %s (%s)' % (gone, len(hit), obj, ', '.join('%s %s -> %s' % k for k in hit)))
    return errs, notes

def dossier(prog, A, B, L, cand, rev, out):
    """one file per object with candidates: what lies behind / ahead of it in each build and every candidate site (the
    review's working sheet; written under build/, not committed)"""
    import csv
    nn = {r['original']: r['new'] for r in csv.DictReader(open(os.path.join(ROOT, 'names', prog + '.csv'), newline=''))}
    nm = lambda n: '%s (%s)' % (n, nn[n]) if n in nn and nn[n] != n else str(n)
    groups = {}
    for key, t in cand.items():
        obj = re.match(r'(.+?)[+-]0x', key[2]).group(1); groups.setdefault(obj, []).append((key, t))
    os.makedirs(out, exist_ok=True)
    for obj, lst in sorted(groups.items()):
        k = next(i for i, p in enumerate(L.P) if p[2] == obj); s0, e0, _ = L.P[k]; w0, w1 = L.window(k)
        with open(os.path.join(out, '%s-%s.txt' % (prog, obj)), 'w') as f:
            f.write('%s %s  module %s  A %08x..%08x (%d bytes)  B %s  window [%+#x, %+#x)\n' % (prog, nm(obj), A.module.get(obj, '-'), s0, e0, e0 - s0,
                    '%08x' % L.bpos[obj] if obj in L.bpos else '-', w0 - s0, w1 - s0))
            if obj.startswith('const_'): f.write('  content %r\n' % A.items[s0][0])
            for d in (1, 2, 3):
                if k + d < len(L.P):
                    q = L.P[k + d]; f.write('  A behind %d: %08x..%08x %s\n' % (d, q[0], q[1], nm(q[2]) if q[2] else '(gap %s)' % A.bytes(q[0], min(16, q[1] - q[0])).hex()))
            if obj in L.bpos:
                b = L.bpos[obj] + (e0 - s0)
                for d in range(3):
                    j = bisect.bisect_left([a for a, n, m in B.syms], b)
                    ss = sorted((a, n) for a, n, m in B.syms if a >= b)[:1]
                    if not ss: break
                    a2, n2 = ss[0]; f.write('  B behind: %08x %s (+%d)\n' % (a2, nm(n2), a2 - b)); b = a2 + 1
            if k:
                q = L.P[k - 1]; f.write('  A ahead: %08x..%08x %s\n' % (q[0], q[1], nm(q[2]) if q[2] else '(gap)'))
            for key, t in sorted(lst):
                fs = key[1].split('+')[0]
                f.write('  %-6s %-40s %s%s\n' % (key[0], nm(fs) + key[1][len(fs):], t, '   [reviewed]' if key in rev else ''))
    return len(groups)

def run(prog, ref, mod, near, reviewed_path, list_all, show_bounds, selfcheck, dossier_dir=None, ow2=None):
    a = lediff.build_paths(ref, prog); b = lediff.build_paths(mod, prog)
    A = lediff.Build(*a)
    # lane 5.W: the module splits of link/modular/splits.txt (the owner's rule of 2026-12-08) in the Watcom build, as gate
    # b attributes them - verified here as well (lediff.verify_split), a broken split fails the audit; the OW2 build
    # orders the objects by its own rules and is audited as it is linked
    splits = [] if ow2 else lediff.read_splits(os.path.join(ROOT, 'link', 'modular', 'splits.txt'), prog)
    B = lediff.Build(*b, statemap=lediff.read_statemap(os.path.join(ROOT, 'link', 'modular', 'statemap.txt'), prog), splits=splits)
    split_errs = B.split_errors + ['%s: %s' % (old, e) for old, news in B.splits for e in lediff.verify_split(A, B, old, news)]
    for e in split_errs: print('  SPLIT %s %s' % (prog, e))
    dec = decode(A)
    fnd, cand, L = audit(A, B, near, None, dec)
    rev = read_reviewed(reviewed_path, prog)
    if ow2:                                     # lane 5.J: the OW2 build - the game's accesses only, two lists
        game = game_symbol(prog)
        keep = lambda key: game(key[1].split('+')[0].split('-')[0]) and game(target_object(key[2]))
        fnd = [(k, t) for k, t in fnd if keep(k)]; cand = {k: t for k, t in cand.items() if keep(k)}
        own = read_reviewed(ow2, prog)
        unrev, stale = match_two(cand, rev, own); rev = {**rev, **own}
    else: unrev, stale = match_reviewed(cand, rev)
    bnd = L.boundaries()
    print('%s: %d data pieces, %d layout differences (window edges), %d relocations into data: %d findings, %d candidates (%d reviewed, %d unreviewed), %d stale reviewed lines'
          % (prog, len(L.P), len(bnd), sum(1 for t in A.rel.values() if t >= A.code_end), len(fnd), len(cand), len(cand) - len(unrev), len(unrev), len(stale)))
    for key, t in fnd: print('  FINDING %s %s %s -> %s: %s' % ((prog,) + tuple(key) + (t,)))
    for key in unrev: print('  UNREVIEWED %s %s %s -> %s    # %s' % ((prog,) + key + (cand[key],)))
    opn = sorted(k for k, (ln, why) in rev.items() if why.startswith('OPEN') and (not ow2 or k in cand or k[1].startswith('*')))
    for key in opn: print('  open (accepted, reaches other bytes): %s %s %s -> %s  # %s' % ((prog,) + key + (rev[key][1][:160],)))
    for key, why in stale: print('  STALE reviewed line %d: %s %s %s -> %s (%s)' % ((rev[key][0], prog) + key + (why,)))
    if list_all:
        for key in sorted(cand):
            if key in rev: print('  reviewed %s %s %s -> %s    # %s' % ((prog,) + key + (cand[key],)))
    if show_bounds:
        for addr, n1, n2, i in bnd:
            print('  edge %08x  %s | %s   B: %s %s' % (addr, n1 or '(gap)', n2 or '(gap)',
                  '%08x' % L.pb[i] if L.pb[i] is not None else '-', '%08x' % L.pb[i + 1] if L.pb[i + 1] is not None else '-'))
    ok = not fnd and not unrev and not stale and not split_errs
    if dossier_dir: print('  dossiers: %d objects in %s' % (dossier(prog, A, B, L, cand, rev, dossier_dir), dossier_dir))
    if selfcheck:
        errs, notes = self_check(A, B, prog, near, dec, L)
        for e in errs: print('  ' + e)
        print('  self-check: %s%s' % ('ok' if not errs else 'FAILED', ''.join('\n    ' + x for x in notes)))
        ok = ok and not errs
    return ok

def host_symbols(exe):
    """{name: [(address, size)]} of the data symbols of exe, and {'1' / '2': (start, end)} of the SDL program's data blocks
    (__pfprog<k>_data_start / _end; none in a host relink, which is one program)"""
    import subprocess
    out = subprocess.run(['nm', '-S', exe], capture_output=True, text=True).stdout
    syms, marks = {}, {}
    for l in out.splitlines():
        w = l.split()
        if len(w) in (3, 4) and w[-2] in 'dDbBrR': syms.setdefault(w[-1], []).append((int(w[0], 16), int(w[1], 16) if len(w) == 4 else None))
        m = re.match(r'__pfprog(\d)_data_(start|end)$', w[-1]) if w else None
        if m: marks.setdefault(m.group(1), {})[m.group(2)] = int(w[0], 16)
    blocks = {k: (v['start'], v['end']) for k, v in marks.items() if len(v) == 2}
    sec = re.search(r'\]\s+\.gamedata\s+\S+\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)\s', subprocess.run(['readelf', '-S', '-W', exe], capture_output=True, text=True).stdout)
    if sec: blocks['*'] = (int(sec.group(1), 16), int(sec.group(1), 16) + int(sec.group(2), 16))   # a host relink: its .gamedata
    return syms, blocks

def dos_map(prog):
    mp = {}
    for l in open(os.path.join(ROOT, 'build', 'modular-c', prog, 'link', 'CODE.MAP'), errors='replace'):
        m = re.match(r'0002:([0-9a-f]{8})[+*]?\s+(\S+)\s*$', l)
        if m: mp[m.group(2)] = int(m.group(1), 16)
    return mp

def host_distances(prog, syms, blocks, shift=None, skip=()):
    """lane 5.L: every data object of the DOS build's map (build/modular-c, which the host link follows) that is one symbol
    of the program's data in the executable lies at its map distance from the next such object - all objects, not only
    the pairs of adjacent.txt (tools/port/hostprog.py data_layout keeps the distances).  shift (the self-check): (name, k),
    every object from name on moved by k bytes.  Returns (pairs checked, [differences], note)"""
    mp = dos_map(prog)
    lo, hi = blocks.get(prog[-1], blocks.get('*', (0, 1 << 32)))
    at = {}
    for n in mp:
        v = [a for a, z in syms.get(n, []) if lo <= a < hi]
        if len(v) == 1 and n not in skip: at[n] = v[0]
    if shift:
        for n in [n for n in at if mp[n] >= mp[shift[0]]]: at[n] += shift[1]
    order = sorted(at, key=lambda n: mp[n])
    bad = ['%s %s -> %s: %+#x in the DOS map, %+#x here' % (prog, a, b, mp[b] - mp[a], at[b] - at[a]) for a, b in zip(order, order[1:]) if mp[b] - mp[a] != at[b] - at[a]]
    return max(len(order) - 1, 0), bad, '%s: %d of the map\'s %d data objects are one symbol of the program here' % (prog, len(at), len(mp))

def native64_objects(exe, prog):
    """lane 5.U (--bits64): the objects the 64-bit build places out of the map's order (tools/port/sdlprog.py bits64_twin
    writes them to <dir of EXE>/<PROG>/native64.txt: the objects whose 64-bit size is not their 32-bit one); the rule of
    docs/refactor/bits64-inventory.md section 4 item 5 - each must be an object of the refactor, absent from the
    reference image.  Returns (names, [rule broken])"""
    p = os.path.join(os.path.dirname(exe), prog, 'native64.txt')
    names = open(p).read().split() if os.path.exists(p) else []
    ref = ref_symbols(prog)
    return names, ['%s %s: out of the map\'s order in the 64-bit build but an object of the reference image' % (prog, n) for n in names if n in ref]

def ref_symbols(prog):
    """the symbols of the reference image (lane 6.U: a function of its own, tools/port/dosfacts.py records and replays it)"""
    a = lediff.build_paths(os.path.join(ROOT, 'build', 'ref', 'src', 'build'), prog)
    return {n for x, n, m in lediff.Build(*a).syms}

def host_pairs(exe, progs=('CODE1', 'CODE2'), native=False, bits64=False):
    """--host EXE (lane 5.J; `make layout-audit SDL=1`, gate row `layout-audit SDL`): the host programs (the SDL program,
    gcc) lay the game's data out as the DOS build's map does (tools/port/hostprog.py data_layout: one section per object,
    alignment 1, a linker script in map order; since lane 5.L each object followed by the bytes the map has behind it).
    Checked here: (1, lane 5.L) every data object of the map that is one symbol of the program's data at its map distance
    from the next one (host_distances), with a negative self-check - B162's pair re-created (the objects from
    g_drop_member_prompt on moved 6 bytes nearer, as the link of lane 5.J had them) must be a difference; (2, lane 5.J)
    every pair of link/modular/adjacent.txt (A, then B behind it, read through A) at its distance, state members
    included; (3) the mouse driver record (struct mouse_record, read through two addresses) one object of its size.  The
    symbols are the programs' original names; in the SDL program each program's own data block
    (__pfprog<k>_data_start / _end) is searched, a host relink holds one program (`--host-build`: the two of `make
    HOST=1`)"""
    import csv
    syms, blocks = host_symbols(exe)
    ok = True; n = 0; notes = []; nd = 0
    for prog in progs:
        n2o = {r['new']: r['original'] for r in csv.DictReader(open(os.path.join(ROOT, 'names', prog + '.csv'), newline=''))}
        n64, broken = native64_objects(exe, prog) if bits64 else ([], [])
        for x in broken: ok = False; print('  HOST LAYOUT ' + x)
        if bits64: notes.append('%s 64-bit: %d objects of the refactor hold native pointers, out of the map\'s order (none of the reference image): %s' % (prog, len(n64), ' '.join(n64)))
        k, bad, note = host_distances(prog, syms, blocks, skip=set(n64))
        nd += k; notes.append(note)
        for x in bad: ok = False; print('  HOST LAYOUT ' + x)
        if not k: ok = False; print('  HOST LAYOUT %s: no data object of the map found in %s' % (prog, exe))
        # the self-check: B162's six bytes removed again (CODE2), or one byte in the middle of the data (CODE1)
        mp = dos_map(prog)
        target = n2o.get('g_drop_member_prompt') if prog == 'CODE2' else None
        if not target or len(syms.get(target, [])) < 1:
            cand = sorted((x for x in mp if len(syms.get(x, [])) == 1), key=lambda x: mp[x]); target = cand[len(cand) // 2] if cand else None
        sk, sbad, _ = host_distances(prog, syms, blocks, shift=(target, -6)) if target else (0, [], '')
        if not any(' -> %s:' % target in x for x in sbad):
            ok = False; print('  HOST LAYOUT self-check %s: the objects from %s moved 6 bytes are not found' % (prog, target))
        else: notes.append('self-check %s: %s moved 6 bytes nearer - found (%s)' % (prog, target, next(x for x in sbad if ' -> %s:' % target in x)))
        smap = lediff.read_statemap(os.path.join(ROOT, 'link', 'modular', 'statemap.txt'), prog)
        lo, hi = blocks.get(prog[-1], blocks.get('*', (0, 1 << 32)))
        def dos(x):
            if x in mp: return mp[x]
            if x in smap: o, off, z = smap[x]; return mp[o] + off if o in mp else None
        def host(x):
            if x in smap: o, off, z = smap[x]; x = o
            else: off = 0
            v = [a for a, z in syms.get(x, []) if lo <= a < hi]
            return (v[0] + off) if len(v) == 1 else None
        for l in open(os.path.join(ROOT, 'link', 'modular', 'adjacent.txt')):
            w = l.split('#')[0].split()
            if len(w) < 2 or not w[0].startswith(prog + ':'): continue
            a, b = n2o.get(w[0].split(':', 1)[1], w[0].split(':', 1)[1]), n2o.get(w[1], w[1])
            da, db, ha, hb = dos(a), dos(b), host(a), host(b)
            if None in (da, db): notes.append('%s %s %s: not in the DOS map' % (prog, w[0], w[1])); continue
            if None in (ha, hb): notes.append('%s %s %s: not one symbol of the program (skipped)' % (prog, w[0], w[1])); continue
            n += 1
            if db - da != hb - ha: ok = False; print('  HOST LAYOUT %s %s -> %s: %+#x in the DOS map, %+#x in %s' % (prog, w[0], w[1], db - da, hb - ha, exe))
        rec = [a for a, z in syms.get('g_mouse_driver', []) if lo <= a < hi]
        if len(rec) != 1: ok = False; print('  HOST LAYOUT %s g_mouse_driver: %d symbols, want one object' % (prog, len(rec)))
        if native:                              # lane 5.P: the direct backend's own definitions
            nok, nn = native_check(exe, prog, syms, blocks); ok = ok and nok; notes += nn
    for x in notes: print('  note: ' + x)
    print('host layout (%s): %d objects at their DOS map distances, %d adjacent pairs, the mouse record one object per program%s: %s' % (os.path.relpath(exe, ROOT) if exe.startswith(ROOT) else os.path.basename(exe), nd, n,
          ', the direct backend\'s own objects checked' if native else '', 'PASS' if ok else 'FAIL'))
    return ok

def native_objects(exe, prog, mp):
    """lane 5.P: the data objects of the DOS map that the direct backend defines itself (src/platform/native/native.c,
    compiled per program beside EXE: <dir of EXE>/<PROG>/native.o) - what the DOS backend's objects define there (the tick
    count, the mouse driver record).  [] when the object is not there"""
    import subprocess
    o = os.path.join(os.path.dirname(exe), prog, 'native.o')
    if not os.path.exists(o): return None
    out = subprocess.run(['nm', o], capture_output=True, text=True).stdout
    return sorted({w[2] for w in (l.split() for l in out.splitlines()) if len(w) == 3 and w[1] in 'dDbBrR' and w[2] in mp})

def native_check(exe, prog, syms, blocks):
    """lane 5.P (`make layout-audit SDL=1`, BACKEND=direct: gate rows `layout-audit SDL direct` / `... direct clang`): the
    direct program defines in src/platform/native what the DOS backend defined (5.K / 5.M); each such object of the DOS map
    must be one symbol of the program's data block, so that host_distances holds it at its map distance (an object
    defined twice, or as statics, is not checked there and would not be found), and the mouse record must be among them
    (the engine reads it through two addresses, short[3] / short[4]).  Negative self-check: each object moved 6 bytes
    nearer must be a difference, and the mouse record left out of the symbols must fail the one-object test.
    Returns (ok, notes)"""
    mp = dos_map(prog); lo, hi = blocks.get(prog[-1], blocks.get('*', (0, 1 << 32)))
    nat = native_objects(exe, prog, mp)
    if nat is None: print('  NATIVE %s: no %s/native.o beside %s (not the direct build?)' % (prog, prog, exe)); return False, []
    ok = True; notes = []
    one = lambda s, n: len([a for a, z in s.get(n, []) if lo <= a < hi]) == 1
    for n in nat:
        if not one(syms, n): ok = False; print('  NATIVE %s %s: defined by the direct backend, not one symbol of the program\'s data' % (prog, n))
    if 'g_mouse_driver' not in nat: ok = False; print('  NATIVE %s: the direct backend does not define the mouse record g_mouse_driver' % prog)
    for n in nat:
        k, bad, _ = host_distances(prog, syms, blocks, shift=(n, -6))
        if not any(' -> %s:' % n in x for x in bad): ok = False; print('  NATIVE self-check %s: %s moved 6 bytes nearer is not found' % (prog, n))
    s2 = {n: v for n, v in syms.items() if n != 'g_mouse_driver'}
    if one(s2, 'g_mouse_driver'): ok = False; print('  NATIVE self-check %s: the mouse record left out is not found' % prog)
    notes.append('native %s: %d objects of the direct backend (%s), each one symbol at its DOS map distance; self-check: each moved 6 bytes found, the record left out found'
                 % (prog, len(nat), ' '.join(nat)))
    return ok, notes

def host_build_exes(argv):
    """--host-build [--cc=clang] (`make layout-audit HOST=1`, gate row `layout-audit HOST`): the two programs `make HOST=1`
    builds (tools/port/hosttest.py build_programs: the first integration test of each program with the fake backend)"""
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'port'))
    import testrun as T
    cc = next((a.split('=', 1)[1] for a in argv if a.startswith('--cc=')), 'gcc')
    root = os.path.join(ROOT, 'build', 'port', 'host', 'i386' + ('' if cc == 'gcc' else '-' + cc))
    out = []
    for prog in ('CODE.1', 'CODE.2'):
        t = next(t for t in T.manifest() if t.program and prog in t.progs and t.opt.get('backend') == 'fake')
        out.append((os.path.join(root, T.PDIR[prog], 'relink', t.name, 'relink'), T.PDIR[prog]))
    return out

def main(argv):
    opts = {'--prog': None, '--ref': os.path.join(ROOT, 'build', 'ref', 'src', 'build'), '--mod': os.path.join(ROOT, 'build', 'modular'),
            '--reviewed': REVIEWED, '--near': '16', '--dossier': None}
    if '--host' in argv:                        # lane 6.U: --standalone, the DOS build's facts from link/facts (or recorded)
        sys.path.insert(0, os.path.join(ROOT, 'tools', 'port')); import dosfacts
        sys.modules.setdefault('layoutaudit', sys.modules[__name__]); dosfacts.auto(argv)   # (install wraps this module's dos_map, ref_symbols)
    if '--host' in argv: return 0 if host_pairs(argv[argv.index('--host') + 1], native='--native' in argv, bits64='--bits64' in argv) else 1
    if '--host-build' in argv: return 0 if all([host_pairs(e, (p,)) for e, p in host_build_exes(argv)]) else 1
    if '--ow2' in argv: argv.remove('--ow2'); opts['--mod'] = os.path.join(ROOT, 'build', 'ow2'); opts['ow2'] = REVIEWED_OW2; argv.append('--no-self-check')
    flags = set()
    while argv:
        x = argv.pop(0)
        if x in opts: opts[x] = argv.pop(0)
        elif x in ('--list', '--boundaries', '--self-check', '--no-self-check'): flags.add(x)
        else: print(__doc__); return 2
    progs = [opts['--prog']] if opts['--prog'] else ['CODE1', 'CODE2']
    ok = True
    for p in progs:
        ok = run(p, opts['--ref'], opts['--mod'], int(opts['--near'], 0), opts['--reviewed'], '--list' in flags, '--boundaries' in flags,
                 '--no-self-check' not in flags, opts['--dossier'], opts.get('ow2')) and ok
    print('layout audit%s: %s' % (' (OW2)' if opts.get('ow2') else '', 'PASS' if ok else 'FAIL'))
    return 0 if ok else 1

if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
