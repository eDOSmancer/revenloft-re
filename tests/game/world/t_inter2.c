/* Class 3 unit test, CODE.2: the bigger world-interaction functions of m307e8 (locks, switches, the HUD member / hand
   clicks, dropping floor items, NPC talk / greet, the sprite screen box, pictures, the relic end scene, the sprite and
   view click handlers, the far wall hit test and the click ring), from the unmodified object build/CODE2/cc/M307E8.OBJ
   (docs/REFACTOR.md 5.5, class 3 technique; model: t_inter.c).  The module's own data (click boxes, switch / door / lock
   tables, the level header, party position, fixtures, item table pointer) is real; everything it calls in other modules
   is a driver-side fake that logs its arguments (tests/include/lg.h) and returns scripted values; calls inside the
   module (party_find_thief, floor_item_take, door_try_toggle, story_check_seed_puzzle, ...) run for real.  Every other
   import is a generated stub that fails the test.  Per case: results, the changed state, the ordered call log (long logs
   as count + CRC + first / last call) and "nothing else changed" (CRC of the stub data, the module's data and bss and the
   driver's buffers, except the write set).  The item table g_item_types points one record into a driver buffer, so
   record -1 is a known guard record.  view_pick_wall_point (asm) is a fake.  sky_hourly_update is a fake that wraps the
   hour at 24 as the real one does (sky.c), so the relic scene's time loop ends.

   Arms per function and the cases that take them
   interact_click_lock: not locked (lock.notlocked); per wall texture 0x15b / 0x182 / 0x18b / listed (0x14b, 0x1dd) /
     not listed (0x100, 0x14a, 0x1de): row below / above, column below / above the keyhole area, inside (lock.area: 16
     points per texture at the boundaries); inside: tools held -> type not pickable (0x3f) / no thief (roll <= 2: 0x41
     tools broken, else 0x40) / thief: roll 20, roll < level + 3, roll >= level + 3 (opened), failure with second roll
     <= 2 or not; thief in class slot 0 / 1 / 2; other item held -> key fits (opened) / not (0x3e); nothing held -> 1.
   interact_click_switch: disabled; table entry found as id or id + 1 (sw.grid, sw.entry), row / column outside the
     rectangle on each side, inside; every table entry; wall type in the sound table (each of the 17) or not (default 3);
     position bits flipped (0..3); no entry: see findings (sw.overrun).
   hud_click_member: spell panel 0 / 1 open over the member (members 0..3); flags 8 with nothing held; arrow -> quiver
     with a free slot (0, 1, 2) / full / no quiver; bullet -> pouch in hand 0 / hand 1 / hand 0 a non-pouch container /
     hands not containers / empty hands / pouch full; other items -> first free pack slot (0, 5, 11) / pack full
     (message); flags 1: member present (inventory_loop) / gone; flags 9 (8 wins); flags 0.
   hud_click_hand: member gone (flags 8, 1); flags 8: hand item 0x7d / 0x7e / 0x86 / 0x87 (fixed range); held class
     helm / armour / cloak / amulet / gloves / ring (refused), shield / edged / container (swapped); hand 0 / 1; hand 1
     with an open container record / without; held container (record filled) / not; held -1 (reads guard record -1:
     class 0 swaps: the hand item is picked up, class 4 refuses); members 0..3 (panel x); flags 1: cannot act / hand not
     usable / used; flags 0.
   floor_item_drop: thrown / not; angle wraps below 0 and at 360 (screen columns 0 .. 0x200, facings 0 / 5 / 355 / 359);
     stepping mode on / off; landing spot blocked (back to the origin) / free; list full (300: oldest dropped) / not;
     redraw 0 / 1; identified 0 / 1; puzzle marker 0x89 (seed puzzle re-checked on level 16: not solved / solved) / not;
     stale fields of the reused record (the record bytes of every drop case).
   interact_talk_npc: kind != 0; not a talk target; type 0x52 (encounter 0x25); other types (type - 0x22).
   interact_greet_npc: kind != 0; not a bystander; each of 0x48 0x49 0x4a 0x4d 0x4f; a bystander type not in the switch.
   view_sprite_screen_box: level below / at / above min_scale (box.sweep: distances 31992 .. 33016, min 0 / 0x1e / 0x39,
     five sprite headers incl. negative offsets), scale 0 -> 4 (level 0), bottom clipped at 0x104 / not.
   ui_show_picture: picture 4 (caption) / others; 256 x 256 (view frame) / not; x and y clamped at 0 / not; the three
     wait loops with scripted buttons and keys.
   fixture_show_picture: 0x52 0x71 0x6e (quest 0x53) 0x91, another type.
   story_gather_relics_scene: column > 0x17 (turn to 90: already 90, snap 85..95 (87), 90 < f < 270 down (200), f >= 270
     snap (270, 300), f <= 80 up (40), 81..84 snap (82)) / <= 0x17 (turn to 270: already, snap 265..275 (265 266 272 273),
     f < 90 -> 275 (0), f > 270 down (300), 90..264 up (100); column == 0x17 (no step) / below (steps up)); the row phase
     always starts at 90 or 270: row > 7 (up from 90, down from 270; steps down to 7) / row <= 7 (down by 10 to 0 from 90
     and 270; row == 7 no step / below steps up); final turn to 213 from 180 (up) and from 0 (down through 360); hour 2 /
     0 / 1 / 5 / 23 (the time loop); the 22 frames with level_enter at frame 0x14 and the three party_remove_item.
   interact_click_sprites: empty list; missile skipped; fixture not clickable skipped / clickable (picture shown);
     too small skipped; click outside the box on each side; floor item with button (taken, message, " +N" when
     identified and enchanted, not when unidentified / not enchanted) / without button (passes through); the relic set
     (each of 0x87 0x88 0x74 0xe9 completing it -> scene; one missing -> none); 0x61 / 0x62 with quest 0x8f clear / set;
     monster talk target / bystander with button (their result returned) and without (falls through); not hostile;
     absent; too far to attack; attack (hand usable and can attack) / hand not usable / cannot attack / no button;
     unknown kind 4; front-to-back order; a missing draw order (see findings); both pages.
   interact_wall_hit_far: texture row found (click_v sweep, sizes 0x2d .. 0x200) / not found (output not written);
     columns, cells, map widths.
   interact_click: every box 0..20 and none; box 0: other button (next hand, then walk), item held and x > 0xbc (drop,
     then walk), sprite took it, wall too small (miss), far / near wall test, no object / tex_col < 0 (miss), door
     toggled / not, switch hit / not, lock taken / not, picture (then walk), other object kind (miss); miss with item held
     (thrown) / without (walk); boxes 17 / 18 with the panel open / closed.
   ui_click_push: screens 0 1 4 accepted, 2 3 5 dropped; ring full (19 entries) drops; values truncated to short.
   ui_click_flush: tail = head, request and busy flags cleared.
   ui_click_dispatch: empty ring (one poll); screens 0 (interact_click: boxes 4 and 20) / 1 / 4 / 2 (consumed, no
     handler); a handler that queues a new click (handled in the same call); events across the ring end (18, 19, 0).

   Arms not reached: interact_click_switch's two "== 0xffffffff" terminator tests (the word is zero-extended, never
   equal: see findings).  story_gather_relics_scene: dead tests - "f < 0x5a" inside 0x5a < f < 0x10e, "f >= 0x168" after
   f += 10 with f <= 0x50, "f > 0x109" inside 0x5a <= f <= 0x109, "f < 0" after f -= 10 with f > 0x10e, "f < 0xb4" inside
   f > 0xb4, and the f <= 0 arm (f > 0x159 / f >= 0x168) inside 5 <= f <= 0x163; not reachable because the row phase
   starts at 90 or 270 (multiples of 10 from 180 / 0): the row > 7 snaps (175..185, 171..174) and the row <= 7 snaps
   (f < 5, f > 355, 5..9).  The 22-frame loop's sound (snd_sfx_is_playing is tested as an address, never null).
   interact_click: a far wall test that finds no texture row leaves tex_row uninitialised (stack garbage): not used in a
   case (layout dependent), interact_wall_hit_far's not-found arm is covered directly.

   Findings (candidate original bugs, characterised as found)
   - interact_click_switch: the table scan ends only on a match: the end test compares the zero-extended word with
     0xffffffff and is never true, so a texture that is no switch scans past the table (the -1 terminator entry matches
     textures 0xfffe / 0xffff; the following door sound table supplies entries: texture 0x195 hits at row 0, column 0x0e ..
     0x20); the post-loop "not found" test is dead too.
   - interact_click_lock / thief: the pick succeeds when the d20 roll is >= thief level + 3 (higher level is harder).
   - hud_click_hand with flags 8 and nothing held reads the class of item record -1 (the bytes before the item table).
   - interact_click_sprites: a draw order with no entry selects entry index `count` (one past the list); a sprite whose
     box starts left of column 0 (negative left, compared unsigned) can never be clicked; a floor item clicked without
     the main button falls through to the sprites behind it.
   - interact_click_sprites / greet: a bystander type outside greet's switch returns 0 for the click (the click then goes
     to the wall / walk handling).
   - interact_click: the other button and the drop with x > 0xbc still make the party walk; the walk target is (x, y)
     unchanged there but (x, y - 0x20) after the sprite / wall path; a picture object also walks after the picture.
   - floor_item_drop: with the list full (300) the oldest entry is dropped and the new one written at 299, but the count
     is incremented from 300 to 301 (drop k=12): the next drop writes record 301, past the 300-entry table.
   - floor_item_drop: the reused record keeps its bytes +8..+0xb, +0x10..+0x13 and the unset bits of +0x14.
   - view_sprite_screen_box: the header offsets are scaled as unsigned short: negative left / top offsets (header 1)
     give boxes tens of thousands of pixels off; large headers (header 4) overflow the 16-bit box fields.
   - story_gather_relics_scene: facing >= 270 with column > 0x17 snaps straight to 90; facing < 90 with column <= 0x17
     snaps to 275; the time loop has no wrap of its own (relies on sky_hourly_update's % 24).
   covers: interact_click_lock interact_click_switch hud_click_member hud_click_hand floor_item_drop interact_talk_npc interact_greet_npc view_sprite_screen_box ui_show_picture fixture_show_picture story_gather_relics_scene interact_click_sprites interact_wall_hit_far interact_click ui_click_push ui_click_flush ui_click_dispatch */
/* branch-review: interact_click_switch CODE2 (4.G3)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt (sw.disabled; sw.grid: 4 x 4 clicks around the
 *   rectangle of entry 0, one digit per click; sw.entry k: the centre of every table entry, with a wall type per k; sw.overrun: no switch
 *   texture, B139 / B900)
 *   if#1    !sw->enabled: taken sw.disabled; not taken sw.grid
 *   loop#1  the scan of g_switch_hit_table: left at the matching entry sw.grid (entry 0) sw.entry (k=16: sixteen entries passed);
 *           unreached: the end test `!= 0xffffffff` - B139, the zero-extended word never equals it: the scan ends only on a match (sw.overrun)
 *   if#2    wall_tex == entry_tex || wall_tex == entry_tex + 1: the first sw.grid (tex=64); the second sw.grid (tex=65); neither sw.entry (the entries ahead of k)
 *   if#3    tex_row < v0: taken sw.grid (row 0x19: the first four digits 0); not taken sw.grid (row 0x1a)
 *   if#4    v1 < tex_row: taken sw.grid (row 0x26: the last four digits 0); not taken sw.grid (row 0x25)
 *   if#5    tex_col < u0: taken sw.grid (column 0x1b: the first digit of a row 0); not taken sw.grid (column 0x1c)
 *   if#6    u1 >= tex_col: taken (the hit) sw.grid (columns 0x1c, 0x27: 1); not taken sw.grid (column 0x28: 0)
 *   if#7    the entry after the scan == 0xffffffff: not taken sw.grid sw.entry; unreached: taken - B139, as loop#1 (never equal)
 *   loop#2  the scan of g_switch_sound_table: early exit sw.entry (k=10: sound 304, k=13: 305); exit at the bound sw.entry (k=17 walltype=99: the default 303)
 *   if#8    the entry's wall type == wall_type: taken sw.entry (k=10); not taken sw.entry (k=17)
 *   if#9    j != SWITCH_SOUND_ENTRIES: taken sw.entry (k=10: the table's sound); not taken sw.entry (k=17)
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 */
/* branch-review: hud_click_member CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt (member k=.. as in the table mc)
 *   if#1    spell panel member / 2 open: taken member (k=0, 1: panel 0; k=2, 3: panel 1); not taken member (k=4: member 2, only panel 0 open)
 *   if#2    flags & 8: taken member (k=5..24); not taken member (k=25..28)
 *   if#3    held == -1: taken member (k=5); not taken member (k=6)
 *   if#4    held class ARROW: taken member (k=6..12); not taken member (k=13: bullet)
 *   if#5    quiver item != -1: taken member (k=7); not taken member (k=6: no quiver -> pack)
 *   loop#1  quiver slots: early exit member (k=7: slot 0; k=8: 1; k=9: 2); exit at the bound member (k=10, 11: full)
 *   if#6    quiver slot == -1: taken member (k=7); not taken member (k=8: slot 0 filled)
 *   if#7    held class BULLET: taken member (k=13..20); not taken member (k=21: sword)
 *   if#8    hand 0 item != -1: taken member (k=13); not taken member (k=15)
 *   if#9    hand 0 a container && its kind 3: both member (k=13: pouch); container of another kind member (k=16: bag); no container member (k=17: sword)
 *   if#10   hand_item == -1 (try hand 1): taken member (k=15, 16, 17); not taken member (k=13)
 *   if#11   hand 1 item != -1: taken member (k=15); not taken member (k=18)
 *   if#12   hand 1 a container && kind 3: both member (k=15, 16); no container member (k=17: shield)
 *   if#13   a pouch found: taken member (k=13, 15); not taken member (k=17, 18, 20)
 *   loop#2  pouch slots: early exit member (k=13: slot 0; k=14: slot 1); exit at the bound member (k=19: full)
 *   if#14   pouch slot == -1: taken member (k=13); not taken member (k=14: slot 0 filled)
 *   if#15   needs_pack_slot: taken member (k=6, 10, 17, 21); not taken member (k=7, 13)
 *   loop#3  pack slots 0..11: early exit member (k=6: slot 0; k=10, 21: 5; k=22: 11); exit at the bound member (k=11, 23: full)
 *   if#16   pack slot == -1: taken member (k=6); not taken member (k=10: slots 0..4 used)
 *   if#17   k == PACK_SLOTS: taken member (k=11, 23: "NOT ENOUGH SPACE"); not taken member (k=6)
 *   if#18   flags & 1: taken member (k=25, 26, 27); not taken member (k=28: flags 0)
 *   if#19   member not gone: taken member (k=25, 27: inventory_loop); not taken member (k=26: status 0x8000)
 *   mutate-branches: 25 of 25 killed (CONFIG=reference)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 26 of 26 killed (CONFIG=modular)
 *   cond#1  panel == 0 ? g_spellpanel_open : g_spellpanel_open_1 (4.G3: the text as 4.S7 left it; the test of if#1): panel 0 member (k=0, 1); panel 1 member (k=2, 3)
 *   4.A1: pnt->cursor.held_item, pnt->cursor.held_identified: members of g_pointer (include/c2state.h; the
 *         original's g_held_item, g_held_item_flag), no -oa memory nodes: other registers and addressing; the text
 *         is otherwise as the earlier lanes left it, the branches are those above (rule 2a)
 *   mutate-branches: 26 of 26 killed (CONFIG=modular)
 *   4.A1: (the second change) pnl->spellpanel_open[panel]: member of g_panels (include/c2state.h; the original's
 *         g_spellpanel_open, _1), no -oa memory node: other registers and addressing; the text is otherwise as the
 *         first change left it, the branches are those above (rule 2a)
 *   mutate-branches: 26 of 26 killed (CONFIG=modular; the code after the first 4.A1 change)
 */
