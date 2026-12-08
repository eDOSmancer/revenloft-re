#!/usr/bin/env python3
"""Compare two builds of a program: gates a, a' and b of docs/REFACTOR.md (5.2-5.4).

usage: tools/refactor/lediff.py A B --prog PROG [options]      A, B: build directories (the `build/` of a checkout)
       tools/refactor/lediff.py EXE_A MAP_A EXE_B MAP_B [options]
       tools/refactor/lediff.py keep BUILD DEST                copy the programs, maps and objects of BUILD to DEST
                                                               (only if both SHA-1 match expected.sha1; up to phase 2
                                                               `make reference` - from phase 3 the reference is the build
                                                               of tag phase2, tools/refactor/reference.py)
  A build directory holds CODE.n and CODEn/link/ (CODE.MAP, LINK.LNK and the linked objects); with EXE/MAP pairs the
  objects are looked for next to the map.
options:
  --prog CODE1|CODE2   which program (with build directories)
  --names-a CSV, --names-b CSV
                       the names that build's map uses are the `new` names of this table (names/<PROG>.csv format:
                       columns original, new); they are compared as the `original` names.  Without it the map's names
                       are taken as they are.  (The exact build's map always has original names: tools/build.py
                       translates them back.)
  --allow FILE         the symbols that are allowed to differ (link/modular/allow.txt: one per line,
                       `[CODE1:|CODE2:]NAME STEP TEST[,TEST...]`, '#' comments; NAME original or new - with --prog
                       new names are translated through names/<PROG>.csv; a name the program does not know is not
                       its symbol).  An allowed symbol may also be missing in B (a function that was removed), its
                       constants are not compared and, with --require-layout, it may move.  Entries that are still
                       equivalent are reported (informational)
  --require-layout     fail also if a data symbol moved (default: the data layout is a verdict, not a condition)
  --adjacent FILE      pairs of objects the original reads across at run time (link/modular/adjacent.txt:
                       `[CODE1:|CODE2:]FIRST SECOND Bnnn`): SECOND must lie at the same distance behind FIRST in B
  --fillers FILE       objects of the original image that were alignment filler, or that nothing refers to, and that
                       the sources no longer define (link/modular/fillers.txt: `[CODE1:|CODE2:]NAME STEP  # note`, lane
                       4.A1: the data layout is no longer the original's).  A listed object that B does not have is not
                       missing when no relocation of A points into it (shown from the build: an object some code or data
                       of A refers to is refused, `fillers: BROKEN`, gate b fails).  The compiler's alignment gaps
                       then lie elsewhere in B and carry no name: a data object whose extent in B is 1 to 3 bytes (of
                       any content: the compiler's buffer) longer than in A, up to a next symbol on an even address, is compared at its size in A (only
                       while B lacks a listed filler).  A listed object that B still has is compared as any other
  B built with C references of assembler routines (tools/build.py --impl c, `make IMPL=c`: B's link directory has
  IMPL.TXT): the routines it lists as replaced are allowed to differ (the C version has their name, the assembler
  version is there as NAME_asm, a symbol only in B), and the local data labels it made public are not symbols of B
  (they would cut the extent of the data object ahead of them); a reference into a renamed routine's extent other
  than its entry (a local helper behind it) is compared as one into the original name, an entry into NAME_asm
  remains a difference (a caller that would still run the assembler version)
  --statemap FILE      the state objects of step 3.10 (link/modular/statemap.txt: `[CODE1:|CODE2:]OLD OBJECT OFFSET SIZE`,
                       names new or original): in B the global OLD of A is the member of OBJECT at OFFSET.  B's symbol
                       OBJECT is replaced by one symbol per member, named OLD, at OBJECT + OFFSET (the members cover
                       OBJECT without a gap; a map whose sizes do not add up to OBJECT's extent is an error): a relocation
                       into a member is compared as OLD + the offset inside the member, a member's bytes / size as OLD's.
                       So a function whose bytes are the same and whose relocations agree after the map is equivalent, and
                       a member is compared with the original object as any data object is (same size; initial contents)
  --statemap-a FILE [--names-csv-a CSV]
                       the same for side A (gate b4, lane 4.X4: A = the build of tag phase3 with tag phase3's statemap.txt,
                       its new names read through tag phase3's names table CSV): A's state objects stand for their members
                       as B's do.  A member's identity is its original name (names database, column original); a relocation
                       is equal when it points at the same original + the same offset inside it on both sides - whichever
                       state object holds the member, at which offset, or whether it is a member on one side and a global
                       of its own on the other.  Nothing else changes: another member or another offset inside it, any
                       byte outside a relocated field (another instruction, operand size, addressing form - a base
                       register with a disp8 instead of an absolute disp32 changes the bytes and the length) differs.
                       A member name that is also a symbol of its own in the same build is an error (state objects BROKEN)
  --callmap FILE      the platform pass-throughs of step 3.14 (link/modular/callmap.txt: `[CODE1:|CODE2:]E P`, names
                       new or original): in B the function E of the engine or res layer stands for the platform function
                       P of A.  The gate first verifies each entry from B's linked code: E must be a pure pass-through
                       to P - its bytes (alignment filler trimmed) are `jmp P`, or, for a function of k > 0 stack
                       arguments (-3s), k times `push dword [esp+4k]`, `call P`, `add esp,4k`, `ret` - nothing else, so
                       E hands P the caller's arguments unchanged, returns P's result in the registers P leaves and
                       touches no other register or memory; an entry that fails is an error (`call map: BROKEN`, gate
                       b fails).  Then a call or jmp (rel32) of a function of B to E counts as one to P, so a function
                       whose only change is that a call's target moved from P to its pass-through E is equivalent (no
                       allow-list line).  Only direct calls and jumps are mapped: an address of E taken as data is
                       still compared as E
  --splits FILE        approved module splits (link/modular/splits.txt: `[CODE1:|CODE2:]OLD STEP NEW1 NEW2 ...`; the owner's
                       rule of 2026-12-08, docs/refactor/phase4-rules.md section 8): B links the objects NEW1 NEW2 ... (in this
                       order, one behind the other) where A has the module OLD.  The split is first verified over the old
                       module's address range, code and data (verify_split): the new parts lie where the unsplit module
                       would lie and end where it would end, every symbol of the old module at the same offset in the range
                       and no other, the fixup records the same set (a target inside the range at the same offset, one
                       outside the same symbol + offset), every loaded byte the same but the fields of those fixups and the
                       rel32 displacement of a call / jmp / jcc out of the range to the same symbol + offset.  Any difference
                       fails the gate (`splits: BROKEN`), and so does a failing case of the rule's self-test
                       (tools/refactor/splitrule.py).  Then the new objects are attributed as OLD (one module, one part per
                       segment, one code object), so that every symbol's extent and every reference read as unsplit.  A
                       module that is not listed is compared as before
  --list               list every difference, not only the first ones

Verdicts:
  a   file          the two files are byte-identical
  a'  loaded image  same objects, same page bytes, same SET of relocations: the program in memory is identical; only
                    the order of the relocation records in the file may differ (what a moved LEDATA record cut gives)
  b   functions     every public code symbol of the game's objects in A exists in B with the same bytes once (1) a
                    relocated field is compared by its target - "symbol+offset" through the name map, or for a
                    target in CONST / CONST2 the constant's content and the offset into it; (2) a differing rel32
                    field of call / jmp / jcc, or a rel8 jump into another symbol, points at the same symbol+offset;
                    trailing alignment filler (90, 8b c0, 8d 40 00, ..., 00) is not compared.  Local symbols the
                    objects declare (LPUBDEF) split the extents further.
      data objects  every public symbol of _DATA (and the other initialised segments) of the game's objects: the
                    same size and bytes, relocated fields compared as in (1).  A data object's extent ends at the next
                    symbol or at the end of its object's part of the segment, whichever comes first (alignment gaps and
                    what the linker puts behind it are not its bytes); a part that begins ahead of its object's first
                    symbol (an assembler file's local data, statics) gets a symbol `@object.SEGMENT` of its own; so does
                    the code of a game assembler object ahead of its first public symbol (local routines), as
                    LAB_<object address> (e.g. LAB_00042620 for a42620), compared as a function
      uninitialised every public symbol of _BSS of the game's objects: exists in B, with the same size (same extent rule)
      constants     the unnamed constants (CONST, CONST2: string literals and the like, cut at every address a
                    relocation points to, alignment bytes behind a string removed) are the same multiset of contents;
                    constants that only allowed symbols refer to are left out
      data layout   every data / uninitialised symbol of A at the same address in B (a verdict: b allows moves; the
                    relocations of (1) are what keeps the references, by symbol + offset)
      new data      the data objects of game objects only B has are listed with their sizes
Exit status: 0 if b holds (functions not on the allow-list, data objects, uninitialised, constants; with
--require-layout also the data layout), 1 if not, 2 on a usage error.
"""
import sys, os, re, struct, bisect, csv
from collections import Counter

