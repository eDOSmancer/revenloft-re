#!/usr/bin/env python3
"""The SDL3 program (docs/REFACTOR.md 6.6 "Status: 5.F", docs/RUNNING.md; `make SDL=1`): CODE.1 and CODE.2 in one
native 32-bit executable on the modern backend, build/sdl/ravenloft.

usage: tools/port/sdlprog.py [--cc=gcc|clang] [--sanitize] [--backend=machine|direct] [--fix=SPEC] [--harden] [-v]
  --harden    (lane 6.F, `make SDL=1 ... HARDEN=1`) every compile with a distribution's hardening flags appended
              (tools/port/hosttest.py HARDEN_C / HARDEN_CXX): the output directory gets -hardened
  --fix=SPEC  (phase 6, `make SDL=1 FIX=...`; tools/fixes.py) the game compiled with the switches of SPEC on: the output
              directory gets -fix (build/sdl-direct-fix/ravenloft)

Each program is built as tools/port/hostprog.py builds the host integration runs (the IMPL=c build's C objects with
the C references in place of the assembler, the names of the symbol database translated back to the original ones,
the data in the order of the DOS build's map, the assembler objects' data and the state objects from the reference
image, a stub ending the run for a function nothing defines), with three differences: the DOS backend stays (no fake:
its interrupt handlers, key readers and int 33h calls run on the machine of src/platform/sdl/machine.c), the sound
interface include/pf_audio.h is src/platform/sdl/pfaudio.c on the audio engine (lane 5.N: compiled per program with the
program's names, as the glue; nothing of src/thirdparty/ail is linked), and the machine's glue
(src/platform/sdl/glue.c, the program's names) is linked in.

The merge (one process, two programs whose globals have the same names):
  1. per program, every object compiled; the calls of pf_ticks, pf_input_poll, pf_key_pending, pf_key_peek, pf_key_wait,
     pf_key_take_space, pf_mouse_read_status outside the DOS backend renamed to the glue's pfsdl_ forms (objcopy --redefine-sym on each
     object: the machine sees each read of the clock and each key poll);
  2. the program's objects linked into one relocatable object (ld -r) with a linker script that puts all their data -
     initialised, zero-initialised, the literals made writable - into one section .pfprogN in the order of the DOS
     build's map, between __pfprogN_data_start and __pfprogN_data_end;
  3. in that object: main -> pfprogN_main, exit -> pfm_prog_exit (src/platform/sdl/prog.c) (lane 5.N: the AIL entries
     are no longer renamed here - pfaudio.c defines them under the program's names); then every defined symbol made
     local but pfprogN_main and the two bounds (objcopy -G);
  4. both objects linked with the shared layer: the machine and the SDL front end (src/platform/sdl), the audio engine
     (src/platform/audio, ymfm), the host backend's VGA and DOS file models (src/platform/host), the DOS run-time
     stand-ins (tools/port/host/dosshim.c; the machine's definitions of the same names come first) and the launcher
     src/app/sdl/main.c; -lSDL3.
Nothing of the game's sources changes; a program sees the other one's names nowhere.

--backend=direct (lane 5.K, `make SDL=1 BACKEND=direct`: build/sdl-direct/ravenloft): the same program without the DOS
backend and without the machine.  Per program, no object of src/platform/dos is linked and (lane 5.T) no VGA: neither
the mode-X code src/platform/video/vga_modex.c nor the VGA model src/platform/host/vga.c nor its mouse guard
src/platform/host/mousecb.c - the video services are src/platform/native/video.c on the linear pixels of
src/platform/native/display.c (docs/refactor/native-inventory.md section 9), and the game's objects are compiled with
PF_VIDEO_LINEAR and PF_VIDEO_NATIVE (include/vram.h: no register selection); the direct backend
src/platform/native/native.c and video.c (compiled per program with its names, as the glue) define every pf_ function
and variable the other layers take from the DOS backend, on src/platform/native/events.c (linked in place of machine.c: the events delivered at the backend's
entry points, the front end's API of machine.h); the platform-independent files of src/platform/common are shared by
both.  After the link of each program object a check: no object of the program references a DOS, BIOS, DPMI, mouse
driver or interrupt service (FORBIDDEN), no port I/O and no service of the VGA model (VGA_MODEL; lane 5.T: before, port
I/O by the VGA code), above the platform no planar name (PLANAR), and (lane 5.N, the AIL rule)
the sound only through include/pf_audio.h: no object of src/thirdparty/ail linked, no symbol named ail_* and no symbol of
the AIL run-time (names database area lib:ail) referenced but the interface's pf_audio_* names, each of which the
program's pfaudio.c defines; the line `direct backend:` reports it."""
import os, re, sys, csv, shutil, subprocess, time
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.environ.setdefault('CONFIG', 'modular')
import hosttest as H, hostprog as HP
T = H.T
import names as N
OUT = os.path.join(ROOT, 'build', 'sdl')
SDLDIR = 'src/platform/sdl'
SHARED_C = ['src/platform/sdl/machine.c', 'src/platform/sdl/map.c', 'src/platform/sdl/prog.c', 'src/platform/sdl/sdl.c',
            'src/platform/sdl/audio.c', 'src/platform/sdl/pfaudio_core.c', 'src/platform/sdl/script.c', 'src/app/sdl/main.c',
            'src/platform/host/vga.c', 'src/platform/host/dosfs.c',
            'src/app/sdl/locate.c', 'src/platform/host/isofs.c']     # lane 6.B: the game and its CD found; a CD image read
