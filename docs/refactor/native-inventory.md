# The platform interface without DOS: inventory and plan of the direct backend (phase 5, lane 5.K; sound: lane 5.N)

docs/REFACTOR.md 6.6 "Status: 5.K".  The SDL program of lanes 5.F / 5.G runs the DOS backend (src/platform/dos) on a
model of the PC (src/platform/sdl/machine.c).  Lane 5.K adds a second, direct implementation of the platform interface
(src/platform/native: native.c per program, events.c once), built by `make SDL=1 BACKEND=direct`
(build/sdl-direct/ravenloft).  This file is its inventory: every symbol the engine, res and game layers of a program
take from the DOS backend, and what the direct backend does for each.

## 1. Numbers

Counted from the objects of the SDL build (`nm`: every symbol defined by an object of src/platform/dos and referenced
by an object of another directory; the calls the SDL build routes through the glue - pf_ticks, pf_input_poll,
pf_key_pending, pf_key_take_space, pf_mouse_read_status - counted as the calls they are):

| | CODE.1 | CODE.2 | both programs (distinct names) |
|---|---|---|---|
| symbols the other layers take from the platform (5.K: 73 / 88 / 91) | 63 | 75 | 78 |
| of them functions declared in include/pf_*.h or c1pf.h / c2pf.h (5.K: 62 / 78 / 80) | 56 | 69 | 71 |
| of them variables (the tick count the engine shares with the backend; 5.K: 5, the key state too) | 1 | 1 | 1 |
| of them functions of the mode-X module declared elsewhere (c1gfx.h / c2gfx.h) | 6 | 5 | 6 |
| video: vga_modex.c on the machine build; lane 5.T: src/platform/native/video.c on the direct build | 25 | 25 | 26 |
| shared, in src/platform/common (pfhost.c; lane 5.M: heap.c, fileio.c; 5.K: 3) | 13 | 14 | 14 |
| defined by the direct backend (native.c; g_ticks included; 5.K: 45 / 60 / 62) | 25 | 36 | 38 |

Lane 5.M moved the key state machine out of the platform into the engine's input layer (src/engine/input/keyread.c,
keystate_data.c, keyev.c: CODE.1 10, CODE.2 13 symbols - the readers, the four key variables, pf_input_poll - that are
no longer the platform's) and the checked heap and the file handle wrappers into src/platform/common (section 3).
native.c: 295 lines (5.K) -> 184.

