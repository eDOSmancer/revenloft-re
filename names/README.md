# The symbol database

`CODE1.csv` and `CODE2.csv` hold one row per symbol of each program: every function, assembler routine, label
that C code names, initialised and uninitialised object, view macro, alias and file-local symbol of the sources.
The sources use the `new` names; `tools/build.py` translates every `new` token back to `original` when it copies a
source into the work directory, so the compiler always sees the original text and both SHA-1 values hold whatever
the names are (docs/REFACTOR.md 5.2, experiment 3). The tool is `tools/names.py`.

## Columns

| column | meaning |
|---|---|
| `original` | the name the byte-exact build needs (`FUN_`, `DAT_`, `PTR_`, `VID_`, `VIEW_`, `ALT_`, `LAB_`, `s_`, fitted `B<addr>_xx`) |
| `new` | the name the sources use |
| `kind` | `func`, `asm`, `label`, `data`, `bss`, `view`, `alias`, `local`, `decl`, `entry` (see `KINDS` in `tools/names.py`) |
| `module`, `addr`, `type` | where the symbol is defined, its address in the reference build, its declared type |
| `area` | layer and area (`platform`, `res`, `engine:gfx`, `game:combat`, ...) from the read-through |
| `state` | state class of CODE.2 objects (docs/REFACTOR.md B.3) |
| `confidence` | `certain`, `likely`, `guess` - how well the name is supported by the code |
| `proposed` | the name the read-through proposed (equals `new` once applied) |
| `evidence` | where the name comes from: lane and file:line, or `twin of ...`, or the naming review |
| `twin`, `twin_status` | the same symbol in the other program (docs/refactor/twins.csv, corrected), `proposed` / `confirmed` |
| `testability` | class of docs/refactor/testability.csv |
| `summary` | one line: what the symbol does or holds |

## Renaming

1. Edit `new` (and `proposed`, `confidence`, `evidence`) in the CSV.
2. `python3 tools/names.py apply new` rewrites the sources (code, `#pragma aux` strings, comments, `link/*/order.txt`;
   string literals never).
3. `make` (both SHA-1 OK), `make names-check`, `make test`.

Phase 4 (lane 4.R1): a symbol that already has a new name is renamed by a line of `link/modular/renames.txt`
(`[CODE1:|CODE2:]OLD NEW STEP`) and `python3 tools/names.py rename [STEP]`, which edits the row and every tracked
text file token-exact (docs/refactor/phase4-rules.md section 7, "Renames"; the mutation records:
`tools/refactor/mutrec.py rekey HEAD`).

`apply new` maps original names to new ones; it does not know a name the row had before. To rename a symbol that
already has a new name, rename its token in the sources as well (code and comments; `_NAME` labels of the assembler
files too), or run `names.py apply original` before the edit and `apply new` after it (and restore the few comments
that cite an original name on purpose). Twins get the same change unless the twin pairing itself was wrong (then fix
`twin` on both rows).

`names.py check` refuses duplicates, invalid or reserved identifiers, a new name that is another row's original name
and a name that would mean two different symbols in a header both programs include. Before choosing a name also
make sure it is not already a token of the files where the symbol is visible (a struct member, macro, local or
parameter of that name would be translated back as well: the build fails or the SHA-1 changes) and not an
identifier of the Watcom headers (`H/*.H`). A new name that is a plain English word (no `_`, no digit) is not
translated back inside comments; every name of the present scheme has an `_`.

Uninitialised data: the original `B<addr>_xx` names are fitted to the compiler's symbol hash and decide the layout of
`_BSS` (docs/BSS.md). They are renamed like the rest; the back-translation restores them. `tools/bssfit.py` reads
source texts through the same translation (original names) and writes them back with the new ones.

Not renamed yet: `main` (fixed), the declarations of symbols that no program defines (`decl` rows without a
proposal), and two symbols that headers included by test drivers declare (`FUN_0002c328` dice_roll in `dice.h`,
`B00075618_b1` g_level_header in `world.h`): the drivers in `tests/` use the original names and the test runner copies
`include/` untranslated. They get their names when the test runner translates `include/` (or the drivers are
renamed); `proposed` already holds the name.

## Scheme

Lower snake case, at most 31 characters, area first (docs/REFACTOR.md 4.2).

- **Functions**: `<area>_<verb>[_<object>]` or `<area>_<object>_<verb>`: `pf_file_read`, `gfx_set_draw_page`,
  `combat_damage_member`, `quest_flag_test`. No `g_` / `s_` prefix.
- **Global data** (public in the object, initialised or not, and the views of it): `g_<area>_<name>` - `g_` then
  the area word or the object's own noun: `g_party`, `g_level_map`, `g_snd_music_ready`, `g_clip_row0`. String and
  format data are data like any other (`g_msg_..._fmt`), not `s_`.
- **File-private data** (`local` rows: assembler data no other module names, statics): `s_<name>`:
  `s_ail_driver_timer`, `s_cast_last_facing`.
- **Views** (macros that name a member of a larger object) are named as the member they are:
  `<object><index>_<member>`: `g_member0_hp` (party record 0, +0x1c), `g_monster0_row`, `g_fixture0_type`,
  `g_floor_item0_cell`, `g_draw_list0_order`, `g_vmode_clip_left`. A view used as the base of an array of that
  member drops the index (`g_monster_flags`).
- **Twins**: a symbol and its twin in the other program have the same name (one library source later). Exception:
  a name both programs use for different objects cannot appear in a header both include (`names.py check`); then
  the CODE.1 object gets the `chargen_` area (`g_chargen_item_types`).
- **Unreferenced filler objects**: `g_pad_<address>` (bytes no code names that keep the layout).

