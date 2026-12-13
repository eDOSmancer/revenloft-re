#!/usr/bin/env python3
"""The game pad's overlay as the window shows it (phase 6, lane 6.S; docs/REFACTOR.md 6.7 "Status: 6.S", docs/gamepad.md).

usage: tools/port/ovlshot.py shoot [--prefix=P] [--sizes='640x400 1280x800 ...'] [--every] [--into=DIR] [SCENARIO ...]
       tools/port/ovlshot.py measure [--prefix=P]
       tools/port/ovlshot.py png FILE.bmp ...

shoot    the FIX=all SDL program (build/sdl-direct-64-fix/ravenloft) in lock step with the scenarios of tests/sdl (pad*.txt,
         ovl*.txt; default: all of SCENARIOS), each `overlay LABEL` line followed by `wshot LABEL` (src/platform/sdl/script.c:
         the picture with the overlay at each window size, drawn by sdl.c's own code and read back; the picture alone);
         the pictures as PNG under build/6s/shots/P-SCENARIO-LABEL-WxH.png (P: before / after ...), the logs under
         build/6s/run/.  The pictures hold the game's graphics: build/ only, never committed.
measure  the table build/6s/measure-P.txt: every frame of every shot against what it frames - the target's frame as the
         game gave it (the log's items), the drawn extent of the thing in the picture without the overlay (the bounding box
         of the pixels that differ from the frame's surroundings, see drawn_box), the frame as found in the window picture
         (the highlight colour's pixels) against the rectangle pf_overlay_to_window gives; margins left / top / right /
         bottom in picture pixels.
png      BMP files (as SDL_SaveBMP writes them) to PNG beside them.
Needs the game data (GAMEDIR) and chars1's CHARS (make test T=chars1), as tools/port/sdltest.py's e2e."""
import os, re, sys, struct, zlib, shutil, subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', '6s')
SIZES = '640x400 1280x800 1280x960a 1366x768'
# name: (script, options of the run) - as tools/port/sdltest.py's pad*_e2e run them
SCENARIOS = {
    'pad2': ('pad2.txt', {}), 'pad3': ('pad3.txt', {}), 'pad4': ('pad4.txt', {}), 'pad5': ('pad5.txt', {}),
    'pad6': ('pad6.txt', {}), 'pad6s': ('pad6s.txt', {}), 'pad6m': ('pad6m.txt', {}), 'pad6b': ('pad6b.txt', {}),
    'pad6d': ('pad6d.txt', {}), 'pad6c': ('pad6c.txt', {'only': '1', 'chars_file': False}),
    'pad7a': ('pad7a.txt', {}), 'pad7e': ('pad7e.txt', {}), 'pad7l': ('pad7l.txt', {}),
    'pad7i': ('pad7i.txt', {'limit': 60, 'chars_file': False, 'block': '64:1,08:71,72:0'}),
    'pad2m': ('pad2.txt', {'ini': 'pad-marker 1\n', 'after': {'screen focus': 'wshot focus'}}),   # the focus marker
    'ovl1': ('ovl1.txt', {}), 'ovl2': ('ovl2.txt', {}), 'ovl3': ('ovl3.txt', {}),
}

# ------------------------------------------------------------------ pictures
def bmp_read(path):
    """(w, h, rows: bytes of r, g, b per pixel, top row first) of a BMP of 24 or 32 bits"""
    b = open(path, 'rb').read()
    off, = struct.unpack_from('<I', b, 10)
    hs, w, h, planes, bpp, comp = struct.unpack_from('<IiiHHI', b, 14)
    masks = (0xff0000, 0xff00, 0xff)
    if comp == 3 or comp == 6: masks = struct.unpack_from('<III', b, 54 if hs < 52 else 14 + 40)
    top = h < 0; h = abs(h); bpp //= 8; stride = (w * bpp + 3) & ~3
    def shift(m): return (m & -m).bit_length() - 1
    sh = [shift(m) for m in masks]
    rows = []
    for y in range(h):
        r0 = off + stride * (y if top else h - 1 - y)
        line = bytearray(3 * w)
        if bpp == 4:
            px = struct.unpack_from('<%dI' % w, b, r0)
            for x, v in enumerate(px):
                line[3 * x] = (v & masks[0]) >> sh[0]; line[3 * x + 1] = (v & masks[1]) >> sh[1]; line[3 * x + 2] = (v & masks[2]) >> sh[2]
        else:
            for x in range(w): line[3 * x], line[3 * x + 1], line[3 * x + 2] = b[r0 + 3 * x + 2], b[r0 + 3 * x + 1], b[r0 + 3 * x]
        rows.append(bytes(line))
    return w, h, rows