Besides these, native.c defines what the shared files call inside the backend: pf_key_peek and pf_key_wait (keyev.c's
readers), the host table's callers (pf_host_* are pfhost.c's), pf_mouse_event_callback (lane 5.T: native.c's own guard
around the mouse event calls it; before, the VGA guard host/mousecb.c), pf_mouse_present / pf_mouse_button_count /
pf_mouse_is_swift, pf_mem_fatal_error, pf_find_first / pf_find_next / pf_find_attr, pf_drive_get / pf_drive_set (lane
5.T: no longer _disable / _enable - the mode-X code that called them is not linked).  Of the DOS backend's objects (CODE.1 15, CODE.2 17 C objects; mouse_cb.asm and vga_modex.asm
are not built in the host configurations) the direct program linked one: vga_modex.c - since lane 5.S in
src/platform/video (the platform's VGA code, section 7 item 4), so the direct program links no object of
src/platform/dos; lane 5.T: nor vga_modex.c, the VGA model src/platform/host/vga.c or its mouse guard mousecb.c - the
direct program has no VGA (section 9, "Result (lane 5.T)").

The build checks it (tools/port/sdlprog.py direct_check, the line `direct backend CODE.n:` of `make SDL=1
BACKEND=direct`): no object of either program and no object of the shared layer references int386 / int386x / intdos /
segread, _dos_getvect / _dos_setvect, _disable / _enable (lane 5.T: no exception left), _harderr, _dos_allocmem /
_dos_freemem, the interrupt-flag pragmas (flags_save_cli, flags_load, input_irq_off / _restore), the int 33h pragmas
(ms_*, mouse_*, motion_read), sound / nosound / delay, the BIOS data area (pf_bios_data8 / 32), the mouse driver's
callback stub or dos_print; port I/O (inp, outp, inpw, outpw) (lane 5.T: none; before only in the VGA code), no service
of the VGA model (lane 5.T, VGA_MODEL: its memory accesses and register services, bios_video, pf_vga_*, the VGA guard,
g_vga_state), no planar name above the platform (PLANAR, section 9), and (lane 5.T) no code stub: every function the
program calls is defined.  Result (lane 5.T): CODE.1 67 objects, CODE.2 152 objects, shared layer 19 objects: none.

## 2. The symbols, one by one

Programs: 1 = CODE.1, 2 = CODE.2.  Users: the directories under src/ whose objects reference the symbol.

| symbol | DOS backend file | programs | users | direct backend |
|---|---|---|---|---|
| `pf_critical_error_install` | criterr.c | 1 2 | engine/core | native.c: nothing (no DOS critical errors) |
| `pf_boot_ticks` | file.c | 1 2 | engine/core engine/gfx | native.c: the time of day in ticks (events.c; lock step 0) |
| `pf_dir_make` | file.c | 2 | res | native.c: the DOS file's C again (file.c) |
| `pf_dos_print` | file.c | 1 2 | app engine/core engine/ui | native.c: the same '$' handling, written to stdout |
| `pf_file_close` | file.c -> common/fileio.c | 1 2 | engine/audio engine/cine engine/core engine/gfx res | shared (lane 5.M): src/platform/common/fileio.c |
| `pf_file_create` | file.c -> common/fileio.c | 1 2 | res | shared (lane 5.M): src/platform/common/fileio.c |
| `pf_file_delete` | file.c -> common/fileio.c | 1 2 | res | shared (lane 5.M): src/platform/common/fileio.c |
| `pf_file_exists` | file.c -> common/fileio.c | 2 | app | shared (lane 5.M): src/platform/common/fileio.c |
| `pf_file_open_read` | file.c -> common/fileio.c | 1 2 | app engine/audio engine/cine engine/core engine/gfx res | shared (lane 5.M): src/platform/common/fileio.c |
| `pf_file_open_rw` | file.c -> common/fileio.c | 1 2 | res | shared (lane 5.M): src/platform/common/fileio.c |
| `pf_file_read` | file.c -> common/fileio.c | 1 2 | engine/audio engine/cine engine/core engine/gfx res | shared (lane 5.M): src/platform/common/fileio.c |
| `pf_file_seek` | file.c -> common/fileio.c | 1 2 | engine/cine engine/gfx res | shared (lane 5.M): src/platform/common/fileio.c |
| `pf_file_seek_entry` | file.c -> common/fileio.c | 1 2 | res | shared (lane 5.M): src/platform/common/fileio.c |
| `pf_file_size` | file.c | 1 2 | engine/audio res | native.c: the DOS file's C again (file.c) |
| `pf_file_write` | file.c -> common/fileio.c | 1 2 | engine/core res | shared (lane 5.M): src/platform/common/fileio.c |
| `pf_irq_restore` | intflag.c | 1 2 | engine/input | native.c: releases it; an entry point |
| `pf_irq_save` | intflag.c | 1 2 | engine/input | native.c: holds the delivery (events.c pfn_hold); same return values |
| `pf_irq_install` | irq.c | 1 2 | engine/core | native.c: attaches the tick / key handlers to events.c |
| `pf_irq_uninstall` | irq.c | 1 2 | engine/core | native.c: detaches them |
| `pf_key_clear_held` | irq.c -> src/engine/input/keyread.c | 1 2 | engine/core | engine (lane 5.M): keyread.c, linked by both backends |
| `pf_key_held_add` | irq.c -> src/engine/input/keyread.c | 1 2 | engine/input | engine (lane 5.M): keyread.c, linked by both backends |
| `pf_key_held_remove` | irq.c -> src/engine/input/keyread.c | 1 2 | engine/input | engine (lane 5.M): keyread.c, linked by both backends |
| `pf_key_is_down` | irq.c -> src/engine/input/keyread.c | 2 | app | engine (lane 5.M): keyread.c, linked by both backends |
| `pf_key_pending` | irq.c -> src/engine/input/keyread.c | 1 2 | engine/core | engine (lane 5.M): keyread.c, linked by both backends |
| `pf_key_restore_last` | irq.c -> src/engine/input/keyread.c | 1 2 | app engine/core | engine (lane 5.M): keyread.c, linked by both backends |
| `pf_key_take_space` | irq.c -> src/engine/input/keyread.c | 2 | app | engine (lane 5.M): keyread.c, linked by both backends |
| `pf_shift_state` | irq.c -> src/engine/input/keyread.c | 2 | app | engine (lane 5.M): keyread.c, linked by both backends |
| `pf_ticks` | irq.c | 1 2 | engine/core engine/view res | native.c: the DOS file's C again (irq.c) |
| `pf_ticks_set` | irq.c | 1 2 | engine/core | native.c: the DOS file's C again (irq.c) |
| `g_kbd_key` | irq_data.c -> src/engine/input/keystate_data.c | 1 2 | engine/input | engine (lane 5.M): keystate_data.c, at the DOS map's place |
| `g_kbd_last_move_key` | irq_data.c -> src/engine/input/keystate_data.c | 1 2 | engine/input | engine (lane 5.M): keystate_data.c, at the DOS map's place |
| `g_kbd_shift` | irq_data.c -> src/engine/input/keystate_data.c | 1 2 | engine/input | engine (lane 5.M): keystate_data.c, at the DOS map's place |
| `g_kbd_space_flag` | irq_data.c -> src/engine/input/keystate_data.c | 1 2 | engine/input | engine (lane 5.M): keystate_data.c, at the DOS map's place |
| `g_ticks` | irq_data.c | 1 2 | engine/core | native.c defines it (the engine clock counts it) |
| `pf_input_poll` | keyev.c | 1 2 | engine/input | engine (lane 5.M): src/engine/input/keyev.c (5.K: src/platform/common) |
| `pf_dosmem_alloc` | mem.c | 1 2 | engine/audio | native.c: an ordinary zeroed block (events.c), the DPMI rounding kept |
| `pf_dosmem_free` | mem.c | 1 2 | engine/audio | native.c: frees it |
| `pf_mem_alloc` | mem.c -> common/heap.c | 1 2 | engine/audio engine/cine engine/core engine/gfx engine/ui res thirdparty | shared (lane 5.M): src/platform/common/heap.c |
| `pf_mem_free` | mem.c -> common/heap.c | 1 2 | app engine/audio engine/cine engine/core engine/gfx engine/ui res | shared (lane 5.M): src/platform/common/heap.c |
| `pf_mouse_read_status` | mouse.c | 1 2 | engine/core engine/gfx engine/input | native.c: the DOS file's C again (mouse.c) |
| `pf_mouse_reset` | mouse.c | 1 2 | engine/core engine/gfx engine/input | native.c: the DOS file's C again (mouse.c) |
| `pf_mouse_set_pos` | mouse.c | 1 2 | engine/gfx engine/input | native.c: the DOS file's C again (mouse.c) |
| `pf_mouse_set_range_x` | mouse.c | 1 2 | engine/core engine/gfx engine/input | native.c: the DOS file's C again (mouse.c); lane 5.X: the engine calls pf_mouse_set_cols (pixels), on DOS a macro of this; native.c has pf_mouse_set_cols only |
| `pf_mouse_set_range_y` | mouse.c | 1 2 | engine/core engine/gfx engine/input | native.c: the DOS file's C again (mouse.c) |
| `pf_mouse_is_swift` | mousedrv.c | 1 2 | engine/input | native.c: the DOS file's C again (mousedrv.c) |
| `pf_mouse_present` | mousedrv.c | 1 2 | engine/core engine/gfx engine/input | native.c: the DOS file's C again (mousedrv.c) |
| `pf_host_fatal` | pfhost.c | 1 2 | res | shared: src/platform/common/pfhost.c (moved, objects unchanged) |
| `pf_set_host_ops` | pfhost.c | 1 2 | engine/core | shared: src/platform/common/pfhost.c (moved, objects unchanged) |
| `pf_printer_flush` | printer.c | 2 | engine/core | native.c: the DOS file's C again (printer.c) |
| `pf_printer_put` | printer.c | 2 | engine/core | native.c: the DOS file's C again (printer.c) |
| `pf_printer_ready` | printer.c | 2 | engine/core | native.c: 0 (no printer; the machine BIOS: busy) |
| `pf_printer_stream` | printer.c | 2 | engine/core | native.c: the DOS file's C again (printer.c) |
| `pf_dir_change` | services.c | 2 | res | native.c: the DOS file's C again (services.c) |
| `pf_disk_free` | services.c | 2 | app | native.c: the DOS file's C again (services.c) |
| `pf_file_delete_fcb` | services.c | 2 | res | native.c: the DOS file's C again (services.c) |
| `pf_find_more` | services.c | 2 | res | native.c: the DOS file's C again (services.c) |
| `pf_find_open` | services.c | 2 | res | native.c: the DOS file's C again (services.c) |
| `pf_irq_disable` | services.c | 1 | engine/gfx | native.c: holds the delivery |
| `pf_irq_enable` | services.c | 1 | engine/gfx | native.c: releases it; an entry point |
| `pf_mixer_write` | services.c | 2 | engine/core | native.c: nothing (no sound card) |
| `pf_mouse_get_motion` | services.c | 2 | engine/input | native.c: the motion counted by events.c |
| `pf_mouse_install_callback` | services.c | 1 2 | engine/input | native.c: attaches the mouse entry to events.c (the VGA guard host/mousecb.c around it) |
| `pf_speaker_off` | services.c | 1 2 | engine/core | native.c: nothing |
| `pf_speaker_on` | services.c | 1 2 | engine/core | native.c: nothing (no PC speaker; the machine path: a counted no-op too) |
| `pf_video_blit` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_blit_clip` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_blit_remap` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_blit_shaded` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_blit_shaded_clip` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_copy_page` | vga_modex.c | 1 2 | engine/cine engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_copy_rect` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_draw_line` | vga_modex.c | 1 2 | engine/gfx engine/ui | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_fill_rect` | vga_modex.c | 1 2 | engine/cine engine/gfx engine/view | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_pixel_address` | vga_modex.c | 1 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_put_pixel` | vga_modex.c | 2 | engine/cine | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_read_rect` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_scroll_cols` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_scroll_rows` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_set_draw_page` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_set_mode` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_set_palette` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_set_split_row` | vga_modex.c | 1 2 | engine/gfx engine/ui | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_set_text_mode` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_show_page` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_sprite_data_size` | vga_modex.c | 1 2 | engine/gfx res | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_sprite_flip` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_sprite_mirror` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_sprite_remap` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_sprite_store_chunky` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_write_rect` | vga_modex.c | 1 2 | engine/gfx | video.c (lane 5.T; before: the mode-X C reference on the VGA model) |
| `pf_video_page_base` | vpage.c | 2 | engine/view | video.c (lane 5.T): the view's page handle, page << 16 (before: native.c, the VGA window's address) |

## 3. Shared or written again, and the proof

*Shared* (one source, linked by both backends; moved from src/platform/dos to src/platform/common, which is part of
the platform layer and belongs to no backend):
- `pfhost.c` - the host table (pf_set_host_ops, pf_host_*): the platform's upward half, no DOS in it.
- `keyev.c` - pf_input_poll over the key readers (lane 5.M: moved on to src/engine/input with the readers).
Both are `@modular` files without an original, so the move changes no object: gate b4 after the move CODE1 397 /
CODE2 722 equivalent, 0 different (as before); the modular, IMPL=c, OW2 and host builds compile them from the new
path (link/modular/CODE<n>/order.txt, tests/manifest.txt, the fake's `replaces` line, tools/refactor/isrshared.py).

*Moved by lane 5.M* (fragments of the original modules, moved unchanged: the exact build's module texts are the same,
two fragments of m17f50 / m40700 split, the numbers behind shifted; gate b4 CODE1 397 / CODE2 722 equivalent, 0
different, no phase-4 list entry; tools/refactor/testrun.py MOVED_OUT: a test or the fake backend that names the DOS
file links / takes out the moved code with it, as the reference's module object holds it):
- into the engine's input layer, src/engine/input: `keyread.c` - the key readers (pf_key_held_add / _remove, is_down,
  shift_state, take_space, pending, wait, clear_held, restore_last, peek; CODE.2's pf_key_empty_stub came with
  pf_key_is_down, whose return instruction it shares, so the function's bytes stay); `keystate_data.c` - the held list
  and its count, g_kbd_key, g_kbd_shift, g_kbd_last_move_key, g_kbd_space_flag, g_kbd_code_table; `keyev.c` -
  pf_input_poll over the readers (from src/platform/common: the platform calling the engine otherwise).  The names stay
  the interface's pf_key_* (a rename out of pf_ would touch the fake backend, the glue's hooks, the SDL script and every
  test's covers: line for no change of code - kept, decided by lane 5.M).  The data: the module's extent stays 388
  bytes at its place in the map, the DOS part first (src/platform/dos/irq_data.c: the vectors, port 61h's byte, the
  installed flag, g_ticks - in an order that leaves no gap: WCC386 puts a far pointer at a multiple of 6), the key
  state behind it: the code table at its address with the same objects behind it (B1064: d184d0 / d40d80), the held
  list where it was in the BSS (B098, B163: link/modular/adjacent.txt KEPT).  The DOS backend keeps the interrupt
  shells (port 60h / 61h, the end of interrupt, the vectors), pf_ticks / pf_ticks_set (cli / sti) and the divide
  handler.
- into src/platform/common: `heap.c` - the checked heap (pf_mem_alloc / pf_mem_free / pf_mem_fatal_error) over the C
  library's malloc / free; `fileio.c` - the handle wrappers (pf_file_open_read / _open_rw / create / close / read /
  write / seek / seek_entry / delete / exists) over the C library's handle I/O of <io.h> with DOS names, which the
  host backend's DOS-name layer serves on the host (include/pf_mem.h, pf_file.h say what a backend has to provide).

*Written again in native.c* - each a few lines of C that repeat the DOS file's C on the direct backend's state:
- pf_ticks / pf_ticks_set and g_ticks (irq.c, irq_data.c: the tick count with its section);
- the mouse calls of mouse.c / mousedrv.c / services.c on events.c's pointer (the coordinates of the interface: x
  0..639, y the range the program sets - the units pf_mouse_set_range_x / _y and pf_mouse_set_pos take);
- pf_mem_largest, pf_dosmem_alloc / _free;
- the searches, drives and directories of file.c and services.c (pf_find_first / next / attr, pf_file_size,
  pf_dir_make, pf_drive_get / set, pf_find_open / more, pf_dir_change, pf_disk_free) on the DOS-name layer, and the
  console pf_dos_print;
- services.c / printer.c / criterr.c / vpage.c: what has no device on the host answers as the machine's no-op does.
Not shared yet: the searches and drives use the C library's DOS calls (_dos_findfirst, _dos_setdrive, struct find_t),
which in src/platform/common would count as open DOS constructs (docs/refactor/phase4-rules.md section 8); their
records are DOS data of the map (g_find_record, g_dos_find_buf: B163's neighbour).

*Proof of equal behaviour*:
- the backend contract, tests/sdl/t_contract.c (tools/port/sdltest.py contract, in `make sdl-test` and `make sdl-test
  BACKEND=direct`): the same test code, per program, linked once with the DOS backend's files on the machine (irq.c,
  irq_data.c, mouse.c, mouse_data.c, mousedrv.c, services.c, intflag.c, mem.c, file.c, the data files) and once with
  native.c on events.c, both with src/platform/common, the engine's kbd_on_key and the program's data in the DOS map's
  order: the tick and its sections (pf_irq_save / restore values, nested), the keyboard's bytes (make / break, shift,
  Alt+Q, Space, keypad held lists and their release order, E0 grey keys, F9, P, Esc, Ctrl) and every reader's answer
  after each, every scan code 01h..58h through pf_key_wait, the mouse (reset record, ranges, swapped range, position,
  events with masks, events inside a section, motion), the heap header, the DOS memory block (zeroed, extent, double
  free), pf_dos_print's '$', the file wrappers (create, write, size by a lower-case name, seek_entry, delete).
  CODE.1 145 lines, CODE.2 147 lines: identical; 21 lines also checked against what the DOS source says.  Lane 5.M:
  both builds link the shared files (the key state machine, heap.c, fileio.c), so those lines are equal by
  construction and what the keyboard lines compare is the delivery of the bytes (the machine's IRQ 1 against
  events.c); the presses 59h..80h are probed now (B1064: the readers look them up behind the code table; the test
  puts a block of known words there in both builds, tools/port/sdltest.py behind_table): CODE.1 185, CODE.2 187 lines
  identical, 23 hand checks;
- the 6 lock-step scenarios against the fake runs (chars, sdl1, walk1, inv1, save1, menu1: exit codes, CHARS, the
  save files, 23 shown pages) pass on the direct program as on the machine;
- the real-time tests (timer rate, keys, no re-entry, the audio lock, shutdown, 20 cycles without memory growth).

## 4. Event delivery: every wait loop reaches an entry point

The direct backend delivers the timer, the keyboard's bytes and the mouse only when the program calls it (events.c):
at every read of the tick counter (the glue's pfsdl_ticks -> pfm_tick_read), the key polls of the glue, every mouse
call (pf_mouse_read_status, set_pos, set_range_x / _y, get_motion, install_callback, reset), the end of a held section
(pf_irq_restore, pf_irq_enable, pf_ticks_set, vga_modex.c's _enable) and every call of the sound interface that reads
the engine (lane 5.N: pf_audio.h on src/platform/sdl/pfaudio.c, which holds the delivery while it holds the audio lock: pfm_hold / pfm_release, the machine's flags_save_cli / flags_load).  No signal.

The wait loops (a static reading of src/game, src/engine, src/app/code1 / code2, src/core, src/res, src/platform/dos,
lane 5.K; 5.G counted about 75 by another grain): 142 loops whose end depends on an event - every one reaches an entry
point on every pass, none does not.  By chain:
- the tick: `clock_ticks` (engine/core/engclock.c) -> pf_ticks: clock_wait_ticks (both programs), the title animation
  and intro cards (frontend.c 309, 362, 375, 389, 403), chargen_edit_name (blink), credits;
- the quit poll: `sys_poll_quit` -> `input_drain` -> pf_irq_save / pf_irq_restore (queue.c), reached through
  mouse_poll_buttons (CODE.2, 90 loops of the game's screens: save, load, dialogue, spell book, cast, automap, hud,
  inventory, menus, combat's game over, magnifier, documents, pictures), cursor_poll_buttons / chargen_wait_choice
  (CODE.1, 24 loops of character creation), ui_click_dispatch (automap_screen, inventory_loop);
- the key readers: pf_key_wait's own `while (g_kbd_key == 0) pf_host_poll()` (irq.c; native.c the same) -> sys_poll_quit;
  eng_next_event -> pf_input_poll (msgbox, game_pause, save_edit_slot_name, automap_edit_note, front_manual_word_check,
  rest_party, inventory_loop); pf_key_pending (wait.c mouse_wait_click_or_key);
- the mouse status: pf_mouse_read_status in wait.c (8 loops) and clock_wait_ticks' release waits;
- the sound: the 4 AIL waits of src/engine/audio/music.c (CODE.1 670 / 773, CODE.2 687 / 791: `while
  (pf_audio_sequence_status(...) != 2)`, `while (pf_audio_sequence_volume(...))`) and dialogue_say_line's voice waits
  (snd_sfx_is_playing -> pf_audio_digital_status, behind mouse_poll_buttons): on DOS they read the driver's memory
  that AIL's own timer interrupt changes; on both SDL backends each call is pfaudio.c's (lane 5.N; 5.F-5.M: the AIL adapter ail.c), which advances nothing
  itself but takes the audio lock that the audio thread renders under, and its release is an entry point - the loop
  ends when the audio thread has played the sequence to its end / the fade to 0 (no audio device: the interface answers
  "done" at once).
- not an event wait: the retrace polls of vga_modex.c (wait_retrace: `while (inp(0x3da) & 8)`, `while (!(inp(0x3da) &
  8))`) read the VGA model's status register, whose timing is the display's (events.c pf_machine_in: 70 Hz of wall time
  in real time, alternating in lock step) - they end without an event.
What has no entry point is a stretch, not a loop: loading (file reads, decompression), the film's decoding, a long C
library call.  Events posted meanwhile wait for the next entry point; measured over the intro (sdl-rt direct): timer
latency mean 2.7 ms, max 127 ms, 2 of 127 ticks later than 50 ms (the machine's signal net delivered them inside such
stretches); none is lost (the tick count is what the timer posted).  Notes of the reading: the magnifier loop
(game/items/use.c 354) watches pnt->mouse.buttons, which only a pointer move updates through mouse_on_event - a click
in place does not end it, on DOS as here (original behaviour); g_sys_idle_hook is never set (sys_idle does nothing).

## 5. Video: what stays on the VGA model, and where the engine still touches the VGA

Lane 5.T: no longer - the direct backend has its own video (src/platform/native/video.c on display.c, section 9,
"Result (lane 5.T)") and links no VGA; what follows is the state before, which the machine build keeps.
The direct backend keeps the VGA model (src/platform/host/vga.c) and its scan-out (sdl.c): the engine draws Mode X
planes.  Mode set, page flip (CRTC start address), split row, palette and the retrace wait are pf_video_* calls of
vga_modex.c (pf_video_set_mode, pf_video_set_text_mode, pf_video_set_draw_page, pf_video_show_page,
pf_video_set_split_row, pf_video_set_palette), which programs the model's registers.  vga_modex.c's set_start writes
the two CRTC start bytes between _disable / _enable: native.c gives it a held section of the delivery (its end an entry
point, as the sti is on DOS); the only use of those names in the direct program (direct_check allows exactly that).

Places above the interface that touch VGA state other than through pf_ or include/vram.h (the C references of drawing
assembler; the same in the machine configuration):
- src/engine/gfx/misc.c (CODE.2): outpw to the sequencer map mask (3C4h index 2) 6 times and to the graphics
  controller (3CEh: mode 5 = 40h, read map 4) 2 times; the page address computed as `page << 15 | 0xa0000` twice
  instead of pf_video_page_base;
- src/engine/gfx/scaleblt.c (CODE.1): outpw to the map mask 4 times (the scaled blits);
- src/engine/view/raycast.c (CODE.2): outpw to the map mask 2 times;
- src/engine/view/floor.c, include/colscale.h, src/engine/gfx/misc.c, scaleblt.c, raycast.c: the planes through
  vram.h (allowed: the interface for planar code);
- src/platform/host/mousecb.c (the VGA guard around a mouse event: the video module's 85 bytes g_vga_state and the
  sequencer / graphics controller index, map mask, mode, read map saved and restored) - platform code, but it reads
  g_vga_state, vga_modex's private state.
The engine's view code writes through g_view_page_base = pf_video_page_base (lane 4.V3).
Lane 5.O: the outpw and page addresses above are include/vram.h's services now (VMAPMASK, VREADMAP, VGCMODE, VPAGE;
two more page addresses found, raycast.c draw_run and sprscale.c draw_columns), the direct build's model stores pixels
linearly, and what is left is section 9's list.

## 6. DOS memory: where the game's real-mode buffers go

On DOS the game takes conventional memory (DPMI 0100h, below 1 MB) for what real-mode code reads: the mouse driver's
SWIFT query buffer (pf_mouse_reset: 40h bytes, g_mouse_rm_buf / _seg / _sel, freed again without a SWIFT device) and
the AIL drivers' buffers - the sample buffer of the effects (sfx.c: 0x612b0 / 0x61e68 bytes), the music's song group
(music.c: 0xc800), the sequence state tables and the timbre cache.  On the direct backend the SWIFT query is gone
(pf_mouse_reset answers "no SWIFT" without a buffer: no DOS memory is taken for the mouse), and pf_dosmem_alloc keeps
its signature for the sound engine but is an ordinary zeroed block (events.c pfn_block_alloc, the size rounded as
DPMI rounds it, freed at the program's end); *seg / *sel are a handle.  The machine's arena at 10000h..9FFFFh (a fixed
mapping) is not used.

## 7. What is left of the separation

Lane 5.M did items 1 to 3 of lane 5.K's list (section 3, "Moved by lane 5.M"); what is left:

Lane 5.T (section 9, "Result (lane 5.T)"): item 4 is done for the direct build - it has its own video and no VGA; what
is left after it: item 1's declarations (c1pf.h / c2pf.h), item 3 (searches, drives, directories per backend over the C
library's DOS calls), item 6 (mouse units: kept by decision), item 7, the plane-major sprite / rectangle data (a format
of the resources that the direct video reads as such - not a VGA dependency), the unit tests misc / floor setting the
Mode X page address themselves (section 9 item 2).  (The engine code inside CODE.2's ail.asm, section 9 item 5: moved
out by lane 5.W.)
Lane 5.X (section 9, "Result (lane 5.X)"): item 1's declarations moved (done); item 6 done (the interface's mouse units
are the screen's); item 3 stays per backend, and the unit tests misc / floor keep their page address - each with the
reason given there; items 7 and the sprite format as before.

1. The key state machine: done - readers, key state and key events in src/engine/input, the DOS backend keeps the
   shells and the tick count.  The declarations of the key state (g_kbd_held_keys, g_kbd_held_count, g_kbd_key,
   g_kbd_last_move_key, g_kbd_shift, g_kbd_space_flag, g_kbd_code_table) moved by lane 5.X from c1pf.h / c2pf.h to the
   engine's c1eng.h / c2eng.h (keyread.c, keystate_data.c and hwevent.c include them; every DOS object the same but its
   line records; their area in names/CODE<n>.csv is engine:input, which decls.py gen maps to c<n>eng.h).  The readers' names stay pf_key_* and their declarations stay in c1pf.h / c2pf.h: they are what the
   game calls through the interface, and the fake backend of the integration tests defines them in the engine's place
   (section 3); g_kbd_port61 is the DOS backend's (irq_data.c).
2. The checked heap: done (src/platform/common/heap.c).  pf_mem_largest and the DOS-memory blocks stay per backend.
3. The file wrappers: the handle wrappers are shared (src/platform/common/fileio.c); the searches (pf_find_first /
   next / attr, pf_file_size, pf_find_open / more), the drives, the directories and pf_disk_free are the same text in
   both backends but use the C library's DOS calls (_dos_findfirst, _dos_setdrive, struct find_t), open DOS constructs
   in a shared file; their records are DOS data of the map (g_find_record; CODE.2's g_dos_find_buf, B163's
   neighbour).  pf_dos_print and pf_boot_ticks are DOS (int 21h, the BIOS data area).
4. Video: vga_modex.c (the mode-X primitives) lived in src/platform/dos but is VGA code both configurations link.
   Lane 5.S moved it to src/platform/video, which the scope rule counts as platform code (owner's approval of
   2026-12-07; phase4-rules.md section 8, "The platform's VGA code"): its port accesses stay `dos` marks, nothing else
   of DOS may live there (checked).  misc.c's page address (`page << 15 | 0xa0000`
   twice instead of pf_video_page_base) is a code change of an engine function under the phase-4 rules (tests that
   log the call, review, mutation records, a list entry): not done.  misc.c, scaleblt.c and raycast.c program the
   sequencer / graphics controller themselves (section 5; the linear-frame-buffer step).  mousecb.c reads vga_modex's
   state block: since lane 5.M declared as the 85-byte block it is (no accessor: an added function would change the
   C reference's object).
   Lane 5.T: on the direct build all of this is gone - its video services are src/platform/native/video.c on linear
   pixels (display.c), the register selections of misc.c / scaleblt.c / raycast.c / floor.c / sprscale.c are no-ops
   there (PF_VIDEO_NATIVE), the page the view code gets is a handle of the interface, and native.c guards the mouse
   event itself (section 9, "Result (lane 5.T)").  misc.c's planar page address stays in the planar text, which the
   direct build does not compile.
5. The sound: done by lane 5.N - the game's 27 AIL calls are the interface include/pf_audio.h (section 8).
6. The mouse coordinates of the interface are the DOS driver's (x 0..639, ranges in driver units, column = x / 2):
   the direct backend keeps them; a pixel-based pf_mouse API would change the engine's calls.  Lane 5.T: kept, for the
   reason of section 9 item 3 - the units are converted in one place per direction (map.c, the event entry), and
   pixel units at the interface would change the callers' code in the DOS build (engine code under the phase-4
   procedure) with no change of behaviour.  Lane 5.X: done without a change of the DOS build (section 9, "Result
   (lane 5.X)" item 3) - the one call in driver units, the column range, is pf_mouse_set_cols in pixels.
7. pf_mouse_event_callback, pf_mouse_present & co. (mousedrv.c) are logic, but CODE.2's callback carries a register
   pragma for the assembler stub (`modify exact [eax gs]`): written again in native.c, not moved.

## 8. Sound: the AIL calls behind include/pf_audio.h (lane 5.N)

Owner's decision of 2026-12-07: the game's sound calls go through the platform interface, at the level of the AIL/32
calls music.c / sfx.c make.  include/pf_audio.h declares 27 calls (one per AIL call the game makes, CODE.2's driver
loader and CODE.1's C loader counted as one, pf_audio_load_driver) with their contract: handles, units, status values
(PF_AUDIO_SEQ_STOPPED / PLAYING / DONE, PF_AUDIO_DAC_STOPPED / PAUSED / PLAYING / DONE), driver types, the timbre
request's end value, the context (the program's thread only; the game makes no sound call from the tick or the mouse
event) and the busy waits a backend has to let end.

| backend | implementation of pf_audio_* |
|---|---|
| DOS (original compilers, OW2) | the AIL/32 run-time itself: src/thirdparty/ail/ail.asm's entry points and CODE.1's loader lx.c, renamed through link/modular/renames.txt (step 5.N, 31 lines): no object changes (gate b4 CODE1 397 / CODE2 722 equivalent before and after, 0 different, no phase-4 list entry) |
| SDL, machine and direct | src/platform/sdl/pfaudio.c on the audio engine (pfa_*), compiled once per program with the program's names (as glue.c / native.c); its shared state in pfaudio_core.c; no symbol renamed after the compile (sdlprog.py's objcopy map of the AIL entries is gone); src/thirdparty/ail is not linked |
| fake (unit tests) | the tests' logged fakes under the new names, log text unchanged (tests/expected/*/snd.txt unchanged) |
| host | the fake (the host programs configure no sound device; their AIL symbols stay the stubs that end a run) |

Why a rename and not wrappers in src/platform/dos: a wrapper changes no caller's code but its relocation target, a
new name gate b4 compares by name - every function of music.c / sfx.c / sys.c / msgbox.c that calls the run-time
would become a phase-4 list entry (tests, reviews, mutation runs) and the DOS images would grow by 27 functions that
only jump on.  The run-time's entries are pure pass-throughs at this level (each puts the driver function number in
eax and jumps to the dispatcher), so the entry *is* the DOS implementation.

Checks: `make layers` (layers.py --exit-checks, ail_refs): no function or object of core, res, engine, game or app
references a symbol whose name starts with ail_, or a symbol of src/thirdparty/ail that is not a name of
include/pf_audio.h (CODE.2's a45680 also holds engine code - fixed-point helpers, the scaled sprite drawer - whose
names-database area is engine:*: allowed); a self-check takes one used name out of the interface and must find the
references.  The direct build (sdlprog.py direct_check): no object of src/thirdparty/ail linked, no object of a program
references a symbol of the names database's area lib:ail but pf_audio_* names, every pf_audio_* name a game object
references is defined by the program's pfaudio.c, and no name starting with ail_ is referenced.

The four AIL waits of music.c (`while (pf_audio_sequence_status(...) != 2)`, `while (pf_audio_sequence_volume(...))`,
both programs) and the voice waits: on DOS AIL's timer interrupt advances the driver; on both SDL backends each call is
pfaudio.c's, which takes the engine's lock with the delivery held and releases it - an entry point on every pass.

## 9. Video: a linear back buffer on SDL, Mode X on DOS (lane 5.O, design; lane 5.S)

Owner's decision of 2026-12-07: on the SDL direct build video is a linear (chunky) 8-bit back buffer per page; the DOS
build stays planar (Mode X).  Goal: nothing above the platform layer of the direct build knows the VGA (no port I/O,
no plane masks, no 0xa0000, no latches); pictures identical (every expected file unchanged).

**1. The interface level: (c) - a chunky expansion first (a), then routine by routine pixel-level (b).**
- (a), the baseline.  The VGA model src/platform/host/vga.c gets a second storage, chosen at compile time
  (`PF_VGA_LINEAR`): one byte per pixel, video memory offset o of plane p is pixel 4o + p - so a display row of 80
  bytes at offset r is the 320 pixels r*4 .. r*4+319, a page (0x8000 bytes of the window) 320 x 409.6 rows of a linear
  buffer.  Everything else of the model is the same code: the four write modes, function, bit mask, map mask and read
  map act on the pixels 4o .. 4o+3; the latches are those four pixels; a write mode 1 copy is a copy of four pixels;
  scan-out is a row copy from start address * 4.  Identical by construction (one text, only the index of the storage
  differs) and shown: a differential test drives both storages with the same random sequences of register writes and
  accesses and compares planes, latches and scan-out (tests/sdl/t_vgalin.c, in `make sdl-test`); the whole host suite
  runs on the linear model (`make test HOST=1 VIDEO=linear`: every unit test and the 19 integration runs against their
  unchanged expected files - plane dumps and screen CRCs); the six end-to-end scenarios of the direct program compare
  the shown pages' plane CRCs with the fake runs (the linear buffer converted to planes for the comparison: pixel x of
  a row lies in plane x & 3 at offset x >> 2, pf_vga_plane).  The direct program and the linear host configuration use
  it; the machine build and the host build keep the planar storage (they model the PC).
- (b), the separation.  An engine drawing routine whose C reference writes planes gets a linear implementation in the
  same file under `#if defined(PF_VIDEO_LINEAR)` (defined for the game's objects of the direct build and of the linear
  host configuration only: the original compilers, Open Watcom 2 and the planar host never see it, so the DOS objects
  and the IMPL=c objects stay as they are).  It draws through the video interface's pixel services
  (include/pf_video.h: the pixels of a page as 320-byte rows) and knows no plane, latch, port or window address.
  Proof per routine: the routine's tests and the integration runs on the linear host configuration (the same expected
  files the assembler gave: pixel for pixel against the planar path on every vector of the suite), the e2e screens,
  and the routine leaves the model's registers as the planar one does while planar code is left beside it.