class LE:
    def __init__(self, path):
        b = self.b = open(path, 'rb').read(); le = struct.unpack_from('<I', b, 0x3c)[0]
        if b[le:le + 2] != b'LE':                       # bound with a DOS extender: the LE header follows the loader
            le = -1
            while True:
                le = b.find(b'LE\0\0\0\0\0\0', le + 1)
                if le < 0: raise SystemExit(path + ': no LE header')
                if struct.unpack_from('<I', b, le + 0x28)[0] == 4096: break
        self.le = le
        g = lambda o: struct.unpack_from('<I', b, le + o)[0]
        self.npages, self.psize, self.lastpage = g(0x14), g(0x28), g(0x2c)
        objtab, nobj, fpt, frt, dpo = g(0x40), g(0x44), g(0x68), g(0x6c), g(0x80)
        self.header = b[le:le + 0xac]
        self.objs = [struct.unpack_from('<6I', b, le + objtab + 24 * i) for i in range(nobj)]      # vsize, base, flags, pageidx, npages, reserved
        dpo = len(b) - ((self.npages - 1) * self.psize + self.lastpage)   # the pages end the file (the header's offset counts from the stub the image was linked behind)
        self.pages = [b[dpo + i * self.psize: dpo + (i + 1) * self.psize if i + 1 < self.npages else dpo + i * self.psize + self.lastpage] for i in range(self.npages)]
        offs = struct.unpack_from('<%dI' % (self.npages + 1), b, le + fpt)
        self.fix = []                                                                                # per page: [(srcoff, type, flags, tobj, toff)] in file order
        for i in range(self.npages):
            p = le + frt + offs[i]; e = le + frt + offs[i + 1]; L = []
            while p < e:
                st, fl = b[p], b[p + 1]; so = struct.unpack_from('<h', b, p + 2)[0]; p += 4
                if fl & 3: raise SystemExit('fixup with a non-internal target')
                if fl & 0x40: to = struct.unpack_from('<H', b, p)[0]; p += 2
                else: to = b[p]; p += 1
                off = 0
                if st & 0xf != 2:
                    if fl & 0x10: off = struct.unpack_from('<I', b, p)[0]; p += 4
                    else: off = struct.unpack_from('<H', b, p)[0]; p += 2
                L.append((so, st, fl & ~0x10, to, off))
            self.fix.append(L)
    def addr_of_page(self, i):
        for vsize, base, flags, pidx, n, _ in self.objs:
            if pidx - 1 <= i < pidx - 1 + n: return base + (i - (pidx - 1)) * self.psize
    def memory(self):
        """[(base, bytearray)] per object and the relocations {address: target address}"""
        mem = []; rel = {}
        for vsize, base, flags, pidx, n, _ in self.objs:
            m = bytearray(b''.join(self.pages[pidx - 1:pidx - 1 + n])); m += bytes(max(0, vsize - len(m))); mem.append((base, m))
        for i, L in enumerate(self.fix):
            a = self.addr_of_page(i)
            for so, st, fl, to, off in L:
                if st & 0xf == 7: rel[a + so] = self.objs[to - 1][1] + off
        return mem, rel

def readmap(path):
    """[(seg, off, name, module)] sorted"""
    out = []; mod = None
    for l in open(path, errors='replace'):
        m = re.match(r'Module: (\S+?)\.OBJ', l)
        if m: mod = m.group(1).lower(); continue
        m = re.match(r'(000[12]):([0-9a-f]{8})[*+]?\s+(\S+)', l)
        if m and mod: out.append((int(m.group(1)), int(m.group(2), 16), m.group(3), mod))
    return sorted(out)

def mapsegments(path):
    """{segment name: (object number, offset, size)}"""
    out = {}
    for l in open(path, errors='replace'):
        m = re.match(r'(\S+)\s+\S+\s+(?:\S+\s+)?(000[12]):([0-9a-f]{8})\s+([0-9a-f]{8})\s*$', l)
        if m: out[m.group(1)] = (int(m.group(2)), int(m.group(3), 16), int(m.group(4), 16))
    return out

GAME = re.compile(r'[ma][0-9a-f]{5}$|xib$')      # the game's own objects (the C library's modules have other names)

def local_symbols(lk, objs, start):
    """[(address, name, module)] of the LPUBDEF records of the objects in the link directory lk, placed as WLINK places
    them (LINK.LNK order, each segment part at its alignment relative to the segment); [] if the objects are missing"""
    sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    import alignpin
    lnk = os.path.join(lk, 'LINK.LNK')
    if not os.path.exists(lnk): return []
    files = [l.split(None, 1)[1].strip() for l in open(lnk) if l.lower().startswith('file ')]
    if not all(os.path.exists(os.path.join(lk, f)) for f in files): return []
    cur = dict(start); out = []
    for f in files:
        b = open(os.path.join(lk, f), 'rb').read(); mod = os.path.splitext(f)[0].lower(); bases = [None]
        for name, length, align, recs, refs, fixed in alignpin.segments(os.path.join(lk, f)):
            if name not in cur: bases.append(None); continue
            base = start[name] + (cur[name] - start[name] + align - 1) // align * align; cur[name] = base + length; bases.append(base)
        for t, d in alignpin.records(b):
            if t in (0xb6, 0xb7):
                g, p = alignpin.idx(d, 0); si, p = alignpin.idx(d, p)
                if si == 0: p += 2
                while p < len(d):
                    nm = d[p + 1:p + 1 + d[p]].decode('latin1'); p += 1 + d[p]
                    off = struct.unpack_from('<I' if t & 1 else '<H', d, p)[0]; p += 4 if t & 1 else 2; _, p = alignpin.idx(d, p)
                    if si < len(bases) and bases[si] is not None: out.append((bases[si] + off, nm, mod))
    return out

def contributions(lk, start):
    """[(base, end, module, segment)] of every object's part of a segment other than the code (_TEXT, BEGTEXT), placed
    as WLINK places them (LINK.LNK order, each part at its SEGDEF alignment): the extent of a data object ends with its
    object's part, so that alignment gaps and whatever the linker puts behind it are not part of it; [] if the objects
    are missing"""
    sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    import alignpin
    lnk = os.path.join(lk, 'LINK.LNK')
    if not os.path.exists(lnk): return []
    files = [l.split(None, 1)[1].strip() for l in open(lnk) if l.lower().startswith('file ')]
    if not all(os.path.exists(os.path.join(lk, f)) for f in files): return []
    cur = dict(start); out = []
    for f in files:
        for name, length, align, recs, refs, fixed in alignpin.segments(os.path.join(lk, f)):
            if name not in cur: continue
            base = start[name] + (cur[name] - start[name] + align - 1) // align * align; cur[name] = base + length
            if name not in ('_TEXT', 'BEGTEXT') and length: out.append((base, base + length, os.path.splitext(f)[0].lower(), name))
    return sorted(out)

def object_bases(lk, start):
    """[(address, module)] where each object of the link directory lk starts in _TEXT (placed as WLINK places it)"""
    sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    import alignpin
    lnk = os.path.join(lk, 'LINK.LNK')
    if not os.path.exists(lnk) or '_TEXT' not in start: return []
    files = [l.split(None, 1)[1].strip() for l in open(lnk) if l.lower().startswith('file ')]
    if not all(os.path.exists(os.path.join(lk, f)) for f in files): return []
    cur = start['_TEXT']; out = []
    for f in files:
        for name, length, align, recs, refs, fixed in alignpin.segments(os.path.join(lk, f)):
            if name != '_TEXT': continue
            base = start['_TEXT'] + (cur - start['_TEXT'] + align - 1) // align * align; cur = base + length
            out.append((base, os.path.splitext(f)[0].lower()))
    return out

