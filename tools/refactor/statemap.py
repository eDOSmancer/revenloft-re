#!/usr/bin/env python3
"""The map of the state objects (step 3.10): which original global is which member of which state struct.

usage: tools/refactor/statemap.py [--check]
  reads   include/c1state.h, include/c2state.h (the struct definitions; each member line names the original global as
          `/* g_name ... */`) and docs/refactor/globals.csv (the size of each original object in the reference)
  writes  link/modular/statemap.txt   `PROG:OLD  OBJECT  OFFSET  SIZE`: the original global OLD (new name) is the
                                      member of the state object OBJECT at OFFSET, SIZE bytes - gate b
                                      (tools/refactor/lediff.py --statemap) compares OLD of the reference with these
                                      bytes of OBJECT, and the test runner (tools/refactor/testrun.py) defines OLD as a
                                      label inside the stub of OBJECT in unit tests
          include/c1stchk.h, include/c2stchk.h   compile-time checks of the same layout (offset and size of every
                                      member, size of every struct; check.h style: an extern array of size 1 or -1),
                                      included by the file that defines the objects - the compiler confirms the map
  The members follow each other without padding (WCC386's default packing is one byte), so the offsets are the sums of
  the sizes; a struct's object is named in the header by `extern struct TAG OBJECT;`.  A member `struct TAG name;` of a
  struct of the same header that has no object (lane 4.G2: struct view_state inside struct game_state) stands for that
  struct's members, at their offsets: the map names the originals as before, the checks name `name.member`.
  A member line that names several originals (`/* g_a, g_b, g_c: ... */`, lane 4.A1) is one array or record that the
  original image names piece by piece: the map has one line per original, one behind the other; the member is checked
  at the first one's offset with the sum of their sizes.
  A member line `/* +: ... */` (lane 4.A1c) continues the member ahead of it: the originals named there are cut otherwise
  than the object's real parts (a table's label one element early, the first byte of the next table counted to the one
  ahead), so the members of the group together stand for those originals - the group is checked from the first member's
  offset to the end of its last member with the sum of the originals' sizes.
  --check  write nothing; exit 1 if the files are not what the headers give
"""
import os, re, sys, csv
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def sizes(prog):
    names = {r['original']: r['new'] for r in csv.DictReader(open(os.path.join(ROOT, 'names', prog + '.csv'), newline=''))}
    out = {}
    for r in csv.DictReader(open(os.path.join(ROOT, 'docs', 'refactor', 'globals.csv'))):
        if r['prog'] == prog: out[names.get(r['object'], r['object'])] = int(r['size'] or 4)
    return out


CONT = {}       # (prog, struct tag) -> {first member of a group: its last member} (`+:` member lines, lane 4.A1c)