- Why (c): (a) is one step for every routine at once and can be wrong only in the storage index, which the
  differential test decides exhaustively enough; (b) needs a proof per routine, which the linear host configuration
  gives with the existing tests.  (a) alone would leave the engine thinking in planes; (b) alone would change all
  drawing at once without a baseline to compare a routine with.

**2. The services.**  Already pf_video_* calls of the video module (vga_modex.c / .asm), each with its semantics:
pf_video_set_mode (mode X 320 x 200 with every row scanned twice, or 320 x 400; pages cleared unless bit 7),
pf_video_set_text_mode, pf_video_set_draw_page (the page the drawing calls write), pf_video_show_page (the visible page:
the CRTC start address, then a wait for the next retrace), pf_video_set_split_row (line compare: below the row the
display shows memory from address 0; a retrace wait first), pf_video_scroll_cols / pf_video_scroll_rows (inside the
draw page), pf_video_copy_page / copy_rect, pf_video_set_palette (DAC: the first index, then three 6-bit components
per entry; an entry changes when its third component is written, so a count that is not a multiple of 3 leaves the
last entry pending; retrace waits between blocks of 0xc0 bytes - timing only, no visible state), pf_video_page_base
(CODE.2, vpage.c / native.c: the address of a page for the planar view code).  Retrace waits are timing only: on the
direct build the model's input status register (events.c pf_machine_in) ends them.  What the engine still did itself
before this lane: the map mask, read map and graphics mode through outpw (misc.c 8, scaleblt.c 4, raycast.c 1 - the
engine's own pf_video_set_plane_mask, the cref of raycast.asm's routine), the page address `page << 15 | 0xa0000`
(misc.c 3, one as `(page << 11) + 0xa000 << 4`), and the planar addresses it gets from the platform
(g_view_page_base = pf_video_page_base, pf_video_pixel_address).  Step 2 puts the first two behind include/vram.h's
services (VMAPMASK, VREADMAP, VGCMODE, VPAGE: under the original compilers the same outpw / expression text, so the
objects stay the same; on the host calls of the VGA model), the third goes with (b).  The cursor's save / restore
around a mouse event: the guard src/platform/host/mousecb.c saves the video module's state block and the registers the
cursor drawing changes (platform code: the model's registers are what the planar code leaves).  Tried in step 2 and
taken back: the block's copy as a service of the video module (pf_video_state_save / _restore in vga_modex.c) - the
host unit tests that link the guard without the video module (misc: the guard replaces misc.asm's stub, the VGA
routines stay assembler data) no longer link; the guard keeps reading g_vga_state as the 85-byte block (lane 5.M).

**3. Mouse units.**  The interface keeps the DOS driver's units (pf_mouse_set_range_x / _y, pf_mouse_set_pos,
pf_mouse_read_status: x 0..639 in the 320-pixel modes, y in rows): pixel units at the interface would change the
engine's calls (code of the DOS build: phase-4 procedure for every caller) for no change of behaviour.  The conversion
is in one place per direction and documented in include/pf_video.h: the window to driver units in
src/platform/sdl/map.c (pfm_window_to_unit / pfm_unit_to_range), driver units to the engine's pixels in the event
entry (pf_mouse_event_callback: row = y, column = x >> 1; DOS: mousedrv.c, direct: native.c).
Lane 5.X: the statement above was true of one call only - pf_mouse_set_pos, pf_mouse_read_status, pf_mouse_set_range_y and
the event the engine gets already speak rows and columns; the column range (pf_mouse_set_range_x(0, 0x27e)) was the
driver's.  It is pf_mouse_set_cols(lo, hi) in pixel columns now (section 9, "Result (lane 5.X)" item 3).