def png_write(path, w, h, rows):
    def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    raw = b''.join(b'\0' + r for r in rows)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) +
                           chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))

def png_read(path):
    """(w, h, rows) of a PNG as png_write writes it (8-bit RGB, filters of any kind)"""
    b = open(path, 'rb').read(); p = 8; idat = b''; w = h = 0
    while p < len(b):
        n, = struct.unpack_from('>I', b, p); t = b[p + 4:p + 8]; d = b[p + 8:p + 8 + n]; p += 12 + n
        if t == b'IHDR': w, h = struct.unpack_from('>II', d)
        elif t == b'IDAT': idat += d
    raw = zlib.decompress(idat); s = 3 * w; rows = []; prev = bytearray(s)
    for y in range(h):
        f = raw[y * (s + 1)]; line = bytearray(raw[y * (s + 1) + 1:(y + 1) * (s + 1)])
        for x in range(s):
            a = line[x - 3] if x >= 3 else 0; up = prev[x]; c = prev[x - 3] if x >= 3 else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + up) & 255
            elif f == 3: line[x] = (line[x] + (a + up) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(up - c), abs(a - c), abs(a + up - 2 * c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else up if pb <= pc else c)) & 255
        rows.append(bytes(line)); prev = line
    return w, h, rows

# ------------------------------------------------------------------ shooting
def instrument(lines, every=False, after={}):
    """each `overlay LABEL` followed by `wshot LABEL`; every: each `padby` / `padto` line too (`wshot sNNN`, NNN the line's
    number in the expanded script: every screen the scenario passes)"""
    out = []; k = -1
    for l in lines:
        out.append(l)
        w = l.split()
        if w[:1] != ['wshot']: k += 1          # (the label: the line's number without the scenario's own wshot lines)
        if w[:1] == ['overlay'] and len(w) > 1: out.append('wshot %s' % w[1])
        elif l in after: out.append(after[l])
        elif every and w[:1] in (['padby'], ['padto']): out.append('wshot s%03d' % k)
    return out