def placement(lk, start):
    """[(base, end, module, segment, alignment, cur, segment start)] of every object's part of every segment the map
    names (code too, empty parts too), placed as WLINK places them (LINK.LNK order, each part at its SEGDEF alignment
    from cur, the end of whatever lies ahead of it in that segment); [] if the objects are missing (--splits)"""
    sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    import alignpin
    lnk = os.path.join(lk, 'LINK.LNK')
    if not os.path.exists(lnk): return []
    files = [l.split(None, 1)[1].strip() for l in open(lnk) if l.lower().startswith('file ')]
    if not all(os.path.exists(os.path.join(lk, f)) for f in files): return []
    cur = dict(start); out = []
    for f in files:
        for name, length, align, recs, refs, fixed in alignpin.segments(os.path.join(lk, f)):
            if name not in cur: continue
            base = start[name] + (cur[name] - start[name] + align - 1) // align * align
            out.append((base, base + length, os.path.splitext(f)[0].lower(), name, align, cur[name], start[name])); cur[name] = base + length
    return out

SPLIT_LINE = re.compile(r'(?:(CODE[12]):)?([A-Za-z_]\w*)\s+([45]\.[A-Z][0-9]*[a-z]?)\s+((?:[A-Za-z_]\w*\s+)+[A-Za-z_]\w*)\s*$')

def read_splits(path, prog=None):
    """[(old module, [new objects in link order])] of a split list (link/modular/splits.txt, `[CODE1:|CODE2:]OLD STEP
    NEW1 NEW2 ...`: the owner's rule of 2026-12-08, docs/refactor/phase4-rules.md section 8) for prog; object names in
    lower case as the map gives them"""
    out = []
    if not path or not os.path.exists(path): return out
    for k, l in enumerate(open(path), 1):
        l = l.split('#')[0].strip()
        if not l: continue
        m = SPLIT_LINE.match(l)
        if not m: raise SystemExit('%s:%d: not `[CODE1:|CODE2:]OLD STEP NEW1 NEW2 ...`: %r' % (path, k, l))
        news = [x.lower() for x in m.group(4).split()]
        if len(set(news)) != len(news): raise SystemExit('%s:%d: an object named twice' % (path, k))
        if m.group(1) and prog and m.group(1) != prog: continue
        out.append((m.group(2).lower(), news))
    return out

def applied_splits(linked, splits):
    """([(old, news)] of the listed splits whose new objects a build links, [errors]): a split counts when one of its
    new objects other than the old module's own name is linked, and then all of them must be"""
    out = []; errs = []
    for old, news in splits or ():
        if not any(x in linked for x in news if x != old): continue          # not split in this build
        miss = [x for x in news if x not in linked]
        if miss: errs.append('%s: the split is incomplete, %s not linked' % (old, ' '.join(miss))); continue
        out.append((old, news))
    return out, errs

FIELD = {0: 1, 2: 2, 3: 4, 5: 2, 6: 6, 7: 4, 8: 4}                # LE fixup source type -> bytes of the field it writes

def split_ranges(side, objs):
    """({segment: (start, end, alignment of the first part, cur ahead of it, segment start)}, [errors]) of the parts of
    the objects objs in side.rawparts: in each segment they must follow one another (no other object's non-empty part
    between them); empty parts are left out"""
    out = {}; errs = []
    for sg in sorted({p[3] for p in side.rawparts if p[2] in objs and p[1] > p[0]}):
        ps = sorted(p for p in side.rawparts if p[3] == sg and p[1] > p[0])
        ks = [k for k, p in enumerate(ps) if p[2] in objs]
        if ks != list(range(ks[0], ks[-1] + 1)):
            errs.append('%s: another object lies between its parts (%s)' % (sg, ' '.join(ps[k][2] for k in range(ks[0], ks[-1] + 1) if ps[k][2] not in objs)))
        f = ps[ks[0]]; out[sg] = (f[0], ps[ks[-1]][1], f[4], f[5], f[6])
    return out, errs

def asm_name(S, n): return n[:-4] if n.endswith('_asm') and n[:-4] in S.replaced else n

def verify_split(A, B, old, news):
    """[] if B's objects news (a listed split, --splits) are the module old of A as WLINK would have linked it at their
    place, else the differences.  Over the old module's address range, per segment (code and data):
      - placement: the new objects' parts follow one another, the first lies where the old module's part would lie (its
        alignment applied to what ends ahead of it) and the last ends where the old one would end (the same length):
        nothing outside the range moves, whether the module is split or not;
      - symbols: every symbol of the map and every local symbol of the old module at the same offset in the range (so
        at the address it has unsplit), and no other symbol in the range;
      - fixups: the records whose field lies in the range, the same set on both sides - same offset, type and flags,
        and a target in the range at the same offset of the same segment, one outside it the same symbol + offset
        (gate b's rule for references out of a module that moved);
      - bytes: every loaded byte the same, except inside a fixup's field (compared as above) and the rel32 field of a
        call / jmp / jcc (e8, e9, 0f 8x, the opcode the same on both sides) whose targets both lie outside the range and
        are the same symbol + offset (no call map): the displacement WLINK writes for the unsplit module at B's place.
    The module as a whole may lie elsewhere in B than in A, as any module may under gate b."""
    objs_a = set(news) | {old}; ra, ea = split_ranges(A, objs_a); rb, eb = split_ranges(B, set(news))
    errs = ['A: ' + e for e in ea] + ['B: ' + e for e in eb]
    if sorted(ra) != sorted(rb): return errs + ['segments %s in A, %s in B' % (' '.join(sorted(ra)), ' '.join(sorted(rb)))]
    def where(rr, t):
        for sg, (s0, s1) in ((sg, r[:2]) for sg, r in rr.items()):
            if s0 <= t < s1: return (sg, t - s0)
    for sg in sorted(ra):
        a0, a1, al_a, cur_a, st_a = ra[sg]; b0, b1, al_b, cur_b, st_b = rb[sg]
        want = st_b + (cur_b - st_b + al_a - 1) // al_a * al_a
        if b0 != want: errs.append('%s: starts at %08x, the old module would start at %08x' % (sg, b0, want))
        if b1 - b0 != a1 - a0: errs.append('%s: %d bytes, the old module %d' % (sg, b1 - b0, a1 - a0))
        n = min(a1 - a0, b1 - b0)
        # (IMPL=c: an assembler routine a C reference replaces is NAME_asm in the range - the name lediff gives it there)
        sa = {(a - a0, asm_name(A, nm)) for a, nm, m in A.mapsyms if a0 <= a < a1}; sb = {(a - b0, asm_name(B, nm)) for a, nm, m in B.mapsyms if b0 <= a < b1}
        for k, nm in sorted(sa - sb): errs.append('%s: symbol %s at +0x%x in A, %s in B' % (sg, nm, k, ', '.join('+0x%x' % j for j, x in sb if x == nm) or 'not in the range'))
        for k, nm in sorted(sb - sa):
            if not any(x == nm for j, x in sa): errs.append('%s: symbol %s at +0x%x only in B' % (sg, nm, k))
        def recs(S, rr, s0, s1):
            out = set()
            for src, (st, fl, t) in S.fixrecs.items():
                if not s0 <= src < s1: continue
                w = where(rr, t); out.add((src - s0, st, fl, ('in',) + w if w else ('out', S.target(t))))
            return out
        fa = recs(A, ra, a0, a1); fb = recs(B, rb, b0, b1)
        for x in sorted(fa - fb, key=repr)[:8]: errs.append('%s: fixup at +0x%x (type %02x, %s) only in A' % (sg, x[0], x[1], x[3]))
        for x in sorted(fb - fa, key=repr)[:8]: errs.append('%s: fixup at +0x%x (type %02x, %s) only in B' % (sg, x[0], x[1], x[3]))
        mask = set()
        for x in fa | fb: mask.update(range(x[0], x[0] + FIELD.get(x[1] & 0xf, 4)))
        xa = A.bytes(a0, n); xb = B.bytes(b0, n); i = 0; bad = 0
        while i < n:
            if i in mask or xa[i] == xb[i]: i += 1; continue
            ok = False
            for j in range(max(1, i - 3), i + 1):                # a rel32 field holding byte i, out of the range on both sides
                if j + 4 > n or xa[j - 1] != xb[j - 1] or not (xa[j - 1] in (0xe8, 0xe9) or (j >= 2 and xa[j - 2] == 0x0f == xb[j - 2] and 0x80 <= xa[j - 1] <= 0x8f)): continue
                ta = a0 + j + 4 + struct.unpack_from('<i', xa, j)[0]; tb = b0 + j + 4 + struct.unpack_from('<i', xb, j)[0]
                if where(ra, ta) is None and where(rb, tb) is None and A.sym(ta) == B.sym(tb): ok = True; i = j + 4; break
            if not ok:
                bad += 1
                if bad <= 8: errs.append('%s: byte at +0x%x (%02x -> %02x)' % (sg, i, xa[i], xb[i]))
                i += 1
        if bad > 8: errs.append('%s: ... %d bytes differ' % (sg, bad))
    return errs

