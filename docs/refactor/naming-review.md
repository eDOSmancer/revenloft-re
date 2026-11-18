# Naming review (phase 1, tasks 1.1 and 1.2)

Input: the seven lane files `docs/refactor/proposals/{c2a,c2b,c2c,c2d,c2e,c2asm,c1}.csv` (1970 rows) and their notes.
Output: `names/CODE1.csv`, `names/CODE2.csv` (`proposed`, `confidence`, `area`, `evidence`, `summary` on every row
that has a name) and the sources renamed from them. Scheme and vocabulary: `names/README.md`.

## Result

| | CODE.1 | CODE.2 |
|---|---|---|
| rows | 703 | 1683 |
| renamed | 681 | 1678 |
| by kind | func 308, asm 59, label 2, data 126, bss 65, view 62, local 56, decl 3 | func 702, asm 73, label 3, data 531, bss 146, view 86, alias 2, local 123, decl 12 |
| by confidence | certain 341, likely 258, guess 82 | certain 737, likely 707, guess 234 |
| not renamed | `main`; 21 `decl` rows (declared, defined nowhere) | `main`; 2 `decl` rows; `FUN_0002c328` (dice_roll) and `B00075618_b1` (g_level_header): see below |

Sources of the names: CODE.2 every row from its lane; CODE.1 292 rows from lane c1, 353 inherited from the CODE.2 twin
(evidence `twin of CODE.2 ...`), 36 named in this review (the video-mode record and its views, filler objects, two
corrected twins).

Every rename was certified by the build: ten commits (database; platform/library; res; engine; game rules; game
world; game screens; initialised data and views; uninitialised data; file-private data), each with both SHA-1 OK,
`make names-check` OK and `make test` green.

## Decisions

- **Global prefix.** Lanes c2a-c2e and c1 used `g_` for most data, c2b left its views unprefixed, three lanes used
  `s_` for string data. Section 4.2 is applied uniformly: `g_` for every public object and its views, `s_` only for
  file-private symbols (assembler-local data, `local` rows). String / format data is data (`g_..._fmt`). CODE.1
  assembler locals that c1 named `g_` became `s_`.
- **Function prefix.** Area first everywhere. The verb-first names kept from appendix B.2 were changed:
  `run_trigger_script` -> `script_run_trigger`, `expire_timed_effects` -> `party_expire_effects`, `launch_missile` ->
  `missile_launch`, `cast_spell` -> `spell_cast`, `damage_member` / `damage_monster` -> `combat_damage_member` /
  `combat_damage_monster`, `saving_throw[_vs_spell]` -> `combat_saving_throw[_spell]`, `monster_attacks_party` ->
  `combat_monster_attack`, `award_xp` -> `party_award_xp`, `armour_class` -> `party_armour_class`,
  `play_cinematic` -> `cine_play`, `start_encounter` -> `dialogue_start_encounter` (it starts a dialogue, lane c2b),
  `magnifier_save_rect` -> `ui_magnifier_save_rect`, `lock_key_is_pickable` -> `interact_lock_key_pickable`.
  `member_` stays as the prefix of functions on one member's record (a sub-area of `party`).
- **Vocabulary** (applied to every name word by word): armor -> armour, color -> colour, center -> centre,
  dlg / dialog -> dialogue, message -> msg, mon -> monster (except the `mon_` function prefix), party0..3 in views ->
  member0..3, flooritem -> floor_item, drawlist -> draw_list, cls1/2 -> class1/2.
- **Views** named as the member they are (`g_member0_thac0`, `g_monster0_row`); the `..._view` names of lane c2d
  became members (`g_monster0_facing`, `g_member0_armour`, `g_member0_quiver`, `g_member0_spell_level`,
  `g_member0_spell_top`, `g_fixture0_cell`, `g_clip_rect`). `B00064d8b_a7` is the base of an array of monster flags
  (indexed by monster), so `g_monster_flags` (spot check).
- **Duplicates.** The lanes proposed no symbol twice and only two names twice: `g_mouse_col` / `g_mouse_buttons` for
  the game's mouse record (`DAT_00059e33/35`, m29c80) and for the driver status read of m43aa0 (`B0007b7ac_kp`,
  `B0007b7a8_b6`); the latter became `g_mouse_status_col` / `_buttons` / `_row`. The shared objects named by several
  lanes (the party `B000718e0_iO` = `g_party`, the monster table `B00064d80_ay` = `g_monsters`, fixtures `g_fixtures`,
  floor items `g_floor_items`) each have one row; their views from all lanes were harmonised to the member form.
- **Shared headers.** CODE.1 `B00037128_eu` was proposed as `g_item_types`, the name of CODE.2 `B000755d8_aw`; both
  are the item type block, but they are not twins (different modules) and `include/records.h`, which both programs
  include, names the CODE.2 one: one token would mean two symbols. CODE.1's became `g_chargen_item_types` (the build
  reported the ambiguity; no other case).
- **Twins.** All 353 CODE.1 rows that lane c1 did not name and that have a twin took the CODE.2 name. Twins.csv pairs
  corrected: CODE.1 `FUN_0001ae0c` (sprite recolour) is the twin of CODE.2 `FUN_0003aa9c` (`gfx_remap_sprite`), not of
  `FUN_00039aa4` (`pf_video_put_pixel`, now without twin; the a19ca0 / a39922 offset 0x1fc90 of lane c2asm); CODE.1
  `VID_000323d4` (the whole video-mode record, `g_vmode`) is not a twin of CODE.2 `DAT_0005ef3e` (the message-box
  strip height). `FUN_00018270` / `FUN_000408f4` are both empty and unreferenced: one name `kbd_empty_stub`.
  Twins whose behaviour differs (6 of the 14 module pairs differ in function count or order, docs/REFACTOR.md 2.2)
  keep one base name; the CODE.2 additions are the hooks of 4.2.
