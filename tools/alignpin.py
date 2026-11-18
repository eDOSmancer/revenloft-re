#!/usr/bin/env python3
"""The bytes of the data object that no object record writes: derive them from a verified build (link/<PROG>/alignfix.csv).

usage: tools/alignpin.py generate PROG [BUILD]    write link/<PROG>/alignfix.csv from the build in BUILD (default: build/)
       tools/alignpin.py check    PROG [BUILD]    the file lists exactly the bytes `generate` would list (exit 1 if not)
       tools/alignpin.py holes    PROG [BUILD]    print the uncovered ranges per module and segment
PROG is CODE1 or CODE2.  BUILD must hold a build whose SHA-1 matches expected.sha1 (BUILD/CODE.n,
BUILD/CODEn/link/LINK.LNK, the objects in BUILD/CODEn/link/ and the map BUILD/CODEn/link/CODE.MAP).

WCC386 aligns the next string literal (or other constant) by advancing its output position without writing, and a
segment may be declared longer than its last data record; the linker fills such bytes with zero, but in the originals
they hold whatever the compiler's heap held (README, "Inputs that are not source").  Which of those bytes happen to
be zero in a build from today's sources depends on today's compiler memory: a module compiled from fragments or with
other names can leave other values there (docs/REFACTOR.md, experiment 8).  So the list pins EVERY such byte: every
byte inside an object's contribution to an initialised segment of the data object (CONST, CONST2, _DATA, ...) that no
LEDATA / LIDATA record of that object covers, with its value in the verified image.  Gaps between two objects' parts
(the linker's alignment) and _BSS / STACK are not listed: no compiler writes them.

The placement of each object's segment parts is recomputed from the objects (file order of LINK.LNK, each part at its
SEGDEF alignment relative to the segment's address in the map) and checked against the image: every covered byte must equal
the image, and each segment must end where the map says.
"""
import sys, os, re, csv, struct, hashlib
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import lediff

ALIGN = {0: 1, 1: 1, 2: 2, 3: 16, 4: 256, 5: 4, 6: 4096}          # SEGDEF A field (absolute: no alignment)
NOT_WRITTEN = ('_BSS', 'STACK')                                    # segments that hold no data in the image

def records(b):
    o = 0
    while o + 3 <= len(b):
        t = b[o]; n = struct.unpack_from('<H', b, o + 1)[0]; yield t, b[o + 3:o + 3 + n - 1]; o += 3 + n

def idx(d, o): return (((d[o] & 0x7f) << 8) | d[o + 1], o + 2) if d[o] & 0x80 else (d[o], o + 1)

def lidata_size(d, p, big):
    """expanded size of one LIDATA data block starting at p -> (size, next p)"""
    rep = struct.unpack_from('<I' if big else '<H', d, p)[0]; p += 4 if big else 2
    cnt = struct.unpack_from('<H', d, p)[0]; p += 2
    if cnt == 0: n = d[p]; return rep * n, p + 1 + n
    tot = 0
    for _ in range(cnt): s, p = lidata_size(d, p, big); tot += s
    return rep * tot, p