def merge_parts(parts, group):
    """contributions() with the parts of a listed split's objects (group: object -> old module) that follow one another
    in a segment as one part of the old module (--splits; parts that do not follow one another stay apart and
    verify_split reports them)"""
    if not group: return parts
    out = []
    for b0, b1, m, sg in parts:
        if m in group and out and out[-1][3] == sg and out[-1][2] == group[m] and out[-1][4] and out[-1][1] <= b0:
            out[-1] = (out[-1][0], b1, group[m], sg, True); continue
        out.append((b0, b1, group.get(m, m), sg, m in group))
    return [p[:4] for p in out]

def load_names(path):
    """{name in the map: original name} from a names/<PROG>.csv-style table"""
    if not path: return {}
    return {r['new']: r['original'] for r in csv.DictReader(open(path, newline=''))}

def impl_file(mp):
    """(replaced routines, exported data labels) of an IMPL=c build (link/IMPL.TXT next to the map), else (set(), set())"""
    f = os.path.join(os.path.dirname(mp), 'IMPL.TXT'); rep = set(); exp = set()
    if os.path.exists(f):
        for l in open(f):
            w = l.split('#')[0].split()
            if len(w) >= 3 and w[0] == '-' and w[2] == 'exported': exp |= set(w[3:])
            elif len(w) >= 3: rep |= set(w[2:])
    return rep, exp

CALLMAP_LINE = re.compile(r'(?:(CODE[12]):)?([A-Za-z_]\w*)\s+([A-Za-z_]\w*)\s*$')

def read_callmap(path, prog=None):
    """{E: P} of a call map (link/modular/callmap.txt, `[CODE1:|CODE2:]E P`) for prog, original names (a name without a
    row in names/<PROG>.csv - a function made in phase 3 - as written)"""
    out = {}
    if not path or not os.path.exists(path): return out
    n2o = {}
    if prog:
        root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
        n2o = {r['new']: r['original'] for r in csv.DictReader(open(os.path.join(root, 'names', prog + '.csv'), newline=''))}
    for k, l in enumerate(open(path), 1):
        l = l.split('#')[0].strip()
        if not l: continue
        m = CALLMAP_LINE.match(l)
        if not m: raise SystemExit('%s:%d: not `[CODE1:|CODE2:]E P`: %r' % (path, k, l))
        if m.group(1) and prog and m.group(1) != prog: continue
        out[n2o.get(m.group(2), m.group(2))] = n2o.get(m.group(3), m.group(3))
    return out

def filler(b):
    """the bytes are alignment filler only (FILL sequences)"""
    while b:
        f = next((f for f in FILL if b.startswith(f)), None)
        if f is None: return False
        b = b[len(f):]
    return True

def passthrough(B, e, p):
    """None if the function e of build B is a pure pass-through to p (--callmap), else the reason"""
    if e not in B.byname: return 'no symbol %s in B' % e
    if p not in B.byname: return 'no symbol %s in B' % p
    a0, a1 = B.extent(e); x = B.bytes(a0, a1 - a0)
    def target(at): return B.sym(a0 + at + 4 + struct.unpack_from('<i', x, at)[0])
    if len(x) >= 5 and x[0] == 0xe9:
        if not filler(x[5:]): return 'more than `jmp %s`' % p
        return None if target(1) == (p, 0) and a0 + 1 not in B.rel else 'jmp to %s+%x, not %s' % (*target(1), p)
    k = 0
    while x[4 * k:4 * k + 3] == b'\xff\x74\x24': k += 1
    want = b'\xff\x74\x24' + bytes([4 * k]); n = 4 * k
    if not 0 < k < 32 or any(x[4 * i:4 * i + 4] != want for i in range(k)): return 'not `jmp %s` nor k x `push dword [esp+4k]`' % p
    if len(x) < n + 9 or x[n] != 0xe8 or x[n + 5:n + 9] != b'\x83\xc4' + bytes([4 * k]) + b'\xc3' or not filler(x[n + 9:]):
        return 'not push x %d, call, add esp,%d, ret' % (k, 4 * k)
    return None if target(n + 1) == (p, 0) and a0 + n + 1 not in B.rel else 'call to %s+%x, not %s' % (*target(n + 1), p)

def read_statemap(path, prog=None, names_csv=None):
    """{old original name: (object, offset, size)} of a state map (link/modular/statemap.txt) for prog; the new names
    are translated to the original ones through names_csv (default: this tree's names/<PROG>.csv; gate b4 reads tag
    phase3's map through tag phase3's table, tools/refactor/phase3ref.py)"""
    out = {}
    if not path or not os.path.exists(path): return out
    n2o = {}
    if prog:
        root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
        n2o = {r['new']: r['original'] for r in csv.DictReader(open(names_csv or os.path.join(root, 'names', prog + '.csv'), newline=''))}
    for k, l in enumerate(open(path), 1):
        l = l.split('#')[0].split()
        if not l: continue
        m = re.match(r'(?:(CODE[12]):)?([A-Za-z_]\w*)$', l[0])
        if len(l) != 4 or not m: raise SystemExit('%s:%d: not `[CODE1:|CODE2:]OLD OBJECT OFFSET SIZE`' % (path, k))
        if m.group(1) and prog and m.group(1) != prog: continue
        out[n2o.get(m.group(2), m.group(2))] = (l[1], int(l[2], 0), int(l[3], 0))
    return out