/* branch-review: hud_click_hand CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt (hand k=.. as in the table hc)
 *   if#1    member gone: taken hand (k=0: flags 8; k=1: flags 1); not taken hand (k=2)
 *   if#2    flags & 8: taken hand (k=2..19); not taken hand (k=20..24)
 *   if#3    0x7e <= hand item <= 0x86: below hand (k=2: 0x7d swapped); low end hand (k=3: 0x7e); high end hand (k=4: 0x86); above hand (k=5: 0x87 swapped); empty hand (-1, unsigned) hand (k=6)
 *   if#4    held class helm / armour / cloak / amulet / gloves / ring: hand (k=6: helm; k=7: armour; k=8: cloak; k=9: amulet; k=10: gloves; k=11: ring); none hand (k=12: shield; k=17: guard class 0); guard record class 4 hand (k=18)
 *   if#5    hand == 1: taken hand (k=13, 14, 15, 16); not taken hand (k=12)
 *   if#6    open container record of the member != -1: taken hand (k=13, 15: cleared); not taken hand (k=14, 16)
 *   if#7    held class CONTAINER: taken hand (k=14: pouch, k=15: bag: record filled); not taken hand (k=13, 16)
 *   if#8    flags & 1: taken hand (k=20..23); not taken hand (k=24: flags 0)
 *   if#9    can act && member_hand_usable: both hand (k=23: item_use_hand); cannot act hand (k=20: 0x40; k=21: 0x1000); not usable hand (k=22)
 *   unreached: the class of item record -1 with nothing held is read (B140): pinned by the guard record, not a branch
 *   mutate-branches: 16 of 16 killed (CONFIG=reference)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 16 of 16 killed (CONFIG=modular)
 *   4.A1: pnt->cursor.held_item, pnt->cursor.held_identified: members of g_pointer (include/c2state.h; the
 *         original's g_held_item, g_held_item_flag), no -oa memory nodes: other registers and addressing; the text
 *         is otherwise as the earlier lanes left it, the branches are those above (rule 2a)
 *   mutate-branches: 16 of 16 killed (CONFIG=modular)
 */
/* branch-review: floor_item_drop CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt (drop k=.. as in the table dc)
 *   if#1    thrown: taken drop (k=1..8); not taken drop (k=0, 9, 13)
 *   if#2    angle < 0: taken drop (k=3: 307; k=4; k=6: 248; k=7); not taken drop (k=1: 90)
 *   if#3    angle >= 360: taken drop (k=5: 412 -> 52); not taken drop (k=1)
 *   if#4    stepping mode: taken drop (k=8, 9, 11: centred); not taken drop (k=1)
 *   if#5    move_can_stand_at == 0: taken drop (k=10, 11: back to the origin); not taken drop (k=1)
 *   if#6    count == FLOOR_ITEM_MAX: taken drop (k=12: oldest dropped, written at 299, count 301 - B144); not taken drop (k=13: 299)
 *   if#7    redraw: taken drop (k=1: cursor_set_held_item(-1,0)); not taken drop (k=0, 3)
 *   if#8    item_type == ITEM_PUZZLE_MARKER: taken drop (k=14: not solved; k=15: solved); not taken drop (k=0)
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 *   4.A1d: g_party_facing is a member of g_vars (gvr->party_facing, include/c2state.h; the angle of the throw from the
 *          screen column): no -oa memory node, other registers; the text is otherwise as lane 4.S7
 *          left it (with lane 4.G3's gw->party_x / _y), if#1 .. if#8 above with the same cases (rule 2a)
 *   mutate-branches: 8 of 8 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.A1d change)
 */
/* branch-review: interact_talk_npc CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt
 *   if#1    kind == 0 && talk target: both talk (type=52 kind=0, type=43 kind=0); kind != 0 talk (type=52 kind=1); not a target talk (type=48 kind=0)
 *   if#2    type == 0x52: taken talk (type=52 kind=0: encounter 0x25); not taken talk (type=43 kind=0: 0x21; type=10: -18)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: interact_greet_npc CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt
 *   if#1    kind == 0 && bystander: both greet (type=48 kind=0); kind != 0 greet (type=48 kind=1); not a bystander greet (type=52 kind=0)
 *   case#1  0x48: greet (type=48 kind=0: remark 0x34)
 *   case#2  0x49: greet (type=49 kind=0: 0x33)
 *   case#3  0x4a: greet (type=4a kind=0: 0x31)
 *   case#4  0x4d: greet (type=4d kind=0: 0x32)
 *   case#5  0x4f: greet (type=4f kind=0: 0x35); no label greet (type=4b kind=0: a bystander outside the switch returns 0, B142)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: view_sprite_screen_box CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt
 *   if#1    level >= min_scale: taken box (h=0 min=0 dist=32000; h=0 min=1e dist=32248) box.sweep; not taken box (h=0 min=1e dist=31992 .. 32120: box untouched)
 *   if#2    scale == 0: taken box (h=0 min=0 dist=32000: level 0 -> scale 4); not taken box (h=0 min=0 dist=32008)
 *   if#3    height + top > 0x104: taken box (h=1, 2, 4 min=0 dist=33016: bottom 260); not taken box (h=0 min=0 dist=33016: bottom 219)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: ui_show_picture CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt
 *   if#1    x < 0: taken picture (id=3: 400 wide; id=5: 300 wide); not taken picture (id=1)
 *   if#2    y < 0: taken picture (id=3; id=6: 480 high); not taken picture (id=1)
 *   if#3    picture_id == 4: taken picture (id=4: caption 0x36f); not taken picture (id=1)
 *   if#4    width 0x100 && height 0x100: both picture (id=2: view frame); width only picture (id=0: 256 x 128); neither picture (id=1)
 *   loop#1  while buttons: none picture (script=0: mouse(0) at once); held picture (script=1, 3: mouse(1) first)
 *   loop#2  while no button && no key: ends on a key picture (script=0: key(1)); ends on a button picture (script=3: mouse(1)); waits picture (script=2: mouse(0) key(0) then mouse(1))
 *   loop#3  while button || key: ends picture (script=0: mouse(0) key(0)); button held picture (script=3); key held picture (script=1)
 *   mutate-branches: 10 of 10 killed (CONFIG=reference)
 *   4.A1: pnt->cursor.held_item, pnt->cursor.held_identified: members of g_pointer (include/c2state.h; the
 *         original's g_held_item, g_held_item_flag), no -oa memory nodes: other registers and addressing; the text
 *         is otherwise as the earlier lanes left it, the branches are those above (rule 2a)
 *   mutate-branches: 10 of 10 killed (CONFIG=modular)
 */
/* branch-review: story_gather_relics_scene CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt (scene k=.. as in the table sc; the
 *           paths are in the call logs: world_step_and_render logs facing, column and row of every frame)
 *   if#1    column > 0x17: taken scene (k=0..5, 12, 13); not taken scene (k=6..11, 14..16)
 *   loop#1  for (;;) turn to 90: break scene (k=0 at once; k=1..5, 12 after turning)
 *   if#2    facing == 90: taken scene (k=0, 13); not taken scene (k=1: 87)
 *   if#3    85 <= facing <= 95: snap scene (k=1: 87); below scene (k=4: 40); above scene (k=2: 200)
 *   if#4    90 < facing < 270: taken scene (k=2: 200 down by 10); below scene (k=4: 40); at or above 270 scene (k=3: 300; k=12: 270)
 *   if#5    facing < 90 (inside 90 < f < 270): unreached: dead test, the enclosing condition excludes it
 *   if#6    facing > 80: snap to 90 scene (k=5: 82; k=3: 300 and k=12: 270 snap straight to 90); not taken scene (k=4: 40 up by 10)
 *   if#7    facing >= 360 after += 10: unreached: dead, the facing was <= 80
 *   loop#2  while column != 0x17: steps down scene (k=0: from 0x20; k=2: one step from 0x18)
 *   loop#3  for (;;) turn to 270: break scene (k=6, 16 at once; k=7..11, 14, 15 after turning)
 *   if#8    facing == 270: taken scene (k=6, 16); not taken scene (k=7: 265)
 *   if#9    265 <= facing <= 275: snap scene (k=7: 265; k=11: 266; k=14: 273; k=15: 272); below scene (k=10: 100); above scene (k=9: 300)
 *   if#10   facing > 270 || facing < 90: above scene (k=9: 300); below 90 scene (k=8: 0); neither scene (k=10: 100 up by 10)
 *   if#11   facing < 270 (inside): taken scene (k=8: 0 -> 275, then snapped); not taken scene (k=9: down by 10)
 *   if#12   facing < 0 after -= 10: unreached: dead, the facing was > 270
 *   if#13   facing > 265 (inside 90 <= f <= 264): unreached: dead taken arm (the snap range took it); not taken scene (k=10)
 *   loop#4  while column != 0x17: no step scene (k=6, 11: column 0x17); steps up scene (k=7..10, 14..16)
 *   if#14   row > 7: taken scene (k=0..5, 12..14, 16); not taken scene (k=6..11, 15)
 *   loop#5  for (;;) turn to 180: break scene (k=0: up from 90; k=14, 16: down from 270)
 *   if#15   facing == 180: taken scene (k=0, after the turn); not taken scene (k=0: 90 at entry)
 *   if#16   175 <= facing <= 185: unreached: taken - the phase starts at 90 or 270 and steps by 10 to 180 exactly; not taken scene (k=0)
 *   if#17   facing > 180: taken scene (k=14, 16: from 270); not taken scene (k=0: from 90)
 *   if#18   facing < 180 (inside facing > 180): unreached: dead test
 *   if#19   facing > 170: unreached: taken - 171..179 is never reached from 90 by steps of 10; not taken scene (k=0)
 *   loop#6  while row != 7: steps down scene (k=0: from 0x10; k=13: one step from 8)
 *   loop#7  for (;;) turn to 0: break scene (k=6..11, 15, all from 270)
 *   if#20   facing == 0: taken scene (k=6, after the turn); not taken scene (k=6: 270 at entry)
 *   if#21   5 <= facing <= 355: taken scene (k=6: 270 .. 10); unreached: not taken - below 5 / above 355 is never reached (steps of 10 from 270)
 *   if#22   facing > 0: taken scene (k=6); unreached: not taken - impossible inside 5..355
 *   if#23   facing < 10: unreached: dead, 10 steps to 0 exactly
 *   if#24   facing > 345: unreached: dead arm (facing <= 0)
 *   if#25   facing >= 360: unreached: dead arm
 *   loop#8  while row != 7: no step scene (k=6, 7: row 7); steps up scene (k=8..11, 15)
 *   loop#9  for (;;) turn to 213: break scene (all, after the turn)
 *   if#26   facing == 213: taken scene (all, after the turn); not taken scene (k=0: 180 at entry)
 *   if#27   facing < 210 || facing > 220: below scene (k=0: 180); above scene (k=6: 350 down from 0); unreached: neither - 210..220 at the top of the loop is only 213 (the break)
 *   if#28   180 <= facing < 213: taken scene (k=0: 180, 190, 200); not taken scene (k=6: 0)
 *   if#29   facing < 210 after += 10: taken scene (k=0: 190, 200: next frame); not taken scene (k=0: 210, snapped to 213)
 *   if#30   facing < 0 after -= 10: taken scene (k=6: 0 -> 350); not taken scene (k=6: 340)
 *   if#31   facing > 220: taken scene (k=6: 350 .. 230: next frame); not taken scene (k=6: 220, snapped to 213)
 *   loop#10 while hour != 2: no iteration scene (k=0: hour 2); iterations scene (k=2: from 0; k=3: from 5 through 23 / 0; k=9: 1; k=15: 23)
 *   loop#11 for i < 0x16: exit at the bound scene (all: 22 frames)
 *   if#32   !snd_sfx_is_playing: not taken scene (all); unreached: taken - the address of a function is never null (B082)
 *   if#33   i == 0x14: taken scene (all: level_enter at frame 20); not taken scene (all: the other 21 frames)
 *   mutate-branches: 45 of 47 killed (CONFIG=reference); survivors: +0x26a jle (if#24: the dead f <= 0 arm inside 5..355, unreachable), +0x27f jl (if#25: the same dead arm)
 *   4.A1d: g_party_facing is a member of g_vars (gvr->party_facing, include/c2state.h; the party's turns towards 90, 270,
 *          180, 0 and 213 degrees): no -oa memory node, the facing is loaded and stored through other
 *          registers; the text is otherwise as lane 4.S7 left it (with the members of the later state lanes), the
 *          loops and branches are those above with the same cases (rule 2a)
 *   mutate-branches: 45 of 47 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.A1d
 *          change); survivors: +0x28a jle (if#24: the dead f <= 0 arm inside 5..355, unreachable), +0x29f jl (if#25:
 *          the same dead arm) - the two survivors of the reference at their modular offsets
 *   4.X1: today's code (the record carries its code key since lane 4.X1, phase4-rules section 2 step 4; run again on
 *          the build of 2026-12-01): mutate-branches: 45 of 47 killed (CONFIG=modular); survivors: +0x328 jle
 *          (if#24: the dead f <= 0 arm inside 5..355, unreachable), +0x343 jl (if#25: the same dead arm) - the two
 *          survivors above at today's offsets, checked in the object (cmp facing, 0x159 / jle; cmp facing, 0x168 /
 *          jl)
 */
