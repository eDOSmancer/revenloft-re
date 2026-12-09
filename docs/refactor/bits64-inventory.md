# 64-bit: inventory and design (phase 5, lane 5.U)

docs/REFACTOR.md 6.6 "Status: 5.U", 5.10 row "64-bit".  The host and SDL builds of lanes 5.C - 5.S are 32-bit
(`-m32`): `int`, `long` and every pointer are 4 bytes, and the game's data lie in the DOS build's map order at the map's
distances (tools/port/hostprog.py data_layout; checked by `make layout-audit` rows HOST / SDL), so that the
original's out-of-bounds defects (docs/refactor/original-bugs.md) read and write what they read and write on DOS.
This file counts every place where the program depends on `sizeof(void *) == sizeof(int) == sizeof(long) == 4`, and
says how the 64-bit build of the SDL direct program handles each class without changing the 32-bit builds.

Measured on the tree of refactor-int 413fc473 with the objects of `make SDL=1` (the direct program: CODE.1 68 and
CODE.2 153 objects), each C unit compiled twice with the host build's game flags (tools/port/hosttest.py cflags), once
`-m32` and once `-m64`, with `-Wpointer-to-int-cast -Wint-to-pointer-cast -Wint-conversion
-Wincompatible-pointer-types -Wformat`; data objects compared by their section sizes (`-fdata-sections`), struct and
union types by their DWARF sizes and members.  The scratch tools are not part of the tree (they ran from build/5u/).

## 1. Counts per class