def shoot(prefix, sizes, names, every=False, into='shots'):
    sys.argv = [sys.argv[0], '--backend=direct', '--bits=64', '--fix=all']
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import sdltest as S, testrun as T, hostprog as HP
    cfg = T.config()
    shots = os.path.join(OUT, into); os.makedirs(shots, exist_ok=True)
    for nm in names:
        f, o = SCENARIOS[nm]
        lines = instrument(S.pad7_lines(f), every, o.get('after', {}))
        d = os.path.join(OUT, 'run', nm); bmp = os.path.join(d, 'bmp')
        if os.path.exists(d): shutil.rmtree(d)
        os.makedirs(bmp)
        sp = os.path.join(d, 'script.txt'); open(sp, 'w').write('\n'.join(lines) + '\n')
        run = os.path.join(d, 'run')
        shutil.copytree(cfg['GAMEDIR'], run)
        for dp, dn, fn in os.walk(run):
            for x in fn: os.chmod(os.path.join(dp, x), 0o644)
        chars = os.path.join(ROOT, 'build', 'test', 'CODE1', 'run', 'CHARS1', 'CHARS')
        if o.get('chars_file', True): shutil.copy(chars, os.path.join(run, 'CHARS'))
        elif os.path.exists(os.path.join(run, 'CHARS')): os.remove(os.path.join(run, 'CHARS'))
        if o.get('ini'): open(os.path.join(run, 'RAVENLOFT.INI'), 'w').write(o['ini'])
        limit = o.get('limit', 200)
        cmd = [S.EXE, '--game', run, '--lockstep', sp, '--scale', '1', '--only', o.get('only', '2')] + \
              (['--block', o.get('block', S.BLOCK)] if o.get('only', '2') == '2' else []) + (['--cd', HP.cd_root()] if HP.cd_root() else [])
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RAVENLOFT_LIMIT=str(limit),
                   RAVENLOFT_WSHOT_DIR=bmp, RAVENLOFT_WSHOT_SIZES=sizes)
        env.pop('RAVENLOFT_PRESENT', None)
        try: p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=limit + 60, env=env); err = p.stderr
        except subprocess.TimeoutExpired: err = 'timeout'
        log = open(os.path.join(run, 'SDL.LOG')).read() if os.path.exists(os.path.join(run, 'SDL.LOG')) else ''
        open(os.path.join(d, 'SDL.LOG'), 'w').write(log); open(os.path.join(d, 'STDERR.TXT'), 'w').write(err)
        lg = os.path.join(OUT, 'logs-' + prefix); os.makedirs(lg, exist_ok=True); open(os.path.join(lg, nm + '.log'), 'w').write(log)
        shutil.rmtree(run)
        n = 0
        for x in sorted(os.listdir(bmp)):
            w, h, rows = bmp_read(os.path.join(bmp, x))
            png_write(os.path.join(shots, '%s-%s-%s.png' % (prefix, nm, x[:-4])), w, h, rows); n += 1
        print('%s: %d pictures, %d wshot lines, %s' % (nm, n, log.count(' wshot '), err.strip().splitlines()[-1:] if err.strip() else ''))