- **Held back for the tests.** `tests/unit/t_dice.c` calls `FUN_0002c328` through the declaration and register
  pragma in `include/dice.h`, `tests/unit/t_drop.c` uses `B00075618_b1` declared in `include/world.h`; the test
  runner copies `include/` untranslated and the drivers keep original names. Renaming these two would break the
  driver compile (or worse, drop the pragma silently). `proposed` holds `dice_roll` / `g_level_header`; `new` follows
  once `tools/refactor/testrun.py` passes `include/` through `names.translator` (one line, owned by the test work).
- **Unnamed `decl` rows.** 21 CODE.1 functions declared in m161c0 / m164b0 / m16f10 / m17f50 / m19be0 and one data
  object, and CODE.2 `FUN_00045fb4` / `FUN_000463dd` (the AIL dispatcher and release entry inside a45680, not
  public; declared in `snd.h`, called by nothing): declarations of addresses no module defines. They are phase 1.5
  material (the unused declarations go when declarations move into headers).
- **Filler objects** of CODE.1 that no code references (11 data, 8 uninitialised) are `g_pad_<address>`, as lane
  c2b did for CODE.2.

## Contradictions resolved (by reading the code)

1. **Order of the position in `MONR` / `OBJR`.** `records.h` says "+0x00 x, +0x04 y". The code compares the short at
   +2 with the party's y (`m106c0.c`, `abs(ENT_Y(i) - ((short *)&B000755d4_ak)[1])`) and the one at +6 with the
   party's x: the record holds **y first, then x** (row, column), the party position the other way round
   (`g_party_x` = column axis, `g_party_y` = row axis). Views are named `..._row` (+2) and `..._col` (+6); the member
   names `a` / `b` and the `records.h` comment are task 1.3. `missile_launch(x, y)` is called with (party y, party x)
   (lane c2a): its parameters are (row, col).
2. **Automap size** (`world.h` says (rows, columns) for `B00062754_gp`, `B00062756_ff`): `B00062756_ff` is the level
   width, `B00062754_gp` the height (lane c2a); named accordingly.
3. **`PC.cost` at +0x10a is THAC0**: `m1c704.c:combat_member_attack_roll` (FUN_0001c80c):
   `need = party[i].cost - target AC + bonus; hit if d20 >= need`; the value is recomputed from the class table by
   `advance_thac0` (FUN_0001dbd4, whose source comment says "training cost"). View `g_member0_thac0`; the member name is task 1.3.
4. **Confirm dialog** (c2a): the upper button is NO; the source comment "YES (0) or NO (1)" is the other way round.
5. **Light, not volume** (c2c, c2e agree): `FUN_00041edc` / `FUN_00041f38` set the ambient light level and the light
   boost (sky / shade tables), not music / sound volume as the source comments say.
6. **Click ring, not sound ring** (c2d): `FUN_00032ce0` / `32d70` / `32d8c` queue mouse clicks (`ui_click_push` ...).
7. **Key, not undead** (c2d): `FUN_00030cf4` tests the lock's key id against ten key items.
8. **`FUN_00026524` starts a dialogue / encounter** (c2b), calling `level_enter` only for encounter 0x14; B.2 called
   it "enter level n".
9. **Possession, not illness** (c2c): flag 0x100 of `FUN_00027838` is the possession flag; the "daily update" of
   m270ac runs on every level entry.
10. **Resource entries, not menu entries** (c2e): the 9-byte records of m3e340 are resource entries (lock / stamp).
11. Further source-comment corrections listed in the lane notes (`OBJECTS.DAT` is the item table, not the monster
    table; `FUN_00044bb0` draws floor / ceiling decals; `FUN_0002e75c`'s 0x21c-tick branch is the poison / disease
    tick; m33df0's weapon lists are the thief and mage lists) are reflected in the names; the comments themselves
    are task 1.7.

## Quality review

- **High fan-in functions** (the 110 most called, `docs/refactor/calls.csv`) and the 70 most shared objects
  (`globals.csv`): names compared with their summaries and, where the name or the area looked doubtful, with the
  code (mouse buttons, page show / flip, quest flags, `need`/THAC0, the monster and party positions). Changes: the
  B.2 verb-first names above; no name found wrong.
- **Spot check**: 100 rows drawn at random (seed 20261118) from the 1968 rows named by the lanes, each checked
  against its definition and first uses by an independent reader: **96 ok, 4 imprecise, 0 wrong** (error rate 0 %,
  imprecise 4 %). The four: `g_monster0_flags` (an array base: now `g_monster_flags`), `award_xp`, `launch_missile`,
  `expire_timed_effects` (area prefix: fixed above).
- `guess` rows (82 + 234) keep their names with confidence `guess`.

## Renames that broke the build

One: `g_item_types` for both CODE.1 `B00037128_eu` and CODE.2 `B000755d8_aw` - `include/records.h` is shared, so the
back-translation found the token ambiguous and the build stopped (no SHA-1 change). Fixed by renaming the CODE.1 row
(above). No name was captured by a struct member, macro, local or parameter (each name was checked against every
code token of the files of its program, and against the identifiers of the Watcom headers, before applying).

## Suspected original bugs

The list that stood here is merged, with the `NOTE (original behaviour)` comments of the sources and the per-file reports,
into one register: `docs/refactor/original-bugs.md` (not to be fixed - phase 6). The dead code without callers it named
(c2c, c2d) is listed in `docs/refactor/unknowns.md`.
