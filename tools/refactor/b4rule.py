#!/usr/bin/env python3
"""Self-test of the state-map rule of gates b / b4 (tools/refactor/lediff.py --statemap / --statemap-a; lane 4.X4).

usage: tools/refactor/b4rule.py        run the cases; exit status 1 if one fails (phase3ref.py b4 runs them first, so the
                                       build row of make gates fails with them)

Each case builds two tiny programs in memory (no files): a function of a game object that loads one dword through an
absolute disp32 with a relocation (`a1 <rel32>` or `8b 05 <rel32>`, then `ret`) and the uninitialised data it points
into - state objects of a state map, plain globals or both - and asks lediff.compare_symbol whether the two functions
are equivalent.  The rule under test (docs/refactor/phase4-rules.md section 8, gate b4):
  - a relocation that points at the member M of a state object (+ k inside M) on both sides is equal, whatever
    object holds M and at which offset (a member inserted ahead of M, M moved to another state object);
  - M is identified by its original name (the names database): a member on one side and a plain global of the same
    original name on the other are the same object (a scalar moved into the state object);
  - everything else differs: another member, another offset inside the member, another instruction, operand size or
    addressing form (base register + disp8 for absolute disp32), a member name that is also a symbol of its own;
  - an address computed ahead of a member (tbl[k - 1]) is equal when it lies the same distance ahead of the same
    member on both sides (gate b's rule of step 3.10).
Assembler users (`g_x equ g_game+0XXXXh`) give the same relocation as C users: they are covered by the same cases.
"""
import os, sys, struct, bisect
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lediff

CODE, DATA = 0x10000, 0x40000


class Fake(lediff.Build):
    """a build of one code object (module m10000, function F at CODE) and uninitialised data at DATA:
    data = [(name, size)] laid out in order from DATA (a state object is one entry; statemap names its members),
    code = F's bytes with a relocation at each (offset, target name, offset inside)"""
    def __init__(self, code, relocs, data, statemap=None, module='m10000'):
        self.le = None; self.replaced = set()
        at = {}; pos = DATA; self.syms = [(CODE, 'F', module)]
        for n, z in data: at[n] = pos; self.syms.append((pos, n, 'state2')); pos += z
        self.mem = [(CODE, bytearray(code) + bytes(16)), (DATA, bytearray(pos - DATA + 64))]
        self.syms.append((pos, 'END', 'zzz'))
        self.map_states(statemap)
        self.syms.sort(); self.addrs = [a for a, _, _ in self.syms]; self.byname = {n: a for a, n, _ in self.syms}
        self.module = {n: m for a, n, m in self.syms}
        self.rel = {}
        for off, name, k in relocs:
            base = self.byname[name] if name in self.byname else at[name]
            self.rel[CODE + off] = base + k; self.mem[0][1][off:off + 4] = struct.pack('<I', base + k)
        self.mem[0] = (CODE, bytes(self.mem[0][1][:len(code)]))
        self.segs = {}; self.parts = []; self.partstarts = []; self.code_end = CODE + len(code)
        self.bss = DATA; self.const = []; self.items = {}; self.users = {}; self.objstarts = []; self.blobs = []
        self.cut = {}; self.alias = {}; self.game = None
        self.check_states()


def mov(disp_form='a1'):
    """mov eax, [abs32] (a1 / 8b 05: the relocation at +1 / +2) and ret"""
    return (b'\xa1\0\0\0\0\xc3', 1) if disp_form == 'a1' else (b'\x8b\x05\0\0\0\0\xc3', 2)


def sm(obj, members):
    """a state map {original name: (object, offset, size)} from [(name, size)] in order"""
    out = {}; off = 0
    for n, z in members: out[n] = (obj, off, z); off += z
    return out


def side(target, k, data, statemap=None, form='a1', code=None):
    c, at = mov(form) if code is None else code
    return Fake(c, [(at, target, k)] if target else [], data, statemap)


A_MEM = [('X', 0x10), ('Y', 0x10), ('Z', 0x20)]
A_DATA = [('P', 0x40), ('g_game', 0x40)]
A = lambda t, k, **kw: side(t, k, A_DATA, sm('g_game', A_MEM), **kw)
# B: a member D inserted ahead of Y (every member behind it moves 8 bytes)
B_MEM = [('X', 0x10), ('D', 0x08), ('Y', 0x10), ('Z', 0x20)]
B = lambda t, k, **kw: side(t, k, [('P', 0x40), ('g_game', 0x48)], sm('g_game', B_MEM), **kw)