class Build:
    def __init__(self, exe, mp, names=None, statemap=None, splits=None):
        self.le = LE(exe); self.mem, self.rel = self.le.memory(); objs = self.le.objs; ren = names or {}
        self.replaced, hide = impl_file(mp)
        self.syms = [(objs[s - 1][1] + o, ren.get(n, n), m) for s, o, n, m in readmap(mp) if n not in hide]
        self.map_states(statemap)
        self.segs = mapsegments(mp); start = {n: objs[o - 1][1] + off for n, (o, off, size) in self.segs.items()}
        have = {a for a, _, _ in self.syms}
        self.syms += [(a, ren.get(n, n), m) for a, n, m in local_symbols(os.path.dirname(mp), objs, start) if a not in have]
        # --splits (lane 5.W, the owner's rule of 2026-12-08): the objects of a listed split that this build links are
        # attributed as the old module - their symbols are its symbols, their parts of a segment one part, their code
        # one object - so that every extent reads as in the unsplit module; main() verifies the split first
        # (verify_split: placement, symbols, fixups and bytes over the module's range)
        self.rawparts = placement(os.path.dirname(mp), start); self.mapsyms = sorted(self.syms)
        self.fixrecs = {}
        for i, L in enumerate(self.le.fix):
            pa = self.le.addr_of_page(i)
            for so, st, fl, to, off in L: self.fixrecs[pa + so] = (st, fl, objs[to - 1][1] + off)
        self.splits, self.split_errors = applied_splits({p[2] for p in self.rawparts}, splits)
        group = {x: old for old, news in self.splits for x in news}
        if group: self.syms = [(a, n, group.get(m, m)) for a, n, m in self.syms]
        # data parts of an object that begin ahead of its first symbol (the local data of an assembler file, the statics of
        # a C file): a symbol `@object.SEGMENT` at the part's start, so that the bytes are compared and a reference into
        # them is resolved within its own object, not as an offset from the last symbol of whatever lies ahead of it
        self.parts = merge_parts(contributions(os.path.dirname(mp), start), group); have = {a for a, _, _ in self.syms}
        self.syms.sort(); addrs = [a for a, _, _ in self.syms]
        for b0, b1, m, sg in self.parts:
            if sg in ('CONST', 'CONST2') or b0 in have: continue
            self.syms.append((b0, '@%s.%s' % (m, sg), m)); have.add(b0)
        self.syms.sort(); self.addrs = [a for a, _, _ in self.syms]; self.byname = {n: a for a, n, _ in self.syms}
        self.partstarts = [b0 for b0, b1, m, sg in self.parts]
        self.module = {n: m for a, n, m in self.syms}
        self.code_end = objs[0][1] + objs[0][0]
        self.bss = start.get('_BSS'); self.const = [(start[n], start[n] + self.segs[n][2]) for n in ('CONST', 'CONST2') if n in self.segs]
        self.items = self._items()
        # data ahead of a function in the code (Watcom's switch tables precede their function): a code address that the
        # next function refers to belongs to that function, not to the tail of the symbol ahead of it
        # data at the start of an object's code (initialisers of local arrays: WCC386 puts them ahead of the first
        # function): no symbol's extent runs into the next object, and a reference into that data is compared by content
        bases = object_bases(os.path.dirname(mp), start)
        if group:                                         # --splits: one object, starting where the first new one starts
            bases = [(a, group.get(m, m)) for k, (a, m) in enumerate(bases) if not (m in group and k and group.get(bases[k - 1][1]) == group[m])]
        # code of a game assembler object ahead of its first symbol (local routines: a42620): a symbol of its own,
        # LAB_<the object's original address> (the object's name, the same in every configuration), so that it is
        # compared as code; an allow-list line and a test's covers: line can name it
        have = set(self.addrs); n0 = len(self.syms)
        for a, m in bases:
            k = bisect.bisect_left(self.addrs, a)
            if re.fullmatch(r'a[0-9a-f]{5}', m) and a not in have and k < len(self.addrs) and self.addrs[k] < self.code_end:
                self.syms.append((a, 'LAB_000' + m[1:], m))
        if len(self.syms) != n0:
            self.syms.sort(); self.addrs = [a for a, _, _ in self.syms]; self.byname = {n: a for a, n, _ in self.syms}
            self.module = {n: m for a, n, m in self.syms}
        self.objstarts = sorted(a for a, m in bases)
        self.blobs = []
        for a in self.objstarts:
            k = bisect.bisect_left(self.addrs, a)
            if k < len(self.addrs) and self.addrs[k] > a and self.addrs[k] < self.code_end: self.blobs.append((a, self.addrs[k]))
        self.cut = {}; nxt = {self.syms[k][1]: self.syms[k + 1] for k in range(len(self.syms) - 1)}
        for src, tgt in self.rel.items():
            if not (tgt < self.code_end and src < self.code_end): continue
            S = self.sym(tgt)[0]; F = self.sym(src)[0]
            # (not a reference to the start of S itself: that is the function's address, taken by the next function -
            # pf_irq_install sets the divide-error vector to pf_irq_divide_handler right behind it; step 3.13)
            if F != S and S in nxt and nxt[S][1] == F and tgt != self.byname[S]: self.cut[S] = min(self.cut.get(S, tgt), tgt)
        self.alias = {}                                   # step 3.14: (E, 0) -> (P, 0) of the verified call map
        self.check_states()
        ol = os.path.join(os.path.dirname(mp), 'OBJECTS.TXT')         # the game's objects, written by tools/build.py
        self.game = {l.split()[0] for l in open(ol) if l.strip() and not l.startswith('#')} if os.path.exists(ol) else None
    def map_states(self, statemap):
        """step 3.10 (--statemap, gate b4: --statemap-a as well): each state object of the map that is a symbol of this
        build is replaced by one symbol per member, named as the original global the member stands for (its original
        name, through the names table the map was read with), at the object's address + the member's offset.  So a
        relocation into a member resolves to (original name, offset inside the member) whether the original is a
        member here or a global of its own on the other side, and whichever object, offset or order the member has"""
        self.states = {}                                  # state object -> (address, module, [(member old name, offset, size)])
        self.dup_members = []
        if not statemap: return
        at = {n: (a, m) for a, n, m in self.syms}
        for old, (obj, off, size) in sorted(statemap.items(), key=lambda x: (x[1][0], x[1][1])):
            if obj in at: self.states.setdefault(obj, (at[obj][0], at[obj][1], []))[2].append((old, off, size))
        for obj, (a, m, mem) in self.states.items():
            # a member whose original name is also a symbol of its own in this build: two objects would carry one name
            # (the identity of a member is its name) - an error of the map, not a choice between the two
            self.dup_members += ['%s: member %s is also a symbol of its own at %08x' % (obj, old, at[old][0]) for old, off, size in mem if old in at]
            self.syms = [x for x in self.syms if x[1] != obj] + [(a + off, old, m) for old, off, size in mem]
    def check_states(self):
        """the members cover each state object without a gap or overlap, and no member name is a symbol of its own"""
        self.state_errors = list(self.dup_members)
        for obj, (a, m, mem) in self.states.items():                   # the members cover the object: offsets and sizes add up
            e = self.extent(mem[-1][0])[1]; pos = 0
            for old, off, size in mem:
                if off != pos: self.state_errors.append('%s: member %s at +0x%x, expected +0x%x' % (obj, old, off, pos))
                pos = off + size
            if a + pos != e: self.state_errors.append('%s: the members end at +0x%x, the object at +0x%x' % (obj, pos, e - a))
    def incode(self, addr, end):
        """data in the code (not inside any function) by content: a table of relocated dwords as the symbols it points
        to (a switch table), else the bytes up to and with the first NUL (a local array initialiser)"""
        if addr in self.rel:
            out = []
            while addr < end and addr in self.rel: out.append(self.sym(self.rel[addr])); addr += 4
            return ('table', tuple(out), 0)
        x = self.bytes(addr, end - addr); q = x.find(0); return ('textconst', x[:q + 1] if q >= 0 else x, 0)
    def is_game(self, m): return m in self.game if self.game is not None else bool(GAME.match(m))
    def sym(self, addr):
        k = bisect.bisect_right(self.addrs, addr) - 1
        if k < 0: return ('?', addr)
        n, off = self.syms[k][1], addr - self.syms[k][0]
        if off and n.endswith('_asm') and n[:-4] in self.replaced: n = n[:-4]   # IMPL=c: code behind a renamed routine (local
        return (n, off)                                                          # helpers in its extent) is where it was

    def ahead(self, addr, members=False):
        """(next symbol, negative distance) for a data address at most the next symbol's own size ahead of it (an address
        the compiler computes ahead of a table, `tbl[k - 1]` with k from 1: it lies in whatever object precedes the
        table), else None; members: only if the next symbol is a member of a state object (--statemap).  With
        --statemap, a relocation whose targets in A and B are the same distance ahead of the same member is
        equivalent: the state object moved the member away from what preceded the original object"""
        if addr < self.code_end: return None
        k = bisect.bisect_right(self.addrs, addr)
        if k >= len(self.addrs) or self.addrs[k] <= addr: return None
        n = self.syms[k][1]
        if members and not any(n == old for o, (a, m, mem) in self.states.items() for old, off, z in mem): return None
        a0, a1 = self.extent(n)
        return (n, addr - a0) if a0 - addr <= a1 - a0 else None
    def bytes(self, a, n):
        for base, m in self.mem:
            if base <= a < base + len(m): return bytes(m[a - base:a - base + n])
        return b''
    def extent(self, name):
        a = self.byname[name]; k = bisect.bisect_right(self.addrs, a); e = self.addrs[k] if k < len(self.addrs) else None
        lim = [base + len(m) for base, m in self.mem if base <= a < base + len(m)][0]
        if self.bss and a < self.bss: lim = min(lim, self.bss)
        for c0, c1 in self.const:                                             # a symbol ahead of CONST does not run into it
            if a < c0: lim = min(lim, c0)
        if name in self.cut: e = min(e, self.cut[name]) if e else self.cut[name]
        if a >= self.code_end and self.parts:                                 # a data object ends with its object's part
            k = bisect.bisect_right(self.partstarts, a) - 1
            if k >= 0 and a < self.parts[k][1]: lim = min(lim, self.parts[k][1])
        k = bisect.bisect_right(self.objstarts, a)
        if a < self.code_end and k < len(self.objstarts): e = min(e, self.objstarts[k]) if e else self.objstarts[k]
        return a, min(e, lim) if e else lim
    def _items(self):
        """{start address: (content, end)} of the constants: CONST / CONST2 cut at every relocation target"""
        out = {}
        for c0, c1 in self.const:
            st = sorted({t for t in self.rel.values() if c0 <= t < c1 and not self.gap(t)} | {c0}) + [c1]   # (a target in a gap: gap())
            for s, t in zip(st, st[1:]):
                x = self.bytes(s, t - s); q = x.find(0, max(0, len(x) - 4))
                if t % 4 == 0 and 0 <= q < len(x) - 1 and 0 not in x[:max(0, len(x) - 4)]: x = x[:q + 1]   # alignment bytes behind a string
                out[s] = (x, t)
        starts = sorted(out); self.users = {k: set() for k in starts}           # the symbols that refer to each constant
        for src, tgt in self.rel.items():
            if any(c0 <= tgt < c1 for c0, c1 in self.const): self.users[starts[bisect.bisect_right(starts, tgt) - 1]].add(self.sym(src)[0])
        return out
    def constants(self, allow=()):
        """Counter of the constants' contents, without those only allowed symbols refer to"""
        return Counter(x for k, (x, e) in self.items.items() if not (self.users[k] and self.users[k] <= set(allow)))
    def gap(self, addr):
        """(first symbol of the next object's part, negative offset) for a data address in no object's part, else None"""
        if addr < self.code_end or not self.parts: return None
        k = bisect.bisect_right(self.partstarts, addr) - 1
        if k >= 0 and addr < self.parts[k][1]: return None
        if k + 1 >= len(self.parts): return None
        j = bisect.bisect_left(self.addrs, self.parts[k + 1][0])
        return (self.syms[j][1], addr - self.addrs[j]) if j < len(self.addrs) else None
    def target(self, addr, frm=None):
        """what a relocation to addr (in the symbol frm) refers to: a constant by content, data in the code by the
        function it precedes (if that is frm) or else by content, otherwise symbol + offset; an address in a gap
        between two objects' parts (alignment) is one computed ahead of the next object (tbl - 1 for tbl[i - 1]):
        that object's first symbol with a negative offset"""
        g = self.gap(addr)
        if g: return g
        for c0, c1 in self.const:
            if c0 <= addr < c1:
                s = max(k for k in self.items if k <= addr); return ('const', self.items[s][0], addr - s)
        n, off = self.sym(addr); end = None
        for b0, b1 in self.blobs:
            if b0 <= addr < b1: end = b1
        if end is None and n in self.cut and addr >= self.cut[n]: end = self.addrs[bisect.bisect_right(self.addrs, addr)]
        if end is not None:
            k = bisect.bisect_left(self.addrs, end); nxt = self.syms[k][1] if k < len(self.syms) else None
            return self.incode(addr, end) + ((nxt, addr - end) if nxt is not None and nxt == frm else None,)
        return n, off