def parse(prog):
    """[(struct tag, object, [(member, old global)])] of include/c<n>state.h; a member that is itself a struct of the
    header (`struct TAG name;`, a struct without an object of its own: lane 4.G2's struct view_state inside the game
    state) stands for that struct's members, named `name.member`, at their offsets inside it"""
    h = os.path.join(ROOT, 'include', 'c%sstate.h' % prog[-1])
    if not os.path.exists(h): return []
    text = open(h).read(); out = []; structs = {}; order = []; nested = set()
    for m in re.finditer(r'struct\s+(\w+)\s*\{(.*?)\n\};', text, re.S):
        tag = m.group(1); mem = []
        for l in m.group(2).split('\n'):
            c = re.match(r'\s*[A-Za-z_][\w ]*?[\w*]\s*\b([A-Za-z_]\w*)((?:\[[^\]]*\])*)\s*;\s*/\*\s*\+:', l)
            if c:                                   # lane 4.A1c: a further member of the group of the member ahead
                if not mem: raise SystemExit('%s: struct %s: a `+:` member line without a member ahead: %r' % (h, tag, l))
                CONT.setdefault((prog, tag), {})[next(a for a, old in reversed(mem) if not a.startswith('+'))] = c.group(1); continue
            n = re.match(r'\s*struct\s+(\w+)\s+([A-Za-z_]\w*)\s*;', l)
            x = re.match(r'\s*[A-Za-z_][\w ]*?[\w*]\s*\b([A-Za-z_]\w*)((?:\[[^\]]*\])*)\s*;\s*/\*\s*(g_\w+(?:\s*,\s*g_\w+)*)', l)
            if n and n.group(1) in structs:
                nested.add(n.group(1)); mem += [('%s.%s' % (n.group(2), a), old) for a, old in structs[n.group(1)]]
            elif x:
                # several originals in one member (lane 4.A1: `/* g_a, g_b, g_c: ... */`): the pieces the original image
                # names of one array or record, one behind the other; the member is checked as their sum (`+`: a piece)
                olds = re.split(r'\s*,\s*', x.group(3)); mem.append((x.group(1), olds[0])); mem += [('+' + x.group(1), o) for o in olds[1:]]
            elif l.strip() and not l.strip().startswith(('/*', '*', '//')): raise SystemExit('%s: struct %s: member line without the original global: %r' % (h, tag, l))
        structs[tag] = mem; order.append(tag)
    for tag in order:
        obj = re.search(r'extern\s+struct\s+%s\s+(\w+)\s*;' % tag, text)
        if not obj:
            if tag in nested: continue
            raise SystemExit('%s: no object of struct %s' % (h, tag))
        out.append((tag, obj.group(1), structs[tag]))
    return out


