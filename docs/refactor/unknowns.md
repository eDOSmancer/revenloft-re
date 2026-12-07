# Unknowns

What phase 1 could not settle, kept for later: the functions and objects whose purpose the per-file readers could not
determine, open naming questions that need a type or layout change (phase 4), dead code, and every database row whose
name is still a `guess`. Update an entry when a test or a reading settles it; the database (`names/*.csv`) stays the
place of the names themselves.

## 1. Purpose not (fully) determined (per-file reports)

- (s1) the `+= 0x204` after each tile read in sintab_load (meaning of the offset not established).
- (s1) the meaning of the tiles 0x20-0x33 / classes 3 and 5 beyond the observed rules (see comments); gfx_string_width returns only the width of the last line (that is how the loop is written).
- (s1) rest_party's dead-store lists and spellbook_draw_list's helper h0 are pure STANDIN scaffolding (no meaning); `spellbook_palette_peek/dim` meaning inferred from the flag name (bright palette shown at the screen edge).
- (s1) ui_msgbox's second argument (0x36), the literal screen coordinates of the options / save screens, the `g_time_of_day & 0xffff0000` test in rest_party (it is read as "start of the time-of-day cycle"), the exact meaning of kind 6 cell objects with bit 2.
- (s2) gfx_wipe_random_rows (the copy_rect argument order is unclear: k runs 0..399 but is passed as the first coordinate; the name says rows, the loop wipes strips in x); combat_monster_attack: effect bit 0x4000 (a ward that reflects 2d6 against undead/draining attackers; no EFFECT_ name known); monster type numbers (0xf, 8, 0x11, 0x18, 0x21, 0x12, 9, 0x50). Settled: the first coordinate is the row (400 lines) as in the video record; name kept, summary corrected.
- (s2) monster flag bit 8 (set with a timer by spells 0x1a, 0x19, 0x5c, 0x29: some "held / frozen" state), bit 0x200 in spell_mark_undead, bit 4 of the dword at +0x31 of the monster type (turn undead resistance), bit 0x10000000 meaning (m2af90 calls it MONSTER_HUNTING; the ray fan requires it to hurt a monster), item 0xa5 (shield conjured by spell 0x56), the item numbers 0x44 (ring) and 0x67 (hand item) that protect against missile types 0 and 1, the missile type numbers, spell_cast cases whose spells I did not name.
- (s3) none. Scene numbers 1, 2-6, 7, 9 are described by their effect only; their story meaning is not named.
- (s3) the exact meaning of the first argument 0x80 of floor_item_drop; what status bit MEMBER_STATE_0040 means for dialogues.
- (s3) nothing; meaning of the effect bit 0x400000 (set while item 0x67 is held in a hand), the scroll story event 0x3a and quest flag 0xba (set on every scroll reading) are only described. Item 0x35 takes items 0x61..0x64 (quest flags 0..3).
- (s4) m2af90 `mon_think`, `mon_think_type8_stalker`: the description follows the code; what the `top` counter modes 1..3 mean (and monster type 8 / 15 / 9 by name) is not known. The monster flag bits 0x10 (flees), 0x80 (slow), 0x8 (cleared when the timer expires, meaning unknown), 0x4000000 (ambient mover) are inferred from use.
- (s4) m2af90 `mon_wander_next_target`: the fixed area (rows 0x2d..0x3a, columns 0x42..0x4d) belongs to an unidentified level.
- (s4) m2af90 `mon_is_repelled` (now `mon_cannot_see_party`, settled): the code says: a member is invisible, or all living members have invisibility-to-undead and the type is undead with at most 4 hit dice. Probably better `mon_party_unseen`.
- (s4) m29c80 `pf_mouse_event_callback`: the game's "row" is the driver's y (0..399) and "column" the driver's x halved (0..319); the struct mouse_state member names x / y follow the game's row / column order, which is confusing (see below).
- (s4) m28d90 `front_recolour_cursor`: what the remapped colour indices mean is not known (comment says only that they are moved).
- (s4) the exact intent of the two-weapon rules in `member_hand_usable` (heavier weapon blocked, off hand on a tie; the three grip branches differ in small ways); what bit 2 of the monster flags and cell flag 0x40 mean in the story_use_* functions (probably "active / switch pressed"); the fixture type 0x9b in `story_use_rod_of_rebirth`; effect of item 0x4f (sets monster flag 8 and a 0..4 * 180 tick timer).
- (s5) interact_click_lock: the pick-lock test (roll != 20 && roll >= thief level + 3) reads like a flipped test; kept as is. Story events 0x3e..0x41 are documented from the control flow only.
- (s5) hud_click_hand: items 0x7e..0x86 stay in the hand (cursed / bound items?) - meaning unknown.
- (s5) interact_wall_hit_far / interact_click_switch / interact_click_lock: tex_row / tex_col naming follows the calls (res = k over 0..127 = texture row, *pd = tex_col >> 6); the g_switch_hit_u*/v* names in the database look swapped against that (v0/v1 bound the row, u0/u1 the column).
- (s6) m3ac80 view_collect_monsters: the meaning of the state values (o->state 1, 2, 3) and of type 8 / 0x51 frame layouts is described by effect only; monster type bytes +0x19, +0x1a, +0x1c (unk_19, unk_1a, unk_1c) and +0x27 (unk_27, draw entry unk_0c) not named.
- (s6) m3ac80 view_draw_sprites: the arguments 0x58, 0x3c, 0x12 of view_draw_scaled_sprite (second layer offsets / flags) not named.
- (s6) m3c800 move_can_stand_at: marker record bytes a2..a9 (trigger index, teleport target fields) are used but not named.
- (s6) m3e340 sys_init: configuration block offsets 0x64, 0x66 and the words at +8, +0xa .. +0x14 (device codes, ports) not named.
- (s6) m3e340 ui_msgbox: the keys 'T' (0x54) and 'S' (0x53) are accepted (S as Y) - language variants? Not known.
- (s6) chargen_finish_and_exit: exit code 0xb (CHARGEN_EXIT_PLAY_KEEP) is treated as 0xa but skips closing the text file, cursor and devices; chargen_main_loop only returns 0 or 10, so 0xb must come from another module (not checked).
- (s6) chargen_deal_cards: the sprites of g_flyer_frames (0x15, 0x27..0x29) fly across the screen; I could not tell what they show (sprite 0x15 is also the blank card dropped at the end). The comment says "flying sprite".
- (s6) chargen_title_animation: resources 0x31..0x3d are not identified (sign 0x3b/0x3c/0x3d, banner 0x32/0x33, logo 0x34..0x3a).
- (s6) chargen_flip_cards: sprite 0x14 on card 7 (name card) means "show a frame", 0x15 "blank"; the exact meaning of the literals 0x14 / 0x15 in the card tests is not certain, so they stay literals.
- (s7) m1e0d0 `res_load_sound_block`: the two flag bytes after `size` of the sound header (members `flag_a`, `flag_b`).
- (s7) m1c2d0 `snd_sfx_queue`: the second argument is stored in the queue slot (member `unk_04`) but its meaning is unknown; `snd_sfx_queue_pan_stub` is empty (name suggests a stereo position variant).
- (s7) m1cef0: the device words at SOUND.CFG +8 and +0x14 (`struct snd_config`, members `unk_08`, `unk_14`); the value 0x71 at +8 skips the sound shutdown in `pf_mouse_reset` (apparently "no sound device").
- (s8) a373e7: five unlabelled helpers between view_draw_compass and the mouse code (strip/column grab and put, column slide, stipple mix) and the screenshot routine have no caller in calls.csv; described from the code only (probably dead code). The mix helper's purpose (which effect uses it) is unknown.
- (s8) a42620: the ray-caster internals (cast loop at 0x42954, the four hit recorders) are described at the level of what they read and write; the exact meaning of cell flag 0x100 and of the column record fields +0 and +0xc is not settled. Texture-id sentinel 0x93 = "nothing hit".
- (s8) a43de0: shade values and the row-table entries of view_build_plane_table (two bytes + two words) are described only structurally.
- (s8) a45680: the scaled sprite helpers (0x469d8, 0x46b14) are described from their data flow; the precise run / plane-mask logic was not traced.
- (s8) a1c7a0: sprite data layout (stride per row/column) not fully traced; comments avoid claiming it.