/* branch-review: interact_click_sprites CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt
 *   loop#1  rank from count - 1 down to 0: exit at the bound sprites.empty sprites.floor (nobutton: all ranks passed); returned early sprites.floor (front=idx3)
 *   loop#2  k < count (find the entry of the rank): early exit sprites.floor (front=idx3); exit at the bound sprites.ordergap (rank 1 has no entry: entry `count`, B141)
 *   if#1    order == rank: taken sprites.floor (front=idx3); not taken sprites.skip (entry 0 has order 0, rank 3)
 *   if#2    kind == MISSILE: taken sprites.skip; not taken sprites.floor
 *   if#3    kind == FIXTURE && not clickable: both sprites.skip (fixture 0x77); fixture clickable sprites.fixture (type=10); not a fixture sprites.floor
 *   if#4    !view_sprite_screen_box: taken sprites.toosmall; not taken sprites.minscale
 *   if#5    outside the box: top > x sprites.edge (x=63); bottom < x sprites.edge (x=177); left > y sprites.edge (y=43) sprites.leftedge; right < y sprites.edge (y=157); inside sprites.edge (x=64, 176, y=44, 156)
 *   if#6    kind == FLOOR_ITEM && main button: both sprites.floor (front=idx3); no button sprites.floor (nobutton); not a floor item sprites.monster (type=44 fl=1)
 *   if#7    identified && enchanted: both sprites.floor (front=idx3: " +3") sprites.floor3 (" +123"); unidentified sprites.floor (unident); not enchanted sprites.floor (plain ident)
 *   if#8    the relic set: 0x87 completes sprites.relic (item=87 has=3); 0x88 sprites.relic (item=88 has=3); 0x74 sprites.relic (item=74 has=3); 0xe9 sprites.relic (item=e9 has=3); one missing sprites.relic (item=87 has=2); no relic sprites.floor
 *   if#9    !quest 0x8f && 0x61 <= item <= 0x62 && has 0x35: all sprites.piece (item=61 q8f=0; item=62 q8f=0); flag set sprites.piece (q8f=1); item 0x63 sprites.piece (item=63); below sprites.floor (0x12); no item 0x35 sprites.piece0 (event stays 0: floor_item_take's own 0xf needs 0x35 too)
 *   if#10   kind == MONSTER: taken sprites.monster; not taken sprites.fixture
 *   if#11   talk target && main button: both sprites.monster (type=44 fl=1); no button sprites.monster (type=44 fl=2); not a target sprites.monster (type=45)
 *   if#12   bystander && main button: both sprites.monster (type=45 fl=1: 0 returned; type=48 fl=1); no button sprites.monster (type=48 fl=0); not sprites.monster (type=46)
 *   if#13   !hostile: taken sprites.monster (type=46, type=48 fl=0: behind it the floor item); not taken sprites.monster (type=41)
 *   if#14   absent: taken sprites.monster (absent=1); not taken sprites.monster (absent=0)
 *   if#15   scale level < ATTACK_MIN_SCALE: taken sprites.monster (level=56); not taken sprites.monster (level=57)
 *   if#16   main button && usable && can attack: all sprites.monster (level=57: item_use_hand); not usable sprites.monster (usable=0); cannot attack sprites.monster (attack=0); no button sprites.monster (type=43 fl=2)
 *   if#17   kind == FIXTURE: taken sprites.fixture (type=52: picture); not taken sprites.skip (kind 4 passed over)
 *   mutate-branches: 56 of 56 killed (CONFIG=reference)
 *   cases added: sprites.floor3 (the inline copy of the enchantment text: 3 digits decide its two loop jumps), sprites.piece0 (4.S7)
 *   4.V6: rerun on the reference after the driver's B900 guard (lane 4.V5): +0x1ac jne (the second jump of the inline
 *         copy of " +" in if#7's text) survived - the text buffer is zero behind the name in sprites.floor3; case
 *         sprites.floor3x (the buffer full of 'x' behind the name) kills it
 *   cases added: sprites.floor3x (4.V6)
 *   mutate-branches: 56 of 56 killed (CONFIG=reference, lane 4.V6)
 */
/* branch-review: interact_wall_hit_far CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt
 *   loop#1  k < 0x80: early return wallfar (size=2d v=2: row 0) wallfar.sweep; exit at the bound wallfar.sweep (found < cases: clicks below the wall, row not written)
 *   if#1    click_v < the lower edge of row k: taken wallfar (row found); not taken wallfar.sweep (the rows above the click)
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 */
/* branch-review: interact_click CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt
 *   loop#1  box scan until x0 == -1: early exit click.box click.view; exit at the terminator click.none
 *   if#1    inside box i: x >= x0 && x <= x1 && y >= y0 && y <= y1: inside click.box; x < x0 click.none (0,0); x > x1, y outside click.none (0x190,0x150) click.box (other boxes before the hit)
 *   case#1  0 (the 3D view): click.view
 *   if#2    fl & 2: taken click.view (other-button); not taken click.view (no wall)
 *   if#3    held != -1 && x > 0xbc: both click.view (held x>bc); x = 0xbc click.view (held x=bc); nothing held click.view (no wall)
 *   if#4    !interact_click_sprites: taken click.view (no wall); not taken click.view (sprite)
 *   if#5    wall size >= 0x2d: taken click.view (far, near); not taken click.view (wall 0x2c)
 *   if#6    wall size >= tile count: taken click.view (far); not taken click.view (near)
 *   if#7    object && tex_col >= 0: both click.view (far door ok); no object click.view (far no object; near k=2); tex_col < 0 click.view (near k=1)
 *   case#2  MAP_OBJECT_DOOR: click.view (far door ok / blocked)
 *   if#8    door_try_toggle: taken click.view (far door ok); not taken click.view (far door blocked: walks)
 *   case#3  MAP_OBJECT_SWITCH: click.view (far switch / switch miss)
 *   if#9    interact_click_switch: taken click.view (far switch); not taken click.view (far switch miss)
 *   case#4  MAP_OBJECT_LOCK: click.view (far lock / lock miss)
 *   if#10   interact_click_lock: taken click.view (far lock); not taken click.view (far lock miss)
 *   case#5  MAP_OBJECT_PICTURE: click.view (far picture)
 *   case#6  default (other object kind): click.view (far kind 3)
 *   if#11   miss && held != -1: both click.view (far kind 3; wall 0x2c; held x=bc); miss without item click.view (far no object); no miss click.view (near k=3: switch with item held)
 *   if#12   walk_click: taken click.view (no wall; other-button; held x>bc; far picture); not taken click.view (sprite; far door ok)
 *   case#23 17: click.box (17)
 *   if#13   left panel open: taken click.box (17 panels=1); not taken click.box (17 panels=0)
 *   case#24 18: click.box (18)
 *   if#14   right panel open: taken click.box (18 panels=1); not taken click.box (18 panels=0)
 *   case#25 19: click.box (19: on; 19 step on->off)
 *   case#26 20: click.box (20: walk)
 *   case#7  1 (hand 0 of member 0): click.box (1)
 *   case#8  5 (hand 0 of member 1): click.box (5)
 *   case#9  9 (hand 0 of member 2): click.box (9)
 *   case#10 13 (hand 0 of member 3): click.box (13)
 *   case#11 2 (spell panel toggle 0): click.box (2)
 *   case#12 6: click.box (6)
 *   case#13 10: click.box (10)
 *   case#14 14: click.box (14)
 *   case#15 3 (hand 1 of member 0): click.box (3)
 *   case#16 7: click.box (7)
 *   case#17 11: click.box (11)
 *   case#18 15: click.box (15)
 *   case#19 4 (member panel 0, flags 9: nothing held): click.box (4)
 *   case#20 8 (member panel 1: inventory_loop): click.box (8)
 *   case#21 12: click.box (12)
 *   case#22 16: click.box (16)
 *   unreached: a far wall test that finds no texture row leaves tex_row unassigned (B143) - not probed, kept unassigned
 *   mutate-branches: 23 of 23 killed (CONFIG=reference)
 */
/* branch-review: ui_click_dispatch CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter2.txt
 *   loop#1  do ... while (more): one pass dispatch (s=5, 6: empty ring, one poll); several dispatch (s=0: three clicks, then empty); a click queued by a handler dispatch (s=4)
 *   if#1    tail != head: taken dispatch (s=0); not taken dispatch (s=5)
 *   case#1  UI_SCREEN_VIEW: dispatch (s=3: interact_click on boxes 4 and 20)
 *   case#2  UI_SCREEN_INVENTORY: dispatch (s=0, 4)
 *   case#3  UI_SCREEN_AUTOMAP: dispatch (s=1); no label dispatch (s=2: screen 2, consumed without a handler)
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   4.A1: the four shorts g_cursor_save_rects .. _3 become the first rectangle of g_pointer (pnt->save_rects[0].x,
 *         .y, .w, .h; include/c2state.h): no -oa memory nodes, another register for the -1; the text is otherwise
 *         that of tag phase3 and the branches are those above (the function's first list entry, on lane 4.S7's block)
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "lg.h"
#include "records.h"
#include "world.h"
#include "codes.h"

/* ---- functions under test */
extern int interact_click_lock(int tex_row, int tex_col, int wall_tex, unsigned char *lock);
extern int interact_click_switch(int tex_row, int tex_col, unsigned wall_tex, unsigned char *sw);
extern void hud_click_member(int member, int x, int y, int flags), hud_click_hand(int member, int hand, int flags);
extern void floor_item_drop(int screen_col, int item, int ident, int ocol, int orow, int thrown, int redraw);
extern int interact_talk_npc(int monster, int kind), interact_greet_npc(int monster, int kind);
struct sent { unsigned short col, dist, sprite; short index, kind, order, unk_c, top, bottom, left, right; };
extern int view_sprite_screen_box(struct sent *e, int min_scale);
extern void ui_show_picture(int id), fixture_show_picture(int type), story_gather_relics_scene(void);
extern int interact_click_sprites(int x, int y, int fl);
extern void interact_wall_hit_far(int size, int click_v, int column, int *wt, int *tc, int *tr, int *cc, int *cr);
extern void interact_click(int x, int y, int fl), ui_click_push(int x, int y, int fl), ui_click_flush(void), ui_click_dispatch(void);

/* ---- data (module data / bss, stubs) */
extern struct party_member g_party[4];
extern unsigned char g_monsters[2200];
extern struct placed_object g_floor_items[300], g_fixtures[450];
extern unsigned short g_level_map[128 * 128];
extern short g_held_item; extern unsigned char g_held_item_flag;
extern int g_pending_story_event, g_snd_base_world, g_level, g_party_facing, g_draw_page, g_view_overlay_mode, g_sintab_tile_count;
extern unsigned char g_party_x[4], g_party_y[4];
extern unsigned char g_opt_step_movement, g_ui_screen, g_spellpanel_open[1], g_spellpanel_open_1, g_mouse_toggle_request, g_active_hand;
extern short g_cursor_busy;
extern unsigned char g_doors_moving;
#pragma pack(1)
struct ctype { unsigned char slot_count, b1, b2, b3, kind; P32T(short) slots; char pad; };
#pragma pack()
extern struct ctype g_container_types[62];
extern signed char g_open_container[16];
extern char g_text_buf[177];
extern unsigned g_time_of_day;
extern unsigned char g_cursor_save_rects[2], g_cursor_save_rects_1[2], g_cursor_save_rects_2[2], g_cursor_save_rects_3[2];
extern struct sent g_view_draw_list[800]; extern unsigned short g_view_draw_count[2];
extern struct view_column g_view_columns[256];
extern int g_res_base_hud;
struct cev { short x, y, flags; };
struct cring { unsigned char tail, head; struct cev q[20]; };
extern struct cring g_click_queue;
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];

#define PCOL (*(short *)(g_party_x + 2))
#define PROW (*(short *)(g_party_y + 2))
#define PCOLF (*(unsigned short *)g_party_x)
#define PROWF (*(unsigned short *)g_party_y)
#define MTYPE(k) (*(unsigned short *)(g_monsters + (k) * 22 + 0xe))
#define MFLAGB(k) (g_monsters[(k) * 22 + 0xb])
#define ITEM(i) (D.items + 0x41 * ((i) + 1))

/* ---- driver buffers (one object: CRC'd as a whole) */
static struct {
    unsigned char items[0x41 * 258];        /* record -1 (guard) .. 256 */
    short slots[6][4];                      /* container slot lists */
    unsigned char lock[12], sw[8], obj[12];
    short hdr[8][6];                        /* sprite headers (res_get type 3) */
    unsigned char pic[8][8];                /* pictures (res_get type 9) */
} D;

