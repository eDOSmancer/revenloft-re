# Naming proposal c2c: CODE.2 modules m26810, m270ac, m28d90, m29c80, m2af90, m2c0c0

314 rows in `c2c.csv` (15 / 16 / 17 / 74 / 21 / 171 per module in the order above). Every function and
data object that `names/CODE2.csv` lists for these modules has a row; there are no assembler routines in them.
Coordinates: all draw and mouse primitives take (row, column) with row 0..399 and column 0..319, although the
sources call the first one `x` (the mouse record's `x` is the row; the callback receives (hardware x, hardware y)
and passes them on swapped as `FUN_00032ce0(y, x, buttons)`). The names use row / col.

Names that keep a B.2 proposal: `level_enter`, `level_save_work`, `world_step`, `story_event_dispatch`,
`quest_flag_set / clear / toggle / test`. Names that differ from B.2 only by the area prefix of 4.2 (B.2 has
none): `main_loop` -> `game_main_loop`, `render_frame` -> `view_render_frame`, `roll_dice` -> `dice_roll`,
`monster_think / monster_move` -> `mon_think / mon_move`, `tick_hook` -> `clock_tick_hook`, `game_ticks` ->
`clock_game_ticks`, `mouse_buttons` -> `mouse_poll_buttons`, `page_show` -> `gfx_page_show`,
`manual_word_check` -> `front_manual_word_check`, `intro_and_title` -> `front_intro_and_title`. `game_init` and
`game_exit` are kept. A new area prefix `front_` (title, intro, manual check) and `hud_` (message line, panels,
frame) are used; 4.2 has `ui_` for the engine message box / page stack, so the game-side screen code needed its
own.

## Module notes

**m26810 (game data loading, new party).** `res_load_game_data` (`FUN_00026d04`) is called once from `game_init`:
it loads `NPCS.DAT` (monster types, 0x45 bytes each), `OBJECTS.DAT` (item types, 0x41 bytes each), then reads the
18 base resource ids of the `INIT` file one 16-bit entry at a time into the globals `B000758dc_cl` (UI graphics)
... `DAT_00057fcc`, then continues in the same file with three counted tables (fixture types 7 bytes, missile
types 7 bytes, sky sets). `party_load_chars` reads `CHARS` (0x920 bytes) and `party_init_new` makes members 2 and
3 "absent" (flag 0x8000), clears the run-time parts of members 0 and 1, resets spell tables to 0xff and gives
spell books and caster bits by class. Entry points: `res_load_game_data`, `party_load_chars`.

**m270ac (levels).** `level_enter` is the one big function; it saves the old level through `level_save_work`
(format A.2), opens `work\levNNN.dat` or falls back to `levels.dat` (format A.3, with the record conversion for
the old format), reads the header, map, per-column wall objects and doors, monsters, fixtures and floor items,
then runs `level_set_monster_presence` (hide rules by time, level and quest flags) and sets the music, palette
set, light and a few story events. `level_init_neighbour_offsets` fills the neighbour offset tables for the map
width. Entry points: `level_enter`, `level_save_work`.

**m28d90 (front end).** `front_intro_and_title` -> `front_title_menu` (four entries: intro film, load game, new
game = `game_exit(10)`, quit = `game_exit(0)`); `front_animate_title_logo` slides four logo pieces; the 51-entry
manual quiz (`front_manual_word_check`, `g_manual_quiz`) is never called; nor are `FUN_0002942c` and
`FUN_000297b8` (an 82-frame animation).

**m29c80 (mouse, cursor, page flip, game clock).** Three jobs share the file. (1) Mouse: `mouse_event_callback`
(int 33h handler) queues clicks into `g_click_queue`, defers right-button clicks in the lower panel by the
double-click time, turns joystick deflection into cursor keys and redraws the cursor; `mouse_poll_*` and
`mouse_click_move` turn the pointer on the move panel / view border zones into movement intent, or in captured
mode (`mouse_toggle_capture`) mouse motion into forward and turn speed. (2) Cursor and pages: `cursor_show / hide`
are a nesting count over a save-under buffer; `gfx_page_show*` and `gfx_page_copy_region` keep the cursor correct
across flips and region copies. (3) Game clock: `clock_tick_hook` (called from the timer ISR), `clock_game_ticks`,
`clock_state_push/pop`. Entry points: `mouse_event_callback`, `clock_tick_hook`, `gfx_page_show`, `cursor_show`.

**m2af90 (monsters).** `world_step` (called from `view_render_frame`) steps all monsters, doors/fixtures,
floor items and missiles. Monsters: `mon_think` picks the heading and mode (`mon_pick_heading` ranks the eight
headings), `mon_move` walks with up to three retries, `mon_move_ambient` moves flag 0x4000000 monsters; types 8
and 15 have their own think routines. `mon_is_repelled` is the party-protection test.