**4. vga_modex.c.**  Lane 5.O kept it in src/platform/dos; lane 5.S moved it to src/platform/video (the owner's
approval of 2026-12-07, below).  It is the DOS implementation's C twin (the cref of vga_modex.asm)
and on the direct build runs on the chunky model as (a).  The SDL implementation proper is the linear one of (b) for
the platform's own routines too (pf_video_* on the linear buffer), which is new code in src/platform/native, not a
move.  A move of vga_modex.c out of src/platform/dos (it is linked by configurations that are not DOS) would turn its
port accesses into `open` marks (phase4-rules.md section 8: `dos` only in the DOS directory, `cref` only under
src/engine; one of the rule's fixed cases names the file): a change of which files count as dos / cref scope, which
is the owner's - not made by lane 5.O; approved on 2026-12-07 and made by lane 5.S (src/platform/video counts as
platform code: phase4-rules.md section 8, "The platform's VGA code").

**Result (lane 5.O).**
- Step (a): src/platform/host/vga.c `PF_VGA_LINEAR`; the direct program (sdlprog.py), its unit tests and its contract
  use it.  tests/sdl/t_vgalin.c (in `make sdl-test` of both backends): 1000000 random operations, 370173 comparisons,
  0 differences; three mutants (the storage index, the row copy, the plane gather) each found.  `make test HOST=1
  VIDEO=linear` (gate row `test HOST linear`): 205 ok, 25 SKIP-HOST (tests/host-skip.txt as for the planar host), the
  same expected files.  The six e2e scenarios of the direct program: 22 shown pages, plane CRCs equal to the fake runs.
