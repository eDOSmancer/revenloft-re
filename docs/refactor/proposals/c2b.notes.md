# Naming notes, lane c2b (CODE.2 modules m1c704, m1ea90, m1eee0, m231dc, m23f70)

Rows: 272 in `c2b.csv` (m1c704 68, m1ea90 7, m1eee0 97, m231dc 34, m23f70 66).
Convention used: the ten names already proposed in the database (damage_member, saving_throw, monster_attacks_party,
award_xp, damage_monster, party_attack, armour_class, inventory_loop, play_cinematic, script_step, start_encounter) are
kept verbatim; everything new is `<area>_<verb>_<object>` (area words: combat, advance, party, item, container,
inventory, credits, cine, dialogue, npc, mon, level, story, gfx, snd). When the database applies area prefixes to
the kept names they become combat_damage_member, advance_award_xp, dialogue_script_step,
dialogue_start_encounter, cine_play. Data: `g_` globals, `s_` string literals, the half-split database objects get a
suffix (`_rest`, `_1`, `_tail`) and are listed here so a later pass can merge them.

## Modules

**m1c704 (combat and advancement).** Attack resolution and the rules tables. Entry points: `party_attack`
(0001e5f0, called by use_hand), `monster_attacks_party` (0001d550, called by world_step), `damage_member`
(0001cd44), `damage_monster` (0001e284), `award_xp` (0001dda4). Helpers: to-hit rolls both ways
(`combat_member_attack_roll`, `combat_monster_attack_roll`, the source comment of the latter has the direction wrong),
resistances (`combat_apply_resistance`), target choice (`combat_pick_target`, `combat_find_target_on_side`),
saving throws, level drain (`advance_drain_level` -> `advance_drain_level_hp` -> `advance_max_hp`), hit points on level
up, THAC0. It also holds two things that are not combat: the game-over sequence (`game_over_sequence`, `party_check_all_down`,
and its screen wipe `gfx_wipe_random_rows`, an engine routine) and `mon_respawn_random_cell`,
`level_open_wall_by_monster`. Data are the AD&D 2e rule tables, all verified against the printed values: hit
dice, constitution hit point bonus (2 groups of 19), strength to-hit and damage columns, THAC0 progress per class,
saving throw matrices (death/paralysis/poison and spell, each 6 classes x 23 ints; row = first class slot, index = level),
and the four message formats.

**m1ea90 (credits).** `credits_run` (0001ec1c, called from the cinematic end for scenes 10/11): fades the COLORS palette
in, scrolls the text (string-file entries 0x371 and up, 0xc0 lines, 16 pixels per line, 17 lines on screen) and
leaves on a click or key. `g_credits_underline` marks the heading lines. `credits_free_lines` is not called
(the loop in credits_run frees the first 17 buffers itself).

**m1eee0 (items, inventory screens).** Three layers in one object. (1) Item and party rules: `armour_class`,
item bonus helpers, key / elven chain / thief armour predicates, carried weight, encumbrance band, container
contents (recursive holds / remove / weight / put), `party_has_item`, `party_remove_item`, strength change
(`member_add_strength`, `member_base_strength`), scroll learning (`member_scribe_scroll`). (2) The inventory
screen: portrait box, pack grid, character sheet, paper doll, open container window, click handlers
(`inventory_panel_click` is the single entry for mouse clicks on the right-hand panel), load / effects / ailments
pop-ups, member swap (`party_swap_members`), and the loop `inventory_loop`. (3) Tables: container types and their
slot storage, the paper-doll hot spots, XP table, encumbrance table. Also a debug tool, `debug_pick_item`
(mouse y = item number, click = take it), which nothing calls. The module should be split into game/items
(layer 1), game/ui/inventory (layer 2) and game/rules data (3).

**m231dc (cinematic player).** `play_cinematic(n)` = `cine_begin` + `cine_play_frames` + `cine_end` around the file
CINEnn.ANM. The file is a header (frames, delay) then per frame a count of commands, each (type 16 bit, length 32 bit,
data): 0 palette, 1 clear, 2/3/8 frame decoders (assembler FUN_00037bd8 RLE rows, FUN_00037aec sparse delta,
FUN_00037b84 raw plane copy; the C `cine_decode_rle_frame` is the unreferenced reference of the first), 4 picture
sequence step, 5 music, 6 sound effect, 7 caption (string 0x324+n, font), 9 voice sample. `cine_end` is the story hook:
scenes 1, 2-7 and 9 move the party and set quest flags, 10/11 run the credits. `level_remove_story_door` belongs to
game/story (called only by scene 7).