AUDIO_C = ['pfa.c', 'pfa_seq.c', 'pfa_fm.c', 'pfa_voc.c', 'pfa_parse.c']
YMFM = ['ymfm_opl.cpp', 'ymfm_adpcm.cpp', 'ymfm_pcm.cpp']
# lane 5.K: the direct backend (--backend=direct)
NATIVE = []
NATIVE_C = 'src/platform/native/native.c'
# lane 5.U: --bits=64, the 64-bit build of the direct program (docs/refactor/bits64-inventory.md section 4): the code LP64,
# the game's data model 32-bit - `long` 32 bits in the game's and the per-program objects (compat.h PORT_LONG32), stored
# pointers 4-byte slots (include/p32.h, PF_P32_SLOTS), data-only files and initialised slots from the 32-bit compile
# (bits64_twin), the program's memory below 2 GB (src/platform/sdl/prog.c, src/app/sdl/main.c, src/platform/native/events.c)
BITS64 = []
B64_GAME = ['-DPORT_LONG32', '-DPF_P32_SLOTS']
def M(): return '-m64' if BITS64 else '-m32'
NATIVE_PROG_C = [NATIVE_C, 'src/platform/native/video.c']   # lane 5.T: the video services, per program as native.c
# lane 5.N: the sound interface on the audio engine, compiled per program with its names; the AIL run-time's directory
AUDIO_IF_C = 'src/platform/sdl/pfaudio.c'
AIL_DIR = 'src/thirdparty/ail/'
NATIVE_SKIP = ('src/platform/dos/', 'src/platform/video/')  # not linked by the direct program (lane 5.T: the mode-X code too)
BACKEND_DIRS = ('src/platform/dos/', 'src/platform/common/', 'src/platform/video/')   # the backend's objects: their own calls are not hooked
                                                                # (lane 5.S: the mode-X C code, formerly in src/platform/dos)
# lane 5.M: the key state machine, moved from the DOS backend into the engine's input layer: it defines the hooked key
# readers and its key events call them - the backend's inner calls before the move, not the program's polls (glue.c)
KEY_FILES = ('src/engine/input/keyread.c', 'src/engine/input/keyev.c')
# what no object of the direct program may reference: the services of DOS, the BIOS, DPMI, the mouse driver, the
# interrupt vectors and flag, real-mode memory (the DOS run-time stand-ins tools/port/host/dosshim.c and the machine define
# them; the direct program must not need them)
FORBIDDEN = {'int386', 'int386x', 'intdos', 'segread', '_dos_getvect', '_dos_setvect', '_disable', '_enable', '_harderr',
             '_dos_allocmem', '_dos_freemem', 'flags_save_cli', 'flags_load', 'input_irq_off', 'input_irq_restore',
             'ms_reset', 'ms_setpos', 'ms_status', 'ms_xrange', 'ms_yrange', 'mouse_setpos', 'mouse_xrange', 'mouse_yrange',
             'motion_read', 'sound', 'nosound', 'delay', 'pf_bios_data32', 'pf_bios_data8', 'pf_mouse_callback_stub', 'dos_print'}
PORT_IO = {'inp', 'outp', 'inpw', 'outpw'}
# lane 5.X: the interface's mouse units are the screen's; the driver-unit wrapper (x in half pixels) is the DOS backend's
# only - the direct program's game objects call pf_mouse_set_cols (include/pf_input.h, PF_MOUSE_PIXELS)
DRIVER_UNITS = {'pf_mouse_set_range_x'}
# lane 5.T: the direct program has no VGA - no port I/O at all (before: the mode-X code and the VGA guard mousecb.c), no
# cli / sti (before: the mode-X code's around the CRTC writes) and none of the VGA model's services (src/platform/host/vga.c)
VGA_ALLOWED = {}
PORT_IO_FILES = ()
VGA_MODEL = {'pf_vram_read', 'pf_vram_write', 'pf_vram_fill', 'pf_vram_copy_to', 'pf_vram_block', 'pf_vram_map_mask',
             'pf_vram_read_map', 'pf_vram_gc_mode', 'bios_video', 'pf_vga_plane', 'pf_vga_scanout', 'pf_vga_start_address',
             'pf_vga_outside_accesses', 'pf_vga_pixels', 'pf_mouse_callback_host', 'g_vga_state'}
# lane 5.O, the linear target (docs/refactor/native-inventory.md section 9): what a planar object references - the VGA
# model's accesses and register services of include/vram.h, the planar addresses the platform hands out, the engine's
# own plane-mask routine (the cref of raycast.asm's) - and the objects above the platform still allowed to: the planar C
# references of drawing assembler that have no linear implementation yet.  The set only shrinks: a file of it whose
# object no longer references a planar name fails the check (take it out).
# Lane 5.T: pf_video_page_base, g_view_page_base and pf_video_address_pixels left the set - on the direct build the page
# the view code is handed is a handle of the video interface (src/platform/native/video.c: the page in the high half, the
# view's byte column offsets below), no VGA address; the register selections are no-ops there (PF_VIDEO_NATIVE,
# include/vram.h), pf_video_set_plane_mask is not compiled.  Nothing is left.
PLANAR = {'pf_vram_read', 'pf_vram_write', 'pf_vram_fill', 'pf_vram_copy_to', 'pf_vram_block', 'pf_vram_map_mask',
          'pf_vram_read_map', 'pf_vram_gc_mode', 'pf_video_pixel_address', 'pf_video_set_plane_mask'}
PLANAR_LEFT = ()
# a VGA address or register port written in the source of the drawing code above the platform (the window, its pages,
# the sequencer / graphics controller / CRT controller / DAC / status ports): the self-check's texts below must be decided so
VGA_LITERAL = re.compile(r'\b0[xX](?:[aA]0000|[aA]8000|[aA]000|3[cC][4-9a-fA-F]|3[dD][45aA])(?:[uU]?[lL]?)\b')
VGA_LITERAL_CASES = [('d = (vbyte *)0xa0000;', 1), ('x = page << 15 | 0xA0000UL;', 1), ('outpw(0x3c4, m);', 1), ('outp(0x3DA);', 1),
                     ('s = (p * 0x800 + 0xa000) << 4;', 1), ('n = 0xa00000; k = 0x3c40; v = 0x13c4;', 0), ('/* 0xa0000 */ x = 1;', 0),
                     ('s = "0x3c4";', 0)]
def vga_literals(text):
    """the VGA addresses / ports written in C text, comments and literals left out"""
    t = re.sub(r'/\*.*?\*/|//[^\n]*', ' ', text, flags=re.S)
    t = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', '""', t)
    return VGA_LITERAL.findall(t)
HOOKED = ['pf_ticks', 'pf_input_poll', 'pf_key_pending', 'pf_key_peek', 'pf_key_wait', 'pf_key_take_space', 'pf_mouse_read_status', 'pf_mouse_reset']   # glue.c (pf_mouse_reset: lane 5.P)