| # | class | count | where |
|---|---|---|---|
| 1 | `long` (Watcom: 32 bits; LP64: 64) | 290 lines in 31 files above the platform (raycast.c 62, floor.c 57, misc.c 18, c2xref.h 17, sprscale.c 14, vram.h 13, record_fmt.c 12, vmath.c 12, scaleblt.c 12, level_fmt.c 8, save_fmt.h 8, ...); no `long long`, no `%l` format | every use is a 32-bit quantity: 16.16 arithmetic that wraps at 32 bits (vmath.c), the dword records of the ray caster (`long *r`, raycast.c), format fields (fmt_get32), the generator's state (rng.c), VGA addresses (vram.h) |
| 2 | pointer / integer casts of different size (`-m64` only) | 13 with the game's `long` at 64 bits (raycast.c 6, sprite.c 4, sys.c 2, misc.c 1); 248 with `long` at 32 bits (vga_modex.c 162, raycast.c 34, misc.c 18, floor.c 8, sprite.c 4, sprscale.c 4, scaleblt.c 3, sys.c 2: `(unsigned long)ptr` as the address integer) | phase 4's marks of the same class: ptr-int 19, addr-cast 85 (make phase4-status; the DOS backend's and lx.c's not linked here) |
| 3 | implicit pointer <-> int conversions | 0 (`-Wint-conversion` silent in both widths) | phase 4 typed them |
| 4 | data objects that hold pointers (larger under `-m64`) | 168 objects (143 names): 148 of the original program (in the reference image), 20 new of the refactor | table 2 |
| 5 | struct / union types with pointer members (larger under `-m64`) | 25 types, 80 pointer members | table 3 |
| 6 | record sizes checked at compile time that fail under `-m64` | include/sizes.h: container_type (10), res_header (9), the offset of container_type.id_mask, sintab_masks (100); the state checks c1stchk.h / c2stchk.h for every member behind a pointer member of game_state, world_state, world_data, chargen_state | they find class 5 |
| 7 | records allocated by a constant size | `RES_ENTRY_SIZE` 9 (resfile.c: `count * RES_ENTRY_SIZE`, indexed as struct res_entry, 13 bytes under `-m64`: a heap overrun) | the "9-byte cache entry" of REFACTOR.md 5.10 |
| 8 | heap block header (src/platform/common/heap.c) | 0: the 10-byte header holds an int magic at +6, no pointer; the block behind it is not 8-aligned (x86 accepts) | |
| 9 | the launcher block (LAUNCH.BLK, 256 bytes) | 0 pointers (bytes and words) | |
| 10 | x86-32 machine code as data | 0 in the direct program: the SINTAB scalers, the mouse callback stub and the AIL drivers are not linked (IMPL=c C references, src/platform/native, src/platform/sdl/pfaudio.c) | |
| 11 | remaining assembler | 0 objects compiled; the data of the assembler objects come as bytes from the reference image (DATA.s: no pointer stored by an assembler object is read by C code as a pointer - castcell's bit table, sintab's tables, the VGA state block) | |
| 12 | out-of-bounds layout that reaches pointer storage | link/modular/adjacent.txt: g_encumbrance_limits -> g_cannot_find and -> g_drop_member_prompt (B162: rows past the table read the two string pointers' bytes); g_fixture_types -> g_view_param_a, g_missiles -> g_party_x, g_monsters -> g_view_scale_table (world_state pointer members ahead of other objects); B1102's party[7] reaches g_head / g_view / g_game / g_world (state objects holding pointers) | an 8-byte pointer moves every byte behind it |
| 13 | addresses the game sees that a 64-bit process places above 4 GB | the heap (glibc malloc behind pfm_malloc), the game thread's stack (pthread), argv, getenv (CODE.2), `stdout` (FILE *), `__ctype_b_loc()` (used, not stored) | with them, every pointer kept in an `int` (class 2) or in a 4-byte slot loses its upper half |
| 14 | the platform boundary with `long` / `size_t` in a prototype | pf_vram_read / _write / _fill / _copy_to / _block, bios_video, pf_video_address_pixels (vga.c, `unsigned long`), lseek, the C library's size_t functions (compat.h already renames memcpy, memset, memmove, strlen, read, write to 32-bit wrappers on LP64) | the caller's and callee's widths must agree |

## 2. Data objects that hold pointers (class 4), per file

Original = an object of the reference image (tag phase2), whose place and bytes the out-of-bounds defects may depend
on; new = an object of the refactor (interfaces of phase 3 / 4), not in the original image.

| file | original | new | objects |
|---|---|---|---|
| src/app/code1/main_data.c | 4 | | g_err_open_init, g_err_open_text, g_msg_click_accept, g_step_table (8 function pointers) |
| src/app/code2/main_data.c | 30 | | g_level_col_doors (130), g_level_col_wall_objects (128), g_level_trigger_scripts, g_frame_strip_left / _right, g_fmt_time_of_day, g_msg_* and the ptr tables PTR_0005bee8 .. PTR_0005bf28, the sintab block pointers |
| src/engine/audio/music_data.c | 10 | | g_snd_cfg, g_snd_seq_buf, g_snd_state_buf[8], g_snd_timbre_bank, g_snd_timbre_cache |
| src/engine/audio/sfx_data.c | 2 | | g_snd_sfx_buf |
| src/engine/cine/player_data.c | 2 | | g_cannot_find, g_cine_buf |
| src/engine/core/sys_data.c | 13 | | g_cfg, g_game_title, g_mouse_state, g_res_groups, g_res_header, g_res_load_hook, g_sys_idle_hook |
| src/engine/gfx/text_data.c | 14 | | g_lzss_dst, g_lzss_row_buf, g_lzss_sprite_hdr, g_rle_ptr, g_stream_ptr, g_text_colour, g_text_font |
| src/engine/view/sky_data.c | 1 | | g_sky_sets |
| src/game/combat/combat_data.c | 4 | | g_fmt_* (4 strings) |
| src/game/items/use_data.c | 7 | | g_fmt_*, g_msg_* (7 strings) |
| src/game/level/load_data.c | 3 | | g_msg_* (3 strings) |
| src/game/script/dialogue.c | 2 | | g_drop_member_prompt, g_named_npc_table (struct named_npc[10]) |
| src/game/spells/cast_data.c | 11 | | strings |
| src/game/ui/automap_data.c | 2 | | g_automap_saved_fixtures, g_automap_saved_notes |
| src/game/ui/credits_data.c | 1 | | g_credits_lines[17] |
| src/game/ui/frontend_data.c | 1 | | g_manual_quiz (struct manual_question[51]) |
| src/game/ui/inventory_data.c | 7 | | g_container_types (struct container_type[62]), g_charges_label, g_desc_bar_save, g_doll_hotspots, strings |
| src/game/ui/menu_data.c | 27 | | g_menu_entries[8], g_option_labels[10], g_ui_saved_strips[10], g_spellbook_rows[6], strings |
| src/game/ui/spellpanel_data.c | 3 | | strings |
| src/game/world/interact_data.c | 3 | | g_msg_inventory_full[2], strings |
| src/res/sintab.c | 1 | | g_sintab_pool |
| src/engine/cine/cinehook.c, src/game/story/cine_story.c | | 2 | g_cine_story_ops, cine_story_ops |
| src/engine/core/engtick.c, sysesc.c | | 3 | registered_tick_hook, g_sys_esc_hook |
| src/engine/gfx/sprops.c, src/engine/input/ptrhook.c, src/game/ui/pointer.c | | 4 | g_res_sprite_ops, g_pointer_game_ops, pointer_game_ops |
| src/engine/view/scene.c, scenehk.c, src/game/level/scene_ops.c | | 4 | g_view_scene, g_view_scene_ops, view_scene, view_scene_ops |
| src/platform/common/pfhost.c, src/res/reshost.c, reclaim.c | | 6 | host_table (x2), g_mem_reclaim |
| src/res/save_fmt.c | | 1 | save_fmt_image (also class 1: `long` members) |
| total (both programs) | 148 | 20 | 143 distinct names |

Every original one lies in a data-only file (no function) but g_drop_member_prompt and g_named_npc_table (dialogue.c)
and g_sintab_pool (sintab.c, zero).  References by name in src/ and include/: about 1190 (176 assignments / increments,
38 addresses taken, the rest reads and declarations).

## 3. Struct / union types with pointer members (class 5)

| type | 32 -> 64 bytes | pointer members | where the storage lies |
|---|---|---|---|
| game_state (g_game) | 44040 -> 45064 | tiles.tile_data[256] (view_tiles) | state object, DOS offsets (c2stchk.h) |
| world_state (g_world) | 13248 -> 13268 | fixture_types, item_types, missile_types, monster_types, msgline_saved_rect | state object |
| world_data | 748 -> 752 | shade_table | state object |
| chargen_state (CODE.1) | 6358 -> 6382 | title_sprite, card_sprites[4], item_types | state object |
| container_type | 10 -> 14 | slots | g_container_types, initialised |
| named_npc | 12 -> 16 | name | g_named_npc_table, initialised |
| manual_question | 16 -> 28 | heading, answer, ordinal | g_manual_quiz, initialised |
| inventory_messages | 8 -> 16 | inventory_full, you_pick_up | g_msg_inventory_full |
| rest_cure, rest_cure_req | 36 -> 48, 24 -> 28 | cell, hurt_count, timer_slot | locals / tables of rest.c |
| res_header | 9 -> 13 | data | g_res_header, locals |
| res_entry | 9 -> 13 | data | heap, `count * RES_ENTRY_SIZE` (class 7) |
| res_group | 16 -> 20 | entries | heap (sizeof) |
| automap_notes | 8 -> 12 | data | g_automap_saved_notes |
| sintab_masks | 100 -> 104 | cos_table | the SINTAB block (sizes.h) |
| level_writer | 40 -> 44 | put | a local of the level writer |
| save_image | 43512 -> 43520 | charges_buffer, template_buffer | save_fmt_image (new) |
| view_scene | 68 -> 136 | 17 (the scene's tables) | g_view_scene, view_scene (new) |
| pf_host_ops, res_host_ops | 44 -> 88 | 11 function pointers each | host_table (new) |
| view_scene_ops (two), cine_story_ops, pointer_game_ops, res_sprite_ops | 8 / 16 -> 16 / 32 | function pointers | ops tables (new) |

## 4. Design

**Decision: the game keeps its 32-bit data model; its code is LP64.**  What the game stores - its data objects, the
members of its records and state objects, its heap records - keeps the sizes and the places it has in the 32-bit
builds, which are the DOS build's: a pointer stored there is a 4-byte slot holding an address below 2 GB.  A pointer in
a local variable, a parameter or a return value is a native 64-bit pointer.  The lossless argument of the 32-bit
builds then holds unchanged for the 64-bit one: the same layout at the same distances (the layout audit's host check
applies as it is), the same bytes in the slots the out-of-bounds defects read (B162 reads a string pointer's four
bytes in both), and saved files that cannot change (serialised field by field since step 3.5; no pointer of classes 4 /
5 is written).  The 32-bit builds do not change: every construct below is the original text under the original
compilers and Open Watcom 2 and the plain type in the 32-bit host / SDL builds (gate b4 equivalent, layout audits and
tests unchanged).

1. *`long` is 32 bits in the game* (class 1).  The game's objects and the per-program platform objects (native.c,
   pfaudio.c, glue.c) are compiled with compat.h's `long` as `int` (`PORT_LONG32`, the 64-bit probe's switch), and so
   is the VGA model (vga.c), whose functions the game calls with `unsigned long` arguments (class 14): both sides of
   each prototype have the same widths.  The sources keep `long`: under Watcom it is the 32-bit type they mean.  Not
   chosen: a typedef in 290 lines (no object would change, but every later line of C would have to remember it).