- Step 2: VMAPMASK / VREADMAP / VGCMODE / VPAGE (include/vram.h).  The IMPL=c objects (the only build that compiles
  these C references) are the same but MISCC gfx_put_linear_row, RAYCASTC draw_run and SPRSCC draw_columns, whose page
  address was written `(page * 0x800 + 0xa000) << 4` (equal for the pages 0 .. 3); their cref tests (misc, cast,
  vsprite) pass in IMPL=c, `make cref` 82 of 82.  The DOS default build compiles none of these files: gate b4 untouched.
- Step 3: the direct build's check (sdlprog.py direct_check / planar_check, the line `direct backend CODE.n:`): port I/O
  only in vga_modex.c and the guard mousecb.c (platform); no VGA address or port written in the source of the drawing
  code above the platform (a file that includes vram.h / colscale.h / pf_video.h or names a video service; the rule's
  eight self-check texts); planar names (PLANAR: the model's accesses and register services, pf_video_page_base,
  pf_video_pixel_address, pf_video_set_plane_mask, g_view_page_base) only in the files of PLANAR_LEFT, each of which
  must still need them (the set only shrinks).
- Step (b), lifted to the linear interface (pf_video_page_pixels, pf_video_draw_pixel; include/pf_video.h): CODE.2
  gfx_put_linear_row, cine_copy_planar_picture, cine_apply_column_delta (misc.c; cine_unpack_rle_frame draws through
  gfx_put_linear_row), CODE.1 gfx_blit_scaled_x_mapped_keyed, gfx_blit_scaled_x_keyed, gfx_blit_scaled_xy_keyed,
  gfx_blit_scaled_xy_mapped (scaleblt.c: one algorithm text, the destination's macros per target; the planar IMPL=c
  object unchanged).  Proof: misc and scale on the linear host configuration (the expected files the assembler gave)
  and the whole linear suite; five mutants of the linear code each found by misc / scale.