# lane 5.G: --sanitize builds build/sdl-san/ravenloft with AddressSanitizer and UBSan (recoverable: every finding is
# reported, the run goes on).  The game's objects without ASan's global redzones: their data stays laid out as the DOS
# map has it (the sources read across objects there, the original's behaviour); heap, stack and UB checks stay on.
SAN = []
STANDALONE = []                                 # lane 6.B: --standalone, the DOS build's facts from link/sdl (tools/port/sdlfacts.py)
def san_flags(cc, game):
    if not SAN: return []
    f = ['-fsanitize=address,undefined', '-fsanitize-recover=all', '-fno-omit-frame-pointer']
    if game: f += ['-mllvm', '-asan-globals=0'] if cc == 'clang' else ['--param', 'asan-globals=0']
    return f

# lane 6.B: the repository's path out of the program (__FILE__ of the shared layer's asserts, the debug information): the
# same program from every checkout (tools/port/sdlfacts.py compare: a clean clone's standalone build against this one)
PREFIX_MAP = ['-ffile-prefix-map=%s=.' % ROOT]
def run(cmd, log, **kw):
    if os.path.basename(cmd[0]) in ('gcc', 'g++', 'clang', 'clang++') and '-c' in cmd: cmd = cmd[:1] + PREFIX_MAP + cmd[1:]
    if SAN and os.path.basename(cmd[0]) in ('gcc', 'g++', 'clang', 'clang++') and '-c' in cmd: cmd = cmd[:1] + san_flags('clang' if 'clang' in cmd[0] else 'gcc', False) + cmd[1:]
    if os.path.basename(cmd[0]) in ('gcc', 'g++', 'clang', 'clang++'): cmd = H.harden(cmd)     # lane 6.F: --harden
    p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', **kw)
    if p.returncode: log.append('%s: %s' % (os.path.basename(cmd[0]), (p.stderr or p.stdout).strip()[-600:]))
    return not p.returncode

def names_of(prog):
    """{new name: original name} of the symbol database of the program (names/CODEn.csv)"""
    return {r['new']: r['original'] for r in csv.DictReader(open(os.path.join(ROOT, 'names', T.PDIR[prog] + '.csv'), newline='')) if r['new']}

def areas_of(prog):
    """{original name: area} of the symbol database of the program"""
    return {r['original']: r['area'] for r in csv.DictReader(open(os.path.join(ROOT, 'names', T.PDIR[prog] + '.csv'), newline=''))}

def sdl_cflags():
    p = subprocess.run(['pkg-config', '--cflags', 'sdl3'], capture_output=True, text=True)
    return p.stdout.split()

