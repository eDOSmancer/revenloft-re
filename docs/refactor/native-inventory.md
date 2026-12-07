# The platform interface without DOS: inventory and plan of the direct backend (phase 5, lane 5.K)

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
| symbols the other layers take from the DOS backend | 73 | 88 | 91 |
| of them functions declared in include/pf_*.h or c1pf.h / c2pf.h | 62 | 78 | 80 |
| of them variables (the key state and the tick count the engine shares with the backend) | 5 | 5 | 5 |
| of them functions of the mode-X module declared elsewhere (c1gfx.h / c2gfx.h) | 6 | 5 | 6 |
| video (vga_modex.c): kept on the VGA model, linked by both configurations | 25 | 25 | 26 |
| shared, moved to src/platform/common (pfhost.c, keyev.c) | 3 | 3 | 3 |
| defined by the direct backend (native.c; the 5 variables included) | 45 | 60 | 62 |

Besides these, native.c defines what the shared files and the kept module call inside the backend: pf_key_peek and
pf_key_wait (keyev.c's readers), the host table's callers (pf_host_* are pfhost.c's), pf_mouse_event_callback (the VGA
guard host/mousecb.c calls it), pf_mouse_present / pf_mouse_button_count / pf_mouse_is_swift, pf_mem_fatal_error,
pf_find_first / pf_find_next / pf_find_attr, pf_drive_get / pf_drive_set, and _disable / _enable for vga_modex.c's
CRTC write (section 5).  Of the DOS backend's objects (CODE.1 15, CODE.2 17 C objects; mouse_cb.asm and vga_modex.asm
are not built in the host configurations) the direct program links one: vga_modex.c.

The build checks it (tools/port/sdlprog.py direct_check, the line `direct backend CODE.n:` of `make SDL=1
BACKEND=direct`): no object of either program and no object of the shared layer references int386 / int386x / intdos /
segread, _dos_getvect / _dos_setvect, _disable / _enable (but vga_modex.c, section 5), _harderr, _dos_allocmem /
_dos_freemem, the interrupt-flag pragmas (flags_save_cli, flags_load, input_irq_off / _restore), the int 33h pragmas
(ms_*, mouse_*, motion_read), sound / nosound / delay, the BIOS data area (pf_bios_data8 / 32), the mouse driver's
callback stub or dos_print; port I/O (inp, outp, inpw, outpw) only in the VGA code (vga_modex.c, the VGA guard
host/mousecb.c, and the engine files of section 5).  Result: CODE.1 64 objects, CODE.2 148 objects, shared layer 19
objects: none.

## 2. The symbols, one by one

Programs: 1 = CODE.1, 2 = CODE.2.  Users: the directories under src/ whose objects reference the symbol.