- What above the platform still knows the VGA on the direct build (PLANAR_LEFT): misc.c (the compass shading: read
  map, write mode, latch reads; VMAPMASK at the end of the lifted routines), scaleblt.c (VMAPMASK(0xff) at the end),
  raycast.c (the wall columns through the plane mask and g_view_page_base; pf_video_set_plane_mask itself), floor.c
  (floor / ceiling spans and quads: plane masks, g_view_page_base), sprscale.c and include/colscale.h (the scaled
  sprites' columns: plane masks, VPAGE), frame.c (g_view_page_base = pf_video_page_base); and outside the drawing
  routines the plane-major sprite format the pf_video_blit* calls take (a data format of the platform's).  The
  register writes at the end of lifted routines go when no planar routine is left beside them.

**Result (lane 5.S).**
- Lifted to the linear interface (same rule as (b): `#if defined(PF_VIDEO_LINEAR)` beside the planar text, which the
  original compilers, Open Watcom 2 and the planar host compile unchanged - the IMPL=c objects MISCC, RAYCASTC, FLOORC,
  SPRSCC are byte-identical apart from the dependency record, tools/refactor/objdiff.py; gate b4 untouched):
  - CODE.2 misc.c compass_shade (view_draw_compass's edge shading): pixel column col of the ribbon, rows 320 apart;
  - CODE.2 floor.c view_fill_floor, view_fill_ceiling, view_draw_decal_quad (quad_span: pixel column s_quad_col; one
    text for both storages through four macros, so its cast of &s_quad_span_dv is not duplicated), view_draw_textured_plane
    (plane_run / plane_row: each run into the pixel columns of its mask);
  - CODE.2 raycast.c view_draw_walls (draw_run, scale_direct; the SINTAB column scaler of include/colscale.h stores
    into linear pixels: a store at d32 of the game's code is the pixel 4 * d32, each byte column into the pixel
    columns its mask names - column_put);
  - CODE.2 sprscale.c view_draw_scaled_sprite (draw_columns, through the same scaler).
  They take the draw page's pixels from pf_video_page_pixels (walls, sprites: vid->draw_page) or, for the code that is
  handed the page as an address (g_view_page_base: floor, compass), from the new service pf_video_address_pixels
  (include/pf_video.h, src/platform/host/vga.c: 4 times the address's low 16 bits; a planar name of sdlprog.py PLANAR).
  sdlprog.py planar_check now also matches a planar name under its original name (the game's objects carry the names
  database's originals: pf_video_set_plane_mask is FUN_0004395c there) - without it sprscale.c's calls of
  pf_video_set_plane_mask went unseen and the check asked to take the file out of PLANAR_LEFT.  Every plane-mask / register
  selection stays where the planar text makes it: the tests log pf_video_set_plane_mask (vsprite's `masks=`), and the
  registers are left as before while planar code remains beside these routines.  The graphics controller is assumed in
  its plain state (write mode 0, replace, all bits), as for 5.O's routines; the compass's latch loads are not
  reproduced (their only user, vga_modex.c's write mode 1 copies, loads them itself first).
- Proof: the tests misc, floor, cast, vsprite (and every other test, view1 among the integration runs) on the linear
  host configuration (gate row `test HOST linear`) against the expected files the assembler gave, i.e. pixel for pixel
  against the planar output; 17 mutants of the linear code, 16 killed by those tests.  The survivor moves the third
  byte column of a sprite run (the run_mask_last path, dst + 8): no test reaches that path in either storage (the same
  mutant of the planar text, dst + 2 -> dst + 1, survives the planar host too) - runs of vsprite and view1 are at most
  4 pixel columns wide, and a third byte column needs 6 or more.  A test gap of the planar original, not widened here.
- What still knows the VGA above the platform on the direct build (PLANAR_LEFT unchanged, each file still references a
  planar name): the plane-mask / register selections kept for the planar routines beside them (pf_video_set_plane_mask
  in raycast.c, floor.c, sprscale.c; VMAPMASK / VREADMAP / VGCMODE in misc.c and scaleblt.c), g_view_page_base and its
  conversion (floor.c, misc.c; frame.c sets it from pf_video_page_base: the unit tests floor and misc hand the routines
  the page only as that address), and the plane-major sprite format of the pf_video_blit* calls (a data format of the
  platform's: the mode-X module and the resource loader's sprite store produce and read it; not a drawing routine of
  the engine).  No engine drawing routine of the C references writes planes any more on the linear build; the
  platform's own pf_video_* (vga_modex.c) still run Mode X on the linear storage.  Next: drop the register mirrors and
  pf_video_set_plane_mask's linear callers once vga_modex.c's routines are shown not to depend on the map mask / read
  map / mode left behind (each selects its own: to be proven per routine, with the cursor guard of mousecb.c), then
  g_view_page_base as a page number.

**Result (lane 5.T).**  The direct build has no VGA: nothing of it - game, engine, resources, platform - programs a
register, writes a plane or knows the window.
- *Item 1, the register selections left by 5.S.*  Every service of vga_modex.c selects what it uses before it uses it:
  the map mask before the first store of each (fill, line, rectangle write, the six blits, pixel put, the memory
  clear; the latch copies of page copy, rectangle copy and the scrolls set mask 0Fh with write mode 1 themselves), the
  read map before the reads whose value it uses (rectangle read, pixel put); a latch load reads all four planes whatever
  the read map.  The mode / raster-op registers: each service that changes them puts them back (write mode 1 -> 40h,
  raster op -> 0), and no code of the linear build writes another mode than 40h (misc.c's VGCMODE(0x40) only), so the
  graphics controller is in its plain state between calls.  Shown by tests/sdl/t_vidnat.c: before every mode-X call the
  map mask and read map are set to random values, after it mode 40h, raster op 0, bit mask FFh and set / reset 0 are
  required, and the pixels must equal those of the direct backend's own video, which has no such registers (a mode-X
  mutant without the first map mask of the unclipped blit: 66130 / 66452 differences).  The cursor guard
  (src/platform/host/mousecb.c) only saves and restores these registers around the mouse event, for planar code it might
  interrupt; it depends on nothing left behind.  So on the direct build the selections are dropped: include/vram.h
  makes VMAPMASK / VREADMAP / VGCMODE no-ops under PF_VIDEO_NATIVE (defined for the direct build's game objects only,
  tools/port/hosttest.py / sdlprog.py), the linear texts of raycast.c / floor.c / sprscale.c select planes through
  VPLANES (pf_video_set_plane_mask on the linear host configuration, whose tests vsprite / cast log and read the
  selections back, so `test HOST linear` keeps its expected files; nothing on the direct build), and raycast.c's
  pf_video_set_plane_mask is not compiled there.  The planar texts (DOS, Open Watcom 2, the planar host, IMPL=c) are
  unchanged after preprocessing (quad_span's plane selection goes through the macro QS_PLANES, whose planar expansion is
  the old call).  The dependency that stays is the Mode X backend's own (the graphics controller in its plain state
  between its calls), recorded in include/pf_video.h.
- *Item 2, g_view_page_base.*  On the direct build pf_video_page_base(page) is video.c's: a handle, the page in the high
  half (page << 16), to which the view code adds its byte column offsets (groups of four pixels, 80 a row: its tables'
  unit) and which pf_video_address_pixels turns into the first pixel of the group (pf_video_page_pixels(page) + 4 *
  offset).  No VGA address on the direct build; the three names left sdlprog.py's PLANAR.  The Mode X backends (DOS,
  the host configurations on the VGA model) keep vpage.c: there the handle is the window address and the model's
  pf_video_address_pixels interprets it.  Tested: t_vidnat compares handle + offset (pages 0, 1; offsets 0 .. 7FFFh)
  with the mode-X address + offset on the model, and that the handle has no offset of its own.  Not done: the unit tests
  misc and floor still set g_view_page_base to 0xa0000 + page * 0x8000 themselves - they run only on Mode X backends
  (DOS, the planar / linear host on the VGA model), where that is the interface's value; calling vpage.c instead needs
  it linked (newlink=), which tag phase3 and the reference do not have: floor (the test of quad_span, a phase-4 entry
  with a mutation record) would become unlinkable against the phase 3 build that phase4-check runs, and the test files'
  change would stale the cref / coverage / mutation records of both tests for no change of what they test.
- *Item 3, the platform's drawing.*  src/platform/native/video.c (per program, the program's names, as native.c) is
  every pf_video_* service on linear pixels; src/platform/native/display.c (once per process: what a program leaves on
  the screen stays for the next) holds the pixels (256 KB: four 320 x 400 pages), the palette, the shown page, the
  split row, rows shown once / twice, text mode, the front end's scan-out (machine.h pfm_scanout / pfm_shown_address,
  which sdl.c and script.c use now; machine.c implements them on the VGA model) and the e2e screen CRCs (the expected
  files' plane form computed from the pixels).  The retrace waits are events.c's pfn_wait_retrace (real time: the same
  70 Hz as the model; lock step: none; not an entry point); the shown page's write is a held section whose end is an
  entry point, as the mode-X code's cli / sti were (_disable / _enable in native.c are gone).  The mouse event's guard
  is native.c's own (no second entry, video.c's state saved and restored as the stub saves the state block).  What the
  game sees of Mode X stays: whole groups of four pixels in rectangle copies and scrolls, the plane-major sprite and
  rectangle data (the resources' format), the raster-op byte, the counters' widths, the split row's bit 8 that the
  write-protected CRTC register 7 keeps set (a split row below 128 shows no split, on the PC and the model alike), the
  original defect of the forward column scroll (the latch of the last read written: display.c keeps those four
  pixels).  The direct program links neither vga_modex.c nor vga.c nor mousecb.c; sdlprog.py direct_check now requires
  no port I/O, no _disable / _enable, no service of the VGA model (VGA_MODEL) and no code stub; dosshim's int 10h hook
  of the model is weak.  The machine build keeps both.
  Proof: tests/sdl/t_vidnat.c (in the unit tests of `make sdl-test`, both backends): per program 60000 random calls of
  every service (mode sets in both modes and with the keep bit, text mode, draw / shown page, split row, palette with
  odd counts and several blocks, fill with every raster operation and widths past 1024, lines of every kind with raster
  operations, page / rectangle copies, both scrolls in both directions, rectangle read / write, pixel put, the six blits
  of keyed / unkeyed sprites with the engine's own clip computation, the sprite helpers, draw pixel, page pixels, the
  page handle) and after each the 256 KB of pixels, the picture the front end gets (shown page, split, rows, text mode),
  the palette, the shown address, read buffers, sprite buffers and the number of held sections compared: CODE.1 691728,
  CODE.2 693231 comparisons, 0 differences.  Mutants of video.c: 10 tried, 8 killed (the clipped shaded blit's single
  skip, the raster op's rotation, the Bresenham byte step, the split's bit 8, the latch of a read, the latch of a copy,
  the per-group latch of a raster-op fill, the middle byte count of a raster-op fill - in CODE.1's run); the survivors
  are the 16-bit row count of the shaded clipped blit (rows past 0xffff: no sprite has them) and a rewriting that is
  equivalent (a bounds test the callee makes again).  t_sdl's new display part checks display.c's picture as t_vga checks the model's.  The
  six lock-step e2e scenarios of the direct program against the same expected files (shown pages' CRCs, save files) and
  the real-time rows.
- *Item 4.*  Mouse units: kept (section 7 item 6, section 9 item 3).  The searches, drives and directories: still the
  same text in file.c / services.c and native.c over the C library's DOS calls (_dos_findfirst, _dos_setdrive, struct
  find_t), served on the host by the DOS-name layer src/platform/host/dosfs.c (section 7 item 3): moving them to
  src/platform/common would put open DOS constructs in a shared file, and writing them on the host's own directory
  calls would duplicate dosfs.c's name rules (drive letters, case, 8.3) - not done in this lane.
- *Item 5, engine code in CODE.2's ail.asm (a45680; note only).*  The AIL module object holds engine code as well (the
  fixed-point helpers and the scaled sprite drawer view_draw_scaled_sprite, whose C reference is sprscale.c; layers.py
  allows it by the names database's area engine:*).  To honour the layer rule literally: split ail.asm at the boundary
  into two assembler files (the engine part under src/engine/view/x86 or gfx/x86), with link/modular/CODE2/order.txt
  listing both where the one module was so that the image stays byte-identical (WASM's segment alignment between the
  two objects must add no padding: the split point must be at an alignment the assembler keeps, or the padding written
  as the original's bytes), the names database's object column and the layers.py exception updated, the tests that
  link ail.asm for the drawer (vsprite, cast) linking the new file (their cref / coverage / mutation records re-keyed:
  mutrec.py rekey), gate b4 equivalent before and after.  No code changes; the risk is the image's layout.
  *Tried by lane 5.V, reverted (gate b4 not equivalent).*  (1) Two objects cannot hold it: the module's code is engine -
  AIL - engine (fixed_mul_trig .. view_project_point at 45680h up to 45870h, the AIL run-time from 45870h, math_abs at
  469a7h and the drawer's helpers and view_draw_scaled_sprite up to 472f6h; data: the AIL's 60270h .. 6044fh, the
  drawer's 60450h .. 605ebh), and one object's code is contiguous: three objects are needed.  (2) Three objects work for
  the layout: src/engine/view/x86/vmath.asm (45680h; the split at 45870h is a paragraph, the original's six zero bytes
  in front of it stay in this file), ail.asm (paragraph-aligned at 45870h), src/engine/view/x86/sprscale.asm (its _TEXT
  byte-aligned so that it starts at 469a7h, directly behind the AIL code; its _DATA dword-aligned at 60450h), listed in
  that order in place of a45680; the module's text kept as fragments 1 .. 11 of the three files (exactly the old text);
  no cross references between the parts but through the extrn lists.  WLINK put every symbol at its old address (the
  maps differ in the module names only) and every loaded page byte is the same; the fixup records of code pages 7, 8
  and 9 come in another order (the same records: WLINK orders a page's records by target, and the one object's AIL and
  drawer code referred to one _DATA segment, now two).  (3) Gates b and b4 then report CODE2 5 functions and 1 data
  object different (717 equivalent instead of 722): view_project_point size 628 -> 216 (in the one object its extent ran
  over the zero bytes and the AIL's unnamed helpers up to the next public, pf_audio_load_driver; now it ends with its
  object), pf_audio_load_driver / _pf_audio_load_driver a relocation to the AIL's unnamed constant L_00045874 named
  FUN_00045798+dc on the reference side, LAB_00045680+4 on the split side, math_abs / view_draw_scaled_sprite a
  relocation to the drawer's data, @a45680._DATA+1e0 against @sprscale._DATA+0, and @a45680._DATA size 892 -> 480.
  None of them is a byte of code or data that changed: each is the comparator (tools/refactor/lediff.py) attributing
  unnamed bytes and data to the public symbol in front of them inside one object.  Making b4 pass would need lediff to
  compare such extents by address across object boundaries (a change of the gate's rule: the owner's decision), or
  phase-4 list entries for six objects whose code did not change (not what the lists are for) - neither done.  The
  split files are kept out of the tree; the procedure is the one above with three files instead of two.
  *Done by lane 5.W (the owner's rule of 2026-12-08).*  The owner approved the split under one condition: every loaded
  page byte and every symbol address identical, the fixup records the same set.  Gates b and b4 now read a list of
  approved splits, link/modular/splits.txt (`CODE2:a45680 5.W vmath a45680 sprscale`), verify each listed split over the
  old module's range (placement, symbols, fixup set, bytes; tools/refactor/lediff.py verify_split, its 22 self-check cases
  in tools/refactor/splitrule.py) and then attribute the three objects as a45680 - phase4-rules.md section 8, "The
  module-split rule".  5.V's three files landed unchanged (the exact text of a45680, `tools/fragments.py text`, is the same
  before and after; link/exact/CODE2/a45680.lst lists the 11 fragments); link/modular/CODE2/order.txt links vmath,
  a45680, sprscale where a45680 was.  CODE.2 with and without the split: same objects, page bytes and fixup set (pages 7 -
  9 order their records otherwise), same map but the module names.  Gate b CODE2 500 equivalent, gate b4 CODE1 397 /
  CODE2 722 equivalent, 0 different, `splits: VERIFIED` in both; gate b the same in IMPL=c and PERTURB=1.  The layer rule
  is literal again: layers.py ail_refs counts every symbol of src/thirdparty/ail other than the pf_audio.h names (the area
  exception is gone), and ail_contents (new, with a self-check) requires every public symbol the AIL objects define to be
  the run-time's (names database area lib:*) - 0 found in both programs.  The tests that linked ail.asm for engine code
  link the routines by name now (vmath: fixed_mul_trig, math_abs; vsprite: view_draw_scaled_sprite; cast:
  fixed_mul_trig; move2, view, view2: fixed_mul_trig, math_abs - the modular build links vmath.asm / sprscale.asm, the
  reference the module a45680), with no stub of the module's or the AIL's symbols; their expected files are unchanged.
  The mutation records keyed by these manifest lines (`mutrec.py stale`: move2 1, view 3, view2 5) were run again: see
  docs/REFACTOR.md 6.6 "Status: 5.W".  The layout audit attributes the split as gate b does (and verifies it); the OW2 build assembles the three
  objects as it assembled the one; the host and SDL programs build these routines from their C references
  (src/engine/view/vmath.c, sprscale.c) and link nothing of src/thirdparty/ail, as before.

**Result (lane 5.X).**  The leftovers of lanes 5.S, 5.T and 5.U (docs/REFACTOR.md 6.6 "Status: 5.X").
- *The untested paths (5.S, 5.T).*  The scaled sprite's third byte column: a new unit test vsprwide
  (tests/engine/view/x86/t_vsprw.c; vsprite, its expected file and its records untouched) with one synthetic tile whose
  source columns are 5, 6 and 7 screen columns wide, so that runs start at every column phase and reach a third byte
  column (both halves, dither, the edges, occlusion, the top cut, page 1); its expected file from the reference (the
  original assembler; 25 cases, the masks of 3-byte runs among them), ok in the modular, IMPL=c, planar and linear host
  configurations.  5.S's survivor is killed in both texts: the planar `dst + 2` -> `dst + 1` (IMPL=c under DOSBox-X and
  the planar host: vsprwide 24 lines differ) and the linear `dst + 8` -> `dst + 4` (linear host: 24 of 28 lines); vsprite
  passes both mutants, as lane 5.S found.  The 16-bit row count of video.c's shaded clipped blit: t_vidnat calls both clipped
  blits with 0x10003 rows after its random sequence (the shaded one draws 3 rows a plane, the plain one 0x10003).
  Lane 5.T's survivor (`r = shaded ? r & 0xffff : r` -> `r = r`) is killed now in both programs (CODE.1 and CODE.2: 2
  differences each, pixels and picture of the long shaded blit); the unmutated run: 60003 calls, 0 differences.
- *Item 3, mouse units.*  Of the interface's mouse calls only one spoke the driver's units: the column range
  (pf_mouse_set_range_x(0, 0x27e), sys.c twice, cursor.c, mouse.c); positions, the status, the vertical range and the
  event the engine gets were rows and columns already.  It is pf_mouse_set_cols(0, 0x13f) now, in pixel columns
  (include/pf_input.h).  For the DOS backend and every build that links it or the fake (the original compilers, Open
  Watcom 2, the host and machine builds) c1pf.h / c2pf.h define it as pf_mouse_set_range_x((lo) * 2, (hi) * 2): the
  constants the original passes, so the same code (every DOS object the same but its line records, tools/refactor/
  objdiff.py; gate b4 CODE1 397 / CODE2 722 equivalent); the macro sits in the per-program headers because the wrapper's
  name is a symbol of each program (names check).  The direct backend's game objects get PF_MOUSE_PIXELS
  (tools/port/hosttest.py, with PF_VIDEO_NATIVE) and call native.c's pf_mouse_set_cols, the one place where it meets the
  driver resolution events.c emulates; native.c has no pf_mouse_set_range_x any more, and sdlprog.py direct_check fails
  on a game object that references it (`mouse in screen units`).  The contract sets the range through
  pf_mouse_set_cols on both variants (the same lines).  Behaviour unchanged: the scenarios and the real-time rows.
- *Item 4, searches, drives, directories.*  Stay per backend.  The text the two share is the call of the C library's DOS
  functions (_dos_findfirst / _dos_findnext with struct find_t, _dos_setdrive / _dos_getdrive, _dos_getdiskfree with
  struct diskfree_t, mkdir, chdir); what is behind those calls on the host - drive letters, case, 8.3 names, FCB
  requests - is already in one place, the DOS-name layer src/platform/host/dosfs.c.  Moving the text to
  src/platform/common makes every one of those calls an `open` mark (phase4work.scope_of: DOS constructs are `dos`
  only in src/platform/dos, src/thirdparty/ail and src/platform/video; common is built by the DOS build and scanned),
  so it raises the exit number; the direct program cannot compile the DOS backend's file instead (direct_check: no object
  of src/platform/dos); and an interface beneath (a neutral search API) changes the DOS objects: CODE.1's and CODE.2's
  pf_find_first .. pf_drive_get are the original's functions in their modules, with the search records g_find_record /
  g_dos_find_buf as the modules' data (B163's neighbour), so a call through another function is another relocation
  target for gate b4, and the native side would still be the same few lines over other names.
- *Item 5, the key state's declarations.*  Moved from c1pf.h / c2pf.h to c1eng.h / c2eng.h (section 7 item 1).
- *Item 6, the unit tests misc / floor.*  Left: an additional test through the interface does not close the gap.  The
  unit harness runs on the Mode X backends only (DOS under DOSBox-X, the planar and linear host configurations on the
  VGA model), and there pf_video_page_base (src/platform/dos/vpage.c) returns exactly the address the two tests write,
  0xa0000 + page * 0x8000 - a test that took it from the interface would hand the routines the same value on every
  configuration it can run in, and would have to be modular-only (tag phase3 and the reference have no vpage.c).  The
  value that differs, the direct build's handle (page << 16 plus the view's byte column offsets, turned into pixels by
  video.c's pf_video_address_pixels), exists only in the direct program, which the unit harness does not build; it is
  shown by t_vidnat (handle + offset against the mode-X address + offset, pages 0 / 1, random offsets 0 .. 7FFFh) and by the
  lock-step scenarios' screens (floor, ceiling and compass in every game screen, against the fake runs and the DOS
  runs).  The test drivers cannot be reused with the page from the interface without changing them (the harness
  compiles the driver alone as TEST.C, so a second driver cannot include the first), which would stale their records.

## 10. Not covered

The direct backend has no signal: a stretch without an entry point delays events (section 4).  Only Linux was run
(no POSIX-specific call is left in src/platform/native: pthread mutex, clock_gettime, nanosleep).
Lane 5.M ran clang and the sanitizers on the direct build: `make SDL=1 HOSTCC=clang` (build/sdl-direct-clang; gate
rows `build SDL direct clang`, `sdl-test direct clang`: unit 299 checks, contract, e2e 6 of 6; rt passes too);
`make SDL=1 SAN=1 [HOSTCC=clang]` with `make sdl-test SAN=1 [T=--rt]`: unit, contract and e2e pass under both
compilers' AddressSanitizer / UBSan (findings reported, the run goes on: ASAN_OPTIONS halt_on_error=0), rt passes but
the cycles' memory check (ASan's quarantine keeps freed blocks, 80 MB over 50 runs, as lane 5.G saw).  Findings:
backend - the VGA guard's read of the video state through a one-byte declaration (mousecb.c, fixed), the t_sdl test's
XMIDI extent read behind its array (fixed), the program's `void main` called as int main (prog.c: the DOS start-up's
exit with main's register, kept; clang's function check left out for that call); game code - B1120 (new), B1100,
B1101, B800, B134 again; the views that read neighbours by layout (the 1-based con_hp_adjust row, floor / raycast
references, g_move_limit) and the misaligned accesses of packed records (the DOS layout); the store hook's cast
in src/engine/gfx/sprops.c (pf_video_sprite_store_chunky's unsigned parameters through an int-typed pointer: clang's
function check, phase-4 cast class, open).
Lane 5.X: the 64-bit build has its sanitizer build too (`make SDL=1 BITS=64 SAN=1`, gate rows `build SDL direct 64 san`,
`sdl-test direct 64 san`): unit, contract and the 11 scenarios pass; it found two native pointers stored in the DOS
layout (fixed; docs/refactor/bits64-inventory.md class 18) and otherwise the reports of the 32-bit one (the packed
records' misaligned accesses, the views that read past an object, the registered defects); the 64-bit row fails on a
misaligned pointer access or an AddressSanitizer error in the scenarios (sdltest.py san_report).