# ------------------------------------------------------------------ measuring
HIGHLIGHT, DIM = (255, 208, 64), (128, 128, 128)       # src/platform/sdl/sdl.c ovl_rgb
# the frames measured: (scenario, shot label, the screen and target, how the entry's drawn extent is found, the screen's own
# click rectangle as the game's code has it - row, col, h, w -, the window searched - row, col, h, w).  Methods (drawn_box):
# 'notred' - the pixels of the window that are not the red stone's (red 40 above green and blue, these two alike): text and buttons on
# the stone screens; 'ring' - the pixels whose colour does not occur on the window's edge; 'lit:LABEL' - the pixels that
# differ from shot LABEL of the same screen (where another entry is lit); 'cell' - the extent read off the picture by hand
# (the window field: row, col, h, w; a dump of the picture's pixels round the entry), or none (a free point, an empty place);
# 'text' - a framed text (its letters measured in the window pictures)
MEASURED = [
    ('pad6s', 's017', 'menu bar: REST', 'lit:s021', (0, 0, 0x40, 0x28), (0, 0, 0x40, 0x28)),
    ('pad6s', 's037', 'menu bar: SAVE', 'lit:s033', (0, 0xc8, 0x40, 0x28), (0, 0xc8, 0x40, 0x28)),
    ('pad6m', 's043', 'menu bar: OPTIONS', 'lit:s039', (0, 0x118, 0x40, 0x28), (0, 0x118, 0x40, 0x28)),
    ('pad6m', 's047', 'options: click speed slider', 'notred', (0xf, 0x78, 25, 0xc8), (0xd, 0x74, 0x1c, 0xc4)),
    ('pad6m', 's052', 'options: floors check box', 'notred', (0x2d, 0x78, 25, 0x30), (0x2b, 0x74, 0x1c, 0x40)),
    ('pad6m', 's068', 'options: distancing slider', 'notred', (0xa5, 0x78, 25, 0xc8), (0xa3, 0x74, 0x1c, 0xc4)),
    ('pad6m', 's080', 'options: palette slider', 'notred', (0xff, 0x78, 25, 0xc8), (0xfd, 0x74, 0x1c, 0xc4)),
    ('pad6m', 's084', 'options: step movement box', 'notred', (0x11d, 0x78, 25, 0x30), (0x11b, 0x74, 0x1c, 0x40)),
    ('pad6s', 's042', 'save: slot 1 (named)', 'notred', (0x15, 0x14, 0x1a, 0x48), (0x13, 0x10, 0x1e, 0x128)),
    ('pad7a', 's201', 'load: slot 1', 'notred', (0x15, 0x14, 0x1a, 0x48), (0x13, 0x10, 0x1e, 0x128)),
    ('pad6', 's018', 'dialogue: answer 1', 'notred', (0xdd, 0x17, 0x16, 0x113), (0xdd, 0x16, 0x16, 0x114)),
    ('pad6', 's022', 'dialogue: answer 2', 'notred', (0xf3, 0x17, 0x16, 0x113), (0xf3, 0x16, 0x16, 0x114)),
    ('pad7i', 's011', 'title menu: Show Introduction', 'lit:s017', (0x10e, 0, 0x10, 0x140), (0x10e, 0, 0x11, 0x140)),
    ('pad7i', 's017', 'title menu: Continue Game', 'lit:s011', (0x11f, 0, 0xe, 0x140), (0x11f, 0, 0xf, 0x140)),
    ('pad7i', 's021', 'title menu: Create Characters', 'lit:s017', (0x12e, 0, 0x10, 0x140), (0x12e, 0, 0x11, 0x140)),
    ('pad7i', 's025', 'title menu: Quit Game', 'lit:s021', (0x13f, 0, 0x51, 0x140), (0x13f, 0, 0x14, 0x140)),
    ('pad6c', 's011', 'character creation: card', 'cell', (0x5b, 0x6d, 0x7a, 0x30), (91, 109, 122, 48)),
    ('pad6c', 's033', 'character creation: foot card', 'cell', (0x114, 0x10c, 0x7a, 0x30), None),
    ('pad6b', 's025', 'spellbook: [-]', 'ring', (0x3b, 0xa, 12, 8), (0x38, 0x8, 0x12, 0xc)),
    ('pad6b', 's030', 'spellbook: [+]', 'cell', (0x3b, 0x15, 12, 9), (60, 21, 11, 10)),
    ('pad7a', 's017', 'automap: exit button', 'ring', (0x16e, 0x100, 0x18, 0x30), (0x16b, 0xfd, 0x1e, 0x36)),
    ('pad7a', 's033', 'automap: a button', 'ring', None, (0xef, 0xf2, 0x22, 0x30)),
    ('pad7a', 's037', 'automap: a button', 'ring', None, (0xa4, 0xf5, 0x44, 0x28)),
    ('pad7a', 's042', 'automap: the note point', 'cell', None, None),
    ('pad7a', 's162', 'automap: a note (delete mode)', 'ring', None, (0xc4, 0x78, 0x11, 0xe)),
    ('pad6s', 's047', 'letter grid: A', 'text', (300, 40, 16, 24), None),
    ('pad5', 's016', 'inventory: pack slot 1', 'cell', (0x129, 5, 0x20, 0x10), (0x129, 5, 0x20, 0x10)),
    ('pad6m', 's129', 'inventory: doll, weapon hand (medium)', 'cell', None, (115, 12, 79, 6)),
    ('pad6m', 's133', 'inventory: doll, empty spot (dim)', 'cell', None, None),
    ('pad6m', 's137', 'inventory: doll, empty spot (dim)', 'cell', None, None),
    ('pad6m', 's141', 'inventory: name bar', 'cell', (0, 0, 0x10, 0x50), (0, 0, 0x10, 0x4d)),
    ('pad6m', 's157', 'inventory: ailments icon (none shown)', 'cell', (0x2b, 0x39, 0x16, 0xa), None),
    ('pad6m', 's165', 'inventory: load icon', 'cell', (0x10, 0x44, 0x18, 0xa), (0x10, 0x44, 0x18, 0xa)),
    ('ovl1', 'c.yes', 'confirmation: yes', 'notred', (0xc8, 0xb0, 0x18, 0x30), (0xc6, 0xac, 0x1e, 0x38)),
    ('ovl1', 'c.no', 'confirmation: no', 'notred', (0xc8, 0x60, 0x18, 0x30), (0xc6, 0x5c, 0x1e, 0x38)),
    ('ovl3', 's038', 'inventory: doll, weapon hand (small)', 'cell', None, (133, 92, 79, 6)),
    ('pad2', 'chooser', 'chooser: member 1 frame', 'ring', None, (0x10e, 0, 0x7e, 0x38)),
    ('pad4', 'pick', 'member pick: member 1 frame', 'ring', None, (0x10e, 0, 0x7e, 0x38)),
    ('ovl2', 'm.pick', 'monster pick: the mark', 'cell', None, None),
    ('pad3', 'items', 'Items wheel: pointed picture', 'cell', None, None),
    ('pad4', 'spells', 'Spells wheel: a name', 'text', None, None),
]