## 2. Open naming and layout questions (need a type or object change, phase 4)

- `g_automap_buttons` [4] and `g_automap_buttons_rest` (CODE.2) are one table of 12 rectangles ending in 0xffff (s1).
- `g_spell_slots` [2], `g_spell_slots_l3`, `g_spell_slots_tail` (CODE.2) are one 8-byte array (spell levels 1..8) (s1).
- `g_chargen_buttons` (CODE.1, int) is entry [0][0] of the constitution hit point table: with `g_con_hp_adjust` one `int[2][19]`; `g_con_hp_adjust[164]` holds 152 bytes of table and 12 of something else (s6).
- `g_age_base` / `g_age_dice_count` / `g_age_dice_sides` (CODE.1): one table of 3-byte records (base, count, sides) per race (s6).
- `g_race_ability_min_max` / `g_race_ability_max` (CODE.1): one table of (min, max) byte pairs, index race * 12 + ability * 2 (s6).
- `g_cfg` has two incompatible declarations (`unsigned char *`, `struct SNDCFG *`) in CODE.1; the 0x100-byte configuration block layout is in s7 / s6 (sound ports, device codes, +0x32 music device, +0x64 / +0x66 flags, +0x6c brightness, +0x72 manual check done).
- `g_level_env_table` / `_light` / `_param3` (CODE.2): three views of one 3-byte-per-level table (palette set, ambient shade, shade boost) (s4).
- `g_switch_hit_u0/u1/v0/v1` (CODE.2): v bound the texture row and u the column by use; the names may be swapped (s5).
- `pf_audio_state_table_size`, `pf_audio_timbre_cache_size`, `pf_audio_define_timbre_cache` (CODE.2 `decl` rows): entry stubs of the AIL run-time (functions 0x96, 0x99, 0x9a), named in CODE.1 without `_decl` (s8).
- `g_lzss_sprite_mode` is also the byte before `g_kbd_held_keys` (CODE.1 m17f50 / CODE.2 m40700 read the last held key through it) (s7).
- `struct mouse_state` members `x` / `y` are the row (0..399) and the column (0..319); not renamed while the test drivers use `.x` / `.y` (the compat block cannot map such short names).
- `g_member0_runtime` (+0x10b): the start of the run-time part of the member record; m33df0 reads the same area as hand cooldowns (s4).
- `pf_drive_count` (CODE.1) discards the count it computes (s7); `g_dos_find_buf` is unsigned char[43] in m40d80 and struct find_t in m411e0 (s6).
- Sprite header: `sprite_set_size` computes size * count + 8 (+1 with the key flag); the CODE.2 comments in m3f960 / m3e340 that say "width * height" are to be corrected (s7).
- Monster flag word bits 2, 8 (held / frozen: set with a timer by spells 0x19, 0x1a, 0x29, 0x5c and item 0x4f), 0x200 (spell_mark_undead); monster type immunity bits 1, 2, 8, 0x20 (missile_hit_monsters) and bit 4 of +0x31 (turn undead resistance); effect bits 10, 11 (absorption pool), 14 (ward), 16 (slow poison), 21 (party buff), 22 (item 0x67 in hand); cell flag 0x100 (ray caster) (s2, s4, s8).
- Quest flag and story event numbers without names: listed per file in s3, s4, s5, s6 (only five quest flags are named in include/story.h).

## 3. Dead code and written-only state (naming review, c2c / c2d)

- Functions without callers: `front_play_title_animation` (FUN_000297b8), `cursor_reload_shapes` (FUN_0002942c), `mon_step_toward_party` (FUN_0002b3f8), `level_cell_object_facing` (FUN_0002e9a0), `hud_msg_update` (FUN_0002c2c4), `move_clear_velocity` (FUN_0002f80c); the `gfx_scroll_*` wrappers, `snd_music_switch`, `snd_music_fade_to_song`, `snd_music_release_song`; in assembler the five helpers between `view_draw_compass` and the mouse code and the screenshot routine (a373e7, s8).
- Written-only state: `g_gfx_colours` (DAT_0005ef43), `g_gfx_planar` (DAT_0005ef45), `g_gfx_unknown_182` (DAT_0005ef53), `g_gfx_flag68` (DAT_0005ef68).

## 4. Database rows whose name is a guess

