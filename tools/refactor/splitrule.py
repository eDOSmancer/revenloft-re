#!/usr/bin/env python3
"""Self-test of the module-split rule of gates b / b4 (tools/refactor/lediff.py --splits; lane 5.W, the owner's rule
of 2026-12-08, docs/refactor/phase4-rules.md section 8).

usage: tools/refactor/splitrule.py     run the cases; exit status 1 if one fails (lediff.py runs them whenever a split
                                       list is given, so gates b and b4 fail with them)

Each case builds two tiny programs in memory (no files): code from 10000h and data from 40000h, an object `pre` ahead
of the module, the module, an object `post` behind it.  A links the module as one object m (code 40h bytes, data 10h);
B links it split into x1 + m + x2 (code 20h + 10h + 10h, data 0 + 8 + 8).  The module's code: F1 at +0 calls OUT (post's
code, rel32), loads the module's data +8 and post's data G (absolute, fixups) and returns; +10h..+1fh are unnamed
bytes; F2 at +20h calls F1 (rel32); F3 at +30h loads the module's data +8.  The module's data: D1 at +0, D2 at +8.
lediff.verify_split must accept B where it is the unsplit module at B's place - also when the whole module lies
elsewhere than in A - and report every difference: a byte (code, unnamed, data), a symbol moved, missing or added, a
fixup changed, retargeted, missing or of another type, a call out of the module to another symbol, a module placed
where the unsplit one would not lie, another object between the new ones, a split linked incompletely.
"""
import os, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lediff

CODE, DATA = 0x10000, 0x40000
A_OBJS = [('m', 0x40, 16, 0x10, 4)]
B_OBJS = [('x1', 0x20, 16, 0, 1), ('m', 0x10, 1, 8, 4), ('x2', 0x10, 1, 8, 1)]
OWNER = {'F1': 0, 'F2': 0x20, 'F3': 0x30}            # code symbols at their offsets in the module


class Fake(lediff.Build):
    """a program laid out as WLINK would: objects [(name, code length, code alignment, data length, data alignment)]
    behind `pre` (code pre_code bytes), followed by `post`; the module's contents as described above; then mutate(self)"""
    def __init__(self, objs, pre_code=0x10, mutate=None):
        link = [('pre', pre_code, 1, 4, 1)] + objs + [('post', 0x10, 16, 8, 4)]
        start = {'_TEXT': CODE, '_DATA': DATA}; cur = dict(start); self.rawparts = []
        for name, cl, ca, dl, da in link:
            for sg, ln, al in (('_TEXT', cl, ca), ('_DATA', dl, da)):
                base = start[sg] + (cur[sg] - start[sg] + al - 1) // al * al
                self.rawparts.append((base, base + ln, name, sg, al, cur[sg], start[sg])); cur[sg] = base + ln
        mods = {name for name, *_ in objs}
        part = lambda sg, nm: next(p for p in self.rawparts if p[2] == nm and p[3] == sg)
        m0 = min(p[0] for p in self.rawparts if p[2] in mods and p[3] == '_TEXT' and p[1] > p[0])
        d0 = min(p[0] for p in self.rawparts if p[2] in mods and p[3] == '_DATA' and p[1] > p[0])
        out, g = part('_TEXT', 'post')[0], part('_DATA', 'post')[0]
        code = bytearray(cur['_TEXT'] - CODE); data = bytearray(cur['_DATA'] - DATA); self.fixrecs = {}
        def at(a):                                     # the object of the code at address a (B: x1 / m / x2)
            return next(p[2] for p in self.rawparts if p[3] == '_TEXT' and p[0] <= a < p[1])
        def put_rel32(a, op, t): code[a - CODE:a - CODE + 5] = bytes([op]) + struct.pack('<i', t - (a + 5))
        def put_abs(a, op, t): code[a - CODE:a - CODE + 5] = bytes([op]) + struct.pack('<I', t); self.fixrecs[a + 1] = (7, 0, t)
        put_rel32(m0, 0xe8, out); put_abs(m0 + 5, 0xa1, d0 + 8); put_abs(m0 + 10, 0xa1, g); code[m0 + 15 - CODE] = 0xc3
        code[m0 + 0x10 - CODE:m0 + 0x20 - CODE] = bytes(range(0x30, 0x40))   # unnamed bytes
        put_rel32(m0 + 0x20, 0xe8, m0); code[m0 + 0x25 - CODE] = 0xc3
        put_abs(m0 + 0x30, 0xa1, d0 + 8); code[m0 + 0x35 - CODE] = 0xc3
        code[out - CODE] = 0xc3
        data[d0 - DATA:d0 - DATA + 0x10] = bytes(range(1, 0x11))
        self.mem = [(CODE, code), (DATA, data)]
        self.syms = [(CODE, 'PRE', 'pre'), (DATA, 'PD', 'pre'), (out, 'OUT', 'post'), (g, 'G', 'post'),
                     (d0, 'D1', 'm'), (d0 + 8, 'D2', 'x2' if 'x2' in mods else 'm')]
        self.syms += [(m0 + k, n, at(m0 + k)) for n, k in OWNER.items()]
        self.code_end = cur['_TEXT']
        if mutate: mutate(self)
        self.mem = [(b, bytes(m)) for b, m in self.mem]
        self.syms.sort(); self.mapsyms = list(self.syms); self.addrs = [a for a, _, _ in self.syms]
        self.byname = {n: a for a, n, _ in self.syms}; self.module = {n: m for a, n, m in self.syms}
        self.rel = {s: t for s, (st, fl, t) in self.fixrecs.items()}
        self.replaced = set(); self.parts = []; self.partstarts = []; self.const = []; self.items = {}; self.users = {}
        self.blobs = []; self.cut = {}; self.alias = {}; self.objstarts = []; self.bss = None; self.states = {}; self.game = None


