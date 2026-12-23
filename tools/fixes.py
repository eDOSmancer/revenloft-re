#!/usr/bin/env python3
"""The switches of the fixes of original defects (phase 6, docs/REFACTOR.md 6.7 "Status: 6.A", docs/fixes.md).

usage: tools/fixes.py check          (`make fix-check`) the switches, the register, the sources and the tests agree
       tools/fixes.py list           the switches of include/fixes.h, one per line

One switch per defect of the register docs/refactor/original-bugs.md: the macro FIX_<id> (FIX_B144 for entry B144),
defined to 0 in include/fixes.h.  A source file that has a fix includes "fixes.h" and keeps the original text in the
#else branch, so that the default build's preprocessed text is the original's:

    #if FIX_B144
    ... the fix ...
    #else
    ... the original text, unchanged ...
    #endif

The build option FIX= (`make FIX=B144,B200`, `FIX=all`: every switch of include/fixes.h) turns the named switches on in
the copy of include/fixes.h that the build hands its compiler (header_text: `#define FIX_B144 1`; no command-line
option - the DOS command line has 127 characters), for every C file of the game and of the tests, in every build that
takes it: the DOS build (`make FIX=...`, `make OW2=1 FIX=...`: build/modular-fix, build/ow2-fix; no gate b / b4 - the
fixed functions differ from the reference by definition), its tests (`make test FIX=...`: build/test-fix), the host
build and its tests (`make HOST=1 FIX=...`, `make test HOST=1 FIX=...`: build/port/host/<arch>-fix) and the SDL program
(`make SDL=1 FIX=...`, `make sdl-test FIX=...`: build/sdl-direct-fix).  An id may be written B144 or B0144.  Every
build of a FIX= set writes the set into its directory (FIX.TXT); a test run on it refuses another set.

Tests of the FIX configurations (tools/refactor/testrun.py, tools/port/hosttest.py):
  tests/fixes.txt      the tests of the fixed behaviour, in the format of tests/manifest.txt plus `fix=ID[,ID]`: run (in
                       addition to the manifest's) when the FIX set holds every named switch; expected files written by
                       hand under tests/expected-fix/<prog>/ (they cannot come from the reference, which has the defect)
  tests/fix-expect.txt the tests of the manifest that pin the original behaviour of a switched defect:
                       NAME PROGS VERDICT IDS REASON - in a FIX configuration whose set holds one of IDS the test must
                       give VERDICT (DIFF or FAIL; dos:DIFF,host:FAIL when the DOS and the native runs differ) (DIFF: its expected file holds the original behaviour); a pass there fails (the line
                       is stale).  Without such a switch the line has no effect.

The check (`make fix-check`, a gate of make gates and gates-quick):
  - include/fixes.h: every switch is `#ifndef FIX_<id>` / `#define FIX_<id> 0` / `#endif`, its id an entry of the
    register; the register's column `fix` names exactly the switches of include/fixes.h;
  - every FIX_ name in src/, include/ and tests/ is a switch of include/fixes.h, and every file that tests one includes
    "fixes.h" (the macro would otherwise be 0 silently); every switch is tested in src/ (no dead switch);
  - every switch has a test in tests/fixes.txt and a section in docs/fixes.md; every id of tests/fixes.txt and
    tests/fix-expect.txt is a switch;
  - the default build turns none on: include/fixes.h defines every switch 0, no FIX_ is defined on a command line
    (no -dFIX_ / -DFIX_ in the build's inputs: link/, build.cfg, Makefile, tools/), the Makefile's FIX is empty by
    default."""