def segments(path):
    """[(segment name, length, alignment, [(offset, bytes or None, size)], {offsets other records refer to},
    {offsets of bytes that relocations overwrite})] in SEGDEF
    order.  The referenced offsets come from the FIXUPP records whose target is a segment of this object (the
    displacement is the inline value at the fixed-up location: WCC386 writes them so)."""
    b = open(path, 'rb').read(); ln = ['']; segs = [None]; last = None; threads = {}; easy = False
    for t, d in records(b):
        if t == 0x88 and len(d) >= 2 and d[1] == 0xAA: easy = True                         # Easy OMF-386: 32-bit fields in 98/A0/9C
        if easy and t in (0x98, 0xa0, 0xa2, 0x9c): t += 1
        if t == 0x96:
            p = 0
            while p < len(d): ln.append(d[p + 1:p + 1 + d[p]].decode('latin1')); p += 1 + d[p]
        elif t in (0x98, 0x99):
            a = d[0] >> 5; p = 1 + (3 if a == 0 else 0); big = t == 0x99
            length = struct.unpack_from('<I' if big else '<H', d, p)[0]; p += 4 if big else 2
            if d[0] & 2 and not big: length = 0x10000                                       # B bit: 64 KB
            ni, p = idx(d, p); segs.append([ln[ni], length, ALIGN[a], [], set(), set()])
        elif t in (0xa0, 0xa1):
            si, p = idx(d, 0); off = struct.unpack_from('<I' if t == 0xa1 else '<H', d, p)[0]; p += 4 if t == 0xa1 else 2
            segs[si][3].append((off, bytes(d[p:]), len(d) - p)); last = (si, off, bytes(d[p:]))
        elif t in (0xa2, 0xa3):
            si, p = idx(d, 0); off = struct.unpack_from('<I' if t == 0xa3 else '<H', d, p)[0]; p += 4 if t == 0xa3 else 2
            size = 0
            while p < len(d): s, p = lidata_size(d, p, t == 0xa3); size += s
            segs[si][3].append((off, None, size)); last = None                              # expanded content: not compared
        elif t in (0x9c, 0x9d):
            p = 0
            while p < len(d):
                if d[p] & 0x80:
                    loc = (d[p] >> 2) & 15; ro = ((d[p] & 3) << 8) | d[p + 1]; fd = d[p + 2]; p += 3
                    if not fd & 0x80 and ((fd >> 4) & 7) < 3: _, p = idx(d, p)
                    if fd & 8: method, ti = threads[fd & 3]
                    else: method = fd & 3; ti, p = idx(d, p)
                    disp = 0
                    if not fd & 4: disp = struct.unpack_from('<I' if t == 0x9d else '<H', d, p)[0]; p += 4 if t == 0x9d else 2
                    w = {9: 4, 13: 4, 11: 6, 3: 4, 1: 2, 5: 4 if easy else 2, 2: 2, 0: 1, 4: 1}.get(loc, 4)   # Easy OMF: 5 = offset32
                    if last: segs[last[0]][5].update(range(last[1] + ro, last[1] + ro + w))
                    if method == 0 and last and loc in (9, 13, 11, 1, 5, 3):
                        v = int.from_bytes(last[2][ro:ro + min(w, 4)], 'little')
                        segs[ti][4].add(disp + v)
                else:
                    m = (d[p] >> 2) & 7; isf = d[p] & 0x40; n = d[p] & 3; p += 1; ti = 0
                    if not isf or m < 3: ti, p = idx(d, p)
                    if not isf: threads[n] = (m & 3, ti)
    return [tuple(s) for s in segs[1:]]

def padding(data, starts, length):
    """offsets of the alignment bytes behind string literals: for every referenced offset t on a dword boundary, the
    bytes behind the first NUL of the last four bytes ahead of t, if the item that ends at t has no NUL before them
    (a string; tables with zeros are not touched)"""
    out = []; st = sorted(x for x in starts if 0 <= x <= length) + [length]
    for s, t in zip(st, st[1:]):
        if t % 4 or t - s < 2: continue
        w = data[max(s, t - 4):t]; q = w.find(0)
        if q < 0 or q == len(w) - 1 or 0 in data[s:max(s, t - 4)]: continue
        out += range(max(s, t - 4) + q + 1, t)
    return out

def mapsegments(path):
    """{segment name: (object number, offset, size)} from the WLINK map"""
    out = {}
    for l in open(path, errors='replace'):
        m = re.match(r'(\S+)\s+\S+\s+(?:\S+\s+)?(000[12]):([0-9a-f]{8})\s+([0-9a-f]{8})\s*$', l)
        if m: out[m.group(1)] = (int(m.group(2)), int(m.group(3), 16), int(m.group(4), 16))
    return out

