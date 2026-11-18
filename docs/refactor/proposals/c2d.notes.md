# Naming proposals c2d: CODE.2 modules m307e8, m32e40, m33df0, m37d20, m38210, m390d0

Rows are in `c2d.csv` (304 rows: m307e8 97, m32e40 24, m33df0 38, m37d20 27, m38210 61, m390d0 57). All names are
lower_snake_case, at most 31 characters, unique within the file and against `names/CODE2.csv` (`proposed` / `new`).
Where `names/CODE2.csv` already had a proposal (`use_hand`, `sfx_play`, `song_start`, `set_draw_page`, `set_palette`,
`set_clip`) the proposal is kept in meaning and only given its area prefix (section 4.2), so the old B.2 name is a
suffix of the new one: `item_use_hand`, `snd_sfx_play`, `snd_music_start`, `gfx_set_draw_page`, `gfx_set_palette`,
`gfx_set_clip`. The prefixes `interact_`, `door_`, `lock_`, `hud_`, `spellpanel_`, `thrown_item_`, `floor_item_`,
`story_`, `ui_`, `snd_`, `gfx_` are proposed; `interact_`, `door_`, `lock_`, `hud_` and `thrown_item_` are not in the
fixed list of 4.2 and need a decision (or a fold into `level_`, `item_`, `ui_`).

## Modules

**m307e8 (game/interact, 27 functions, plus the shared world data).** The click side of the game screen. Entry
points: `ui_click_push` (FUN_00032ce0, called from the mouse callbacks), `ui_click_dispatch` (FUN_00032d8c, called by
the main loop, the inventory loop and the automap) which routes a queued click by the screen context
`g_ui_screen` (0 world, 1 sheet/inventory, 4 automap), and `interact_click` (FUN_000329cc) for the world screen: it
looks the click up in the 22-entry box table `g_click_boxes` and routes to the 3D-view hit test
(`interact_click_sprites`, then the wall hit tests `interact_click_switch` / `interact_click_lock` and
`door_try_toggle`), the hand slots (`hud_click_hand`), the portrait boxes (`hud_click_member`), the spell panels
(m32e40) and the stepping-mode toggle. The module also holds things that belong elsewhere: door animation
(`door_anim_step`, `door_play_sound`), stepping-mode monster snapping (`mon_snap_to_grid`), floor item drop / take
(`floor_item_drop`, `floor_item_take`), two story scenes (`story_check_seed_puzzle`, `story_gather_relics_scene`),
the picture viewer (`ui_show_picture`) and the sprite projection `view_sprite_screen_box` that the renderer also
calls. Its data are the click-box table, the switch / door hit and sound tables, and the BSS objects the whole program
shares: level header, fixtures, missiles, party position, item and fixture type tables, the INIT base ids, and the
ray-caster scratch scalars.

**m32e40 (spell panel and thrown items, 11 functions).** `spellpanel_build_list` fills the per-panel list of
memorised spells (`g_spell_list`, 2 panels x 90 lines), `spellpanel_draw` shows six lines of it, `spellpanel_click`
scrolls, chooses the spell level or casts. Further: `party_class_level`, the hand-class icon `hud_draw_caster_icon`,
spell-missile movement `missile_step`, and the thrown item chain `thrown_item_throw` -> `thrown_item_launch` ->
`thrown_item_step` (flying floor item; returning weapons come back through `member_give_item`).

**m33df0 (item use, 29 functions).** `item_use_hand` (FUN_00036018) is the one big entry: click on a hand with a
member -> `member_hand_usable` / `member_hand_can_attack` -> use. It dispatches on the item class (weapons attack,
scrolls cast through `spell_cast_from_scroll`, throwables go to `thrown_item_throw`) and on single item ids (wands,
potions, books and letters through `item_read_document`, bow, sling, and the story items: rod of rebirth, tome,
special scrolls, golden dust, footman's pick, Trimia's catalogue = end game). Helper predicates `item_is_*`,
`item_allowed_mage`, `item_allowed_thief`, `member_can_use_item` implement the AD&D class weapon / scroll rules. The
magnifier (`ui_magnifier_run`) is a self-contained UI.