def cases():
    """[(description, side A, side B, expected: True = equivalent)]"""
    out = [
        ('today: no change, member Y+4', A('Y', 4), A('Y', 4), True),
        ('member inserted ahead of Y: Y+4 moved by 8', A('Y', 4), B('Y', 4), True),
        ('member inserted: X+0 (not moved)', A('X', 0), B('X', 0), True),
        ('member inserted: Z+0x1c', A('Z', 0x1c), B('Z', 0x1c), True),
        ('another member: Y -> Z (a use swapped)', A('Y', 0), B('Z', 0), False),
        ('another member at the same address: Y -> D', A('Y', 0), B('D', 0), False),
        ('same address, another member: A Y+0 vs B D+8 (the old offset of Y)', A('Y', 0), side('g_game', 0x10, [('P', 0x40), ('g_game', 0x48)], sm('g_game', B_MEM)), False),
        ('another offset inside the member: Y+4 -> Y+6', A('Y', 4), B('Y', 6), False),
        ('another instruction: a1 -> 8b 05 (same target)', A('Y', 4), B('Y', 4, form='8b05'), False),
        ('another addressing form: disp32 absolute -> base + disp8', A('Y', 4), B(None, 0, code=(b'\x8b\x40\x04\xc3', 0)), False),
        ('another operand size: mov eax -> mov ax (66 prefix)', A('Y', 4), B('Y', 4, code=(b'\x66\xa1\0\0\0\0\xc3', 2)), False),
        ('ahead of the first member: X-4 (tbl[k - 1]) on both', A('g_game', -4), side('g_game', -4, [('P', 0x40), ('g_game', 0x48)], sm('g_game', B_MEM)), True),
        ('ahead of a member: Y-4 in A, Z-4 in B', A('Y', -4), B('Z', -4), False),
        ('ahead of Y: inside X in A (X+0xc), inside D in B (D+4): Y-4 on both', A('X', 0xc), B('D', 4), True),
        # a member moved to another state object (lane 4.X4: g_view {X, Y} ahead of g_game {Z})
        ('member moved to another state object (g_view ahead of g_game)', A('Y', 4),
         side('Y', 4, [('P', 0x40), ('g_view', 0x20), ('g_game', 0x20)], dict(sm('g_view', [('X', 0x10), ('Y', 0x10)]), **sm('g_game', [('Z', 0x20)]))), True),
        ('member moved to another object: the other member', A('Y', 4),
         side('X', 4, [('P', 0x40), ('g_view', 0x20), ('g_game', 0x20)], dict(sm('g_view', [('X', 0x10), ('Y', 0x10)]), **sm('g_game', [('Z', 0x20)]))), False),
        # a scalar moved into the state object: a plain global S on side A, a member S of g_game on side B
        ('scalar into the state object: S+0 (same original name)', side('S', 0, [('P', 0x40), ('S', 4), ('g_game', 0x40)], sm('g_game', A_MEM)),
         side('S', 0, [('P', 0x40), ('g_game', 0x44)], sm('g_game', A_MEM + [('S', 4)])), True),
        ('scalar into the state object: S+2 -> S+0', side('S', 2, [('P', 0x40), ('S', 4), ('g_game', 0x40)], sm('g_game', A_MEM)),
         side('S', 0, [('P', 0x40), ('g_game', 0x44)], sm('g_game', A_MEM + [('S', 4)])), False),
        ('scalar into the state object under another name: S -> T', side('S', 0, [('P', 0x40), ('S', 4), ('g_game', 0x40)], sm('g_game', A_MEM)),
         side('T', 0, [('P', 0x40), ('g_game', 0x44)], sm('g_game', A_MEM + [('T', 4)])), False),
        ('scalar into the state object, the use moved to the neighbour member: S -> Z+0x1c', side('S', 0, [('P', 0x40), ('S', 4), ('g_game', 0x40)], sm('g_game', A_MEM)),
         side('Z', 0x1c, [('P', 0x40), ('g_game', 0x44)], sm('g_game', A_MEM + [('S', 4)])), False),
        ('no state map on A (gate b): A plain Y, B member Y', side('Y', 4, [('P', 0x40), ('X', 0x10), ('Y', 0x10), ('Z', 0x20)]), B('Y', 4), True),
    ]
    return out


def run(verbose=False):
    """(failures, number of cases); also the map errors that must be found"""
    bad = []; cs = cases()
    for d, a, b, want in cs:
        r = lediff.compare_symbol(a, b, 'F'); got = r is None
        if a.state_errors or b.state_errors: bad.append('%s: unexpected state map errors %s' % (d, a.state_errors + b.state_errors))
        if got != want: bad.append('%s: %s, expected %s' % (d, 'equivalent' if got else 'different (%s)' % r, 'equivalent' if want else 'different'))
        elif verbose: print('  ok  %-90s %s' % (d, 'equivalent' if got else 'different: ' + r))
    # map errors: a member that is also a symbol of its own; a gap between members
    dup = side('S', 0, [('P', 0x40), ('S', 4), ('g_game', 0x44)], sm('g_game', A_MEM + [('S', 4)]))
    if not any('also a symbol of its own' in e for e in dup.state_errors): bad.append('a member that is also a symbol of its own: not reported')
    gap = side('Y', 0, A_DATA, {'X': ('g_game', 0, 0x10), 'Y': ('g_game', 0x18, 0x10), 'Z': ('g_game', 0x28, 0x18)})
    if not any('expected +0x10' in e for e in gap.state_errors): bad.append('a gap between members: not reported')
    return bad, len(cs) + 2


if __name__ == '__main__':
    bad, n = run('-v' in sys.argv)
    for b in bad: print('  FAIL ' + b)
    print('b4 state-map rule self-test: %s (%d cases)' % ('OK' if not bad else 'FAILED, %d' % len(bad), n))
    sys.exit(1 if bad else 0)