| symbol | DOS backend file | programs | users | direct backend |
|---|---|---|---|---|
| `pf_critical_error_install` | criterr.c | 1 2 | engine/core | native.c: nothing (no DOS critical errors) |
| `pf_boot_ticks` | file.c | 1 2 | engine/core engine/gfx | native.c: the time of day in ticks (events.c; lock step 0) |
| `pf_dir_make` | file.c | 2 | res | native.c: the DOS file's C again (file.c) |
| `pf_dos_print` | file.c | 1 2 | app engine/core engine/ui | native.c: the same '$' handling, written to stdout |
| `pf_file_close` | file.c | 1 2 | engine/audio engine/cine engine/core engine/gfx res | native.c: the DOS file's C again (file.c) |
| `pf_file_create` | file.c | 1 2 | res | native.c: the DOS file's C again (file.c) |
| `pf_file_delete` | file.c | 1 2 | res | native.c: the DOS file's C again (file.c) |
| `pf_file_exists` | file.c | 2 | app | native.c: the DOS file's C again (file.c) |
| `pf_file_open_read` | file.c | 1 2 | app engine/audio engine/cine engine/core engine/gfx res | native.c: the DOS file's C again (file.c) |
| `pf_file_open_rw` | file.c | 1 2 | res | native.c: the DOS file's C again (file.c) |
| `pf_file_read` | file.c | 1 2 | engine/audio engine/cine engine/core engine/gfx res | native.c: the DOS file's C again (file.c) |
| `pf_file_seek` | file.c | 1 2 | engine/cine engine/gfx res | native.c: the DOS file's C again (file.c) |
| `pf_file_seek_entry` | file.c | 1 2 | res | native.c: the DOS file's C again (file.c) |
| `pf_file_size` | file.c | 1 2 | engine/audio res | native.c: the DOS file's C again (file.c) |
| `pf_file_write` | file.c | 1 2 | engine/core res | native.c: the DOS file's C again (file.c) |
| `pf_irq_restore` | intflag.c | 1 2 | engine/input | native.c: releases it; an entry point |
| `pf_irq_save` | intflag.c | 1 2 | engine/input | native.c: holds the delivery (events.c pfn_hold); same return values |
| `pf_irq_install` | irq.c | 1 2 | engine/core | native.c: attaches the tick / key handlers to events.c |
| `pf_irq_uninstall` | irq.c | 1 2 | engine/core | native.c: detaches them |
| `pf_key_clear_held` | irq.c | 1 2 | engine/core | native.c: the DOS file's C again (irq.c) |
| `pf_key_held_add` | irq.c | 1 2 | engine/input | native.c: the DOS file's C again (irq.c) |
| `pf_key_held_remove` | irq.c | 1 2 | engine/input | native.c: the DOS file's C again (irq.c) |
| `pf_key_is_down` | irq.c | 2 | app | native.c: the DOS file's C again (irq.c) |
| `pf_key_pending` | irq.c | 1 2 | engine/core | native.c: the DOS file's C again (irq.c) |
| `pf_key_restore_last` | irq.c | 1 2 | app engine/core | native.c: the DOS file's C again (irq.c) |
| `pf_key_take_space` | irq.c | 2 | app | native.c: the DOS file's C again (irq.c) |
| `pf_shift_state` | irq.c | 2 | app | native.c: the DOS file's C again (irq.c) |
| `pf_ticks` | irq.c | 1 2 | engine/core engine/view res | native.c: the DOS file's C again (irq.c) |
| `pf_ticks_set` | irq.c | 1 2 | engine/core | native.c: the DOS file's C again (irq.c) |
| `g_kbd_key` | irq_data.c | 1 2 | engine/input | native.c defines it (same name and type; the engine's kbd_on_key writes it) |
| `g_kbd_last_move_key` | irq_data.c | 1 2 | engine/input | native.c defines it (as g_kbd_key) |
| `g_kbd_shift` | irq_data.c | 1 2 | engine/input | native.c defines it (as g_kbd_key) |
| `g_kbd_space_flag` | irq_data.c | 1 2 | engine/input | native.c defines it (the input queue takes it) |
| `g_ticks` | irq_data.c | 1 2 | engine/core | native.c defines it (the engine clock counts it) |
| `pf_input_poll` | keyev.c | 1 2 | engine/input | shared: src/platform/common/keyev.c (moved, objects unchanged) |
| `pf_dosmem_alloc` | mem.c | 1 2 | engine/audio | native.c: an ordinary zeroed block (events.c), the DPMI rounding kept |
| `pf_dosmem_free` | mem.c | 1 2 | engine/audio | native.c: frees it |
| `pf_mem_alloc` | mem.c | 1 2 | engine/audio engine/cine engine/core engine/gfx engine/ui res thirdparty | native.c: the DOS file's C again (mem.c) |
| `pf_mem_free` | mem.c | 1 2 | app engine/audio engine/cine engine/core engine/gfx engine/ui res | native.c: the DOS file's C again (mem.c) |
| `pf_mouse_read_status` | mouse.c | 1 2 | engine/core engine/gfx engine/input | native.c: the DOS file's C again (mouse.c) |
| `pf_mouse_reset` | mouse.c | 1 2 | engine/core engine/gfx engine/input | native.c: the DOS file's C again (mouse.c) |
| `pf_mouse_set_pos` | mouse.c | 1 2 | engine/gfx engine/input | native.c: the DOS file's C again (mouse.c) |
| `pf_mouse_set_range_x` | mouse.c | 1 2 | engine/core engine/gfx engine/input | native.c: the DOS file's C again (mouse.c) |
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
| `pf_video_blit` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_blit_clip` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_blit_remap` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_blit_shaded` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_blit_shaded_clip` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_copy_page` | vga_modex.c | 1 2 | engine/cine engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_copy_rect` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_draw_line` | vga_modex.c | 1 2 | engine/gfx engine/ui | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_fill_rect` | vga_modex.c | 1 2 | engine/cine engine/gfx engine/view | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_pixel_address` | vga_modex.c | 1 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_put_pixel` | vga_modex.c | 2 | engine/cine | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_read_rect` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_scroll_cols` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_scroll_rows` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_set_draw_page` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_set_mode` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_set_palette` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_set_split_row` | vga_modex.c | 1 2 | engine/gfx engine/ui | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_set_text_mode` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_show_page` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_sprite_data_size` | vga_modex.c | 1 2 | engine/gfx res | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_sprite_flip` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_sprite_mirror` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_sprite_remap` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_sprite_store_chunky` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_write_rect` | vga_modex.c | 1 2 | engine/gfx | kept: the mode-X C reference on the VGA model, linked by both (decision 6) |
| `pf_video_page_base` | vpage.c | 2 | engine/view | native.c: the same one-liner (VGA window) |

## 3. Shared or written again, and the proof

*Shared* (one source, linked by both backends; moved from src/platform/dos to src/platform/common, which is part of
the platform layer and belongs to no backend):
- `pfhost.c` - the host table (pf_set_host_ops, pf_host_*): the platform's upward half, no DOS in it.
- `keyev.c` - pf_input_poll over the key readers.
Both are `@modular` files without an original, so the move changes no object: gate b4 after the move CODE1 397 /
CODE2 722 equivalent, 0 different (as before); the modular, IMPL=c, OW2 and host builds compile them from the new
path (link/modular/CODE<n>/order.txt, tests/manifest.txt, the fake's `replaces` line, tools/refactor/isrshared.py).

*Written again in native.c* - each a few lines of C that repeat the DOS file's C on the direct backend's state:
- the key readers of irq.c (pf_key_held_add / _remove / is_down / pending / peek / wait / take_space / clear_held /
  restore_last, pf_shift_state, pf_ticks / pf_ticks_set) and the variables of irq_data.c the engine shares;
- the mouse calls of mouse.c / mousedrv.c / services.c on events.c's pointer (the coordinates of the interface: x
  0..639, y the range the program sets - the units pf_mouse_set_range_x / _y and pf_mouse_set_pos take);
- the checked heap of mem.c (pf_mem_alloc / pf_mem_free / pf_mem_fatal_error) and pf_dosmem_alloc / _free;
- the file wrappers of file.c and services.c on the DOS-name layer (src/platform/host/dosfs.c, through the same C
  library names: tools/port/compat.h);
- services.c / printer.c / criterr.c / vpage.c: what has no device on the host answers as the machine's no-op does.

Why not shared now: the key readers, the heap and the file wrappers are fragments of original modules (irq.c m17f50 /
m40700, mem.c m16f10 / m40d80, file.c m161c0 / m411e0) interleaved with the DOS code, and their data are objects of
the DOS map (irq_data.c's key state and code table, whose layout B1064 reads across).  Moving them into a shared file
changes the modular objects: CODE.2's pf_key_is_down shares its return instruction with the pf_key_empty_stub that
follows it in irq.c (exact build; b4 compares the function's bytes), pf_ticks_set's cli / sti bracket is DOS's, and
moving irq_data.c's variables changes the data layout every host build reproduces.  That is a phase-4-rules step
(tests first, a phase-4 list entry for pf_key_is_down, mutation records), not a re-wiring: section 7, item 1.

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
  CODE.1 145 lines, CODE.2 147 lines: identical; 21 lines also checked against what the DOS source says.  Not probed:
  a press of 59h..80h (B1064: the readers index behind the code table; what lies there is the link's - the direct
  backend defines the table under its DOS name so that the SDL program's layout puts it where the map has it);
- the 6 lock-step scenarios against the fake runs (chars, sdl1, walk1, inv1, save1, menu1: exit codes, CHARS, the
  save files, 23 shown pages) pass on the direct program as on the machine;
- the real-time tests (timer rate, keys, no re-entry, the audio lock, shutdown, 20 cycles without memory growth).

## 4. Event delivery: every wait loop reaches an entry point

The direct backend delivers the timer, the keyboard's bytes and the mouse only when the program calls it (events.c):
at every read of the tick counter (the glue's pfsdl_ticks -> pfm_tick_read), the key polls of the glue, every mouse
call (pf_mouse_read_status, set_pos, set_range_x / _y, get_motion, install_callback, reset), the end of a held section
(pf_irq_restore, pf_irq_enable, pf_ticks_set, vga_modex.c's _enable) and every AIL call (the adapter holds the
delivery while it holds the audio lock: pfm_hold / pfm_release, the machine's flags_save_cli / flags_load).  No signal.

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
  (ail_sequence_status(...) != 2)`, `while (ail_sequence_volume(...))`) and dialogue_say_line's voice waits
  (snd_sfx_is_playing -> ail_digital_playback_status, behind mouse_poll_buttons): on DOS they read the driver's memory
  that AIL's own timer interrupt changes; on both SDL backends each call is the adapter's, which advances nothing
  itself but takes the audio lock that the audio thread renders under, and its release is an entry point - the loop
  ends when the audio thread has played the sequence to its end / the fade to 0 (no audio device: the adapter answers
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

1. The key state machine is split: the engine's kbd_on_key writes g_kbd_key / g_kbd_shift / g_kbd_last_move_key and
   calls pf_key_held_add / _remove; the readers and the variables are the backend's (irq.c, irq_data.c, and again in
   native.c).  Recommendation: move the readers, the held list, the code table and the five variables into the
   engine's input layer (src/engine/input), leaving the backends the byte and the tick - a phase-4-rules step (B1064's
   layout, CODE.2 pf_key_is_down's shared return, renames out of pf_).  Then native.c loses its copy.