def generate():
    files = {}; lines = ['# Generated by tools/refactor/statemap.py from include/c1state.h and include/c2state.h (step 3.10): the original',
                         '# global (new name) is the member of the state object at the offset, with the size of the original object.',
                         '# Gate b (tools/refactor/lediff.py --statemap) compares the original by these bytes; docs/refactor/phase3-rules.md 4.',
                         '# PROG:OLD  OBJECT  OFFSET  SIZE']
    for prog in ('CODE1', 'CODE2'):
        sz = sizes(prog); chk = ['/* generated by tools/refactor/statemap.py: the layout of include/c%sstate.h as link/modular/statemap.txt' % prog[-1],
                                 '   gives it (an extern array of size -1 does not compile); included by the file that defines the objects only */',
                                 '#ifndef _C%sSTCHK_H' % prog[-1], '#define _C%sSTCHK_H' % prog[-1], '#include "c%sstate.h"' % prog[-1],
                                 '#include <stddef.h>',     # offsetof: a constant expression for every compiler (lane 4.X1; the cast of a null member address is none for gcc)
                                 '#define STATE_CHECK(tag, m, off, n) extern char state_check_##tag##_##m[offsetof(struct tag, m) == (off) && sizeof(((struct tag *)0)->m) == (n) ? 1 : -1]',
                                 '#define STATE_SIZE(tag, n) extern char state_size_##tag[sizeof(struct tag) == (n) ? 1 : -1]']
        if not parse(prog): continue
        if any('.' in m for tag, obj, mem in parse(prog) for m, old in mem):    # a member inside a nested struct
            chk.append('#define STATE_CHECKM(tag, id, m, off, n) extern char state_check_##tag##_##id[offsetof(struct tag, m) == (off) && sizeof(((struct tag *)0)->m) == (n) ? 1 : -1]')
        if CONT and any(p == prog for p, tag in CONT):    # a group of members (`+:` lines): from the first one's offset to the last one's end
            chk.append('#define STATE_CHECKR(tag, m, last, off, n) extern char state_check_##tag##_##m[offsetof(struct tag, m) == (off) && offsetof(struct tag, last) + sizeof(((struct tag *)0)->last) == (off) + (n) ? 1 : -1]')
        for tag, obj, mem in parse(prog):
            off = 0
            for k, (m, old) in enumerate(mem):
                if old not in sz: raise SystemExit('%s: %s is no object of globals.csv' % (prog, old))
                lines.append('%s:%-28s %-12s 0x%05x  0x%05x' % (prog, old, obj, off, sz[old]))
                if m.startswith('+'): off += sz[old]; continue      # a further piece of the member ahead (checked with it)
                n = sz[old]; j = k + 1
                while j < len(mem) and mem[j][0] == '+' + m: n += sz[mem[j][1]]; j += 1
                last = CONT.get((prog, tag), {}).get(m)
                chk.append(('STATE_CHECKM(%s, %s, %s, 0x%x, 0x%x);' % (tag, m.replace('.', '_'), m, off, n)) if '.' in m else
                           'STATE_CHECKR(%s, %s, %s, 0x%x, 0x%x);' % (tag, m, last, off, n) if last else
                           'STATE_CHECK(%s, %s, 0x%x, 0x%x);' % (tag, m, off, n)); off += sz[old]
            chk.append('STATE_SIZE(%s, 0x%x);' % (tag, off))
        chk.append('#endif')
        files[os.path.join(ROOT, 'include', 'c%sstchk.h' % prog[-1])] = '\n'.join(chk) + '\n'
    files[os.path.join(ROOT, 'link', 'modular', 'statemap.txt')] = '\n'.join(lines) + '\n'
    # the assembler users: `g_name equ OBJECT+0XXXXh   ; state member ...` lines keep the member's offset of the map
    # (the assembler build has no include files; the old name stays the operand, the relocation goes to OBJECT + offset)
    maps = {}
    for l in lines:
        w = l.split()
        if len(w) == 4 and ':' in w[0]: p, old = w[0].split(':'); maps[p, old] = (w[1], int(w[2], 16))
    rx = re.compile(r'^(\s*)(g_\w+)(\s+equ\s+)(\w+)\+0[0-9a-fA-F]+h(\s*;\s*state member.*)$', re.M)
    for r, ds, fs in os.walk(os.path.join(ROOT, 'src')):
        for f in fs:
            if not f.endswith('.asm'): continue
            path = os.path.join(r, f); text = open(path, encoding='latin-1', newline='').read()
            if not rx.search(text): continue
            prog = 'CODE2' if 'CODE2' in text.split('\n', 1)[0] or '@modular CODE2' in text else 'CODE1'
            def fix(m):
                key = next(((p, m.group(2)) for p in ('CODE2', 'CODE1') if (p, m.group(2)) in maps), None)
                if key is None: raise SystemExit('%s: %s is no member of the state map' % (path, m.group(2)))
                obj, off = maps[key]
                return '%s%s%s%s+0%05xh%s' % (m.group(1), m.group(2), m.group(3), obj, off, m.group(5))
            files[path] = rx.sub(fix, text)
    return files


def read_map(prog, path=None):
    """{old (new name): (object, offset, size)} of statemap.txt for prog"""
    path = path or os.path.join(ROOT, 'link', 'modular', 'statemap.txt'); out = {}
    if not os.path.exists(path): return out
    for l in open(path):
        l = l.split('#')[0].split()
        if len(l) != 4: continue
        p, old = l[0].split(':', 1)
        if p == prog: out[old] = (l[1], int(l[2], 16), int(l[3], 16))
    return out


if __name__ == '__main__':
    fs = generate(); bad = []
    for f, t in fs.items():
        cur = open(f, encoding='latin-1', newline='').read() if os.path.exists(f) else None
        if cur != t:
            bad.append(os.path.relpath(f, ROOT))
            if '--check' not in sys.argv: open(f, 'w', encoding='latin-1', newline='').write(t)
    if '--check' in sys.argv:
        print('statemap: %s' % ('OK' if not bad else 'out of date: ' + ' '.join(bad))); sys.exit(1 if bad else 0)
    print('statemap: written %s' % (' '.join(bad) if bad else '(unchanged)'))