/* ---- fake controls */
static int quest[256], dice_s[8], dice_n, dice_i, holds_r, usable_r, attack_r, ident_r, stand_s[8], stand_n, stand_i;
static int has_items[8], n_has, talk_l[8], n_talk, bys_l[8], n_bys, host_mask, clickable_mask;
static int ms[32], ms_n, ms_i, ks[32], ks_n, ks_i, hits_r, hostile_r, near_r;
static int pick_wt, pick_tc, pick_tr, pick_cc, pick_cr, obj_x = -99, obj_y = -99, push_from_handler;
static int in_list(int v, int mask_base, int mask) { return v >= mask_base && v < mask_base + 32 && ((mask >> (v - mask_base)) & 1); }
static int in_arr(int v, const int *a, int n) { int k; for (k = 0; k < n; k++) if (a[k] == v) return 1; return 0; }

/* ---- fakes */
int dice_roll(int n, int s, int a, int b) { int r = dice_i < dice_n ? dice_s[dice_i] : 10; dice_i++; lg("dice_roll", 5, n, s, a, b, r); return r; }
void snd_sfx_queue(int a, int b, int c, int d) { lg("snd_sfx_queue", 4, a, b, c, d); }
void snd_sfx_queue_pan_stub(int a, int b, int c) { lg("snd_sfx_queue_pan", 3, a, b, c); }
void script_run_trigger(int n) { lg("script_run_trigger", 1, n); }
void cursor_set_held_item(int a, int b) { lg("cursor_set_held_item", 2, (short)a, (unsigned char)b); g_held_item = (short)a; g_held_item_flag = (unsigned char)b; }
int item_container_holds(int a, int b) { lg("item_container_holds", 3, (short)a, (short)b, holds_r); return holds_r; }
void spellpanel_click(int s, int x, int y) { lg("spellpanel_click", 3, s, x, y); }
void spellpanel_toggle(int i) { lg("spellpanel_toggle", 1, i); }
void container_set_slot_identified(int i, int k, int f) { lg("container_set_slot_identified", 3, i, k, f); }
void hud_msg_post(char *s) { lg_s("hud_msg_post", s); }
void inventory_loop(void) { lg("inventory_loop", 0); }
void gfx_set_draw_page(int c) { lg("gfx_set_draw_page", 1, (unsigned char)c); }
int party_slot_identified(int i, int s) { lg("party_slot_identified", 3, i, s, ident_r); return ident_r; }
void party_set_slot_identified(int i, int s, int f) { lg("party_set_slot_identified", 3, i, s, f); }
void hud_draw_hand_button(int i, int h, int x) { lg("hud_draw_hand_button", 3, i, h, x); }
void gfx_page_copy_region(int a, int b, int c, int d, int e) { lg("gfx_page_copy_region", 5, a, b, c, d, e); }
int member_hand_usable(int i, int h) { lg("member_hand_usable", 3, i, h, usable_r); return usable_r; }
int member_hand_can_attack(int i, int h) { lg("member_hand_can_attack", 3, i, h, attack_r); return attack_r; }
void item_use_hand(int i, int h, int t) { lg("item_use_hand", 3, i, h, t); }
void party_select_next_hand(void) { lg("party_select_next_hand", 0); }
void move_step_vector(int a, int b, int c, int d) { lg("move_step_vector", 3, b - a, c, d); *(int *)a = 0x10000 + d * 16; *(int *)b = 0x20000 - d * 8; }
short move_can_stand_at(int r, int c, int k) { int x = stand_i < stand_n ? stand_s[stand_i] : 1; stand_i++; lg("move_can_stand_at", 4, r, c, k, x); return (short)x; }
int mon_type_is_talk_target(int t) { int r = in_arr(t, talk_l, n_talk); lg("mon_type_is_talk_target", 2, t, r); return r; }
int mon_type_is_bystander(int t) { int r = in_arr(t, bys_l, n_bys); lg("mon_type_is_bystander", 2, t, r); return r; }
int mon_type_is_hostile(int t) { int r = in_list(t, 0x40, host_mask); lg("mon_type_is_hostile", 2, t, r); return r; }
void dialogue_start_encounter(int n) { lg("dialogue_start_encounter", 1, n); }
void story_party_remark(int a, int b, int c, int d, int e, int f, int g, int h, int i) { lg("story_party_remark", 9, a, b, c, d, e, f, g, h, i); }
short *res_get(int id, int type)
{
    lg("res_get", 2, id, type);
    if (type == 3) return D.hdr[id & 7];
    return (short *)D.pic[id & 7];
}
void gfx_draw_picture(int x, int y, int p) { lg("gfx_draw_picture", 3, x, y, (int)((unsigned char *)p - D.pic[0])); }
void res_string_get(unsigned char *buf, int id) { lg("res_string_get", 2, buf == (unsigned char *)g_text_buf, id); strcpy((char *)buf, "THE CAPTION"); }
int gfx_draw_text_wrapped(int a, int b, int c, int d, int e, unsigned char *s, int f) { lg("gfx_draw_text_wrapped", 6, a, b, c, d, e, f); lg_s("   text", (char *)s); return 0; }
void hud_draw_view_frame(void) { lg("hud_draw_view_frame", 0); }
void gfx_page_show(int p) { lg("gfx_page_show", 1, p); }
int mouse_poll_buttons(void) { int r = ms_i < ms_n ? ms[ms_i] : 0; ms_i++; lg("mouse", 1, r); return r; }
int pf_key_peek(void) { int r = ks_i < ks_n ? ks[ks_i] : ((ks_i - ks_n) & 1) == 0; ks_i++; lg("key", 1, r); return r; }
void gfx_page_show_with_item(int pg, int item, int fl) { lg("gfx_page_show_with_item", 3, pg, (short)item, (unsigned char)fl); }
int quest_flag_test(int q) { lg("quest_flag_test", 2, q, quest[q & 0xff]); return quest[q & 0xff]; }
void quest_flag_set(int q) { lg("quest_flag_set", 1, q); quest[q & 0xff] = 1; }
void clock_state_push(int v) { lg("clock_state_push", 1, v); }
void clock_state_pop(void) { lg("clock_state_pop", 0); }
void world_step_and_render(void) { lg("view_render_frame", 3, g_party_facing, PCOL, PROW); }
void gfx_present_page(void) { lg("gfx_present_page", 0); }
void sky_hourly_update(void)
{
    unsigned short hour = (unsigned short)(g_time_of_day >> 16);
    lg("sky_hourly_update", 1, hour);
    if (hour == 0xffff) hour = 0x17;
    hour = hour % 0x18; g_time_of_day = ((unsigned)hour << 16) + (g_time_of_day & 0xffff);
}
void clock_frame_mark(void) { lg("sys_frame_mark", 0); }
void gfx_draw_resource_picture(int a, int b, int c, int d) { lg("gfx_draw_resource_picture", 4, a, b, c - (int)g_res_base_hud, d); }
void snd_sfx_flush_queue(void) { lg("snd_sfx_flush_queue", 0); }
int clock_wait_ticks(int t, int f) { lg("sys_wait_ticks", 2, t, f); return 0; }
void level_enter(int l) { lg("level_enter", 6, l, PCOL, PROW, g_party_facing, PCOLF, PROWF); }
void party_remove_item(int i) { lg("party_remove_item", 1, i); }
int fixture_type_is_clickable(int t) { int r = in_list(t, 0x50, clickable_mask) || t == 0x10; lg("fixture_type_is_clickable", 2, t, r); return r; }
char *str_int_to_dec(int a) { static char b[16]; lg("str_int_to_dec", 1, a); sprintf(b, "%d", a); return b; }
int party_has_item(int a) { int k, r = 0; for (k = 0; k < n_has; k++) if (has_items[k] == (short)a) r = 1; lg("party_has_item", 2, (short)a, r); return r; }
int item_is_elven_chain(int a) { lg("item_is_elven_chain", 1, a); return a == 0xfa; }
void party_give_item(int a) { lg("party_give_item", 1, a); }
void cine_play(int a) { lg("cine_play", 1, a); }
void thrown_item_throw(int a, int b, int c, int d) { lg("thrown_item_throw", 4, a, b, c, d); }
void mouse_begin_view_click(void) { lg("mouse_begin_view_click", 0); }
void mouse_click_move(int x, int y) { lg("mouse_click_move", 2, x, y); }
void view_pick_wall_point(int size, int x, int y, int *wt, int *tc, int *tr, int *cc, int *cr)
{
    lg("view_pick_wall_point", 3, size, x, y); *wt = pick_wt; *tc = pick_tc; *tr = pick_tr; *cc = pick_cc; *cr = pick_cr;
}
unsigned char *level_find_cell_object(int x, int y) { int r = x == obj_x && y == obj_y; lg("level_find_cell_object", 3, x, y, r); return r ? D.obj : 0; }
void sys_poll_quit(void) { lg("sys_poll_quit", 0); }
void inventory_panel_click(int x, int y, int f)
{
    lg("inventory_panel_click", 3, x, y, f);
    if (push_from_handler) { push_from_handler = 0; ui_click_push(x + 1000, y, f); }
}
void automap_click(int x, int y, int f) { lg("automap_click", 3, x, y, f); }
int move_hits_monster(int a, int b, int c) { lg("move_hits_monster", 3, a, b, c); return hits_r; }
int move_point_in_hostile(int a, int b, int c) { lg("move_point_in_hostile", 3, a, b, c); return hostile_r; }
int move_point_near_party(unsigned a, unsigned b) { lg("move_point_near_party", 2, (int)a, (int)b); return near_r; }

/* ---- state checks */
static unsigned char *dlo, *dhi, *blo, *bhi;
static t_span ex[40]; static int nex;
static unsigned long before;
static unsigned long world_crc(void)
{
    unsigned long c;
    c = t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, nex);
    c = c * 3 ^ t_crc_except(dlo, dhi, ex, nex);
    c = c * 5 ^ t_crc_except(blo, bhi, ex, nex);
    c = c * 7 ^ t_crc_except(&D, &D + 1, ex, nex);
    return c;
}
static void exn(const void *p, unsigned n) { if (nex >= 40) { t_line("too many spans"); t_fails++; return; } ex[nex].p = p; ex[nex].n = n; nex++; }
#define EXO(o) exn(&(o), sizeof(o))
static void begin(void) { before = world_crc(); }
static void same(const char *id)
{
    if (world_crc() != before) { t_line("%s: STATE CHANGED OUTSIDE THE WRITE SET", id); t_fails++; }
}
static unsigned long logcrc(void)
{
    unsigned long c = 0; int k;
    for (k = 0; k < lg_n && k < LG_MAX; k++) c = t_crc(c, lg_text[k], strlen(lg_text[k]));
    return t_crc_long(c, lg_n);
}
static void dumpc(const char *id) { if (lg_n > 16) { t_line("%s calls=%d crc=%08lx first=%.40s last=%.40s", id, lg_n, logcrc(), lg_text[0], lg_text[(lg_n < LG_MAX ? lg_n : LG_MAX) - 1]); lg_reset(); } else lg_dump(id); }

static void reset(void)
{
    int k;
    memset(g_party, 0, sizeof g_party); memset(&g_level_header, 0, sizeof g_level_header); memset(g_monsters, 0, sizeof g_monsters);
    memset(g_floor_items, 0, sizeof g_floor_items); memset(g_fixtures, 0, sizeof g_fixtures); memset(g_level_map, 0, sizeof g_level_map);
    memset(g_view_draw_list, 0, sizeof g_view_draw_list); memset(g_view_draw_count, 0, sizeof g_view_draw_count); memset(g_view_columns, 0, sizeof g_view_columns);
    memset(g_open_container, -1, sizeof g_open_container); memset(g_text_buf, 0, sizeof g_text_buf); memset(&g_click_queue, 0, sizeof g_click_queue);
    for (k = 0; k < 4; k++) memset(g_party[k].inv, 0xff, sizeof g_party[k].inv);
    for (k = 0; k < 6; k++) memset(D.slots[k], 0xff, sizeof D.slots[k]);
    memset(D.lock, 0, sizeof D.lock); memset(D.sw, 0, sizeof D.sw); memset(D.obj, 0, sizeof D.obj);
    memset(quest, 0, sizeof quest);
    g_level_header.width = 40; g_snd_base_world = 300; g_level = 0; g_pending_story_event = 0; g_party_facing = 0; g_draw_page = 0; g_view_overlay_mode = 0;
    g_sintab_tile_count = 0x60; g_opt_step_movement = 0; g_ui_screen = 0; g_spellpanel_open[0] = 0; g_spellpanel_open_1 = 0; g_mouse_toggle_request = 0; g_cursor_busy = 0; g_active_hand = 0;
    memset(g_party_x, 0, 4); memset(g_party_y, 0, 4); g_time_of_day = 0x00020000;
    memset(g_cursor_save_rects, 0, 2); memset(g_cursor_save_rects_1, 0, 2); memset(g_cursor_save_rects_2, 0, 2); memset(g_cursor_save_rects_3, 0, 2);
    g_held_item = -1; g_held_item_flag = 0;
    dice_n = dice_i = 0; holds_r = 0; usable_r = 1; attack_r = 1; ident_r = 1; stand_n = stand_i = 0; n_has = 0;
    n_talk = n_bys = host_mask = 0; clickable_mask = 0; ms_n = ms_i = 0; ks_n = ks_i = 0; hits_r = hostile_r = near_r = 0;
    pick_wt = pick_tc = pick_tr = pick_cc = pick_cr = 0; obj_x = obj_y = -99; push_from_handler = 0;
    nex = 0; lg_reset();
}

