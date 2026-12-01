#!/usr/bin/env python3
"""Compare two sets of OMF objects (the output of two builds) and say what kind of difference each module has.

usage: tools/refactor/objdiff.py DIR_A DIR_B [--all]
DIR_x is a build/<PROG>/cc directory (or any directory of .OBJ files); objects are paired by file name.

Verdict per object (the first that applies):
  same        byte-identical apart from the dependency record (COMENT class E9: source file time stamps)
  residue     only the uninitialised alignment bytes behind string literals differ (the build patches them)
  names       only name records differ (THEADR, LNAMES, EXTDEF, PUBDEF, COMENT) - same data, same record cuts
  debug       additionally LINNUM / debug-segment records differ
  cuts        the bytes of every segment are equal but the LEDATA records are cut at other offsets (this changes
              the ORDER of the relocation records in the linked LE image, nothing else)
  fixups      segment bytes equal, relocation targets differ
  data        some non-code segment's bytes differ (sizes listed)
  code        the code segment's bytes differ (first differing offset and enclosing public symbol)
"""
import sys, os, struct, hashlib

def records(b):
    o = 0
    while o + 3 <= len(b):
        t = b[o]; n = struct.unpack_from('<H', b, o + 1)[0]; yield t, b[o + 3:o + 3 + n - 1]; o += 3 + n

def idx(d, o): return (((d[o] & 0x7f) << 8) | d[o + 1], o + 2) if d[o] & 0x80 else (d[o], o + 1)

def load(path):
    """dict: segnames [name by segment index], segs {name: bytearray}, cuts {name: [offset]}, fix [(seg, offset, descr)], pubs {seg: [(off, name)]}, other {kind: digest}"""
    b = open(path, 'rb').read(); ln = ['']; segs = ['']; exts = ['']; S = {}; cuts = {}; fix = []; pubs = {}; names = hashlib.sha1(); dbg = hashlib.sha1(); last = None
    for t, d in records(b):
        if t == 0x88:
            if len(d) >= 2 and d[1] == 0xE9: continue            # dependency record: file time stamp
            names.update(d)
        elif t == 0x80: names.update(d)
        elif t == 0x96:
            p = 0
            while p < len(d): ln.append(d[p + 1:p + 1 + d[p]].decode('latin1')); p += 1 + d[p]
        elif t in (0x98, 0x99):
            p = 1 + (3 if (d[0] >> 5) == 0 else 0); ln_ = struct.unpack_from('<I' if t == 0x99 else '<H', d, p)[0]; p += 4 if t == 0x99 else 2
            ni, p = idx(d, p); nm = ln[ni]; k = 2
            while nm in S and nm in segs: nm = '%s#%d' % (ln[ni], k); k += 1
            segs.append(nm); S[nm] = bytearray(ln_); cuts[nm] = []; pubs[nm] = []; S[nm + '@attr'] = bytes(d[:1])
        elif t in (0x8c, 0xb4, 0xb5):
            p = 0
            while p < len(d): exts.append(d[p + 1:p + 1 + d[p]].decode('latin1')); p += 1 + d[p]; _, p = idx(d, p)
        elif t in (0x90, 0x91, 0xb6, 0xb7):
            g, p = idx(d, 0); si, p = idx(d, p)
            if si == 0: p += 2
            while p < len(d):
                name = d[p + 1:p + 1 + d[p]].decode('latin1'); p += 1 + d[p]
                off = struct.unpack_from('<I' if t & 1 else '<H', d, p)[0]; p += 4 if t & 1 else 2; _, p = idx(d, p)
                if si: pubs[segs[si]].append((off, name))
        elif t in (0xa0, 0xa1):
            si, p = idx(d, 0); off = struct.unpack_from('<I' if t == 0xa1 else '<H', d, p)[0]; p += 4 if t == 0xa1 else 2
            S[segs[si]][off:off + len(d) - p] = d[p:]; cuts[segs[si]].append(off); last = (segs[si], off)
        elif t in (0xa2, 0xa3):
            si, p = idx(d, 0); off = struct.unpack_from('<I' if t == 0xa3 else '<H', d, p)[0]; cuts[segs[si]].append(off); last = (segs[si], off)
            S[segs[si] + '@lidata%x' % off] = bytes(d[p:])
        elif t in (0x9c, 0x9d):
            p = 0
            while p < len(d):
                if d[p] & 0x80:
                    loc = (d[p] >> 2) & 15; rel = (d[p] >> 6) & 1; ro = ((d[p] & 3) << 8) | d[p + 1]; fd = d[p + 2]; p += 3; tg = ''
                    if not fd & 0x80 and ((fd >> 4) & 7) < 3: _, p = idx(d, p)
                    if not fd & 8:
                        ti, p = idx(d, p); tg = {0: 'seg:' + (segs[ti] if ti < len(segs) else '?'), 1: 'grp:%d' % ti, 2: 'ext:' + (exts[ti] if ti < len(exts) else '?')}.get(fd & 3, '?')
                    disp = 0
                    if not fd & 4: disp = struct.unpack_from('<I' if t == 0x9d else '<H', d, p)[0]; p += 4 if t == 0x9d else 2
                    if last: fix.append((last[0], last[1] + ro, '%d/%d/%s+%x' % (loc, rel, tg, disp)))
                else:
                    m = (d[p] >> 2) & 7; isf = d[p] & 0x40; p += 1
                    if not isf or m < 3: _, p = idx(d, p)
        elif t in (0x94, 0x95): dbg.update(d)
    for s in pubs: pubs[s].sort()
    return dict(segnames=segs, segs=S, cuts=cuts, fix=fix, pubs=pubs, names=names.hexdigest(), dbg=dbg.hexdigest(), raw=hashlib.sha1(b''.join(bytes([t]) + d for t, d in records(b) if not (t == 0x88 and len(d) >= 2 and d[1] == 0xE9))).hexdigest())