def build_program(h, prog, d, log, extra_code=(), extra_data=()):
    """compile prog's objects, the glue, the stubs; link them into d/progN.o (relocatable, symbols local); returns the
    path or None"""
    k = prog[-1]
    objs = H.objects(prog); states = set(T.state_objects(prog))
    units, asm, pubs, dosobj, srcof = [], [], {}, set(), {}
    for o, (kind, src, opt) in objs.items():
        pubs[o] = T.names(os.path.join(T.bdir(prog), 'cc', o.upper() + '.OBJ'))[0]
        if kind == 'asm': asm.append(o); continue
        if o in HP.HOST_REPLACED: continue
        if pubs[o] & states: continue
        if NATIVE and src.startswith(NATIVE_SKIP): continue
        if src.startswith(AIL_DIR): continue                # lane 5.N: CODE.1's driver loader; pfaudio.c is the interface
        fn = os.path.join(d, 'g_%s.c' % o)
        open(fn, 'w', encoding='latin-1').write(H.game_text(prog, src))
        units.append((fn, 'game', ' -j' in ' ' + opt, ['-Dmain=port_game_main'] if src.startswith('src/app/') else []))
        srcof[os.path.join(d, 'g_%s.o' % o)] = src
        if src.startswith(BACKEND_DIRS) or src in KEY_FILES: dosobj.add(os.path.join(d, 'g_%s.o' % o))
    for f in HP.HOST_EXTRA:
        if NATIVE and f == 'src/platform/host/mousecb.c': continue   # lane 5.T: the VGA guard; native.c guards the event itself
        fn = os.path.join(d, 'h_%s' % os.path.basename(f))
        open(fn, 'w', encoding='latin-1').write(H.game_text(prog, f))
        units.append((fn, 'game', False, []))
        srcof[os.path.join(d, 'h_%s.o' % os.path.basename(f)[:-2])] = f
    tr = N.translator(T.PDIR[prog])
    glue = os.path.join(d, 'glue.c')
    open(glue, 'w', encoding='latin-1').write(tr(SDLDIR + '/glue.c', open(os.path.join(ROOT, SDLDIR, 'glue.c'), encoding='latin-1').read()))
    ok = True; ofiles = []
    for fn, kind, signed, extra in units:
        o = os.path.splitext(fn)[0] + '.o'; ofiles.append(o)
        ok &= h.cc(h.cflags(prog, True, signed) + extra + ['-fdata-sections'] + (B64_GAME if BITS64 else []), fn, o, log)
        if BITS64 and ok: ok &= bits64_twin(h, prog, fn, o, signed, extra, log)
    gobj = os.path.join(d, 'glue.o')
    ok &= h.cc([h.m, '-std=gnu99', '-O1', '-w', '-fno-pie', '-fdata-sections', '-I', h.headers(prog)] + (['-DPF_NATIVE'] if NATIVE else []), glue, gobj, log)   # -I: include/fixes.h of the build's FIX set (lane 6.D)
    # lane 5.N: the sound interface (include/pf_audio.h) on the audio engine, with the program's names
    aud = os.path.join(d, 'pfaudio.c')
    open(aud, 'w', encoding='latin-1').write(tr(AUDIO_IF_C, open(os.path.join(ROOT, AUDIO_IF_C), encoding='latin-1').read()))
    aobj = os.path.join(d, 'pfaudio.o'); ofiles.append(aobj); dosobj.add(aobj); srcof[aobj] = AUDIO_IF_C
    ok &= h.cc([h.m, '-std=gnu99', '-O1', '-g', '-fno-pie', '-fdata-sections', '-fno-common', '-Wall', '-Wextra', '-Werror',
                '-DPF_PROG=%s' % k, '-include', os.path.join(ROOT, 'tools', 'port', 'compat.h'), '-I', os.path.join(ROOT, 'tools', 'port', 'include'),
                '-I', h.headers(prog), '-I', os.path.join(ROOT, SDLDIR), '-I', os.path.join(ROOT, 'src', 'platform', 'audio')] + (['-DPF_P32_SLOTS'] if BITS64 else []), aud, aobj, log)
    for nc in (NATIVE_PROG_C if NATIVE else []):   # lane 5.K: the direct backend, with the program's names (5.T: its video too)
        nat = os.path.join(d, os.path.basename(nc))
        open(nat, 'w', encoding='latin-1').write(tr(nc, open(os.path.join(ROOT, nc), encoding='latin-1').read()))
        nobj = nat[:-2] + '.o'; ofiles.append(nobj); dosobj.add(nobj); srcof[nobj] = nc
        ok &= h.cc([h.m, '-std=gnu99', '-O1', '-g', '-fno-pie', '-fdata-sections', '-fno-common', '-Wall', '-Wextra', '-Werror',
                    '-Wno-unused-parameter', '-DPF_PROG=%s' % k, '-include', os.path.join(ROOT, 'tools', 'port', 'compat.h'),
                    '-include', os.path.join(h.headers(prog), 'fixes.h'),   # lane 6.G: the build's switches (FIX_B1130: video.c)
                    '-I', os.path.join(ROOT, 'tools', 'port', 'include'), '-I', os.path.join(ROOT, 'src', 'platform', 'native'),
                    '-I', os.path.join(ROOT, 'include')] + (['-DPF_P32_SLOTS'] if BITS64 else []) +
                    (['-DPORT_LONG32'] if BITS64 and nc.endswith('video.c') else []), nat, nobj, log)   # lane 5.U: the game calls the video services with its 32-bit long   # lane 5.P: include/ for struct mouse_record (c1state.h / c2state.h)
    if not ok: return None
    # the calls of the hooked functions outside the DOS backend go to the glue
    orig = names_of(prog); hooks = [(orig.get(n, n), 'pfsdl_' + n[3:]) for n in HOOKED]
    for o in ofiles:
        if o in dosobj: continue
        cmd = ['objcopy']
        for a, b in hooks: cmd += ['--redefine-sym', '%s=%s' % (a, b)]
        ok &= run(cmd + [o], log)
    # the data of the assembler objects, the state objects, stubs (what is still missing after the last attempt)
    have = set()
    for o in ofiles + [gobj]: have |= H.nm(o)[0]
    ablocks, asmlabels = h.asm_blocks(prog, asm, pubs, have)
    st = [o for o in T.state_objects(prog) if o not in have]
    with open(os.path.join(d, 'STUBS.c'), 'w') as f:
        f.write('/* generated by tools/port/sdlprog.py: what the program does not define (a call ends the run) */\nextern void port_unexpected(const char *name);\n')
        for n in extra_code: f.write('void %s(void) { port_unexpected("%s"); }\n' % (n, n))
    with open(os.path.join(d, 'DATA.s'), 'w') as f:
        f.write('# generated by tools/port/sdlprog.py\n.data\n')
        for n, z, b in extra_data:
            b = b if b is not None else bytes(z)
            f.write('.section .data.%s,"aw"\n.globl %s\n%s:\n' % (n, n, n) + ''.join('    .byte %s\n' % ','.join(str(x) for x in b[j:j + 16]) for j in range(0, len(b), 16)))
        h.write_states(f, prog, st, set(), sections=True)
        h.write_asm_blocks(f, ablocks, sections=True)
        f.write('.section .note.GNU-stack,"",@progbits\n')
    ok &= h.cc([h.m, '-w', '-O1', '-fno-pie'], os.path.join(d, 'STUBS.c'), os.path.join(d, 'STUBS.o'), log)
    ok &= h.cc([h.m], os.path.join(d, 'DATA.s'), os.path.join(d, 'DATA.o'), log)
    if not ok: return None
    game = ofiles + [os.path.join(d, 'DATA.o')]
    layout = HP.data_layout(prog, d, game, native=bits64_native(prog, d) if BITS64 else ())
    if BITS64: open(os.path.join(d, 'native64.txt'), 'w').write(''.join(n + '\n' for n in sorted(bits64_native(prog, d))))
    inner = [l for l in open(layout).read().splitlines() if l.strip().startswith('*(')]
    HP.writable_rodata([gobj, os.path.join(d, 'STUBS.o')])
    script = os.path.join(d, 'prog.ld')
    with open(script, 'w') as f:
        f.write('/* generated by tools/port/sdlprog.py: the program\'s data in one block, in the order of the DOS build\'s map */\n'
                'SECTIONS\n{\n  .pfprog%s : ALIGN(16)\n  {\n    __pfprog%s_data_start = .;\n' % (k, k))
        f.write('\n'.join(inner) + '\n')
        f.write('    *(.data .data.* .rodata .rodata.* .bss .bss.*)\n    __pfprog%s_data_end = .;\n  }\n}\n' % k)
    rel = os.path.join(d, 'prog%s.o' % k)
    if not run(['ld', '-m', 'elf_x86_64' if BITS64 else 'elf_i386', '-r', '--allow-multiple-definition', '-T', script, '-o', rel] + ofiles + [gobj, os.path.join(d, 'STUBS.o'), os.path.join(d, 'DATA.o')], log): return None
    cmd = ['objcopy', '--redefine-sym', 'port_game_main=pfprog%s_main' % k, '--redefine-sym', 'exit=pfm_prog_exit']
    # lane 5.G: the program's heap is its run's (src/platform/sdl/prog.c pfm_malloc: given back when the run ends, as DOS
    # gives a program's memory back at its exit)
    for a in ('malloc', 'free', 'realloc', 'calloc'): cmd += ['--redefine-sym', '%s=pfm_%s' % (a, a)]
    if not run(cmd + [rel], log): return None
    if not run(['objcopy', '-G', 'pfprog%s_main' % k, '-G', '__pfprog%s_data_start' % k, '-G', '__pfprog%s_data_end' % k, rel], log): return None
    if NATIVE and not direct_check(prog, ofiles + [gobj], srcof, log): return None
    return rel