| program | name | kind | module | summary |
|---|---|---|---|---|
| 1 | `chargen_deal_cards` | func | m10010 | Draw the empty screen and then bring the nine cards in one after another with a small flying creature animation, ending with each card in place. |
| 1 | `chargen_draw_title_sign` | func | m10010 | Draw the title logo piece at the given offset (sprite 0x3c or 0x3d depending on direction) and its frame sprite 0x3b. |
| 1 | `cursor_sync_pages` | func | m150c0 | Before a transition: erase the cursor on the shown page and copy its save-under buffer to the other page. |
| 1 | `gfx_scroll_rows_a` | func | m164b0 | Scroll the screen contents by x lines using the latch copy (variant a; not called outside this module). |
| 1 | `gfx_scroll_rows_b` | func | m164b0 | Scroll the screen contents by x lines the other way (variant b; unused). |
| 1 | `gfx_scroll_cols` | func | m164b0 | Scroll the screen sideways by v pixels using the latch copy (unused). |
| 1 | `gfx_scroll_cols_back` | func | m164b0 | Scroll the screen sideways by -v pixels (unused). |
| 1 | `gfx_grab_sprite_into` | func | m172d0 | Like gfx_grab_sprite but fills a caller-supplied header block (size n, one sprite) from a screen rectangle. |
| 1 | `str_shift_chars` | func | m172d0 | Adds k to every character of a string in place (string obfuscation) and returns it. |
| 1 | `text_font_height` | func | m172d0 | Height of the font's glyph sprites (the sprite set's w member). |
| 1 | `pf_key_restore_last` | func | m17f50 | Makes the last held cursor key the current key again and clears the Space flag. |
| 1 | `gfx_mirror_picture` | func | m184d0 | Flips every sprite of a picture left to right in place. |
| 1 | `gfx_flip_picture` | func | m184d0 | Flips every sprite of a picture top to bottom in place. |
| 1 | `res_stamp_loaded` | func | m184d0 | Sets the last-use stamp of every loaded resource entry to c >> 5. |
| 1 | `res_loaded_count` | func | m184d0 | Total number of loaded entries over all resource groups. |
| 1 | `res_group_count` | func | m184d0 | Entry count of resource group n. |
| 1 | `res_reload_ui_font` | func | m184d0 | Releases all resources, reloads the UI font (index DAT_0005f0c0 of group 0) and locks it. |
| 1 | `pf_video_scroll_cols` | asm | a19ca0 | Scrolls the draw page contents sideways by v pixels (v/4 bytes per plane) with latch copies, forward for v >= 0 and backward for v < 0; no callers in the game (only the dead wrappers FUN_0003929c / FU |
| 1 | `pf_video_scroll_rows` | asm | a19ca0 | Moves (rows) scanlines from row offset to the top of the draw page with latch copies (forward), or the other way round for a negative offset (backward copy from the bottom); used by the dead scroll wr |
| 1 | `snd_music_release_song` | func | m1b060 | Release the registered sequence handle of song k at the driver (unused). |
| 1 | `snd_music_switch` | func | m1b060 | Switch to song k: songs not yet loaded fade in through snd_music_start_fade_in, loaded ones are resumed at the music volume or faded in over t (unused). |
| 1 | `snd_music_fade_to_song` | func | m1b060 | Stop the current song and fade song k in over t (unused). |
| 1 | `snd_sfx_queue_pan_stub` | func | m1c2d0 | Empty stub taking (a, b, volume): a positional sound call whose body was removed. |
| 1 | `res_load_sound_block` | func | m1e0d0 | Resource loader of type 5: copies the 0x1c-byte header the resource points to into a new block of 0x1b + size bytes and reads the data after it from the file. |
| 1 | `res_free_sound_block` | func | m1e0d0 | Frees a type 5 resource block. |
| 1 | `pf_audio_play_voc_file` | asm | a1e3b4 | Driver function 0x7b: AIL's play_VOC_file (load a VOC image for playback; lanes 5.D, 5.N). |
| 1 | `pf_audio_format_voc_file` | asm | a1e3b4 | Driver function 0x85: prepare a VOC file image for playback. |
| 1 | `pf_audio_sequence_volume` | asm | a1e3b4 | Driver function 0xaf: current volume of a sequence (used to wait for a fade to reach 0). |
| 1 | `pf_audio_set_sequence_tempo` | asm | a1e3b4 | Driver function 0xb2: set the sequence tempo (DAT_00032c40) over a number of milliseconds. |
| 1 | `g_pad_000304c6` | data | m10010 | Two filler bytes between objects (alignment). |
| 1 | `g_flyer_frames` | data | m10010 | Sprite ids of the 12-step flying animation used while dealing the cards (0x15, 0x27, 0x28, 0x29, 0x28, 0x27 twice). |
| 1 | `g_flyer_flip` | data | m10010 | Per-step flag: flip the frame horizontally before drawing (frames 4,5 and 10,11). |
| 1 | `g_pad_00032409` | data | m164b0 | Bytes between named objects (no name in the sources). |
| 1 | `g_pad_00032879` | data | m172d0 | Bytes between named objects (no name in the sources). |
| 1 | `g_pad_0003290c` | data | m172d0 | Bytes between named objects (no name in the sources). |
| 1 | `g_pad_00032931` | data | m17f50 | Bytes between named objects (no name in the sources). |
| 1 | `g_pad_00032b03` | data | m184d0 | Bytes between named objects (no name in the sources). |
| 1 | `g_pad_00032b15` | data | m184d0 | Bytes between named objects (no name in the sources). |
| 1 | `g_pad_00032b21` | data | m184d0 | Bytes between named objects (no name in the sources). |
| 1 | `g_pad_00032b95` | data | m1b060 | Bytes between named objects (no name in the sources). |
| 1 | `g_pad_00032ba6` | data | m1b060 | Bytes between named objects (no name in the sources). |
| 1 | `g_pad_00032c02` | data | m1b060 | Bytes between named objects (no name in the sources). |
| 1 | `g_pad_00032f72` | data | m1c2d0 | Bytes between named objects (no name in the sources). |
| 1 | `g_card_edge_colour` | bss | m10010 | 256-byte object whose first byte is the colour of the edge-on line drawn in the middle of the card flip. |
| 1 | `g_hp_min` | bss | m10010 | Lowest per-class level used as lower bound of the rolled hit points. |
| 1 | `g_hp_max` | bss | m10010 | Upper bound of the hit points (sum of maximum hit die per level divided by classes plus con bonus). |
| 1 | `g_pad_00038998` | bss | m172d0 | Uninitialised object no code references (keeps the BSS layout). |
| 1 | `g_pad_000389a0` | bss | m172d0 | Uninitialised object no code references (keeps the BSS layout). |
| 1 | `g_pad_000389a8` | bss | m172d0 | Uninitialised object no code references (keeps the BSS layout). |
| 1 | `g_pad_000389bc` | bss | m172d0 | Uninitialised object no code references (keeps the BSS layout). |
| 1 | `g_pad_000389c0` | bss | m172d0 | Uninitialised object no code references (keeps the BSS layout). |
| 1 | `g_pad_000389cc` | bss | m172d0 | Uninitialised object no code references (keeps the BSS layout). |
| 1 | `g_pad_00038a1c` | bss | m1b060 | Uninitialised object no code references (keeps the BSS layout). |
| 1 | `g_pad_00038a62` | bss | m1cef0 | Uninitialised object no code references (keeps the BSS layout). |
| 1 | `g_chargen_party_inv_tail` | view | m10010 | Offset +0x62 into record 0, used only as a base for B00036903/B00036907. |
| 1 | `g_vmode_feb` | view | m184d0 | View of a member of g_vmode (struct VMODE). |
| 1 | `g_vmode_f400` | view | m184d0 | View of a member of g_vmode (struct VMODE). |
| 1 | `s_pad_00031360` | local | a16060 | Eight unused bytes in front of the callback state. |
| 1 | `s_vga_unused_45` | local | a19ca0 | Stored once at mode set, no reader found. |
| 1 | `s_vga_line_x1` | local | a19ca0 | Line / sprite routine scratch (xchg target). |
| 1 | `s_vga_line_x2` | local | a19ca0 | Line routine scratch. |
| 1 | `s_vga_line_dx` | local | a19ca0 | Line routine scratch. |
| 1 | `s_vga_line_dy` | local | a19ca0 | Line routine scratch. |
| 1 | `s_vga_blit_flag` | local | a19ca0 | Flag tested before the planar block routines (non-zero: use the alternative path). |
| 1 | `s_vga_blit_a` | local | a19ca0 | Blit routine scratch. |
| 1 | `s_vga_blit_b` | local | a19ca0 | Blit routine scratch. |
| 1 | `s_vga_blit_c` | local | a19ca0 | Blit routine scratch. |
| 1 | `s_vga_blit_mode` | local | a19ca0 | Blit mode flag (0/1) set at routine entry. |
| 1 | `s_vga_blit_d` | local | a19ca0 | Blit routine scratch (cleared at entry). |
| 1 | `s_vga_blit_planes` | local | a19ca0 | Plane counter set to 4 by the planar block copy routines. |
| 1 | `s_pad_000330e0` | local | a1db80 | Eight bytes in front of the LZSS buffer. |
| 1 | `s_ail_isr_chain` | local | a1e3b4 | Address of the stub that restores the stack and chains to the previous int 8 handler. |
| 1 | `s_ail_timer_hooked` | local | a1e3b4 | Word set to 1 when the int 8 handler is installed. |
| 1 | `s_ail_loop_index` | local | a1e3b4 | Loop counter over the 16 drivers. |
| 1 | `s_ail_service_timer` | local | a1e3b4 | Handle of the timer created during init_driver. |
| 1 | `s_ail_max_drvr_size` | local | a1e3b4 | Constant 0xd7: largest accepted size of the driver description. |
| 1 | `lib_unused_0001df13` | decl | m10010 | Library routine declared with one int argument in main and two other modules but never called. |
| 1 | `lib_unused_0001df73` | decl | m10010 | Library routine declared without arguments in main and two other modules but never called. |
| 2 | `script_open_door_fixture` | func | m10010 | Marks the door fixture of kind 0x54 at (x, y) as open by setting its face bits to 1; used when no interaction object exists at the cell. |
| 2 | `story_irmgarde_breaks_wall` | func | m10010 | If IRMGARDE is alive in the party and quest flag 0x46 is clear, clears the wall type of one map cell, sets the flag, queues story event 0x33 and returns 1. |
| 2 | `automap_find_secret_door_at` | func | m106c0 | Index of the first fixture of type 0x54 at (x, y) from index i on, or -1. |
| 2 | `automap_find_ally_at` | func | m106c0 | Index of the first live entity at (x, y) for which one of two type predicates holds (drawn as tile 0x37, different from hostile monsters); -1 if none. |
| 2 | `automap_draw_overlay_frame` | func | m106c0 | Draws the eight frame/compass pieces around the automap window. |
| 2 | `spellbook_leave_palette` | func | m13a78 | Resets the palette and installs the identity colour map with the UI colours after the spell screen. |
| 2 | `spellbook_palette_peek` | func | m13a78 | When the mouse reaches the screen edge, loads the full-brightness palette once (flag set) and redraws the page. |
| 2 | `spellbook_palette_dim` | func | m13a78 | Reloads the level palette darkened to 6/8 for entries 0..235 and shows it again if the full-brightness palette was shown. |
| 2 | `save_update_fixture_flag` | func | m13a78 | Sets DAT_0005cf6c to 1 when the party stands on a type-6 object with bit 4 set and a non-zero byte at +6; else 0. |
| 2 | `ui_hide_side_panels` | func | m186c4 | Marks the four portraits for redraw, saves the state of the two side panels and clears them (unreferenced). |
| 2 | `spell_party_buff` | func | m186c4 | Plays the fade effect for all members, then gives every member not gone the effect bit 21 with a timer of caster level hours (spell 0x67). |
| 2 | `spell_invisibility` | func | m186c4 | Plays the fade effect for all members and sets effect bit 5 (cleared when the caster attacks or launches a missile) on the caster (spell 0x1b). |
| 2 | `spell_wizard_eye` | func | m186c4 | Moves the view forward along the facing in steps of 0x5000 until blocked, redrawing each frame, then restores the party position (spell 0x21). |
| 2 | `spell_flame_strike` | func | m186c4 | Spawns an effect record at the chosen monster, damages it for 6d8 unless immune, plays the animation and removes the effect (spell 0x7a). |
| 2 | `spell_mark_undead` | func | m186c4 | Sets flag 0x200 on every undead monster that is not absent (0x2000000); no visibility test; unreferenced. |
| 2 | `party_drop_pack_inline` | func | m1c704 | Drop every item of member who onto the floor-item list at the party position (hand-written copy; no caller). |
| 2 | `level_open_wall_by_monster` | func | m1c704 | When monster type 0x21 dies, set quest flag 0xb0 and open the wall cell it faced (clear the wall bits of the map cell). |
| 2 | `mon_type18_has_company` | func | m1c704 | Count live monsters of type 0x18 and return count != 1 (0 when the dying one is the only one). |
| 2 | `inventory_mode_no_right_click` | func | m1eee0 | Returns (mode & 2) == 0; layout copy kept in the source, never called. |
| 2 | `debug_pick_item` | func | m1eee0 | Debug item picker: the mouse y selects an item id, its description is shown, a left click puts it into the hand. |
| 2 | `level_remove_story_door` | func | m231dc | Remove the door record of kind 0x3c at cell (13,31) from the fixture list (after cinematic 7). |
| 2 | `item_drop_at_party` | func | m23f70 | Drop an object of type t at the party position (no caller). |
| 2 | `party_has_all_item_pieces` | func | m23f70 | 1 when the party (hand and all packs, nested) holds exactly fifteen pieces of item 0x75. |
| 2 | `dialogue_call_script` | func | m23f70 | Run the script from program counter v to its stop code and restore the previous counter (no caller). |
| 2 | `dialogue_goto_script` | func | m23f70 | Set the program counter to v and run until a stop code (no caller). |
| 2 | `story_dissolve_fixture_4e` | func | m23f70 | Remove the first fixture (door record) of kind 0x4e and spawn five sparkle objects at its position. |
| 2 | `dialogue_draw_screen_frame` | func | m23f70 | Draw the two background panels of the dialogue screen and the party panel (no caller). |
| 2 | `party_clear_start_spells` | func | m26810 | Clears the memorised/prepared nibbles of a fixed set of mage spell slots of member i. |
| 2 | `front_recolour_cursor` | func | m28d90 | Builds an identity colour map with 19 remapped entries and applies it to the cursor shape set. |
| 2 | `front_play_title_animation` | func | m28d90 | Plays an 82-frame full-screen animation from resources UI+0x7e.. with 18-tick pacing; returns 1 when Esc skipped it. |
| 2 | `gfx_page_show_with_item` | func | m29c80 | Shows page pg with the cursor re-drawn holding item spr: updates the held item image, copies the cursor save area to the other page, redraws. |
| 2 | `gfx_page_copy_region_with_item` | func | m29c80 | Like gfx_page_show_with_item but also copies region (row,col,h,w) of page pg to the other page. |
| 2 | `mouse_begin_view_click` | func | m29c80 | Sets the view-click-active flag (value 1) before a click on the 3D view is handed to the zone handler. |
| 2 | `mon_wander_next_target` | func | m2af90 | Advances the wanderer step counter modulo 6 and every sixth step picks a new random target position in a fixed region (rows 0x42..0x4d, cols 0x2d..0x3a). |
| 2 | `mon_think_type8_stalker` | func | m2af90 | Think routine for monster type 8: turns toward the party and chooses between wander, idle and attack-ready modes by random thresholds and distance. |
| 2 | `mon_think_type15_static` | func | m2af90 | Think routine for monster type 15: with 2.4 percent chance per call sets the attack-ready state, else advances its animation frame. |
| 2 | `mon_step_toward_party` | func | m2af90 | Computes the position one step (0x5000 in 16.16) from the monster toward the party along the major axis. |
| 2 | `mon_move_ambient` | func | m2af90 | Moves an ambient (flag 0x4000000) monster one step along its heading, waking it when the party is within 4 cells; some types expire after their animation. |
| 2 | `hud_expire_spell_panels` | func | m2c0c0 | Clears the two spell panel deadlines when they pass and sets the panel state to redraw. |
| 2 | `level_cell_object_facing` | func | m2c0c0 | Returns the low two bits of byte 1 of the wall object record of cell pos, 0 if none. |
| 2 | `move_clear_velocity` | func | m2c0c0 | Clears the 12-byte movement velocity block. |
| 2 | `interact_lock_key_pickable` | func | m307e8 | Is the lock type (lock object byte +6) one that thieves' tools can pick (ten lock types; church, jade cavern, catacomb, silver tower, elven tomb ...). |
| 2 | `story_gather_relics_scene` | func | m307e8 | Cut-scene run when the last of the four relics (FINGER OF COMMANDING, WITHERED HEART OF MORTAL ARDOR, LORD DHELT'S HOLY SYMBOL, ASSASSIN'S PARCHMENT) is picked up: party turns and walks to a spot, tim |
| 2 | `interact_wall_hit_far` | func | m307e8 | Locate a click on a wall column: report wall type, horizontal and vertical texture coordinate (0..127) and the cell column/row. |
| 2 | `party_member_can_act` | func | m33df0 | 0 when the level is in solo mode (header flag 0xff), the member is a rear member (n>=2) and one of the first two members still stands; else 1. |
| 2 | `member_hand_can_attack` | func | m33df0 | Does the item in hand slot k of member i allow an attack (weapon, throwable, hand spell, or empty hand unless blocked by the solo-level rule). |
| 2 | `snd_sfx_queue_pan_stub` | func | m37d20 | Empty stub taking (a, b, volume): a positional sound call whose body was removed. |
| 2 | `snd_music_release_song` | func | m38210 | Release the registered sequence handle of song k at the driver (unused). |
| 2 | `snd_music_switch` | func | m38210 | Switch to song k: songs not yet loaded fade in through snd_music_start_fade_in, loaded ones are resumed at the music volume or faded in over t (unused). |
| 2 | `snd_music_fade_to_song` | func | m38210 | Stop the current song and fade song k in over t (unused). |
| 2 | `gfx_scroll_rows_a` | func | m390d0 | Scroll the screen contents by x lines using the latch copy (variant a; not called outside this module). |
| 2 | `gfx_scroll_rows_b` | func | m390d0 | Scroll the screen contents by x lines the other way (variant b; unused). |
| 2 | `gfx_scroll_cols` | func | m390d0 | Scroll the screen sideways by v pixels using the latch copy (unused). |
| 2 | `gfx_scroll_cols_back` | func | m390d0 | Scroll the screen sideways by -v pixels (unused). |
| 2 | `pf_video_scroll_cols` | asm | a39922 | Scrolls the draw page contents sideways by v pixels (v/4 bytes per plane) with latch copies, forward for v >= 0 and backward for v < 0; no callers in the game (only the dead wrappers FUN_0003929c / FU |
| 2 | `pf_video_scroll_rows` | asm | a39922 | Moves (rows) scanlines from row offset to the top of the draw page with latch copies (forward), or the other way round for a negative offset (backward copy from the bottom); used by the dead scroll wr |
| 2 | `fixture_type_is_two_layer` | func | m3ac80 | True for fixture types 0x3c..0x43: they get a mirrored 8-frame animation and an extra overlay sprite drawn at h+8. |
| 2 | `move_cell_has_exit_gate` | func | m3c800 | True when a fixture of type 0xad stands on map cell (y, x). |
| 2 | `story_finale_enter` | func | m3c800 | The finale: puts the party at the castle gate (cell 0x26,0x37 on level 0x18), loads that level and lets Vladislav, Irmgarde and Tatiana leave the party (story event 0x11/0x12). |
| 2 | `story_mirror_flight` | func | m3c800 | Plays the 0x47 pictures of the closing mirror sequence from group 9 (Escape skips it) and then puts the party at the castle gate (level 0x11). |
| 2 | `story_mirror_touch` | func | m3c800 | Walking into a mirror marker (value 0x242..0x247): with quest flag 0x3e set it ends the game in the castle levels or brings the party out of the crypt, without it every living member takes 1d2 damage  |
| 2 | `party_elf_vision` | func | m3c800 | The first able elf (race 5) in the party has a 1 in 2 chance of receiving a vision (message 0x2cd). |
| 2 | `gfx_mirror_picture` | func | m3e340 | Flips every sprite of a picture left to right in place. |
| 2 | `gfx_flip_picture` | func | m3e340 | Flips every sprite of a picture top to bottom in place. |
| 2 | `res_stamp_loaded` | func | m3e340 | Sets the last-use stamp of every loaded resource entry to c >> 5. |
| 2 | `res_loaded_count` | func | m3e340 | Total number of loaded entries over all resource groups. |
| 2 | `res_group_count` | func | m3e340 | Entry count of resource group n. |
| 2 | `res_reload_ui_font` | func | m3e340 | Releases all resources, reloads the UI font (index DAT_0005f0c0 of group 0) and locks it. |
| 2 | `gfx_grab_sprite_into` | func | m3f960 | Like gfx_grab_sprite but fills a caller-supplied header block (size n, one sprite) from a screen rectangle. |
| 2 | `str_shift_chars` | func | m3f960 | Adds k to every character of a string in place (string obfuscation) and returns it. |
| 2 | `text_font_height` | func | m3f960 | Height of the font's glyph sprites (the sprite set's w member). |
| 2 | `pf_key_restore_last` | func | m40700 | Makes the last held cursor key the current key again and clears the Space flag. |
| 2 | `pf_audio_play_voc_file` | asm | a45680 | Digital-sound driver function 0x7b with (driver, buffer, size, -1): hands the prepared sample buffer to the driver before playback is started. |
| 2 | `pf_audio_format_voc_file` | asm | a45680 | Digital-sound driver function 0x85 with (driver, voc data, -1): prepares a VOC sound (block -1 = from the first block) for playback. |
| 2 | `res_load_sound_block` | func | m474e0 | Resource loader of type 5: copies the 0x1c-byte header the resource points to into a new block of 0x1b + size bytes and reads the data after it from the file. |
| 2 | `res_free_sound_block` | func | m474e0 | Frees a type 5 resource block. |
| 2 | `g_automap_pad_0d` | data | m106c0 | One byte (0x0d) between the tile table and the print table; no code names it. |
| 2 | `g_automap_pad_4e` | data | m106c0 | Two alignment bytes before the saved-notes record. |
| 2 | `g_pad_0005613c` | data | m13a78 | Three zero bytes before the intelligence table; no code names them. |
| 2 | `g_spell_slots_tail` | data | m13a78 | Elements 3..7 of g_spell_slots. |
| 2 | `g_pad_00056dad` | data | m1eee0 | One filler byte (0x2c) before DAT_00056dae, alignment of the original. |
| 2 | `g_sprite_colour_a` | data | m1eee0 | Palette index (default 0xb1) the sprite drawer substitutes in automap tiles; set per wall type then restored. |
| 2 | `g_sprite_colour_gap` | data | m1eee0 | 3 bytes between the two sprite colour slots (no name in the sources). |
| 2 | `g_sprite_colour_b` | data | m1eee0 | Second palette index (default 0xb5) substituted in automap tiles. |
| 2 | `g_sprite_colour_tail` | data | m1eee0 | 74 zero bytes after the colour slots (no name in the sources). |
| 2 | `g_automap_text_buf` | data | m1eee0 | 1790-byte text buffer used for automap legend labels read from the string file. |
| 2 | `g_xp_table_head` | data | m1eee0 | Two bytes before the XP table, read as the element before entry 0 (levels are 1-based). |
| 2 | `g_pad_00057f81` | data | m231dc | Three filler bytes ("ype") before DAT_00057f84, original alignment. |
| 2 | `g_pad_00057f8d` | data | m231dc | Three filler bytes before DAT_00057f90. |
| 2 | `g_cine_flag_f94` | data | m231dc | Flag written 1 per frame and 0 when a sequence ends; never read in the program sources. |
| 2 | `g_pad_00057fb9` | data | m23f70 | Three filler bytes before DAT_00057fbc. |
| 2 | `g_dialogue_script_base` | data | m23f70 | Offset added to the encounter id to find its script record in the resource file; set at start-up from INIT. |
| 2 | `g_pad_00058103` | data | m23f70 | One filler byte before the NPC table. |
| 2 | `g_newparty_mage_clear_spells` | data | m26810 | 5x4 table of spell slot indexes per spell level (-1 = none) that party_clear_start_spells clears for a new mage. |
| 2 | `g_level_env_light` | data | m270ac | Second byte of the first environment record (ambient shade level 0..10); indexed lvl*3. |
| 2 | `g_level_env_param3` | data | m270ac | Third byte of the first record (shade boost 0..8) and the rest of the 3-byte-per-level table; indexed lvl*3. |
| 2 | `g_cursor_save_rects` | data | m29c80 | Eight shorts (two sets of four) initialised to -1 by mouse_init_cursor: saved cursor rectangles per page. |
| 2 | `g_cursor_save_rects_1` | data | m29c80 | Second short of g_cursor_save_rects. |
| 2 | `g_cursor_save_rects_2` | data | m29c80 | Third short of g_cursor_save_rects. |
| 2 | `g_cursor_save_rects_3` | data | m29c80 | Fourth short of g_cursor_save_rects. |
| 2 | `g_cursor_save_rects_4` | data | m29c80 | Last eight bytes of the g_cursor_save_rects block. |
| 2 | `g_pad_0005a7aa` | data | m29c80 | Two bytes of compiler alignment/literal content before g_dos_regs_in. |
| 2 | `g_pad_0005a7ed` | data | m29c80 | Three alignment bytes after g_clock_state_depth. |
| 2 | `g_view_overlay_mode` | data | m2c0c0 | 0 normal; 1 a close-up picture overlay (UI+0x7b) over the view; 2 the closing flight film (B000758ec_bl+0x14). |
| 2 | `g_pad_0005bf34` | data | m2c0c0 | Four unreferenced bytes. |
| 2 | `g_pad_0005bf39` | data | m2c0c0 | Eleven unreferenced bytes (3b 0d 0a 00 ...). |
| 2 | `g_sky_fill_by_light` | data | m2c0c0 | Eleven fill colours (0x2b down to 0x24) for the view background indexed by the level light value 0..10. |
| 2 | `g_opt_tail` | data | m2c0c0 | Three bytes closing the 14-byte options block plus one byte (0x6e) of a following string. |
| 2 | `g_pad_0005c03c` | data | m2c0c0 | Four unreferenced bytes (1, 0x74, 0x20, 0x70). |
| 2 | `g_sintab_block_a` | data | m2c0c0 | Pointer to the first 0x708 bytes of SINTAB (trigonometric tables). |
| 2 | `g_sintab_block_b` | data | m2c0c0 | Pointer to the next 0xe10 bytes of SINTAB. |
| 2 | `g_sintab_block_a_part` | data | m2c0c0 | Interior pointer to g_sintab_block_a + 0x168 (the object here holds 100 bytes of initial data that the load overwrites). |
| 2 | `g_sintab_param7` | data | m2c0c0 | Seventh scalar read from SINTAB (renderer metric). |
| 2 | `g_sintab_param3` | data | m2c0c0 | Third scalar read from SINTAB. |
| 2 | `g_sintab_param2` | data | m2c0c0 | Second scalar read from SINTAB. |
| 2 | `g_sintab_param1` | data | m2c0c0 | First scalar read from SINTAB. |
| 2 | `g_sintab_param4` | data | m2c0c0 | Fourth scalar read from SINTAB. |
| 2 | `g_sintab_param5` | data | m2c0c0 | Fifth scalar read from SINTAB. |
| 2 | `g_view_scratch_c6f4` | data | m2c0c0 | 60 bytes used by the renderer assembler. |
| 2 | `g_sintab_shade_max` | data | m2c0c0 | Scalar read from SINTAB giving the length of the shade table minus one. |
| 2 | `g_sintab_param12` | data | m2c0c0 | Scalar read from SINTAB after the tile count. |
| 2 | `g_sintab_tile_count` | data | m2c0c0 | Number of wall texture tiles read from SINTAB; texture ids at or above it are sprites. |
| 2 | `g_sintab_table_400` | data | m2c0c0 | 0x400-byte table read from SINTAB. |
| 2 | `g_pad_0005cf4b` | data | m2c0c0 | One alignment byte. |
| 2 | `g_pad_0005cf51` | data | m2c0c0 | Three alignment bytes. |
| 2 | `g_pad_0005cf5e` | data | m2c0c0 | Two alignment bytes. |
| 2 | `g_pad_0005cf69` | data | m2c0c0 | Three alignment bytes. |
| 2 | `g_status_tint_4` | data | m2c0c0 | Colour remap table for status 4 (grey ramp), also used by the automap. |
| 2 | `g_status_tint_5` | data | m2c0c0 | Colour remap tables for status 5 (diseased) and one more. |
| 2 | `g_pad_5d683` | data | m307e8 | One alignment byte (0x6e) between the panel flags and the click-box table. |
| 2 | `g_pad_5d8dc` | data | m33df0 | Four zero bytes after the last string pointer (no name in the sources). |
| 2 | `g_pad_5ee6a` | data | m37d20 | Two alignment bytes after the selector. |
| 2 | `g_pad_5ee89` | data | m38210 | Three alignment bytes after the timbre-loaded flag. |
| 2 | `g_pad_5ee9a` | data | m38210 | Two alignment bytes. |
| 2 | `g_pad_5eef6` | data | m38210 | Two alignment bytes. |
| 2 | `g_gfx_page_count` | data | m390d0 | Page count byte returned by the mode-set routine (2). |
| 2 | `g_gfx_colours` | data | m390d0 | Number of colours (0x100) stored by gfx_set_mode. |
| 2 | `g_gfx_planar` | data | m390d0 | Flag (r&4) set by gfx_set_mode: the mode is planar/unchained. |
| 2 | `g_pad_5ef49` | data | m390d0 | Four zero bytes, no name in the sources. |
| 2 | `g_pad_5ef4f` | data | m390d0 | Four zero bytes, no name in the sources. |
| 2 | `g_gfx_unknown_182` | data | m390d0 | Short set to 0x182 at start-up and not used elsewhere (a width or limit of the message-box/text code). |
| 2 | `g_pad_5ef65` | data | m390d0 | Three alignment bytes, no name in the sources. |
| 2 | `g_gfx_flag68` | data | m390d0 | Byte set to 1 at start-up; not read in the sources. |
| 2 | `g_pad_5ef71` | data | m390d0 | Three bytes (0x45,0x20,0x20) of compiler buffer contents before the clip-record stack. |
| 2 | `g_pad_5efd8` | data | m390d0 | Eight zero bytes at the end of the module data, no name in the sources. |
| 2 | `g_sys_pad_f0b3` | data | m3e340 | One padding byte before the next object. |
| 2 | `g_sys_pad_f0c5` | data | m3e340 | Three padding bytes before the idle hook pointer. |
| 2 | `g_rle_pad` | data | m3f960 | Three padding bytes before the RLE cursor. |
| 2 | `g_kbd_pad` | data | m40700 | Three padding bytes after the held count. |
| 2 | `g_shade_pad` | data | m414b0 | Three padding bytes. |
| 2 | `g_see_illusions_count` | data | a42620 | Counter of party members that currently see through illusions (set by the effect with id 0x36, decremented at expiry, saved in the save file): while it is non-zero the ray caster treats cells with map |
| 2 | `g_mouse_pad_fd1a` | data | m43aa0 | Six zero bytes with no name in the sources after the mouse buffer objects. |
| 2 | `g_view_row_shade_rev_mid` | data | a43de0 | Public alias into the middle of the row shade table (58 bytes after DAT_0005fe14, 0x46 bytes before DAT_0005fe94): the light-level builder indexes it with i in 0x46..0xc5 to fill DAT_0005fe94. |
| 2 | `g_view_scale_table` | bss | m2c0c0 | 256 ints filled by the SINTAB loader (identity offsets); indexed by an angle/8 to scale view lighting. |
| 2 | `g_tile_data_ptr` | bss | m2c0c0 | 256 pointers to the wall tile bitmaps loaded from SINTAB. |
| 2 | `g_sintab_table_hm` | bss | m2c0c0 | 640-byte table of which 256 bytes are read from SINTAB. |
| 2 | `g_sintab_table_dl` | bss | m2c0c0 | Second 640-byte SINTAB table (256 bytes read). |
| 2 | `g_ray_max_depth` | bss | m307e8 | Largest wall depth found by the ray caster in the last frame; the sky/floor horizon is derived from it. |
| 2 | `g_unused_72228` | bss | m307e8 | Unreferenced int between the string-file handle and the monster-type table. |
| 2 | `g_ray_aux_x` | bss | m307e8 | Ray caster scratch value (16.16): table value plus B00075610, zeroed at start. |
| 2 | `g_ray_aux_y` | bss | m307e8 | Ray caster scratch value next to g_ray_aux_x, zeroed at start. |
| 2 | `g_view_param_a` | bss | m307e8 | View parameter read from SINTAB (map metric), zeroed at start; read by the renderer assembler. |
| 2 | `g_ray_column_base` | bss | m307e8 | Ray caster per-frame value kept in esi for the column loop (screen column base). |
| 2 | `g_ray_x` | bss | m307e8 | Current ray sample position x (16.16) while the caster walks one column. |
| 2 | `g_ray_origin_y` | bss | m307e8 | Ray origin offset added to the y product of the ray (16.16). |
| 2 | `g_ray_y` | bss | m307e8 | Current ray sample position y (16.16) while the caster walks one column. |
| 2 | `g_ray_origin_x` | bss | m307e8 | Ray origin offset added to the x product of the ray (16.16). |
| 2 | `g_view_cos` | bss | m307e8 | Cosine of the party facing, 16.16 (sine table entry at angle+90). |
| 2 | `g_view_sin` | bss | m307e8 | Sine of the party facing, 16.16. |
| 2 | `g_ray_step_a` | bss | m307e8 | Per-column ray direction component taken from the sine table. |
| 2 | `g_ray_step_b` | bss | m307e8 | Ray caster value, zeroed at start, no C user. |
| 2 | `g_ray_step_c` | bss | m307e8 | Per-column ray direction component multiplied with B0007560c in the caster. |
| 2 | `g_view_scale` | bss | m307e8 | Scalar read from SINTAB that scales the ray/view direction (projection factor). |
| 2 | `g_ray_aux_offset` | bss | m307e8 | Ray caster offset added to the scaled coordinate, zeroed at start. |
| 2 | `g_res_base_view_pics` | bss | m307e8 | INIT value 14: first resource id of full-view pictures drawn over the 3D window (row 4, col 0x20). |
| 2 | `g_view_group_dir` | bss | m3ac80 | Per scenery group of three fixture types (index (t-2)/3), the viewing angle remembered from its first piece so the other pieces use the same direction. |
| 2 | `g_view_group_fixture` | bss | m3ac80 | Per scenery group, index of the fixture whose facing the other pieces of the group copy (never written in this module). |
| 2 | `g_party_prev_row` | bss | m3c800 | Party row coordinate (16.16) before the last move; used to restore the view in the mirror sequence. |
| 2 | `g_party_prev_col` | bss | m3c800 | Party column coordinate (16.16) before the last move. |
| 2 | `g_party_cell_saved` | bss | m3c800 | Value of the marked cell word the party is standing on, saved when entering a marked cell and written back when leaving it. |
| 2 | `g_unused_b690` | bss | m3f960 | Unreferenced 4-byte object. |
| 2 | `g_unused_b69c` | bss | m3f960 | Unreferenced 4-byte object. |
| 2 | `g_unused_b6a0` | bss | m3f960 | Unreferenced 4-byte object. |
| 2 | `g_unused_b6a8` | bss | m3f960 | Unreferenced 12-byte object. |
| 2 | `g_unused_b6b8` | bss | m3f960 | Unreferenced 4-byte object. |
| 2 | `g_unused_b6c0` | bss | m3f960 | Unreferenced 2-byte object. |
| 2 | `g_mouse_unused` | bss | m43aa0 | Unreferenced short between the mouse status fields. |
| 2 | `g_dialogue_script_word_m1` | view | m23f70 | View of the script word array one element before the start (the code indexes from 1). |
| 2 | `g_dialogue_timer_m1` | view | m23f70 | View of the timer array one element before the start. |
| 2 | `g_floor_item0_col_frac` | view | m106c0 | View of floor item record 0 at +4 (byte array view whose +2 is the column). |
| 2 | `g_floor_item0_cell` | view | m1c704 | View of floor item record 0, cell word at +0xc (STANDIN alias). |
| 2 | `g_floor_item0_type` | view | m1c704 | View of floor item record 0, item type word at +0xe. |
| 2 | `g_floor_item0_state` | view | m1c704 | View of floor item record 0, bit-field state word at +0x14. |
| 2 | `g_floor_item1` | view | m1c704 | View of floor item record 1 (+0x16), the memmove destination when inserting at the front. |
| 2 | `g_map_cell_54` | view | m10010 | View of the map word at index 54 (+0x6c); used as the base of a row/column index to clear the wall bits of one cell. |
| 2 | `g_member0_priest_slot` | view | m2c0c0 | View of byte +0xc1 of member 0: priest spell table level 1, slot 7, set to 0x11 each midnight for class 1. |
| 2 | `g_member0_temp_hp` | view | m1c704 | View of member 0 absorbing hit point pool (+0x113, struct PC.r10b[2]). |
| 2 | `g_draw_list0_kind` | view | m186c4 | View of draw list entry 0 at +8 (a flag that is 0 for monster buttons). |
| 2 | `g_open_container0_st_signed` | view | m1eee0 | Signed-char view of g_open_container[0].st. |
| 2 | `g_container_type0_slots_v` | view | m1eee0 | Alias of the container slots pointer view. |
| 2 | `s_vga_scratch` | local | a39922 | Dword scratch: rotating plane mask in the line stepper, saved row counter in the sprite blits. |
| 2 | `s_clip_skip_head` | local | a39922 | Dword of the clip record copy: data bytes to skip per plane at the start of the sprite (first clip int divided by 4). |
| 2 | `s_clip_skip_tail` | local | a39922 | Dword of the clip record copy: data bytes to skip per plane at the end of the sprite (clip int 1 / 4). |
| 2 | `s_clip_rows` | local | a39922 | Dword of the clip record copy: number of visible rows of the sprite (clip int 2). |
| 2 | `s_clip_left_bytes` | local | a39922 | Dword of the clip record copy: bytes to skip at the left of each row ((clip int 3 + 3) / 4); decremented while the plane phase wraps. |
| 2 | `s_clip_right_bytes` | local | a39922 | Dword of the clip record copy: bytes to skip at the right of each row (clip int 4 / 4), adjusted per plane. |
| 2 | `s_clip_cols` | local | a39922 | Dword of the clip record copy: number of visible byte columns per plane row. |
| 2 | `s_clip_phase` | local | a39922 | Dword: low two bits of the clip offsets (starting plane phase of the clipped sprite). |
| 2 | `s_clip_partial_flag` | local | a39922 | Dword flag: 1 when the right clip skip is not a multiple of four pixels (partial byte column). |
| 2 | `s_clip_planes_skipped` | local | a39922 | Dword: number of leading planes that fall outside the visible columns. |
| 2 | `s_clip_plane_count` | local | a39922 | Dword: planes still to draw in the clipped blit (starts at 4, reduced by the skipped planes). |
| 2 | `s_cast_unused_a` | local | a42620 | Dword cleared at the start of every ray and never read. |
| 2 | `s_door_edge_lo` | local | a42620 | Dword: lower edge (signed word from the door query FUN_0002e930) of the part of a door cell that is solid; the ray passes where its offset lies inside (lo, hi). |
| 2 | `s_door_edge_hi` | local | a42620 | Dword: upper edge of the solid part of a door cell (the negated lower edge for one orientation, 0xffffffff - lo + 1). |
| 2 | `s_door_cache_cell` | local | a42620 | Dword: cell index for which DAT_0005fce0 / fce4 are valid (-1 = none); reset at the start of each cast. |
| 2 | `s_cast_unused_b` | local | a42620 | Dword set to -1 at the start of the cast and never read. |
| 2 | `s_run_shade_val` | local | a42620 | Dword holding the shade class (column record member +0x18, cell bits 14-15) of the first column of the run being drawn. |
| 2 | `s_cast_last_x` | local | a42620 | Dword compared with the party x position B000755d0_ao to skip a cast when nothing moved - but nothing ever stores it, so the shortcut cannot trigger. |
| 2 | `s_cast_last_y` | local | a42620 | Dword compared with the party y position B000755d4_ak (same dead cache check as the x value). |
| 2 | `s_cast_last_facing` | local | a42620 | Dword compared with the facing DAT_0005c658 in the dead cache check; initialised to -1 so the check always fails and every frame is cast. |
| 2 | `s_ail_driver_limit` | local | a45680 | Dword 0xd7 (215): upper limit that the first dword of a driver image must not exceed when it is registered. |
| 2 | `s_lzss_pad` | local | a476f0 | Twelve zero bytes in front of the LZSS ring buffer that nothing refers to. |
| 2 | `g_snd_sfx_buf_size_decl` | decl | m37d20 | Stray declaration: the number 0x61e68 (about 401000) is the size requested for the sample DOS buffer in snd_sfx_init; the symbol carries no data. |
| 2 | `g_party0_state_hi` | decl | m1c704 | Byte view of the high half of member 0 flag word (+0x11) as a bit-field struct ST. |
| 2 | `g_member0_timer_1ee` | decl | m186c4 | Declaration of member 0 field +0x1ee: a timer checked in expire_timed_effects (re-armed with a random 2d4 x 10 hours). |
| 2 | `pf_audio_state_table_size` | decl | m38210 | Declaration only (AIL call returning the size of one sequence state table); defined in the AIL assembler. |
| 2 | `pf_audio_timbre_cache_size` | decl | m38210 | Declaration only (AIL call returning the timbre cache size). |
| 2 | `pf_audio_define_timbre_cache` | decl | m38210 | Declaration only (AIL call giving the driver its timbre cache buffer). |

Counts: section 1 35 notes; section 4 306 guess rows (CODE.1 78, CODE.2 228).

## 5. Corrections found by tests

`docs/refactor/twins.csv` is generated by a tool and is not edited by hand. The test drivers of the phase 3 round report these pairs as wrong or missing; the generator (or the next regeneration) has to take them into account. "Test" is the driver whose header states it.

Wrong pairs:

| twins.csv row | what the test found | test |
|---|---|---|
| `func,a19ca0,FUN_0001ae0c,156,a39922,FUN_00039aa4,156,moved` | CODE.1 `pf_video_sprite_remap` (FUN_0001ae0c) is paired with CODE.2 `pf_video_put_pixel` (FUN_00039aa4); both are 156 bytes by accident. The code bytes of the two modules are identical, but the public symbols are cut differently: CODE.2 `pf_video_sprite_remap` (FUN_0003aa9c, 460 bytes, +0x116c) covers the remap routine and the module's helpers; CODE.1 `pf_video_set_text_mode` (FUN_00019df4, 188 bytes) holds the text mode switch AND the pixel put of CODE.2 behind it, and CODE.1 `pf_video_pixel_address` (FUN_0001aea8, 326 bytes) holds the helpers. The rows `a19ca0 FUN_00019df4 only1`, `FUN_0001aea8 only1` and `a39922 FUN_00039a84 only2` belong to this cut. | `platform/dos/t_vgapx.c` (manifest vgapx1 / vgapx2) |
| `func,m1be70,,,m42150,FUN_000425b0,3860,only2` and `func,m1be70,FUN_0001c254,124,m42150,,,only1` | CODE.2 `pal_load` (FUN_000425b0) and CODE.1 `pal_load_colours` (FUN_0001c254) are twins (same file steps, same brightness call; CODE.1 takes the name as `char *`). The 3860-byte size of the CODE.2 row is a misreading of the extent. They should be one pair. | `engine/gfx/t_pal2.c` |
| `data,m164b0,...,m390d0,...` (the video state block, rows from `DAT_000323d0` / `VID_000323d4` to `DAT_0003246c` against `DAT_0005ef3c` .. `DAT_0005efd4`) | the data of the block are paired wrongly: the packed record `g_vmode` of CODE.1 (VID_000323d4) and the scattered objects of CODE.2 have the same layout (mode +0, msgbox rows +2, rows +3, cols +5, colours +7, planar +9, split row +0x0b, draw page +0x11, show page +0x12, clip window +0x19..+0x25, last clipped rectangle +0x2d..+0x33), so the block is a single pair by base address and offsets. The clip record stack (CODE.1 `DAT_0003240c`, 96 bytes) is paired with nothing, and the CODE.2 rows marked `only2` in the range `DAT_0005ef43`..`DAT_0005efd4` are the other members of the same block. | `engine/gfx/t_gfx.c` (also `engine/audio/t_mlib1.c`, older, same remark) |
| `data,m1c2d0,...,m37d20,...` (digital effects state, `DAT_00032f48` .. `DAT_00032f79` against `DAT_0005ee40` .. `DAT_0005ee68`) | the layouts differ: CODE.1 has one 12-byte queue array (`DAT_00032f50`) where CODE.2 has six objects in front of the rest, so the pairing by position is shifted and five data objects of the effects (`DAT_00032f68`, `DAT_00032f6c`, `DAT_00032f70`, `DAT_00032f74`, `DAT_00032f78`) are not paired with their CODE.2 objects; the driver names them by address. | `engine/audio/t_snd.c` |

Missing pairs (listed as unpaired):

| twins.csv row | what the test found | test |
|---|---|---|
| `res_sprite_merge_strips`: CODE.2 FUN_00047810 (`only2`, a476f0) and CODE.1 FUN_0001dc90 (`only1`, a1db80) | the same routine instruction for instruction; the database sizes differ (336 / 328 bytes) only through the padding after the routine. They are twins. | `res/x86/t_strips.c` (manifest strips / strips1) |
| `pal_load` / `pal_load_colours` | see above (listed unpaired) | `engine/gfx/t_pal2.c` |
| the five effect data objects above, the clip record stack `DAT_0003240c` | listed without a pair | `engine/audio/t_snd.c`, `engine/gfx/t_gfx.c` |

Older drivers (not changed in this round) already record related gaps and are consistent with the above: `engine/gfx/t_mdraw.c` (CODE.1 `pf_video_sprite_remap` FUN_0001ae0c has no pair for CODE.2 FUN_0003aa9c), `engine/core/t_mres.c` / `engine/core/t_sys2.c` (DOS error word `DAT_000323d0`, `sys_request_quit` FUN_00019bc4, `app_exit_hook` FUN_0001ede0, `pf_audio_shutdown` FUN_0001e6ea have no pair), `engine/audio/t_mlib1.c` (handle and colour of the text state paired wrongly; the find record has no pair), `res/t_res2.c` (the type 7 blob copies are `only1`).

Verified as correct by the tests: the 29 pairs of m164b0 / m390d0 functions (`t_gfx.c`), the 22 pairs of m161c0 / m411e0 (`t_pfile.c`), and the code of a19ca0 / a39922 other than the one above (`t_vga1.c` .. `t_vga5.c`).