FILL = (b'\x90', b'\x8b\xc0', b'\x8d\x40\x00', b'\x8d\x80\x00\x00\x00\x00', b'\x00')
def trim(code):
    n = len(code); changed = True
    while changed:
        changed = False
        for f in FILL:
            if n >= len(f) and code[n - len(f):n] == f and n - len(f) > 0: n -= len(f); changed = True; break
    return n

def show(t): return 'constant %r+%x' % (t[1][:60], t[2]) if t[0] in ('const', 'textconst', 'table') else '%s+%x' % t[:2]

def compare_symbol(A, B, name, slack=0):
    """None if equivalent, else a reason; slack (--fillers: B no longer has A's alignment fillers): a data object's
    extent in B may run on over an alignment gap - up to 3 bytes more than in A (WCC386 leaves its buffer's contents
    there, not zeros), ending where the next symbol starts on an even address - not part of the object, not compared"""
    a0, a1 = A.extent(name); b0, b1 = B.extent(name); x = A.bytes(a0, a1 - a0); y = B.bytes(b0, b1 - b0); code = a0 < A.code_end
    if not code and slack and 0 < len(y) - len(x) <= 3 and b1 % 2 == 0 and not any(b0 + k in B.rel for k in range(max(0, len(x) - 3), len(y))):
        b1 = b0 + len(x); y = y[:len(x)]
    if code: n = max(trim(x), trim(y)) if abs(trim(x) - trim(y)) > 8 else min(trim(x), trim(y), len(x), len(y))
    else: n = min(len(x), len(y))
    if not code and len(x) != len(y) and not (A.parts and B.parts) and not (x[n:].count(0) == len(x) - n and y[n:].count(0) == len(y) - n): return 'size %d -> %d' % (len(x), len(y))
    if not code and len(x) != len(y) and A.parts and B.parts: return 'size %d -> %d' % (len(x), len(y))   # extents end with the object's part: exact
    if not code and A.bss is not None and a0 >= A.bss: return None if len(x) == len(y) else 'size %d -> %d' % (len(x), len(y))   # uninitialised: the size only
    if len(x) < n or len(y) < n: return 'size %d -> %d' % (len(x), len(y))
    i = 0
    while i < n:
        ra = A.rel.get(a0 + i); rb = B.rel.get(b0 + i)
        if ra is not None or rb is not None:
            if ra is None or rb is None: return 'relocation at +0x%x on one side only' % i
            sa = A.target(ra, name); sb = B.target(rb, name)
            if len(sa) == 4 and len(sb) == 4 and (sa[:3] == sb[:3] or sa[3] is not None and sa[3] == sb[3]): sa = sb   # data in the code
            if sa != sb and (B.states or A.states) and A.ahead(ra) is not None and A.ahead(ra) == B.ahead(rb): sa = sb   # tbl - k (3.10)
            if sa != sb and not (sa[0] == name and sb[0] == name and ra - a0 == rb - b0): return 'relocation at +0x%x: %s -> %s' % (i, show(sa), show(sb))
            i += 4; continue
        if x[i] != y[i]:
            if not code: return 'byte at +0x%x (%02x -> %02x)' % (i, x[i], y[i])
            ok = False
            for j in range(max(0, i - 3), i + 1):                       # a rel32 field that contains byte i
                if j + 4 > min(len(x), len(y)) or j < 1: continue     # (n may have cut the tail of a displacement as filler)
                if not (x[j - 1] in (0xe8, 0xe9) or (j >= 2 and x[j - 2] == 0x0f and 0x80 <= x[j - 1] <= 0x8f)) or x[j - 1] != y[j - 1]: continue
                ta = a0 + j + 4 + struct.unpack_from('<i', x, j)[0]; tb = b0 + j + 4 + struct.unpack_from('<i', y, j)[0]
                if A.sym(ta) == B.alias.get(B.sym(tb), B.sym(tb)) and (x[j - 1] in (0xe8, 0xe9) or B.sym(tb) == A.sym(ta)): ok = True; i = j + 4; break
            if not ok:
                j = i                                                    # rel8 jump into a neighbouring function
                if j >= 1 and (x[j - 1] == 0xeb or 0x70 <= x[j - 1] <= 0x7f) and x[j - 1] == y[j - 1]:
                    ta = a0 + j + 1 + struct.unpack_from('<b', x, j)[0]; tb = b0 + j + 1 + struct.unpack_from('<b', y, j)[0]
                    if A.sym(ta) == B.sym(tb) and A.sym(ta)[0] != name: ok = True; i = j + 1
            if not ok: return 'byte at +0x%x (%02x -> %02x)' % (i, x[i], y[i])
            continue
        i += 1
    return None

ADJ_LINE = re.compile(r'(?:(CODE[12]):)?([A-Za-z_]\w*)\s+([A-Za-z_]\w*)\s+(B\d+)\s*$')

def read_adjacent(path, prog=None):
    """[(first, second, defect)] of an adjacency list (link/modular/adjacent.txt) for prog, original names"""
    out = []
    if not path or not os.path.exists(path): return out
    n2o = {}
    if prog:
        root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
        n2o = {r['new']: r['original'] for r in csv.DictReader(open(os.path.join(root, 'names', prog + '.csv'), newline=''))}
    for k, l in enumerate(open(path), 1):
        l = l.split('#')[0].strip()
        if not l: continue
        m = ADJ_LINE.match(l)
        if not m: raise SystemExit('%s:%d: not `[CODE1:|CODE2:]FIRST SECOND Bnnn`: %r' % (path, k, l))
        if m.group(1) and prog and m.group(1) != prog: continue
        out.append((n2o.get(m.group(2), m.group(2)), n2o.get(m.group(3), m.group(3)), m.group(4)))
    return out

def read_fillers(path, prog=None):
    """the original names of a filler list (link/modular/fillers.txt, the line format of the allow-list) for prog"""
    if not path or not os.path.exists(path): return set()
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    n2o = {r['new']: r['original'] for r in csv.DictReader(open(os.path.join(root, 'names', prog + '.csv'), newline=''))} if prog else {}
    out = set()
    for k, l in enumerate(open(path), 1):
        l = l.split('#')[0].strip()
        if not l: continue
        m = re.match(r'(?:(CODE[12]):)?([A-Za-z_]\w*)\s+(4\.[A-Z][0-9]*[a-z]?)\s*$', l)
        if not m: raise SystemExit('%s:%d: not `[CODE1:|CODE2:]NAME STEP`: %r' % (path, k, l))
        if m.group(1) and prog and m.group(1) != prog: continue
        out.add(n2o.get(m.group(2), m.group(2)))
    return out

ALLOW_LINE = re.compile(r'(?:(CODE[12]):)?([A-Za-z_][A-Za-z0-9_]*)\s+(3\.[0-9]+[a-z]?|4\.0|[45]\.[A-Z][0-9]*[a-z]?)\s+(\S.*)$')   # 5.X: a lane of phase 5 under the phase 4 procedure
PHASE4_DIR = 'phase4'                                # link/modular/phase4/<lane>.txt: the phase 4 lists (docs/refactor/phase4-rules.md)