static void set_item(int i, const char *name, int cls, int sub, int ench)
{
    unsigned char *p = ITEM(i);
    memset(p, 0, 0x41); strcpy((char *)p, name); p[0x2f] = (unsigned char)cls; p[0x31] = (unsigned char)sub; p[0x37] = (unsigned char)ench;
}
static void setup_tables(void)
{
    int k; char nm[16];
    memset(D.items, 0, sizeof D.items);
    for (k = 0; k < 256; k++) { sprintf(nm, "ITEM %02X", k); set_item(k, nm, 0, 0, 0); }
    set_item(0x10, "ARROW", 15, 0, 0); set_item(0x11, "BULLET", 13, 0, 0); set_item(0x12, "SWORD", 10, 0, 3); set_item(0x13, "SHIELD", 2, 0, 0);
    set_item(0x20, "QUIVER", 1, 2, 0); set_item(0x21, "POUCH", 1, 3, 0); set_item(0x22, "BAG", 1, 4, 0); set_item(0x23, "CASE", 1, 5, 0);
    set_item(0x30, "HELM", 3, 0, 0); set_item(0x31, "ARMOUR", 4, 0, 0); set_item(0x33, "RING", 5, 0, 2); set_item(0x34, "AMULET", 6, 0, 0);
    set_item(0x36, "GLOVES", 7, 0, 0); set_item(0x37, "CLOAK", 8, 0, 0); set_item(0x32, "TOOLS", 12, 0, 0);
    set_item(0x87, "FINGER", 0, 0, 0); set_item(0x88, "HEART", 0, 0, 0); set_item(0x74, "SYMBOL", 0, 0, 0); set_item(0xe9, "PARCHMENT", 0, 0, 0);
    set_item(0x61, "PIECE A", 0, 0, 1); set_item(0x62, "PIECE B", 0, 0, 0); set_item(0x89, "MARKER", 0, 0, 0);
    P32_SET(g_item_types, (struct item_type *)ITEM(0));
    memset(g_container_types, 0, sizeof g_container_types);
    g_container_types[2].slot_count = 3; g_container_types[2].kind = 0; P32_SET(g_container_types[2].slots, D.slots[2]);
    g_container_types[3].slot_count = 2; g_container_types[3].kind = 3; P32_SET(g_container_types[3].slots, D.slots[3]);
    g_container_types[4].slot_count = 2; g_container_types[4].kind = 0; P32_SET(g_container_types[4].slots, D.slots[4]);
    g_container_types[5].slot_count = 1; g_container_types[5].kind = 4; P32_SET(g_container_types[5].slots, D.slots[5]);
    /* sprite headers: dummy, width, left, right, top, bottom */
    { static const short h[5][6] = { { 0, 64, 0, 64, 0, 64 }, { 0, 40, -8, 30, -20, 90 }, { 0, 100, 10, 90, 30, 400 }, { 0, 1, 0, 1, 0, 1 }, { 0, 0x7fff, 0x100, 0x200, 0x300, 0x7000 } };
      memcpy(D.hdr, h, sizeof h); }
    /* pictures: +2 x +4 = width, +6 * 8 = height */
    memset(D.pic, 0, sizeof D.pic);
    *(unsigned short *)(D.pic[1] + 2) = 8; *(unsigned short *)(D.pic[1] + 4) = 10; D.pic[1][6] = 12;      /* 80 x 96 */
    *(unsigned short *)(D.pic[2] + 2) = 16; *(unsigned short *)(D.pic[2] + 4) = 16; D.pic[2][6] = 32;     /* 256 x 256 */
    *(unsigned short *)(D.pic[3] + 2) = 20; *(unsigned short *)(D.pic[3] + 4) = 20; D.pic[3][6] = 50;     /* 400 x 400: both clamp */
    *(unsigned short *)(D.pic[4] + 2) = 4; *(unsigned short *)(D.pic[4] + 4) = 16; D.pic[4][6] = 8;       /* 64 x 64 */
    *(unsigned short *)(D.pic[0] + 2) = 16; *(unsigned short *)(D.pic[0] + 4) = 16; D.pic[0][6] = 16;     /* 256 x 128 */
    *(unsigned short *)(D.pic[5] + 2) = 1; *(unsigned short *)(D.pic[5] + 4) = 300; D.pic[5][6] = 2;      /* 300 x 16: x clamps */
    *(unsigned short *)(D.pic[6] + 2) = 2; *(unsigned short *)(D.pic[6] + 4) = 2; D.pic[6][6] = 60;       /* 4 x 480: y clamps */
}

static void party_line(const char *id, int m)
{
    struct party_member *p = &g_party[m]; int k; char b[200], *q = b;
    for (k = 0; k < 21; k++) q += sprintf(q, "%s%d", k ? "," : "", p->inv[k]);
    t_line("%s m%d inv=%s ready=%d,%d", id, m, b, p->hand_ready[0], p->hand_ready[1]);
}
static void slots_line(const char *id)
{
    t_line("%s quiver=%d,%d,%d pouch=%d,%d bag=%d,%d held=%d,%d", id, D.slots[2][0], D.slots[2][1], D.slots[2][2], D.slots[3][0], D.slots[3][1], D.slots[4][0], D.slots[4][1], g_held_item, g_held_item_flag);
}
static void add_entry(int page, int k, int col, int dist, int sprite, int index, int kind, int order)
{
    struct sent *e = &g_view_draw_list[page * 400 + k];
    e->col = (unsigned short)col; e->dist = (unsigned short)dist; e->sprite = (unsigned short)sprite; e->index = (short)index; e->kind = (short)kind; e->order = (short)order;
    e->top = e->bottom = e->left = e->right = 0x5555;
}

/* ===================================================================== sections */
static void t_lock(void)
{
    static const int tex[] = { 0x15b, 0x182, 0x18b, 0x14b, 0x1dd, 0x100, 0x14a, 0x1de };
    static const int bnd[][4] = { { 0x12, 0x33, 0x15, 0x29 }, { 0x26, 0x42, 0x17, 0x29 }, { 0x1c, 0x35, 0x19, 0x29 }, { 0x1d, 0x35, 0x1d, 0x28 }, { 0x1d, 0x35, 0x1d, 0x28 }, { 0x1d, 0x35, 0x1d, 0x28 }, { 0x1d, 0x35, 0x1d, 0x28 }, { 0x1d, 0x35, 0x1d, 0x28 } };
    /* held, lock type, thief slot (-1 none), thief level, roll1, roll2, holds, script */
    static const int uc[][8] = {
        { -1, 0x6a, 0, 5, 0, 0, 0, 3 }, { 0x32, 0x10, 0, 5, 0, 0, 0, 3 }, { 0x32, 0x6a, -1, 5, 2, 0, 0, 3 }, { 0x32, 0x6a, -1, 5, 3, 0, 0, 3 },
        { 0x32, 0x90, 0, 5, 7, 3, 0, 3 }, { 0x32, 0x90, 0, 5, 7, 1, 0, 3 }, { 0x32, 0x91, 0, 5, 8, 0, 0, 3 }, { 0x32, 0x91, 0, 5, 19, 0, 0, 0xf0 },
        { 0x32, 0x91, 0, 5, 20, 3, 0, 3 }, { 0x32, 0x91, 0, 5, 20, 2, 0, 3 }, { 0x32, 0xa3, 1, 1, 4, 0, 0, 7 }, { 0x32, 0xa3, 1, 1, 3, 9, 0, 7 },
        { 0x32, 0x9c, 2, 12, 15, 9, 0, 7 }, { 0x32, 0x9c, 2, 12, 16, 0, 0, 0x80 }, { 0x40, 0x10, 0, 5, 0, 0, 1, 0xf0 }, { 0x40, 0x10, 0, 5, 0, 0, 0, 0xf0 },
        { 0x33, 0x6a, 0, 5, 0, 0, 1, 0x7f } };
    int t, i, j, r, k; char s[20], id[120];
    reset(); D.lock[1] = 0xfb; begin(); r = interact_click_lock(0x20, 0x20, 0x15b, D.lock); t_line("lock.notlocked -> %d", r); lg_dump("   log"); same("lock.notlocked");
    for (t = 0; t < 8; t++) {
        reset(); D.lock[1] = 0x04; begin();
        for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) {
            int row = i < 2 ? bnd[t][0] - 1 + i : bnd[t][1] + i - 2, col = j < 2 ? bnd[t][2] - 1 + j : bnd[t][3] + j - 2;
            s[i * 4 + j] = (char)('0' + interact_click_lock(row, col, tex[t], D.lock));
        }
        s[16] = 0; t_line("lock.area tex=%x rows=%x..%x cols=%x..%x -> %s", tex[t], bnd[t][0], bnd[t][1], bnd[t][2], bnd[t][3], s); lg_dump("   log"); same("lock.area");
    }
    for (k = 0; k < (int)(sizeof uc / sizeof uc[0]); k++) {
        reset();
        for (i = 0; i < 4; i++) { g_party[i].cls[0] = 1; g_party[i].cls[1] = -1; g_party[i].cls[2] = -1; g_party[i].level[0] = 9; g_party[i].level[1] = 9; g_party[i].level[2] = 9; }
        g_party[0].status = 0x0040;                                         /* member 0 cannot act: skipped */
        g_party[0].cls[0] = 5;
        if (uc[k][2] >= 0) { g_party[2].cls[uc[k][2]] = 5; g_party[2].level[uc[k][2]] = (short)uc[k][3]; }
        g_held_item = (short)uc[k][0]; D.lock[1] = 0x0c | 0x01; D.lock[2] = (unsigned char)uc[k][7]; D.lock[6] = (unsigned char)uc[k][1];
        dice_s[0] = uc[k][4]; dice_s[1] = uc[k][5]; dice_n = 2; holds_r = uc[k][6];
        nex = 0; exn(D.lock, sizeof D.lock); EXO(g_held_item); EXO(g_held_item_flag); EXO(g_pending_story_event); begin();
        r = interact_click_lock(0x20, 0x20, 0x15b, D.lock);
        sprintf(id, "lock.use k=%d held=%x type=%x thief=%d/%d rolls=%d,%d holds=%d", k, uc[k][0], uc[k][1], uc[k][2], uc[k][3], uc[k][4], uc[k][5], uc[k][6]);
        t_line("%s -> %d flags=%02x event=%x held=%d", id, r, D.lock[1], g_pending_story_event, g_held_item); lg_dump("   log"); same(id);
    }
}

static void t_switch(void)
{
    static const int rows[] = { 0x19, 0x1a, 0x25, 0x26 }, cols[] = { 0x1b, 0x1c, 0x27, 0x28 };
    static const int stypes[] = { 0x64, 0xd7, 0x142, 0x149, 0x14d, 0x153, 0x155, 0x16b, 0x180, 0x18e, 0xd1, 0x169, 0x240, 0x157, 0x17e, 0x189, 0x1bd, 0x99 };
    unsigned char *tab; int i, j, k, r, tex; char s[20], id[120];
    reset(); D.sw[1] = 0x03; begin(); r = interact_click_switch(0x20, 0x20, 0x64, D.sw); t_line("sw.disabled -> %d", r); lg_dump("   log"); same("sw.disabled");
    for (k = 0; k < 2; k++) {
        reset(); D.sw[1] = 0x04; D.sw[4] = 3; D.sw[5] = 4; nex = 0; exn(D.sw, sizeof D.sw); begin();
        for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) { D.sw[1] = 0x04; s[i * 4 + j] = (char)('0' + interact_click_switch(rows[i], cols[j], 0x64 + k, D.sw)); }
        s[16] = 0; t_line("sw.grid tex=%x -> %s", 0x64 + k, s); dumpc("   log"); same("sw.grid");
    }
    /* every entry of the hit table (read from the module's data: entry k at g_switch_hit_table + 6k), centre of its
       rectangle, the wall type of the object's cell from the sound table (or not in it) */
    { extern unsigned short g_switch_hit_table; tab = (unsigned char *)&g_switch_hit_table; }
    for (k = 0; k < 18; k++) {
        int e = k % 17; tex = tab[e * 6] | tab[e * 6 + 1] << 8;
        reset(); D.sw[1] = (unsigned char)(0x04 | (k & 3)); D.sw[2] = (unsigned char)(k == 5 ? 0xfe : k); D.sw[4] = 5; D.sw[5] = 7;
        g_level_map[7 + 40 * 5] = (unsigned short)(0x40 | 9); g_level_header.wall_tex0[9] = (short)stypes[k];
        nex = 0; exn(D.sw, sizeof D.sw); begin();
        r = interact_click_switch((tab[e * 6 + 3] + tab[e * 6 + 5]) / 2, (tab[e * 6 + 2] + tab[e * 6 + 4]) / 2, tex + (k & 1), D.sw);
        sprintf(id, "sw.entry k=%d tex=%x walltype=%x", k, tex + (k & 1), stypes[k]); t_line("%s -> %d bits=%02x", id, r, D.sw[1]); lg_dump("   log"); same(id);
    }
    /* no switch texture: the scan runs past the -1 entry (matches 0xfffe / 0xffff) into the door sound table */
    { static const int ov[][3] = { { 0xffff, 0xff, 0xff }, { 0xfffe, 0xff, 0xff }, { 0xffff, 0xfe, 0xff }, { 0x195, 0, 0x10 }, { 0x196, 0, 0x0e }, { 0x195, 1, 0x10 }, { 0x195, 0, 0x21 } };
      /* B900 (lane 4.V5): texture 0xfffe matches no word of the program behind the table, so the scan (B139) ran on
         through the whole address space, wrapped at 4 GB and stopped in DOS's memory below 1 MB (linear 0x4030 in a
         run alone: fe ff 80 00 80 81, a miss), whose contents depend on what ran before in the DOSBox session: in two
         full gate runs a word there hit (1, bits=05).  The test's own guard entry ends the scan: texture 0xfffe with
         an empty rectangle (a miss, as in the run alone), at the first 6-byte step from the table inside guard[]
         (the driver's BSS lies behind the module's data; nothing between them matches). */
      static unsigned char guard[12];
      if ((unsigned long)guard > (unsigned long)tab) { unsigned char *g = guard + (6 - ((unsigned long)guard - (unsigned long)tab) % 6) % 6; g[0] = 0xfe; g[1] = 0xff; }
      for (k = 0; k < 7; k++) {
          reset(); D.sw[1] = 0x04; nex = 0; exn(D.sw, sizeof D.sw); begin();
          r = interact_click_switch(ov[k][1], ov[k][2], ov[k][0], D.sw);
          sprintf(id, "sw.overrun tex=%x row=%x col=%x", ov[k][0], ov[k][1], ov[k][2]); t_line("%s -> %d bits=%02x", id, r, D.sw[1]); lg_dump("   log"); same(id);
      } }
}

