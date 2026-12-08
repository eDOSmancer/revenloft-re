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