import os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEADER = os.path.join(ROOT, 'include', 'fixes.h')
REGISTER = os.path.join(ROOT, 'docs', 'refactor', 'original-bugs.md')
TESTS = os.path.join(ROOT, 'tests', 'fixes.txt')
EXPECT = os.path.join(ROOT, 'tests', 'fix-expect.txt')
NOTES = os.path.join(ROOT, 'docs', 'fixes.md')
ID = re.compile(r'B\d{3,4}$')
# lane 6.G: the switches that need others on (include/fixes.h stops the compile without them; parse refuses the set)
NEEDS = {'B1130': ('B1122', 'B1124')}
# lane 6.G: what a switch adds only to the native builds (the host and SDL builds: FIX_B1130's code is compiled where the
# ray caster is the C reference, `#if FIX_B1130 && !defined(__WATCOMC__)`): no DOS map names these, so the host runner
# (tools/port/hosttest.py) gives a test that links a file referencing one without its definition a stub - a function
# that ends the run when called, a zeroed data object of the size given here (a zero is "off": no camera, no presenter)
NATIVE_ONLY = {'B1130': {'code': ('view_pose_lerp', 'view_present_begin', 'view_present_end', 'world_pose_before',
                                  'world_present_step', 'world_present_frame', 'world_present_pose', 'world_pose_is_motion'),
                         'data': {'g_view_camera': 4, 'g_clock_held': 4, 'g_view_pose_cuts': 4, 'pf_video_present_next': 4, 'g_view_presenter': 4}},
               # lane 6.H: the game pad (FIX_B1131); pf_pad_read zeroed is "no pad"
               'B1131': {'code': ('pad_move_map', 'pad_move_input', 'party_attack_all', 'party_attack_hand_kind', 'party_attack_reaches',
                                  'party_target_ahead', 'party_attack_has_ammo',
                                  # lane 6.J: interact and pick up, the cursor hidden for the pad, the overlay
                                  'pad_step_due', 'pad_cursor_next', 'pad_cursor_update', 'cursor_set_suppressed', 'pad_focus_pick',
                                  'pad_focus_mark', 'pad_focus_draw', 'pad_ui_map', 'pad_ui_input', 'pad_ui_act', 'pad_room',
                                  'pad_overlay_describe', 'pad_cand_get',
                                  # lane 6.K: the wheels, the favourites, the pause option
                                  'pad_scroll_spell', 'pad_spell_target', 'pad_item_use', 'pad_wheel_kind', 'pad_fav_is', 'pad_fav_set',
                                  'pad_fav_clear', 'pad_fav_encode', 'pad_fav_parse', 'pad_fav_save', 'pad_fav_load', 'pad_wheel_build',
                                  'pad_item_count', 'pad_use_hand', 'pad_wheel_equip', 'pad_wheel_use', 'padfav_fmt_write', 'padfav_fmt_read',
                                  'pad_wheel_point', 'pad_wheel_pages', 'pad_wheel_step', 'pad_use_map', 'pad_wheel_dpad', 'pad_wheel_centre',
                                  'pad_wheel_seg_pos', 'pad_wheel_input', 'pad_wheel_open', 'pad_world_held', 'pad_pause_setting',
                                  'pad_ui_reset', 'pad_wheel_get', 'pad_overlay_label', 'pad_sprite_pixels', 'pad_icon_get',
                                  # lane 6.L: the Spells wheel, Cast, targets, the spell favourites
                                  'pad_button_map', 'pad_target_get', 'pad_overlay_text', 'pad_item_target',
                                  'pad_item_spell', 'pad_fav_spell_is', 'pad_fav_spell_set', 'pad_fav_spell_encode', 'pad_fav_spell_parse',
                                  'pad_spell_left', 'pad_caster_ready', 'pad_spell_ready', 'pad_spell_build', 'pad_spell_name',
                                  'pad_spell_member_ok', 'pad_spell_cast',
                                  # lane 6.N: the inventory screen
                                  'pad_ui_get', 'pad_ui_after_screen', 'pad_overlay_screen', 'pad_inv_nav', 'pad_inv_layout',
                                  'pad_inv_input', 'pad_inv_begin', 'pad_inv_act', 'pad_inv_label', 'pad_inv_describe', 'pad_inv_get',
                                  'pad_inv_set',
                                  # lane 6.O: the pad on the game's own screens (the engine's waits), the inventory's status icons
                                  'mouse_pad_place', 'mouse_pad_queue', 'pad_cursor_seen', 'pad_inv_after_wait', 'epad_push', 'epad_pop',
                                  'epad_key', 'epad_current', 'epad_service', 'epad_mouse_buttons', 'epad_nav', 'epad_grid_cells',
                                  'epad_grid_label', 'epad_grid_scan', 'epad_grid_place', 'mouse_pad_buttons', 'epad_msgbox_push',
                                  'mouse_pad_idle',    # lane 6.P
                                  # lane 6.Q: the focus marker's setting
                                  'pad_marker_setting',
                                  # lane 6.R: the aim of switches and doors
                                  'pad_aim_setting', 'pad_aim_cut',
                                  # lane 6.S: what a highlight frames (a sprite's visible part)
                                  'pad_sprite_extent', 'pad_res_extent',
                                  # lane 6.T: the empty hand's backdrop as a key
                                  'pad_sprite_backdrop',
                                  # the Spells list (2026-12-23)
                                  'pad_list_step', 'pad_text_backdrop'),
                         'data': {'g_pad_move_state': 12, 'pf_pad_read': 4, 'g_pad_cursor_hidden': 4, 'g_cursor_suppressed': 4,
                                  'g_pad_focus': 4, 'g_pad_last_member': 4, 'pf_overlay_set': 4,
                                  'pf_overlay_image': 4, 'g_pad_aim_ahead': 4, 'g_pad_fav': 64, 'g_pad_fav_file': 4,
                                  'g_pad_last_user': 4, 'g_pad_pause': 4, 'g_pad_present': 4, 'pad_fav_io': 4,
                                  'g_pad_pick_monster': 4, 'g_pad_pick_member': 4, 'g_pad_fav_spell': 20, 'g_pad_last_caster': 4,
                                  'g_pad_last_spell': 4, 'g_pad_screen_step': 8,
                                  'g_epad_service_hook': 8, 'g_epad_buttons_hook': 8, 'g_epad_waited': 4, 'g_epad_overlay_reset': 4, 'g_epad_off': 4,
                                  'g_epad_push_hook': 8, 'g_epad_pop_hook': 8, 'g_epad_msgbox_hook': 8,
                                  'g_pad_marker': 4, 'g_pad_marks_drawn': 4, 'g_pad_aim': 4}}}

