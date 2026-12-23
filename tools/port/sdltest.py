#!/usr/bin/env python3
"""The tests of the SDL3 program (docs/REFACTOR.md 6.6 "Status: 5.F"; `make sdl-test`).

usage: tools/port/sdltest.py [--unit] [--e2e] [--rt] [--backend=machine|direct] [--cc=gcc|clang] [--sanitize] [--fix=SPEC] [-v]   (default: unit and e2e; --rt: lane 5.G, rt() below;
       --backend=direct: lane 5.K, build/sdl-direct/ravenloft; the unit tests t_sdl.c on events.c and the contract run for both)

unit  tests/sdl/t_sdl.c with the machine, the mappings, the sound interface (pf_audio.h, pfaudio.c) on the audio engine and the host backend's VGA
      and DOS file models (no SDL library): key table, mouse coordinates, timer rate, the VGA's picture with exact
      pixels, DOS names on a mounted drive, the adapter's call log.
e2e   (needs the game data, GAMEDIR / GAMEISO, and build/sdl/ravenloft: make SDL=1) the merged program started headless
      (SDL_VIDEODRIVER=dummy, SDL_AUDIODRIVER=dummy) in lock step on a copy of the game directory, its input a script of
      SDL events (src/platform/sdl/script.c), compared with what the fake backend gives natively for the same input:
        the fake runs (tools/port/hostprog.py, the host build of the integration runs) give the events with the virtual
        clock at each delivery (FAKE.LOG) and the results; the script for the SDL program is made from them;
        sdl1: R.EXE's sequence in one process - CODE.2 (no CHARS: the title menu, its screen, "create characters",
        exit 10), CODE.1 (the input of the integration test chars1: two characters, CHARS, exit 10), CODE.2 again (its
        title screen, "quit", exit 0); compared: the exit codes, CHARS (bytes and CRC: chars1's expected file), the
        shown page's CRCs at the title (the fake's `screen` lines of the same script);
        (lane 5.G) walk1, inv1, save1, menu1: the same sequence, then in the game the movement pad (forward, turns,
        strafes, back), the inventory and the character sheet, the quick save and quick load (the save files compared
        byte for byte), the game menu's spell screen and load screen and a game loaded; the shown pages at each step,
        also inside the game's own loops (`auto`: after 1000 idle polls, as the fake), the exit codes.
        (lane 5.R) load1: the title menu's "load game" with the shipped default save (SAVE01), the game, a step; menu1
        loads the same save from the game menu; both also against the DOS integration runs of the same scripts under
        DOSBox-X (ldtitle, ldmenu: the reference build's expected files - the original's screens and work files).
        (lane 5.V) every program run of every scenario against its DOS integration run (dos_steps: exit code, shown
        pages, files of the SDL program; the fake run's event log with its clocks): sdtitle, sdchars (chars1 for the
        scenario chars), sdgame, sdwalk, sdinv, sdsave (save1 and work1), ldmenu, ldtitle, xqsave / xqload, slsave /
        slload (slsave1 -> slload1: a save to slot 2, its load in the next start).
Output: build/sdl/test/; a line per check, the summary line `sdl tests: ...`."""
import os, re, sys, shutil, subprocess, zlib, time, struct
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
os.environ['RAVENLOFT_PAD'] = '0'   # every run of the tests: no pad of the machine (src/platform/sdl/sdl.c pad_acceptable)
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.environ.setdefault('CONFIG', 'modular')
OUT = os.path.join(ROOT, 'build', 'sdl', 'test')
# lane 5.G: RAVENLOFT_EXE runs the tests on another build of the program (the sanitizer builds: sdlprog.py --sanitize)
# lane 5.K: --backend=direct tests the direct backend's program (build/sdl-direct/ravenloft, make SDL=1 BACKEND=direct)
DIRECT = '--backend=direct' in sys.argv[1:]
# lane 5.M: --cc=clang tests the clang build (sdlprog.py --cc=clang: build/sdl[-direct]-clang) and compiles the unit tests and
# the contract with clang; --sanitize tests the sanitizer build (sdlprog.py --sanitize: build/sdl-san[-direct][-clang]) and
# compiles them with AddressSanitizer / UBSan (recoverable; the game's objects without global redzones, as sdlprog.py)
CC = next((x.split('=', 1)[1] for x in sys.argv[1:] if x.startswith('--cc=')), 'gcc')
CXX = 'clang++' if CC == 'clang' else 'g++'
SAN = '--sanitize' in sys.argv[1:]
# lane 5.U: --bits=64 tests the 64-bit build (sdlprog.py --bits=64: build/sdl-direct-64[-clang]); its unit tests are the
# 32-bit ones (the shared layer's code is the same C)
B64 = '--bits=64' in sys.argv[1:]
SANF = ['-fsanitize=address,undefined', '-fsanitize-recover=all', '-fno-omit-frame-pointer'] if SAN else []
SANG = SANF + ((['-mllvm', '-asan-globals=0'] if CC == 'clang' else ['--param', 'asan-globals=0']) if SAN else [])
if SAN:      # every finding reported, the run goes on (as -fsanitize-recover=all is meant); no leak report at the exit
    os.environ.setdefault('ASAN_OPTIONS', 'halt_on_error=0:detect_leaks=0')
    os.environ.setdefault('UBSAN_OPTIONS', 'halt_on_error=0')
# phase 6: --fix=SPEC tests the FIX build (sdlprog.py --fix: build/sdl[-direct]...-fix); the fake runs of e2e are built with the
# same switches (hosttest.FIX), so the comparison is the same; the DOS steps (dos_steps) compare with the reference's
# expected files, but a step whose DOS test tests/fix-expect.txt lists for the set with the DOS run of the same FIX build
# (lane 6.C: FIX_B1122 changes the load screen's stones of ldmenu)
FIXSPEC = next((x.split('=', 1)[1] for x in sys.argv[1:] if x.startswith('--fix=')), '')
# lane 6.B: --standalone tests the build without the DOS toolchain (sdlprog.py --standalone: build/sdl-direct[-64]-standalone)
BUILD = ('sdl-san' if SAN else 'sdl') + ('-direct' if DIRECT else '') + ('-64' if B64 else '') + ('-standalone' if '--standalone' in sys.argv[1:] else '') + ('-clang' if CC == 'clang' else '') + ('-fix' if FIXSPEC else '')
# lane 6.F: --harden tests the hardened build (sdlprog.py --harden: build/...-hardened) and compiles its unit tests with the same
# flags (tools/port/hosttest.py HARDEN_C / HARDEN_CXX: every compile of sh() and of the Host objects)
HARDEN = '--harden' in sys.argv[1:]
BUILD += '-hardened' if HARDEN else ''
EXE = os.path.abspath(os.environ.get('RAVENLOFT_EXE') or os.path.join(ROOT, 'build', BUILD, 'ravenloft'))
if os.environ.get('RAVENLOFT_EXE') or BUILD != 'sdl': OUT = os.path.join(os.path.dirname(EXE), 'test')
P = lambda *a: os.path.join(ROOT, *a)

def sh(cmd, **kw):
    if HARDEN and cmd and cmd[0] in (CC, CXX):
        import hosttest as H; cmd = H.harden(cmd)
    return subprocess.run(cmd, capture_output=True, text=True, errors='replace', **kw)

def unit(verbose):
    # lane 5.X: at --bits=64 (the direct backend only) everything -m64; the sound interface and the test with the 64-bit
    # program's flags for the per-program units (the slot types: pfaudio.c sees struct mouse_record and the game's data)
    W = '-m64' if B64 else '-m32'
    d = os.path.join(OUT, 'unit'); os.makedirs(d, exist_ok=True)
    inc = ['-I', P('src/platform/sdl'), '-I', P('src/platform/audio'), '-I', P('tools/port/include')] + sh(['pkg-config', '--cflags', 'sdl3']).stdout.split()
    inc += ['-idirafter', P('include')]        # lane 6.H: include/fixes.h for events.c / machine.c (the unit tests: the default switches)
    objs = []
    for f in ['src/platform/native/events.c' if DIRECT else 'src/platform/sdl/machine.c', 'src/platform/sdl/map.c', 'src/platform/sdl/pfaudio_core.c', 'src/platform/sdl/pfaudio.c', 'src/platform/host/vga.c', 'src/platform/host/dosfs.c', 'tests/sdl/t_sdl.c'] + \
             (['src/platform/native/display.c'] if DIRECT else []) + (['src/platform/sdl/prog.c'] if B64 else []) + \
             ['src/platform/audio/' + x for x in ('pfa.c', 'pfa_seq.c', 'pfa_fm.c', 'pfa_voc.c', 'pfa_parse.c')]:
        o = os.path.join(d, os.path.basename(f)[:-2] + '.o'); objs.append(o)
        w = ['-w'] if f.startswith('src/platform/host/') else ['-Wall', '-Wextra', '-Werror']
        if DIRECT and f == 'src/platform/host/vga.c': w = w + ['-DPF_VGA_LINEAR']      # lane 5.O: as the direct program
        # lane 5.N: the sound interface with its own names (the program builds it per program with the program's): as
        # CODE.1's, its declarations from include/ (c1ail.h -> pf_audio.h; __far is the DOS build's)
        aud = ['-DPF_PROG=1', '-D__far=', '-iquote', P('include')] + (['-DPF_P32_SLOTS'] if B64 else []) if f in ('src/platform/sdl/pfaudio.c', 'tests/sdl/t_sdl.c') else []
        p = sh([CC, W, '-std=gnu99', '-O1', '-g', '-fno-pie'] + SANF + w + inc + aud + (['-DPF_NATIVE', '-I', P('src/platform/native')] if DIRECT else []) + ['-c', P(f), '-o', o])
        if p.returncode: print('BUILD-FAIL t_sdl: %s' % p.stderr.strip()[-800:]); return False
    for f, std in (('src/platform/audio/pfa_opl.cpp', ['-I', P('src/platform/audio'), '-isystem', P('src/thirdparty/ymfm')]),
                   ('src/thirdparty/ymfm/ymfm_opl.cpp', []), ('src/thirdparty/ymfm/ymfm_adpcm.cpp', []), ('src/thirdparty/ymfm/ymfm_pcm.cpp', [])):
        o = os.path.join(d, os.path.basename(f)[:-4] + '.o'); objs.append(o)
        if not os.path.exists(o) or os.path.getmtime(o) < os.path.getmtime(P(f)) or open(o, 'rb').read(5)[4:] != (b'\x02' if B64 else b'\x01'):   # lane 5.X: an object of the other width is built again
            p = sh([CXX, W, '-std=c++14', '-O2', '-fno-pie', '-w'] + std + ['-c', P(f), '-o', o])
            if p.returncode: print('BUILD-FAIL t_sdl: %s' % p.stderr.strip()[-800:]); return False
    exe = os.path.join(d, 't_sdl')
    p = sh([CXX, W, '-no-pie', '-o', exe] + objs + SANF + ['-lm', '-lpthread'])
    if p.returncode: print('BUILD-FAIL t_sdl: %s' % p.stderr.strip()[-800:]); return False
    run = os.path.join(d, 'run'); os.makedirs(run, exist_ok=True)
    p = sh([exe], cwd=run, timeout=120)
    out = p.stdout.strip().splitlines()
    for l in out:
        if verbose or not l.startswith('t_sdl:'): print('  ' + l)
    last = out[-1] if out else 'no output (%s)' % p.stderr.strip()[-300:]
    print('unit: %s' % last)
    return p.returncode == 0 and last.startswith('t_sdl:') and ' 0 failed' in last and vgalin(d, verbose) and vidnat(d, verbose, bits64=bool(B64)) and locate(d, verbose, bits64=bool(B64))

# lane 6.B: the drop-in program's discovery (src/app/sdl/locate.c) and CD images (src/platform/host/isofs.c) on the DOS file
# model (dosfs.c), no game data (tests/sdl/t_locate.c makes its directories and images)
def locate(d, verbose, bits64=False):
    """tests/sdl/t_locate.c with locate.c, isofs.c and dosfs.c (-m32, or -m64 with bits64), run in a fresh work directory
    (the image drive's mirror there too: TMPDIR), which must be empty of mirrors afterwards"""
    W = '-m64' if bits64 else '-m32'; dd = os.path.join(d, 'locate%s' % ('64' if bits64 else '')); os.makedirs(dd, exist_ok=True); objs = []
    for f, warn in (('tests/sdl/t_locate.c', ['-Wall', '-Wextra', '-Werror']), ('src/app/sdl/locate.c', ['-Wall', '-Wextra', '-Werror']),
                    ('src/platform/host/isofs.c', ['-Wall', '-Wextra', '-Werror']), ('src/platform/host/dosfs.c', ['-w'])):
        o = os.path.join(dd, os.path.basename(f)[:-2] + '.o'); objs.append(o)
        p = sh([CC, W, '-std=gnu99', '-O1', '-g', '-fno-pie'] + SANF + warn + ['-I', P('src/app/sdl'), '-I', P('src/platform/host'), '-c', P(f), '-o', o])
        if p.returncode: print('BUILD-FAIL t_locate: %s' % p.stderr.strip()[-800:]); return False
    exe = os.path.join(dd, 't_locate')
    p = sh([CC, W, '-no-pie', '-o', exe] + objs + SANF)
    if p.returncode: print('BUILD-FAIL t_locate: %s' % p.stderr.strip()[-800:]); return False
    run = os.path.join(dd, 'run')
    if os.path.exists(run): shutil.rmtree(run)
    tmp = os.path.join(run, 'tmp'); os.makedirs(tmp)
    p = sh([exe, run], timeout=120, env=dict(os.environ, TMPDIR=tmp))
    out = p.stdout.strip().splitlines()
    for l in out:
        if verbose or not l.startswith('t_locate:'): print('  ' + l)
    left = os.listdir(tmp)
    last = (out[-1] if out else 'no output (%s)' % p.stderr.strip()[-300:]) + ('' if not left else '; the image mirror left behind: %s' % ' '.join(left))
    print('unit: %s (%d-bit)' % (last, 64 if bits64 else 32))
    return p.returncode == 0 and last.startswith('t_locate:') and last.endswith(' 0 failed')

# lane 5.O: the VGA model's two storages (docs/refactor/native-inventory.md section 9, step (a))
VGA_NAMES = ['inp', 'outp', 'inpw', 'outpw', 'pf_vram_read', 'pf_vram_write', 'pf_vram_fill', 'pf_vram_copy_to', 'pf_vram_block',
             'bios_video', 'pf_bios_data8', 'pf_bios_data32', 'pf_vga_plane', 'pf_vga_scanout', 'pf_vga_start_address',
             'pf_vga_outside_accesses', 'pf_vga_pixels', 'pf_machine_in', 'pf_machine_out', 'pf_machine_bios_tick',
             'pf_vram_map_mask', 'pf_vram_read_map', 'pf_vram_gc_mode', 'pf_video_page_pixels']

def vgalin(d, verbose):
    """tests/sdl/t_vgalin.c: src/platform/host/vga.c compiled planar (names pl_*) and linear (PF_VGA_LINEAR, names ln_*),
    driven with the same random sequences; every value, plane, scan-out and the DAC compared"""
    objs = []
    for tag, extra in (('pl', []), ('ln', ['-DPF_VGA_LINEAR'])):
        o = os.path.join(d, 'vga_%s.o' % tag); objs.append(o)
        p = sh([CC, '-m64' if B64 else '-m32', '-std=gnu99', '-O1', '-g', '-fno-pie', '-w'] + SANF + extra + ['-c', P('src/platform/host/vga.c'), '-o', o])
        if p.returncode: print('BUILD-FAIL t_vgalin: %s' % p.stderr.strip()[-800:]); return False
        cmd = ['objcopy']
        for n in VGA_NAMES: cmd += ['--redefine-sym', '%s=%s_%s' % (n, tag, n)]
        if sh(cmd + [o]).returncode: print('BUILD-FAIL t_vgalin: objcopy'); return False
    o = os.path.join(d, 't_vgalin.o'); objs.append(o)
    p = sh([CC, '-m64' if B64 else '-m32', '-std=gnu99', '-O1', '-g', '-fno-pie', '-Wall', '-Wextra', '-Werror'] + SANF + ['-c', P('tests/sdl/t_vgalin.c'), '-o', o])
    if p.returncode: print('BUILD-FAIL t_vgalin: %s' % p.stderr.strip()[-800:]); return False
    exe = os.path.join(d, 't_vgalin')
    p = sh([CC, '-m64' if B64 else '-m32', '-no-pie', '-o', exe] + objs + SANF)
    if p.returncode: print('BUILD-FAIL t_vgalin: %s' % p.stderr.strip()[-800:]); return False
    p = sh([exe], timeout=300)
    out = p.stdout.strip().splitlines()
    for l in out:
        if verbose or not l.startswith(('t_vgalin:', 'sequence ')): print('  ' + l)
    last = out[-1] if out else 'no output (%s)' % p.stderr.strip()[-300:]
    print('unit: %s' % last)
    return p.returncode == 0 and last.startswith('t_vgalin:') and last.endswith(' 0 differences')

# lane 5.T: the direct backend's video against the mode-X code (docs/refactor/native-inventory.md section 9)
MX_NAMES = ['pf_video_set_mode', 'pf_video_set_text_mode', 'pf_video_fill_rect', 'pf_video_set_palette', 'pf_video_draw_line',
            'pf_video_scroll_cols', 'pf_video_scroll_rows', 'pf_video_set_draw_page', 'pf_video_show_page', 'pf_video_copy_page',
            'pf_video_copy_rect', 'pf_video_set_split_row', 'pf_video_read_rect', 'pf_video_write_rect', 'pf_video_sprite_data_size',
            'pf_video_sprite_store_chunky', 'pf_video_sprite_mirror', 'pf_video_sprite_flip', 'pf_video_blit', 'pf_video_blit_shaded',
            'pf_video_blit_remap', 'pf_video_blit_clip', 'pf_video_blit_shaded_clip', 'pf_video_sprite_remap', 'pf_video_draw_pixel',
            'pf_video_put_pixel', 'pf_video_pixel_address', 'pf_video_page_pixels', 'pf_video_address_pixels']

