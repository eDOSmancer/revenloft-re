#!/usr/bin/env python3
"""Compare two builds of a program at three levels (docs/REFACTOR.md, oracles a, a' and b).

usage: tools/refactor/lediff.py EXE_A MAP_A EXE_B MAP_B [--list]
  EXE: a bound LE executable (build/CODE.1, build/CODE.2, or the original);  MAP: its WLINK map (build/<PROG>/link/CODE.MAP)

  a   file          the two files are byte-identical
  a'  loaded image  same objects, same page bytes, same SET of relocations: the program in memory is identical; only
                    the order of the relocation records in the file differs (what a moved LEDATA record cut gives)
  b   functions     every public code symbol of A exists in B with the same bytes once (1) relocated fields are
                    replaced by "symbol+offset" of their target and (2) differing rel32 fields of call/jmp/jcc are
                    shown to point at the same symbol+offset; data symbols: same bytes with relocations symbolised.
                    Certifies "only the layout changed".  Trailing alignment filler is not compared.
"""
import sys, struct, re, bisect, hashlib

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
        """{address: byte} is too slow: return [(base, bytearray)] per object and the relocations {address: target address}"""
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

class Build:
    def __init__(self, exe, mp):
        self.le = LE(exe); self.mem, self.rel = self.le.memory(); self.syms = [(self.le.objs[s - 1][1] + o, n, m) for s, o, n, m in readmap(mp)]
        self.syms.sort(); self.addrs = [a for a, _, _ in self.syms]; self.byname = {n: a for a, n, _ in self.syms}
        self.code_end = self.le.objs[0][1] + self.le.objs[0][0]
    def sym(self, addr):
        k = bisect.bisect_right(self.addrs, addr) - 1
        return ('?', addr) if k < 0 else (self.syms[k][1], addr - self.syms[k][0])
    def bytes(self, a, n):
        for base, m in self.mem:
            if base <= a < base + len(m): return bytes(m[a - base:a - base + n])
        return b''
    def extent(self, name):
        a = self.byname[name]; k = bisect.bisect_right(self.addrs, a); e = self.addrs[k] if k < len(self.addrs) else None
        lim = [base + len(m) for base, m in self.mem if base <= a < base + len(m)][0]
        return a, min(e, lim) if e else lim

FILL = (b'\x90', b'\x8b\xc0', b'\x8d\x40\x00', b'\x8d\x80\x00\x00\x00\x00', b'\x00')
def trim(code):
    n = len(code); changed = True
    while changed:
        changed = False
        for f in FILL:
            if n >= len(f) and code[n - len(f):n] == f and n - len(f) > 0: n -= len(f); changed = True; break
    return n

def compare_symbol(A, B, name):
    """None if equivalent, else a reason"""
    a0, a1 = A.extent(name); b0, b1 = B.extent(name); x = A.bytes(a0, a1 - a0); y = B.bytes(b0, b1 - b0); code = a0 < A.code_end
    if code: n = max(trim(x), trim(y)) if abs(trim(x) - trim(y)) > 8 else min(trim(x), trim(y), len(x), len(y))
    else: n = min(len(x), len(y))
    if not code and len(x) != len(y) and not (x[n:].count(0) == len(x) - n and y[n:].count(0) == len(y) - n): return 'size %d -> %d' % (len(x), len(y))
    if len(x) < n or len(y) < n: return 'size %d -> %d' % (len(x), len(y))
    i = 0
    while i < n:
        ra = A.rel.get(a0 + i); rb = B.rel.get(b0 + i)
        if ra is not None or rb is not None:
            if ra is None or rb is None: return 'relocation at +0x%x on one side only' % i
            sa = A.sym(ra); sb = B.sym(rb)
            if sa != sb and not (sa[0] == name and sb[0] == name and ra - a0 == rb - b0): return 'relocation at +0x%x: %s+%x -> %s+%x' % (i, sa[0], sa[1], sb[0], sb[1])
            i += 4; continue
        if x[i] != y[i]:
            if not code: return 'byte at +0x%x' % i
            ok = False
            for j in range(max(0, i - 3), i + 1):                       # a rel32 field that contains byte i
                if j + 4 > n or j < 1: continue
                if not (x[j - 1] in (0xe8, 0xe9) or (j >= 2 and x[j - 2] == 0x0f and 0x80 <= x[j - 1] <= 0x8f)) or x[j - 1] != y[j - 1]: continue
                ta = a0 + j + 4 + struct.unpack_from('<i', x, j)[0]; tb = b0 + j + 4 + struct.unpack_from('<i', y, j)[0]
                if A.sym(ta) == B.sym(tb): ok = True; i = j + 4; break
            if not ok:
                for j in (i,):                                           # rel8 jump into a neighbouring function
                    if j >= 1 and (x[j - 1] == 0xeb or 0x70 <= x[j - 1] <= 0x7f) and x[j - 1] == y[j - 1]:
                        ta = a0 + j + 1 + struct.unpack_from('<b', x, j)[0]; tb = b0 + j + 1 + struct.unpack_from('<b', y, j)[0]
                        if A.sym(ta) == B.sym(tb) and A.sym(ta)[0] != name: ok = True; i = j + 1
            if not ok: return 'byte at +0x%x (%02x -> %02x)' % (i, x[i], y[i])
            continue
        i += 1
    return None