def allow_files(path):
    """the files an allow-list path stands for: a directory -> its *.txt files (sorted); link/modular/allow.txt ->
    itself plus the phase 4 lists of the directory phase4/ next to it (one file per lane, same line format, STEP
    4.0 or 4.<lane>: 4.S12, 4.T3b, or a lane letter alone, 4.D / 4.H), so that gate b against the reference, names verify and the coverage gate see the union"""
    if not path: return []
    if os.path.isdir(path): return [os.path.join(path, f) for f in sorted(os.listdir(path)) if f.endswith('.txt')]
    out = [path] if os.path.exists(path) else []
    d4 = os.path.join(os.path.dirname(path), PHASE4_DIR)
    if os.path.basename(path) == 'allow.txt' and os.path.isdir(d4): out += allow_files(d4)
    return out

def allow_entries(path, where=False):
    """[(line number, program or None, name, step, [tests])] of an allow-list (format: --allow above; a directory or
    allow.txt: see allow_files); with where=True the first item is 'file:line'.  SystemExit on a malformed line"""
    out = []
    for f in allow_files(path):
        for k, l in enumerate(open(f), 1):
            l = l.split('#')[0].strip()
            if not l: continue
            m = ALLOW_LINE.match(l)
            if not m: raise SystemExit('%s:%d: not `[CODE1:|CODE2:]NAME STEP TEST[,TEST...]` (STEP like 3.4, 3.2a, 4.0, 4.S12, 4.D, 5.A): %r' % (f, k, l))
            tests = [t for t in re.split(r'[\s,]+', m.group(4)) if t]
            out.append(('%s:%d' % (os.path.relpath(f), k) if where else k, m.group(1), m.group(2), m.group(3), tests))
    return out

NEW = {}                                             # original -> new name (names/<PROG>.csv, with --prog): for the report
def label(n): return '%s = %s' % (n, NEW[n]) if NEW.get(n, n) != n else n

def read_allow(path, prog=None):
    """the original names of the allow-list's symbols for prog (CODE1 / CODE2; None: the names as written)"""
    ents = allow_entries(path)
    if not prog: return {n for k, p, n, s, t in ents}
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    rows = list(csv.DictReader(open(os.path.join(root, 'names', prog + '.csv'), newline='')))
    n2o = {r['new']: r['original'] for r in rows}; origs = {r['original'] for r in rows}
    out = set()
    for k, p, n, s, t in ents:
        if p and p != prog: continue
        if n in n2o: out.add(n2o[n])
        elif n in origs or p: out.add(n)           # an original name, or one the entry names for this program only
    return out

def main(a_exe, a_map, b_exe, b_map, verbose=False, names_a=None, names_b=None, allow=(), require_layout=False, adjacent=(), statemap=None, callmap=None, statemap_a=None, fillers=(), splits=()):
    fa = open(a_exe, 'rb').read(); fb = open(b_exe, 'rb').read(); cut = 1000 if verbose else 12
    print('a   file:          %s  (%d / %d bytes)' % ('IDENTICAL' if fa == fb else 'different', len(fa), len(fb)))
    A = Build(a_exe, a_map, names_a, statemap_a, splits); B = Build(b_exe, b_map, names_b, statemap, splits); la, lb = A.le, B.le
    split_errors = ['A: ' + e for e in A.split_errors] + B.split_errors; nrule = 0
    if splits:                                                   # --splits: the rule's own cases first (splitrule.py)
        import splitrule
        bad, nrule = splitrule.run(); split_errors += ['self-test: ' + l for l in bad]
    for old, news in B.splits: split_errors += ['%s -> %s: %s' % (old, ' + '.join(news), e) for e in verify_split(A, B, old, news)]
    callmap_errors = []
    for e, p in sorted((callmap or {}).items()):                 # step 3.14: verify the pass-throughs first
        r = passthrough(B, e, p)
        if r: callmap_errors.append('%s -> %s: %s' % (e, label(p), r))
        else: B.alias[(e, 0)] = (p, 0)
    if B.replaced:
        print('    IMPL=c: %d routines replaced by C references (allowed to differ in this configuration): %s' % (len(B.replaced), ' '.join(sorted(B.replaced))))
        allow = set(allow) | B.replaced
    same_obj = la.objs == lb.objs; same_pages = la.pages == lb.pages
    same_set = [sorted(p) for p in la.fix] == [sorted(p) for p in lb.fix]; same_order = la.fix == lb.fix
    moved = sum(1 for p, q in zip(la.fix, lb.fix) if p != q)
    print("a'  loaded image:  %s  (objects %s, page bytes %s, relocation set %s, relocation order %s%s)" % (
        'IDENTICAL' if same_obj and same_pages and same_set else 'different', *('same' if x else 'DIFFER' for x in (same_obj, same_pages, same_set, same_order)),
        '' if same_order else ': %d of %d pages reordered' % (moved, len(la.fix))))
    if not same_pages and same_obj:
        d = [i for i, (p, q) in enumerate(zip(la.pages, lb.pages)) if p != q]; nb = sum(sum(1 for u, v in zip(p, q) if u != v) for p, q in zip(la.pages, lb.pages))
        print('      %d pages differ, %d bytes; first at 0x%x' % (len(d), nb, la.addr_of_page(d[0]) + next(i for i, (u, v) in enumerate(zip(la.pages[d[0]], lb.pages[d[0]])) if u != v)))
    game = [(a, n, m) for a, n, m in A.syms if A.is_game(m)]
    unknown = sorted(set(allow) - {n for a, n, m in game})
    res = {}; detail = {}
    extra = sorted({n for a, n, m in B.syms if B.is_game(m)} - {n for a, n, m in game})
    # --fillers (lane 4.A1): listed objects of A that B no longer has.  Each must be unreferenced in A (no relocation
    # into its extent)
    fill_gone = {n for n in fillers if n in A.byname and n not in B.byname and A.byname[n] >= A.code_end}; fill_bad = []; fill_ref = set()
    if fill_gone:
        tg = sorted(set(A.rel.values()))
        for n in sorted(fill_gone):
            f0, f1 = A.extent(n); k = bisect.bisect_left(tg, f0)
            if k < len(tg) and tg[k] < f1:
                src = next(s_ for s_, t_ in A.rel.items() if t_ == tg[k]); fill_ref.add(n); fill_bad.append('%s is referred to in A (by %s+0x%x)' % ((label(n),) + A.sym(src)))
        fill_gone -= fill_ref                             # a referenced one stays an ordinary symbol: missing in B
    res['fillers'] = not fill_bad
    for kind, sel in (('functions', lambda a: a < A.code_end), ('data objects', lambda a: a >= A.code_end and (A.bss is None or a < A.bss)),
                      ('uninitialised', lambda a: A.bss is not None and a >= A.bss)):
        bad = []; missing = []; ok = 0; moved_syms = 0; allowed_bad = []; allowed_ok = []
        for a, n, m in game:
            if not sel(a): continue
            if n in fill_gone: continue
            if n not in B.byname:
                if n in allow: allowed_bad.append((n, 'missing in B'))
                else: missing.append(n)
                continue
            r = compare_symbol(A, B, n, bool(fill_gone))
            if r and n in allow: allowed_bad.append((n, r))
            elif r: bad.append((n, r))
            else:
                ok += 1; moved_syms += A.byname[n] != B.byname[n]
                if n in allow: allowed_ok.append(n)
        res[kind] = not bad and not missing
        detail[kind] = dict(different=bad, missing=missing, allowed_different=allowed_bad, allowed_equivalent=allowed_ok)
        print('b   %-15s %s  (%d symbols of the game\'s objects equivalent, %d of them at another address; %d different, %d allowed to differ, %d missing in B)' % (
            kind + ':', 'EQUIVALENT' if res[kind] else 'DIFFERENT', ok, moved_syms, len(bad), len(allowed_bad), len(missing)))
        for n, r in bad[:cut]: print('      %s (%s): %s' % (label(n), A.module[n], r))
        if len(bad) > cut: print('      ... %d more (--list)' % (len(bad) - cut))
        for n, r in allowed_bad[:cut]: print('      allowed: %s (%s): %s' % (label(n), A.module[n], r))
        if allowed_ok: print('      on the allow-list but equivalent (informational; the entry is not needed for gate b): ' + ' '.join(allowed_ok[:cut]))
        if missing: print('      missing in B: ' + ' '.join(missing[:cut]))
    gone = {n for a, n, m in game if n in allow and n not in B.byname}
    ca = A.constants(set(allow) | gone); cb = B.constants(set(allow) | set(extra))    # constants of new symbols: not compared
    res['constants'] = ca == cb
    print('b   constants:      %s  (%d constants in CONST / CONST2%s)' % ('EQUIVALENT' if ca == cb else 'DIFFERENT', sum(ca.values()),
          '' if ca == cb else ': %d only in A, %d only in B' % (sum((ca - cb).values()), sum((cb - ca).values()))))
    if ca != cb:
        for x in list((ca - cb).elements())[:cut]: print('      only in A: %r' % x[:60])
        for x in list((cb - ca).elements())[:cut]: print('      only in B: %r' % x[:60])
    data = [(a, n) for a, n, m in game if a >= A.code_end]; mv = [(n, a, B.byname.get(n)) for a, n in data if B.byname.get(n) != a and n not in allow and n not in fill_gone]
    res['layout'] = not mv
    print('    data layout:    %s  (%d data and uninitialised symbols%s)' % ('IDENTICAL' if not mv else 'moved', len(data),
          '' if not mv else ', %d at another address in B' % len(mv)))
    for n, a, b in mv[:cut]: print('      %s: %08x -> %s' % (n, a, '%08x' % b if b is not None else 'missing'))
    detail['only_in_b'] = extra; detail['moved'] = mv
    if extra: print('    only in B: %d symbols: %s' % (len(extra), ' '.join(extra[:cut])))
    if unknown: print('    allow-list names that are no symbol of A: ' + ' '.join(unknown[:cut]))
    bad_adj = []
    for f, g, d in adjacent:
        da = A.byname[g] - A.byname[f] if f in A.byname and g in A.byname else None
        db = B.byname[g] - B.byname[f] if f in B.byname and g in B.byname else None
        if da is None or da != db: bad_adj.append('%s -> %s (%s): %s in A, %s in B' % (label(f), label(g), d, da, db))
    res['adjacent'] = not bad_adj
    if adjacent: print('    adjacent:       %s  (%d pairs the original reads across at run time%s)' % ('KEPT' if not bad_adj else 'BROKEN', len(adjacent), '' if not bad_adj else ': ' + '; '.join(bad_adj[:cut])))
    res['statemap'] = not B.state_errors and not A.state_errors
    if A.states or statemap_a:                       # gate b4: tag phase3's state objects on side A (--statemap-a)
        print('    state objects A: %s  (%s)' % ('MAPPED' if not A.state_errors else 'BROKEN', '; '.join('%s: %d members, %d bytes' % (o, len(mem), sum(z for _, _, z in mem)) for o, (a, m, mem) in sorted(A.states.items())) or 'none in A'))
        for e in A.state_errors: print('      A: ' + e)
    if B.states or statemap:
        print('    state objects:  %s  (%s)' % ('MAPPED' if not B.state_errors else 'BROKEN', '; '.join('%s: %d members, %d bytes' % (o, len(mem), sum(z for _, _, z in mem)) for o, (a, m, mem) in sorted(B.states.items())) or 'none in B'))
        for e in B.state_errors: print('      ' + e)
    res['callmap'] = not callmap_errors
    res['splits'] = not split_errors
    if splits:
        print('    splits:         %s  (%d listed, %d verified in B: %s; rule self-test %d cases%s)' % ('VERIFIED' if not split_errors else 'BROKEN', len(splits), len(B.splits),
              ', '.join('%s = %s' % (old, ' + '.join(news)) for old, news in B.splits) or 'none', nrule, '' if not split_errors else '; %d differences' % len(split_errors)))
        for e in split_errors[:max(cut, 40)]: print('      ' + e)
    if fillers: print('    fillers:        %s  (%d objects of A that were alignment filler or unreferenced are gone in B%s)' % (
        'DROPPED' if not fill_bad else 'BROKEN', len(fill_gone), '' if not fill_bad else ': ' + '; '.join(fill_bad[:cut])))
    if callmap:
        print('    call map:       %s  (%d pass-throughs to platform functions verified%s)' % ('VERIFIED' if not callmap_errors else 'BROKEN', len(B.alias), '' if not callmap_errors else ', %d not' % len(callmap_errors)))
        for e in callmap_errors: print('      ' + e)
    newdata = [n for n in extra if B.byname[n] >= B.code_end]
    if newdata: print('    new data objects in B: %d: %s' % (len(newdata), ' '.join('%s (%d)' % (n, B.extent(n)[1] - B.extent(n)[0]) for n in newdata[:cut])))
    ok = res['functions'] and res['data objects'] and res['uninitialised'] and res['constants'] and res['adjacent'] and res['statemap'] and res['callmap'] and res['splits'] and res['fillers'] and (res['layout'] or not require_layout)
    notneeded = [n for k in detail.values() if isinstance(k, dict) for n in k.get('allowed_equivalent', ())]
    print('    allow-list:     %s' % ('every entry of this program differs' if not notneeded else
          'NOT NEEDED (equivalent, remove the line unless its step still changes it): ' + ' '.join(label(n) for n in notneeded)))
    print('gate b: %s' % ('PASS' if ok else 'FAIL'))
    return fa == fb, same_obj and same_pages and same_set, ok, detail