### Area words

| layer | areas (function prefix) |
|---|---|
| platform / library | `pf` (file, video, keys, timer), `irq`, `kbd`, `mouse`, `mem`, `sys`, `dos`, `vga`, `lx` (LX loader), `ail` (Miles AIL/32, third party), `app`, `lib`, `math`, `fixed`, `rng`, `str` |
| res | `res`, `stream`, `lzss`, `pal`, `sintab` |
| engine | `gfx`, `view`, `snd`, `text`, `cine`, `ui`, `cursor`, `hud`, `colormatch`, `shade`, `decal`, `pagestack`, `sprite`, `light`, `sky` |
| game rules | `party` (and `member` for one member's record), `combat`, `spell`, `item`, `advance`, `mon`, `dice`, `quest`, `clock`, `container`, `thrown` (thrown floor items), `chargen` (CODE.1) |
| game world | `level`, `world`, `move`, `story`, `script`, `interact`, `fixture`, `door`, `missile`, `floor` (floor items), `npc`, `front`, `game`, `debug` |
| game screens | `automap`, `inventory`, `spellbook`, `spellpanel`, `options`, `rest`, `credits`, `dialogue`, `save` |

`mon` is the area prefix of monster functions (4.2); everywhere else the word is `monster` (`g_monster_types`,
`mon_type_is_hostile`).

### Struct tags, members and constants

Tags and members are not in the database (they never reach an object file; the build does not translate them).
- **Tags**: lower snake case, the record's noun with its area where needed (`struct party_member`, `struct
  level_header`, `struct placed_object`, `struct view_column`); a file's private view of a shared record is replaced
  by the header type where the SHA-1 holds (docs/TYPES.md), otherwise it keeps its short tag and gets the header's
  member names where offset and type agree.
- **Members**: lower snake case, the vocabulary below (`row` / `col`, `cell`, `hp`, `thac0`); a member whose meaning
  is not known is `unk_<hex offset>` (`unk_bit<n>` for a bit-field), never a guessed word.  A member name must not be
  a name of the database (it would be translated back).
- **Constants**: `UPPER_SNAKE` with the member or area as prefix (`MEMBER_DEAD` for `status`, `RACE_ELF`,
  `CLASS_MAGE`, `SLOT_HAND0`, `EFFECT_INVISIBLE`, `ITEM_CLASS_KEY`); shared record codes in `include/codes.h`. A
  literal is replaced only where the context proves the meaning (the member compared with or assigned it, an argument
  position of a known function), never by search and replace of a number.  A record size is `<RECORD>_SIZE`
  defined as `((int)sizeof(struct ...))` (an `int`, like the literal: `sizeof` alone is unsigned and changes code).
  Constants shared by several files live in one header each: `include/codes.h` (record codes, sizes, offsets, game
  clock, type numbers, map cells, angles), `keys.h` (input), `pfcodes.h` (platform), `rescodes.h` (resources),
  `spells.h`, `story.h` (scripts, cut scenes, quest flags); a file keeps a constant of its own only when no other file
  uses the concept. Two files that use one number for different things keep different names.
- Every rename of a tag or member is listed in `docs/refactor/member-renames.csv`.

Code-token changes (members, types, constants, declarations) change what `names.py verify` compares: a commit that
makes them on purpose, with both SHA-1 OK, carries the trailer `Code-tokens: certified by SHA-1`; verify then
compares a file with the last such commit instead of `phase0-base`.  Since phase 2 (docs/REFACTOR.md 6.3) verify
compares each original module's translation unit - its fragments put together as the exact build does
(`tools/fragments.py`) - with the module at that revision (its fragment list there, or `src/<PROG>/<module>.c`
before the move), and each header as a file; a commit that moves fragments or changes a file's composition carries
the trailer too.  `names.py check` reads a source file once per program: the fragments and `@modular` regions of
that program (a file shared by both programs holds the regions of both; names are looked up in that program's
database only).

## Vocabulary (one word per concept)

| concept | word | not |
|---|---|---|
| one of the four party records (`struct PC`, 0x248 bytes) | member | pc, char, party0 (in a view) |
| monster record (`MONR`, 22 bytes, 100 of them) / type (`NPCS.DAT`) | monster / monster type | mon (except as area prefix), npc (for the record) |
| door or wall object (`OBJR`, 450) | fixture (door where only doors are meant) | object |
| item lying on the floor or thrown (`OBJR`, 300) | floor item | flooritem |
| spell projectile (`OBJR`, 150) | missile | |
| item type (`OBJECTS.DAT` record, 0x41 bytes) | item type | |
| map word (bit 6 in view, bit 10 seen) | cell | square, tile (for the map) |
| one of the 32 levels | level | map (for the level as a whole) |
| one of the 256 story bits | quest flag | |
| 18.2 Hz timer count | tick (raw tick; game clock = ticks while the game runs) | |
| 0x438 game clock ticks (`CLOCK_TICKS_PER_HOUR`) | game hour (the time of day advances one hour per 0x438 ticks; a rest minute advances the clock by a whole hour) | game minute |
| one of the two VGA pages | page | |
| entry of a `RESn` file | resource (`res`) | |
| dialogue script of `m23f70.c` | dialogue | dlg, dialog |
| message line / box | msg / msgbox | message |
| AD&D terms | `thac0`, `ac`, `hp`, `xp`, saving throw (`saving_throw`), armour | armor |
| spelling | British: colour, centre, armour, grey | color, center, armor, gray |
| screen and map coordinates | `row` / `col` for scanline / column and map row / column; `x` / `y` only for the 16.16 world positions (`g_party_x` is the column axis, `g_party_y` the row axis) | |