def vidnat(d, verbose, bits64=False):
    """tests/sdl/t_vidnat.c, per program: src/platform/video/vga_modex.c (the game's flags, PF_VIDEO_LINEAR; public names
    renamed mx_*) on the VGA model with its linear storage (src/platform/host/vga.c PF_VGA_LINEAR; its linear services
    renamed mx_* too) against src/platform/native/video.c on display.c, driven with the same random calls; every pixel,
    the picture, the palette, the shown page, the held sections compared after each call, and the map mask / read map
    scrambled before each mode-X call (lane 5.T).  bits64 (lane 5.U, `make sdl-test BITS=64`): everything -m64, the game's
    flags and video.c / vga.c with the 64-bit build's (the game's 32-bit long, the slot types)"""
    import hosttest as H, testrun as T
    h = H.Host(cc=CC, m64=bits64); log = []; ok = True
    W = '-m64' if bits64 else '-m32'; G64 = ['-DPORT_LONG32', '-DPF_P32_SLOTS'] if bits64 else []
    os.makedirs(h.root, exist_ok=True)          # a host configuration whose build was never made (lane 5.U: x86_64-clang)
    sh_ = h.dosshim(log)
    if not sh_: print('BUILD-FAIL t_vidnat: dosshim %s' % log[-1:]); return False
    for prog in ('CODE.1', 'CODE.2'):
        k = prog[-1]; dd = os.path.join(d, 'vidnat%s' % k); os.makedirs(dd, exist_ok=True); objs = []
        o = os.path.join(dd, 't_vidnat.o')
        p = sh([CC, W, '-std=gnu99', '-O1', '-g', '-fno-pie', '-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter', '-Wno-misleading-indentation'] + SANF +
               ['-DPROG=%s' % k, '-I', P('src/platform/native'), '-I', P('src/platform/sdl'), '-c', P('tests/sdl/t_vidnat.c'), '-o', o])
        if p.returncode: print('BUILD-FAIL t_vidnat: %s' % p.stderr.strip()[-800:]); return False
        objs.append(o)
        fn = os.path.join(dd, 'vga_modex.c'); open(fn, 'w', encoding='latin-1').write(H.game_text(prog, 'src/platform/video/vga_modex.c'))
        o = os.path.join(dd, 'vga_modex.o')
        if not h.cc(h.cflags(prog, True) + SANG + ['-DPF_VIDEO_LINEAR'] + G64, fn, o, log): print('BUILD-FAIL t_vidnat: %s' % log[-1:]); return False
        objs.append(o)
        o = os.path.join(dd, 'vga.o')
        p = sh([CC, W, '-std=gnu99', '-O1', '-g', '-fno-pie', '-w', '-DPF_VGA_LINEAR'] + SANF + (['-include', P('tools/port/compat.h'), '-DPORT_LONG32'] if bits64 else []) + ['-c', P('src/platform/host/vga.c'), '-o', o])
        if p.returncode: print('BUILD-FAIL t_vidnat: %s' % p.stderr.strip()[-800:]); return False
        objs.append(o)
        import csv
        o2n = {r['original']: r['new'] for r in csv.DictReader(open(P('names', T.PDIR[prog] + '.csv'), newline='')) if r['new']}
        for o in objs[1:]:                      # the game's object carries the original names: back to the new ones
            cmd = ['objcopy']
            for n in sorted(H.nm(o)[0] | H.nm(o)[1]):
                new = o2n.get(n, n)
                if new in MX_NAMES: cmd += ['--redefine-sym', '%s=mx_%s' % (n, new)]
                elif new != n: cmd += ['--redefine-sym', '%s=%s' % (n, new)]
            if sh(cmd + [o]).returncode: print('BUILD-FAIL t_vidnat: objcopy'); return False
        # lane 6.G: -I include for video.c's include/fixes.h (the switches off: FIX_B1130's presenter is not part of the
        # comparison - it draws nothing itself; the e2e scenarios walk1p / save1p test it)
        for f, extra in (('src/platform/native/video.c', ['-DPF_PROG=%s' % k, '-include', P('tools/port/compat.h'), '-I', P('tools/port/include'), '-I', P('include')] + G64),
                         ('src/platform/native/display.c', ['-I', P('src/platform/sdl')])):
            o = os.path.join(dd, os.path.basename(f)[:-2] + '.o'); objs.append(o)
            p = sh([CC, W, '-std=gnu99', '-O1', '-g', '-fno-pie', '-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter'] + SANF + extra +
                   ['-I', P('src/platform/native'), '-c', P(f), '-o', o])
            if p.returncode: print('BUILD-FAIL t_vidnat: %s' % p.stderr.strip()[-800:]); return False
        exe = os.path.join(dd, 't_vidnat')
        p = sh([CC, W, '-no-pie', '-o', exe] + objs + [sh_, '-Wl,--allow-multiple-definition'] + SANF)
        if p.returncode: print('BUILD-FAIL t_vidnat: %s' % p.stderr.strip()[-800:]); return False
        p = sh([exe], timeout=600)
        out = p.stdout.strip().splitlines()
        for l in out:
            if verbose or not l.startswith('t_vidnat'): print('  ' + l)
        last = out[-1] if out else 'no output (%s)' % p.stderr.strip()[-300:]
        print('unit: %s' % last)
        ok &= p.returncode == 0 and last.startswith('t_vidnat') and ' 0 differences' in last
    return ok

# ------------------------------------------------------------------ the backend contract (lane 5.K)
KEY_FILES = ['src/engine/input/keyread.c', 'src/engine/input/keystate_data.c', 'src/engine/input/keyev.c']   # lane 5.M
CONTRACT_DOS = {'CODE.1': ['irq.c', 'irq_data.c', 'mouse.c', 'mouse_data.c', 'mousedrv.c', 'services.c', 'intflag.c', 'mem.c', 'file.c', 'file_data.c', 'regs_data.c'],
                'CODE.2': ['irq.c', 'irq_data.c', 'mouse.c', 'mouse_data.c', 'mousedrv.c', 'services.c', 'intflag.c', 'mem.c', 'mem_data.c', 'file.c', 'regs_data.c', 'printer.c']}

def contract(verbose):
    """tests/sdl/t_contract.c, per program, built twice - on the DOS backend over the machine (src/platform/dos's files of
    CONTRACT_DOS, src/platform/sdl/machine.c) and on the direct backend (src/platform/native/native.c, events.c) - with the
    shared src/platform/common, the engine's kbd_on_key and (lane 5.M) its key state machine (KEY_FILES), the host
    backend's VGA / DOS file models and mouse guard; run in a directory of their own (drive C:); the two outputs must be
    identical, and some lines are checked against the DOS backend's source by hand (contract_expect).  Lane 5.M: a block
    of known words (t_contract.c contract_behind) lies directly behind the key code table in both builds, as the
    program's data lie behind it in the map - the presses 59h..80h are looked up there (B1064)"""
    import hosttest as H, names as N, testrun as T
    # lane 5.X: at --bits=64 the direct variant is the 64-bit program's (everything -m64; the game's units with its flags
    # and their 32-bit twins, sdlprog.bits64_twin; native.c / video.c / t_contract.c with the slot types, video.c with the
    # game's long; the low arena of prog.c; the refactor's native-pointer objects behind the ordered data), compared with
    # the machine variant of the 32-bit build, which stays the reference (the DOS backend has no 64-bit build)
    h32 = H.Host(cc=CC); log = []; ok_all = True
    h64 = H.Host(cc=CC, m64=True) if B64 else None
    if B64:
        import sdlprog as SP
        os.makedirs(h64.root, exist_ok=True)
    d0 = os.path.join(OUT, 'contract'); os.makedirs(d0, exist_ok=True)
    shs = {'machine': h32.dosshim(log), 'direct': (h64 or h32).dosshim(log)}
    for prog in ('CODE.1', 'CODE.2'):
        k = prog[-1]; tr = N.translator(T.PDIR[prog]); outs = {}
        for variant in ('machine', 'direct'):
            b64 = B64 and variant == 'direct'; h = h64 if b64 else h32; sh_ = shs[variant]; W = h.m
            G64 = ['-DPORT_LONG32', '-DPF_P32_SLOTS'] if b64 else []
            d = os.path.join(d0, '%s-%s' % (T.PDIR[prog], variant)); os.makedirs(d, exist_ok=True); objs = []
            game = ['src/platform/common/pfhost.c', 'src/platform/common/heap.c', 'src/platform/common/fileio.c', 'src/engine/input/hwevent.c'] + KEY_FILES
            if variant == 'machine': game += ['src/platform/dos/' + f for f in CONTRACT_DOS[prog]]
            for f in game + (['src/platform/host/mousecb.c'] if variant == 'machine' else []):   # lane 5.T: the direct backend guards the mouse event itself
                fn = os.path.join(d, 'g_' + os.path.basename(f)); open(fn, 'w', encoding='latin-1').write(H.game_text(prog, f))
                o = fn[:-2] + '.o'; objs.append(o)
                if not h.cc(h.cflags(prog, True) + ['-fdata-sections'] + SANG + G64, fn, o, log): print('BUILD-FAIL contract %s: %s' % (f, log[-1:])); return False
                if b64 and not SP.bits64_twin(h, prog, fn, o, False, [], log): print('BUILD-FAIL contract %s (64-bit): %s' % (f, log[-1:])); return False
            tests = [('tests/sdl/t_contract.c', ['-DCONTRACT_DIRECT', '-DPF_MOUSE_PIXELS'] if variant == 'direct' else [])]   # 5.X: the direct backend's pixel column range
            if variant == 'direct': tests += [(f, ['-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter']) for f in ('src/platform/native/native.c', 'src/platform/native/video.c')]   # lane 5.T: its video
            for f, extra in tests:
                fn = os.path.join(d, 't_' + os.path.basename(f)); open(fn, 'w', encoding='latin-1').write(tr(f, open(P(f), encoding='latin-1').read()))
                o = fn[:-2] + '.o'; objs.append(o)
                w64 = (['-DPF_P32_SLOTS'] + (['-DPORT_LONG32'] if f.endswith('video.c') else [])) if b64 else []   # as sdlprog.py --bits=64
                if not h.cc([h.m, '-std=gnu99', '-O1', '-g', '-fno-pie', '-fdata-sections'] + SANG + ['-DPF_PROG=%s' % k, '-include', P('tools/port/compat.h'), '-I', P('tools/port/include'),
                             '-I', h.headers(prog), '-I', P('src/platform/native')] + (['-I', P('include')] if b64 else []) + w64 + extra, fn, o, log): print('BUILD-FAIL contract %s: %s' % (f, log[-1:])); return False
            for f in (['src/platform/native/events.c', 'src/platform/native/display.c'] if variant == 'direct' else ['src/platform/sdl/machine.c', 'src/platform/host/vga.c']) + ['src/platform/sdl/map.c', 'src/platform/host/dosfs.c'] + (['src/platform/sdl/prog.c'] if b64 else []):   # lane 5.T: no VGA model on the direct backend; 5.X: prog.c's low arena
                o = os.path.join(d, 's_' + os.path.basename(f)[:-2] + '.o'); objs.append(o)
                lin = ['-DPF_VGA_LINEAR'] if variant == 'direct' and f == 'src/platform/host/vga.c' else []     # lane 5.O
                p = sh([CC, W, '-std=gnu99', '-O1', '-g', '-fno-pie', '-w'] + SANF + lin + ['-I', P('src/platform/sdl'), '-I', P('src/platform/native'), '-I', P('tools/port/include')] +
                       sh(['pkg-config', '--cflags', 'sdl3']).stdout.split() + ['-idirafter', h.headers(prog), '-c', P(f), '-o', o])   # lane 6.H: the build's fixes.h (the switches native.c sees: FIX_B1131's pfn_pad_get in events.c)
                if p.returncode: print('BUILD-FAIL contract %s: %s' % (f, p.stderr.strip()[-600:])); return False
            exe = os.path.join(d, 't_contract')
            # the data of the program's objects in the order of the DOS build's map, as the SDL program has it (the
            # backends' records are read across objects: the mouse record's words, g_mouse_state[1] / [2])
            import hostprog as HP
            lay = HP.data_layout(prog, d, [o for o in objs if os.path.basename(o).startswith(('g_', 't_native'))], native=SP.bits64_native(prog, d) if b64 else ())
            behind_table(prog, lay, objs)
            p = sh([CC, W, '-no-pie', '-o', exe] + objs + [sh_, '-Wl,--allow-multiple-definition', '-Wl,-T,' + lay] + SANF + ['-lpthread'])
            if p.returncode: print('BUILD-FAIL contract %s %s: %s' % (prog, variant, p.stderr.strip()[-800:])); return False
            run = os.path.join(d, 'run'); os.makedirs(run, exist_ok=True)
            env = dict(os.environ, PORT_DRIVE_C=run)
            p = sh([exe, k], cwd=run, timeout=60, env=env)
            outs[variant] = p.stdout.replace('(%s backend)' % variant, '(backend)')
            if p.returncode or 'contract done' not in p.stdout: print('contract %s %s: FAIL (exit %s) %s' % (prog, variant, p.returncode, (p.stderr or p.stdout).strip()[-400:])); ok_all = False
            open(os.path.join(d0, '%s-%s.txt' % (T.PDIR[prog], variant)), 'w').write(p.stdout)
        if B64 and SP.STORAGE64.get(prog):      # lane 5.X: a stored pointer of the linked units not converted to a slot
            print('contract %s: FAIL 64-bit storage: %s' % (prog, '; '.join(SP.STORAGE64[prog]))); ok_all = False
        a, b = outs['machine'].splitlines(), outs['direct'].splitlines()
        diff = [(i, x, y) for i, (x, y) in enumerate(zip(a, b)) if x != y] + ([(min(len(a), len(b)), 'lines %d' % len(a), 'lines %d' % len(b))] if len(a) != len(b) else [])
        exp = contract_expect(prog, a)
        print('contract %s%s: %s (%d lines compared, %d differ; %d hand checks, %d failed)' % (prog, ' (direct 64-bit against machine 32-bit)' if B64 else '', 'PASS' if not diff and not exp else 'FAIL', len(a), len(diff), len(CONTRACT_EXPECT) + (len(CONTRACT_EXPECT2) if prog == 'CODE.2' else 0), len(exp)))
        for i, x, y in diff[:12]: print('  line %d: machine %r\n          direct  %r' % (i + 1, x, y))
        for e in exp: print('  expected: %s' % e)
        ok_all &= not diff and not exp
    return ok_all

def behind_table(prog, lay, objs):
    """lane 5.M: t_contract.c's block contract_behind directly behind the key code table in the layout script lay (the
    readers index the table without a bound: B1064), with alignment 1 as the game's data (hostprog.data_layout)"""
    import names as N
    for o in objs:
        if os.path.basename(o) == 't_t_contract.o': sh(['objcopy', '--set-section-alignment', '.data.contract_behind=1', o])
    tab = {r['new']: r['original'] for r in N.load(prog.replace('.', ''))}['g_kbd_code_table']
    L = open(lay).read().splitlines(); k = next(i for i, l in enumerate(L) if '.data.%s ' % tab in l)
    # lane 5.P: the table's line carries the bytes the DOS map has behind it (hostprog.data_layout's distances, lane 5.L:
    # BYTE() lines up to the next placed object); the block goes directly behind the table, ahead of them
    sec, sep, pad = L[k].partition(') ')
    L[k:k + 1] = [sec + ')', '    *(.data.contract_behind)'] + (['    ' + pad] if pad.strip() else [])
    open(lay, 'w').write('\n'.join(L) + '\n')

# lines the DOS backend's source decides (irq.c / irq_data.c, hwevent.c kbd_on_key, mem.c, mouse.c, file.c): both
# outputs must also contain these
CONTRACT_EXPECT = ['ticks: seen 2 count 2', 'ticks set 100: 100', 'section: flags 202, a tick posted inside: seen 2',
                   'nested section: flags 002', 'outer restore: seen 3 count 101', 'boot ticks (lock step): 0', '  wait 041',
                   'scan 1e: code 041 after break: peek 0 000 shift 0', 'scan 1c: code 00d after break: peek 0 000 shift 0',
                   'scan 48: code 148 after break: peek 0 000 shift 0', 'scan 43: none after break: peek 0 000 shift 0',
                   'mouse: present 1 buttons 2 swift 0', 'status after set pos 200, 160: buttons 0 col 160 row 199',
                   'mem alloc: magic 12345678', 'dos memory: block, zero 1, extent 1008', 'dos memory free: 0, again -1',
                   'print: the string after: a*b', 'open missing: -1', 'size 28', 'entry 1: 4 bytes EFGH, at 24', 'deleted: size -1',
                   # lane 5.M: B1064 - the presses 59h and 80h read the first and the 40th word behind the code table
                   'scan 59: code 7059 after break: peek 0 000 shift 0', 'scan 80: code 7080 after break: peek 0 000 shift 0']
# lane 5.Q (CODE.2, which has the directory calls): a directory emptied by the FCB delete, as R.EXE empties WORK
# (src/app/sdl/main.c work_clear) and the save slots are emptied (src/res/slotdir.c)
CONTRACT_EXPECT2 = ['dir files: 3 3 3', 'dir change in: 0, back: 0', 'dir emptied: -1 -1 -1, beside it: 2']
# phase 6 (docs/fixes.md FIX_B1064): with the switch on the presses 59h and 80h have no code (000) - the fixed line in place
# of the original's B1064 line
CONTRACT_FIX = {'B1064': [('scan 59: code 7059 after break: peek 0 000 shift 0', 'scan 59: code 000 after break: peek 0 000 shift 0'),
                          ('scan 80: code 7080 after break: peek 0 000 shift 0', 'scan 80: code 000 after break: peek 0 000 shift 0')]}

def contract_expect(prog, lines):
    import hosttest as H
    want = CONTRACT_EXPECT + (CONTRACT_EXPECT2 if prog == 'CODE.2' else [])
    for x in H.FIX:
        for a, b in CONTRACT_FIX.get(x, []): want = [b if e == a else e for e in want]
    return [e for e in want if e not in lines]

# ------------------------------------------------------------------ end to end
BLOCK = '64:1,08:71,72:1'           # the integration runs' configuration: SOUND.CFG read, no sound device, intro done
FAKES = 'backend=fake fakes=fake/script/script.c,fake/script/prog_c2.c,fake/script/fire.asm,fake/script/cover.asm'