def build_paths(d, prog):
    n = prog[-1]; return [os.path.join(d, 'CODE.' + n), os.path.join(d, 'CODE' + n, 'link', 'CODE.MAP')]

def keep(build, dest):
    """copy CODE.n and CODEn/link of a verified build to dest (the A side of `make check-b`)"""
    import hashlib, shutil
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    want = dict(l.split()[::-1] for l in open(os.path.join(root, 'expected.sha1')) if l.strip())
    for p in ('CODE.1', 'CODE.2'):
        f = os.path.join(build, p)
        if not os.path.exists(f) or hashlib.sha1(open(f, 'rb').read()).hexdigest() != want[p]:
            print('%s: not a verified build (run make first)' % f); sys.exit(1)
    for p in ('CODE.1', 'CODE.2'):
        d = os.path.join(dest, 'CODE' + p[-1], 'link'); os.makedirs(d, exist_ok=True); shutil.copy(os.path.join(build, p), dest)
        src = os.path.join(build, 'CODE' + p[-1], 'link')
        for f in os.listdir(src):
            if f.endswith(('.OBJ', '.MAP', '.LNK')): shutil.copy(os.path.join(src, f), d)
    print('%s: reference build kept (CODE.1, CODE.2, maps, objects)' % dest)

if __name__ == '__main__':
    if sys.argv[1:2] == ['keep'] and len(sys.argv) == 4: keep(*sys.argv[2:4]); sys.exit(0)
    argv = sys.argv[1:]; opts = {}; args = []
    while argv:
        x = argv.pop(0)
        if x in ('--prog', '--names-a', '--names-b', '--allow', '--adjacent', '--statemap', '--statemap-a', '--names-csv-a', '--callmap', '--fillers', '--splits'):
            if not argv: print(__doc__); sys.exit(2)
            opts[x] = argv.pop(0)
        elif x.startswith('--'): opts[x] = True
        else: args.append(x)
    if opts.get('--prog') in ('CODE1', 'CODE2'):
        root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
        NEW.update({r['original']: r['new'] for r in csv.DictReader(open(os.path.join(root, 'names', opts['--prog'] + '.csv'), newline=''))})
    if len(args) == 2 and opts.get('--prog') in ('CODE1', 'CODE2'): args = build_paths(args[0], opts['--prog']) + build_paths(args[1], opts['--prog'])
    if len(args) != 4:
        print(__doc__); sys.exit(2)
    for p in args:
        if not os.path.exists(p): print('%s: no such file' % p); sys.exit(2)
    r = main(*args, verbose='--list' in opts, names_a=load_names(opts.get('--names-a')), names_b=load_names(opts.get('--names-b')),
             allow=read_allow(opts.get('--allow'), opts.get('--prog')), require_layout='--require-layout' in opts,
             adjacent=read_adjacent(opts.get('--adjacent'), opts.get('--prog')), statemap=read_statemap(opts.get('--statemap'), opts.get('--prog')),
             callmap=read_callmap(opts.get('--callmap'), opts.get('--prog')),
             statemap_a=read_statemap(opts.get('--statemap-a'), opts.get('--prog'), opts.get('--names-csv-a')),
             fillers=read_fillers(opts.get('--fillers'), opts.get('--prog')), splits=read_splits(opts.get('--splits'), opts.get('--prog')))
    sys.exit(0 if r[2] else 1)