2. *Low memory* (classes 2, 13).  The 64-bit program is linked without PIE (code, data and literals below 4 GB, the
   small code model); the game's heap (pfm_malloc, and the DOS blocks of the direct backend) is an arena mapped below
   2 GB (MAP_32BIT); the game thread's stack is mapped there too; `_argv` and getenv's result are copies there.  Every
   pointer the game turns into an `int` or keeps in a slot then survives the round trip (the 248 casts of class 2 need
   no change), and an address that does not fit is stopped where it is stored (P32_SET checks it).
3. *Pointer storage as 4-byte slots* (classes 4, 5, 7): include/p32.h.  `P32T(T)` declares a stored pointer to T:
   `T *` for the original compilers, Open Watcom 2 and the 32-bit host builds; in the 64-bit build (PF_P32_SLOTS) a
   packed 4-byte union that carries T.  `P32_GET(x)` reads it as a `T *`, `P32_SET(x, v)` stores (its value is the
   pointer, as an assignment's), `P32_INIT(v)` is an initialiser; in 32 bits each is the plain expression, so the text
   the Watcom compilers see differs from today's by parentheses only.  The union cannot be used as a pointer: the 64-bit
   build finds every access not converted.  The record and state checks (include/sizes.h, c1stchk.h, c2stchk.h) hold
   unchanged in 64 bits - no `-m64` variant of any size; RES_ENTRY_SIZE stays 9.  Function pointers through a function
   type (`P32T(hook_fn)`).
4. *Initial values* (gcc and clang cannot initialise a 4-byte object with an address): in the 64-bit build a data-only
   source file (no function: every original pointer object but two lives in one, section 2) is compiled `-m32 -S` and
   its assembly assembled as an x86-64 object - the 32-bit build's bytes and sizes, each address a 32-bit absolute
   relocation (R_X86_64_32: the linker refuses one that does not fit).  A code file with an initialised slot
   (dialogue.c: g_drop_member_prompt, g_named_npc_table) gets those objects' sections, with the literals they name, the
   same way.  A check compares every data object of the 64-bit compile with its 32-bit twin: equal sizes, but for the
   refactor's own native objects (item 5).
5. *The refactor's own pointer objects* (the 20 new ones of section 2: ops tables of function pointers, hooks, host
   tables, the scene record): not original data, absent from the reference image, so no access of the original code
   reaches them.  In the 64-bit build they stay native and lie behind the program's ordered objects (inside its data
   block, restored per run as the rest); their place in the map's order keeps the 32-bit image's bytes.  The layout
   check skips an object out of its place only when the reference image does not have it (a rule, checked per object,
   not a list).