def canon(x):
    """B144 / B0144 / b144 -> B144 (the register's spelling: at least three digits)"""
    m = re.fullmatch(r'[Bb](\d+)', x.strip())
    if not m: raise SystemExit('FIX=: %r is not a register id (B144, B0144)' % x)
    return 'B%03d' % int(m.group(1))

def known():
    """the switches of include/fixes.h, in their order"""
    if not os.path.exists(HEADER): return []
    return re.findall(r'^#define\s+FIX_(B\d+)\s+0\s*$', open(HEADER, encoding='latin-1').read(), re.M)

def parse(spec):
    """the FIX= value: '' (none), 'all' or a comma list of ids -> the sorted list of switches; an id that is no switch
    of include/fixes.h is an error"""
    spec = (spec or '').strip()
    if not spec: return []
    have = known()
    if spec == 'all': return sorted(have, key=lambda x: int(x[1:]))
    out = sorted({canon(x) for x in spec.split(',') if x.strip()}, key=lambda x: int(x[1:]))
    bad = [x for x in out if x not in have]
    if bad: raise SystemExit('FIX=: no switch %s in include/fixes.h (switches: %s)' % (', '.join(bad), ', '.join(have) or 'none'))
    for x in out:                               # lane 6.G: a switch that builds on others (include/fixes.h refuses it too)
        miss = [y for y in NEEDS.get(x, ()) if y not in out]
        if miss: raise SystemExit('FIX=: %s needs %s on as well (FIX=%s)' % (x, ', '.join(miss), ','.join(sorted(set(out) | set(miss), key=lambda y: int(y[1:])))))
    return out

def header_text(text, ids):
    """the text of include/fixes.h with the switches ids on (the copy a FIX build gives its compiler)"""
    for x in ids:
        text, n = re.subn(r'^(#define\s+FIX_%s\s+)0(\s*)$' % x, r'\g<1>1\2', text, flags=re.M)
        if n != 1: raise SystemExit('include/fixes.h: no `#define FIX_%s 0` line' % x)
    return text

def write_header(inc, ids):
    """rewrite the copy of include/fixes.h in the include directory inc with the switches ids on (no-op without ids)"""
    if not ids: return
    p = os.path.join(inc, 'fixes.h')
    open(p, 'w', encoding='latin-1', newline='').write(header_text(open(HEADER, encoding='latin-1', newline='').read(), ids))

def suffix(ids): return '-fix' if ids else ''

def tag(ids): return ','.join(ids)

def stamp(d, ids):
    """write the set of a FIX build into its directory d (FIX.TXT)"""
    if ids:
        os.makedirs(d, exist_ok=True); open(os.path.join(d, 'FIX.TXT'), 'w').write(tag(ids) + '\n')

def require(d, ids, what):
    """a run on the FIX build in d: its set must be ids"""
    p = os.path.join(d, 'FIX.TXT'); have = open(p).read().strip() if os.path.exists(p) else ''
    if have != tag(ids): raise SystemExit('%s was built with FIX=%s, not FIX=%s: build it with FIX=%s first' % (os.path.relpath(d, ROOT), have or '(none)', tag(ids), tag(ids)))