**m2c0c0 (program core).** `main` -> `game_init` -> `game_main_loop`. Other groups: quest flags and dice
(`quest_flag_*`, `dice_roll`, `res_string_get`), the message line (`hud_msg_*`), speech bubble and story
(`hud_party_say`, `party_find_by_condition`, `story_party_remark`, `story_event_dispatch`), clock effects
(`clock_advance_time`, `party_poison_disease_tick`, `party_expire_hand_timers`), map lookups
(`level_find_cell_object`, `level_door_open_state`), HUD (`hud_draw_*`), view (`view_render_frame`,
`view_redraw_screen`, `level_animate_wall_textures`), sound (`snd_*`), movement (`move_*`), `game_pause`,
`sys_check_disk_space`, `game_exit`. It also defines most shared state (`g_party`, `g_monsters`, `g_level_map`,
`g_quest_flags`, the option bytes and the movement tables).

## Members and constants that should get names later

Party record `struct PC` flag word `+0x10` (`fl`): 0x8000 absent, 0x4000 dead, 0x2000 (cannot act; also the
"state 1" tint of a hand button), 0x1000 (status icon 4), 0x0800 poisoned, 0x0400 diseased, 0x0200 (cannot act),
0x0100 possessed (alternate portrait: face id + 0x2e; set by `FUN_000100b8`), 0x0080 guest NPC (skipped by
`party_random_able_member`, condition 34), 0x0040 (status icon 1; set by the possession speech). Masks: 0xf240 =
cannot act (`FUN_0002ca2c`, `FUN_0002c924`, `FUN_0002ea90`), 0x1e00 = condition frame in the panel, 0xc000 =
no longer takes poison damage. Other members: `+0x12` portrait index (face = `sex*0x17 + g_res_base_portraits +
f12`), `+0x13` sex, `+0x14` race, `+0x15..0x17` classes, `+0x1a` alignment, `+0x1c/0x1e` hp / max hp,
`+0x33..` ability pairs (str `ab[0]`, dex 2, con 4, int 6, wis 8, cha 10; story conditions use > 16 high, < 10 low),
`+0x10b[2]` hand lock times, `+0x131` caster bits (1 priest, 2 mage, 4 class 1 caster), `+0x132` effect bits
(0x20 and 0x200 are read by `mon_is_repelled`), `+0x19e[3]` hand ready times, `+0x1aa[3]` last damage per hand.

Story conditions of `party_find_by_condition` (proposed `STORY_COND_*`): 0..5 alignment (stored values 0, 2, 4,
1, 3, 5), 6/7 charisma high/low, 8/9 strength, 10/11 intelligence, 12/13 dexterity, 14/15 constitution, 16/17
wisdom, 18..24 race (0, 5, 1, 4, 3, 2, "not race 0 or 1"), 25..30 class (0, 2, 5 .. as coded), 31/32 male/female,
33 anyone (random able member), 34 a guest NPC. Story event ids that code sets: 4 (level 0x17), 0xc (0x15), 0x3d
(0xb), 0xe (0xc), 0x51 (after leaving level 6 without all 15 pieces), 0x270f (game start; also the id that main
sets before the loop).

Level header `struct LEV` (world.h): `solo` (+0x290) is the sky set (0xff = no sky: ceiling is drawn), `b0` ceiling
texture, `b1` floor texture, `b2` fog range (view distance derived with option Distancing into `g_view_fog_limit`),
`b4` level music id, `s5` / `s7` side scenery resource offsets (right, left), `t0..t3` wall texture tables
(`t1 = t0 + 6` for the animated ones). Wall object / door record (10 bytes in `g_level_col_wall_objects` /
`g_level_col_doors`): +0 kind (1 door, 2, 4, 10 clickable kinds; 0 ends the list unless flag 0x10 at +1), +4 row,
+5 column (old format only), +6 open state 0..8, +7 open speed, +9 parameter. Level file: byte 0 unused, seven
section offsets at +1, header at 0x1d.

Constants: ticks per hour 0x438, half hour 0x21c, message life 0x5a ticks, timed trigger period 0xb4 ticks
(script ids 0x2d..0x31), double-click speed option 0..10, INIT file 18 entries (+ tables), trigger script block
0x514 = 50 x 26, cursor box 0x20 x 0x10, saved cursor image 0x20a bytes, cursor shape set 0x1614 bytes, move
panel rows 0x124..0x187 cols 0x7e..0xc3, view rows 4..0x103 cols 0x20..0x11f (message strip at row 0x106 col
0x20, 12 high), party panels at rows 0x113.. (member k: column offset `k%2*0x35`, row offset `k/2*0xd3`), movement
axes: 0 forward/back, 1 turn, 2 strafe, 3, 4 (forward plus turn left), 5 (forward plus turn right), exit codes 10
(start character creation), 12 (used elsewhere), -1 (manual check failed), pause key scan code 0x50 in the pause
loop, key codes 0x53 quick save, 0x52 with shift quick restore, 0x54 time of day.