**m23f70 (dialogue / encounters).** `start_encounter(n)` loads script block n (`dialogue_load_script`), sets
the registers, draws the party panel and runs `dialogue_play`: `script_step` until the answer menu (stop code 2)
or the end (3); `dialogue_answer_menu` lets the player pick up to four answers, each spoken by a random able member
(`dialogue_speak_answer`) and followed by its script branch. Also here: NPC companion join / leave
(`party_npc_join`, `party_load_npc_template`, `npc_store_template`, `npc_leave_farewell`,
`dialogue_choose_member_to_drop`, `party_receive_handed_items`), `party_find_npc`, `party_give_item`,
`gfx_draw_text_wrapped` (an engine text routine with 11 callers in 6 modules, not dialogue code) and
`snd_play_voice` (engine audio).

## Dialogue script (script_step, 00025534): opcodes
Words (16 bit) in `g_dlg_script`, program counter `g_dlg_pc`. Stop codes: 1 yield, 2 open answer menu, 3 end.
0 set answer texts (n, ids) / 1 set answer targets (n, positions) / 2 say line (text chosen by variants, voice) /
3 set one target / 4 set one text / 5 NPC joins / 6 give item / 7 stop 1 / 8 if party has item (0xffff = all
fifteen pieces of item 0x75) goto / 9 if quest flag goto / 10 set / 11 clear / 12 toggle quest flag / 13 if
flag clear goto / 14 stop 2 / 15 start timer (k, script, period) / 16 draw picture / 17 draw text-box corners and show /
18 call subroutine / 19 add answer / 20 remove answer / 21 done / 22 hide monsters / 23 picture base /
24 goto / 25 text base / 26 push answer front / 27 stop 3 / 28 sound effect / 29 start song (not in encounter 0x1a) /
30, 31, 32 local flag set, clear, toggle / 33, 34 local flag test goto / 35 draw picture with random pick /
36 play cinematic and finish / 37 draw picture with temporary mask / 38 draw picture clipped to the text box /
39 voice base / 40 remove item from party / 41 drop item at party position.
Text variant conditions (`dialogue_select_variant`): 0..5 alignment (LG, NG, CG, LN, TN, CN), 6/7 cha >16 / <10,
8/9 str, 10/11 int, 12/13 dex, 14/15 con, 16/17 wis, 0x12..0x17 race (human, elf, half-elf, dwarf, gnome, halfling), 0x18 any non-human non-half-elf race,
0x19..0x1e class (fighter, ranger, paladin, mage, cleric, thief; any of the three slots), 0x1f/0x20 sex, 0x21 end.

## Record members and constants to name later

struct PC (party member, 0x248) as read here: +0x10 state bits (0x40 unknown, 0x80 NPC companion, 0x100 POSSESSED,
0x200 HELD, 0x400 DISEASED, 0x800 POISONED, 0x1000 PARALYZED, 0x2000 unknown, 0x4000 dead, 0x8000 slot empty;
the strings 0x28d..0x291 name 0x100..0x1000); +0x12 portrait face; +0x13 sex (0 male, 1 female);
+0x14 race (0 HUMAN, 1 HALF-ELF, 2 HALFLING, 3 GNOME, 4 DWARF, 5 ELF); +0x15..0x17 class slots (0 FIGHTER, 1 PALADIN,
2 RANGER, 3 CLERIC, 4 MAGE, 5 THIEF; -1 none); +0x1a alignment (0 LG, 1 LN, 2 NG, 3 TN, 4 CG, 5 CN);
+0x1b base armour class (signed); +0x1c hp, +0x1e maxhp; +0x20 level[3]; +0x26 xp[3]; scores as base/current byte pairs
+0x32/0x33 STR, 0x34/0x35 DEX, 0x36/0x37 CON, 0x38/0x39 INT, 0x3a/0x3b WIS, 0x3c/0x3d CHA, 0x3e/0x3f exceptional strength;
+0x40 inv[21] (0..11 pack, 12/13 ring slots, 14/15 hands, 16 body armour, 17 head item class 3, 18 class 6, 19 keys,
20 special slot for items 0x51/0x53/0x54); +0x10a THAC0 (records.h calls it `cost`: wrong); +0x113 temporary hit
point pool; +0x117 Armor-spell absorb pool; +0x12b identified bits of the 21 slots; +0x132 effect bits (bit n = string
0x24c+n: Armor, Light, Shield, Blur, Haste, Invisibility, Stoneskin, Dragon Scales, Bless, Invis. to Undead, ... Detect
Magic = bit 20, ..., Detect Enemy = bit 25); +0x136 effect timers; +0x19e ready time per hand [2] and hurt-until [2];
+0x1aa last damage per hand [2] and last damage taken; +0x1b6 saved strength while item 0x54 is worn; +0x1ea second
absorb pool; +0x1ee strength-drain recovery tick.
struct ITEM: +0x2d icon sprite, +0x2f class (1 container, 2/3/4 armour kinds, 5 ring, 9/10 weapon, 11 enchanted
weapon, 0xc..0xf container-specific classes), +0x30 weight (half pounds), +0x31 sub (container type or charge pool),
+0x34 armour value, +0x37 enchantment.  Container type (struct G, 10 bytes): n, cols, maxw, y0, kind, slots*, id-mask.
Constants: PARTY_SIZE 4, INV_SLOTS 21, PACK_SLOTS 12, SLOT_RING0/1 12/13, SLOT_HAND0/1 14/15, SLOT_BODY 16, SLOT_KEY 19,
SLOT_SPECIAL 20; ITEM_SPELLBOOK 0xa6; ITEM_SCROLL_FIRST/LAST 0xa7..0xc9; ITEM_HANDFX_FIRST/LAST 0x7e..0x86 (pseudo
items that cannot be swapped); encumbrance levels 0..4; DLG_STOP_YIELD/MENU/END; CINE_CMD_*; story event numbers
written to DAT_0005bf44 (0x3a scroll found, 0x39 elven chain, 0x6a Irmgarde dead, ...); quest flags 0xb0, 0x3b, 0x20,
0x43, 0x51, 0x25, 0x2b, 0x44, 0x58, 0x59, 0x4e, 0x4f, 0x2e, 0x2f, 0x3f, 0x26, 0xba.