**m37d20 (digital sound effects, 12 functions).** Miles AIL digital driver wrapper: `snd_sfx_init` / `snd_sfx_shutdown`,
`snd_sfx_play` (copies a resource sample into a DOS buffer and plays it), a two-slot priority queue
(`snd_sfx_queue`, `snd_sfx_flush_queue`). Twin of CODE.1 m1c2d0 (the twin column of the database lists each pair).

**m38210 (XMIDI music, 29 functions).** AIL music driver wrapper with SAMPLE.AD timbres: `snd_music_init`,
`snd_music_play` (load the sequence file and start a song), `snd_music_play_fade` (the usual level music call, 2500 ms
fade-in), `snd_music_fade_out` + `snd_music_wait_fade` + stop, volume / tempo setters and getters. Eight songs per
sequence file are registered on demand (`g_snd_song_handle`). Twin of CODE.1 m1b060.

**m390d0 (video state and draw wrappers, 29 functions).** C wrappers over the unchained-VGA assembler (a39922.asm):
mode set, the two page registers, palette, clip window, rectangle get / put, and the draw calls in four families
(plain / single-colour / colour-remap, each for an image pointer or a resource id, with and without a clip
record from a 4-deep stack). Twin of CODE.1 m164b0. `rng_seed_from_ticks` (srand wrapper) is the odd one.

## Facts found that fix names later (members and constants)

Coordinates. In all of these modules the first coordinate is the row along the 400-line axis and the second the
column along the 320 axis (`g_gfx_rows` = 200 or 400, `g_gfx_cols` = 320; clip columns are rounded to multiples of
4 because 4 pixels share a byte). The box table makes the layout visible: the 3D window is rows 4..259, columns
0x20..0x11f (256 x 256), the party panel starts at row 0x113 (members at columns 4 / 0x39 left pair, 0xd7 / 0x10c
right pair), the message line is at row 0x106. The sources call them x and y; per 4.2 they should be `row` / `col`.
Struct BOX = {row0, col0, row1, col1}.