# ------------------------------------------------------------------ lane 5.U: the 64-bit build's data from the 32-bit compile
NATIVE64 = {}                                   # {prog: {object}}: the refactor's own objects that hold native pointers
STORAGE64 = {}                                  # {prog: [problem]}: pointer storage not converted (bits64_twin)
_H32 = {}
def _sections_s(text):
    """{section name: [lines]} of a gcc -S output, and the order of the sections; `.globl X` lines go with X's section"""
    secs, order, cur, glob = {}, [], '.text', {}
    for l in text.splitlines():
        s = l.strip()
        m = re.match(r'\.section\s+([^\s,]+)', s)
        if m or s in ('.text', '.data', '.bss'):
            cur = m.group(1) if m else s
            if cur not in secs: secs[cur] = []; order.append(cur)
            continue
        m = re.match(r'\.globl\s+(\S+)$', s)
        if m: glob[m.group(1)] = l; continue
        secs.setdefault(cur, []).append(l)
        if cur not in order: order.append(cur)
    return secs, order, glob

def _secsizes(o):
    out = subprocess.run(['readelf', '-S', '-W', o], capture_output=True, text=True).stdout
    return {x: int(z, 16) for x, z in re.findall(r'\]\s+\.(?:data|bss|rodata)\.([A-Za-z_]\w*)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)\s', out)}

def bits64_twin(h, prog, fn, o, signed, extra, log):
    """the unit fn (compiled 64-bit into o) compiled -m32 -S as well (its 32-bit twin, the 32-bit build's flags).  Every
    data object of the two must have the same size (a pointer the game stores is a 4-byte slot, include/p32.h), but the
    refactor's own objects that are not in the reference image (NATIVE64: native, placed behind the ordered objects);
    a stored pointer not converted is a problem (STORAGE64).  A data-only unit (no function) becomes its 32-bit twin
    assembled as an x86-64 object (the initial bytes of its slots: R_X86_64_32 relocations); a code unit, or a data-only
    unit holding a native object, with an initialised slot is assembled from its 64-bit assembly with those objects' sections and the literals they name
    taken from the twin (each assembled by the compiler's own assembler: clang writes directives gas does not know)"""
    k = (h.compiler, h.linear)
    if k not in _H32: _H32[k] = H.Host(cc=h.compiler, linear=h.linear)
    h32 = _H32[k]
    s32 = os.path.splitext(o)[0] + '.32.s'
    fl = h32.cflags(prog, True, signed) + extra + ['-fdata-sections', '-g0', '-fno-asynchronous-unwind-tables']
    if h.compiler == 'clang': fl = [f for f in fl if f not in ('-fpermissive', '-malign-data=abi', '-fno-toplevel-reorder')] + ['-Wno-everything', '-fno-builtin'] + ['-fno-addrsig']
    p = subprocess.run(H.harden([h.compiler] + PREFIX_MAP + fl + ['-S', fn, '-o', s32]), capture_output=True, text=True, errors='replace')
    if p.returncode: log.append('%s (32-bit twin): %s' % (os.path.basename(fn), p.stderr.strip()[-400:])); return False
    t32 = open(s32, encoding='latin-1').read()
    o32 = os.path.splitext(o)[0] + '.32.o'
    if not run([h.compiler, '-m32', '-c', s32, '-o', o32], log): return False
    z64, z32 = _secsizes(o), _secsizes(o32)
    refmap = T.mapinfo(prog, T.reference.map_path(prog)); native = False
    for x in sorted(z32):
        if x in z64 and z64[x] != z32[x]:
            if x in refmap: STORAGE64.setdefault(prog, []).append('%s: %s %d bytes in 64 bits, %d in 32' % (os.path.relpath(fn, ROOT), x, z64[x], z32[x]))
            else: NATIVE64.setdefault(prog, set()).add(x); native = True
    funcs = [w for w in (l.split() for l in subprocess.run(['nm', o], capture_output=True, text=True).stdout.splitlines()) if len(w) == 3 and w[1] in 'Tt']
    if not funcs and not native:               # a data-only unit: the 32-bit build's data, as an x86-64 object
        return run([h.compiler, '-m64', '-c', s32, '-o', o], log)
    secs, order, glob = _sections_s(t32)
    slots = [x for x in order if re.match(r'\.(data|rodata)\.[A-Za-z_]\w*$', x) and x.split('.', 2)[2] in z64
             and z64[x.split('.', 2)[2]] == z32.get(x.split('.', 2)[2]) and any(re.match(r'\s*\.long\s+[A-Za-z_.]', l) for l in secs[x])]
    if not slots: return True
    # the 64-bit assembly with those sections from the twin (its local labels renamed, the literal sections they name added)
    s64 = os.path.splitext(o)[0] + '.64.s'
    fl64 = h.cflags(prog, True, signed) + extra + ['-fdata-sections'] + B64_GAME
    if h.compiler == 'clang': fl64 = [f for f in fl64 if f not in ('-fpermissive', '-malign-data=abi', '-fno-toplevel-reorder')] + ['-Wno-everything', '-fno-builtin'] + ['-fno-addrsig']
    p = subprocess.run(H.harden([h.compiler] + PREFIX_MAP + fl64 + ['-S', fn, '-o', s64]), capture_output=True, text=True, errors='replace')
    if p.returncode: log.append('%s (64-bit assembly): %s' % (os.path.basename(fn), p.stderr.strip()[-400:])); return False
    secs64, order64, glob64 = _sections_s(open(s64, encoding='latin-1').read())
    ren = lambda l: re.sub(r'\.L([A-Za-z_.0-9]+)', r'.L32_\1', l)     # local labels (gcc .LCn, clang .L.str.n)
    out = []
    for x in order64:
        if x in slots: continue
        out.append('\t.section\t%s' % x if x not in ('.text', '.data', '.bss') else '\t' + x)
        for l in secs64[x]:
            out.append(l)
    slotnames = {x.split('.', 2)[2] for x in slots}
    for g, l in glob64.items():
        if g not in slotnames: out.append(l)
    named = set()
    for x in slots:
        nm = x.split('.', 2)[2]
        out.append('\t.globl\t%s' % nm if nm in glob else '')
        out.append('\t.section\t%s,"aw"' % x)
        for l in secs[x]:
            out.append(ren(l)); named |= set(re.findall(r'\.L[A-Za-z_.0-9]+', l))
    for x in order:                             # the literals the slots name
        if x.startswith('.rodata') and x not in slots and any(re.match(r'\.L[A-Za-z_.0-9]+:', l.strip()) and l.strip()[:-1] in named for l in secs[x]):
            out.append('\t.section\t%s' % x)
            out += [ren(l) for l in secs[x]]
    sm = os.path.splitext(o)[0] + '.merged.s'
    open(sm, 'w', encoding='latin-1').write('\n'.join(out) + '\n')
    print('  64-bit: %s: %s from the 32-bit compile' % (os.path.relpath(fn, ROOT) if fn.startswith(ROOT) else os.path.basename(fn), ' '.join(x.split('.', 2)[2] for x in slots)))
    return run([h.compiler, '-m64', '-c', sm, '-o', o], log)