## Suspected original bugs
1. `advance_max_hp` / `advance_drain_level_hp` switch on the class slot (0..2) instead of the class, so the
   per-class level thresholds of cases 3..5 are never used (the comment in the source says so); level gain
   (`advance_gain_level_hp`) switches on the class correctly.
2. `award_xp` divides by the number of members without any of the flags 0xf240; if all living members are paralysed
   / held (flags 0x1000, 0x200) n is 0 and the division faults. Also computes `best` and never uses it.
3. `combat_apply_resistance` compares an unsigned byte with -2 (`m[0x37] >= -2` always true, `< -2` always false), so
   the second immunity bit (0x40000) can never trigger.
4. `dialogue_answer_menu`: `(y < 0x17 && y > 0x129)` can never be true; the vertical bound of the answer boxes is
   not checked.
5. `story_dissolve_fixture_4e` moves `(ndoor - k + 1) * 0x16` bytes (one record too many, cf. level_remove_story_door
   which uses ndoor-i-1) and does not decrement the fixture count, so the last record is duplicated.
6. `party_max_carry` uses the base strength (+0x32) while the encumbrance level uses the current one (+0x33); with
   item 0x54 or a strength spell the "Max:" line disagrees with the band shown.
7. `party_drop_pack_inline` is an unreferenced hand copy of party_drop_pack (the game uses the spawn function).
8. `gfx_draw_text_wrapped` treats byte 1 as a terminator as well as 0 (intended marker, not documented).

## Contradictions with docs/REFACTOR.md and the sources
- module_notes puts m1c704 in game/combat + game/advance: it also contains the game-over sequence and an engine
  wipe (`gfx_wipe_random_rows`) and the monster respawn.
- B.2 / the source comment call FUN_00026524 "enter level n"; it starts a dialogue (it calls level_enter only for
  encounter 0x14).
- The source comment of FUN_0001c9a0 says party member against a monster; the caller passes the victim member, so it is the
  monster's attack roll. FUN_00021fb0 is documented as spell grid: it is the 4x3 pack grid.
- records.h `struct PC.cost` (+0x10a) is the THAC0; `r10b[2]` (+0x113) a temporary hit point pool; `f1ea` a second one.
- `FUN_00023fd4` (text wrapping) and `FUN_000246b8` (voice) sit in the dialogue module but are engine services
  (11 and 3 callers outside it).
- B.3 lists detect-magic nowhere: `DAT_00056dae` is a saved counter (game state, saved) that should be added to A.1.
- `DAT_00056fb0` (896 bytes) is two objects: a 20-byte dexterity AC table and the slot storage of the container types;
  `DAT_00057330` points into it. `DAT_00056827..29` (THAC0 progress) and the 12th byte overlapping `DAT_00056832[0]` look
  like one table the database cut into three.
- The database splits `DAT_00056888`/`DAT_0005688c` and `DAT_00056ab0`/`DAT_00056ab4` (one int[6][23] table each),
  `DAT_00056f90/94/98/9c` (int[4]), `DAT_00058000/1b/1c` (a 256-byte remap table).

## Not resolved
OBJECTS.DAT and NPCS.DAT are packed (names not readable with strings), so item and monster numbers are not named
(0x4a special weapon with charges, 0x51 / 0x53 / 0x54 worn items, 0x45 / 0x46 / 0x48 rings, 0x75 fifteen pieces,
monster types 0x18, 0x21, 0x12, 9, 0x50, 8, 0xf). `g_sprite_color_*`, `g_automap_text_buf` are owned by m1eee0 only
by address inference (used by the automap code).