2. The checked heap (pf_mem_alloc / pf_mem_free) is platform-independent logic in mem.c; the same move into
   src/platform/common (or the engine) under the rules; the DPMI wrappers stay DOS.
3. The file wrappers of file.c are C library calls; the DOS ones and native.c's are the same text: a shared file once
   the fragments can be cut out of m161c0 / m411e0 (exact build) - or accepted as two backends' thin wrappers.
4. Video: vga_modex.c (the mode-X primitives) lives in src/platform/dos but is VGA code both configurations link;
   misc.c, scaleblt.c and raycast.c program the sequencer / graphics controller themselves (section 5); mousecb.c
   reads vga_modex's private state.  Decision 6 (a linear frame buffer) decides whether they become pf_video calls.
5. The sound: the game calls ail_* (27 calls); a pf_audio.h at that level (5.F's list) is the owner's decision.
6. The mouse coordinates of the interface are the DOS driver's (x 0..639, ranges in driver units, column = x / 2):
   the direct backend keeps them; a pixel-based pf_mouse API would change the engine's calls.
7. pf_mouse_event_callback, pf_mouse_present & co. (mousedrv.c) are logic, but CODE.2's callback carries a register
   pragma for the assembler stub (`modify exact [eax gs]`): written again in native.c, not moved.

## 8. Not covered

The direct backend has no signal: a stretch without an entry point delays events (section 4).  Only Linux was run
(no POSIX-specific call is left in src/platform/native: pthread mutex, clock_gettime, nanosleep).  clang and the
sanitizer build were not run on BACKEND=direct (sdlprog.py --sanitize --backend=direct builds build/sdl-san-direct).