6. *Records only in locals or the heap* (rest_cure, rest_cure_req, level_writer, res_group): native; a slot only where
   the record's size is used as a number (res_entry) or the record lies in the data (the rest).

**Why not widen.**  The alternative - native 8-byte pointers everywhere, records and state objects at their 64-bit
layout, the save formats serialised field by field (they already are) - writes less: no access changes.  But each of
the 168 objects and 25 types moves the bytes behind it, so the DOS layout the defect register depends on (class 12) is
gone in the 64-bit build: the layout audit would need a 64-bit notion of "the same place", every defect that reaches
pointer storage (B162) or crosses a state object holding pointers (B1102, the world_state pairs) would read other
bytes than in the 32-bit builds, and the lossless argument would rest on the tests alone.  Run on that layout (the
pointer objects out of their places), the audit gives CODE.1 2 and CODE.2 155 new candidates on 12 objects
(g_container_types 67, the slot store behind it 62, g_save_dir_template 10, ...), each to be reviewed from the original
code, and B162 / B1102 would have to be re-registered as differing.  The slots cost about 1300 access lines
(`P32_GET` / `P32_SET`), mechanical, each found by the compiler in the 64-bit build and proven by gate b4 in the DOS
build; the widening cost is the reviews and a weaker argument, for ever.

## 5. Implementation (lane 5.U)