def fake_events(text):
    """the SDL script lines of a fake run's FAKE.LOG (events with their clocks, the commands), its exit code, its
    `screen` lines (DUMP.TXT) and `file` lines"""
    ev, screens, files, code = [], [], [], None
    for l in text.splitlines():
        m = re.match(r'exit=([0-9a-f]{2})', l)
        if m: code = m.group(1)
        if l.startswith('file '): files.append(l)
        if l.startswith('dump.txt: ') and ' shown page ' in l: screens.append(l[len('dump.txt: '):])
        if not l.startswith('fake.log: '): continue
        l = l[len('fake.log: '):]
        m = re.match(r'\d+ (r?click) (\d+) (\d+) clock (\d+)$', l)
        if m: ev.append('%s %s %s @%s' % m.groups()); continue
        m = re.match(r'\d+ key (\d+) clock (\d+)$', l)
        if m: ev.append('key %s @%s' % m.groups()); continue
        m = re.match(r'\d+ frames to (\d+) clock \d+$', l)
        if m: ev.append('frameto %s' % m.group(1)); continue
        if re.match(r'\d+ auto ', l): ev.append('auto'); continue
        if re.match(r'auto (click|key) ', l): ev.append('note the fake gave an auto input here: not comparable'); continue
        m = re.match(r'\d+ (screen \S+)$', l)
        if m: ev.append(m.group(1)); continue
    return ev, code, screens, files

def block_opt(path):
    """block= of the manifest's form from a launcher block file (the fake launcher's LAUNCH.OUT): its non-zero bytes"""
    b = open(path, 'rb').read() if os.path.exists(path) else b''
    return ','.join('%02x:%x' % (k, v) for k, v in enumerate(b) if v) or None

def scenario(name, steps, only, verbose, h, cfg, plant=None, after=None, cd='E', env_extra=None):
    """steps: [(prog, script under tests/, manifest options)] run as fake runs one after the other (each with the
    launcher block the previous one left, as R.EXE's one block; CHARS handed on), then the SDL program in lock step
    with the script made from them; compared: exit codes, CHARS after CODE.1, the screens.
    after (lane 5.R): the result of an earlier scenario whose program run ended - this one is the next start of the
    program on the same game directory (its saves, WORK, AUTOMAPS, GAME.OPT as the earlier run left them; no CHARS, a
    fresh launcher block): the SDL program runs again in that directory, the first fake run gets those files.
    cd (lane 5.R): the CD's drive letter INFO.DAT names in the SDL program's game directory (the fake runs: E:)
    env_extra (lane 6.G): more environment for the SDL program (RAVENLOFT_PRESENT=N: FIX_B1130's frames between the steps)"""
    import testrun as T, hostprog as HP
    script = ['# made by tools/port/sdltest.py (%s) from the fake runs of %s' % (name, ', '.join(s for p, s, o in steps))]
    want_exit, want_screens, want_files = [], [], []
    block, chars = (BLOCK if steps[0][0] == 'CODE.2' else None), None
    fake_outs = []                              # lane 5.V: each step's fake run (its FAKE.LOG lines), for dos_steps
    for k, (prog, sc, opts) in enumerate(steps):
        tname = '%s%s' % (name, chr(ord('a') + k))
        if k == 0 and after:                    # the files the earlier start of the program left in the game directory
            carry = []
            for dp, dn, fn in os.walk(after['fake']):
                rel = os.path.relpath(dp, after['fake'])
                if rel.split(os.sep)[0] not in ('WORK', 'AUTOMAPS') and not re.match(r'SAVE\d\d$', rel.split(os.sep)[0]): fn = [f for f in fn if rel == '.' and f == 'GAME.OPT']
                for f in sorted(fn):
                    src = os.path.relpath(os.path.join(dp, f), ROOT).replace(os.path.relpath(h.root, ROOT), 'build/test', 1)
                    carry.append('%s>%s' % (src, os.path.normpath(os.path.join(rel, f)).replace(os.sep, '/')))
            opts = (opts + ' setup=' + ','.join(carry)) if carry else opts
        line = '%s %s program %s script=%s%s%s%s report=DUMP.TXT data timeout=120 %s' % (
            tname, prog[-1], FAKES.replace('prog_c2', 'prog_c%s' % prog[-1]), sc, ' block=%s' % block if block else '',
            ' setup=%s>CHARS' % chars if chars else ' clear=CHARS', ' freeze' if prog == 'CODE.2' else '', opts)
        t = T.Test(line, 0)
        out, notes = HP.run(t, prog, h)
        if out is None: print('e2e %s: FAIL (fake run %s: %s)' % (name, tname, '; '.join(notes[-3:]))); return False
        ev, code, screens, files = fake_events(out)
        fake_outs.append(out)
        # the events the fake had not finished when the program ended (a CODE.2 click is taken by the game while its
        # button is held, before the fake logs it): the rest of the script's input, without a clock
        sev = []
        for l in open(P('tests', sc)):
            w = l.split('#')[0].split()
            if not w: continue
            if w[0] in ('click', 'rclick'): sev.append(' '.join(w[:3]))
            elif w[0] == 'key': sev.append('key %d%s' % (ord(w[1][1]) if w[1].startswith("'") else int(w[1], 0), ' %s' % w[2] if len(w) > 2 else ''))
            elif w[0] == 'keys': sev += ['key %d' % ord(c) for c in w[1]]
            elif w[0] == 'enter': sev.append('key 13')
        # the shift keys of the script's key lines go with the logged keys (the fake logs the code only)
        j = 0
        for i, x in enumerate(ev):
            if x.split()[0] in ('click', 'rclick', 'key'):
                if x.startswith('key ') and j < len(sev) and len(sev[j].split()) == 3: ev[i] = x.replace(' @', ' %s @' % sev[j].split()[2], 1)
                j += 1
        ev += sev[j:]
        if any(x.startswith('note the fake gave an auto input') for x in ev):
            print('e2e %s: FAIL (fake run %s: an auto input of the fake - the script does not give the input the game waits for)' % (name, tname)); return False
        if verbose: print('  fake %s %s: exit %s, %d events' % (tname, prog, code, len(ev)))
        script += ['program %s' % prog[-1]] + ev
        want_exit.append('exit %s %s' % (prog, code)); want_screens += screens
        want_files += ['file after %s: %s' % (prog, f) for f in files if f.startswith('file CHARS')] if prog == 'CODE.1' else []
        if k == len(steps) - 1 and prog == 'CODE.2': want_files += ['file at the end: %s' % f for f in files]   # lane 5.G
        rd = os.path.join(h.root, T.PDIR[prog], 'run', tname.upper())
        block = block_opt(os.path.join(rd, 'LAUNCH.OUT'))
        if prog == 'CODE.1': chars = os.path.relpath(os.path.join(rd, 'CHARS'), ROOT).replace(os.path.relpath(h.root, ROOT), 'build/test', 1)
        fake_dir = rd
    d = os.path.join(OUT, name); os.makedirs(d, exist_ok=True)
    sp = os.path.join(d, 'script.txt'); open(sp, 'w').write('\n'.join(script) + '\n')
    run = after['run'] if after else os.path.join(d, 'run')
    if not after:
        if os.path.exists(run): shutil.rmtree(run)
        shutil.copytree(cfg['GAMEDIR'], run)
        for dp, dn, fn in os.walk(run):
            for f in fn: os.chmod(os.path.join(dp, f), 0o644)
    for f in ('CHARS', 'SDL.LOG'):
        if os.path.exists(os.path.join(run, f)): os.remove(os.path.join(run, f))
    p_ = os.path.join(run, 'INFO.DAT')
    if os.path.exists(p_):
        b = bytearray(open(p_, 'rb').read()); i = b.find(b':\\')
        if i > 0: b[i - 1] = ord(cd); open(p_, 'wb').write(b)
    if plant and not plant(run, cfg): print('e2e %s: FAIL (the planted files could not be made)' % name); return False
    first = steps[0]
    cmd = [EXE, '--game', run, '--lockstep', sp, '--scale', '1'] + (['--cd', HP.cd_root()] if HP.cd_root() else []) + \
          (['--block', BLOCK] if first[0] == 'CODE.2' else []) + (['--only', only[-1]] if only else [])
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RAVENLOFT_LIMIT=os.environ.get('RAVENLOFT_LIMIT', '280'), **(env_extra or {}))
    t0 = time.time()
    try: p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=300, env=env)
    except subprocess.TimeoutExpired: print('e2e %s: FAIL (the SDL program did not end in 300 s)' % name); return False
    log = open(os.path.join(run, 'SDL.LOG')).read().splitlines() if os.path.exists(os.path.join(run, 'SDL.LOG')) else []
    open(os.path.join(d, 'SDL.LOG'), 'w').write('\n'.join(log) + '\n')
    got_exit = [l for l in log if l.startswith('exit ')]
    got_screens = [l for l in log if ' shown page ' in l]
    got_files = [l for l in log if l.startswith('file after CODE.1: ')]
    # lane 5.G: the files the last run's manifest options name (files=), as the SDL program left them
    # lane 5.Q: the launcher empties WORK after every run of CODE.2 (R.EXE's contract, src/app/sdl/main.c); its files are
    # the ones the program logged just before (`file after CODE.2:`, the last run's), bytes and CRC as read here
    last2 = max([i for i, l in enumerate(log) if l.startswith('exit CODE.2 ')] or [0])
    work_logged = {l.split()[4]: l.split(': ', 1)[1] for l in log[last2:] if l.startswith('file after CODE.2: file WORK/')}
    for f in [x for x in want_files if x.startswith('file at the end: ')]:
        fn = f.split()[5]; pth = os.path.join(run, fn)
        if fn.upper().startswith('WORK/'):
            got_files.append('file at the end: ' + work_logged[fn] if fn in work_logged else 'file at the end: file %s missing' % fn)
            continue
        b = open(pth, 'rb').read() if os.path.exists(pth) else None
        got_files.append('file at the end: file %s bytes=%d crc=%08x' % (fn, len(b), zlib.crc32(b)) if b is not None else 'file at the end: file %s missing' % fn)
    ok = True
    def cmp(what, a, b):
        good = a == b
        print('e2e %s %-11s %s%s' % (name, what, 'ok  ' if good else 'DIFF', ('  ' + '; '.join(a)) if good and verbose else '' if good else '\n    fake: %s\n    sdl:  %s' % (a, b)))
        return good
    ok &= cmp('exit codes', want_exit, got_exit)
    ok &= cmp('files', want_files, got_files)
    ok &= cmp('screens', want_screens, got_screens)
    if plant:       # lane 5.Q: R.EXE's contract - WORK empty when the program has ended (the fake runs have no launcher)
        w = os.path.join(run, 'WORK')
        ok &= cmp('work dir', ['WORK at the end: empty'], ['WORK at the end: ' + (' '.join(sorted(os.listdir(w))) or 'empty') if os.path.isdir(w) else 'WORK at the end: missing'])
    print('e2e %s: %s (%d script lines, %d exit codes, %d files, %d screens compared; the SDL program %.0f s)' % (
        name, 'PASS' if ok else 'FAIL', len(script), len(want_exit), len(want_files), len(want_screens), time.time() - t0))
    if not ok and p.stderr.strip(): print('  stderr: ' + p.stderr.strip()[-500:])
    open(os.path.join(OUT, name, 'STDERR.TXT'), 'w').write(p.stderr)     # lane 5.M: the sanitizers' reports, whole
    # lane 5.V: the SDL program's log per program run (dos_steps): its exit code, its screens, its files (CODE.1's
    # `file after CODE.1`, the last run's `file at the end`)
    sdl_steps = []
    for l in log:
        if l.startswith('run CODE.'): sdl_steps.append({'exit': [], 'screens': [], 'files': []})
        elif sdl_steps and l.startswith('exit CODE.'): sdl_steps[-1]['exit'].append(l)
        elif sdl_steps and ' shown page ' in l: sdl_steps[-1]['screens'].append(l)
        elif sdl_steps and l.startswith('file after CODE.1: '): sdl_steps[-1]['files'].append(l.split(': ', 1)[1])
    if sdl_steps: sdl_steps[-1]['files'] += [l.split(': ', 1)[1] for l in got_files if l.startswith('file at the end: ')]
    return ok, want_files, [l for l in got_screens + got_files if not l.startswith('file after ')], {'run': run, 'fake': fake_dir,
            'progs': [s_[0] for s_ in steps], 'fake_outs': fake_outs, 'sdl_steps': sdl_steps, 'stderr': p.stderr}

def dos_steps(r, name, tests):
    """lane 5.R / 5.V: every program run of a scenario against the DOS integration run of the same script and launcher
    block under DOSBox-X (tests/manifest.txt `tests[k]` for step k; its expected file is the reference build's, the
    original's behaviour): the SDL program's exit code, shown pages and files of that run, and the fake run's event log
    (FAKE.LOG, the events with the virtual clock at each delivery: the SDL script is made from it) - all equal to the
    DOS run's.  (5.R compared the screens and files of the last run only.)"""
    import testrun as T
    if not r or len(r) < 4: print('e2e %s dos: FAIL (the scenario did not run)' % name); return False
    st, ok = r[3], True
    if len(st['sdl_steps']) != len(tests):
        print('e2e %s dos: FAIL (%d program runs in the SDL log, %d steps)' % (name, len(st['sdl_steps']), len(tests))); return False
    for k, test in enumerate(tests):
        prog = st['progs'][k]
        exp = T.expected_path(next(t for t in T.manifest() if t.name == test), prog)
        if not os.path.exists(exp): print('e2e %s dos %s: FAIL (no %s: make goldens T=%s)' % (name, test, os.path.relpath(exp, ROOT), test)); ok = False; continue
        # phase 6 (lane 6.C): a step whose DOS test tests/fix-expect.txt lists for this FIX set (the switch changes what the
        # run does) is compared with the DOS run of the same FIX build (make test FIX=..., build/test-fix) instead of the
        # reference's expected file: the SDL program with the fix against the DOS program with the fix
        # lane 6.I: --fix-dos=saved (the lean `make gates`, which runs no DOS test) takes that DOS run from its saved copy
        # (fix_dos_saved: `make fix-goldens FIX=...` - a DOS run of the FIX build under DOSBox-X, kept local as the goldens
        # are: its lines are CRCs of the game's data)
        if FIXSPEC:
            import hosttest as H, fixes
            if (test, prog) in fixes.expectations(H.FIX, 'dos'):
                if SAVED_FIX_DOS:
                    fx = fix_dos_saved(test, prog)
                    if not os.path.exists(fx):
                        print('e2e %s dos %s: FAIL (tests/fix-expect.txt lists it for FIX=%s: the saved DOS run %s is needed, make fix-goldens FIX=%s)' % (name, test, fixes.tag(H.FIX), os.path.relpath(fx, ROOT), FIXSPEC)); ok = False; continue
                    exp = fx
                else:
                    fx = os.path.join(ROOT, 'build', 'test-fix', prog.replace('.', ''), 'run', test.upper() + '.TXT')
                    stamp = os.path.join(ROOT, 'build', 'modular-fix', 'FIX.TXT')
                    if not os.path.exists(fx) or not os.path.exists(stamp) or open(stamp).read().strip() != fixes.tag(H.FIX):
                        print('e2e %s dos %s: FAIL (tests/fix-expect.txt lists it for FIX=%s: the DOS run of that FIX build is needed, make test FIX=%s)' % (name, test, fixes.tag(H.FIX), FIXSPEC)); ok = False; continue
                    exp = fx
        lines = open(exp).read().splitlines()
        code = next((l[5:] for l in lines if l.startswith('exit=')), '?')
        want = ['exit %s %s' % (prog, code)] + [l[len('dump.txt: '):] for l in lines if l.startswith('dump.txt: ') and ' shown page ' in l] + \
               [l for l in lines if l.startswith('file ')]
        s = st['sdl_steps'][k]
        got = s['exit'] + s['screens'] + s['files']
        wev = [l for l in lines if l.startswith('fake.log: ')]
        gev = [l for l in st['fake_outs'][k].splitlines() if l.startswith('fake.log: ')]
        good, gooe = want == got, wev == gev
        print('e2e %-14s %s  (the DOS run %s, %s: exit code, %d screens and files of the SDL program; %d events of the fake run)%s%s' % (
              name + ' dos', 'ok  ' if good and gooe else 'DIFF', test, prog, len(want) - 1, len(wev),
              '' if good else '\n    dos: %s\n    sdl: %s' % (want, got),
              '' if gooe else '\n    dos events:  %s\n    fake events: %s' % ([x for x in wev if x not in gev][:4], [x for x in gev if x not in wev][:4])))
        ok &= good and gooe
    return ok

# ------------------------------------------------------------------ lane 6.I: the saved DOS runs of a FIX set's e2e steps
SAVED_FIX_DOS = '--fix-dos=saved' in sys.argv[1:]
DOS_STEP_TESTS = ['chars1', 'sdtitle', 'sdchars', 'sdgame', 'sdwalk', 'sdinv', 'sdsave', 'ldmenu', 'ldtitle', 'xqsave', 'xqload', 'slsave', 'slload']   # e2e's dos_steps

def fix_dos_saved(test, prog):
    """the saved DOS run of test (a step of e2e) on the FIX build of this run's set: tests/expected-local-fix/<set>/<prog>/<test>.txt
    (git-ignored, as tests/expected-local: made from the game's files)"""
    import hosttest as H
    return os.path.join(ROOT, 'tests', 'expected-local-fix', H.fixes.tag(H.FIX).replace(',', '_'), prog.replace('.', '').lower(), test + '.txt')

def fix_dos_steps():
    """the (test, prog) of e2e's DOS steps that tests/fix-expect.txt lists for this run's set: dos_steps compares them with
    the DOS run of the FIX build, not with the reference's expected file"""
    import hosttest as H, testrun as T
    exp = H.fixes.expectations(H.FIX, 'dos'); tests = {t.name: t for t in T.manifest()}
    return [(n, p) for n in DOS_STEP_TESTS for p in tests[n].progs if (n, p) in exp]

def save_fix_dos():
    """`make fix-goldens FIX=...` after the FIX build and the DOS runs of fix_dos_steps (make test FIX=... T=...): each run's
    result text copied to fix_dos_saved, a first line naming the set and the commit"""
    import hosttest as H, fixes
    stamp = os.path.join(ROOT, 'build', 'modular-fix', 'FIX.TXT')
    if not os.path.exists(stamp) or open(stamp).read().strip() != fixes.tag(H.FIX): print('fix goldens: FAIL (build/modular-fix is not FIX=%s: make FIX=%s)' % (FIXSPEC, FIXSPEC)); return 1
    head = subprocess.run(['git', 'rev-parse', '--short=12', 'HEAD'], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    bad = 0
    for test, prog in fix_dos_steps():
        src = os.path.join(ROOT, 'build', 'test-fix', prog.replace('.', ''), 'run', test.upper() + '.TXT'); dst = fix_dos_saved(test, prog)
        if not os.path.exists(src): print('fix goldens %s %s: FAIL (no DOS run %s)' % (test, prog, os.path.relpath(src, ROOT))); bad += 1; continue
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, 'w').write('# the DOS run of %s %s on the FIX build FIX=%s (make fix-goldens; commit %s)\n' % (test, prog, fixes.tag(H.FIX), head) + open(src).read())
        print('fix goldens %s %s: %s' % (test, prog, os.path.relpath(dst, ROOT)))
    print('fix goldens: %s (%d steps)' % ('FAIL' if bad else 'PASS', len(fix_dos_steps())))
    return 1 if bad else 0