def holes(prog, build):
    """[(linear address, value, module)] of every uncovered byte, after checking placement and covered bytes"""
    d = os.path.join(build, prog); lk = os.path.join(d, 'link'); exe = os.path.join(build, 'CODE.' + prog[-1])
    want = dict(l.split()[::-1] for l in open(os.path.join(ROOT, 'expected.sha1')) if l.strip())
    if hashlib.sha1(open(exe, 'rb').read()).hexdigest() != want['CODE.' + prog[-1]]:
        raise SystemExit('%s: not a verified build (SHA-1 differs from expected.sha1)' % exe)
    le = lediff.LE(exe); mem, _ = le.memory()
    def byte(a):
        for base, m in mem:
            if base <= a < base + len(m): return m[a - base]
        raise SystemExit('address %08x outside the image' % a)
    files = [l.split(None, 1)[1].strip() for l in open(os.path.join(lk, 'LINK.LNK')) if l.lower().startswith('file ')]
    ms = mapsegments(os.path.join(lk, 'CODE.MAP')); start = {n: le.objs[o - 1][1] + off for n, (o, off, size) in ms.items()}; cur = dict(start)
    cmods = {l.split()[1] for l in open(os.path.join(ROOT, 'link', prog, 'order.txt')) if l.split()[:1] == ['c']}
    out = []
    for f in files:
        mod = os.path.splitext(f)[0].lower()
        for name, length, align, recs, refs, fixed in segments(os.path.join(lk, f)):
            if name not in cur and (name.startswith('$$') or not length): continue             # debug information / empty: not linked
            if name not in cur: raise SystemExit('%s: segment %s not in the map' % (f, name))
            base = start[name] + (cur[name] - start[name] + align - 1) // align * align; cur[name] = base + length   # WLINK: aligned relative to the segment
            if name in NOT_WRITTEN or ms[name][0] != 2 or not length: continue
            cov = bytearray(length); data = bytearray(length)
            for off, content, n in recs:
                cov[off:off + n] = b'\1' * n
                if content is not None: data[off:off + n] = content
            pad = set(padding(data, refs, length))
            for i in range(length):
                if cov[i] and i not in pad and i not in fixed and data[i] != byte(base + i) and any(r[1] is not None and r[0] <= i < r[0] + r[2] for r in recs):
                    raise SystemExit("%s %s: placement check failed at %08x (part at %08x: %02x, image %02x)" % (f, name, base + i, base, data[i], byte(base + i)))
            if mod in cmods: out += [(base + i, byte(base + i), mod, 'pad' if cov[i] else 'hole') for i in range(length) if not cov[i] or i in pad]
    for n, (o, off, size) in ms.items():
        if size and n not in NOT_WRITTEN and cur[n] != le.objs[o - 1][1] + off + size: raise SystemExit('segment %s: computed end %08x, map %08x' % (n, cur[n], le.objs[o - 1][1] + off + size))
    return out

def path(prog): return os.path.join(ROOT, 'link', prog, 'alignfix.csv')

def read(prog): return [(int(r['addr'], 16), int(r['byte'], 16), r['module'], r.get('why', '')) for r in csv.DictReader(open(path(prog)))]

if __name__ == '__main__':
    if len(sys.argv) < 3 or sys.argv[1] not in ('generate', 'check', 'holes') or sys.argv[2] not in ('CODE1', 'CODE2'): raise SystemExit(__doc__)
    cmd, prog = sys.argv[1:3]; build = sys.argv[3] if len(sys.argv) > 3 else os.path.join(ROOT, 'build')
    rows = holes(prog, build)
    if cmd == 'generate':
        with open(path(prog), 'w', newline='') as f:
            f.write('addr,byte,module,why\n' + ''.join('%08x,%02x,%s,%s\n' % r for r in rows))
        print('%s: %d bytes (%d padding, %d uncovered) in %d modules, %d of them non-zero' % (os.path.relpath(path(prog), ROOT), len(rows),
              sum(r[3] == 'pad' for r in rows), sum(r[3] == 'hole' for r in rows), len({r[2] for r in rows}), sum(1 for r in rows if r[1])))
    elif cmd == 'check':
        have = read(prog)
        if have != rows:
            a, b = set(have), set(rows)
            raise SystemExit('%s: %d rows missing, %d rows not in the derived list (run `tools/alignpin.py generate %s` on a verified build)' % (path(prog), len(b - a), len(a - b), prog))
        print('%s: all %d bytes pinned' % (path(prog), len(rows)))
    else:
        run = []
        for r in rows + [(None, 0, None, None)]:
            if run and (r[0] != run[-1][0] + 1 or r[2:] != run[-1][2:]):
                print('%-8s %-4s %08x..%08x  %d bytes  %s' % (run[0][2], run[0][3], run[0][0], run[-1][0], len(run), bytes(x[1] for x in run).hex())); run = []
            if r[0] is not None: run.append(r)