static void t_member(void)
{
    /* member, flags, held, quiver item, hand0, hand1, pre-filled slots (bit mask over quiver 3 / pouch 2), pack fill (-1: none full, n: slots 0..n-1 used, 12 full), spell panels open */
    static const int mc[][9] = {
        { 0, 0, -1, -1, -1, -1, 0, 0, 1 }, { 1, 1, -1, -1, -1, -1, 0, 0, 1 }, { 2, 8, 0x12, -1, -1, -1, 0, 0, 2 }, { 3, 0, -1, -1, -1, -1, 0, 0, 2 }, { 2, 0, -1, -1, -1, -1, 0, 0, 1 },
        { 0, 8, -1, -1, -1, -1, 0, 0, 0 }, { 0, 8, 0x10, -1, -1, -1, 0, 0, 0 }, { 1, 8, 0x10, 0x20, -1, -1, 0, 0, 0 }, { 1, 8, 0x10, 0x20, -1, -1, 1, 0, 0 },
        { 1, 8, 0x10, 0x20, -1, -1, 3, 0, 0 }, { 1, 8, 0x10, 0x20, -1, -1, 7, 5, 0 }, { 3, 8, 0x10, 0x20, -1, -1, 7, 12, 0 }, { 2, 8, 0x10, 0x22, -1, -1, 0, 0, 0 },
        { 0, 8, 0x11, -1, 0x21, -1, 0, 0, 0 }, { 0, 8, 0x11, -1, 0x21, 0x21, 8, 0, 0 }, { 0, 8, 0x11, -1, -1, 0x21, 0, 0, 0 }, { 0, 8, 0x11, -1, 0x22, 0x21, 0, 0, 0 },
        { 0, 8, 0x11, -1, 0x12, 0x13, 0, 0, 0 }, { 0, 8, 0x11, -1, 0x22, -1, 0, 0, 0 }, { 0, 8, 0x11, -1, 0x21, -1, 24, 0, 0 }, { 0, 8, 0x11, 0x20, -1, -1, 0, 0, 0 },
        { 0, 8, 0x12, 0x20, 0x21, -1, 0, 5, 0 }, { 0, 8, 0x12, -1, -1, -1, 0, 11, 0 }, { 0, 8, 0x12, -1, -1, -1, 0, 12, 0 }, { 0, 9, 0x12, -1, -1, -1, 0, 0, 0 },
        { 2, 1, -1, -1, -1, -1, 0, 0, 0 }, { 2, 1, -1, -1, -1, -1, 0, 0, 4 }, { 3, 1, 0x12, -1, -1, -1, 0, 0, 0 }, { 3, 0, 0x12, -1, -1, -1, 0, 0, 0 } };
    int k, m, i; char id[140];
    for (k = 0; k < (int)(sizeof mc / sizeof mc[0]); k++) {
        reset(); m = mc[k][0];
        g_spellpanel_open[0] = (unsigned char)(mc[k][8] & 1); g_spellpanel_open_1 = (unsigned char)((mc[k][8] >> 1) & 1);
        if (mc[k][8] == 4) { g_spellpanel_open[0] = 0; g_party[m].status = 0x8000; }
        g_held_item = (short)mc[k][2]; g_held_item_flag = (unsigned char)(k & 1);
        g_party[m].inv[19] = (short)mc[k][3]; g_party[m].inv[14] = (short)mc[k][4]; g_party[m].inv[15] = (short)mc[k][5];
        for (i = 0; i < 3; i++) if ((mc[k][6] >> i) & 1) D.slots[2][i] = (short)(0x50 + i);
        for (i = 0; i < 2; i++) if ((mc[k][6] >> (3 + i)) & 1) D.slots[3][i] = (short)(0x60 + i);
        for (i = 0; i < mc[k][7]; i++) g_party[m].inv[i] = (short)(0x70 + i);
        if (mc[k][7] == 5) g_party[m].inv[7] = 0x77;                      /* a hole before: first free is 5 */
        nex = 0; exn(D.slots, sizeof D.slots); EXO(g_party[m].inv); EXO(g_held_item); EXO(g_held_item_flag); begin();
        hud_click_member(m, 0x150 + k, 0x20 + m, mc[k][1]);
        sprintf(id, "member k=%d m=%d flags=%d held=%x quiver=%x hands=%x,%x pre=%x pack=%d panels=%d", k, m, mc[k][1], mc[k][2], mc[k][3], mc[k][4], mc[k][5], mc[k][6], mc[k][7], mc[k][8]);
        t_line("%s", id); slots_line("   "); party_line("   ", m); lg_dump("   log"); same(id);
    }
}

static void t_hand(void)
{
    /* member, hand, flags, hand item, held, status, open container kind, usable, guard class */
    static const int hc[][9] = {
        { 0, 0, 8, 0x12, 0x13, 0x8000, -1, 1, 0 }, { 0, 0, 1, 0x12, -1, 0x8000, -1, 1, 0 }, { 0, 0, 8, 0x7d, 0x13, 0, -1, 1, 0 }, { 1, 0, 8, 0x7e, 0x13, 0, -1, 1, 0 },
        { 1, 1, 8, 0x86, 0x13, 0, -1, 1, 0 }, { 2, 0, 8, 0x87, 0x13, 0, -1, 1, 0 }, { 0, 0, 8, -1, 0x30, 0, -1, 1, 0 }, { 0, 0, 8, -1, 0x31, 0, -1, 1, 0 },
        { 0, 1, 8, -1, 0x37, 0, -1, 1, 0 }, { 0, 1, 8, -1, 0x34, 0, -1, 1, 0 }, { 0, 0, 8, -1, 0x36, 0, -1, 1, 0 }, { 0, 0, 8, -1, 0x33, 0, -1, 1, 0 },
        { 3, 0, 8, 0x12, 0x13, 0, -1, 1, 0 }, { 3, 1, 8, 0x12, 0x13, 0, 2, 1, 0 }, { 2, 1, 8, -1, 0x21, 0, -1, 1, 0 }, { 1, 1, 8, 0x21, 0x22, 0, 3, 1, 0 },
        { 1, 1, 8, 0x22, 0x12, 0, -1, 1, 0 }, { 0, 0, 8, 0x12, -1, 0, -1, 1, 0 }, { 0, 1, 8, 0x21, -1, 0, 3, 1, 4 }, { 2, 0, 9, 0x12, 0x10, 0, -1, 1, 0 },
        { 0, 0, 1, 0x12, -1, 0x0040, -1, 1, 0 }, { 1, 1, 1, 0x12, -1, 0x1000, -1, 1, 0 }, { 2, 0, 1, 0x12, -1, 0x0001, -1, 0, 0 }, { 3, 1, 1, 0x12, -1, 0x0004, -1, 1, 0 },
        { 3, 1, 0, 0x12, 0x13, 0, -1, 1, 0 } };
    int k, m, h; char id[140];
    for (k = 0; k < (int)(sizeof hc / sizeof hc[0]); k++) {
        reset(); m = hc[k][0]; h = hc[k][1];
        g_party[m].inv[14 + h] = (short)hc[k][3]; g_party[m].inv[15 - h] = 0x13; g_held_item = (short)hc[k][4]; g_held_item_flag = (unsigned char)(k % 3 == 0);
        g_party[m].status = (unsigned short)hc[k][5]; g_party[m].hand_ready[0] = 111; g_party[m].hand_ready[1] = 222; g_draw_page = k & 1;
        if (hc[k][6] >= 0) { g_open_container[m * 4] = (signed char)hc[k][6]; g_open_container[m * 4 + 1] = 5; g_open_container[m * 4 + 2] = 6; g_open_container[m * 4 + 3] = 7; }
        g_open_container[((m + 1) & 3) * 4] = 9;
        usable_r = hc[k][7]; ident_r = k & 1; D.items[0x2f] = (unsigned char)hc[k][8];
        nex = 0; EXO(g_party[m].inv); EXO(g_party[m].hand_ready); EXO(g_held_item); EXO(g_held_item_flag); exn(g_open_container + m * 4, 4); begin();
        hud_click_hand(m, h, hc[k][2]);
        sprintf(id, "hand k=%d m=%d h=%d flags=%d item=%x held=%x status=%x open=%d usable=%d guard=%d", k, m, h, hc[k][2], hc[k][3], hc[k][4], hc[k][5], hc[k][6], hc[k][7], hc[k][8]);
        t_line("%s", id); t_line("    hands=%d,%d held=%d,%d ready=%d,%d open=%d,%d,%d,%d", g_party[m].inv[14], g_party[m].inv[15], g_held_item, g_held_item_flag, g_party[m].hand_ready[0], g_party[m].hand_ready[1],
            g_open_container[m * 4], g_open_container[m * 4 + 1], g_open_container[m * 4 + 2], g_open_container[m * 4 + 3]);
        lg_dump("   log"); same(id);
    }
}

static void t_drop(void)
{
    /* screen col, facing, thrown, step, stand, count, redraw, ident, item */
    static const int dc[][9] = {
        { 0xa0, 0, 0, 0, 1, 0, 0, 0, 0x12 }, { 0xa0, 90, 1, 0, 1, 3, 1, 1, 0x12 }, { 0, 0, 1, 0, 1, 3, 1, 0, 0x12 }, { 0x13f, 0, 1, 0, 1, 3, 0, 1, 0x12 },
        { 0x13f, 355, 1, 0, 1, 3, 0, 1, 0x12 }, { 0, 359, 1, 0, 1, 3, 0, 1, 0x12 }, { 0x200, 5, 1, 0, 1, 3, 0, 1, 0x12 }, { -0x300, 5, 1, 0, 1, 3, 0, 1, 0x12 },
        { 0x80, 180, 1, 1, 1, 3, 1, 1, 0x12 }, { 0x80, 180, 0, 1, 1, 3, 1, 1, 0x12 }, { 0x80, 180, 1, 0, 0, 3, 1, 1, 0x12 }, { 0x80, 180, 1, 1, 0, 3, 1, 0, 0x12 },
        { 0xa3, 270, 1, 0, 1, 300, 1, 1, 0x13 }, { 0xa3, 270, 0, 0, 1, 299, 1, 1, 0x13 }, { 0xa0, 0, 0, 0, 1, 2, 0, 1, 0x89 }, { 0xa0, 0, 0, 0, 1, 3, 0, 1, 0x89 } };
    int k, i, n; char id[140]; struct placed_object *r;
    for (k = 0; k < (int)(sizeof dc / sizeof dc[0]); k++) {
        reset(); g_party_facing = dc[k][1]; g_opt_step_movement = (unsigned char)dc[k][3]; stand_s[0] = dc[k][4]; stand_n = 1;
        n = dc[k][5]; g_level_header.n_floor_items = (short)n; g_held_item = 0x12;
        for (i = 0; i < 300; i++) { g_floor_items[i].type = (unsigned short)(0x100 + i); g_floor_items[i].row = i; }
        memset(&g_floor_items[n < 300 ? n : 299], 0xaa, sizeof g_floor_items[0]);       /* the record the drop fills: stale bytes */
        if (dc[k][8] == 0x89) {                                                          /* seed puzzle: markers on 3 / 2 of the 4 cells */
            static const int cells[8] = { 13, 19, 11, 21, 13, 23, 15, 21 };
            g_level = 16;
            for (i = 0; i < n; i++) { g_floor_items[i].type = 0x89; g_floor_items[i].col = cells[i * 2] << 16 | 0x8000; g_floor_items[i].row = cells[i * 2 + 1] << 16 | 0x8000; }
        }
        nex = 0; EXO(g_floor_items); EXO(g_level_header); EXO(g_held_item); EXO(g_held_item_flag); EXO(quest); begin();
        floor_item_drop(dc[k][0], dc[k][8], dc[k][7], dc[k][8] == 0x89 ? (15 << 16 | 0x1234) : 0x00051234, dc[k][8] == 0x89 ? (21 << 16 | 0x4321) : 0x00074321, dc[k][2], dc[k][6]);
        sprintf(id, "drop k=%d col=%d facing=%d thrown=%d step=%d stand=%d n=%d redraw=%d ident=%d item=%x", k, dc[k][0], dc[k][1], dc[k][2], dc[k][3], dc[k][4], n, dc[k][6], dc[k][7], dc[k][8]);
        r = &g_floor_items[n < 300 ? n : 299];
        t_line("%s", id); t_line("    n=%d held=%d rec.row=%08x rec.col=%08x cell=%d type=%x bits=%04x first=%x list_crc=%08lx", g_level_header.n_floor_items, g_held_item, r->row, r->col, r->cell, r->type, *(unsigned short *)((char *)r + 0x14), g_floor_items[0].type, t_crc(0, g_floor_items, sizeof g_floor_items));
        t_hex("    rec", r, 22);
        lg_dump("   log"); same(id);
    }
}

static void t_npc(void)
{
    static const int tt[] = { 0x52, 0x43, 0x22, 0x10, 0x48, 0x49, 0x4a, 0x4d, 0x4f, 0x4b, 0x5e };
    int k, kind, r; char id[80];
    for (k = 0; k < 11; k++) for (kind = 0; kind < 2; kind++) {
        reset(); MTYPE(3) = (unsigned short)tt[k]; MTYPE(2) = 0x77;
        talk_l[0] = 0x52; talk_l[1] = 0x43; talk_l[2] = 0x22; talk_l[3] = 0x10; n_talk = 4;
        bys_l[0] = 0x48; bys_l[1] = 0x49; bys_l[2] = 0x4a; bys_l[3] = 0x4d; bys_l[4] = 0x4f; bys_l[5] = 0x4b; n_bys = 6;
        begin(); r = interact_talk_npc(3, kind); sprintf(id, "talk type=%x kind=%d", tt[k], kind); t_line("%s -> %d", id, r); lg_dump("   log"); same(id);
        begin(); r = interact_greet_npc(3, kind); sprintf(id, "greet type=%x kind=%d", tt[k], kind); t_line("%s -> %d", id, r); lg_dump("   log"); same(id);
    }
}