Party record (`struct PC`, 0x248):
+0x10 `flags`: 0x8000 gone, 0x4000 dead (alive = flags < 0x4000), mask 0xf240 / 0x7240 = cannot act, 0xc00 = poisoned
or diseased (KEOGHTOM'S OINTMENT cures it); +0x14 race (5 permits spell casting in elven armour: elf?); +0x15 class[3],
+0x20 level[3] (class order = AD&D: 0 fighter, 1 paladin, 2 ranger, 3 cleric, 4 mage, 5 thief, from the weapon and
scroll rules of FUN_000340a8); +0x33 strength (scales throw range, `thrown_item_launch`); +0x40 pack[12],
+0x58..+0x5b other slots, +0x5c / +0x5e hand[2] (inventory index 14, 15), +0x60 body armour (index 16), +0x66 quiver
(index 19); +0x10b `hand_ready_tick[2]` (cooldown, set by `hud_set_hand_cooldown`, 0 = ready); +0x12f
`spell_level_shown`, +0x130 `spell_scroll_top`, +0x131 `caster_bits` (bit0 priest spells, icon index from the value
1..4); +0x132 effect bits with timers at +0x136 + 4*n: n=19 fire resistance (bit 0x80000), 23 giant strength
(0x800000, saved strength at +0x1be), 24 speed (0x1000000), 25 enemy detection (0x2000000).
Durations in ticks: 0x708 (wand), 0x2a30 x 1d4 (potions, 0x2a30 = 10 minutes at 18.2 Hz).

Item record (0x41): +0x2f class byte: 1 container, 2 shield, 3 helm, 4 body armour, 5 ring, 6 amulet / stone,
7 gloves / bracers, 8 cloak / robe, 9 blunt weapon, 10 edged weapon, 11 thrown weapon / rod, 12 key, 13 sling
bullet / stone, 14 scroll, 15 arrow (checked against OBJECTS.DAT names); +0x30 weight (also used as the throw range);
+0x31 container type (index into the 10-byte container table `DAT_00057330`, whose `kind` 3 = sling pouch and the
quiver slot); +0x35 `kind` bits (value 2 = two-handed: blocks the other hand in `member_hand_usable`).
Item ids with logic: 0x10 and 0x5f (elven armour, allow casting), 0x30 composite bow, 0x31 sling, 0x32 lock picks,
0x35 tome of evil artifacts, 0x41 oil, 0x49 rod of rebirth, 0x65 footman's pick, 0x7e..0x86 touch spells (pseudo
items in the hand), 0x89 seed of morninglord, the four relics 0x87 / 0x88 / 0x74 / 0xe9, the five treasures
0x74 / 0x5c / 0x76 / 0x8b / 0x77 (Trimia's catalogue 0x79 starts the ending).

Map object records of the per-column lists (`DAT_0005cd3c[col]`, 10 bytes, terminated by kind 0):
+0 kind (1 door, 2 wall switch, 4 lock, 10 picture), +1 flags int (bit 2 enabled / unlocked, bit 6 busy, low 2 bits
mode 1 = swing, 2 = close only), +5/+4 map position, +6 animation phase 0..8, +7 phase step (1, 0xff, 0), +6 of a
lock = key item id, +2 trigger script id, +9 picture id of kind 10. Draw-list entry (+8 kind: 0 monster, 1 fixture,
2 floor item, 3 skipped; +6 index; +0xe..+0x14 screen box). Counter `DAT_0005cf50` = number of doors moving.

Click ring: 20 records {row, col, flags}, tail / head bytes in front (`DAT_0005a63a`); flags bit 0 = primary
button, bit 1 = secondary, bit 3 = held item (`flags & 8` in `hud_click_member` / `hud_click_hand`).

Story pending events `DAT_0005bf44` set here: 0xf 0x15 0x19 0x1a 0x25 0x29 0x2f 0x35 0x36 0x37 0x38 0x39 0x3a 0x3c
0x3e 0x3f 0x40 0x41 0x6b (messages shown by the main loop; candidates for an enum `STORY_EVENT_*`).

INIT base ids (one int each, `FUN_00026d04`): 0 `g_res_base_hud`, 1 item icons, 2 portraits, 7 textures, 9 / 10 / 11 /
12 / 13 sound bases (ui, monster, world, combat, script), 14 view pictures, 15 dialogue, 16 dialogue sound. Offsets
inside the sound bases used here: world +1 throw, +2 drink, +6 lock opens, +8 bow, +9 lever, +0xe default door.

Constants for later: click-box index 0..20 meanings (0 view, 1..16 four per member: hand 0, spell button, hand 1,
portrait; 17 / 18 the two spell panels, 19 step-mode toggle, 20 centre panel); `SPELL_LIST_LINES` 90 per panel,
6 visible; `CLICK_RING_SIZE` 20; `CLIP_STACK_DEPTH` 4; sound ids `SFX_QUEUE_CHANNELS` 2; music `MUSIC_SONGS_PER_FILE` 8,
`MUSIC_FADE_MS` 0x9c4 = 2500; text ids spell names 0x42 + 10 * level + k (mage), 0x92 + ... (priest), 0x360 + n
document captions, 0x31..0x35 greetings; level flags `solo == 0xff`.

## Suspected original bugs and oddities

1. `FUN_00031f70` (`story_gather_relics_scene`), final frame loop: `if (!FUN_000380e8) FUN_00038110(...)` tests the
   address of the function, not its result (a missing call parentheses): the animation sound is never queued.
2. `FUN_00030e08` (`interact_click_lock`): the pick succeeds when `r != 20 && r >= thief level + 3`; a natural 20
   fails, which looks like it was meant for a natural 1. Also, with no thief in the party the picks still get the
   2 / 20 chance to break.
3. `FUN_00035798` (`story_use_tome_of_evil`): condition tests quest flag 2 twice (`FUN_0002c1dc(2) == 1 &&
   FUN_0002c1dc(2) == 1`); flag 3 is probably meant (the picture marks flags 0..3).
4. `FUN_000382bc` (`snd_music_init`): the failure cleanup frees `DAT_0005eedc[i]` with `i` never assigned instead of
   `[j]` (also noted in the source).
5. `snd_sfx_queue` stores a volume that `snd_sfx_flush_queue` / `snd_sfx_play` never use; when both queue slots hold a
   sound only the more important one plays (the other is dropped). `FUN_00038164` is an empty stub with three
   arguments (a positional sound call whose body is gone).
6. `FUN_00034478` (`member_hand_usable`): `res` is uninitialised when `hand` is neither 0 nor 1.
7. `snd_music_is_active` returns the raw sequence status (4 = finished) for anything but 0 / 2, so it is "nonzero
   when a song is selected", not a boolean of "playing".
8. `DAT_0005ef43`, `DAT_0005ef45`, `DAT_0005ef53`, `DAT_0005ef68` are written once and never read (dead state).
9. `gfx_scroll_*` (FUN_00039264, 00039280, 0003929c, 000392ac), `snd_music_switch`, `snd_music_fade_to_song`,
   `snd_music_release_song`, `snd_music_volume_scaled`, `snd_*_read_block` / `free_block` have no caller: dead code
   kept by the linker.
10. The same 90% volume scaling for driver kind 3 is written inline five times (`FUN_000388fc`, `389e4`, `38ae0`,
    `38f58`) and as the unused function `FUN_0003873c`: probably the original inlined it (-oe).

## Contradictions with docs/REFACTOR.md and the source comments

- `m307e8.c` comment on FUN_00032ce0 / 32d70 / 32d8c calls the ring a "sound-event ring". It is the click ring: the
  entries come from the mouse callbacks (`FUN_00029c80`, `FUN_00029d18`) and are dispatched to world, inventory
  or automap handlers. REFACTOR section 4.6 already sends it to an "engine click queue", which agrees.
- `m307e8.c` describes FUN_00030cf4 as "is monster type k one of the undead kinds". The ten values are key items
  of OBJECTS.DAT (GOLD CHURCH KEY, JADE CAVERN KEY, SAPPHIRE CATACOMB KEY ...) and the argument is the lock byte
  `e[6]` = required key id; it is a key property, not a monster one.
- `m33df0.c` describes FUN_00033fc4 as "weapon that cannot be thrown" and FUN_00034060 without purpose; read with the
  class rules of FUN_000340a8 they are the thief and mage weapon lists (daggers, short / long / broad sword,
  quarterstaff, sling, bow).
- Glossary B.1 puts thrown items under "missile (OBJR, 150)". Here a thrown item is a *floor item* record (the 300
  table) with a "flying" bit (`thrown_item_launch` appends to `B00067618_e7`); only spell projectiles are in the
  150-table (`missile_step`). B.1 should say so, or the thrown item should get its own word.
- Section 2.5 / module_notes list m32e40 as "spell panel and thrown items". It also holds `party_class_level` (a
  party rule), a HUD icon and spell-missile movement; m33df0 as "item use rules" also holds a UI (magnifier,
  document viewer) and five quest effects (`story_*`). m307e8 holds a view function (`view_sprite_screen_box`),
  the click ring and two story scenes. The target split of 4.6 should list these.
- B.3 names `B000755e0`..`B00075610` "camera scalars". From the assembler they are the ray caster's working
  variables (ray position, origin offsets, step components, sine / cosine of the facing), so they belong to the view
  state of 4.5 as renderer-private data, not to the camera.
- B.2 names are unprefixed (`use_hand`, `song_start`, `set_clip`); the prefixed forms above are the section 4.2
  convention. `FUN_00036018` is an item-use function and does not belong to `combat_`.

## Most uncertain

1. The ray caster scratch scalars (`g_ray_*`, `g_view_*`, `g_ray_max_depth`, `g_ray_aux_*`): names are inferred from
   a quick read of a42620.asm only (all `guess`); the owner of that module should rename them.
2. The meaning of the wall hit coordinates: which of the two numbers from `interact_wall_hit_far` is horizontal, and
   so the field order of `g_switch_hit_table` (`u` / `v`); and why a second, near routine (asm FUN_00043808) exists.
3. `lock_key_is_pickable`, `party_member_can_act` (level flag `solo == 0xff`) and `story_gather_relics_scene`: the
   property selecting the ten keys, what a "solo" level is, and what the closing scene shows are not visible.
4. The unnamed state of the video module (`g_gfx_colors`, `g_gfx_planar`, `g_gfx_unknown_182`, `g_gfx_flag68`,
   `g_gfx_page_count`), the four unused scroll helpers, and `DAT_00061e68` (a declaration whose address is passed as
   a 401000-byte DOS buffer size).
5. `member_hand_can_attack` versus `member_hand_usable` (two overlapping hand checks) and the exact class numbering
   (class 5 = thief and class 3 = cleric are derived from the rules, race 5 = elf only from the elven armour).