def fix_tests():
    """[(line number, line)] of tests/fixes.txt"""
    if not os.path.exists(TESTS): return []
    return [(k, l.split('#')[0].strip()) for k, l in enumerate(open(TESTS), 1) if l.split('#')[0].strip()]

def test_ids(line):
    m = re.search(r'(?:^|\s)fix=(\S+)', line)
    return [canon(x) for x in m.group(1).split(',')] if m else []

def selected(line, ids):
    """a line of tests/fixes.txt runs in the FIX configuration ids when ids holds every switch it names"""
    need = test_ids(line); return bool(need) and set(need) <= set(ids)

def expectations(ids, where='dos'):
    """{(name, prog): (verdict, reason)} of tests/fix-expect.txt for the set ids (the lines naming a switch of ids); the
    VERDICT field is DIFF or FAIL, or a comma list naming the configuration (dos:DIFF,host:FAIL - where: dos for the
    DOSBox-X runs, host for the native ones; a plain verdict holds for both)"""
    out = {}
    if not os.path.exists(EXPECT): return out
    last = None
    for l in open(EXPECT):
        if l.startswith('#') or not l.strip(): continue
        if l[0].isspace():
            if last: out[last] = (out[last][0], out[last][1] + ' ' + l.strip())
            continue
        w = l.split(None, 4); last = None
        vs = dict((v.split(':')[0], v.split(':')[1]) if ':' in v else ('', v) for v in w[2].split(',')) if len(w) > 2 else {}
        if len(w) < 5 or not vs or any(k not in ('', 'dos', 'host') or v not in ('DIFF', 'FAIL') for k, v in vs.items()):
            raise SystemExit('tests/fix-expect.txt: NAME PROGS [dos:|host:]DIFF|FAIL[,...] IDS REASON expected: %s' % l.strip())
        v = vs.get(where, vs.get(''))
        if v and set(canon(x) for x in w[3].split(',')) & set(ids):
            for p in w[1].split(','): out[w[0], 'CODE.' + p] = (v, w[4].strip()); last = (w[0], 'CODE.' + p)
    return out

def judge(status, key, exp):
    """the verdict of a test in a FIX configuration with the expectations exp: (status, note)"""
    if key not in exp: return status, None
    v, why = exp[key]
    if status == 'ok': return 'FAIL', 'listed in tests/fix-expect.txt (%s expected) but passes: the line is stale' % v
    if status == v: return 'FIX-' + v, 'tests/fix-expect.txt: ' + why
    return status, 'tests/fix-expect.txt lists %s, the verdict is %s' % (v, status)

# ------------------------------------------------------------------ the check
def register_rows():
    """{id: (sure, fix column)} of the register's table; the column `fix` is the last one"""
    rows = {}; head = None
    for l in open(REGISTER, encoding='utf-8'):
        if l.startswith('| id |'): head = [c.strip() for c in l.strip().strip('|').split('|')]; continue
        m = re.match(r'\| (B\d+) \|', l)
        if m and head:
            c = [x.strip() for x in l.rstrip('\n').rstrip().rstrip('|').split(' | ')]
            rows[m.group(1)] = (c[head.index('sure')] if len(c) == len(head) else '?', c[-1] if len(c) == len(head) else None)
    return head, rows