static void t_box(void)
{
    static const int mins[3] = { 0, 0x1e, 0x39 };
    struct sent e; int d, h, m, r, n = 0; unsigned long crc = 0; char id[120];
    reset(); begin();
    for (h = 0; h < 5; h++) for (m = 0; m < 3; m++) for (d = 31992; d <= 33016; d += 8) {
        memset(&e, 0, sizeof e); e.col = (unsigned short)(0x40 + h * 30); e.dist = (unsigned short)d; e.sprite = (unsigned short)(h + 8); e.top = e.bottom = e.left = e.right = 0x5555;
        r = view_sprite_screen_box(&e, mins[m]); n += r;
        crc = t_crc_long(t_crc(crc, &e, sizeof e), r);
        if (((d - 31992) % 128 == 0 && m == 1) || d == 32000 || d == 32008 || d == 33016) {
            sprintf(id, "box h=%d min=%x dist=%d", h, mins[m], d); t_line("%s -> %d box t=%d b=%d l=%d r=%d", id, r, e.top, e.bottom, e.left, e.right);
        }
    }
    t_line("box.sweep drawn=%d crc=%08lx calls=%d logcrc=%08lx", n, crc, lg_n, logcrc()); lg_reset(); same("box.sweep");
}

static void t_wallfar(void)
{
    static const int sizes[] = { 0x2d, 0x40, 0x60, 0x80, 0x100, 0x200 };
    int s, v, c, wt, tc, tr, cc, cr; unsigned long crc = 0; int found = 0; char id[120];
    reset();
    for (c = 0; c < 256; c++) { g_view_columns[c].tex_wall = 0x100 + c; g_view_columns[c].tex_col = c * 37; g_view_columns[c].cell = c * 53 + 7; g_view_columns[c].height = 999; }
    begin();
    for (s = 0; s < 6; s++) for (v = -40; v < 340; v += 3) {
        c = (v + 40) & 0xff; g_level_header.width = (short)(s & 1 ? 40 : 128);
        wt = tc = tr = cc = cr = -7777;
        interact_wall_hit_far(sizes[s], v, c, &wt, &tc, &tr, &cc, &cr);
        if (tr != -7777) found++;
        crc = t_crc_long(t_crc_long(t_crc_long(t_crc_long(t_crc_long(crc, wt), tc), tr), cc), cr);
        if (v % 60 == 2 || v == -40 || v == 338) { sprintf(id, "wallfar size=%x v=%d col=%d w=%d", sizes[s], v, c, g_level_header.width); t_line("%s -> tex=%x u=%d row=%d cell=%d,%d", id, wt, tc, tr, cc, cr); }
    }
    g_level_header.width = 40; t_line("wallfar.sweep found=%d crc=%08lx", found, crc); lg_dump("   log"); same("wallfar.sweep");
}

static void t_ring(void)
{
    int k, s, r; char id[80];
    for (s = 0; s < 6; s++) {
        reset(); g_ui_screen = (unsigned char)s; EXO(g_click_queue); begin();
        for (k = 0; k < 25; k++) ui_click_push(k * 3 + 0x10000 * (k == 2), 100 - k, k & 7);
        sprintf(id, "push screen=%d", s); t_line("%s tail=%d head=%d q0=%d,%d,%d q2=%d q18=%d,%d,%d q19=%d", id, g_click_queue.tail, g_click_queue.head, g_click_queue.q[0].x, g_click_queue.q[0].y, g_click_queue.q[0].flags,
            g_click_queue.q[2].x, g_click_queue.q[18].x, g_click_queue.q[18].y, g_click_queue.q[18].flags, g_click_queue.q[19].x);
        lg_dump("   log"); same(id);
    }
    reset(); g_click_queue.tail = 17; g_click_queue.head = 18; nex = 0; EXO(g_click_queue); begin();
    ui_click_push(1, 2, 3); ui_click_push(4, 5, 6); ui_click_push(7, 8, 9);
    t_line("push.wrap tail=%d head=%d q18=%d q19=%d q0=%d", g_click_queue.tail, g_click_queue.head, g_click_queue.q[18].x, g_click_queue.q[19].x, g_click_queue.q[0].x); same("push.wrap");
    reset(); g_click_queue.tail = 2; g_click_queue.head = 7; g_mouse_toggle_request = 1; g_cursor_busy = 0x1234; nex = 0; EXO(g_click_queue); EXO(g_mouse_toggle_request); EXO(g_cursor_busy); begin();
    ui_click_flush(); t_line("flush tail=%d head=%d request=%d busy=%d", g_click_queue.tail, g_click_queue.head, g_mouse_toggle_request, g_cursor_busy); lg_dump("   log"); same("flush");
    /* dispatch */
    for (s = 0; s < 7; s++) {
        static const int scr[7] = { 1, 4, 2, 0, 1, 3, 1 };
        reset(); g_ui_screen = (unsigned char)scr[s];
        if (s != 5) { g_click_queue.tail = 18; g_click_queue.head = 18; if (s != 6) { g_click_queue.head = 18; } }
        if (s < 5) for (k = 0; k < 3; k++) { r = g_click_queue.head; g_click_queue.q[r].x = (short)(s == 3 ? 0x150 + k : 10 + k); g_click_queue.q[r].y = (short)(s == 3 ? (k == 1 ? 0xa0 : 0x10) : 20 + k); g_click_queue.q[r].flags = (short)(1 + k); g_click_queue.head = (unsigned char)((r + 1) % 20); }
        if (s == 4) push_from_handler = 1;
        nex = 0; EXO(g_click_queue); exn(g_cursor_save_rects, 2); exn(g_cursor_save_rects_1, 2); exn(g_cursor_save_rects_2, 2); exn(g_cursor_save_rects_3, 2); begin();
        ui_click_dispatch();
        sprintf(id, "dispatch s=%d screen=%d", s, scr[s]);
        t_line("%s tail=%d head=%d rects=%d,%d,%d,%d", id, g_click_queue.tail, g_click_queue.head, *(short *)g_cursor_save_rects, *(short *)g_cursor_save_rects_1, *(short *)g_cursor_save_rects_2, *(short *)g_cursor_save_rects_3);
        lg_dump("   log"); same(id);
    }
}

static void t_picture(void)
{
    static const int ids[] = { 1, 4, 2, 3, 5, 6, 0 };
    static const int msq[][8] = { { 0, 0, 0 }, { 1, 1, 0, 0, 0, 1, 1, 0 }, { 0, 0, 1, 0 }, { 1, 0, 1, 0 } };
    static const int msn[] = { 3, 8, 4, 4 };
    static const int ksq[][6] = { { 1, 0 }, { 0, 0, 1, 1, 0 }, { 0, 1, 0 }, { 0, 1, 1, 0 } };
    static const int ksn[] = { 2, 5, 3, 4 };
    int k, i; char id[80];
    for (k = 0; k < 7 + 4; k++) {
        int sc = k < 7 ? 0 : k - 7;
        reset(); g_ui_screen = (unsigned char)(k & 1 ? 0 : 4); g_draw_page = k & 1; g_held_item = (short)(k == 3 ? 0x12 : -1); g_held_item_flag = (unsigned char)(k == 3);
        g_click_queue.tail = 3; g_click_queue.head = 9; g_mouse_toggle_request = 1; g_cursor_busy = 1;
        for (i = 0; i < msn[sc]; i++) ms[i] = msq[sc][i]; ms_n = msn[sc]; for (i = 0; i < ksn[sc]; i++) ks[i] = ksq[sc][i]; ks_n = ksn[sc];
        nex = 0; EXO(g_click_queue); EXO(g_mouse_toggle_request); EXO(g_cursor_busy); EXO(g_text_buf); begin();
        ui_show_picture(k < 7 ? ids[k] : 1);
        sprintf(id, "picture id=%d script=%d", k < 7 ? ids[k] : 1, sc);
        t_line("%s screen=%d page=%d tail=%d head=%d request=%d busy=%d", id, g_ui_screen, g_draw_page, g_click_queue.tail, g_click_queue.head, g_mouse_toggle_request, g_cursor_busy);
        dumpc("   log"); same(id);
    }
    { static const int ft[] = { 0x52, 0x71, 0x6e, 0x91, 0x10, 0x53 };
      for (k = 0; k < 6; k++) {
          reset(); nex = 0; EXO(g_click_queue); EXO(quest); begin(); fixture_show_picture(ft[k]);
          sprintf(id, "fixture type=%x", ft[k]); t_line("%s screen=%d q53=%d", id, g_ui_screen, quest[0x53]); dumpc("   log"); same(id);
      } }
}

static void scene_setup(int col, int row, int facing, int hour)
{
    PCOL = (short)col; PROW = (short)row; PCOLF = 0x1111; PROWF = 0x2222; g_party_facing = facing; g_time_of_day = (unsigned)hour << 16 | 0x0123;
    g_res_base_hud = 0x1000;
}
static void t_scene(void)
{
    /* column, row, facing, hour */
    static const int sc[][4] = {
        { 0x20, 0x10, 90, 2 }, { 0x20, 0x10, 87, 2 }, { 0x18, 0x10, 200, 0 }, { 0x20, 0x10, 300, 5 }, { 0x20, 0x10, 40, 2 }, { 0x20, 0x10, 0x52, 2 },
        { 0x17, 7, 270, 2 }, { 0x10, 7, 265, 2 }, { 0x10, 3, 0, 2 }, { 0x10, 3, 300, 1 }, { 0x10, 3, 100, 2 }, { 0x17, 0, 0x10a, 2 },
        { 0x20, 0x10, 0x10e, 2 }, { 0x20, 0x8, 0x5a, 2 }, { 0x10, 0x10, 0x111, 2 }, { 0x10, 2, 0x110, 23 },
        { 0x10, 0x10, 0x10e, 2 } };
    int k; char id[100];
    /* row phase arms are reached through the facing the column phase leaves (90 / 270): 180 -> already; the others
       through a direct scene where column phase leaves 270 then rows */
    for (k = 0; k < (int)(sizeof sc / sizeof sc[0]); k++) {
        reset(); scene_setup(sc[k][0], sc[k][1], sc[k][2], sc[k][3]);
        nex = 0; EXO(g_party_x); EXO(g_party_y); EXO(g_party_facing); EXO(g_time_of_day); EXO(g_view_overlay_mode); EXO(g_res_base_hud); begin();
        story_gather_relics_scene();
        sprintf(id, "scene k=%d col=%x row=%x facing=%d hour=%d", k, sc[k][0], sc[k][1], sc[k][2], sc[k][3]);
        t_line("%s -> col=%d row=%d facing=%d fr=%04x,%04x time=%08x overlay=%d", id, PCOL, PROW, g_party_facing, PCOLF, PROWF, g_time_of_day, g_view_overlay_mode);
        dumpc("   log"); same(id);
    }
}