def bits64_native(prog, d):
    """the refactor's own objects holding native pointers in the 64-bit build (bits64_twin): not placed in the map's order"""
    return set(NATIVE64.get(prog, ()))

def direct_check(prog, objs, srcof, log):
    """lane 5.K: no object of the direct program references a DOS / BIOS / DPMI / mouse driver / interrupt service; port I/O
    only by the VGA code (lane 5.T: none); no object of src/platform/dos (5.T: nor of src/platform/video, nor the VGA guard),
    no service of the VGA model referenced.  Prints the line `direct backend: ...`"""
    bad, ports = [], {}
    o2n = {v: k for k, v in names_of(prog).items()}
    for o in objs:
        u = H.nm(o)[1]; src = srcof.get(o, os.path.basename(o))
        if src.startswith(NATIVE_SKIP) or src == 'src/platform/host/mousecb.c': bad.append('%s: an object of the DOS backend or of the VGA' % src)
        for n in sorted(u & FORBIDDEN - VGA_ALLOWED.get(src, set())): bad.append('%s references %s' % (src, n))
        for n in sorted(n for n in u if o2n.get(n, n) in VGA_MODEL): bad.append('%s references %s of the VGA model' % (src, o2n.get(n, n)))
        for n in sorted(n for n in u if o2n.get(n, n) in DRIVER_UNITS): bad.append('%s references %s (the mouse driver\'s units)' % (src, o2n.get(n, n)))
        p = u & PORT_IO
        if p: ports[src] = p
    for src in sorted(ports):
        if src not in PORT_IO_FILES: bad.append('%s does port I/O (%s) and is not VGA code' % (src, ' '.join(sorted(ports[src]))))
    planar = planar_check(objs, srcof, bad, prog)
    sound = ail_check(prog, objs, srcof, bad)
    if bad:
        log.append('direct backend %s: %s' % (prog, '; '.join(bad)))
        print('direct backend %s: FAIL %s' % (prog, '; '.join(bad)))
        return False
    print('direct backend %s: %d objects, no DOS / BIOS / DPMI / mouse driver / interrupt service referenced; port I/O only in %s; no VGA model; mouse in screen units; %s; %s' %
          (prog, len(objs), ', '.join(sorted(ports)) or 'no object', sound, planar))
    return True

def above_platform(src):
    return src.startswith('src/') and not src.startswith('src/platform/')

def planar_check(objs, srcof, bad, prog=None):
    """lane 5.O: above the platform no VGA address or port in the source (vga_literals) and no planar name referenced
    (PLANAR) but by the files of PLANAR_LEFT, each of which must still need it; with the literal rule's self-check.
    Lane 5.S: the game's objects carry the original names (names/CODEn.csv), so a planar name of the database
    (pf_video_set_plane_mask = FUN_0004395c, g_view_page_base) is matched under its original name too.
    Returns the report's words"""
    for text, n in VGA_LITERAL_CASES:
        if len(vga_literals(text)) != n: bad.append('VGA LITERAL RULE BROKEN: %r gives %d, not %d' % (text, len(vga_literals(text)), n))
    left = {}
    new_of = {}
    if prog:
        for new, orig in names_of(prog).items():
            if new in PLANAR: new_of[orig] = new
    for o in objs:
        src = srcof.get(o, os.path.basename(o))
        if not above_platform(src): continue
        text = open(os.path.join(ROOT, src), encoding='latin-1').read()
        names = {n[1:] if n.startswith('_') else n for n in H.nm(o)[1] | H.nm(o)[0]}
        names = {new_of.get(n, n) for n in names}
        u = names & PLANAR
        # the drawing code: a file that includes the video headers or names a video service (elsewhere such numbers are
        # the game's own: 0xa0000 is ten cells in 16.16 for the spells and monsters)
        if re.search(r'#\s*include\s*"(?:vram|colscale|pf_video)\.h"', text) or u or any(n.startswith('pf_video_') for n in names):
            lit = vga_literals(text)
            if lit: bad.append('%s writes VGA addresses / ports (%s)' % (src, ' '.join(sorted(set(lit)))))
        if u:
            if src in PLANAR_LEFT: left[src] = u
            else: bad.append('%s references the planar video (%s)' % (src, ' '.join(sorted(u))))
    progfiles = {srcof.get(o) for o in objs}
    for src in PLANAR_LEFT:
        if src in progfiles and src not in left: bad.append('%s no longer references the planar video: take it out of PLANAR_LEFT' % src)
    return 'above the platform no VGA address or port in the source; planar video only in %s' % (', '.join(sorted(left)) or 'no object')

def ail_rule(prog, objs, srcof, iface_defs):
    """lane 5.N: [(object source, problem)] of the AIL rule for the program's objects: nothing of src/thirdparty/ail,
    no symbol whose name starts with ail_, no symbol of the AIL run-time (names database area lib:ail) but the
    interface's pf_audio_* names, and each pf_audio_* name referenced defined by the interface's object (iface_defs)"""
    o2n = {v: k for k, v in names_of(prog).items()}; area = areas_of(prog); bad = []
    for o in objs:
        src = srcof.get(o, os.path.basename(o))
        if src.startswith(AIL_DIR): bad.append((src, 'an object of the AIL run-time')); continue
        if src == AUDIO_IF_C: continue
        for n in sorted(H.nm(o)[1]):
            base = n[1:] if n.startswith('_') and n[1:] in o2n else n
            new = o2n.get(base, base)
            if new.startswith('ail_'): bad.append((src, 'references %s (%s)' % (new, n)))
            elif new.startswith('pf_audio_'):
                if n not in iface_defs: bad.append((src, 'references %s (%s), which %s does not define' % (new, n, AUDIO_IF_C)))
            elif area.get(base, '').startswith('lib:ail'): bad.append((src, 'references %s (%s) of the AIL run-time' % (new, n)))
    return bad