`make SDL=1 BITS=64 [HOSTCC=clang]` builds build/sdl-direct-64[-clang]/ravenloft (tools/port/sdlprog.py --bits=64; the
direct backend only).  What the build does, in the order of section 4:

- `long`: the game's objects with `-DPORT_LONG32` (compat.h), and (after lane 5.T) the direct video video.c, whose
  services the game calls with its `long`.  native.c and pfaudio.c (per program) keep the host's
  `long` (their game-facing functions return or take no `long` the game stores) and see the slot types
  (`-DPF_P32_SLOTS`, the mouse record of c1state.h / c2state.h).
- Low memory (src/platform/sdl/prog.c, src/app/sdl/main.c, src/platform/native/events.c, all under `__LP64__`): one arena
  of 768 MB reserved with MAP_32BIT, committed on use; pfm_malloc's blocks (power-of-two classes, a free list each),
  the game thread's 16 MB stack, the direct backend's DOS blocks.  p32_fault (prog.c) stops the program on an address
  above 2 GB stored in a slot; none happens in the tests.
- Slots: include/p32.h.  Converted: 131 pointer objects of the original (the 122 names of section 2 that are scalars or
  arrays of pointers - the other 7 are records holding slots -, the six state-member labels g_item_types, g_monster_types, g_fixture_types, g_missile_types,
  g_shade_table, g_msgline_saved_rect, and three pointer objects defined by assembler objects - g_quad_texture,
  s_sprite_scaler_table, s_sprite_column_ptr, whose C declarations read 8 bytes from a 4-byte label: class 15 below);
  the pointer members of container_type, res_header, res_entry, res_group, sintab_masks, automap_notes, view_tiles,
  world_state, world_data, chargen_state, manual_question, inventory_messages, named_npc; the pointers to slots in
  struct view_scene and the two loaders that store through one (res_item_types_load, level_fmt_get_work_fixtures).
  About 1300 lines in 117 files, by a converter run in build/ (not kept): every access is P32_GET / P32_SET / P32_ADD /
  P32_POSTINC, every declaration P32T / P32S / P32SP / P32_FN, every initialiser P32_INIT.  Seven data files include
  p32.h in a region of their own ahead of their fragments (the original modules define their data before any
  include).  The type macro is P32T, not P32: two test drivers (t_inv1.c, t_inv2.c) define a macro P32 of their own,
  and their mutation records are keyed by their text.
- Initial values: every data-only unit is its `-m32 -S` assembly assembled for x86-64 (by the compiler's own
  assembler: clang writes directives gas does not know); dialogue.c's two initialised slot objects are spliced from it
  into the 64-bit assembly (`64-bit: ... from the 32-bit compile` in the build's output).  The storage check (the
  build's lines `64-bit CODE.n: 0 data objects not converted`) compares every data object of both compiles.
- The refactor's own objects with native pointers (CODE.1 4 or 5, CODE.2 12 or 13 - gcc keeps the two static host
  tables as data, clang folds them): behind the ordered objects (hostprog.data_layout native=, the list in
  <build>/<PROG>/native64.txt); `make layout-audit SDL=1 BITS=64` (layoutaudit.py --bits64) skips exactly these and
  fails if one of them is an object of the reference image.

Found by running (not visible to the compile-time finders):

| # | class | count | handled |
|---|---|---|---|
| 15 | pointer objects defined by an assembler object's data (DATA.s, 4 bytes) and declared in C as pointers | 3 (g_quad_texture, s_sprite_scaler_table, s_sprite_column_ptr) | slots |
| 16 | an address plus an unsigned 32-bit offset that the original lets wrap (an index of -1 in an unsigned: B1120's item_is_weapon(-1)) | 1 | `P32_IDX` (a signed offset in the 64-bit build, the expression itself in 32 bits) |
| 17 | a data-only unit holding a native object of the refactor (sprops.c g_res_sprite_ops) | 1 | the 64-bit object, slots spliced |
| 18 | (lane 5.X, by the 64-bit sanitizer build) a pointer stored into a heap block through a cast or a typed pointer to pointer, the block laid out as in DOS: the font block's sprite set (its first 4 bytes, the widths behind: `*(struct sprite_set **)block` in font.c, read as `*(void **)` / `*(char **)` / `*(unsigned short **)` in text.c, automap.c, inventory.c and res_font_free's `void **`) and the elements of g_sky_sets (allocated 4 bytes each, written as native pointers) | 2 kinds, 29 accesses (25 of the font block, 4 of the sky sets) | slots: rescodes.h FONT_SPRITE_SET / FONT_SET_SPRITE_SET; P32SP's elements are slots (p32.h) |