DEBUGSEG = ('$$SYMBOLS', '$$TYPES')
def verdict(a, b):
    if a['raw'] == b['raw']: return 'same', ''
    code = [s for s in a['segs'] if s.startswith('_TEXT') and '@' not in s]
    real = lambda o: {k: v for k, v in o['segs'].items() if k.split('@')[0].split('#')[0] not in DEBUGSEG}
    A, B = real(a), real(b)
    for s in sorted(set(A) | set(B)):
        if s.split('@')[0].split('#')[0].startswith('_TEXT') and A.get(s) != B.get(s):
            x, y = A.get(s, b''), B.get(s, b''); k = next((i for i in range(min(len(x), len(y))) if x[i] != y[i]), min(len(x), len(y)))
            fn = [n for o, n in a['pubs'].get(s, []) if o <= k]; return 'code', '%s: %d -> %d bytes, first difference at 0x%x (%s)' % (s, len(x), len(y), k, fn[-1] if fn else '?')
    diff = [s for s in sorted(set(A) | set(B)) if A.get(s) != B.get(s)]
    residue = False
    if diff == ['CONST'] and len(A['CONST']) == len(B['CONST']):       # string alignment residue (README, alignfix.csv)?
        x, y = A['CONST'], B['CONST']
        residue = all(any(x[q] == 0 and y[q] == 0 for q in range(p & ~3, p)) for p in range(len(x)) if x[p] != y[p])
    if diff and not residue: return 'data', ', '.join('%s %d->%d' % (s, len(A.get(s, b'')), len(B.get(s, b''))) for s in diff)
    strip = lambda o: sorted((s, off, d.split('ext:')[0] + ('ext' + d.split('ext:')[1][d.split('ext:')[1].index('+'):] if 'ext:' in d else '')) for s, off, d in o['fix'] if s.split('#')[0] not in DEBUGSEG)
    if strip(a) != strip(b): return 'fixups', '%d -> %d relocations' % (len(strip(a)), len(strip(b)))
    ca = {s: v for s, v in a['cuts'].items() if s.split('#')[0] not in DEBUGSEG}; cb = {s: v for s, v in b['cuts'].items() if s.split('#')[0] not in DEBUGSEG}
    if ca != cb:
        s = next(s for s in sorted(set(ca) | set(cb)) if ca.get(s) != cb.get(s)); x, y = ca.get(s, []), cb.get(s, [])
        k = next((i for i in range(min(len(x), len(y))) if x[i] != y[i]), min(len(x), len(y)))
        return 'cuts', '%s: %d -> %d records, first moved cut: record %d (0x%x -> 0x%x)' % (s, len(x), len(y), k, x[k] if k < len(x) else -1, y[k] if k < len(y) else -1)
    if a['dbg'] != b['dbg'] or set(a['segs']) - set(A) and {k: v for k, v in a['segs'].items() if k not in A} != {k: v for k, v in b['segs'].items() if k not in B}: return 'debug', ''
    return ('residue' if residue else 'names'), ('only the alignment bytes behind string literals differ (patched by alignfix.csv)' if residue else '')

if __name__ == '__main__':
    args = [x for x in sys.argv[1:] if not x.startswith('--')]
    if len(args) != 2: raise SystemExit(__doc__)
    da, db = args; count = {}
    for f in sorted(os.listdir(da)):
        if not f.endswith('.OBJ'): continue
        if not os.path.exists(os.path.join(db, f)): print('%-14s only in A' % f); continue
        v, why = verdict(load(os.path.join(da, f)), load(os.path.join(db, f))); count[v] = count.get(v, 0) + 1
        if v != 'same' or '--all' in sys.argv: print('%-14s %-7s %s' % (f, v, why))
    for f in sorted(os.listdir(db)):
        if f.endswith('.OBJ') and not os.path.exists(os.path.join(da, f)): print('%-14s only in B' % f)
    print('summary: ' + ', '.join('%s %d' % kv for kv in sorted(count.items())))