def ail_check(prog, objs, srcof, bad):
    """the AIL rule (ail_rule) on the program, with its self-check: the same objects with an interface object that
    defines nothing must be refused (every program calls the sound interface); returns the report's words"""
    aobj = [o for o in objs if srcof.get(o) == AUDIO_IF_C]
    if len(aobj) != 1: bad.append('%s: %d objects of %s' % (prog, len(aobj), AUDIO_IF_C)); return 'sound: FAIL'
    defs = H.nm(aobj[0])[0]
    found = ail_rule(prog, objs, srcof, defs)
    for src, why in found: bad.append('%s %s' % (src, why))
    used = {n for o in objs if o != aobj[0] for n in H.nm(o)[1] & defs}
    if not ail_rule(prog, objs, srcof, set()): bad.append('%s: AIL RULE BROKEN (an interface object defining nothing passes)' % prog)
    return 'sound only through pf_audio.h (%d of its names referenced, defined by %s; no AIL object, no ail_ symbol)' % (len(used), os.path.basename(AUDIO_IF_C))

def shared_objects(h, log, cc):
    d = os.path.join(OUT, 'shared'); os.makedirs(d, exist_ok=True); out = []
    inc = ['-I', os.path.join(ROOT, SDLDIR), '-I', os.path.join(ROOT, 'src', 'platform', 'native'), '-I', os.path.join(ROOT, 'src', 'platform', 'host'), '-I', os.path.join(ROOT, 'src', 'platform', 'audio'), '-I', os.path.join(ROOT, 'tools', 'port', 'include')] + sdl_cflags()
    inc += ['-I', h.headers('CODE.2')]          # lane 6.H: include/fixes.h of the build's FIX set (FIX_B1131: the game pad in sdl.c, events.c, main.c), last
    for f in SHARED_C:
        if NATIVE and f == 'src/platform/sdl/machine.c': f = 'src/platform/native/events.c'
        if NATIVE and f == 'src/platform/host/vga.c': f = 'src/platform/native/display.c'    # lane 5.T: no VGA model
        o = os.path.join(d, os.path.basename(os.path.dirname(f)) + '_' + os.path.basename(f)[:-2] + '.o')
        warn = ['-Wall', '-Wextra', '-Werror'] if f.startswith((SDLDIR, 'src/app/', 'src/platform/native/')) else ['-w']
        if not run([cc, M(), '-std=gnu99', '-O2', '-g', '-fno-pie', '-fno-strict-aliasing'] + warn + inc + ['-c', os.path.join(ROOT, f), '-o', o], log): return None
        out.append(o)
    for f in AUDIO_C:
        o = os.path.join(d, f[:-2] + '.o')
        if not run([cc, M(), '-std=c99', '-O2', '-fno-pie', '-Wall', '-Wextra', '-Werror', '-I', os.path.join(ROOT, 'src', 'platform', 'audio'), '-c', os.path.join(ROOT, 'src', 'platform', 'audio', f), '-o', o], log): return None
        out.append(o)
    cxx = 'clang++' if cc == 'clang' else 'g++'
    o = os.path.join(d, 'pfa_opl.o')
    if not run([cxx, M(), '-std=c++14', '-O2', '-fno-pie', '-I', os.path.join(ROOT, 'src', 'platform', 'audio'), '-isystem', os.path.join(ROOT, 'src', 'thirdparty', 'ymfm'), '-c', os.path.join(ROOT, 'src', 'platform', 'audio', 'pfa_opl.cpp'), '-o', o], log): return None
    out.append(o)
    for f in YMFM:
        o = os.path.join(d, f[:-4] + '.o')
        if not run([cxx, M(), '-std=c++14', '-O2', '-fno-pie', '-w', '-c', os.path.join(ROOT, 'src', 'thirdparty', 'ymfm', f), '-o', o], log): return None
        out.append(o)
    if NATIVE:                                  # lane 5.K: the shared layer needs no DOS service either
        bad = ['%s references %s' % (os.path.basename(o), n) for o in out for n in sorted(H.nm(o)[1] & (FORBIDDEN | PORT_IO | VGA_MODEL))]
        if bad: print('direct backend shared layer: FAIL %s' % '; '.join(bad)); return None
        print('direct backend shared layer: %d objects, no DOS / BIOS / DPMI / mouse driver / interrupt service or port I/O referenced' % len(out))
    os.makedirs(h.root, exist_ok=True)          # lane 5.G: a compiler whose host build was never made (clang)
    sh = h.dosshim(log)
    return (out, sh) if sh else None