def check():
    errs = []
    head, rows = register_rows()
    if not head or head[-1] != 'fix': errs.append('docs/refactor/original-bugs.md: the table\'s last column is not `fix`')
    bad = [i for i, (s, f) in rows.items() if f is None]
    if bad: errs.append('docs/refactor/original-bugs.md: rows without the column count of the header: %s' % ' '.join(bad[:10]))
    txt = open(HEADER, encoding='latin-1').read() if os.path.exists(HEADER) else ''
    if not txt: errs.append('include/fixes.h missing')
    have = known()
    for x in have:
        if not re.search(r'^#ifndef\s+FIX_%s\s*\n#define\s+FIX_%s\s+0\s*\n#endif' % (x, x), txt, re.M): errs.append('include/fixes.h: FIX_%s is not #ifndef / #define 0 / #endif' % x)
        if x not in rows: errs.append('include/fixes.h: FIX_%s names no entry of the register' % x)
    named = set(re.findall(r'\bFIX_(\w+)', txt))
    if named - set(have): errs.append('include/fixes.h: FIX_ names that are not switches: %s' % ' '.join(sorted(named - set(have))))
    if len(set(have)) != len(have): errs.append('include/fixes.h: a switch defined twice')
    for i, (s, f) in rows.items():
        want = 'FIX_' + i if i in have else ''
        if f is not None and f not in ('', '-') and f != want: errs.append('register %s: column fix says %r, include/fixes.h %s' % (i, f, want or 'has no switch'))
        if f in ('', '-') and want: errs.append('register %s: column fix is empty, include/fixes.h has %s' % (i, want))
    used = {}
    for top in ('src', 'include', 'tests'):
        for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
            for f in fn:
                if not f.endswith(('.c', '.h', '.asm', '.txt', '.inc')): continue
                p = os.path.join(dp, f); r = os.path.relpath(p, ROOT).replace(os.sep, '/')
                if r in ('include/fixes.h', 'tests/fixes.txt', 'tests/fix-expect.txt') or r.startswith(('tests/expected', 'include/README')): continue
                t = open(p, encoding='latin-1').read(); names_ = set(re.findall(r'\bFIX_(B\d+)\b', t))
                if not names_: continue
                for n in names_ - set(have): errs.append('%s: FIX_%s is no switch of include/fixes.h' % (r, n))
                if f.endswith(('.c', '.h')) and not re.search(r'^\s*#\s*include\s+"fixes\.h"', t, re.M): errs.append('%s: tests FIX_ switches without #include "fixes.h"' % r)
                elif f.endswith(('.c', '.h')):         # lane 6.P: a test of a switch before the include reads it as 0 (use.c's lens)
                    inc_at = re.search(r'^\s*#\s*include\s+"fixes\.h"', t, re.M).start()
                    first = re.search(r'^\s*#\s*(?:if|elif|ifdef|ifndef)\b[^\n]*\bFIX_B\d+', t, re.M)
                    if first and first.start() < inc_at: errs.append('%s:%d: tests a FIX_ switch before #include "fixes.h"' % (r, t.count('\n', 0, first.start()) + 1))
                if r.startswith('src/'):
                    for n in names_: used.setdefault(n, []).append(r)
    for x in have:
        if x not in used: errs.append('FIX_%s is tested in no file of src/ (a dead switch)' % x)
    tested = set()
    for k, l in fix_tests():
        ids = test_ids(l)
        if not ids: errs.append('tests/fixes.txt:%d: no fix= option' % k)
        for x in ids:
            if x not in have: errs.append('tests/fixes.txt:%d: %s is no switch' % (k, x))
        tested |= set(ids)
    for x in have:
        if x not in tested: errs.append('FIX_%s has no test in tests/fixes.txt' % x)
    if os.path.exists(EXPECT):
        for l in open(EXPECT):
            if l.startswith('#') or not l.strip() or l[0].isspace(): continue
            w = l.split(None, 4)
            for x in (w[3].split(',') if len(w) > 3 else []):
                if canon(x) not in have: errs.append('tests/fix-expect.txt: %s names %s, no switch' % (w[0], x))
    notes = open(NOTES, encoding='utf-8').read() if os.path.exists(NOTES) else ''
    for x in have:
        if not re.search(r'^## .*\bFIX_%s\b' % x, notes, re.M): errs.append('docs/fixes.md: no section for FIX_%s' % x)
    for top in ('link', 'tools', 'build.cfg', 'Makefile'):
        p = os.path.join(ROOT, top)
        files = [os.path.join(dp, f) for dp, dn, fn in os.walk(p) for f in fn if '__pycache__' not in dp] if os.path.isdir(p) else [p]
        for f in files:
            if os.path.abspath(f) == os.path.abspath(__file__): continue
            try: t = open(f, encoding='latin-1').read()
            except OSError: continue
            if re.search(r'-[dD]\s*FIX_', t): errs.append('%s: defines a FIX_ switch on a command line (a FIX build turns switches on in its copy of include/fixes.h)' % os.path.relpath(f, ROOT))
    mk = open(os.path.join(ROOT, 'Makefile')).read()
    if not re.search(r'^FIX \?=\s*$', mk, re.M): errs.append('Makefile: FIX is not empty by default (FIX ?=)')
    for e in errs: print('  ' + e)
    print('fix check: %s (%d switches: %s; register %d entries; %d fix tests)' % ('FAIL' if errs else 'OK', len(have), ' '.join(have) or 'none', len(rows), len(fix_tests())))
    return 1 if errs else 0

if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['check']: sys.exit(check())
    if a[:1] == ['list']: print('\n'.join(known())); sys.exit(0)
    raise SystemExit(__doc__)