static void sprites_case(const char *id, int x, int y, int fl)
{
    int r;
    nex = 0; EXO(g_view_draw_list); EXO(g_floor_items); EXO(g_level_header); EXO(g_held_item); EXO(g_held_item_flag); EXO(g_text_buf); EXO(g_pending_story_event);
    EXO(g_party_x); EXO(g_party_y); EXO(g_party_facing); EXO(g_time_of_day); EXO(g_view_overlay_mode); EXO(g_click_queue); EXO(quest); EXO(g_ui_screen); EXO(g_mouse_toggle_request); EXO(g_cursor_busy);
    begin(); r = interact_click_sprites(x, y, fl);
    t_line("%s -> %d held=%d,%d n=%d event=%x msg=\"%s\"", id, r, g_held_item, g_held_item_flag, g_level_header.n_floor_items, g_pending_story_event, g_text_buf);
    dumpc("   log"); same(id);
}
static void sprites_reset(void)
{
    reset(); g_res_base_hud = 0x1000; g_draw_page = 1; host_mask = 0x0f; talk_l[0] = 0x44; n_talk = 1; bys_l[0] = 0x45; bys_l[1] = 0x48; n_bys = 2; clickable_mask = 3; ks_n = 0;
    g_level_header.n_floor_items = 4;
    { int i; for (i = 0; i < 4; i++) g_floor_items[i].type = (unsigned short)(0x12 + i); }
}
#define D64 (32000 + 8 * 64)     /* scale level 64: box rows 64..176, columns col - 56 .. col + 56 (header 0) */
static void t_sprites(void)
{
    static const int relic[4] = { 0x87, 0x88, 0x74, 0xe9 };
    int k, j; char id[120];
    sprites_reset(); g_view_draw_count[0] = 1; sprites_case("sprites.empty", 100, 100, 1);
    sprites_reset(); g_view_draw_count[0] = 3; add_entry(0, 0, 100, D64, 0, 1, 2, 0); add_entry(0, 1, 100, D64, 0, 2, 2, 1); add_entry(0, 2, 100, D64, 0, 3, 2, 2);
    g_floor_items[3].type = 0x12; *(unsigned short *)((char *)&g_floor_items[3] + 0x14) = 0x400; sprites_case("sprites.floor front=idx3 ident", 100, 100, 1);
    sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 0, 2, 0); g_floor_items[0].type = 0x12; sprites_case("sprites.floor unident", 100, 100, 1);
    sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 0, 2, 0); g_floor_items[0].type = 0x33; *(unsigned short *)((char *)&g_floor_items[0] + 0x14) = 0x400; sprites_case("sprites.floor ring ident", 100, 100, 1);
    sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 0, 2, 0); g_floor_items[0].type = 0x13; *(unsigned short *)((char *)&g_floor_items[0] + 0x14) = 0x400; sprites_case("sprites.floor plain ident", 100, 100, 1);
    sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 0, 2, 0); sprites_case("sprites.floor nobutton", 100, 100, 2);
    for (k = 0; k < 8; k++) {
        static const int pt[8][2] = { { 63, 100 }, { 64, 100 }, { 176, 100 }, { 177, 100 }, { 100, 43 }, { 100, 44 }, { 100, 156 }, { 100, 157 } };
        sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 0, 2, 0);
        sprintf(id, "sprites.edge x=%d y=%d", pt[k][0], pt[k][1]); sprites_case(id, pt[k][0], pt[k][1], 1);
    }
    sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 20, D64, 0, 0, 2, 0); sprites_case("sprites.leftedge col=20 y=30", 100, 30, 1);
    sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, 32000 + 8 * 0x1d, 0, 0, 2, 0); sprites_case("sprites.toosmall", 100, 100, 1);
    sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, 32000 + 8 * 0x1e, 0, 0, 2, 0); sprites_case("sprites.minscale", 120, 100, 1);
    /* front missile / unclickable fixture skipped, unknown kind skipped */
    sprites_reset(); g_view_draw_count[0] = 4; add_entry(0, 0, 100, D64, 0, 1, 2, 0); add_entry(0, 1, 100, D64, 0, 0, 3, 3); add_entry(0, 2, 100, D64, 0, 5, 1, 2); add_entry(0, 3, 100, D64, 0, 0, 4, 1);
    g_fixtures[5].type = 0x77; sprites_case("sprites.skip missile,fixture,kind4", 100, 100, 1);
    /* page: list on page 1 when g_draw_page is 0 */
    sprites_reset(); g_draw_page = 0; g_view_draw_count[1] = 1; add_entry(1, 0, 100, D64, 0, 2, 2, 0); sprites_case("sprites.page1", 100, 100, 1);
    /* a missing order: orders 0 and 5 of 2 entries; rank 1 selects entry 2 (past the list) */
    sprites_reset(); g_view_draw_count[0] = 2; add_entry(0, 0, 300, D64, 0, 0, 2, 0); add_entry(0, 1, 300, D64, 0, 1, 2, 5); add_entry(0, 2, 100, D64, 0, 2, 2, 9);
    sprites_case("sprites.ordergap", 100, 100, 1);
    /* relics */
    for (k = 0; k < 5; k++) {
        sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 1, 2, 0); g_floor_items[1].type = (unsigned short)relic[k & 3];
        n_has = 0; for (j = 0; j < 4; j++) if (j != (k & 3) && !(k == 4 && j == 2)) has_items[n_has++] = relic[j];
        PCOL = 0x17; PROW = 7; g_party_facing = 0x10e; g_time_of_day = 0x20000;
        sprintf(id, "sprites.relic item=%x has=%d", relic[k & 3], n_has); sprites_case(id, 100, 100, 1);
    }
    for (k = 0; k < 6; k++) {
        sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 1, 2, 0); g_floor_items[1].type = (unsigned short)(k < 2 ? 0x61 : k < 4 ? 0x62 : 0x63);
        quest[0x8f] = k & 1; has_items[0] = 0x35; n_has = 1; sprintf(id, "sprites.piece item=%x q8f=%d", g_floor_items[1].type, k & 1); sprites_case(id, 100, 100, 1);
    }
    /* 4.S7: a three-digit enchantment (the inline copy of str_int_to_dec's text); the pieces without item 0x35 in the party */
    sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 0, 2, 0); g_floor_items[0].type = 0x5a; *(unsigned short *)((char *)&g_floor_items[0] + 0x14) = 0x400; ITEM(0x5a)[0x37] = 123;
    sprites_case("sprites.floor3 enchant=123 ident", 100, 100, 1); ITEM(0x5a)[0x37] = 0;
    /* 4.V6: the same with the text buffer full behind the name: the terminating byte of the inline copy of " +" decides
       where the enchantment's digits go (its loop's last jump, +0x1ac, survived with a zeroed buffer) */
    sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 0, 2, 0); g_floor_items[0].type = 0x5a; *(unsigned short *)((char *)&g_floor_items[0] + 0x14) = 0x400; ITEM(0x5a)[0x37] = 123;
    memset(g_text_buf, 'x', 120);
    sprites_case("sprites.floor3x enchant=123 ident text=x", 100, 100, 1); ITEM(0x5a)[0x37] = 0;
    for (k = 0; k < 2; k++) {
        sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 1, 2, 0); g_floor_items[1].type = (unsigned short)(0x61 + k); n_has = 0;
        sprintf(id, "sprites.piece0 item=%x has35=0", 0x61 + k); sprites_case(id, 100, 100, 1);
    }
    /* monsters: type 0x44 talk target, 0x45 / 0x48 bystander (0x48 greeted), 0x40..0x43 hostile, 0x46 neither */
    { static const int mt[][6] = { /* type, fl, absent, level, usable, attack */
          { 0x44, 1, 0, 64, 1, 1 }, { 0x44, 2, 0, 64, 1, 1 }, { 0x45, 1, 0, 64, 1, 1 }, { 0x48, 1, 0, 64, 1, 1 }, { 0x48, 0, 0, 64, 1, 1 }, { 0x46, 1, 0, 64, 1, 1 },
          { 0x41, 1, 1, 64, 1, 1 }, { 0x41, 1, 0, 0x38, 1, 1 }, { 0x41, 1, 0, 0x39, 1, 1 }, { 0x42, 1, 0, 64, 0, 1 }, { 0x42, 1, 0, 64, 1, 0 }, { 0x43, 2, 0, 64, 1, 1 } };
      for (k = 0; k < 12; k++) {
          sprites_reset(); g_view_draw_count[0] = 2; add_entry(0, 0, 100, 32000 + 8 * mt[k][3], 0, 4, 0, 1); add_entry(0, 1, 100, D64, 0, 2, 2, 0);
          MTYPE(4) = (unsigned short)mt[k][0]; if (mt[k][2]) MFLAGB(4) = 0x02; usable_r = mt[k][4]; attack_r = mt[k][5]; g_active_hand = (unsigned char)(k % 8);
          sprintf(id, "sprites.monster type=%x fl=%d absent=%d level=%d usable=%d attack=%d hand=%d", mt[k][0], mt[k][1], mt[k][2], mt[k][3], mt[k][4], mt[k][5], k % 8);
          sprites_case(id, 100, 100, mt[k][1]);
      } }
    /* fixtures: clickable 0x50 / 0x51 (no picture), 0x10 (no picture), 0x52 not in mask -> 0x52 via its own test below */
    sprites_reset(); g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 7, 1, 0); g_fixtures[7].type = 0x10; sprites_case("sprites.fixture type=10", 100, 100, 0);
    sprites_reset(); clickable_mask = 7; g_view_draw_count[0] = 1; add_entry(0, 0, 100, D64, 0, 7, 1, 0); g_fixtures[7].type = 0x52; sprites_case("sprites.fixture type=52", 100, 100, 1);
}

static void click_case(const char *id, int x, int y, int fl)
{
    nex = 0; EXO(g_view_draw_list); EXO(g_floor_items); EXO(g_level_header); EXO(g_held_item); EXO(g_held_item_flag); EXO(g_text_buf); EXO(g_pending_story_event);
    EXO(g_click_queue); EXO(quest); EXO(g_ui_screen); EXO(g_mouse_toggle_request); EXO(g_cursor_busy); EXO(g_party); EXO(g_opt_step_movement); EXO(g_party_facing);
    EXO(g_party_x); EXO(g_party_y); exn(D.obj, sizeof D.obj); EXO(g_doors_moving);
    begin(); interact_click(x, y, fl);
    t_line("%s held=%d,%d step=%d obj=%02x,%02x,%02x,%02x n=%d", id, g_held_item, g_held_item_flag, g_opt_step_movement, D.obj[1], D.obj[6], D.obj[7], D.obj[2], g_level_header.n_floor_items);
    dumpc("   log"); same(id);
}

static void click_reset(void)
{
    sprites_reset(); g_view_draw_count[0] = 0; g_view_draw_count[1] = 0; g_draw_page = 0;
    PCOL = 5; PROW = 7; PCOLF = 0x1234; PROWF = 0x4321; g_party_facing = 90;
}
static void t_click(void)
{
    static const short boxes[21][4] = {
        { 4, 0x20, 0x103, 0x11f }, { 0x114, 4, 0x133, 0x13 }, { 0x114, 0x15, 0x133, 0x23 }, { 0x114, 0x25, 0x133, 0x34 }, { 0x138, 4, 0x187, 0x33 },
        { 0x114, 0x39, 0x133, 0x48 }, { 0x114, 0x4a, 0x133, 0x58 }, { 0x114, 0x5a, 0x133, 0x69 }, { 0x138, 0x39, 0x187, 0x68 }, { 0x114, 0xd7, 0x133, 0xe6 },
        { 0x114, 0xe8, 0x133, 0xf6 }, { 0x114, 0xf8, 0x133, 0x107 }, { 0x138, 0xd7, 0x187, 0x106 }, { 0x114, 0x10c, 0x133, 0x11b }, { 0x114, 0x11d, 0x133, 0x12b },
        { 0x114, 0x12d, 0x133, 0x13c }, { 0x138, 0x10c, 0x187, 0x13b }, { 0x138, 0x34, 0x187, 0x38 }, { 0x138, 0x107, 0x187, 0x10b }, { 0x113, 0x8c, 0x121, 0xb3 },
        { 0x124, 0x7e, 0x187, 0xc3 } };    /* a copy of g_click_boxes for the centre points (the module's table decides) */
    int k, p, x, y, c; char id[140];
    click_reset(); click_case("click.none (0,0)", 0, 0, 1);
    click_reset(); click_case("click.none (0x190,0x150)", 0x190, 0x150, 1);
    for (p = 0; p < 2; p++) for (k = 1; k <= 20; k++) {
        if (p && k != 17 && k != 18) continue;
        click_reset(); g_spellpanel_open[0] = (unsigned char)p; g_spellpanel_open_1 = (unsigned char)p;
        x = (boxes[k][0] + boxes[k][2]) / 2; y = (boxes[k][1] + boxes[k][3]) / 2;
        sprintf(id, "click.box %d panels=%d (%x,%x)", k, p, x, y); click_case(id, x, y, 1 + 8 * (k == 4));
    }
    /* box 0 */
    x = 0x60; y = 0x80; c = y - 0x20;
    click_reset(); click_case("click.view other-button", x, y, 2);
    click_reset(); g_held_item = 0x12; g_held_item_flag = 1; g_level_header.n_floor_items = 2; click_case("click.view held x>bc (drop)", 0xc0, y, 1);
    click_reset(); g_held_item = 0x12; click_case("click.view held x=bc no wall (throw)", 0xbc, y, 1);
    click_reset(); click_case("click.view no wall (walk)", x, y, 1);
    click_reset(); g_view_draw_count[1] = 1; add_entry(1, 0, c, D64, 0, 1, 2, 0); click_case("click.view sprite (floor item)", 100, y, 1);
    click_reset(); g_view_columns[c].height = 0x2c * 8 + 7; g_held_item = 0x13; click_case("click.view wall 0x2c (miss, throw)", x, y, 1);
    /* far wall: size 0x80 >= tile count 0x60: interact_wall_hit_far on column c (cell 7 * 40 + 5) */
    for (k = 0; k < 9; k++) {
        static const char *nm[9] = { "no object", "door ok", "door blocked", "switch", "switch miss", "lock", "lock miss", "picture", "kind 3" };
        static const unsigned char ob[9][10] = { { 0 }, { 1, 5, 0, 0, 7, 5, 0, 0 }, { 1, 1, 0, 0, 7, 5, 0, 0 }, { 2, 4, 9, 0, 7, 5 }, { 2, 4, 9, 0, 7, 5 }, { 4, 4, 0x11, 0, 0, 0, 0x6a },
                                                  { 4, 4, 0x11, 0, 0, 0, 0x6a }, { 10, 0, 0, 0, 0, 0, 0, 0, 0, 4 }, { 3 } };
        click_reset(); g_held_item = (short)(k == 8 ? 0x12 : -1);
        g_view_columns[c].height = 0x80 * 8; g_view_columns[c].cell = 7 * 40 + 5; g_view_columns[c].tex_col = 0x20 << 6;
        g_view_columns[c].tex_wall = k == 3 ? 0x64 : k == 4 ? 0x65 : 0x15b; if (k == 4) g_view_columns[c].tex_col = 0x10 << 6; if (k == 6) g_view_columns[c].tex_col = 0x30 << 6;
        memcpy(D.obj, ob[k], 10); if (k) { obj_x = 5; obj_y = 7; }
        sprintf(id, "click.view far %s", nm[k]); click_case(id, k == 3 || k == 4 ? 67 : 0x80, y, 1);
    }
    /* near wall: size 0x40 < tile count: view_pick_wall_point */
    for (k = 0; k < 4; k++) {
        click_reset(); g_view_columns[c].height = 0x40 * 8; pick_wt = 0x64; pick_tc = k == 1 ? -1 : 0x20; pick_tr = 0x20; pick_cc = 9; pick_cr = 11; if (k != 2) { obj_x = 9; obj_y = 11; }
        D.obj[0] = 2; D.obj[1] = 0x04; D.obj[2] = 0x21; D.obj[4] = 11; D.obj[5] = 9; if (k == 3) g_held_item = 0x12;
        sprintf(id, "click.view near k=%d tc=%d obj=%d held=%d", k, pick_tc, k != 2, g_held_item); click_case(id, x, y, 1);
    }
    /* step mode on and off through box 19 */
    click_reset(); g_opt_step_movement = 1; click_case("click.box 19 step on->off", (boxes[19][0] + boxes[19][2]) / 2, (boxes[19][1] + boxes[19][3]) / 2, 1);
}

int main(void)
{
    t_check("region m307e8.data", t_region("m307e8.data", &dlo, &dhi), 1);
    if (!t_region("m307e8.bss", &blo, &bhi)) blo = bhi = 0;
    t_check("sizeof party_member", sizeof(struct party_member), 0x248);
    t_check("sizeof ctype", sizeof(struct ctype), 10);
    t_check("sizeof sent", sizeof(struct sent), 22);
    t_check("sizeof cring", sizeof(struct cring), 122);
    setup_tables();
    t_lock(); t_switch(); t_member(); t_hand(); t_drop(); t_npc(); t_box(); t_wallfar(); t_ring(); t_picture(); t_scene(); t_sprites(); t_click();
    return t_done();
}
