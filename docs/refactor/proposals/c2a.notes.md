# c2a notes: CODE2 modules m10010, m106c0, m13810, m13a78, m186c4

Companion of `c2a.csv` (257 rows: m10010 12, m106c0 79, m13810 6, m13a78 100, m186c4 60). Line numbers in the evidence column are the
line ranges of the definition in `src/CODE2/<module>.c`, computed by script.

## Modules

**m10010 - trigger scripts and story hooks.** Entry point `run_trigger_script` (FUN_000102a8): a script is 26 bytes
(count + five 5-byte operations `{op, row, col, arg, arg2}`), 13 opcodes. Four helpers hold the story hooks reached through opcode 11:
`story_strahd_returns` (operand 11), `story_possess_member` (12, Strahd's possession of a party member), `story_irmgarde_breaks_wall`
(13), and `script_open_door_fixture` (the fallback of opcode 0 when no interaction object exists). NPCS.DAT record 8 is STRAHD
(name read with `strings`/a 69-byte record walk), which fixes the meaning of "monster type 8" in several modules.

**m13810 - SINTAB loader.** `sintab_load` reads file SINTAB (sine table 0x708 bytes, tangent/second table 0xe10, two 256-byte tables,
many 4-byte view constants, shade words, then a pool of precompiled column scalers of 0x204 bytes extra each). `sintab_pool_alloc`
is a bump allocator with a function-static counter at 0x56094 that has no row in the database (the sources do not name it); give it
`s_sintab_pool_used` when it gets a row. The scalars read by `sintab_load` (DAT_0005c6d0..e0, DAT_0005c730..38 etc.) belong to other
modules and are not named here.

**m106c0 - automap.** `automap_screen` (FUN_00013634) is the entry (game menu entry 3). Cell classes are built into `g_automap_cells`
(one byte per map cell; 1 wall, 2 door open/closed variants, 3 door, 4/5 special walls, 0x2e/0x2f floor, 0xff unexplored); neighbour
masks pick the real tile (`automap_pick_wall_tile`). The screen has a button table (12 rectangles ending in -1) spread over four data
objects; notes are records `{x, y, len, text}` at `g_automap_notes`, saved with the level. `g_automap_live` distinguishes the current
level from other levels viewed by loading `WORK\LEVnnn.DAT` (`automap_load_level`). Printing (INT 17h, stdprn) and export to
`AUTOMAPS\AUTOnnn.MAP` share `automap_print`. Four generic helpers live here: `gfx_print_counted`, `gfx_string_width` (text), and
`pf_printer_ready` (platform); all other functions are automap-only. They may move to engine/gfx and platform later.

**m13a78 - spell book screens, rest, game menu, options, save/load.** Entry points: `game_menu` (FUN_000180ac, eight entries),
`rest_party` (the longest function, 2752 bytes), `spellbook_screen_priest` / `spellbook_screen_mage` (memorisation screens),
`options_screen`, `save_screen_save` / `save_screen_load`, `save_quick_save` / `save_quick_load` (called from the main loop),
`save_write` / `save_read` (SAVE.DAT block layout, see below). The file also holds the AD&D spell slot tables. It mixes at least five
subsystems; the split (spellbook / rest / options / save / menu) is by function and is visible in the area column.

**m186c4 - spells and missiles.** Entry points: `cast_spell` (FUN_0001b950, the dispatcher: a switch over the spell number),
`launch_missile`, `expire_timed_effects`, and the missile hit functions called from the world step (`missile_hit_monsters`,
`missile_hit_party`). Spell numbering (derived from the table sizes 7,6,10,4,2,6 and 7,6,5,4,4,2 and from the cure spells):
mage `sp = 10 * (spell level - 1) + index`, priest `sp = 0x50 + 10 * (spell level - 1) + index`, with the special priest cells
[0][7] = Lay on Hands (0x57) and [0][8] = Turn Undead (0x58). Cross-check with AD&D: 0x51/0x6e/0x78/0x82 = Cure Light/Serious/Critical
Wounds, Heal; 0x7b Raise Dead (elves refused); 0x14 / 0x65 Dispel Magic; 0xd / 0xe Knock / Wizard Lock; 0x21 Wizard Eye; 0x33 Death Spell;
0x7a Flame Strike; 0x5b Spiritual Hammer; 0x1b Invisibility; 3 Detect Undead. The spell names themselves are text resources
(`0x42 + 10 * level + index` for mage, `0x92 + ...` for priest, per the calls to `FUN_0002c368` in the rest code), so a later pass can
name every case from the string table.

## Record members and constants that should get names later

Party member (`struct PC`, 0x248 bytes), offsets seen in these modules:

| offset | proposed member | evidence |
|---|---|---|
| +0x10 | `state` bits: 0x80 ?, 0x100 possessed, 0x400 diseased, 0x800 poisoned, 0x1000 paralysed, 0x4000 dead, 0x8000 gone | m10010.c, rest_party tests |
| +0x15..0x17 | `class[3]`: 1 paladin, 3 cleric, 4 mage | FUN_000150dc, FUN_00017938 (sets `sp` bits 4 / 1 / 2) |
| +0x20 | `level[3]` | FUN_00015c84 |
| +0x32 | `boost_stat_a` (raised by the 0x5e spell, cap 18/17) | FUN_0001a8a0 |
| +0x33..0x3e | `ability[12]`; ab[6] intelligence (mage tables), ab[8] wisdom (priest bonus) | FUN_00015bdc |
| +0x35 | `boost_stat_b` target of spell 0x5f (ab[2]) | FUN_0001aa30 |
| +0x40..+0x69 | `pack[0..11]`, hands = inv[14], inv[15] at +0x5c, +0x5e | FUN_000196e0, FUN_00019790 |
| +0x6a / +0xba | `mage_spell[8][10]` / `priest_spell[8][10]`, nibble pair {memorised, prepared}, 0xf = locked cell | FUN_00013a78.. |
| +0x117, +0x123, +0x127 | `r10b[3]`, `[6]`, `[7]`: the applied amounts of spell boosts to undo on expiry | FUN_0001a254, FUN_0001871c cases 12/13 |
| +0x131 | `caster bits`: 1 cleric, 2 mage, 4 paladin | FUN_00017938 |
| +0x132 | `effects` bit word (26 bits); timers `effect_timer[26]` at +0x136 | FUN_0001893c |
| +0x1c2 / +0x1c6 | `item_effects` bit word and `item_timer[9]` for the nine spell items | FUN_00019790, FUN_0001ad24 |
| +0x1ee | `timer_1ee`, re-armed with 2d4 x 10 hours | FUN_0001893c |

Effect bit numbers worth a constant (spell -> bit): 1 mage spell 4 and 10 priest 0x55 (light-like, both call FUN_00041f38),
5 invisibility (cleared by attacking), 6 = 0x40 (adds to +0x1f2, spell 0x20), 11 = 0x800 (adds 1d8 to +0x1ea), 12 / 13 stat boosts,
17 = 0x20000 (spell 0x36, counter DAT_0005fd08), 18 = 0x40000 (Detect Undead, counter DAT_0005f03c), 19 = 0x80000 (smaller dice for the fire missile types 0 and 1, like item 0x44), 20 = 0x100000 (counter DAT_00056dae), 21 = 0x200000 (party-wide, spell 0x67), 25 (counter DAT_0005f03e).

Monster/fixture/floor-item records (22 bytes): the first 16.16 coordinate is the **row** (y) and the second the **column** (x); see
contradictions. `MTYPE` (0x45 bytes): +0x16 radius, +0x31 / +0x32 immunity bits, +0x3a flags with 0x20 = undead; flag at +0xb of the record
bit 1 = dead, 0x2000000 of the +8 word is tested by the ray and turning code (meaning unknown).

Constants: map `MAX_LEVELS = 32` (automap level wrap 0x1f), `AUTOMAP_MAX_NOTES_BYTES = 0x7ee`, automap window 0x30 x 0x2f cells,
cell size 8 x 5 pixels, `TICKS_PER_HOUR = 0x438`, `TICKS_PER_TEN_HOURS = 0x2a30`, rest step 10 minutes (`t` counts 6-tick units; 0x1e0 = 8 hours),
`SAVE_SLOTS = 10` (+ slot 0 quick save), slot name length 0x32, `SAVE_STATE_BLOCKS` as in `save_write`, options file 14 bytes, missile table
size 150 (0x96), `MISSILE_SOUND = {27,54,43,13,29,58,56,56,27}`, item numbers 0x7e..0x86 spell items, 0x80 two-handed spell weapon, 0xa5 spell shield,
quest flags 0x3a (Strahd returned), 0x3c / 0x3d (possession stages), 0x46 (Irmgarde wall), 0x20 (read by possession), encounters 0x1c and 9.

SAVE.DAT layout written by `save_write` (for the formats document): 0x32-byte slot name; quest flags 0x20; level (4); party x, y (4+4); facing (4);
two 2-byte detect counters; DAT_0005fd08 (4); DAT_00056dae (2); raw tick (4); time of day (4); held item (2+1); party 0x920; missile count (4) + records;
8 bytes at DAT_0005d8a8; game clock (4); 0x3e container slot lists with their mask; DAT_0005f920 / DAT_0005f91c (4+4); 0xf bytes at DAT_000567ec;
10 NPC templates (0x16d0); 0x10 bytes at DAT_00056fa0.

## Suspected original bugs

- `spell_party_buff`-like `spell_invisibility` (FUN_0001a794) sets `B000718e0_iO[i].f132 |= 0x20` inside the loop over members k, i.e. always on
  the caster; harmless if only the caster is meant, wrong if the loop was meant to affect every member.
- `spellbook_fit_priest_slots` (FUN_00013c04) clamps priest cells with the mage per-level counts `DAT_00056440`; the priest counts are
  `DAT_00056420` (FUN_00013de4 uses it correctly). Level 3 has 10 mage spells against 5 priest spells, so cells 5..9 of priest level 3 are clamped too.
- `rest_party` uses `priest[0][1]` as the test in all four conditions of the heal check (`(...priest[3][0].lo != 0xf && ...priest[0][1].lo)`), so the
  levels 4 and 5 and 6 cure entries are only tested for presence, never for the spell actually stored there.
- `automap_note_mode` accepts clicks up to x = 0x188 while notes are stored in cell units `/ 8` and `/ 5`; the editor allows up to 0x7ee bytes but the
  save format only stores a note list when `n < 0x7ff`.
- `rest_wandering_monster` (FUN_00014228): in the fallback placements it assigns `x.v = B000755d4_ak` (the party **y**) before `x.s.i--` / `++`; the
  first two probes use the right coordinate. Probably a copy and paste error; the effect is that the east / west probes test a wrong column.
- `spell_wizard_eye` temporarily moves the real party coordinates and relies on restoring them; an exception path (none seen) would leave the party displaced.

## Contradictions with docs/REFACTOR.md and the headers

1. `records.h` (`struct MONR`, `struct OBJR`) says "+0x00 x, +0x04 y". The code in all five modules treats +0x00 / +0x02 as the **row** (compared with the
   y argument: `DR_Y` at +2, `ENT_Y` at +2) and +0x04 / +0x06 as the **column** (`DR_X` at +6); `launch_missile` takes `(x, y)` parameters but is called
   with `(party y, party x)`. The party position is the other way round (`0x755d0` = x, `0x755d4` = y). The member names a / b should be row / col.
2. `world.h` says the automap size is "(rows, columns)" for `B00062754_gp, B00062756_ff`; the code has `B00062756_ff = level width` and `B00062754_gp = level height`.
3. The source comment of the confirm dialog says "wait for a click on YES (0) or NO (1)"; the callers show the opposite: `game_menu` quits when it returns 1
   for "do you wish to quit?", `rest_party` stops when it returns 0 for "continue resting?". The upper button is NO.
4. The source comments call the second parameter of `spell_turn_undead` `evil`; it is set for a paladin (class 1) and lowers the effective level by 2, which is the AD&D rule for paladins.
5. REFACTOR section 2 puts m13a78 under "spellbook + rest + menu + save"; the options screen (GAME.OPT, ten rows) and the yes/no and message dialogs are also in this module (areas `game:options`, `engine`).
6. B.2 lists `FUN_000180ac` game_menu and `FUN_00013634` automap_screen without area prefixes; the proposals keep every existing name from the database.

## Naming caveats

- View rows (`B...` aliases of record members) are shared between modules; I named them by the record and member (`g_member0_...`, `g_monster0_...`, `g_fixture0_...`).
  A later pass should replace them by `member[i].field` expressions rather than keep globals; the names are for the interim and should be harmonised with whatever the
  other lanes propose for `B000718e0_iO` and `B00064d80_ay`.
- Two table rows were named after their use rather than their content because the content is not fully clear: `g_mage_max_level_by_int` (guess from AD&D) and
  `g_mage_max_spells_by_int` (confirmed by the scroll learning code in m1eee0).

## The five most uncertain areas

1. `script_open_door_fixture` / `automap_find_secret_door_at`: what fixture type 0x54 is (secret door? lever?) is not known; only the behaviour is certain.
2. `spell_pray_boost`, `spell_study_boost`, `spell_party_buff` (spells 0x5e, 0x5f, 0x67): they raise statistics at +0x32 / +0x35 and an effect timer, but which AD&D spells
   they are (Draw Upon Holy Might, Prayer, ...) and what +0x32 / +0x35 hold is unresolved.
3. `automap_find_ally_at`, `rest_wandering_monster` (which three encounter types in the level header, which monsters count as "allies" in the predicates FUN_0003ad18 / FUN_0003ade0).
4. `spell_wizard_eye`, `spell_flame_strike`, `spell_ray_fan`: names come from the spell number mapped through AD&D tables, not from a string; the string table would confirm them.
5. `save_update_fixture_flag` and `g_rest_enclosed` (written, never read in the code seen; type-6 object semantics for `DAT_0005cf6c` unknown), plus the small tables
   `g_mage_max_spells_by_int`, `g_priest_bonus_by_wis` (first row looks like unrelated bytes) and the unlabelled padding objects.