Options block (GAME.OPT, 14 bytes from `g_opt_double_click_speed`): double click speed, floors, ceiling, sky,
sprite dithering, distancing, sound, music, (derived fog limit, not an option), palette intensity, step movement;
labels in `m13a78.c:2182`.

## Suspected original bugs

1. `party_poison_disease_tick` (`FUN_0002e594`): the slow-poison test `if (slow && t % 4) return;` leaves the whole
   function; the remaining members (and their disease damage) are skipped on three of four ticks. A `continue`
   was probably intended.
2. `clock_advance_time` (`FUN_0002e75c`): the regeneration condition is `fl < 0x4000 || race != 5`, which lets
   dead members with the effect heal; `&&` is likely meant.
3. `party_random_able_member` (`FUN_0002c924`): the second loop has no bound when all four members cannot act
   (the game-over check normally prevents the call).
4. `mon_move_ambient` (`FUN_0002b4f8`) divides by the type's frame count (`% mon[0x19]`) without the guard
   that the plain animate case in `world_step` has.
5. `main` clears only quest flag words 0..3 of eight (harmless with zeroed BSS).
6. `FUN_0002e594` and others post the message by copying code (strcpy to `g_msg_text`) instead of `hud_msg_post`;
   same effect, noted for the refactor (`hud_msg_post` could be used).
7. `res_load_sky_sets` reads n from the file into arrays of 10 entries (`B0007b750_el[10]`) without a bound.
8. `DAT_0005c664` is declared as 100 bytes of mask-like initial data in this module but the SINTAB loader stores
   a pointer there (`DAT_0005c65c + 0x168`); the initial data after the first four bytes is dead.
9. `"COLORS."` (with a trailing dot) is used once in `front_intro_and_title`; DOS drops the dot, so it works.
10. The manual word check (copy protection) is dead code; the intro and the disk check are skipped when the
    launcher block byte `+0x72` is set, and nothing in CODE.2 outside the dead function sets it.

## Contradictions with docs/REFACTOR.md and the sources' own comments

- `docs/refactor/module_notes.csv` / `modules.csv` say m270ac does a "daily monster update"; the update
  (`level_set_monster_presence`) and the possession speech run on every level entry, not daily. The
  source comment of `FUN_00027838` ("per-day check: a party member who slept badly may fall ill") is wrong: the
  flag 0x100 is the possession flag (cf. `FUN_000100b8`), and the "illness" is a spoken line.
- The comment of `FUN_000268c8` calls `OBJECTS.DAT` the "monster table"; it is the item type table (0x41,
  `struct ITEM`); the monster table is `NPCS.DAT`.
- 2.2 lists the manual word check as part of the front end; it has no caller (and `FUN_000297b8`,
  `FUN_0002942c`, `FUN_0002b3f8`, `FUN_0002e9a0`, `FUN_0002c2c4`, `FUN_0002f80c` have none either).
- The comment "the torch flickers" for the 0x21c-tick branch of `FUN_0002e75c` is wrong: it is the poison and
  disease tick.
- The comments of `FUN_00041edc` / `FUN_00041f38` (m414b0: music / sound volume setters) do not fit their use
  in `level_enter` and `view_render_frame`: the value 0..10 indexes a sky/background fill colour table
  (`g_sky_fill_by_light`), so these look like light / sky level setters (m414b0 is another worker's module).
- 4.3 / B.3 count the click queue `DAT_0005a63a` and the mouse record as platform state; the callback that fills
  them also decides about double-click deferral and calls the game's click handler `FUN_00032ce0` directly, so
  `mouse_event_callback` is not pure platform code (this is the edge `m29c80 -> m307e8` of 2.3).
- The start-up contract in 2.1 does not mention the debug start override of `main`: environment variables
  `ALSIU` (level), `KHSSDKJ` (column), `CANLW` (row) and `SEPVON` (facing) replace the defaults level 0x16 at
  (4, 4) facing 0x10e. This is useful for integration tests (5.6) as a way to start in any level.
- B.3 puts the level pointers `DAT_0005cb3c / cd3c` under "per-column cell object lists"; the second one holds
  the doors (animated state at +6), the first the other clickable wall objects.

## Most uncertain

Types 8 / 15 monster think routines and `mon_is_repelled` (which spells and monster types they mean); the
`g_level_env_*` per-level parameters (light level and a third 0..8 value); the SINTAB scalars and tables
(`g_sintab_*`, `g_view_scale_table`, `g_tile_data_ptr`); the exact meaning of `g_view_overlay_mode` values 1 and 2;
`party_clear_start_spells` and its table `DAT_0005817c`.