# ------------------------------------------------------------------ the first level's monsters (lane 5.Q)
STALE_SRC = 'SAVE01/LEV022.DAT'      # the release's saved first level (a file of the game directory, read at test time)

def level_monsters(b):
    """the monster records of a level work file (docs/REFACTOR.md A.2: section offsets at 1, monsters from the third
    to the fourth; 22-byte records: row, column, flags (absent bit 0x02000000), cell, type, timer, hit points, state)"""
    import struct
    off = struct.unpack_from('<7i', b, 1)
    return [(off[2] + 22 * k,) + struct.unpack_from('<iiiHHhhH', b, off[2] + 22 * k) for k in range((off[3] - off[2]) // 22)]

def plant_stale_level(run, cfg):
    """WORK\\LEV022.DAT as an earlier session leaves it when the party killed the level's monsters: the release's saved
    level with every monster's hit points 0 and its absent bit set (made from the game directory at test time)"""
    src = os.path.join(cfg['GAMEDIR'], STALE_SRC)
    if not os.path.exists(src): print('  no %s in the game directory' % STALE_SRC); return False
    b = bytearray(open(src, 'rb').read()); mons = level_monsters(b)
    if not mons: return False
    for m in mons:
        b[m[0] + 0xb] |= 0x02; b[m[0] + 0x12:m[0] + 0x14] = b'\0\0'
    os.makedirs(os.path.join(run, 'WORK'), exist_ok=True)
    open(os.path.join(run, 'WORK', 'LEV022.DAT'), 'wb').write(bytes(b))
    return True

def e2e(verbose):
    import testrun as T, hosttest as H
    cfg = T.config()
    if not cfg.get('GAMEDIR'): print('e2e: SKIP (no GAMEDIR)'); return True
    if not os.path.exists(EXE): print('e2e: FAIL (no build/sdl/ravenloft: make SDL=1)'); return False
    h = H.Host(); res = []
    # lane 5.V: every scenario's program runs also against the DOS integration runs of the same scripts (dos_steps): the
    # title menu's "create characters" (sdtitle), character creation with the launcher block CODE.2 leaves (sdchars;
    # chars1 with the zero block), the game parts (sdgame, sdwalk, sdinv, sdsave, ldmenu, ldtitle, xqsave / xqload,
    # slsave / slload)
    title = [('CODE.2', 'sdl/title1.txt', ''), ('CODE.1', 'integ/chars1.txt', 'files=CHARS')]
    # chars: CODE.1 alone with the input of the integration test chars1 (a zero block, as there): CHARS as the fake gives
    # it and as chars1's expected file holds it
    r = scenario('chars', [('CODE.1', 'integ/chars1.txt', 'files=CHARS')], 'CODE.1', verbose, h, cfg)
    res.append(bool(r and r[0]) & dos_steps(r, 'chars', ['chars1']))
    CHARS1[:] = [1] if res[-1] else []
    # sdl1: R.EXE's sequence in one process: CODE.2 without CHARS (the title menu, "create characters": exit 10),
    # CODE.1 (chars1's input: CHARS, exit 10), CODE.2 with that CHARS (the start-up messages, two screens, a step)
    r = scenario('sdl1', title + [('CODE.2', 'sdl/game1.txt', '')], None, verbose, h, cfg)
    res.append(bool(r and r[0]) & dos_steps(r, 'sdl1', ['sdtitle', 'sdchars', 'sdgame']))
    # lane 5.G: beyond the start screen, each from R.EXE's sequence (title menu, character creation, the game)
    # lane 5.P: WORK\LEV022.DAT too (the level as saved: the monsters' rolls; glue.c pfsdl_mouse_reset); lane 5.Q: and its
    # copy in SAVE00 (the quick save's)
    save_files = 'files=SAVE00/SAVE.DAT,WORK/SAVE.DAT,WORK/LEV022.DAT,SAVE00/LEV022.DAT'
    load_files = 'files=WORK/SAVE.DAT,WORK/LEV022.DAT'
    for nm, sc, opts, plant, dos in (('walk1', 'sdl/walk1.txt', '', None, 'sdwalk'), ('inv1', 'sdl/inv1.txt', '', None, 'sdinv'),
                                     ('save1', 'sdl/save1.txt', save_files, None, 'sdsave'), ('menu1', 'sdl/menu1.txt', load_files, None, 'ldmenu'),
                                     # lane 5.Q: save1 with WORK holding the first level as an earlier session left it (its
                                     # monsters killed): a new game must not find it (R.EXE empties WORK at its start and
                                     # after every CODE.2 run) - everything as the fake runs give it, which start without it;
                                     # lane 5.V: so the DOS run is save1's (sdsave: a run directory without the planted file,
                                     # as the original launcher leaves WORK - the integration runs have no launcher)
                                     ('work1', 'sdl/save1.txt', save_files, plant_stale_level, 'sdsave')):
        r = scenario(nm, title + [('CODE.2', sc, opts)], None, verbose, h, cfg, plant)
        res.append(bool(r and r[0]) & dos_steps(r, nm, ['sdtitle', 'sdchars', dos]))
    # lane 6.G: with FIX_B1130 in the set, walk1 and save1 again with three frames between the steps (RAVENLOFT_PRESENT=3,
    # lock step: at the fractions 1/3, 2/3, 1 of the interval; src/platform/native/video.c): the frames change nothing the
    # game reads - the same exit codes and files (save1: the quick save and load, byte for byte), and the same screens:
    # the last frame of an interval is drawn at the step's pose, so the shown page at every check equals the picture of
    # the step's own frame of walk1 / save1 (the fake runs, the DOS runs of the same FIX build).  The program must report
    # frames shown (stderr "presented N frames", N > 0): otherwise the scenario tested nothing new.
    if 'B1130' in H.fixes.parse(FIXSPEC):
        for nm, sc, opts, dos in (('walk1p', 'sdl/walk1.txt', '', 'sdwalk'), ('save1p', 'sdl/save1.txt', save_files, 'sdsave')):
            r = scenario(nm, title + [('CODE.2', sc, opts)], None, verbose, h, cfg, env_extra={'RAVENLOFT_PRESENT': '3'})
            m = re.findall(r'presented (\d+) frames', r[3]['stderr']) if r else []
            shown = sum(int(x) for x in m)
            print('e2e %s presented  %s  %d frames between the steps (RAVENLOFT_PRESENT=3)' % (nm, 'ok  ' if shown > 0 else 'FAIL', shown))
            res.append(bool(r and r[0]) & (shown > 0) & dos_steps(r, nm, ['sdtitle', 'sdchars', dos]))
    # lane 5.R: the shipped default save (SAVE01) loaded from the title menu, then a step (the launcher's first run)
    r = scenario('load1', [('CODE.2', 'sdl/load1.txt', load_files)], None, verbose, h, cfg)
    res.append(bool(r and r[0]) & dos_steps(r, 'load1', ['ldtitle']))
    # the same with the CD at D: in INFO.DAT, as an installation from a PC whose CD drive was D: (the owner's): the letter
    # this layer gives the game directory (src/platform/host/dosfs.c pf_dosfs_mount)
    r = scenario('load1d', [('CODE.2', 'sdl/load1.txt', load_files)], None, verbose, h, cfg, cd='D')
    res.append(bool(r and r[0]) & dos_steps(r, 'load1d', ['ldtitle']))
    # lane 5.R: saving in one start of the program and loading in the next (the same game directory, a new process):
    # the quick save, then the quick load.  Lane 5.V: the same with a numbered slot - the game menu's SAVE, the second
    # slot, a name typed (the click on the slot starts the name editor while the button is still down: the fake mouse and
    # the script let it go when the program waits for a key, src/platform/fake/mouse_c2.c fk_mouse_release_held), and
    # in the next start the title menu's load of that slot.
    for a, b, fa, fb in (('xqsave1', 'xqload1', 'files=SAVE00/SAVE.DAT', 'files=WORK/SAVE.DAT'),
                         ('slsave1', 'slload1', 'files=SAVE02/SAVE.DAT,SAVE02/LEV022.DAT', load_files)):
        r = scenario(a, title + [('CODE.2', 'sdl/%s.txt' % a, fa)], None, verbose, h, cfg)
        ok = bool(r and r[0]) & dos_steps(r, a, ['sdtitle', 'sdchars', a[:-1]])
        if r:
            r2 = scenario(b, [('CODE.2', 'sdl/%s.txt' % b, fb)], None, verbose, h, cfg, after=r[3])
            ok = ok & bool(r2 and r2[0]) & dos_steps(r2, b, [b[:-1]])
        res.append(ok)
    res.append(dropin(verbose, cfg))            # lane 6.B: the program in a copy of the game folder, started with no arguments
    if 'B1131' in H.fixes.parse(FIXSPEC): res.append(pad_e2e(verbose, cfg))   # lane 6.H: the game pad through SDL
    if 'B1131' in H.fixes.parse(FIXSPEC): res.append(pad2_e2e(verbose, cfg))  # lane 6.J: picking up and a door with A
    if 'B1131' in H.fixes.parse(FIXSPEC): res.append(pad3_e2e(verbose, cfg))  # lane 6.K: the wheels
    if 'B1131' in H.fixes.parse(FIXSPEC): res.append(pad4_e2e(verbose, cfg))  # lane 6.L: the Spells wheel, Cast, a member pick
    if 'B1131' in H.fixes.parse(FIXSPEC): res.append(pad5_e2e(verbose, cfg))  # lane 6.N: the inventory screen
    if 'B1131' in H.fixes.parse(FIXSPEC): res.append(pad6_e2e(verbose, cfg))  # lane 6.O: the game's own screens - a dialogue,
                                                                              # a save and a load, the options / automap / time / a
                                                                              # status screen, a party made in character creation
    if 'B1131' in H.fixes.parse(FIXSPEC): res.append(pad7_e2e(verbose, cfg))  # lane 6.P: the gaps of lane 6.O - held buttons, the
                                                                              # lists, the remaining screens
    if 'B1130' in H.fixes.parse(FIXSPEC): res.append(present_ini(verbose, cfg))   # lane 6.H: RAVENLOFT.INI "present N"
    san = san_report(['chars', 'sdl1', 'walk1', 'inv1', 'save1', 'menu1', 'work1', 'load1', 'load1d', 'xqsave1', 'xqload1', 'slsave1', 'slload1']) if SAN else True
    print('e2e: %s (%d of %d scenarios%s)' % ('PASS' if all(res) and san else 'FAIL', sum(res), len(res), '' if san else '; the sanitizers\' 64-bit classes'))
    return all(res) and san

# ------------------------------------------------------------------ the game pad (lane 6.H, FIX_B1131)
def prog2_symbols():
    """{original name: address} of CODE.2's data in the SDL program (nm; the symbols of CODE.2's data block only - the two
    programs' local names may be equal)"""
    out = subprocess.run(['nm', EXE], capture_output=True, text=True).stdout.split('\n')
    syms = {}
    for l in out:
        w = l.split()
        if len(w) == 3: syms.setdefault(w[2], []).append(int(w[0], 16))
    lo, hi = syms['__pfprog2_data_start'][0], syms['__pfprog2_data_end'][0]
    return {n: next(a for a in v if lo <= a < hi) for n, v in syms.items() if any(lo <= a < hi for a in v)}

CHARS1 = []          # lane 6.U: the e2e scenario chars passed, its CHARS equal to the DOS run of chars1 (e2e)
def chars1_file(name):
    """chars1's CHARS for the pad scenarios: the one the SDL program made in this run's e2e scenario `chars` - its bytes and
    CRC equal to the fake run's and to the DOS run of chars1 (the reference's expected file; dos_steps).  Lane 6.U: before,
    the DOS integration run's own file (build/test/CODE1/run/CHARS1/CHARS, make test T=chars1), a DOS output the lean gate
    does not read"""
    chars = os.path.join(OUT, 'chars', 'run', 'CHARS')
    if not CHARS1 or not os.path.exists(chars):
        print('e2e %s: FAIL (no CHARS of a passing e2e scenario chars in this run: %s)' % (name, os.path.relpath(chars, ROOT))); return None
    return chars

def lockstep_run(name, cfg, script_lines, ini=None, extra_env=None, limit=200, chars_file=True, block=None):
    """lane 6.H: CODE.2 alone in lock step in a fresh copy of the game folder (chars1's CHARS), with a hand-written script and
    optionally a RAVENLOFT.INI; returns (SDL.LOG lines, stderr) or None.  Lane 6.P: chars_file False - no CHARS (the front
    end: the intro and the title menu); block - the launcher block instead of BLOCK"""
    import hostprog as HP
    chars = chars1_file(name)
    if not chars: return None
    d = os.path.join(OUT, name); os.makedirs(d, exist_ok=True)
    sp = os.path.join(d, 'script.txt'); open(sp, 'w').write('\n'.join(script_lines) + '\n')
    run = os.path.join(d, 'run')
    if os.path.exists(run): shutil.rmtree(run)
    shutil.copytree(cfg['GAMEDIR'], run)
    for dp, dn, fn in os.walk(run):
        for f in fn: os.chmod(os.path.join(dp, f), 0o644)
    if chars_file: shutil.copy(chars, os.path.join(run, 'CHARS'))
    elif os.path.exists(os.path.join(run, 'CHARS')): os.remove(os.path.join(run, 'CHARS'))
    if ini: open(os.path.join(run, 'RAVENLOFT.INI'), 'w').write(ini)
    cmd = [EXE, '--game', run, '--lockstep', sp, '--scale', '1', '--only', '2', '--block', block or BLOCK] + (['--cd', HP.cd_root()] if HP.cd_root() else [])
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RAVENLOFT_LIMIT=str(limit), **(extra_env or {}))
    env.pop('RAVENLOFT_PRESENT', None) if not (extra_env and 'RAVENLOFT_PRESENT' in extra_env) else None
    try: p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=limit + 40, env=env)
    except subprocess.TimeoutExpired: print('e2e %s: FAIL (the SDL program did not end)' % name); return None
    log = open(os.path.join(run, 'SDL.LOG')).read().splitlines() if os.path.exists(os.path.join(run, 'SDL.LOG')) else []
    open(os.path.join(d, 'SDL.LOG'), 'w').write('\n'.join(log) + '\n'); open(os.path.join(d, 'STDERR.TXT'), 'w').write(p.stderr)
    return log, p.stderr

def present_ini(verbose, cfg):
    """lane 6.H (with FIX_B1130): RAVENLOFT.INI's "present N" (src/app/sdl/main.c) - CODE.2 in lock step for ten main-loop
    iterations: without the key no frame between the steps (lock step's default), with "present 2" frames are shown, with
    "present 2" and RAVENLOFT_PRESENT=0 in the environment none (the environment wins)"""
    script = ['program 2', 'click 200 160', 'click 200 160', 'frameto 10']
    ok = True
    for what, ini, env, want in (('no key', None, None, False), ('present 2', 'present 2\n', None, True),
                                 ('present 2, environment 0', 'present 2\n', {'RAVENLOFT_PRESENT': '0'}, False)):
        r = lockstep_run('present1', cfg, script, ini, env)
        n = sum(int(x) for x in re.findall(r'presented (\d+) frames', r[1])) if r else -1
        good = r is not None and (n > 0) == want and any(l.startswith('exit CODE.2 61') for l in r[0])
        ok &= good
        print('e2e present1 %-26s %s  %d frames between the steps' % (what, 'ok  ' if good else 'FAIL', n))
    print('e2e present1: %s' % ('PASS' if ok else 'FAIL'))
    return ok

# lane 6.S: the overlay's frames in the pictures a window shows (src/platform/sdl/script.c `wshot`: the window's own drawing
# into a texture of its size, read back).  A frame lies just outside what it frames - a column left and right, two rows above
# and below (include/padui.h PADOVL_ROUND) - drawn a picture column thick (src/platform/sdl/sdl.c): its inside is the entry.
WSHOT_SIZES = ('1280x800', '640x400')        # the scenarios' `wshot` lines: the default window (scale 2) and scale 1
def wshot_env(name):
    d = os.path.join(OUT, name, 'shots')
    if os.path.exists(d): shutil.rmtree(d)   # no picture of an earlier run
    os.makedirs(d)
    return {'RAVENLOFT_WSHOT_DIR': d}