def main(a_exe, a_map, b_exe, b_map, verbose=False):
    fa = open(a_exe, 'rb').read(); fb = open(b_exe, 'rb').read()
    print('a   file:          %s  (%d / %d bytes)' % ('IDENTICAL' if fa == fb else 'different', len(fa), len(fb)))
    A = Build(a_exe, a_map); B = Build(b_exe, b_map); la, lb = A.le, B.le
    same_obj = la.objs == lb.objs; same_pages = la.pages == lb.pages
    same_set = [sorted(p) for p in la.fix] == [sorted(p) for p in lb.fix]; same_order = la.fix == lb.fix
    moved = sum(1 for p, q in zip(la.fix, lb.fix) if p != q)
    print("a'  loaded image:  %s  (objects %s, page bytes %s, relocation set %s, relocation order %s%s)" % (
        'IDENTICAL' if same_obj and same_pages and same_set else 'different', *('same' if x else 'DIFFER' for x in (same_obj, same_pages, same_set, same_order)),
        '' if same_order else ': %d of %d pages reordered' % (moved, len(la.fix))))
    if not same_pages and same_obj:
        d = [i for i, (p, q) in enumerate(zip(la.pages, lb.pages)) if p != q]; nb = sum(sum(1 for u, v in zip(p, q) if u != v) for p, q in zip(la.pages, lb.pages))
        print('      %d pages differ, %d bytes; first at 0x%x' % (len(d), nb, la.addr_of_page(d[0]) + next(i for i, (u, v) in enumerate(zip(la.pages[d[0]], lb.pages[d[0]])) if u != v)))
    names = [n for a, n, m in A.syms if re.match(r'[ma][0-9a-f]{5}$', m)] if not verbose or True else []
    mods = {n: m for a, n, m in A.syms}; bad = []; missing = []; ok = 0; moved_syms = 0
    for n in names:
        if n not in B.byname: missing.append(n); continue
        r = compare_symbol(A, B, n)
        if r: bad.append((n, r))
        else: ok += 1; moved_syms += A.byname[n] != B.byname[n]
    print('b   functions:     %s  (%d symbols of the game modules equivalent, %d of them at another address, %d different, %d missing in B)' % (
        'EQUIVALENT' if not bad and not missing else 'different', ok, moved_syms, len(bad), len(missing)))
    for n, r in bad[:(1000 if verbose else 12)]: print('      %s (%s): %s' % (n, mods[n], r))
    if missing: print('      missing: ' + ' '.join(missing[:12]))
    return fa == fb, same_obj and same_pages and same_set, not bad and not missing

if __name__ == '__main__':
    args = [x for x in sys.argv[1:] if not x.startswith('--')]
    if len(args) != 4: raise SystemExit(__doc__)
    r = main(*args, verbose='--list' in sys.argv); sys.exit(0 if r[2] else 1)