def log_items(log):
    """{label: [items]} of the `wshot LABEL item ...` lines; an item: dict"""
    d = {}
    for l in log.splitlines():
        m = re.match(r'wshot (\S+) item (\d+): kind (\d+) glyph (\d+) colour (\d+) at (-?\d+) (-?\d+) size (\d+) (\d+)(.*)$', l)
        if not m: continue
        it = dict(kind=int(m.group(3)), glyph=int(m.group(4)), colour=int(m.group(5)), col=int(m.group(6)), row=int(m.group(7)),
                  w=int(m.group(8)), h=int(m.group(9)), rest=m.group(10))
        t = re.search(r" text '(.*)'", it['rest']); it['text'] = t.group(1) if t else ''
        it['screen'] = it['rest'].endswith('screen')
        d.setdefault(m.group(1), []).append(it)
    return d

def clip(it):
    """pf_overlay_clip for a frame (the rectangle cut to the picture, the band below the 3D view without `screen`)"""
    r0, c0, r1, c1 = it['row'], it['col'], it['row'] + it['h'], it['col'] + it['w']
    top = 0 if it['screen'] else (4 if it['kind'] == 6 else 0x104)
    bot = 400 if it['screen'] or it['kind'] != 6 else 0x104
    return max(r0, top), max(c0, 0), min(r1, bot), min(c1, 320)

def to_window(c, r, v):
    return v[0] + c * v[2] // 320, v[1] + r * v[3] // 400