def wshot_frame(name, label, log, entry):
    """the frame of shot `label` (the log's `wshot LABEL item` lines: its first highlight frame) against the entry (row, col, h,
    w of the picture, read off the game's picture by hand): the frame's rectangle is the entry's PADOVL_ROUND (the game's
    side), and at each window size the highlight colour's pixels round it form exactly the frame of pf_overlay_to_window's
    rectangle (cut to the picture: the band beyond its edge not drawn), a band of the window's columns per picture column
    (at least 2), its inside meeting the entry's window rectangle within a pixel on each side (the platform's side).
    Returns (ok, detail)."""
    import ovlshot as O
    fr = next((it for it in O.log_items('\n'.join(log)).get(label, []) if it['kind'] == 1 and it['colour'] == 0), None)
    if not fr: return False, 'no frame in shot %s' % label
    want = (entry[1] - 1, entry[0] - 2, entry[3] + 2, entry[2] + 4)
    got = (fr['col'], fr['row'], fr['w'], fr['h'])
    if got != want: return False, 'the frame %s, not %s round the entry %s' % (got, want, entry)
    out = []
    for sz in WSHOT_SIZES:
        f = os.path.join(OUT, name, 'shots', '%s-%s.bmp' % (label, sz))
        if not os.path.exists(f): return False, 'no window shot %s' % os.path.basename(f)
        img = O.bmp_read(f); W, H = map(int, sz.split('x')); v = O.view_for(W, H, False)
        r0, c0, r1, c1 = O.clip(fr)
        x0, y0 = O.to_window(c0, r0, v); x1, y1 = O.to_window(c1, r1, v)
        wx0, wy0 = O.to_window(fr['col'], fr['row'], v); wx1, wy1 = O.to_window(fr['col'] + fr['w'], fr['row'] + fr['h'], v)
        bb = O.window_frame(img, (x0, y0, x1, y1), O.HIGHLIGHT)
        t = max(v[2] // 320, 2)
        ex0, ey0 = O.to_window(entry[1], entry[0], v); ex1, ey1 = O.to_window(entry[1] + entry[3], entry[0] + entry[2], v)
        px = lambda x, y: tuple(img[2][y][3 * x:3 * x + 3])
        my = (max(y0, wy0 + t) + min(y1, wy1 - t)) // 2; mx = (max(x0, wx0 + t) + min(x1, wx1 - t)) // 2
        band = all(px(x, my) == O.HIGHLIGHT for x in range(max(wx0, x0), wx0 + t)) and px(wx0 + t, my) != O.HIGHLIGHT \
            and all(px(mx, y) == O.HIGHLIGHT for y in range(max(wy1 - t, y0), min(wy1, y1))) and px(mx, wy1 - t - 1) != O.HIGHLIGHT \
            and px(mx, wy0 + t) != O.HIGHLIGHT          # (a frame cut at the picture's top: no band inside, over the entry)
        inner = (wx0 + t, wy0 + t, wx1 - t, wy1 - t)
        meets = all(abs(a - b) <= 1 for a, b in zip(inner, (ex0, ey0, ex1, ey1)))
        good = bb == (x0, y0, x1, y1) and band and meets
        out.append('%s %s' % (sz, 'ok' if good else 'drawn %s want %s, band %s, inside %s entry %s' % (bb, (x0, y0, x1, y1), band, inner, (ex0, ey0, ex1, ey1))))
        if not good: return False, '; '.join(out)
    return True, 'frame %s round the entry %s; %s' % (got, entry, ', '.join(out))

def pad_e2e(verbose, cfg):
    """lane 6.H (FIX_B1131): the SDL program in lock step with a virtual game pad attached through SDL's virtual joystick
    API (script.c `pad`; sdl.c: only a virtual pad counts in lock step) - CODE.2 with chars1's CHARS, the start-up clicks,
    then tests/sdl/pad1.txt: the left stick up (walk), the right stick right (turn), a monster of the level put one cell
    ahead (script `poke`) and X held (Attack, the default button).  The script's symbols (@name, names/CODE2.csv) are resolved
    to the program's addresses; the log's `peek` lines give the party's pose and records: the party walked ahead (its
    position along the facing grew, the facing kept), turned right (90 degrees in nine steps), and the Attack set the
    front members' hand cooldowns and hurt the monster.  Not compared with a fake or DOS run (they have no pad)."""
    import csv
    name = 'pad1'
    chars = chars1_file(name)
    if not chars: return False
    orig = {r['new']: r['original'] for r in csv.DictReader(open(P('names', 'CODE2.csv'), newline='')) if r['new']}
    syms = prog2_symbols()
    def resolve(m):
        n, off = m.group(1), int(m.group(2) or '0', 0)
        return '%x' % (syms[orig.get(n, n)] + off)
    lines = [l if l.startswith('#') else re.sub(r'@(\w+)(?:\+(0x[0-9a-fA-F]+|\d+))?', resolve, l) for l in open(P('tests', 'sdl', 'pad1.txt')).read().splitlines()]
    d = os.path.join(OUT, name); os.makedirs(d, exist_ok=True)
    sp = os.path.join(d, 'script.txt'); open(sp, 'w').write('\n'.join(lines) + '\n')
    run = os.path.join(d, 'run')
    if os.path.exists(run): shutil.rmtree(run)
    shutil.copytree(cfg['GAMEDIR'], run)
    for dp, dn, fn in os.walk(run):
        for f in fn: os.chmod(os.path.join(dp, f), 0o644)
    shutil.copy(chars, os.path.join(run, 'CHARS'))
    import hostprog as HP
    cmd = [EXE, '--game', run, '--lockstep', sp, '--scale', '1', '--only', '2', '--block', BLOCK] + (['--cd', HP.cd_root()] if HP.cd_root() else [])
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RAVENLOFT_LIMIT='200')
    t0 = time.time()
    try: p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=240, env=env)
    except subprocess.TimeoutExpired: print('e2e pad1: FAIL (the SDL program did not end in 240 s)'); return False
    log = open(os.path.join(run, 'SDL.LOG')).read().splitlines() if os.path.exists(os.path.join(run, 'SDL.LOG')) else []
    open(os.path.join(d, 'SDL.LOG'), 'w').write('\n'.join(log) + '\n'); open(os.path.join(d, 'STDERR.TXT'), 'w').write(p.stderr)
    peek = {}
    for l in log:
        m = re.match(r'peek (\S+) frame \d+: (.*)$', l)
        if m: peek[m.group(1)] = bytes(int(x, 16) for x in m.group(2).split())
    def i32(k, o=0): return struct.unpack_from('<i', peek[k], o)[0] if k in peek and len(peek[k]) >= o + 4 else None
    def i16(k, o): return struct.unpack_from('<h', peek[k], o)[0] if k in peek and len(peek[k]) >= o + 2 else None
    ok = True
    def check(what, good, detail):
        nonlocal ok
        ok &= bool(good)
        print('e2e pad1 %-9s %s  %s' % (what, 'ok  ' if good else 'FAIL', detail))
    x0, y0, f0 = i32('start.pos'), i32('start.pos', 4), i32('start.facing')
    x1, y1, f1 = i32('walked.pos'), i32('walked.pos', 4), i32('walked.facing')
    f2 = i32('turned.facing')
    check('start', None not in (x0, y0, f0), 'the start pose %s' % ((x0, y0, f0),))
    if None not in (x0, y0, f0, x1, y1, f1):
        import math
        ahead = (y1 - y0) * math.cos(math.radians(f0)) - (x1 - x0) * math.sin(math.radians(f0))   # move_step_vector's axes
        check('walk', ahead > 0x8000 and f1 == f0, 'moved %+d %+d (%.2f cells ahead), facing %d -> %d' % (x1 - x0, y1 - y0, ahead / 65536.0, f0, f1))
    else: check('walk', False, 'no pose after the walk')
    check('turn', f1 is not None and f2 is not None and (f1 - f2) % 360 == 90, 'facing %s -> %s (9 steps right at full deflection: 90 degrees)' % (f1, f2))
    c0 = [i32('cool%d.before' % (k // 2), 4 * (k % 2)) for k in range(4)]   # the hand cooldowns of members 0 and 1
    c1 = [i32('cool%d.after' % (k // 2), 4 * (k % 2)) for k in range(4)]
    hp0, hp1, b1 = i16('monster.before', 0x12), i16('monster.after', 0x12), (peek.get('monster.after') or b'\0' * 12)[0xb]
    check('attack', c0 == [0, 0, 0, 0] and None not in c1 and any(c1), "the front members' hand cooldowns %s -> %s" % (c0, c1))
    check('hurt', hp0 is not None and hp1 is not None and (hp1 < hp0 or b1 & 2), 'the monster hp %s -> %s%s' % (hp0, hp1, ' (dead)' if b1 & 2 else ''))
    check('exit', any(l.startswith('exit CODE.2 61') for l in log), 'the script ran to its end (exit 61)')
    print('e2e pad1: %s (the SDL program %.0f s)' % ('PASS' if ok else 'FAIL', time.time() - t0))
    if not ok and p.stderr.strip(): print('  stderr: ' + p.stderr.strip()[-500:])
    return ok

def pad2_e2e(verbose, cfg):
    """lane 6.J (FIX_B1131): A through the SDL program with the virtual pad (as pad1) - tests/sdl/pad2.txt on the start
    level: a potion poked two cells ahead, A held opens the chooser (the overlay: two frames, two marks), released
    without a direction it cancels (the potion stays, no overlay), A tapped picks it up into a member's pack (no floor
    item, the cursor empty, "... takes POTION OF HEALING" on the message line); tests/sdl/pad2door.txt on level 1 (the
    program's developer start-up through the environment) in front of a door that reacts: A moves the door, the party
    stays.  Lane 6.Q: pad2.txt twice - the default setting (no focus marker drawn: none counted) and RAVENLOFT.INI's
    "pad-marker 1" (markers drawn, the picture with the potion in focus not the default run's); both runs pass every
    check above (A acts on the same potion with the marker or without it).  Lane 6.R: the game's pad-aim (g_pad_aim) is
    the default 28 in the first run and RAVENLOFT.INI's "pad-aim 40" in the second (the setting's way from the file to
    the game)."""
    import csv
    orig = {r['new']: r['original'] for r in csv.DictReader(open(P('names', 'CODE2.csv'), newline='')) if r['new']}
    syms = prog2_symbols()
    def resolve(m): return '%x' % (syms[orig.get(m.group(1), m.group(1))] + int(m.group(2) or '0', 0))
    def lines(f): return [l if l.startswith('#') else re.sub(r'@(\w+)(?:\+(0x[0-9a-fA-F]+|\d+))?', resolve, l) for l in open(P('tests', 'sdl', f)).read().splitlines()]
    t0 = time.time(); ok = True
    def check(what, good, detail):
        nonlocal ok
        ok &= bool(good)
        print('e2e pad2 %-10s %s  %s' % (what, 'ok  ' if good else 'FAIL', detail))
    def peeks(log):
        d = {}
        for l in log:
            m = re.match(r'peek (\S+) frame \d+: (.*)$', l)
            if m: d[m.group(1)] = bytes(int(x, 16) for x in m.group(2).split())
        return d
    shown = {}
    for tag, ini in (('', None), (' m1', 'pad-marker 1\npad-aim 40\n')):     # lane 6.Q: the default (no marker), then pad-marker 1; lane 6.R: pad-aim 40
        r = lockstep_run('pad2' + tag.strip(), cfg, lines('pad2.txt'), ini=ini)
        log = r[0] if r else []
        pk = peeks(log)
        def ovl(label): return [l for l in log if l.startswith('overlay %s item' % label)], [int(m.group(1)) for l in log for m in [re.match(r'overlay %s frame \d+: (\d+) items' % label, l)] if m]
        items, n = ovl('chooser')
        check('chooser' + tag, n == [6] and sum(' kind 1 ' in l for l in items) == 2 and sum(' kind 3 ' in l for l in items) == 2 and sum(' kind 2 glyph 0 colour 2 ' in l for l in items) == 2
              and pk.get('items.chooser') == b'\x01\x00',
              '%s overlay items (2 frames, 2 marks on their dark backdrops expected), the potion %s' % (n, 'on the floor' if pk.get('items.chooser') == b'\x01\x00' else 'gone'))
        items, n = ovl('closed')
        check('cancel' + tag, n == [0] and pk.get('items.cancelled') == b'\x01\x00', '%s overlay items after the release, the potion %s' % (n, 'on the floor' if pk.get('items.cancelled') == b'\x01\x00' else 'gone'))
        inv0 = struct.unpack('<21h', pk['inv.before']) if len(pk.get('inv.before', b'')) == 42 else None
        inv1 = struct.unpack('<21h', pk['inv.after']) if len(pk.get('inv.after', b'')) == 42 else None
        took = inv0 is not None and inv1 is not None and [k for k in range(12) if inv0[k] != inv1[k]] == [inv0.index(-1)] and inv1[inv0.index(-1)] == 0x3f
        msg = pk.get('message', b'').split(b'\0')[0].decode('latin-1')
        check('pick up' + tag, took and pk.get('items.after') == b'\x00\x00' and pk.get('cursor', b'')[4:6] == b'\xff\xff' and msg.endswith(' takes POTION OF HEALING'),
              'the pack %s -> %s, floor items %s, message "%s"' % (inv0[:12] if inv0 else None, inv1[:12] if inv1 else None, pk.get('items.after'), msg))
        marks = struct.unpack('<I', pk['marks'])[0] if len(pk.get('marks', b'')) == 4 else None
        shown[tag] = next((l.split(' shown ', 1)[1] for l in log if l.startswith('focus shown ')), None)
        check('marker' + tag, marks is not None and (marks > 0 if ini else marks == 0) and shown[tag] is not None and (not ini or shown[tag] != shown['']),
              '%s focus markers drawn (%s expected), the picture in focus %s' % (marks, 'some' if ini else 'none', shown[tag] if not ini else
                                                                              ('not the default run\'s' if shown[tag] != shown[''] else 'the default run\'s')))
        aim = struct.unpack('<i', pk['aim'])[0] if len(pk.get('aim', b'')) == 4 else None
        check('aim' + tag, aim == (40 if ini else 28), 'the game\'s pad-aim %s (%d expected)' % (aim, 40 if ini else 28))   # lane 6.R
        check('exit 1' + tag, any(l.startswith('exit CODE.2 61') for l in log), 'the script ran to its end (exit 61)')
    r = lockstep_run('pad2door', cfg, lines('pad2door.txt'), extra_env={'ALSIU': '1', 'KHSSDKJ': '10', 'CANLW': '24', 'SEPVON': '180'})
    log = r[0] if r else []
    pk = peeks(log)
    check('door', pk.get('doors.before') == b'\x00' and pk.get('doors.after') == b'\x01' and pk.get('pos.after') == pk.get('start.pos') and 'start.pos' in pk,
          'doors moving %s -> %s, the party at %s -> %s' % (pk.get('doors.before'), pk.get('doors.after'), pk.get('start.pos', b'').hex(), pk.get('pos.after', b'').hex()))
    check('exit 2', any(l.startswith('exit CODE.2 61') for l in log), 'the script ran to its end (exit 61)')
    print('e2e pad2: %s (the SDL program %.0f s)' % ('PASS' if ok else 'FAIL', time.time() - t0))
    return ok

def pad3_e2e(verbose, cfg):
    """lane 6.K (FIX_B1131): the wheels through the SDL program with the virtual pad (as pad1, pad2) - tests/sdl/pad3.txt on
    the start level: the first member with a sword and a potion in his pack, hurt; the D-pad opens his Weapons wheel (the
    overlay: the field, the two pictures - sword, empty hand - handed to the platform as 16 x 32 pictures, the line, the
    dots), the world stands while it is open (the game clock), the right stick and the right trigger put the sword into
    the right hand, RB and A use the potion from the pack (hit points up, the slot empty, the hand as before), the wheel
    closes (no overlay).  Lane 6.S: the Items wheel's frame round the pointed picture in the window shots (wshot_frame)."""
    import csv
    orig = {r['new']: r['original'] for r in csv.DictReader(open(P('names', 'CODE2.csv'), newline='')) if r['new']}
    syms = prog2_symbols()
    def resolve(m): return '%x' % (syms[orig.get(m.group(1), m.group(1))] + int(m.group(2) or '0', 0))
    def lines(f): return [l if l.startswith('#') else re.sub(r'@(\w+)(?:\+(0x[0-9a-fA-F]+|\d+))?', resolve, l) for l in open(P('tests', 'sdl', f)).read().splitlines()]
    t0 = time.time(); ok = True
    def check(what, good, detail):
        nonlocal ok
        ok &= bool(good)
        print('e2e pad3 %-10s %s  %s' % (what, 'ok  ' if good else 'FAIL', detail))
    def peeks(log):
        d = {}
        for l in log:
            m = re.match(r'peek (\S+) frame \d+: (.*)$', l)
            if m: d[m.group(1)] = bytes(int(x, 16) for x in m.group(2).split())
        return d
    r = lockstep_run('pad3', cfg, lines('pad3.txt'), extra_env=wshot_env('pad3'))
    log = r[0] if r else []
    pk = peeks(log)
    def ovl(label): return [l for l in log if l.startswith('overlay %s item' % label)], [int(m.group(1)) for l in log for m in [re.match(r'overlay %s frame \d+: (\d+) items' % label, l)] if m]
    def inv(k): return struct.unpack('<21h', pk[k]) if len(pk.get(k, b'')) == 42 else None
    items, n = ovl('weapons')
    imgs = [l for l in items if ' kind 4 ' in l]
    text = [l.split(" text '", 1)[1].rstrip("'") for l in items if ' kind 5 ' in l]
    check('weapons', len(imgs) == 2 and all('image 16x32' in l for l in imgs) and text and text[0].endswith(': WEAPONS'),
          '%s overlay items, pictures %s, text %s' % (n, [l.split(' image ')[-1] for l in imgs], text))
    check('paused', pk.get('clock.open1') is not None and pk.get('clock.open1') == pk.get('clock.open2'), 'the game clock %s .. %s while the wheel is open' % (pk.get('clock.open1', b'').hex(), pk.get('clock.open2', b'').hex()))
    i1 = inv('inv.equipped')
    check('equip', i1 is not None and i1[15] == 0x28 and i1[0] == -1 and i1[2] == 0x3f, 'right hand %s, slot 0 %s, slot 2 %s' % (hex(i1[15]) if i1 else None, i1[0] if i1 else None, hex(i1[2]) if i1 else None))
    items, n = ovl('items')
    text = [l.split(" text '", 1)[1].rstrip("'") for l in items if ' kind 5 ' in l]
    check('items', sum(' kind 4 ' in l for l in items) == 1 and text and text[0].startswith('POTION OF HEALING'), '%s overlay items, text %s' % (n, text))
    check('items frame', *wshot_frame('pad3', 'items', log, (272, 24, 32, 16)))   # lane 6.S: the pointed picture's cell
    i2 = inv('inv.after'); hp = struct.unpack('<h', pk['hp.after'])[0] if len(pk.get('hp.after', b'')) == 2 else None
    items, n = ovl('closed')
    check('use', i2 is not None and i2[2] == -1 and i2[15] == 0x28 and i2[14] == i1[14] and hp is not None and hp > 1 and n == [0],
          'slot 2 %s, hands %s %s, hit points %s, overlay %s after the use' % (i2[2] if i2 else None, i2[14] if i2 else None, i2[15] if i2 else None, hp, n))
    check('exit', any(l.startswith('exit CODE.2 61') for l in log), 'the script ran to its end (exit 61)')
    print('e2e pad3: %s (the SDL program %.0f s)' % ('PASS' if ok else 'FAIL', time.time() - t0))
    return ok

def pad4_e2e(verbose, cfg):
    """lane 6.L (FIX_B1131): the Spells wheel, Cast and a member pick through the SDL program with the virtual pad -
    tests/sdl/pad4.txt on the start level: the first member a priest with Cure Light Wounds and Light, hurt; B held opens
    his Spells wheel, the left stick pushed down once highlights its first line (2026-12-23: the list of full names - the
    overlay: the lines CURE LIGHT WOUNDS, framed, and LIGHT on a dark backdrop, the line above naming the spell and its
    copy on its own backdrop, no picture of a ring), the stick back in the middle and B let go cast Cure Light Wounds,
    whose member pick opens (the portraits' frames and D-pad marks, the line "WHO?") while the world stands (the game
    clock); the D-pad's left picks him: hit points up, the copy spent, no overlay."""
    import csv
    orig = {r['new']: r['original'] for r in csv.DictReader(open(P('names', 'CODE2.csv'), newline='')) if r['new']}
    syms = prog2_symbols()
    def resolve(m): return '%x' % (syms[orig.get(m.group(1), m.group(1))] + int(m.group(2) or '0', 0))
    def lines(f): return [l if l.startswith('#') else re.sub(r'@(\w+)(?:\+(0x[0-9a-fA-F]+|\d+))?', resolve, l) for l in open(P('tests', 'sdl', f)).read().splitlines()]
    t0 = time.time(); ok = True
    def check(what, good, detail):
        nonlocal ok
        ok &= bool(good)
        print('e2e pad4 %-10s %s  %s' % (what, 'ok  ' if good else 'FAIL', detail))
    r = lockstep_run('pad4', cfg, lines('pad4.txt'))
    log = r[0] if r else []
    pk = {}
    for l in log:
        m = re.match(r'peek (\S+) frame \d+: (.*)$', l)
        if m: pk[m.group(1)] = bytes(int(x, 16) for x in m.group(2).split())
    def ovl(label): return [l for l in log if l.startswith('overlay %s item' % label)], [int(m.group(1)) for l in log for m in [re.match(r'overlay %s frame \d+: (\d+) items' % label, l)] if m]
    def texts(items): return [l.split(" text '", 1)[1].rstrip("'") for l in items if ' kind 5 ' in l]
    items, n = ovl('spells')
    t = texts(items)
    framed = [l.split(" text '", 1)[1].rstrip("'") for l in items if ' kind 5 glyph 1 ' in l]
    dimfills = [l for l in items if ' kind 2 glyph 0 colour 2 ' in l]
    first_text = next((k for k, l in enumerate(items) if ' kind 5 ' in l), len(items))
    check('wheel', t.count('CURE LIGHT WOUNDS') == 1 and 'LIGHT' in t and 'CURE LIGHT WOUNDS x1' in t and framed == ['CURE LIGHT WOUNDS']
          and not any(' kind 4 ' in l for l in items) and len(dimfills) == 2 and any(' kind 2 glyph 0 colour 2 ' in l for l in items[:first_text]),
          '%s overlay items, texts %s, framed %s, %d dark backdrops' % (n, t, framed, len(dimfills)))
    items, n = ovl('pick')
    t = texts(items)
    check('pick', sum(' kind 1 ' in l for l in items) >= 2 and sum(' kind 3 ' in l for l in items) >= 2 and any('WHO?' in x for x in t), '%s overlay items, texts %s' % (n, t))
    check('paused', pk.get('clock.pick1') is not None and pk.get('clock.pick1') == pk.get('clock.pick2'), 'the game clock %s .. %s while the pick is open' % (pk.get('clock.pick1', b'').hex(), pk.get('clock.pick2', b'').hex()))
    hp = struct.unpack('<h', pk['hp.after'])[0] if len(pk.get('hp.after', b'')) == 2 else None
    cell = pk.get('cell.after', b'\xff')[0]
    items, n = ovl('closed')
    check('cast', hp is not None and hp > 1 and cell >> 4 == 0 and n == [0], 'hit points %s, the spell cell %02x (copies %d), overlay %s after the pick' % (hp, cell, cell >> 4, n))
    check('exit', any(l.startswith('exit CODE.2 61') for l in log), 'the script ran to its end (exit 61)')
    print('e2e pad4: %s (the SDL program %.0f s)' % ('PASS' if ok else 'FAIL', time.time() - t0))
    return ok

def pad5_e2e(verbose, cfg):
    """lane 6.N (FIX_B1131): the inventory screen through the SDL program with the virtual pad - tests/sdl/pad5.txt on the
    start level: a dagger in the first member's first pack slot, the second empty; Back opens the screen (the script's
    lines run at the pad reads of the screen's own loop: padto); the overlay lies on the screen (every item `screen`), its
    line names the dagger, the game clock stands; A lifts the dagger (the pack slot empty, its picture at the highlight, the
    line "DAGGER > ..."), the D-pad's right and A place it into the second slot; Y marks it a favourite (a star glyph); B
    leaves (no overlay, the 3D view's screen).  Lane 6.S: the frame round the first pack slot in the window shots."""
    import csv
    orig = {r['new']: r['original'] for r in csv.DictReader(open(P('names', 'CODE2.csv'), newline='')) if r['new']}
    syms = prog2_symbols()
    def resolve(m): return '%x' % (syms[orig.get(m.group(1), m.group(1))] + int(m.group(2) or '0', 0))
    def lines(f): return [l if l.startswith('#') else re.sub(r'@(\w+)(?:\+(0x[0-9a-fA-F]+|\d+))?', resolve, l) for l in open(P('tests', 'sdl', f)).read().splitlines()]
    t0 = time.time(); ok = True
    def check(what, good, detail):
        nonlocal ok
        ok &= bool(good)
        print('e2e pad5 %-10s %s  %s' % (what, 'ok  ' if good else 'FAIL', detail))
    r = lockstep_run('pad5', cfg, lines('pad5.txt'), extra_env=wshot_env('pad5'))
    log = r[0] if r else []
    pk = {}
    for l in log:
        m = re.match(r'peek (\S+) frame \d+: (.*)$', l)
        if m: pk[m.group(1)] = bytes(int(x, 16) for x in m.group(2).split())
    def ovl(label): return [l for l in log if l.startswith('overlay %s item' % label)], [int(m.group(1)) for l in log for m in [re.match(r'overlay %s frame \d+: (\d+) items' % label, l)] if m]
    def texts(items): return [l.split(" text '", 1)[1].split("'")[0] for l in items if ' kind 5 ' in l]
    items, n = ovl('inv')
    check('screen', items and all(l.endswith(' screen') for l in items) and 'DAGGER' in texts(items) and any(' kind 1 ' in l for l in items),
          '%s overlay items, texts %s' % (n, texts(items)))
    check('paused', pk.get('clock.a') is not None and pk.get('clock.a') == pk.get('clock.b'), 'the game clock %s .. %s on the screen' % (pk.get('clock.a', b'').hex(), pk.get('clock.b', b'').hex()))
    check('inv frame', *wshot_frame('pad5', 'inv', log, (0x129, 5, 0x20, 0x10)))   # lane 6.S: the first pack slot's black box
    items, n = ovl('lifted')
    t = texts(items)
    check('lift', pk.get('lifted') == b'\xff\xff\xff\xff' and any(' kind 4 ' in l and 'image 16x32' in l for l in items) and any(x.startswith('DAGGER > ') for x in t),
          'pack %s, texts %s, a picture %s' % (pk.get('lifted', b'').hex(), t, any(' kind 4 ' in l for l in items)))
    check('place', pk.get('placed') == b'\xff\xff\x2b\x00', 'pack %s' % pk.get('placed', b'').hex())
    items, n = ovl('fav')
    check('favourite', any(' kind 3 glyph 20 ' in l for l in items), '%s overlay items, a star %s' % (n, any(' glyph 20 ' in l for l in items)))
    items, n = ovl('closed')
    check('leave', n == [0] and pk.get('screen') == b'\x00', 'overlay %s, the screen %s after B' % (n, pk.get('screen', b'').hex()))
    check('exit', any(l.startswith('exit CODE.2 61') for l in log), 'the script ran to its end (exit 61)')
    print('e2e pad5: %s (the SDL program %.0f s)' % ('PASS' if ok else 'FAIL', time.time() - t0))
    return ok

def pad6_e2e(verbose, cfg):
    """lane 6.O (FIX_B1131): the game's own screens with the game pad alone (docs/gamepad.md 9; include/engpad.h) - four
    scenarios in lock step with the virtual pad:
      pad6   tests/sdl/pad6.txt: a whole dialogue - A talks to a person two cells ahead (the dialogue screen), the answers are
             targets (the overlay frames the first, D-pad down the second), A says it (a page of speech: no frame), A turns the
             page (the answers again, the second still framed), B leaves the menu: the dialogue ends, the 3D view is back;
      pad6s  tests/sdl/pad6s.txt: Start opens the menu bar (screen 3, its first entry framed - lane 6.S: in the window shots
             too, wshot_frame), Save, the first slot, its name
             typed on the letter grid (46 overlay items; lane 6.S: the highlighted cell's text framed, no frame item) "AB" and
             Enter (Start): SAVE01 written with that name; the party
             moved; Start, Load, the first slot: the party back where it was saved; B leaves the menu bar;
      pad6m  tests/sdl/pad6m.txt: the options screen's step movement toggled by A (0 -> 1), LT opens the automap (screen 4)
             and B leaves it, RT shows the time of day (the message line), Back and the D-pad reach the inventory's load icon
             (the line "LOAD"), A opens its screen (a wait that reads the pad), B ends it (the inventory again), B leaves;
      pad6b  tests/sdl/pad6b.txt: a cleric's spell memorisation screen - [+] of the first spell by A (count 1 -> 2, the same as
             its twin pad6bm by the mouse's clicks), Y marks the spell a favourite (its bit, a star), B "done", B the menu bar;
      pad6d  tests/sdl/pad6d.txt: a letter used from the Items wheel (Y held, the right stick, Y let go): the document's wait
             reads the pad, A ends it, the letter back in its slot;
      pad6p  tests/sdl/pad6p.txt: level 1 by the developer start-up before a picture on a wall: A looks at it (the picture
             screen, g_ui_screen 2), A ends its wait (the 3D view);
      pad6c  tests/sdl/pad6c.txt: CODE.1 without CHARS - two members made with the pad alone (cards, the names on the letter
             grid); B on the foot card leaves character creation: exit 0a and CHARS written (two records named "AB")."""
    import csv
    orig = {r['new']: r['original'] for r in csv.DictReader(open(P('names', 'CODE2.csv'), newline='')) if r['new']}
    syms = prog2_symbols()
    def resolve(m): return '%x' % (syms[orig.get(m.group(1), m.group(1))] + int(m.group(2) or '0', 0))
    def lines(f): return [l if l.startswith('#') else re.sub(r'@(\w+)(?:\+(0x[0-9a-fA-F]+|\d+))?', resolve, l) for l in open(P('tests', 'sdl', f)).read().splitlines()]
    t0 = time.time(); ok = True
    def check(what, good, detail):
        nonlocal ok
        ok &= bool(good)
        print('e2e pad6 %-10s %s  %s' % (what, 'ok  ' if good else 'FAIL', detail))
    def parse(log):
        pk, ov = {}, {}
        for l in log:
            m = re.match(r'peek (\S+) frame \d+: (.*)$', l)
            if m: pk[m.group(1)] = bytes(int(x, 16) for x in m.group(2).split())
            m = re.match(r'overlay (\S+) frame \d+: (\d+) items', l)
            if m: ov[m.group(1)] = [int(m.group(2))]
            m = re.match(r'overlay (\S+) item \d+: (.*)$', l)
            if m: ov.setdefault(m.group(1), [0]).append(m.group(2))
        return pk, ov
    def exited(log, prog, code): return any(l.startswith('exit CODE.%d %s' % (prog, code)) for l in log)
    # pad6: the dialogue
    r = lockstep_run('pad6', cfg, lines('pad6.txt'))
    log = r[0] if r else []
    pk, ov = parse(log)
    a1, a2, back = ov.get('answers', [0]), ov.get('answer2', [0]), ov.get('back', [0])
    check('talk', pk.get('talk') == b'\x02' and a1[0] == 1 and ' at 22 219 size 274 25 ' in a1[1], 'screen %s, the answers\' frame %s' % (pk.get('talk', b'').hex(), a1[1:]))
    check('answer', a2[0] == 1 and ' at 22 241 size 258 25 ' in a2[1], 'D-pad down: %s' % a2[1:])
    check('speech', ov.get('speech', [None])[0] == 0 and pk.get('speech') == b'\x02', 'a page of speech: %s items, screen %s' % (ov.get('speech', [None])[0], pk.get('speech', b'').hex()))
    check('page', back[0] == 1 and ' at 22 241 ' in back[1], 'the page turned: the answers, the second framed %s' % back[1:])
    check('end', pk.get('end') == b'\x00' and ov.get('end', [None])[0] == 0 and exited(log, 2, '61'), 'B: screen %s, overlay %s, the script ran to its end' % (pk.get('end', b'').hex(), ov.get('end', [None])[0]))
    # pad6s: save and load
    r = lockstep_run('pad6s', cfg, lines('pad6s.txt'), extra_env=wshot_env('pad6s'))
    log = r[0] if r else []
    pk, ov = parse(log)
    sav = os.path.join(OUT, 'pad6s', 'run', 'SAVE01', 'SAVE.DAT')
    name = open(sav, 'rb').read()[:3] if os.path.exists(sav) else b''
    check('menu bar', pk.get('bar') == b'\x03' and ov.get('bar', [0])[0] == 1, 'Start: screen %s, overlay %s' % (pk.get('bar', b'').hex(), ov.get('bar')))
    check('bar frame', *wshot_frame('pad6s', 'bar', log, (1, 1, 61, 38)))   # lane 6.S: REST's button inside its dark outline
    check('grid', ov.get('grid', [0])[0] == 46 and any("text 'A TYPE" in x for x in ov.get('grid', [0])[1:]) and any(x.startswith("kind 5 glyph 1 ") and "text 'A'" in x for x in ov.get('grid', [0])[1:]),
          'the letter grid: %s items, the first cell framed' % ov.get('grid', [0])[0])
    sl, ls = ov.get('slots', [0, '']), ov.get('lslots', [0, ''])     # lane 6.S: the slot's frame round its button and its name
    check('slot frame', sl[0] == 1 and ' at 19 19 size 244 29 ' in sl[1] and ls[0] == 1 and ' at 19 19 size 90 29 ' in ls[1],
          'the first slot named QUICK START ...: %s; named AB: %s' % (sl[1:], ls[1:]))
    check('saved', name == b'AB\x00', 'SAVE01 named %r' % name)
    check('loaded', pk.get('pos.saved') is not None and pk.get('pos.loaded') == pk.get('pos.saved') and pk.get('pos.moved') != pk.get('pos.saved'),
          'the party %s, moved %s, loaded %s' % (pk.get('pos.saved', b'').hex(), pk.get('pos.moved', b'').hex(), pk.get('pos.loaded', b'').hex()))
    check('closed', pk.get('end') == b'\x00' and exited(log, 2, '61'), 'B: screen %s' % pk.get('end', b'').hex())
    # pad6m: options, automap, time, a status screen
    r = lockstep_run('pad6m', cfg, lines('pad6m.txt'))
    log = r[0] if r else []
    pk, ov = parse(log)
    check('options', pk.get('step.before') == b'\x00' and pk.get('step.after') == b'\x01', 'step movement %s -> %s' % (pk.get('step.before', b'').hex(), pk.get('step.after', b'').hex()))
    check('automap', pk.get('automap') == b'\x04' and pk.get('view2') == b'\x00', 'LT: screen %s, B: %s' % (pk.get('automap', b'').hex(), pk.get('view2', b'').hex()))
    check('time', b'It is currently' in pk.get('time', b''), 'RT: %r' % pk.get('time', b'')[:40])
    check('icon', any("text 'LOAD'" in x for x in ov.get('icon', [0])[1:]) and pk.get('waiting', b'')[:1] == b'\x01' and pk.get('waited', b'')[:1] == b'\x00'
          and pk.get('inv') == b'\x01', 'the load icon, its wait read the pad %s, B ended it %s, the inventory %s' % (pk.get('waiting', b'').hex(), pk.get('waited', b'').hex(), pk.get('inv', b'').hex()))
    check('left', pk.get('end') == b'\x00' and exited(log, 2, '61'), 'B: screen %s' % pk.get('end', b'').hex())
    # pad6b / pad6bm: the spell memorisation screen, the pad against the mouse's clicks
    r = lockstep_run('pad6b', cfg, lines('pad6b.txt'))
    log = r[0] if r else []
    pk, ov = parse(log)
    r2 = lockstep_run('pad6bm', cfg, lines('pad6bm.txt'), limit=30)
    pk2 = parse(r2[0] if r2 else [])[0]
    check('spellbook', pk.get('cell') == b'\x02' and pk.get('cell') == pk2.get('cell') and ov.get('book', [0])[0] == 1,
          'the memorised count by the pad %s, by the mouse %s' % (pk.get('cell', b'').hex(), pk2.get('cell', b'').hex()))
    check('favourite', pk.get('fav', b'')[10:11] == b'\x01' and any('kind 3 glyph 20 ' in x for x in ov.get('fav', [0])[1:]) and pk.get('end') == b'\x00'
          and exited(log, 2, '61'), 'Y: the spell favourites %s, the star %s' % (pk.get('fav', b'').hex(), any(' glyph 20 ' in x for x in ov.get('fav', [0])[1:])))
    # pad6d: a document from the Items wheel
    r = lockstep_run('pad6d', cfg, lines('pad6d.txt'))
    log = r[0] if r else []
    pk, ov = parse(log)
    check('document', ov.get('wheel', [0])[0] > 0 and pk.get('reading', b'')[:1] == b'\x01' and pk.get('read', b'')[:1] == b'\x00' and pk.get('slot') == b'\x8c\x00'
          and pk.get('end') == b'\x00' and exited(log, 2, '61'), 'the Items wheel %s items, the document waited %s, A ended it %s, the letter back %s' % (
          ov.get('wheel', [0])[0], pk.get('reading', b'').hex(), pk.get('read', b'').hex(), pk.get('slot', b'').hex()))
    # pad6p: A on a picture (level 1 by the developer start-up)
    r = lockstep_run('pad6p', cfg, lines('pad6p.txt'), extra_env={'ALSIU': '1', 'KHSSDKJ': '14', 'CANLW': '28', 'SEPVON': '270'})
    pk = parse(r[0] if r else [])[0]
    check('picture', pk.get('pic') == b'\x02' and pk.get('after') == b'\x00', 'A: screen %s, A again: %s' % (pk.get('pic', b'').hex(), pk.get('after', b'').hex()))
    # pad6c: character creation (CODE.1 alone, no CHARS)
    import hostprog as HP
    d = os.path.join(OUT, 'pad6c'); os.makedirs(d, exist_ok=True)
    sp = os.path.join(d, 'script.txt'); open(sp, 'w').write('\n'.join(lines('pad6c.txt')) + '\n')
    run = os.path.join(d, 'run')
    if os.path.exists(run): shutil.rmtree(run)
    shutil.copytree(cfg['GAMEDIR'], run)
    for dp, dn, fn in os.walk(run):
        for f in fn: os.chmod(os.path.join(dp, f), 0o644)
    if os.path.exists(os.path.join(run, 'CHARS')): os.remove(os.path.join(run, 'CHARS'))
    cmd = [EXE, '--game', run, '--lockstep', sp, '--scale', '1', '--only', '1'] + (['--cd', HP.cd_root()] if HP.cd_root() else [])
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RAVENLOFT_LIMIT='200')
    try: p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=240, env=env); err = p.stderr
    except subprocess.TimeoutExpired: err = 'timeout'
    log = open(os.path.join(run, 'SDL.LOG')).read().splitlines() if os.path.exists(os.path.join(run, 'SDL.LOG')) else []
    open(os.path.join(d, 'SDL.LOG'), 'w').write('\n'.join(log) + '\n'); open(os.path.join(d, 'STDERR.TXT'), 'w').write(err)
    chars = open(os.path.join(run, 'CHARS'), 'rb').read() if os.path.exists(os.path.join(run, 'CHARS')) else b''
    check('party', exited(log, 1, '0a') and len(chars) >= 2 * 0x248 and chars[:3] == b'AB\x00' and chars[0x248:0x24b] == b'AB\x00',
          'exit %s, CHARS %d bytes, names %r %r' % ([l for l in log if l.startswith('exit')], len(chars), chars[:3], chars[0x248:0x24b]))
    print('e2e pad6: %s (the SDL program %.0f s)' % ('PASS' if ok else 'FAIL', time.time() - t0))
    return ok

def pad7_lines(f, block_symbols=True):
    """lane 6.P: a scenario of tests/sdl with `tap K [N]` expanded (button K down for 3 pad reads, then up and N reads - default
    8, 0: none) and @name resolved as pad6_e2e does"""
    import csv
    orig = {r['new']: r['original'] for r in csv.DictReader(open(P('names', 'CODE2.csv'), newline='')) if r['new']}
    syms = prog2_symbols()
    def resolve(m): return '%x' % (syms[orig.get(m.group(1), m.group(1))] + int(m.group(2) or '0', 0))
    out = []
    for l in open(P('tests', 'sdl', f)).read().splitlines():
        w = l.split()
        if w[:1] == ['tap']:
            n = w[2] if len(w) > 2 else '8'
            out += ['pad button %s 1' % w[1], 'padby 3', 'pad button %s 0' % w[1]] + (['padby %s' % n] if n != '0' else [])
        else: out.append(l if l.startswith('#') else re.sub(r'@(\w+)(?:\+(0x[0-9a-fA-F]+|\d+))?', resolve, l))
    return out

def pad7_e2e(verbose, cfg):
    """lane 6.P (FIX_B1131): the gaps lane 6.O left - scenarios in lock step with the virtual pad (tests/sdl/pad7*.txt):
      pad7c  a button held when a screen ends does not act in the 3D view: B that closed the automap is not a Cast (no Spells
             wheel), Start held from the automap does not open the menu bar, LT held from the menu bar does not open the
             automap, RT held from the menu bar does not show the time (a press in the view does)
      pad7l  the options screen (a vertical list): right and left move nothing
      pad7r  the rest ended by B (against pad7rk: the mouse's clicks and the Esc key - the time rested, the party's records), a
             second rest ended by Start
      pad7q  the quit prompt: B no, A yes (exit 1)
      pad7g  the game over's wait ended by A (against pad7gm: by the click; exit 0c)
      pad7e  the ending item used, its film skipped by B (X does not), the credits ended by A (exit 0)
      pad7i  the intro skipped by B (no CHARS, the first start), the title menu's quit by A (exit 0); pad7is: by Start, character
             creation (exit 0a)
      pad7m  the magnifying glass: the D-pad moves the lens (8 rows / 4 columns a step), A ends it
      pad7a  the automap's add mode (a free point, the letter grid), the note saved, deleted in the delete mode, loaded again
             (against pad7am: the note made by the mouse's click and the keys); pad7an: a note one narrow character wide
             deleted
      pad7x  the mouse on the options screen next to an idle pad: its clicks act where it points, the cursor is drawn"""
    t0 = time.time(); ok = True
    def check(what, good, detail):
        nonlocal ok
        ok &= bool(good)
        print('e2e pad7 %-10s %s  %s' % (what, 'ok  ' if good else 'FAIL', detail))
    def parse(log):
        pk, ov = {}, {}
        for l in log:
            m = re.match(r'peek (\S+) frame \d+: (.*)$', l)
            if m: pk[m.group(1)] = bytes(int(x, 16) for x in m.group(2).split())
            m = re.match(r'overlay (\S+) frame \d+: (\d+) items', l)
            if m: ov[m.group(1)] = [int(m.group(2))]
            m = re.match(r'overlay (\S+) item \d+: (.*)$', l)
            if m: ov.setdefault(m.group(1), [0]).append(m.group(2))
        return pk, ov
    def exited(log, prog, code): return any(l.startswith('exit CODE.%d %s' % (prog, code)) for l in log)
    # pad7c: the buttons held when a screen ends
    r = lockstep_run('pad7c', cfg, pad7_lines('pad7c.txt'))
    log = r[0] if r else []
    pk, ov = parse(log)
    check('c1 B', pk.get('c1.automap') == b'\x04' and pk.get('c1.held') == b'\x00' and ov.get('c1.held', [None])[0] == 0 and ov.get('c1.after', [None])[0] == 0,
          'LT: screen %s; B held after the automap: screen %s, overlay %s items, at its release %s' % (pk.get('c1.automap', b'').hex(), pk.get('c1.held', b'').hex(),
          ov.get('c1.held', [None])[0], ov.get('c1.after', [None])[0]))
    check('c2 Start', pk.get('c2.automap') == b'\x04' and pk.get('c2.held') == b'\x00' and pk.get('c2.req') == b'\x00\x00' and pk.get('c2.after') == b'\x00',
          'Start held from the automap: screen %s, menu request %s, after %s' % (pk.get('c2.held', b'').hex(), pk.get('c2.req', b'').hex(), pk.get('c2.after', b'').hex()))
    check('c3 LT', pk.get('c3.bar') == b'\x03' and pk.get('c3.held') == b'\x00' and pk.get('c3.after') == b'\x00',
          'LT held from the menu bar: screen %s, after %s' % (pk.get('c3.held', b'').hex(), pk.get('c3.after', b'').hex()))
    check('c4 RT', pk.get('c4.bar') == b'\x03' and pk.get('c4.held') == b'\x00' and pk.get('c4.time', b'?')[:1] == b'\x00'
          and pk.get('c4.again', b'\x00')[:1] != b'\x00' and exited(log, 2, '61'), 'RT held from the menu bar: screen %s, the message line %s; RT pressed again: %s' % (
          pk.get('c4.held', b'').hex(), 'empty' if pk.get('c4.time', b'?')[:1] == b'\x00' else 'a line', 'a line' if pk.get('c4.again', b'\x00')[:1] != b'\x00' else 'empty'))
    # pad7l: the options screen, a vertical list - right and left move nothing
    r = lockstep_run('pad7l', cfg, pad7_lines('pad7l.txt'))
    log = r[0] if r else []
    pk, ov = parse(log)
    f0, f1, fr, fl = (ov.get(k, [0])[1:] for k in ('l.first', 'l.row1', 'l.right', 'l.left'))
    check('list', f1 and f0 != f1 and fr == f1 and fl == f1 and pk.get('l.end') == b'\x00' and exited(log, 2, '61'),
          'down %s, right %s, left %s' % (f1, 'kept' if fr == f1 else fr, 'kept' if fl == f1 else fl))
    check('slider', f0 and ' at 119 13 size 140 29 ' in f0[0] and ' at 119 43 size 50 29 ' in (f1 or [''])[0],
          'lane 6.S: the first row\'s frame round the slider\'s track %s, the second\'s round the check box %s' % (f0, f1))
    # pad7r / pad7rk: the rest ended by B (against the Esc key), a second one by Start
    r = lockstep_run('pad7r', cfg, pad7_lines('pad7r.txt'))
    log = r[0] if r else []
    pk, ov = parse(log)
    r2 = lockstep_run('pad7rk', cfg, pad7_lines('pad7rk.txt'), limit=40)
    pk2 = parse(r2[0] if r2 else [])[0]
    d1 = int.from_bytes(pk.get('r1.clock', b'\0'), 'little') - int.from_bytes(pk.get('r.start', b'\0'), 'little')
    d2 = int.from_bytes(pk.get('r2.clock', b'\0'), 'little') - int.from_bytes(pk.get('r1.clock', b'\0'), 'little')
    check('rest B', pk.get('r.bar') == b'\x03' and d1 > 0 and pk.get('r1.msg') and pk.get('r1.msg') == pk2.get('r1.msg') and pk.get('r1.party') == pk2.get('r1.party')
          and pk.get('r1.bar') == b'\x03', 'B: %d ticks rested, the message %s the twin\'s, the party\'s records %s' % (d1, 'equal to' if pk.get('r1.msg') == pk2.get('r1.msg') else 'unlike',
          'equal' if pk.get('r1.party') == pk2.get('r1.party') else 'unlike'))
    check('rest Start', 0 < d2 < d1 and pk.get('r2.msg') != pk.get('r1.msg') and pk.get('r2.bar') == b'\x03' and pk.get('r.end') == b'\x00' and exited(log, 2, '61'),
          'the second rest ended by Start after %d ticks' % d2)
    # pad7q: the quit prompt - B no, A yes
    r = lockstep_run('pad7q', cfg, pad7_lines('pad7q.txt'))
    log = r[0] if r else []
    pk, ov = parse(log)
    check('quit', pk.get('q.ask', b'')[:1] == b'\x01' and pk.get('q.no') == b'\x00' and pk.get('q.ask2', b'')[:1] == b'\x01' and exited(log, 2, '01'),
          'the prompt read the pad %s, B: the game went on %s, A: %s' % (pk.get('q.ask', b'').hex(), pk.get('q.no', b'').hex(), [l for l in log if l.startswith('exit')]))
    # pad7g / pad7gm: the game over's wait - A against the click
    r = lockstep_run('pad7g', cfg, pad7_lines('pad7g.txt'))
    log = r[0] if r else []
    pk, ov = parse(log)
    r2 = lockstep_run('pad7gm', cfg, pad7_lines('pad7gm.txt'))
    log2 = r2[0] if r2 else []
    check('game over', pk.get('g.status0') == b'\x00\x40' and pk.get('g.wait', b'')[:1] == b'\x01' and pk.get('g.still') == b'\x00\x40' and exited(log, 2, '0c')
          and exited(log2, 2, '0c'), 'the party down %s, the wait read the pad %s; A: %s, the click: %s' % (pk.get('g.status0', b'').hex(), pk.get('g.wait', b'').hex(),
          [l for l in log if l.startswith('exit')], [l for l in log2 if l.startswith('exit')]))
    # pad7e: the ending film skipped by B, the credits ended by A
    r = lockstep_run('pad7e', cfg, pad7_lines('pad7e.txt'))
    log = r[0] if r else []
    pk, ov = parse(log)
    nz = lambda k: pk.get(k, b'\0').strip(b'\0') != b''
    check('end film', nz('e.film') and nz('e.filmx') and not nz('e.creditsx') and nz('e.credits') and pk.get('e.wait', b'')[:1] == b'\x01' and exited(log, 2, '00'),
          'the film %s, X held: still %s (credits %s); B held: the credits %s, waiting %s; A: %s' % (pk.get('e.film', b'').hex(), pk.get('e.filmx', b'').hex(),
          nz('e.creditsx'), nz('e.credits'), pk.get('e.wait', b'').hex(), [l for l in log if l.startswith('exit')]))
    # pad7i / pad7is: the intro skipped by B / Start (no CHARS, the first start)
    for nm, entry, code in (('pad7i', 'i.quit', '00'), ('pad7is', 'i.create', '0a')):
        r = lockstep_run(nm, cfg, pad7_lines(nm + '.txt'), limit=60, chars_file=False, block='64:1,08:71,72:0')
        log = r[0] if r else []
        pk, ov = parse(log)
        t, e = ov.get('i.title', [0]), ov.get(entry, [0])
        check(nm, nz('i.film') and pk.get('i.depth', b'')[:1] == b'\x02' and pk.get('i.depth2', b'')[:1] == b'\x01' and t[0] == 1 and ' at 32 268 size 140 16 ' in t[1]
              and e[0] == 1 and e[1:] != t[1:] and exited(log, 2, code), '%s held: screens %s -> %s, the title menu %s, the entry %s, A: %s' % (
              'B' if nm == 'pad7i' else 'Start', pk.get('i.depth', b'')[:1].hex(), pk.get('i.depth2', b'')[:1].hex(), t[1:], e[1:], [l for l in log if l.startswith('exit')]))
    # pad7m: the magnifying glass - the D-pad moves the lens, A ends it
    r = lockstep_run('pad7m', cfg, pad7_lines('pad7m.txt'), limit=60)
    log = r[0] if r else []
    pk, ov = parse(log)
    w = lambda k: int.from_bytes(pk.get(k, b'\xff\xff'), 'little')
    check('lens', pk.get('m.kind', b'')[:1] == b'\x06' and (w('m.row'), w('m.col')) == (199, 159) and (w('m.row2'), w('m.col2')) == (215, 171)
          and pk.get('m.end') == b'\x00' and pk.get('m.hands') == b'\x7a\x00\xe6\x00' and exited(log, 2, '61'),
          'the lens screen %s, the pointer %d,%d -> %d,%d; A: screen %s, the hands %s' % (pk.get('m.kind', b'')[:1].hex(), w('m.row'), w('m.col'), w('m.row2'), w('m.col2'),
          pk.get('m.end', b'').hex(), pk.get('m.hands', b'').hex()))
    # pad7a / pad7am / pad7an: the automap's note modes - a note typed on the grid, saved, deleted, loaded again; the note
    # against the mouse's and the keyboard's; a narrow note deleted
    r = lockstep_run('pad7a', cfg, pad7_lines('pad7a.txt'))
    log = r[0] if r else []
    pk, ov = parse(log)
    pkm = parse((lockstep_run('pad7am', cfg, pad7_lines('pad7am.txt'), limit=30) or [[]])[0])[0]
    note = pk.get('n.added', b'')
    empty = lambda k, d: d.get(k, b'?').strip(b'\0') == b''
    check('note add', empty('n.before', pk) and pk.get('n.addbtn', b'')[:1] == b'\x04' and ov.get('n.mode', [0])[0] == 1 and ov.get('n.grid', [0])[0] == 46
          and note[4:8] == b'\x02\x00AB' and note == pkm.get('n.added'), 'the add mode (a point %s), the grid (%s items), the note %s - the mouse and keys\' note %s' % (
          ov.get('n.point', [0])[1:], ov.get('n.grid', [0])[0], note[:8].hex(), pkm.get('n.added', b'')[:8].hex()))
    check('note save', pk.get('n.view') == b'\x00' and pk.get('n.saved') == b'\x00' and pk.get('n.delbtn', b'')[:1] == b'\x05' and ov.get('n.del', [0])[0] == 1
          and empty('n.deleted', pk) and pk.get('n.loaded') == note and pk.get('n.end') == b'\x00' and exited(log, 2, '61'),
          'saved; the delete mode framed the note, A deleted it; loaded: %s' % pk.get('n.loaded', b'')[:8].hex())
    r = lockstep_run('pad7an', cfg, pad7_lines('pad7an.txt'), limit=60)
    pk, ov = parse(r[0] if r else [])
    check('note narrow', pk.get('n.added', b'')[4:7] == b'\x01\x00.' and ov.get('n.del', [0])[0] == 1 and empty('n.deleted', pk),
          'the note %s, the delete mode\'s A: %s' % (pk.get('n.added', b'')[:7].hex(), 'deleted' if empty('n.deleted', pk) else 'still there'))
    # pad7x: the mouse on a screen next to an idle pad
    r = lockstep_run('pad7x', cfg, pad7_lines('pad7x.txt'), limit=30)
    log = r[0] if r else []
    pk, ov = parse(log)
    check('mouse', pk.get('x.before') == b'\x00' and pk.get('x.after') == b'\x01' and pk.get('x.cursor') == b'\0\0\0\0',
          'an idle pad attached: the mouse\'s clicks toggled step movement %s -> %s, the cursor suppressed %s' % (
          pk.get('x.before', b'').hex(), pk.get('x.after', b'').hex(), pk.get('x.cursor', b'').hex()))
    print('e2e pad7: %s (the SDL program %.0f s)' % ('PASS' if ok else 'FAIL', time.time() - t0))
    return ok

# lane 5.X: the sanitizers' reports of the e2e runs (STDERR.TXT of each scenario), summed up by site.  In the 64-bit build two
# classes must not occur: a misaligned load or store of a pointer type - a native 8-byte pointer kept in the game's DOS layout,
# where a stored pointer is a 4-byte slot (include/p32.h; the class lane 5.X found: the font block's sprite set, the sky
# sets' elements) - and any AddressSanitizer error (the game's heap is the low arena there, prog.c, without redzones:
# what ASan reports is the backend's or the shared layer's).  Every other report (the DOS layout's packed records read
# misaligned, the registered original defects: docs/refactor/native-inventory.md section 10) is listed, not judged.
SAN_PTR = re.compile(r"runtime error: (?:load of|store to) misaligned address 0x[0-9a-f]+ for type '[^']*\*'")
def san_report(names):
    sites, bad = {}, []
    for nm in names:
        f = os.path.join(OUT, nm, 'STDERR.TXT')
        if not os.path.exists(f): continue
        for l in open(f, errors='replace').read().splitlines():
            if 'runtime error:' not in l and 'ERROR: AddressSanitizer' not in l: continue
            key = re.sub(r'0x[0-9a-f]+', 'ADDR', re.sub(r'^.*?/build/[^/]+/', '', l.strip()))
            sites[key] = sites.get(key, 0) + 1
            if B64 and (SAN_PTR.search(l) or 'ERROR: AddressSanitizer' in l) and key not in bad: bad.append(key)
    print('sanitizers: %d reports at %d sites in %d scenarios%s' % (sum(sites.values()), len(sites), len(names),
          ('; native pointers in the DOS layout / AddressSanitizer errors: %d' % len(bad)) if B64 else ''))
    for k in sorted(sites): print('  %5d %s' % (sites[k], k))
    for k in bad: print('  FAIL (64-bit): %s' % k)
    return not bad

# ------------------------------------------------------------------ the drop-in program (lane 6.B)
def smoke(verbose, exe=None):
    """the program started with no arguments where no game is (an empty directory, the program copied there): exit 2 and
    the message naming the files and the places looked at; no game data needed (make ci-test)"""
    exe = exe or EXE
    if not os.path.exists(exe): print('smoke: FAIL (no %s)' % exe); return False
    d = os.path.join(OUT, 'smoke')
    if os.path.exists(d): shutil.rmtree(d)
    os.makedirs(d); cp = os.path.join(d, os.path.basename(exe)); shutil.copy2(exe, cp)
    env = {k: v for k, v in os.environ.items() if k not in ('RAVENLOFT_GAME', 'RAVENLOFT_CD')}
    env.update(SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    try: p = subprocess.run([cp], cwd=d, capture_output=True, text=True, errors='replace', timeout=30, env=env); rc, err = p.returncode, p.stderr
    except subprocess.TimeoutExpired: rc, err = None, 'timeout'
    ok = rc == 2 and "the game's files were not found" in err and 'INFO.DAT, LEVELS.DAT, RES0' in err and "the program's directory" in err
    print('smoke no game: %s (exit %s)%s' % ('ok' if ok else 'FAIL', rc, '' if ok and not verbose else ': ' + err.strip()[-600:]))
    return ok

def dropin(verbose, cfg):
    """the drop-in program: a copy of the game folder with mixed-case names (every file name in lower case, as a copy from
    another system may have them), the game's CD image in it (a link to GAMEISO, nothing copied) and the program copied in;
      start  the copy started with no arguments from another directory: the game directory is the program's, the CD the
             image, read in place (src/platform/host/isofs.c): the title's RES9, RES10 and the intro film CINE00.ANM opened on
             E: (PORT_FILE_TRACE), the intro in real time for 8 s, closed twice: exit 0; one WORK and one AUTOMAPS (the folder's
             own lower-case ones taken, no second directory); the image's mirror (TMPDIR) removed at the end;
      cwd    the build's program started with no arguments inside the folder: the current directory is the game's;
      nocd   --no-cd: the game as the DOS program with an empty CD drive (its own message "Unable to open resource file")"""
    import testrun as T
    if not cfg.get('GAMEDIR') or not cfg.get('GAMEISO'): print('e2e dropin: SKIP (no GAMEDIR / GAMEISO)'); return True
    base = os.path.join(OUT, 'dropin')
    if os.path.exists(base): shutil.rmtree(base)
    folder = os.path.join(base, 'Ravenloft'); tmp = os.path.join(base, 'tmp'); os.makedirs(tmp)
    shutil.copytree(cfg['GAMEDIR'], folder)
    for dp, dn, fn in os.walk(folder, topdown=False):
        for f in fn: os.chmod(os.path.join(dp, f), 0o644); os.rename(os.path.join(dp, f), os.path.join(dp, f.lower()))
        for x in dn: os.rename(os.path.join(dp, x), os.path.join(dp, x.capitalize() if x.upper().startswith('SAVE') else x.lower()))
    if os.path.exists(os.path.join(folder, 'chars')): os.remove(os.path.join(folder, 'chars'))
    os.symlink(os.path.abspath(cfg['GAMEISO']), os.path.join(folder, 'Strahd.iso'))
    exe = os.path.join(folder, os.path.basename(EXE)); shutil.copy2(EXE, exe)
    env = {k: v for k, v in os.environ.items() if k not in ('RAVENLOFT_GAME', 'RAVENLOFT_CD')}
    env.update(SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', TMPDIR=tmp)
    ok_all = True
    def runit(name, cmd, cwd, secs, extra=()):
        tr = os.path.join(base, '%s.trace' % name)
        e = dict(env, PORT_FILE_TRACE=tr, RAVENLOFT_QUIT_AFTER=str(secs), RAVENLOFT_CLOSE_AGAIN='1')
        try: p = subprocess.run(cmd + list(extra), cwd=cwd, capture_output=True, text=True, errors='replace', timeout=60, env=e); rc, out, err = p.returncode, p.stdout, p.stderr
        except subprocess.TimeoutExpired: rc, out, err = None, '', 'timeout'
        return rc, out, err, open(tr, errors='replace').read() if os.path.exists(tr) else ''
    def check(name, good, detail):
        nonlocal ok_all
        ok_all &= bool(good)
        print('e2e dropin %-6s %s  %s' % (name, 'ok  ' if good else 'FAIL', detail))
    rc, out, err, tr = runit('start', [exe], base, 8)
    opened = {n: bool(re.search(r'open E:\\RLOFT\\%s flags \S+ -> \S+ = \d+$' % n, tr, re.M)) for n in ('RES9', 'RES10', 'CINE00.ANM')}
    good = rc == 0 and 'the game in %s' % folder in err and 'the CD (image) at E: from ' in err and all(opened.values()) \
        and all(len([x for x in os.listdir(folder) if x.upper() == n and os.path.isdir(os.path.join(folder, x))]) == 1 for n in ('WORK', 'AUTOMAPS')) \
        and not os.listdir(tmp)
    check('start', good, 'exit %s; %s; opened from the CD image on E: %s; mirror left: %s%s' % (rc, ' | '.join(l for l in err.splitlines() if l.startswith('ravenloft:')),
          ' '.join(n for n, v in opened.items() if v) or 'none', ' '.join(os.listdir(tmp)) or 'nothing', '' if good and not verbose else '\n' + err.strip()[-800:]))
    rc, out, err, tr = runit('cwd', [EXE], folder, 3)
    good = rc == 0 and 'the game in %s' % folder in err and 'the CD (image) at E:' in err
    check('cwd', good, 'exit %s; %s' % (rc, ' | '.join(l for l in err.splitlines() if l.startswith('ravenloft:'))))
    rc, out, err, tr = runit('nocd', [exe, '--no-cd'], base, 3)
    good = 'Unable to open resource file' in out + err and 'no CD (--no-cd)' in err and not re.search(r'open E:.* = \d+$', tr, re.M)
    check('nocd', good, 'exit %s; %s' % (rc, ' | '.join(l.strip() for l in (out + err).splitlines() if l.strip())[-300:]))
    return ok_all

# ------------------------------------------------------------------ real time (lane 5.G)
PIT_HZ = 1193182 / 65536.0
NEWGAME_DELAYS = (5.0, 5.4, 5.8, 6.2, 6.6)     # lane 5.Q: seconds after the start at which the quick save is taken

def game_copy(cfg, name):
    """a fresh copy of the game directory under build/sdl/test/rt/ (INFO.DAT's CD drive as the tests mount it)"""
    import hostprog as HP
    run = os.path.join(OUT, 'rt', name)
    if os.path.exists(run): shutil.rmtree(run)
    shutil.copytree(cfg['GAMEDIR'], run)
    for dp, dn, fn in os.walk(run):
        for f in fn: os.chmod(os.path.join(dp, f), 0o644)
    if os.path.exists(os.path.join(run, 'CHARS')): os.remove(os.path.join(run, 'CHARS'))
    p_ = os.path.join(run, 'INFO.DAT')
    if os.path.exists(p_):
        b = bytearray(open(p_, 'rb').read()); i = b.find(b':\\')
        if i > 0: b[i - 1] = ord('E'); open(p_, 'wb').write(b)
    return run, HP.cd_root()

def stats(path):
    """RAVENLOFT_STATS's lines as {key: value or {field: value}}"""
    out = {}
    for l in open(path).read().splitlines() if os.path.exists(path) else []:
        w = l.split()
        if len(w) == 2: out[w[0]] = w[1]
        else: out[w[0]] = {w[k]: w[k + 1] for k in range(1, len(w) - 1, 2)}
    return out

def rt_run(cfg, name, args, env_extra, timeout=60):
    run, cd = game_copy(cfg, name)
    sp = os.path.join(run, 'STATS.TXT')
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RAVENLOFT_STATS=sp, **env_extra)
    cmd = [EXE, '--game', run, '--scale', '1'] + (['--cd', cd] if cd else []) + args
    t0 = time.time()
    try: p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=timeout, env=env); rc = p.returncode; err = p.stderr
    except subprocess.TimeoutExpired: rc, err = None, 'timeout'
    return rc, stats(sp), err, time.time() - t0, run

def rt(verbose):
    """the real-time behaviour the lock-step runs cannot see, on the real program headless (dummy video and audio
    drivers; the audio driver pulls samples in real time): per delivery mode (signal, sync)
      intro    CODE.2 from the start (the intro film with its music and the default sound configuration), 60 keys typed
               at 30 per second from second 1, the window closed after 6 s and again 1 s later (the second close ends
               the program): exit 0; the timer's rate over wall time 18.2065 Hz within 3 %; every key byte posted
               reached the keyboard handler (none dropped); no handler re-entered; the audio thread kept waiting for
               the lock by the game's thread at most 20 ms; the longest wait of an interrupt for its handler (reported);
      code1    CODE.1 alone (character creation), closed twice after 3 s: exit 0, no re-entry;
      cycles   (lock step) 20 cycles of R.EXE's sequence in one process (e2e sdl1's script: the title's "create
               characters", character creation, the game to its main loop; RAVENLOFT_CYCLES): 60 program runs, the
               process's resident memory after run 10 and after run 60 differ by less than 4 MB (the runs' heaps are
               given back, src/platform/sdl/prog.c)."""
    import testrun as T
    cfg = T.config()
    if not cfg.get('GAMEDIR'): print('rt: SKIP (no GAMEDIR)'); return True
    ok_all = True
    def check(name, what, good, detail):
        nonlocal ok_all
        ok_all &= bool(good)
        print('rt %-14s %-22s %s  %s' % (name, what, 'ok  ' if good else 'FAIL', detail))
    for mode in (('sync',) if DIRECT else ('signal', 'sync')):     # lane 5.K: the direct backend has no signal
        nm = 'intro-' + mode
        rc, st, err, dt, run = rt_run(cfg, nm, ['--irq', mode], {'RAVENLOFT_QUIT_AFTER': '6', 'RAVENLOFT_CLOSE_AGAIN': '1',
                                                                   'RAVENLOFT_TYPE': '60', 'RAVENLOFT_TYPE_AT': '1'})
        tm, ky = st.get('timer', {}), st.get('key', {})
        wall = float(st.get('wall_s', '0') or 0)
        rate = int(tm.get('posted', 0)) / wall if wall else 0
        check(nm, 'exit', rc == 0, 'exit %s (%.1f s)%s' % (rc, dt, '' if rc == 0 else ': ' + err.strip()[-300:]))
        check(nm, 'timer rate', abs(rate - PIT_HZ) / PIT_HZ < 0.03, '%.4f Hz posted over %.2f s, %s dispatched (want %.4f)' % (rate, wall, tm.get('dispatched'), PIT_HZ))
        check(nm, 'keys', int(ky.get('posted', -1)) >= 120 and ky.get('dropped') == '0' and int(ky.get('dispatched', 0)) >= int(ky.get('posted', 0)) - 2,
              'key bytes posted %s dispatched %s dropped %s; latency max %s us mean %s us' % (ky.get('posted'), ky.get('dispatched'), ky.get('dropped'), ky.get('latency_max_us'), ky.get('latency_mean_us')))
        check(nm, 'no re-entry', st.get('reentries') == '0', 'reentries %s' % st.get('reentries'))
        au = st.get('audio', {})
        check(nm, 'audio lock', int(au.get('callbacks', 0)) > 0 and int(au.get('wait_max_us', 10**9)) <= 20000,
              'audio callbacks %s, the audio thread waited at most %s us, a game call held the lock at most %s us' % (au.get('callbacks'), au.get('wait_max_us'), au.get('hold_max_us')))
        print('rt %-14s %-22s info  timer latency max %s us mean %s us, late (> 50 ms) %s; safety net %s' % (
            nm, 'interrupt latency', tm.get('latency_max_us'), tm.get('latency_mean_us'), tm.get('late'), st.get('safety_net')))
        rc, st, err, dt, run = rt_run(cfg, 'code1-' + mode, ['--irq', mode, '--only', '1'], {'RAVENLOFT_QUIT_AFTER': '3', 'RAVENLOFT_CLOSE_AGAIN': '1'})
        check('code1-' + mode, 'exit', rc == 0 and st.get('reentries') == '0', 'exit %s, reentries %s (%.1f s)%s' % (rc, st.get('reentries'), dt, '' if rc == 0 else ': ' + err.strip()[-300:]))
    # lane 5.Q: a new game in real time has the first level's monster, whatever the clock and whatever an earlier session
    # left in WORK: CODE.2 with chars1's CHARS (the e2e scenario chars) and a planted WORK\LEV022.DAT whose monsters are
    # dead (plant_stale_level), the start-up messages clicked away, the quick save (S) after a delay of the sweep; the
    # quick save's SAVE00\LEV022.DAT must hold the level's monsters present (absent bit clear, hit points > 0)
    chars = os.path.join(OUT, 'chars', 'run', 'CHARS')
    if not os.path.exists(chars): print('rt newgame: FAIL (no %s: make sdl-test first)' % chars); return False
    for k, at in enumerate(NEWGAME_DELAYS):
        nm = 'newgame-%d' % k
        run, cd = game_copy(cfg, nm)
        shutil.copy(chars, os.path.join(run, 'CHARS'))
        if not plant_stale_level(run, cfg): check(nm, 'planted level', False, 'not made'); continue
        inp = '2 down 400 320; 2.15 up 400 320; 3 down 400 320; 3.15 up 400 320; %.2f kdown s; %.2f kup s' % (at, at + 0.2)
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RAVENLOFT_INPUT=inp, RAVENLOFT_QUIT_AFTER='%.2f' % (at + 1.5), RAVENLOFT_CLOSE_AGAIN='1')
        cmd = [EXE, '--game', run, '--scale', '1', '--block', BLOCK] + (['--cd', cd] if cd else [])
        try: p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=60, env=env); rc = p.returncode
        except subprocess.TimeoutExpired: rc = None
        sv = os.path.join(run, 'SAVE00', 'LEV022.DAT')
        mons = level_monsters(open(sv, 'rb').read()) if os.path.exists(sv) else []
        good = rc == 0 and mons and all(not (m[3] >> 24) & 0x02 and m[7] > 0 for m in mons)
        check(nm, 'monster present', good, 'save at %.2f s, exit %s: %s' % (at, rc, '; '.join('type %d cell %d hp %d flags %08x' % (m[5], m[4], m[7], m[3] & 0xffffffff) for m in mons) or 'no quick save'))
    # cycles (lock step)
    run, cd = game_copy(cfg, 'cycles')
    sp = os.path.join(OUT, 'rt', 'cycles.txt')
    one = os.path.join(OUT, 'sdl1', 'script.txt')     # the e2e scenario sdl1's script (title, character creation, game)
    if not os.path.exists(one): print('rt cycles: FAIL (no %s: make sdl-test first)' % one); return False
    body = [l for l in open(one).read().splitlines() if not l.startswith('#')]
    open(sp, 'w').write('\n'.join((body + ['end']) * 20) + '\n')
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RAVENLOFT_HEAP_LOG='1', RAVENLOFT_LIMIT='200', RAVENLOFT_CYCLES='20')
    cmd = [EXE, '--game', run, '--lockstep', sp, '--scale', '1', '--block', BLOCK] + (['--cd', cd] if cd else [])
    try: p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=240, env=env); err = p.stderr; rc = p.returncode
    except subprocess.TimeoutExpired: err, rc = '', None
    log = open(os.path.join(run, 'SDL.LOG')).read().splitlines() if os.path.exists(os.path.join(run, 'SDL.LOG')) else []
    rss = [int(l.split()[-2]) for l in log if l.startswith('rss ')]
    runs = len([l for l in log if l.startswith('run CODE.')])
    grow = (rss[59] - rss[9]) if len(rss) >= 60 else None
    check('cycles', 'runs', runs >= 60, '%d program runs (exit %s)' % (runs, rc))
    check('cycles', 'memory', grow is not None and grow < 4096, 'resident memory at run 10 %s kB, at run 60 %s kB: %s kB more; heap left by the runs: %s' % (
        rss[9] if len(rss) > 9 else '-', rss[59] if len(rss) > 59 else '-', grow, ', '.join(sorted(set(l.split(':')[1].strip() for l in err.splitlines() if l.startswith('heap: CODE.')))[:2])))
    print('rt: %s' % ('PASS' if ok_all else 'FAIL'))
    return ok_all