def addr(F, n): return next(a for a, x, m in F.syms if x == n)
def poke(sym, k, v):
    def f(F):
        a = addr(F, sym) + k; base, m = next((b, m) for b, m in F.mem if b <= a < b + len(m)); m[a - base] = v
    return f
def move(sym, d):
    def f(F): F.syms = [(a + d if n == sym else a, n, m) for a, n, m in F.syms]
    return f
def drop(sym):
    def f(F): F.syms = [x for x in F.syms if x[1] != sym]
    return f
def add(sym, at_sym, k):
    def f(F): F.syms.append((addr(F, at_sym) + k, sym, 'm'))
    return f
def refix(sym, k, target=None, delta=0, kind=None, remove=False):
    """the fixup of the field at sym+k: another target (symbol) / + delta, another type, or gone (the bytes as WLINK
    would write them for the new target)"""
    def f(F):
        s = addr(F, sym) + k; st, fl, t = F.fixrecs[s]
        if remove: del F.fixrecs[s]; return
        t = (addr(F, target) if target else t) + delta; F.fixrecs[s] = (kind if kind is not None else st, fl, t)
        F.mem[0][1][s - CODE:s - CODE + 4] = struct.pack('<I', t)
    return f
def recall(sym, k, target):
    """the rel32 call at sym+k to another symbol"""
    def f(F):
        a = addr(F, sym) + k; F.mem[0][1][a + 1 - CODE:a + 5 - CODE] = struct.pack('<i', addr(F, target) - (a + 5))
    return f


def cases():
    """[(description, A, B, expected: True = the split verifies)]"""
    A = Fake(A_OBJS)
    B = lambda mutate=None, **kw: Fake(kw.pop('objs', B_OBJS), mutate=mutate, **kw)
    return [
        ('the split as linked: same place, same bytes', A, B(), True),
        ('the module elsewhere in B (pre 20h longer): calls out and fixups by symbol', A, B(pre_code=0x30), True),
        ('one byte of F2 changed', A, B(poke('F2', 5, 0xcc)), False),
        ('one unnamed byte changed (+18h, inside x1)', A, B(poke('F1', 0x18, 0)), False),
        ('one byte of the data changed (D2+3)', A, B(poke('D2', 3, 0xff)), False),
        ('the module moved, one byte changed', A, B(poke('F3', 5, 0x90), pre_code=0x30), False),
        ('symbol F3 moved by one byte', A, B(move('F3', 1)), False),
        ('symbol D2 moved by 4 bytes', A, B(move('D2', 4)), False),
        ('symbol F3 missing in B', A, B(drop('F3')), False),
        ('a symbol only in B (F4 at +38h)', A, B(add('F4', 'F3', 8)), False),
        ('a fixup to the module data +8 -> +4', A, B(refix('F1', 6, delta=-4)), False),
        ('a fixup out of the module retargeted (G -> PD)', A, B(refix('F1', 11, target='PD')), False),
        ('a fixup missing (the same bytes)', A, B(refix('F3', 1, remove=True)), False),
        ('a fixup of another type', A, B(refix('F3', 1, kind=8)), False),
        ('the call out of the module to another symbol (OUT -> PRE)', A, B(recall('F1', 0, 'PRE')), False),
        ('the call inside the module to another place', A, B(recall('F2', 0, 'F3')), False),
        ('placed where the unsplit module would not lie (x1 aligned 4, pre 14h)', Fake(A_OBJS, pre_code=0x14),
         B(objs=[('x1', 0x20, 4, 0, 1)] + B_OBJS[1:], pre_code=0x14), False),
        ('another object between the new ones', A, B(objs=B_OBJS[:2] + [('z', 0x0, 1, 4, 1)] + B_OBJS[2:]), False),
        ('one byte longer (x2 code 11h)', A, B(objs=B_OBJS[:2] + [('x2', 0x11, 1, 8, 1)]), False),
    ]


def run():
    """([failure lines], number of cases)"""
    bad = []; cs = cases()
    for d, a, b, want in cs:
        errs = lediff.verify_split(a, b, 'm', ['x1', 'm', 'x2'])
        if (not errs) != want: bad.append('%s: expected %s, got %s' % (d, 'verified' if want else 'a difference', '; '.join(errs[:3]) or 'verified'))
    # the build's choice of splits: complete -> applied, partial -> an error, none of the new objects -> not split
    sp = [('m', ['x1', 'm', 'x2'])]
    for linked, want in (({'pre', 'x1', 'm', 'x2'}, (sp, 0)), ({'pre', 'x1', 'm'}, ([], 1)), ({'pre', 'm'}, ([], 0))):
        got = lediff.applied_splits(linked, sp)
        if (got[0], len(got[1])) != want: bad.append('applied_splits(%s): %r' % (' '.join(sorted(linked)), got))
    return bad, len(cs) + 3


if __name__ == '__main__':
    bad, n = run()
    for l in bad: print('FAIL ' + l)
    print('split rule self-test: %s (%d cases)' % ('OK' if not bad else 'FAILED', n))
    sys.exit(1 if bad else 0)