def view_for(w, h, aspect):
    """map.c pfm_view_for_window"""
    uw, uh = 640, 480 if aspect else 400
    b = min(w // uw, h // uh)
    if b >= 1: vw, vh = uw * b, uh * b
    elif w * uh < h * uw: vw, vh = w, w * uh // uw
    else: vh, vw = h, h * uw // uh
    return (w - vw) // 2, (h - vh) // 2, vw, vh

def drawn_box(pic, win, method, other=None):
    """the entry's drawn extent (r0, c0, r1, c1) in the picture without the overlay, in the search window win"""
    w, h, rows = pic
    r0, c0, r1, c1 = max(win[0], 0), max(win[1], 0), min(win[2], h), min(win[3], w)
    px = lambda img, x, y: img[2][y][3 * x:3 * x + 3]
    if method.startswith('lit'):
        sel = [(y, x) for y in range(r0, r1) for x in range(c0, c1) if px(pic, x, y) != px(other, x, y)]
    elif method == 'notred':
        sel = [(y, x) for y in range(r0, r1) for x in range(c0, c1) for p in [px(pic, x, y)] if not (p[0] > p[1] + 40 and p[0] > p[2] + 40 and abs(p[1] - p[2]) < 0x20)]
    else:
        edge = {px(pic, x, y) for x in range(c0, c1) for y in (r0, r1 - 1)} | {px(pic, x, y) for y in range(r0, r1) for x in (c0, c1 - 1)}
        sel = [(y, x) for y in range(r0 + 1, r1 - 1) for x in range(c0 + 1, c1 - 1) if px(pic, x, y) not in edge]
    if not sel: return None
    return min(y for y, x in sel), min(x for y, x in sel), max(y for y, x in sel) + 1, max(x for y, x in sel) + 1

def window_frame(img, exp, colour):
    """the bounding box (x0, y0, x1, y1) of the frame colour's pixels within a pixel of the expected window rectangle (a
    neighbour's frame may lie two pixels away: the chooser's)"""
    w, h, rows = img; x0, y0, x1, y1 = exp; xs = []; ys = []
    for y in range(max(y0 - 1, 0), min(y1 + 1, h)):
        r = rows[y]
        for x in range(max(x0 - 1, 0), min(x1 + 1, w)):
            if tuple(r[3 * x:3 * x + 3]) == colour: xs.append(x); ys.append(y)
    return (min(xs), min(ys), max(xs) + 1, max(ys) + 1) if xs else None

def text_letters(img, it, v):
    """a framed text's letters in the window picture: the bounding box of the item colour's pixels (and the shadow) inside
    the item's window rectangle, minus the frame (the highlight colour on the rectangle's outside)"""
    x0, y0 = to_window(it['col'], it['row'], v); x1, y1 = to_window(it['col'] + it['w'], it['row'] + it['h'], v)
    w, h, rows = img; cols = {HIGHLIGHT: 1, (255, 255, 255): 1, (0, 0, 0): 1, DIM: 1}
    sel = [(x, y) for y in range(y0, y1) for x in range(x0, x1) if tuple(rows[y][3 * x:3 * x + 3]) in ((255, 255, 255), HIGHLIGHT, (0, 0, 0))]
    return sel

def measure(prefixes, sizes):
    out = []; P = lambda *a: os.path.join(OUT, *a)
    head = '%-34s %-22s %-22s %-24s %-15s %-24s %-15s %s' % ('screen: target', 'click rect r,c,h,w', 'drawn extent r,c,h,w',
           'frame %s c,r,w,h' % prefixes[0], 'margins L,T,R,B', 'frame %s c,r,w,h' % prefixes[1], 'margins L,T,R,B', 'flags')
    out.append(head); out.append('-' * len(head))
    win_lines = []
    for scen, label, what, method, click, win in MEASURED:
        res = []
        for pfx in prefixes:
            lg = P('logs-' + pfx, scen + '.log')
            items = log_items(open(lg).read()).get(label, []) if os.path.exists(lg) else []
            frames = [it for it in items if it['kind'] in (1, 6) and it['colour'] == 0] or [it for it in items if it['kind'] in (1, 6)] \
                     or [it for it in items if it['kind'] == 5 and it['glyph'] == 1]
            res.append(frames[0] if frames else None)
        picf = next((P(d, '%s-%s-%s-pic.png' % (pf, scen, label)) for pf in prefixes for d in ('explore', 'shots') if os.path.exists(P(d, '%s-%s-%s-pic.png' % (pf, scen, label)))), None)
        ext = None; flags = []
        fr = next((f for f in res if f), None)
        if picf and fr:
            pic = png_read(picf)
            r0, c0, r1, c1 = clip(fr)
            if method == 'cell' or method == 'text':
                ext = (win[0], win[1], win[0] + win[2], win[1] + win[3]) if win else None   # read off the picture by hand
            else:
                other = None
                if method.startswith('lit:'):
                    of = picf.replace('-%s-pic' % label, '-%s-pic' % method[4:])
                    other = png_read(of) if os.path.exists(of) else None
                if win and (method in ('ring', 'notred') or other):
                    ext = drawn_box(pic, (win[0], win[1], win[0] + win[2], win[1] + win[3]), method if method != 'lit' or other else 'ring', other)
        def fmt_frame(f):
            return '-' if not f else '%d,%d,%d,%d' % (f['col'], f['row'], f['w'], f['h']) + (' txt' if f['kind'] == 5 else '')
        def margins(f):
            if not f or not ext or f['kind'] == 5: return '-', None
            r0, c0, r1, c1 = f['row'], f['col'], f['row'] + f['h'], f['col'] + f['w']
            m = (ext[1] - c0, ext[0] - r0, c1 - ext[3], r1 - ext[2])
            return '%d,%d,%d,%d' % m, m
        mb, mbv = margins(res[0]); ma, mav = margins(res[1])
        for tag, f, mv in (('before', res[0], mbv), ('after', res[1], mav)):
            if not f: continue
            fl = []
            r0, c0, r1, c1 = clip(f)
            if (r0, c0, r1, c1) != (f['row'], f['col'], f['row'] + f['h'], f['col'] + f['w']): fl.append('cut by the clip')
            if mv:
                if min(mv) < 0: fl.append('cuts into the entry')
                if mv[0] != mv[2] or mv[1] != mv[3]: fl.append('uneven')
                if max(mv[0], mv[2]) > 2 * PAD_C or max(mv[1], mv[3]) > 2 * PAD_R: fl.append('loose')
                if (mv[0], mv[1]) != (PAD_C, PAD_R) or (mv[2], mv[3]) != (PAD_C, PAD_R): fl.append('margin not %d col / %d rows' % (PAD_C, PAD_R))
            flags.append('%s: %s' % (tag, ', '.join(fl) or 'ok'))
        ce = '-' if not click else '%d,%d,%d,%d' % click
        ee = '-' if not ext else '%d,%d,%d,%d' % (ext[0], ext[1], ext[2] - ext[0], ext[3] - ext[1])
        out.append('%-34s %-22s %-22s %-24s %-15s %-24s %-15s %s' % ('%s %s: %s' % (scen, label, what), ce, ee, fmt_frame(res[0]), mb, fmt_frame(res[1]), ma, '; '.join(flags)))
        # the window: the drawn frame against pf_overlay_to_window's rectangle, at every size shot (the full-size shots)
        for pfx, f in zip(prefixes, res):
            if not f or f['kind'] == 5: continue
            for sz in sizes:
                m = re.match(r'(\d+)x(\d+)(a?)$', sz); W, H, A = int(m.group(1)), int(m.group(2)), m.group(3) == 'a'
                img_f = next((P(d, '%s-%s-%s-%s.png' % (pfx, scen, label, sz)) for d in ('shots', 'explore') if os.path.exists(P(d, '%s-%s-%s-%s.png' % (pfx, scen, label, sz)))), None)
                if not img_f: continue
                v = view_for(W, H, A); r0, c0, r1, c1 = clip(f)
                x0, y0 = to_window(c0, r0, v); x1, y1 = to_window(c1, r1, v)
                got = window_frame(png_read(img_f), (x0, y0, x1, y1), HIGHLIGHT if f['colour'] == 0 else DIM)
                t = max(v[2] // 320, 2)
                d = None if not got else (got[0] - x0, got[1] - y0, got[2] - x1, got[3] - y1)
                win_lines.append('%-8s %-34s %-10s expected %4d,%4d - %4d,%4d (band %d px)  drawn %s  %s' % (pfx, '%s %s: %s' % (scen, label, what), sz, x0, y0, x1, y1, t,
                                 '%d,%d - %d,%d' % got if got else 'none', 'ok' if d == (0, 0, 0, 0) else 'OFF by %s' % (d,)))
    out.append(''); out.append('The drawn frames in the window pictures (the highlight colour\'s pixels against pf_overlay_to_window\'s rectangle):')
    out += win_lines
    return out

PAD_C, PAD_R = 1, 2                     # include/padui.h PADOVL_MARGIN_COLS / _ROWS

if __name__ == '__main__':
    a = sys.argv[1:]
    opt = {k[2:]: v for k, _, v in (x.partition('=') for x in a if x.startswith('--'))}
    rest = [x for x in a[1:] if not x.startswith('--')]
    if a[:1] == ['shoot']: shoot(opt.get('prefix', 'shot'), opt.get('sizes', SIZES), rest or list(SCENARIOS), 'every' in opt, opt.get('into', 'shots'))
    elif a[:1] == ['measure']:
        pf = opt.get('prefixes', 'before,after').split(','); lines = measure(pf, opt.get('sizes', SIZES).split())
        f = os.path.join(OUT, opt.get('out', 'measure.txt')); open(f, 'w').write('\n'.join(lines) + '\n'); print('\n'.join(lines))
    elif a[:1] == ['png']:
        for f in rest: w, h, rows = bmp_read(f); png_write(f[:-4] + '.png', w, h, rows)
    else: print(__doc__); sys.exit(2)