def build(cc='gcc', verbose=False):
    t0 = time.time(); log = []
    import sdlfacts                             # lane 6.B: the DOS build's facts recorded (or, --standalone, replayed)
    if STANDALONE:
        sdlfacts.replay(T, HP); rec = None
        import dosfacts; sys.addaudithook(dosfacts._guard)   # lane 6.U: no file of the DOS build opened, no DOS tool started
    else:
        for p in ('CODE.1', 'CODE.2'):
            if not os.path.exists(os.path.join(T.bdir(p), 'link', 'OBJECTS.TXT')): raise SystemExit('%s missing: run make IMPL=c first' % os.path.relpath(T.bdir(p), ROOT))
        T.reference.require()
        rec = sdlfacts.Recorder(T, HP); rec.install()
    h = H.Host(cc=cc, linear=bool(NATIVE), m64=bool(BITS64))   # lane 5.O: the direct build's game objects with PF_VIDEO_LINEAR
    h.native = bool(NATIVE)                     # lane 5.T: and PF_VIDEO_NATIVE (no VGA: include/vram.h)
    cc1 = h.cc                                  # lane 6.B: no checkout path in the objects (PREFIX_MAP)
    h.cc = lambda flags, src, obj, log: cc1(PREFIX_MAP + flags, src, obj, log)
    if SAN:                                     # the game's objects and the glue: sanitizer flags without global redzones
        cc0 = h.cc
        h.cc = lambda flags, src, obj, log: cc0(flags + (san_flags(cc, True) if src.endswith('.c') else []), src, obj, log)
    if not subprocess.run(['pkg-config', '--exists', 'sdl3']).returncode == 0: raise SystemExit('SDL3 not found (pkg-config sdl3)')
    os.makedirs(OUT, exist_ok=True)
    sh = shared_objects(h, log, cc)
    if not sh: print('\n'.join(log)); return 1
    shared, dosshim = sh
    libdir = subprocess.run(['pkg-config', '--variable=libdir', 'sdl3'], capture_output=True, text=True).stdout.strip()
    lib32 = [x for x in (() if BITS64 else ('/usr/lib32',)) + (libdir,) if os.path.exists(os.path.join(x, 'libSDL3.so'))]
    extra = {p: ([], []) for p in ('CODE.1', 'CODE.2')}
    exe = os.path.join(OUT, 'ravenloft')
    main_o = [o for o in shared if o.endswith('sdl_main.o')]
    for attempt in range(3):
        rels = {}; STORAGE64.clear(); NATIVE64.clear()
        for p in ('CODE.1', 'CODE.2'):
            d = os.path.join(OUT, T.PDIR[p])
            if os.path.isdir(d): shutil.rmtree(d)
            os.makedirs(d)
            r = build_program(h, p, d, log, *extra[p])
            if not r: print('SDL program %s: BUILD-FAIL  %s' % (p, '; '.join(log[-3:]))); return 1
            rels[p] = r
        if BITS64:                              # lane 5.U: every stored pointer a slot (bits64_twin)
            for p in ('CODE.1', 'CODE.2'):
                for x in STORAGE64.get(p, []): print('64-bit storage %s: %s' % (p, x))
                print('64-bit %s: %d data objects not converted, %d native objects of the refactor (%s)' % (p, len(STORAGE64.get(p, [])), len(NATIVE64.get(p, ())), ' '.join(sorted(NATIVE64.get(p, ())))))
            if any(STORAGE64.values()): print('SDL program: BUILD-FAIL  pointer storage not converted (include/p32.h)'); return 1
        # the shared layer: the machine's definitions ahead of dosshim's (the first definition wins)
        # lane 6.B: -rpath $ORIGIN - a libSDL3.so.0 beside the program first (the release archive's, tools/ci/package.sh)
        lk = ['g++' if cc == 'gcc' else 'clang++', M(), '-no-pie', '-Wl,-rpath,$ORIGIN', '-o', exe, rels['CODE.1'], rels['CODE.2']] + main_o + \
             [o for o in shared if o not in main_o] + [dosshim, '-Wl,--allow-multiple-definition'] + (['-fsanitize=address,undefined'] if SAN else []) + ['-L' + x for x in lib32] + ['-lSDL3', '-lm', '-lpthread']
        p_ = subprocess.run(lk, capture_output=True, text=True, errors='replace')
        if not p_.returncode: break
        und = sorted(set(re.findall(r"undefined reference to `([^']+)'", p_.stderr)))
        if not und or attempt == 2:
            print('SDL program: LINK-FAIL  %s' % ('undefined: ' + ' '.join(und[:20]) if und else p_.stderr.strip()[-800:])); return 1
        for p in ('CODE.1', 'CODE.2'):
            u = H.nm(rels[p])[1] & set(und)
            mi = T.mapinfo(p); refmap = T.mapinfo(p, T.reference.map_path(p))
            for n in sorted(u):
                s_, off, z = mi.get(n, (1, 0, 4))
                if s_ == 2: extra[p][1].append((n, z, T.image_bytes(p, h.cfg, s_, off, z) if n in refmap else None))
                else: extra[p][0].append(n)
    for p in ('CODE.1', 'CODE.2'):
        print('SDL program %s: %d code stubs (%s), %d data stubs' % (p, len(extra[p][0]), ' '.join(extra[p][0][:10]), len(extra[p][1])))
    if NATIVE and any(extra[p][0] for p in extra):   # lane 5.T: every function the direct program calls is defined (a stub ends the run)
        print('direct backend: FAIL code stubs %s' % ' '.join(n for p in extra for n in extra[p][0])); return 1
    if rec: print('SDL program: the DOS build\'s facts it used in %s (tools/port/sdlfacts.py)' % os.path.relpath(rec.save(OUT), ROOT))
    print('SDL program: %s %d bytes (%s %s, SDL3 %s, %s backend%s, %.0f s)' % (os.path.relpath(exe, ROOT), os.path.getsize(exe), cc, M(),
          subprocess.run(['pkg-config', '--modversion', 'sdl3'], capture_output=True, text=True).stdout.strip(), 'direct' if NATIVE else 'machine', ', FIX=' + H.fixes.tag(H.FIX) if H.FIX else '', time.time() - t0) + (' [standalone: the committed facts link/sdl, no DOS build]' if STANDALONE else ''))
    return 0

if __name__ == '__main__':
    a = sys.argv[1:]
    cc = next((x.split('=', 1)[1] for x in a if x.startswith('--cc=')), 'gcc')
    if '--backend=direct' in a: NATIVE.append(1); OUT = os.path.join(ROOT, 'build', 'sdl-direct')
    elif not all(x in ('--backend=machine',) or not x.startswith('--backend') for x in a): raise SystemExit('--backend=machine|direct')
    if '--bits=64' in a:                         # lane 5.U: build/sdl-direct-64[-clang]
        if not NATIVE: raise SystemExit('--bits=64: the direct backend only')
        BITS64.append(1); OUT += '-64'
    H.FIX[:] = H.fixes.parse(next((x.split('=', 1)[1] for x in a if x.startswith('--fix=')), ''))
    if '--standalone' in a:                      # lane 6.B: build/sdl-direct[-64]-standalone, no DOS build needed
        if not NATIVE: raise SystemExit('--standalone: the direct backend only')
        STANDALONE.append(1); OUT += '-standalone'
    # lane 5.X: build/sdl-san-direct-64[-clang]; lane 6.U: with --standalone build/sdl-san-direct-64-standalone (the lean gate's)
    if '--sanitize' in a: SAN.append(1); H.ROOT_TAG[:] = ['-san']; OUT = os.path.join(ROOT, 'build', 'sdl-san' + ('-direct' if NATIVE else '') + ('-64' if BITS64 else '') + ('-standalone' if STANDALONE else '') + ('-clang' if cc == 'clang' else ''))
    elif cc == 'clang': OUT += '-clang'          # lane 5.M: the clang build beside the gcc one (build/sdl[-direct]-clang)
    OUT += H.fixes.suffix(H.FIX)                 # phase 6: build/sdl-direct-fix
    if '--harden' in a:                          # lane 6.F: the distribution hardening flags (hosttest.HARDEN), build/...-hardened
        H.HARDEN.append(1); OUT += '-hardened'
    if H.FIX: H.fixes.stamp(OUT, H.FIX)
    sys.exit(build(cc, '-v' in a))