Results (gcc and clang): the storage check 0 / 0, `make layout-audit SDL=1 BITS=64`: 703 objects at their DOS map
distances, 35 adjacent pairs, PASS; `make sdl-test BITS=64 T=--e2e`: the lock-step scenarios against the same fake
runs and expected files ("10 of 10" and chars: sdl1, walk1, inv1, save1, menu1, work1, load1, load1d, xqsave1, xqload1 - CHARS,
the save slots, WORK's level files and SAVE.DAT byte for byte); `T=--rt`: the real-time tests (timer rate, keys, no
re-entry, audio lock, the first monster in five new games, 60 program runs without growth).  The DOS build and the
32-bit host / SDL builds: gate b4 CODE1 397 / CODE2 722 equivalent, 0 different; the 32-bit rows unchanged.

After the merge of lane 5.T (the direct build's own video, src/platform/native/video.c per program, display.c per
process): video.c is compiled with the game's widths (PORT_LONG32, the slot types; compat.h now pre-includes
<stdint.h>), the VGA model is no longer linked (tools/port/long32.h withdrawn), and `make sdl-test BITS=64 T=--unit`
runs t_vidnat at 64 bits - which found struct pfn_display's `unsigned long start` read at two widths by video.c and
display.c (now `unsigned`: the same type in the 32-bit builds).

After the merge of lane 5.V: `make sdl-test BITS=64` passes its 11 scenarios (each program run also against the DOS
integration runs of the original; slsave1 / slload1), gcc and clang.

Not done (lane 5.U): t_sdl.c and the backend contract (t_contract.c) are built 32-bit only (the 64-bit rows run t_vidnat, the
e2e and the rt tests); a sanitizer build in 64 bits (SAN=1 BITS=64); the classes 15 / 16 are found by running, so a
wrap or an assembler-defined pointer that no test reaches would show only as a fault (p32_fault, or a crash).

Lane 5.X (docs/REFACTOR.md 6.6 "Status: 5.X"):
- *t_sdl and the contract at 64 bits.*  `make sdl-test BITS=64` (gcc and clang) builds tests/sdl/t_sdl.c with t_vgalin and
  t_vidnat -m64 (the direct backend's events.c / display.c, map.c, the sound interface and the audio engine, ymfm, the DOS
  name layer; src/platform/sdl/prog.c for the low arena of the DOS blocks, whose address below 2 GB is a new check) and the
  backend contract with its direct variant -m64 (the game's units with the 64-bit build's flags and their 32-bit twins,
  sdlprog.bits64_twin; native.c / video.c / t_contract.c with the slot types; the refactor's native objects behind the
  ordered data; a stored pointer not converted fails the row) against the machine variant of the 32-bit build, the reference
  (the DOS backend has no 64-bit build): CODE.1 186 / CODE.2 191 lines identical, 23 / 26 hand checks.
- *The 64-bit sanitizer build* `make SDL=1 BITS=64 SAN=1` (build/sdl-san-direct-64; ASan / UBSan recoverable, the game's
  objects without global redzones, as the 32-bit one) and `make sdl-test BITS=64 SAN=1`: unit, contract and the 11
  scenarios pass.  Its first run found class 18 (table above): the font block's glyph sprite set stored as an 8-byte
  pointer into the 4 bytes ahead of the width table (the widths of the characters 0 .. 3 overwritten; no test shows them)
  and the sky sets' elements written as 8-byte pointers into a block of 4 bytes per set (the block's slack took them).
  Fixed at the cause: both are slots now (the DOS objects the same but their line records).  sdltest.py san_report lists
  every report of the scenarios by site and fails the 64-bit row on a misaligned load / store of a pointer type (a
  native pointer in the DOS layout) or any AddressSanitizer error; run on the first run's reports it names the 15 sites of
  class 18.  After the fix: 797 reports at 65 sites in the scenarios' 13 runs, none of the two classes; the unit tests
  none; the contract's direct variant 7 per program (the checked heap's 6-byte header read as an int, B1064's presses
  looked up behind the code table).  Left as reports (not judged, not skip-listed): the misaligned accesses of the packed
  DOS records and the views that read past an object, as the 32-bit sanitizer build has them (native-inventory.md
  section 10).