def main():
    a = sys.argv[1:]; verbose = '-v' in a
    import dosfacts                              # lane 6.U: --standalone, the DOS build's facts from link/facts (or recorded)
    dosfacts.auto(a)
    if FIXSPEC:                                  # phase 6: every Host of this run (the fake runs, the unit tests) with the switches
        import hosttest as H; H.FIX[:] = H.fixes.parse(FIXSPEC)
        if '--fix-dos-steps' in a: print(' '.join(dict.fromkeys(n for n, p in fix_dos_steps()))); return 0   # lane 6.I: make fix-goldens
        if '--save-fix-dos' in a: return save_fix_dos()
        H.fixes.require(os.path.dirname(EXE), H.FIX, 'the SDL program')
    if HARDEN:
        import hosttest as H; H.HARDEN[:] = [1]
    import hosttest as H                         # lane 6.I: this run's work directories its own (make gates runs builds side by side)
    H.ROOT_TAG[:] = ['-test-' + os.path.basename(os.path.dirname(EXE))]
    want = [x for x in ('--unit', '--e2e', '--rt') if x in a] or ([] if '--ci' in a else ['--unit', '--e2e'])
    t0 = time.time(); res = {}
    if '--ci' in a:                              # lane 6.B: what needs no game data and no DOS build (make ci-test, GitHub): the unit
        d = os.path.join(OUT, 'unit'); os.makedirs(d, exist_ok=True)      # tests at the build's width, t_locate at the other one too
        res['unit'] = unit(verbose) & locate(d, verbose, bits64=not B64)
        res['smoke'] = smoke(verbose)
        want = []
    # lane 5.U: the 64-bit build ran t_vidnat only; lane 5.X: t_sdl (with t_vgalin and t_vidnat) and the contract at 64 bits too
    if '--unit' in want: res['unit'] = unit(verbose) & contract(verbose)
    if '--e2e' in want: res['e2e'] = e2e(verbose)
    if '--rt' in want: res['rt'] = rt(verbose)
    ok = all(res.values())
    print('sdl tests: %s (%s) in %.0f s' % ('PASS' if ok else 'FAIL', ', '.join('%s %s' % (k, 'ok' if v else 'FAIL') for k, v in res.items()), time.time() - t0))
    return 0 if ok else 1

if __name__ == '__main__': sys.exit(main())
