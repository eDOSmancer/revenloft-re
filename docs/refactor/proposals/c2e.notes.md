# Names proposed for CODE2 modules m3ac80 .. m47590 (lane c2e)

319 rows in `c2e.csv` (123 certain, 158 likely, 38 guess). Convention used: area prefixes of 4.2 (`pf_`, `res_`, `gfx_`,
`view_`, `text_`, `pagestack_`, `sys_`, `ui_`, `mon_`, `party_`, `move_`, `story_`, `mouse_`, `kbd_`, `irq_`, `pal_`,
`decal_`, `shade_`, `stream_`, `lzss_`); data `g_<area>_<name>` when more than one module touches it or when it is game
state, `s_<name>` for the four decal buffers that only one file uses. Existing proposals were kept in meaning; the
unprefixed names of B.2 got the prefix of 4.2/4.3: `ticks` -> `pf_ticks`, `bios_ticks` -> `pf_boot_ticks`, `key_get` /
`key_peek` -> `pf_key_get` / `pf_key_peek`, `file_open_read|read|write|seek` -> `pf_file_...`, `fatal` -> `sys_fatal`,
`frame_mark` / `wait_ticks` -> `sys_frame_mark` / `sys_wait_ticks`, `sprite_load` -> `res_sprite_load`, `draw_string` ->
`text_draw_string`, `can_stand_at` -> `move_can_stand_at`, `draw_sky` -> `view_draw_sky`, `draw_view_sprites` ->
`view_draw_sprites`. `mem_alloc`, `mem_free`, `res_load`, `res_get`, `res_evict_lru`, `sys_init`, `party_move`,
`party_motion_update` are unchanged; `res_load` is upgraded from guess to certain (strings "Attempt to load
out-of-range", "Unknown resource type").

## Modules

**m3ac80 (engine/view + monster predicates).** The sprite pass of the 3D view. Entry point `view_draw_sprites`
(`FUN_0003c294`, called from render_frame): clears the draw list of the current page, collects creatures
(`view_collect_monsters`), fixtures, floor items and missiles into it (kind 0..3), draws the walls, then draws the
entries farthest first. `view_pick_sprite_frame` chooses the frame from the viewing angle. Four predicates on type
numbers (`mon_type_is_hostile`, `mon_type_is_talk_target`, `mon_type_is_bystander`, `fixture_type_is_clickable`) are
used by the interaction code, the automap and the cursor (`view_target_at_cursor`). `view_add_light_source` adds a
point light to the per-column shade values. The module also owns the two "detect" counters.

**m3c800 (party movement).** `party_move` (slide along walls, then marker handling) and `party_motion_update` (per
frame turn / walk) sit on `move_can_stand_at`, which scans the squares under the mover's box and then asks
`move_hits_monster`, `move_fixture_blocks`, `move_point_near_party`. `party_teleport` implements teleporter markers
(marker kind 8) and the two companion walk-offs (`story_vladislav_leaves` on leaving level 5, `story_irmgarde_leaves` on
entering level 0xb). `story_mirror_touch` / `story_mirror_flight` handle the mirror markers (0x242..0x247) and the closing
sequence; `story_finale_enter` is the finale reached through fixture type 0x7a. Two elf/dwarf perception helpers.

**m3e340 (resources, system, message box).** The resource manager of the RESn files: `res_open_files` (reads INFO.DAT
for the install path), `res_load` / `res_get` (9-byte entries, 7 loader types), `res_release`, `res_evict_lru`,
`res_lock`. `sys_init` / `sys_shutdown_devices` / `sys_fatal` / `sys_poll_quit` are the process-level services,
`ui_msgbox` the boxed message, `pagestack_push/pop` the page stack. The first three functions are mouse-record
accessors (not a font record as the source comment says), and the picture helpers (`gfx_draw_picture*`) draw sprite sets
stacked vertically. Three functions are about the quit key bit in `g_sys_flags`.

**m3f960 (stream, sprite, text).** Buffered 1 KB byte reader (`stream_*`), RLE reader, LZSS callback, sprite-set
loader `res_sprite_load` (type 1), font loader `res_font_load` (type 2), screen grab `gfx_grab_sprite`, and the text
drawing set around the text cursor (`g_text_row` / `g_text_col`): `text_draw_string`, `text_draw_at`,
`text_draw_centred`, `text_width`.

**m40700 (timer, keyboard, divide interrupt).** Handlers `irq_timer_handler`, `irq_keyboard_handler`,
`irq_divide_handler`, installed by `irq_install`; key getters `pf_key_get` / `pf_key_peek` / `pf_key_pending` /
`pf_key_is_down`, ticks `pf_ticks`. The keyboard handler also writes game globals (movement intent, quit flag, pause flag).

**m40d80 (memory).** DPMI wrappers (mostly unused), the checked allocator `mem_alloc` / `mem_free` (header with magic
words, three-step recovery that evicts resources, fatal `mem_fatal_error`), plus the two data objects of the directory
wrappers that happen to live in this file's BSS (`g_dos_find_buf`, `g_cwd_saved`).

**m411e0 (files).** `pf_file_*`, drive and directory wrappers; argument order of read / write / seek is (buf, len, fd) and
(off, whence, fd), i.e. swapped relative to the C library. Nine of the 22 functions have no caller in CODE.2.

**m414b0 (sky, shading, light).** `view_draw_sky`, the shade table builders (`shade_build_table` is the live one; the
indoor and fog variants are dead), the two light setters and the hourly sky update.

**m42150 (palette).** Fades (`pal_fade_out` / `pal_fade_in` via `pal_blend_toward`), brightness (`pal_apply_brightness`
from the config byte), `pal_load` from COLORS.

**m43aa0 (mouse).** int 33h wrappers, the SWIFT device query through DPMI 0300h, `mouse_reset` (also called at shutdown).

**m44bb0 (decals), m474e0, m47590 (resource loaders of types 5, 6, 7).**

## Record members and constants that should get names later

- Config block `*g_cfg` (0x100 bytes, `sound.cfg` fills 0x3b): +0..6 music driver words (io, irq, dma ...), +8 music device
  code (0x71 = none, 0x79 = a serial-port type that gets the outp setup), +0xa..0x10 sound-effect device words, +0x14
  sound effects enabled, +0x16 music driver file name, +0x24 sound-effect driver file name, +0x64 / +0x66 "loaded" markers,
  +0x6c brightness (written from the options screen, m13a78.c:1091).
- Resource group record (16 bytes): `fh`, `nloaded`, `count`, `tab`; entry (9 bytes, packed): bits 0..3 type, bit 4 lock,
  byte +2 loaded state (1 resident), short +3 last-use stamp (ticks >> 5), pointer +5 data. Resource header: magic
  0x4845 ("EH"), type byte, 16-bit length, aux data. Types: 1 sprite set, 2 font, 3 music (XMIDI), 4 sound effect, 5 sound
  block, 6 and 7 packed blob.
- Draw entry (`struct DE`, 0x16 bytes, 400 per page, page stride 0x2260): +0 screen column, +2 distance (biased by 0x7d00
  once drawn), +4 sprite id, +6 index in its table, +8 kind (0 monster, 1 fixture, 2 floor item, 3 missile), +0xa draw
  order, +0xc vertical offset, +0xe..+0x14 click box (col0, col1, row0, row1). Constants: `VIEW_KIND_*`, `DIST_DRAWN_BIAS`
  0x7d00, `DRAW_LIST_MAX` 400, `DRAW_LIST_STRIDE` 0x2260.
- Monster type (`MTYPE`, 0x45): +0x14 sprite base, +0x16 radius, +0x18 direction frames, +0x19 attack frames, +0x1a, +0x1b
  light strength, +0x1c, +0x27 vertical offset, +0x28 animation table (0x1c), +0x31 bit 0 "no name label", +0x39 bit 6 can
  open doors, bit 7 ghost (passes fixtures), +0x3a flags (0x20 = undead). Fixture and missile type tables (7 bytes): +0
  sprite base, +2 radius (> 1 = solid), +4 direction frames, +6 light. Item type: +0x28 sprite base, +0x2a frames, +0x2b light.
- Map cell word: bits 0..5 marker or wall value, 6 seen, 7 door, 10 / 11 flags used for secret-door spotting, mark bit
  (marker present) and pass bit; marker record (`struct MK`): kind (3 script, 6 spinner, 8 teleporter), `on`, `lock`,
  script ids a2/a3, teleporter target a7 (row) a8 (col) a9 (turns) a6 (level).
- Angles: `DEG_FULL` 0x168, 45 = 0x2d, 90 = 0x5a, 180 = 0xb4. Movement kinds in B000758fc: 0 backward, 1 turn, 2 strafe, 3
  forward (set by `kbd_held_add`; 4 and 5 are set by the main loop for combined keys). Mover ids of `move_can_stand_at`: -1
  party, -2 probe, 0..0x18f creature, 0x190 missile.
- Scancode / hot keys: Alt+Q quit (0x10), P pause (0x19), F9 (0x43) swallowed, Space (0x39) acts as click; shift bits 1, 2, 4, 8.
- Mouse virtual range 0..0x27e by 0..0xc7 (x is halved for the column). Memory block header 10 bytes with magic
  0x12345678 (allocated) / 0xabcdef98 (freed).
- Quest flags used here: 0x35, 0x36, 0x48 (statues), 0x3e (mirror), 0x47, 0xc, 0x17, 8, 0x13, 9, 0x14, 0x11 (companions);
  story events 0x11, 0x12, 0x2e, 0x49 (`DAT_0005bf44`); message ids 0x2cc / 0x2cd (spot / vision).
- Level numbers special-cased by the movement code: 5 (Vladislav leaves), 0xb (Irmgarde leaves), 0xa and 0x17 (portal pair), 0x10 /
  0x11 (crypt mirror), 8, 0x12, 0x17..0x1a, 0x1f (castle levels where the mirror ends the game), 0x18 (finale gate).
- Coordinate names: `B000755d0_ao` is the column (west-east) 16.16 coordinate and `B000755d4_ak` the row (north-south) one: the
  parameters called `x` of `FUN_0003d5d0` / `FUN_0003dbac` are rows and `y` columns (cell = w * row + col).

## Suspected original bugs and oddities

- `res_unlock_all_but_font` compares the entry index with the UI font index in every group, not only group 0; entries with the
  same number in other groups stay locked.
- `sys_shutdown_devices` calls `mouse_reset`, which allocates a new 0x40-byte DOS block each time (leak at exit, harmless).
- `view_draw_sprites` clears 0x1130 bytes (200 entries) of a 400-entry list (0x2260); harmless because the count gates reads.
- `view_label_row` computes `0x84 - d/4 + d/16 + d/4`, i.e. `0x84 + d/16` (redundant terms from an inlined helper).
- `kbd_held_*` reads the last held key as `B0007b6c3_dR[count]`, an alias of `held_keys[count - 1]` through the neighbouring
  object of m3f960; the names of the BSS objects at 0x7b6c3 / 0x7b6c4 are artifacts of the fitted layout.
- Resource files `RES9` / `RES10` (and 11, 12 flags) are expected on the install path from INFO.DAT (flags 1 for entries 9..12);
  `sys_init` is called with 11 files, so the game cannot start from the GAME directory alone; not a bug, but undocumented.
- The quit prompt accepts S as yes (message box mode 1), probably for the Spanish "Si" of another release.

## Contradictions with docs/REFACTOR.md and with source comments

- The source comments of `FUN_0003e340/e34c/e360` ("font record"), `FUN_0003ea28`, `FUN_0003f184`, `FUN_0003f1e4`,
  `FUN_0003f468` ("menu entries", "glyph highlight") describe the wrong thing: these are the mouse record accessors and the
  resource-entry lock/stamp operations of the resource manager (the 9-byte entries are resource entries, not menu items).
- `FUN_00041edc` / `FUN_00041f38` are labelled "music / sound volume setters"; they set the ambient light level (0..10) and the
  light boost (0..8) and rebuild the shade table; both values are saved in SAVE.DAT.
- `FUN_00044bb0` comment says "wall decoration polygon"; it draws floor and ceiling decals (module_notes agrees).
- B.2 lists `FUN_000195bc / FUN_0003f2ec` sys_init and `FUN_0003e608/e614` frame_mark / wait_ticks: confirmed. B.3 lists
  `DAT_0005f58c` raw ticks and `DAT_0005f570..f590` key state: confirmed; `DAT_0005f038` / `B00077148_eJ` view state: confirmed.
- `module_notes.csv` for m3c800 says "story walk-offs"; it also holds the mirror ending and finale code, and m3ac80's
  "monster type predicates" also contains a fixture predicate.

## Least certain areas

1. m3c800 story functions (`story_finale_enter`, `story_mirror_touch`, `story_mirror_flight`): what the markers 0x242..0x247 and
   fixture types 0x54 / 0x7a / 0xad mean in the game is inferred from the control flow only.
2. Fixture type predicates (`fixture_type_is_clickable`, `fixture_type_is_two_layer`) and the sprite-frame function: the meaning of
   types 0x52, 0x71, 0x6e, 0x91, 0x3c..0x43 is not tied to a named object.
3. `res_load_sound_block` (type 5) and the LZSS state objects of m3f960: purpose of the 0x1c-byte header and of the unreferenced
   neighbours.
4. Picture flip helpers (`gfx_mirror_picture`, `gfx_flip_picture`): direction of the flip read from assembler only.
5. Sky and shading data tables (`g_hour_sun_row`, `g_light_level_scale`, `g_sky_sun_picture`): units inferred from use.
