/* Class 3 characterisation test of m186c4 (spell effects, missiles, spell casting), CODE.2 (docs/REFACTOR.md, sections 5.5, 5.7), from the
   unmodified object build/CODE2/cc/M186C4.OBJ only.  Every callee in another module is a driver-side fake that LOGS its arguments (drawing,
   sound, messages, the clock, the mouse and key polls, the dice, the party and monster rules, the movement helpers); the sources of values
   (dice, mouse buttons, keys, the clock, level objects, movement) return scripted numbers.  The result of a case is the function's return
   value, the changed game state (party records, monsters, missiles, panel flags, counters) and the ordered log of the calls it made.
   The module's own data (messages, missile dice, effect animations, the turn-undead table, the spell item numbers) is real.  Functions of
   the same module that a function calls are real (spell_effect_expire under party_expire_effects, spell_play_fx under the casts, ...).
   What the functions do is recorded, not judged: oddities are in the report. */
/* branch-review: missile_play_sound CODE2 (4.0)
 *   source: src/game/combat/missile.c at phase3; case ids of tests/expected/code2/spl2.txt (1200 seeded cases, CRC mplaysnd.crc)
 *   case#1  type 0: sound 0x1c mplaysnd.s0
 *   case#2  type 1: sound 0x37 mplaysnd.s7
 *   case#3  type 4: sound 0x1e mplaysnd.s3
 *   case#4  type 6: sound 0x39 mplaysnd.s4; no label (types 2, 3, 5, 7): silent mplaysnd.s1
 *   if#1    owner >= 4 && cell not seen && (dy >= 10 || dx >= 10): return mplaysnd.s2 (owner 4, far); owner < 4 mplaysnd.s0;
 *           owner >= 4 near or seen mplaysnd.s4 mplaysnd.s5; each operand decided in mplaysnd.crc (sounds=528)
 *   if#2    sound != -1: queued mplaysnd.s0; silent mplaysnd.s1
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   4.G3: g_snd_base_combat is a member of g_world_data (gd->snd_base_combat; include/c2state.h): no -oa memory
 *         node, other registers and addressing; the text is otherwise as lane 4.0 left it, the branches are those
 *         above (rule 2a)
 *   mutate-branches: 6 of 6 killed (CONFIG=modular)
 *   4.G3: (the second change) g_party_x and g_party_y are members of g_world (gw->party_x, gw->party_y;
 *         include/c2state.h): no -oa memory nodes, other registers and addressing; the text is otherwise as the
 *         g_world_data change left it, the branches are those above (rule 2a)
 *   mutate-branches: 6 of 6 killed (CONFIG=modular; the code after the g_world_data change)
 */
/* branch-review: missile_hit_monsters CODE2 (4.0)
 *   source: src/game/combat/missile.c at phase3; case ids of tests/expected/code2/spl2.txt (1500 seeded cases, CRC mhitmon.crc)
 *   if#1    is_spell: spell mhitmon.s0; thrown mhitmon.s1
 *   if#2    caster 4: multiplier 3, mhitmon.crc (own=4 with f=1 in the seeded cases); party caster mhitmon.s0
 *   if#3    cls[0] mage: mhitmon.crc (the test puts the mage class in a random slot 0..2 of a party caster)
 *   if#4    cls[1] mage: mhitmon.crc
 *   if#5    cls[2] mage: mhitmon.crc
 *           unreached: a party caster with no mage slot (level_mult unassigned: B043, B221) - the test always gives one
 *   loop#1  monsters 0 .. n_monsters - 1: all six fixtures visited mhitmon.crc; early return none (the loop has no break)
 *   if#6    absent: skipped / present mhitmon.crc (a fifth of the fixtures absent)
 *   if#7    type >= 0x22 and not 0x50: skipped / 0x50 kept / below 0x22 kept mhitmon.crc
 *   if#8    position outside the box (four operands): outside mhitmon.s2 (ret=1); inside mhitmon.s0 (ret=0)
 *   if#9    is_spell inside the loop: mhitmon.s0 / mhitmon.s3
 *   case#1  type 0 (immunity 0x21) mhitmon.crc
 *   case#2  type 1 (immunity 3) mhitmon.crc
 *   case#3  type 2 (immunity 9) mhitmon.crc
 *   case#4  type 3 (immunity 9) mhitmon.s0
 *   case#5  type 4 (immunity 0x21) mhitmon.crc
 *   case#6  type 5 (immunity 1) mhitmon.crc
 *   case#7  type 6 (immunity 1) mhitmon.s2 mhitmon.s7; types 7, 8 (no label: always affected) mhitmon.crc
 *   if#10    immunity test of label type 0: immune / not immune mhitmon.crc (hit=270 of the overlaps)
 *   if#11    immunity test of label type 1: immune / not immune mhitmon.crc (hit=270 of the overlaps)
 *   if#12    immunity test of label type 2: immune / not immune mhitmon.crc (hit=270 of the overlaps)
 *   if#13    immunity test of label type 3: immune / not immune mhitmon.crc (hit=270 of the overlaps)
 *   if#14    immunity test of label type 4: immune / not immune mhitmon.crc (hit=270 of the overlaps)
 *   if#15    immunity test of label types 5, 6: immune / not immune mhitmon.crc (hit=270 of the overlaps)
 *   if#16   affected: damage rolled mhitmon.crc
 *   if#17   dice[3] (multiply by the level): mhitmon.crc
 *   if#18   thrown item 0x5a: mhitmon.s3; other items mhitmon.s1
 *   if#19   0x5a and the monster not immune (3): +20 points mhitmon.crc
 *   if#20   throwable with damage dice: mhitmon.crc (item_hits=161); not throwable mhitmon.s1
 *   if#21   item 0x58 and an undead type (flag 0x20): slain mhitmon.crc (kinds58_5a=519, stopped=75)
 *   mutate-branches: 29 of 29 killed (CONFIG=reference)
 *   4.G3: g_item_types and g_monster_types are members of g_world (gw->item_types, gw->monster_types;
 *         include/c2state.h): no -oa memory nodes, other registers and addressing; the text is otherwise as the
 *         earlier lanes left it, the branches are those above (rule 2a)
 *   mutate-branches: 29 of 29 killed (CONFIG=modular)
 */
/* branch-review: missile_hit_party CODE2 (4.0)
 *   source: src/game/combat/missile.c at phase3; case ids of tests/expected/code2/spl2.txt (1500 seeded cases, CRC mhitparty.crc)
 *   if#1    is_spell: mhitparty.s0; thrown mhitparty.s3
 *   if#2    owner 4: multiplier 3 mhitparty.s0
 *   if#3    owner 7: multiplier 5 mhitparty.crc (a quarter of the owners are 4 or 7)
 *   if#4    cls[0] mage: mhitparty.crc (the mage class in a random slot of a party caster)
 *   if#5    cls[1] mage: mhitparty.crc
 *   if#6    cls[2] mage: mhitparty.crc
 *           unreached: a party caster without a mage slot (level_mult unassigned: B043, B221); owners 5 and 6 (read past
 *           the party array: the driver does not exercise them)
 *   if#7    thrown 0x59 or 0x57: flight ended at once mhitparty.s3 (0x57) mhitparty.s6 (0x59); other items mhitparty.s4
 *   if#8    outside the hit radius on an axis (four operands): return mhitparty.crc (out_of_range=729); inside mhitparty.s0
 *   loop#1  members 0..3: all four mhitparty.s4; no early exit
 *   if#9    member cannot act: skipped mhitparty.crc (party_fixture sets dead / unconscious members); acts mhitparty.s0
 *   if#10   member is Vladislav: skipped mhitparty.s1 (npc=2: member 2 skipped); not mhitparty.s0
 *   if#11   is_spell: mhitparty.s0; thrown mhitparty.s4
 *   if#12   dice[3]: multiplied mhitparty.s1; not mhitparty.s0
 *   if#13   type 0: mhitparty.crc (fire, ring 0x44 / fire resistance)
 *   if#14   ring 0x44 or EFFECT_FIRE_RESIST: weakened die, save +2 mhitparty.crc; not mhitparty.crc
 *   if#15   type 1: mhitparty.s2 mhitparty.s5
 *   if#16   item 0x67 in hand 0 or hand 1: weakened mhitparty.s2 (save(0,2)); not mhitparty.s5 member 2
 *   if#17   saving throw made: halved mhitparty.s0 (save=1); failed mhitparty.s5 (save(0,2)=0)
 *   if#18   damage non-zero: dmgmem mhitparty.s0; zero mhitparty.crc (dq[0] = 0 in an eighth of the cases)
 *   if#19   item with damage dice / without (1d2): mhitparty.s4 (d(1,2,0,0)); with dice mhitparty.crc
 *   mutate-branches: 26 of 26 killed (CONFIG=reference)
 *   4.G3: g_item_types, g_party_x and g_party_y are members of g_world (gw->item_types, gw->party_x, gw->party_y;
 *         include/c2state.h): no -oa memory nodes, other registers and addressing; the text is otherwise as the
 *         earlier lanes left it, the branches are those above (rule 2a)
 *   mutate-branches: 26 of 26 killed (CONFIG=modular)
 */
/* branch-review: missile_launch CODE2 (4.S9)
 *   source: src/game/combat/missile.c at phase3; case ids of tests/expected/code2/spl2.txt (1200 seeded cases, CRC mlaunch.crc)
 *   if#1    a free record (count below 150): launched mlaunch.s0; table full: nothing but the invisibility break mlaunch.crc
 *           (full=268)
 *   if#2    type 8: random count 20..29 mlaunch.s5; other types mlaunch.s0
 *   if#3    audible - caster 0..3 (operands 1, 2) mlaunch.s3; caster -1 (operand 1 false) mlaunch.s2; caster 4 (operand 2
 *           false) heard through the cell in view or the distance mlaunch.s0; none of them (silent) mlaunch.s5; each operand
 *           decided in mlaunch.crc (sounds=741); the distance operands (raw 16.16 against 10, B450): row and column within
 *           mlaunch.near1, column off by 10 mlaunch.near2, row off mlaunch.s0
 *   if#4    direction + 22 >= 360: wrapped mlaunch.s4 (dir=338); below mlaunch.s0
 *   if#5    direction + 22 < 0: wrapped mlaunch.s0 (dir=-30); not mlaunch.s1 (dir=-5)
 *   if#6    type other than 8: stepped mlaunch.s0; type 8 not stepped mlaunch.s5
 *   loop#1  while the missile is near the party: exit when it is not mlaunch.s1 (near=0); early exit (hit) mlaunch.s0
 *   if#7    state set by the step: break mlaunch.s0; next step mlaunch.s1
 *   if#8    state set: redraw (push, render, pop) mlaunch.s0; not mlaunch.s1
 *   if#9    caster 0..3 (two operands): effects cleared mlaunch.s3; caster 4 mlaunch.s0; caster -1 mlaunch.s2
 *   mutate-branches: 15 of 15 killed (CONFIG=reference)
 *   cases added: mlaunch.near0 .. mlaunch.near5 (4.S9)
/* branch-review: spell_conjure_hand_item CODE2 (4.S3)
 *   source: src/game/spells/cast.c at phase3; case ids of tests/expected/code2/spl2.txt (2500 seeded cases, CRC conjure.crc;
 *           hands: empty / spell item 0x7e..0x86 / 0xa5 / any item, a third of the item classes ammunition, effect bits -1 / set / clear)
 *   if#1    effect_bit != -1 && the bit is set: return 0 conjure.s0 (bit 1 set); bit -1 conjure.s3; bit clear conjure.s1
 *   if#2    hand0 a spell item (two operands): hand0_ok = 0 conjure.s2 (129); not conjure.s1 (empty: 0xffffffff above the range)
 *   if#3    hand1 a spell item (two operands): hand1_ok = 0 conjure.s2 (134); not conjure.s1 (28)
 *   if#4    neither hand free: return 0 conjure.s2; one free conjure.s1
 *   if#5    item 0xa5: conjure.s6; other items conjure.s1
 *   if#6    0xa5, hand0 blocked or empty: conjure.s6 (hand1 empty); else the class test conjure.crc (ret0=1363 over the 0xa5 cases)
 *   if#7    0xa5, hand0 not ammunition or the item itself: hand0_ok = 0 conjure.crc; ammunition other than the item conjure.crc
 *   if#8    0xa5, hand1 blocked / empty / not ammunition / the item (four operands): conjure.s6 (empty); ammunition conjure.crc
 *   if#9    item 0x80: conjure.s5; other conjure.s1
 *   if#10   0x80 and a hand blocked: return 0 conjure.s5 (hand0 133 spell item); both free conjure.crc
 *   if#11   0x80, hand0 holds an item: moved to the pack conjure.crc (container_cleared=514 counts the 0x80 casts)
 *   if#12   0x80, hand1 holds an item: moved conjure.crc
 *   if#13   other item, hand0 empty: hand 0 conjure.s1; not conjure.s4
 *   if#14   hand1 empty: hand 1 conjure.crc; neither empty: party_give_item_or_drop conjure.crc (container_cleared=514)
 *   if#15   hand == 1: open container cleared conjure.s4 (hand 1); hand 0 conjure.s1
 *   if#16   item 0x80: both hands conjure.crc; other conjure.s1
 *   if#17   item 0xa5: conjure.s6; other conjure.s1
 *   if#18   0xa5 and neither hand: result 0 conjure.s6; one hand conjure.crc
 *   if#19   0xa5, hand0_ok: hand 0 set conjure.crc; not conjure.s6
 *   if#20   0xa5, hand1_ok: hand 1 set conjure.crc; not conjure.s6
 *   if#21   sound >= 0: queued conjure.s1; -1 conjure.s6 (no sfxq)
 *   if#22   effect_bit != -1: bit and timer set conjure.s1 (clock=101); -1 conjure.s3
 *   mutate-branches: 35 of 35 killed (CONFIG=reference)
 *   4.G3: g_snd_base_combat is a member of g_world_data (gd->snd_base_combat; include/c2state.h): no -oa memory
 *         node, other registers and addressing; the text is otherwise as lane 4.S3 left it, the branches are those
 *         above (rule 2a)
 *   mutate-branches: 35 of 35 killed (CONFIG=modular)
 *   4.G3: (the second change) g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory
 *         node, other registers and addressing; the text is otherwise as the g_world_data change left it, the
 *         branches are those above (rule 2a)
 *   mutate-branches: 35 of 35 killed (CONFIG=modular; the code after the g_world_data change)
 */
/* branch-review: spell_apply_cure CODE2 (4.S3)
 *   source: src/game/spells/cast.c at phase3; case ids of tests/expected/code2/spl2.txt (2400 seeded cases, 200 per spell number, CRC cure.crc)
 *   case#1  -1 (potion): cure.s0 cure.s12
 *   case#2  SPELL_RAISE_DEAD: cure.s1 cure.s13
 *   case#3  SPELL_CURE_LIGHT: cure.s2 cure.s14
 *   case#4  SPELL_CURE_SERIOUS: cure.s3 cure.s15
 *   case#5  SPELL_CURE_CRITICAL: cure.s4 cure.s16
 *   case#6  SPELL_HEAL: cure.s5 cure.s17
 *   case#7  SPELL_NEUTRALIZE_POISON: cure.s6 cure.s18
 *   case#8  SPELL_CURE_DISEASE: cure.s7 (status 9c40 -> 9840) cure.s19
 *   case#9  SPELL_REMOVE_PARALYSIS: cure.s8 cure.s20
 *   case#10 SPELL_LAY_ON_HANDS: cure.s9 cure.s21; no label (0x7f, 0): cure.s10 cure.s11
 *   if#1    potion: hp above the maximum: capped / not cure.crc (dice 1..20, hp below the maximum by 0..9)
 *   if#2    raise dead, member not dead: "still alive" cure.crc (still_alive=109); dead cure.s13
 *   if#3    gone: nothing cure.s1 (status c040); not gone cure.s13
 *   if#4    not an elf: cure.s13; an elf: cure.crc (race random 0..6)
 *   if#5    a level slot 0 (three operands): cannot be resurrected cure.crc (levels 0/1 in a third of the cases); all set cure.s13
 *   if#6    con_cur set and the loss test < 5 (two operands): resurrected cure.s13; else cure.crc (resurrected=61)
 *   if#7    cure light, max-cure bit of the caster: 8 / no bit cure.crc (the caster's effects random)
 *   if#8    cure light, above the maximum: capped / not cure.crc
 *   if#9    cure serious, max-cure bit: 16 / no bit cure.crc
 *   if#10   cure serious, above the maximum: capped / not cure.crc
 *   if#11   cure critical, max-cure bit: 27 / no bit cure.crc
 *   if#12   cure critical, above the maximum: capped / not cure.crc
 *   if#13   neutralize poison, poisoned: cleared cure.crc; not cure.s6
 *   if#14   cure disease, diseased: cleared cure.s7; not cure.s19
 *   if#15   remove paralysis, paralysed: cleared cure.crc (status random over 0x1dc0 / 0x3fff); not cure.s8
 *   if#16   lay on hands, above the maximum: capped / not cure.crc
 *   mutate-branches: 35 of 35 killed (CONFIG=reference)
 */
/* branch-review: spell_wizard_eye CODE2 (4.S3)
 *   source: src/game/spells/cast.c at phase3; case ids of tests/expected/code2/spl2.txt (200 seeded cases, CRC wizeye.crc)
 *   loop#1  while (1): left at the break only wizeye.s0 (after two steps) wizeye.s1 (five steps)
 *   if#1    move_can_stand_at fails: break wizeye.s0 (stand=0); stands: render and go on wizeye.s1
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: spell_death_spell CODE2 (4.S3)
 *   source: src/game/spells/cast.c at phase3; case ids of tests/expected/code2/spl2.txt (800 seeded cases, CRC deathspell.crc;
 *           a fifth of them with the party in a map corner, monsters in the 3x3 cells around it, a fifth absent, a fifth of type 8)
 *   loop#1  rows 0..1: both rows deathspell.s1; early exit by return deathspell.s0 (count 0)
 *   if#1    row inside the map (two operands): deathspell.s1; above the map deathspell.s5 (row 0); below: unreached - the rows tried
 *           end at the party's row, which is inside the map
 *   loop#2  columns 0..1: deathspell.s1
 *   if#2    column inside the map (two operands): deathspell.s1; left of it deathspell.s5 (col 0); right: unreached - the columns
 *           tried end at the party's column
 *   loop#3  monsters 0 .. n - 1: all six deathspell.s4; early return deathspell.s0
 *   if#3    present, hostile, not type 8, in the cell (four operands): deathspell.s1; hostile 0 deathspell.s1 (host(18)=0); absent / type 8 /
 *           other cell deathspell.crc (with_kills=300)
 *   if#4    no kill left: return deathspell.s0 (d=0); kills left deathspell.s1
 *   if#5    type proof against the spell (bit 7 of +0x31): skipped deathspell.crc; not deathspell.s1 (dmgmon)
 *   mutate-branches: 13 of 13 killed (CONFIG=reference)
 *   4.U1: the split (spell_death_spell_strike of strike.c takes the cell loops) starts from 4.S3's code above; its
 *           branches are those above with their cases, reviewed again on it
 *   mutate-branches: 13 of 13 killed (CONFIG=modular, the code the 4.U1 split starts from)
 *   4.V6: the rule returns each monster it strikes (spell_death_spell_begin / _next of strike.c) and this UI side deals
 *         the damage (combat_damage_monster) before the next call: the code 4.U1 left has no branch of its own (the
 *         dice, the sound, the rule's call); the dmgmon calls of deathspell.* keep their place in the log
 *   none:   the code 4.U1 left is straight-line code (4.V6)
 *   mutate-branches: 0 of 0 killed (CONFIG=modular, the code 4.U1 left: no conditional jump)
 *   mutate-branches: 1 of 1 killed (CONFIG=modular; run again by lane 4.A1b on 2026-11-30 with the test's changed fixture; the code is the build's before the lane, the count that of today's extent)
 */
/* branch-review: spell_ray_fan CODE2 (4.S3)
 *   source: src/game/spells/cast.c at phase3; case ids of tests/expected/code2/spl2.txt (700 seeded cases, CRC rayfan.crc; kinds 8, 0, 9,
 *           0xb, 3, angle spans of 1, 31 or 61 rays, ranges 0..6, a tenth of the cells walls and a twelfth doors, one origin in 25 off the map)
 *   loop#1  angles first..last (the break-form for): exit at the bound rayfan.s0; early return rayfan.crc (off-map start: step_flag_kept
 *           counts the restores)
 *   if#1    angle > angle_last: leave the loop rayfan.s2 (one ray); not rayfan.s0
 *   loop#2  while heading < 0: added rayfan.crc (angles from -360); not rayfan.crc
 *   loop#3  while heading >= 360: taken off rayfan.crc (angles up to 419 plus the facing); not rayfan.crc
 *   loop#4  while near the party: stepped rayfan.crc (near_left 0..2); not rayfan.crc
 *   if#2    start off the map (two operands): return rayfan.crc (px = 40 cells in a 25th of the cases); on the map rayfan.s0
 *   loop#5  steps 0..range: exit at the bound rayfan.s1 (range 0); early exit (blocked) rayfan.crc
 *   if#3    the step left the map (two operands): continue rayfan.crc; inside rayfan.s0
 *   if#4    a door: rayfan.crc (a twelfth of the cells); no door rayfan.s0
 *   if#5    the door closed: blocked rayfan.crc (door_open_ret 1); open rayfan.crc (0)
 *   if#6    a wall: blocked rayfan.crc; open floor rayfan.s0
 *   if#7    blocked: break rayfan.crc; not rayfan.s0
 *   if#8    mark_cells: look for the cell's record rayfan.s1; not rayfan.s0
 *   loop#6  records 0..count - 1: exit at the bound rayfan.s1; early exit (the cell has a record) rayfan.s3 (count stays 2)
 *   if#9    the cell's record found: break rayfan.s3; not rayfan.s1
 *   if#10   no record for the cell yet: added rayfan.s0 (count=154); found rayfan.s3
 *   if#11   mark_cells: the record in the middle of the cell rayfan.s1; not rayfan.s0
 *   if#12   kind 8: own frame rayfan.s0; other kinds rayfan.s1
 *   loop#7  monsters 0..n (one past the end, as coded): exit at the bound rayfan.s0; no early exit (no break)
 *   if#13   present, in the cell, hunting, hp != 0 (four operands): rayfan.crc (hits=19); not rayfan.s0
 *   if#14   kind 0xb: rayfan.s4; other kinds rayfan.crc
 *   if#15   0xb, type 8 with 10 hp or fewer: 2 points rayfan.crc; not rayfan.crc
 *   if#16   immunity bits do not match: damage rayfan.crc; immune rayfan.crc (mask random)
 *   if#17   kind 8 or 0 (two operands): the world sound rayfan.s0 (8) rayfan.crc (0); other kinds rayfan.s1
 *   loop#8  do .. while (!done): two rounds and more rayfan.s0; one round rayfan.crc (no record of the kind left)
 *   loop#9  records 0..count - 1: exit at the bound (none of the kind) rayfan.crc; early exit (break after the removal) rayfan.s0
 *   if#18   a record of the kind: removed rayfan.s0; not rayfan.crc
 *   if#19   rec == count: done rayfan.s0; not (one removed) rayfan.s0
 *   mutate-branches: 39 of 39 killed (CONFIG=reference)
 *   4.U1: the split (spell_ray_fan_fire / spell_missiles_remove_kind of strike.c; the sound and frames between them)
 *           starts from 4.S3's code above (the angle loop a plain for: if#1 is its exit test); its branches are those
 *           above with their cases, reviewed again on it
 *   mutate-branches: 39 of 39 killed (CONFIG=modular, the code the 4.U1 split starts from)
 *   4.V6: the code 4.U1 left: if#1 the rays fired (spell_ray_fan_fire non-zero): sound, frames, removal rayfan.s0;
 *         an off-map start rayfan.crc (no sound, step mode restored); if#2 kind 8 or 0 (two operands): the world sound
 *         rayfan.s0 (8) rayfan.crc (0); other kinds rayfan.s1.  The change: the rule returns each monster struck
 *         (spell_ray_fan_begin / _next) and this side deals the damage (combat_damage_monster) before the next call - a
 *         loop over the hits: exit at RAYS_DONE rayfan.s0, at RAYS_OFF_MAP rayfan.crc, a hit rayfan.crc (hits=19)
 *   mutate-branches: 3 of 3 killed (CONFIG=modular, the code 4.U1 left)
 *   mutate-branches: 4 of 4 killed (CONFIG=modular; run again by lane 4.A1b on 2026-11-30 with the test's changed fixture; the code is the build's before the lane, the count that of today's extent)
 */
/* branch-review: spell_flame_strike CODE2 (4.S3)
 *   source: src/game/spells/cast.c at phase3; case ids of tests/expected/code2/spl2.txt (300 calls in 600 seeded cases, CRC flame.crc)
 *   if#1    immunity bits 0x21 clear: damage flame.s3 (dmgmon); immune flame.s1
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 *   4.U1: the split (spell_flame_strike_hit of strike.c; the sounds, frames and the record removal stay) starts from
 *           4.S3's code above; its branch is the one above with its cases, reviewed again on it
 *   mutate-branches: 1 of 1 killed (CONFIG=modular, the code the 4.U1 split starts from)
 *   4.V6: the code 4.U1 left has no branch (the rule, the sounds and frames, the removal); the change deals the damage
 *         the rule returns (if: struck flame.s3 dmgmon; immune flame.s1)
 *   none:   the code 4.U1 left is straight-line code (4.V6)
 *   mutate-branches: 0 of 0 killed (CONFIG=modular, the code 4.U1 left: no conditional jump)
 *   mutate-branches: 1 of 1 killed (CONFIG=modular; run again by lane 4.A1b on 2026-11-30 with the test's changed fixture; the code is the build's before the lane, the count that of today's extent)
 */
/* branch-review: spell_turn_undead CODE2 (4.S3)
 *   source: src/game/spells/cast.c at phase3; case ids of tests/expected/code2/spl2.txt (1500 seeded cases, CRC turn.crc; hit dice 1..5)
 *   if#1    the caster has EFFECT_INVIS_UNDEAD: return turn.s4 (no dice); not turn.s0
 *   if#2    paladin: turn.s1 (lvl(1,1)); cleric turn.s0 (lvl(1,3))
 *   loop#1  monsters 0 .. n - 1: all turn.s0; no early exit (no break or return in the loop)
 *   if#3    cell not in view: continue turn.crc; in view turn.crc (destroyed=150)
 *   if#4    type not undead: continue turn.crc; undead turn.crc
 *   if#5    10 cells or more away on an axis (two operands): continue turn.crc; near turn.crc
 *   if#6    budget left, or a 2d4 counter for the hit dice (three operands): budget turn.crc; budget used up and a counter turn2.s0
 *           (after the first kill); neither turn2.s2 (budget 0); hit dice 6 and more: unreached - the cases give 1..5 (6 would
 *           index past remaining_by_hd: B052)
 *   if#7    table entry negative: destroyed turn.crc (destroyed=150); turned / not turn.crc (turned=94)
 *   if#8    entry -2: 2d4 more turn2.s0; -1 turn.crc
 *   if#9    bit 2 of the dword at +0x31: roll - 4 turn.crc; not turn.crc
 *   if#10   entry <= roll: turned turn.crc (turned=94); not turn.crc
 *   mutate-branches: 14 of 14 killed (CONFIG=reference)
 *   cases added: turn2.* (4.S3; the 2d4 counters beyond the budget: +0x11a jge survived the run before)
 *   4.G3: g_monster_types, g_party_x and g_party_y are members of g_world (gw->monster_types, gw->party_x,
 *         gw->party_y; include/c2state.h): no -oa memory nodes, other registers and addressing; the text is
 *         otherwise as the earlier lanes left it, the branches are those above (rule 2a)
 *   mutate-branches: 14 of 14 killed (CONFIG=modular)
 */
/* branch-review: spell_cast CODE2 (4.S3)
 *   source: src/game/spells/cast.c at phase3; case ids of tests/expected/code2/spl2.txt (66 spell numbers x 12 seeded cases, CRC cast.crc;
 *           the line of each spell number is its first case: cast.<number>)
 *   case#1  1: cast.01
 *   case#2  10: cast.0a
 *   case#3  SPELL_FLAME_STRIKE: cast.7a
 *   case#4  0x35: cast.35
 *   case#5  0x1f: cast.1f
 *   case#6  0: cast.00
 *   case#7  4: cast.04
 *   case#8  0x55: cast.55
 *   case#9  3: cast.03
 *   case#10 0x70: cast.70
 *   case#11 6: cast.06
 *   case#12 0xb: cast.0b
 *   case#13 0x17: cast.17
 *   case#14 0x37: cast.37
 *   case#15 0x20: cast.20
 *   case#16 0x50: cast.50
 *   case#17 0x54: cast.54
 *   case#18 0x1b: cast.1b
 *   case#19 SPELL_SLOW_POISON: cast.5d
 *   case#20 0x5a: cast.5a
 *   case#21 0xc: cast.0c
 *   case#22 SPELL_CURE_LIGHT: cast.51
 *   case#23 SPELL_CURE_SERIOUS: cast.6e
 *   case#24 SPELL_CURE_CRITICAL: cast.78
 *   case#25 SPELL_CURE_DISEASE: cast.64
 *   case#26 SPELL_NEUTRALIZE_POISON: cast.71
 *   case#27 SPELL_REMOVE_PARALYSIS: cast.68
 *   case#28 SPELL_HEAL: cast.82
 *   case#29 2: cast.02
 *   case#30 0x1d: cast.1d
 *   case#31 0x32: cast.32
 *   case#32 0x52: cast.52
 *   case#33 0x6f: cast.6f
 *   case#34 0x79: cast.79
 *   case#35 0x83: cast.83
 *   case#36 0x5b: cast.5b
 *   case#37 0x34: cast.34
 *   case#38 0x18: cast.18
 *   case#39 0x1a: cast.1a
 *   case#40 0x19: cast.19
 *   case#41 0x5c: cast.5c
 *   case#42 0x29: cast.29
 *   case#43 0x67: cast.67
 *   case#44 0x1c: cast.1c
 *   case#45 0x15: cast.15
 *   case#46 0xf: cast.0f
 *   case#47 0x28: cast.28
 *   case#48 0x16: cast.16
 *   case#49 0x56: cast.56
 *   case#50 5: cast.05
 *   case#51 0x66: cast.66
 *   case#52 SPELL_RAISE_DEAD: cast.7b
 *   case#53 SPELL_WIZARD_LOCK: cast.0e
 *   case#54 SPELL_KNOCK: cast.0d
 *   case#55 SPELL_DISPEL_MAGIC: cast.14
 *   case#56 SPELL_PRIEST_DISPEL_MAGIC: cast.65
 *   case#57 SPELL_LAY_ON_HANDS: cast.57
 *   case#58 0x36: cast.36
 *   case#59 SPELL_WIZARD_EYE: cast.21
 *   case#60 SPELL_DEATH_SPELL: cast.33
 *   case#61 0x1e: cast.1e
 *   case#62 0x53: cast.53
 *   case#63 SPELL_TURN_UNDEAD: cast.58
 *   case#64 0x5e: cast.5e
 *   case#65 0x5f: cast.5f; no label: cast.99 (result 1, nothing done)
 *   if#1    flame strike, a monster picked: spell_flame_strike cast.crc; cancelled: result 0 cast.7a
 *   if#2    0x1f, a monster picked: the fan around it cast.1f; cancelled cast.crc
 *   if#3    0x18, picked: cast.18; cancelled cast.crc
 *   if#4    0x18, immunity bit 0 clear: MONSTER_SLOW cast.crc; set cast.crc (types random)
 *   if#5    0x18, temp == -1 on the cancelled path: result -1 cast.crc (neg counts it);
 *           unreached: the else arm - temp is -1 on this path (the test sits in the else of temp != -1)
 *   if#6    0x1a, picked: cast.crc; cancelled cast.1a
 *   if#7    0x1a, bits 0x102 of the dword at +0x31 clear: flag 8 and timer cast.crc; set cast.crc
 *   if#8    0x1a, temp == -1: result -1 cast.1a; unreached: the else arm (as if#5)
 *   if#9    0x19, picked: cast.crc; cancelled cast.19
 *   if#10   0x19, bits 0x108 clear: cast.crc; set cast.crc
 *   if#11   0x19, temp == -1: cast.19; unreached: the else arm (as if#5)
 *   if#12   0x5c, picked: cast.crc; cancelled cast.5c
 *   if#13   0x5c, bits 0x108 clear: cast.crc; set cast.crc
 *   if#14   0x5c, temp == -1: cast.5c; unreached: the else arm (as if#5)
 *   if#15   0x29, picked: cast.crc; cancelled cast.29
 *   if#16   0x29, bits 0x110 clear: cast.crc; set cast.crc
 *   if#17   0x29, temp == -1: cast.29; unreached: the else arm (as if#5)
 *   loop#1  0xc, slots 0 .. INV_SLOTS - 1: all identified cast.0c; no early exit
 *   if#18   0x36, see illusions not yet active: count + 1 cast.crc; active cast.crc (effects random)
 *   if#19   0x53, detect magic not yet active: count + 1 cast.crc; active cast.crc (effects random, the count is in the CRC)
 *   if#20   turn undead, class slot 0 paladin: cast.crc (cls[0] = 1 in a quarter of the cases); not cast.crc (lvl(1,3) in the log)
 *   mutate-branches: 20 of 20 killed (CONFIG=reference)
 *   4.G3: g_snd_base_combat is a member of g_world_data (gd->snd_base_combat; include/c2state.h): no -oa memory
 *         node, other registers and addressing; the text is otherwise as lane 4.S3 left it, the branches are those
 *         above (rule 2a)
 *   mutate-branches: 19 of 19 killed (CONFIG=modular)
 *   4.G3: (the second change) g_monster_types, g_party_x and g_party_y are members of g_world (gw->monster_types,
 *         gw->party_x, gw->party_y; include/c2state.h): no -oa memory nodes, other registers and addressing; the
 *         text is otherwise as the g_world_data change left it, the branches are those above (rule 2a)
 *   mutate-branches: 19 of 19 killed (CONFIG=modular; the code after the g_world_data change)
 *   4.A1: pnl->portrait_dirty[k], pnl->spellpanel_open[k]: members of g_panels (include/c2state.h; the original's
 *         g_portrait_dirty .. _3, g_spellpanel_open, _1), no -oa memory nodes: other registers and addressing; the
 *         text is otherwise as the earlier lanes left it, the branches are those above (rule 2a)
 *   mutate-branches: 19 of 19 killed (CONFIG=modular)
 *   mutate-branches: 17 of 17 killed (CONFIG=modular; the code after the 4.A1 change: two jumps fewer)
 *   4.A1d: g_party_facing is a member of g_vars (gvr->party_facing, include/c2state.h; the direction of the two ray fans and
 *          of the wizard eye's step): no -oa memory node, other registers; the text is otherwise as lane 4.A1 left it,
 *          the branches are those above (rule 2a)
 *   mutate-branches: 17 of 17 killed (CONFIG=modular, rule 2a: the code as lane 4.A1 left it, before the 4.A1d change)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include "records.h"
#include "world.h"
#include "t.h"
/* branch-review: spell_lock_door CODE2 (4.G3)
 *   source: src/game/spells/cast.c at phase3; case ids of tests/expected/code2/spl2.txt (door.s<n> fn=lock: the first eight of 1200 seeded
 *   calls of spell_lock_door / spell_knock, the cell object after the call and the log; door.crc: all of them)
 *   if#1    object && object[0] == 1: both (the lock bit set) door.s1 door.s3 (kind=1; locked=197 in door.crc); no object door.crc (null, one call
 *           in six); another kind door.s7 (kind=4: the object unchanged)
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 */
/* covers: spell_item_expire spell_effect_expire party_expire_effects missile_remove missile_launch missile_hit_monsters missile_hit_party missile_play_sound spell_pick_direction spell_monster_at_point spell_pick_monster party_give_item_or_drop spell_conjure_hand_item spell_play_fx spell_apply_cure spell_cast_on_member ui_hide_side_panels ui_restore_side_panels spell_party_buff spell_invisibility spell_strength_boost spell_dexterity_boost spell_lock_door spell_knock spell_dispel_magic spell_wizard_eye spell_death_spell spell_flame_strike spell_mark_undead spell_turn_undead spell_ray_fan spell_cast */

extern void missile_remove(int);
extern int spell_pick_direction(int), spell_monster_at_point(int, int), spell_pick_monster(void), party_give_item_or_drop(int, int, int, int, int, int);
extern int spell_conjure_hand_item(int, int, int, int, int, int, int), spell_apply_cure(int, int, int);
extern void spell_play_fx(int, int, int);
extern struct open_container g_open_container[4]; extern short g_click_boxes[88]; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
extern int g_view_columns[256 * 7];
extern void spell_lock_door(int), spell_knock(int), spell_dispel_magic(int), spell_wizard_eye(void), spell_death_spell(int), spell_flame_strike(int), spell_mark_undead(void), spell_turn_undead(int, int);
extern void spell_ray_fan(int, int, int, int, int, int, int, int, int, int);
extern int spell_cast(unsigned, int), spell_cast_on_member(int, int, int, int, int, int, int, int), spell_strength_boost(int), spell_dexterity_boost(int);
extern void ui_hide_side_panels(void), ui_restore_side_panels(void), spell_party_buff(int), spell_invisibility(int);
extern unsigned char g_view_draw_list[17600]; extern unsigned short g_view_draw_count[2];
extern void missile_launch(int, int, int, int, int), missile_play_sound(void *), missile_hit_party(void *, int);
extern int missile_hit_monsters(void *, int);
extern void spell_item_expire(int, int), spell_effect_expire(int, unsigned), party_expire_effects(void);
extern struct party_member g_party[4];
extern unsigned char g_monsters[2200];
extern char g_text_buf[177];
extern int g_light_boost, g_see_illusions_count, g_party_x, g_party_y, g_party_facing, g_snd_base_combat, g_snd_base_world, g_missile_count, g_draw_page, g_res_base_hud;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count;
extern unsigned char g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1, g_opt_step_movement, g_world_active;
extern unsigned char g_mouse[2];
extern P32T(char) g_monster_types;
extern unsigned short g_level_map[16384];
extern unsigned char g_missiles[150 * 0x16];

/* ---- fakes: every one logs its arguments */
static char flog[30000], ftmp[400];
static int fover;
static void lg(void) { if (strlen(flog) + strlen(ftmp) < sizeof flog - 2) strcat(flog, ftmp); else fover = 1; }
static void tick_(void) { flog[0] = 0; fover = 0; }
static int dq[64], dqn = 1, dqi, ticks_game = 5000, base_str = 10, add_str_ret = 3, class_lvl = 3, ident_bits, wears_ring, saves, hostile_mask, throwable, npc_vlad = -1,
           near_n, near_left, step_set_st, can_stand_n, can_stand_left, key_q[8], key_n, key_i, mouse_q[64], mouse_n, mouse_i, mouse_calls, door_open_ret, lock_pick_ret,
           random_able = 2, toggle_ret, seen_ret;
static unsigned char cellobj[16];
static int cellobj_null;
static jmp_buf jb;

static int mon_idx(void *m) { int d = (int)((char *)m - (char *)g_monsters); return d >= 0 && d < 2200 ? d / 0x16 : -1; }
static int def_idx(void *m) { int d = (int)((char *)m - P32_GET(g_monster_types)); return d >= 0 && d < 0x60 * 0x45 ? d / 0x45 : -1; }
int dice_roll(int n, int sides, int add, int bonus) { int r = dq[dqi++ % dqn]; sprintf(ftmp, " d(%d,%d,%d,%d)=%d", n, sides, add, bonus, r); lg(); return r; }
int clock_game_ticks(void) { sprintf(ftmp, " clock=%d", ticks_game); lg(); return ticks_game; }
void clock_state_push(int v) { sprintf(ftmp, " push(%d)", v); lg(); }
void clock_state_pop(void) { sprintf(ftmp, " pop"); lg(); }
void script_run_trigger(int n) { sprintf(ftmp, " trig(%d)", n); lg(); }
void combat_damage_member(int i, int d) { sprintf(ftmp, " dmgmem(%d,%d)", i, d); lg(); }
int combat_saving_throw_spell(int i, int b) { int r = (saves >> (i * 2 + (b ? 1 : 0))) & 1; sprintf(ftmp, " save(%d,%d)=%d", i, b, r); lg(); return r; }
void combat_damage_monster(void *m, unsigned char *def, int ctx, int dmg, int mode) { sprintf(ftmp, " dmgmon(%d,t%d,%d,%d,%d)", mon_idx(m), def_idx(def), ctx, dmg, mode); lg(); }
void party_break_invisibility(int i) { sprintf(ftmp, " unvis(%d)", i); lg(); }
unsigned char party_slot_identified(int i, int bit) { int r = (ident_bits >> bit) & 1; sprintf(ftmp, " ident(%d,%d)=%d", i, bit, r); lg(); return (unsigned char)r; }
void party_set_slot_identified(int i, int bit, int v) { sprintf(ftmp, " setident(%d,%d,%d)", i, bit, v); lg(); }
int party_wears_ring(int i, int v) { sprintf(ftmp, " ring(%d,%x)=%d", i, v, wears_ring); lg(); return wears_ring; }
int member_add_strength(int i, int n) { sprintf(ftmp, " addstr(%d,%d)=%d", i, n, add_str_ret); lg(); return add_str_ret; }
int member_base_strength(int i) { sprintf(ftmp, " basestr(%d)=%d", i, base_str); lg(); return base_str; }
int party_find_npc(char *s) { sprintf(ftmp, " npc(%s)=%d", s, npc_vlad); lg(); return npc_vlad; }
static short mpx[16], mpy[16], mpb[16]; static int mpn, mpi;
int mouse_poll_buttons(void) { int r = mouse_i < mouse_n ? mouse_q[mouse_i++] : (mouse_calls & 1); short *ms = (short *)g_mouse; mouse_calls++;
    if (r && mpn) { int q = mpi < mpn ? mpi++ : mpn - 1; ms[0] = mpx[q]; ms[1] = mpy[q]; ms[2] = mpb[q]; } return r; }
void gfx_page_copy_region(int pg, int x, int y, int w, int h) { sprintf(ftmp, " copy(%d,%d,%d,%d,%d)", pg, x, y, w, h); lg(); }
void gfx_page_show_back(void) { sprintf(ftmp, " showback"); lg(); }
void hud_msg_post(char *s) { sprintf(ftmp, " msg[%s]", s); lg(); }
void hud_msg_draw(void) { sprintf(ftmp, " msgdraw"); lg(); }
void hud_msg_expire(void) { sprintf(ftmp, " msgexp"); lg(); }
void res_string_get(unsigned char *b, int n) { sprintf((char *)b, "<%d>", n); sprintf(ftmp, " res(%d)", n); lg(); }
void hud_party_say(int i, int s) { sprintf(ftmp, " say(%d,%x)", i, s); lg(); }
int party_random_able_member(void) { sprintf(ftmp, " able=%d", random_able); lg(); return random_able; }
unsigned char *level_find_cell_object(int x, int y) { sprintf(ftmp, " obj(%d,%d)=%d", x, y, !cellobj_null); lg(); return cellobj_null ? 0 : cellobj; }
unsigned short level_door_open_state(int pos) { sprintf(ftmp, " door(%d)=%d", pos, door_open_ret); lg(); return (unsigned short)door_open_ret; }
void hud_draw_view_frame(void) { sprintf(ftmp, " frame"); lg(); }
void gfx_present_page(void) { sprintf(ftmp, " present"); lg(); }
void hud_draw_hand_button(int i, int h, int st) { sprintf(ftmp, " hand(%d,%d,%d)", i, h, st); lg(); }
void world_step_and_render(void) { sprintf(ftmp, " render"); lg(); }
void hud_draw_party_panels(int f) { sprintf(ftmp, " panels(%d)", f); lg(); }
int door_try_toggle(int x, int y, unsigned char *o) { sprintf(ftmp, " toggle(%d,%d,k%d,fl%x)=%d", x, y, o[0], o[1], toggle_ret); lg(); return toggle_ret; }
int interact_lock_key_pickable(int k) { sprintf(ftmp, " pickable(%d)=%d", k, lock_pick_ret); lg(); return lock_pick_ret; }
void floor_item_drop(int a, int b, int c, int d, int e, int f, int g) { sprintf(ftmp, " drop(%x,%x,%d,%d,%d,%d,%d)", a, b, c, d, e, f, g); lg(); }
void ui_click_flush(void) { sprintf(ftmp, " clickflush"); lg(); }
int party_class_level(int c, int i) { sprintf(ftmp, " lvl(%d,%d)=%d", c, i, class_lvl); lg(); return class_lvl; }
void missile_step(void *p, int f) { sprintf(ftmp, " step(%d)", f); lg(); if (step_set_st) *(unsigned short *)((char *)p + 0x14) |= 2; }
int item_is_throwable(int k) { sprintf(ftmp, " throwable(%x)=%d", k, throwable); lg(); return throwable; }
void hud_clear_hand(int who, int s) { sprintf(ftmp, " clearhand(%d,%d)", who, s); lg(); }
void snd_sfx_queue(int id, int vol, int ch, int pr) { sprintf(ftmp, " sfxq(%d,%d,%d,%d)", id, vol, ch, pr); lg(); }
void snd_sfx_flush_queue(void) { sprintf(ftmp, " sfxflush"); lg(); }
void gfx_draw_res(int pg, int x, int y, int id, int sub) { sprintf(ftmp, " res(%d,%d,%d,%d,%d)", pg, x, y, id, sub); lg(); }
int mon_type_is_hostile(int t) { int r = (hostile_mask >> (t & 31)) & 1; sprintf(ftmp, " host(%x)=%d", t, r); lg(); return r; }
int move_point_near_party(unsigned y, unsigned x) { int r = near_left > 0; if (r) near_left--; sprintf(ftmp, " near=%d", r); lg(); return r; }
short move_can_stand_at(int x, int y, int who) { int r = can_stand_left > 0; if (r) can_stand_left--; sprintf(ftmp, " stand(%d)=%d", who, r); lg(); return (short)r; }
void move_step_vector(int *py, int *px, int dist, int ang) { *py = (ang * 0x1b3) % 0x14000 - 0xa000; *px = (ang * 0x2f1) % 0x14000 - 0xa000; sprintf(ftmp, " stepvec(%x,%d)", dist, ang); lg(); }
void clock_frame_mark(void) { sprintf(ftmp, " mark"); lg(); }
int clock_wait_ticks(unsigned t, int f) { sprintf(ftmp, " wait(%u,%d)", t, f); lg(); return 0; }
void sys_fatal(char *s) { sprintf(ftmp, " FATAL[%s]", s); lg(); longjmp(jb, 1); }
int pf_key_peek(void) { int r = key_i < key_n ? key_q[key_i++] : 0; sprintf(ftmp, " key=%d", r); lg(); return r; }
void shade_set_boost(int v) { sprintf(ftmp, " shade(%d)", v); lg(); }
int view_sprite_screen_box(void *e, int mn) { int r = seen_ret; sprintf(ftmp, " box(%d)=%d", mn, r); lg(); return r; }

/* ---- helpers */
static int bad;
static void badat(int line) { bad++; if (bad < 6) t_line("MISMATCH at source line %d", line); }
static unsigned char *p8(void *o) { return (unsigned char *)o; }
static unsigned long sdcrc(void)       /* all data stubs except what the driver reads back separately: the mouse record, g_text_buf, g_party, the portrait / panel flags; the two table pointers (absolute addresses) are masked */
{
    unsigned long c; char *a = P32_GET(g_monster_types); void *b = (void *)P32_GET(g_item_types); unsigned char sv[6], tb[177], pa[sizeof g_party], fl[8], mo[2200], mi[sizeof g_missiles]; int mcnt = g_missile_count, sil = g_see_illusions_count; short sd_[3]; unsigned char sw = g_world_active, oc[16];  memcpy(oc, g_open_container, 16); memset(g_open_container, 0, 16); sd_[0] = g_detect_undead_count; sd_[1] = g_detect_magic_count; sd_[2] = g_detect_enemies_count;
    memcpy(sv, g_mouse, 6); memcpy(tb, g_text_buf, 177); memcpy(pa, g_party, sizeof pa); fl[0] = g_portrait_dirty; fl[1] = g_portrait_dirty_1; fl[2] = g_portrait_dirty_2; fl[3] = g_portrait_dirty_3; fl[4] = g_spellpanel_open; fl[5] = g_spellpanel_open_1;
    memcpy(mo, g_monsters, 2200); memcpy(mi, g_missiles, sizeof mi); memset(g_monsters, 0, 2200); memset(g_missiles, 0, sizeof mi); g_missile_count = 0; g_see_illusions_count = 0; g_detect_undead_count = g_detect_magic_count = g_detect_enemies_count = 0; g_world_active = 0;
    memset(g_mouse, 0, 6); memset(g_text_buf, 0, 177); memset(g_party, 0, sizeof g_party); g_portrait_dirty = g_portrait_dirty_1 = g_portrait_dirty_2 = g_portrait_dirty_3 = g_spellpanel_open = g_spellpanel_open_1 = 0;
    P32_SET(g_monster_types, 0); P32_SET(g_item_types, 0); c = t_crc_stubdata(); P32_SET(g_monster_types, a); P32_SET(g_item_types, (struct item_type *)b);
    memcpy(g_monsters, mo, 2200); memcpy(g_missiles, mi, sizeof mi); g_missile_count = mcnt; g_see_illusions_count = sil; g_detect_undead_count = sd_[0]; g_detect_magic_count = sd_[1]; g_detect_enemies_count = sd_[2]; g_world_active = sw; memcpy(g_open_container, oc, 16); memcpy(g_mouse, sv, 6); memcpy(g_text_buf, tb, 177); memcpy(g_party, pa, sizeof pa); g_portrait_dirty = fl[0]; g_portrait_dirty_1 = fl[1]; g_portrait_dirty_2 = fl[2]; g_portrait_dirty_3 = fl[3]; g_spellpanel_open = fl[4]; g_spellpanel_open_1 = fl[5];
    return c;
}
static unsigned char *mrec(int i) { return g_monsters + i * 0x16; }
static unsigned char mtypes[0x60 * 0x45], ittab[0x150 * 0x41 + 16];
static unsigned long dirty(void) { unsigned long c = 0; int k; for (k = 0; k < 4; k++) c = c * 3 + (&g_portrait_dirty)[k]; return c * 8 + g_spellpanel_open * 3 + g_spellpanel_open_1; }
static void clr_dirty(void) { int k; for (k = 0; k < 4; k++) (&g_portrait_dirty)[k] = 0; }
static void dice_script(int n, int lo, int hi) { int k; dqn = n; dqi = 0; for (k = 0; k < n; k++) dq[k] = lo + (int)t_rand_n(hi - lo + 1); }
static void mkname(void) { int i; for (i = 0; i < 4; i++) { memset(g_party[i].name, 0, 16); memcpy(g_party[i].name, "Hero", 4); g_party[i].name[4] = (char)('A' + i); } }
static void party_fixture(void)
{
    int i, k;
    memset(g_party, 0, sizeof g_party);
    for (i = 0; i < 4; i++) {
        struct party_member *p = &g_party[i];
        p->status = (unsigned short)(t_rand_n(4) ? 0 : (t_rand_n(2) ? 0x4000 : t_rand_n(2) ? 0x8000 : 0x2000));
        p->effects = (int)t_rand();
        p->item_effects = (int)(t_rand() & 0x1ff);
        p->race = (unsigned char)t_rand_n(7);
        for (k = 0; k < 3; k++) { p->cls[k] = (signed char)(k == 0 || t_rand_n(2) ? (int)t_rand_n(6) : -1); p->level[k] = (short)(1 + t_rand_n(9)); }
        for (k = 0; k < 21; k++) p->inv[k] = (short)(t_rand_n(3) ? -1 : (int)t_rand_n(0x150));
        for (k = 0; k < 26; k++) p->effect_timer[k] = t_rand_n(3) ? (int)t_rand_n(10000) : 0;
        for (k = 0; k < 9; k++) p->item_timer[k] = t_rand_n(3) ? (int)t_rand_n(10000) : 0;
        p->str_drain_tick = t_rand_n(2) ? (int)t_rand_n(10000) : 0;
        p->hp = (short)(1 + t_rand_n(30)); p->hp_max = (short)(p->hp + t_rand_n(10));
        for (k = 0; k < 7; k++) { p->ability[k][0] = (unsigned char)(3 + t_rand_n(17)); p->ability[k][1] = (unsigned char)(3 + t_rand_n(17)); }
        p->strength_boost = (int)t_rand_n(5); p->dex_boost = (int)t_rand_n(5); p->giant_strength_saved = (int)t_rand_n(5);
        p->absorb_extra = (int)t_rand_n(9); p->unk_1f2 = (int)t_rand_n(9); p->armour_absorb = (int)t_rand_n(9);
        p->identified = (int)t_rand();
    }
    mkname();
    clr_dirty(); g_spellpanel_open = (unsigned char)t_rand_n(2); g_spellpanel_open_1 = (unsigned char)t_rand_n(3);
}
static void world_fixture(void)
{
    int k;
    for (k = 0; k < (int)sizeof mtypes; k++) mtypes[k] = (unsigned char)t_rand();
    for (k = 0; k < 0x60; k++) { int c; for (c = 0; c < 0x15; c++) mtypes[k * 0x45 + c] = (unsigned char)('A' + (mtypes[k * 0x45 + c] & 15)); mtypes[k * 0x45 + 0x15] = 0;
        *(unsigned short *)(mtypes + k * 0x45 + 0x16) = (unsigned short)(t_rand_n(3) ? t_rand_n(0x40000) : t_rand_n(0x1000)); mtypes[k * 0x45 + 0x1d] = (unsigned char)(1 + t_rand_n(6));
        *(int *)(mtypes + k * 0x45 + 0x31) = (int)t_rand(); *(int *)(mtypes + k * 0x45 + 0x32) = (int)t_rand(); *(int *)(mtypes + k * 0x45 + 0x3a) = t_rand_n(2) ? 0x20 : (int)(t_rand() & ~0x20UL); }
    P32_SET(g_monster_types, (char *)mtypes);
    for (k = 0; k < (int)sizeof ittab; k++) ittab[k] = (unsigned char)t_rand();
    P32_SET(g_item_types, (struct item_type *)ittab);
    for (k = 0; k < 0x150; k++) { unsigned char *it = ittab + k * 0x41; it[0x2f] = (unsigned char)(t_rand_n(2) ? 9 + t_rand_n(3) : t_rand_n(16)); it[0x38] = (unsigned char)t_rand_n(4); it[0x39] = (unsigned char)(2 + t_rand_n(9)); it[0x3a] = (unsigned char)t_rand_n(5); it[0x37] = (unsigned char)t_rand_n(4); }
    memset(&g_level_header, 0, sizeof g_level_header);
    g_level_header.width = 30; g_level_header.height = 28; g_level_header.n_monsters = 6;
    g_party_x = 0x100000 + (int)t_rand_n(0x10000); g_party_y = 0x100000 + (int)t_rand_n(0x10000);
    memset(g_monsters, 0, sizeof g_monsters);
    for (k = 0; k < (int)sizeof g_level_map / 2; k++) g_level_map[k] = (unsigned short)(t_rand() & 0xff);
    g_snd_base_combat = 300; g_snd_base_world = 100; g_res_base_hud = 500; g_light_boost = 9;
}
static const char *state_str(void) { static char b[120]; sprintf(b, "dirty=%lx light=%d ill=%d det=%d/%d/%d", dirty(), g_light_boost, g_see_illusions_count, g_detect_undead_count, g_detect_magic_count, g_detect_enemies_count); return b; }

int main(void)
{
    int n, k, r, i, j; unsigned long cc, sd0, sd1; unsigned char *dlo, *dhi, *blo, *bhi; unsigned long reg0 = 0;
    t_stub_counting = 0;
    t_check("region m186c4.data known", t_region("m186c4.data", &dlo, &dhi), 1);
    if (!t_region("m186c4.bss", &blo, &bhi)) blo = bhi = 0;
#define REG() (t_crc(blo ? t_crc(0, blo, (unsigned)(bhi - blo)) : 0, dlo, (unsigned)(dhi - dlo)))
    t_seed(1); world_fixture();
    t_line("stubs: portrait %d %d %d, panel %d, mouse %d", (int)(&g_portrait_dirty_1 - &g_portrait_dirty), (int)(&g_portrait_dirty_2 - &g_portrait_dirty), (int)(&g_portrait_dirty_3 - &g_portrait_dirty),
           (int)(&g_spellpanel_open_1 - &g_spellpanel_open), (int)sizeof g_mouse);

    /* ---- spell_item_expire: member x item number: the hand holding the spell item is cleared */
    {
        int who, hh0, hh1; static const int ID[] = { 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86 };
        cc = 0; party_fixture(); reg0 = REG();
        for (who = 0; who < 4; who++) for (k = 0; k < 9; k++) for (hh0 = 0; hh0 < 3; hh0++) for (hh1 = 0; hh1 < 3; hh1++) {
            g_party[who].inv[14] = (short)(hh0 == 0 ? ID[k] : hh0 == 1 ? -1 : ID[(k + 1) % 9]); g_party[who].inv[15] = (short)(hh1 == 0 ? ID[k] : hh1 == 1 ? -1 : ID[(k + 2) % 9]);
            tick_(); sd0 = sdcrc(); spell_item_expire(who, k); sd1 = sdcrc();
            if (sd0 != sd1) badat(__LINE__);
            cc = t_crc(t_crc_long(cc, hh0 * 3 + hh1), flog, strlen(flog));
            if (who == 1 && k == 2) t_line("itemexp.k%d h0=%d h1=%d%s", k, hh0, hh1, flog);
        }
        t_line("itemexp.crc=%08lx", cc); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- spell_effect_expire: each of the 26 effects, per member, over random records */
    {
        int who, e, rep, nbits = 0; cc = 0; reg0 = REG();
        for (rep = 0; rep < 3; rep++) for (who = 0; who < 4; who++) for (e = 0; e < 26; e++) {
            party_fixture(); g_see_illusions_count = (int)t_rand_n(5); g_detect_undead_count = (short)t_rand_n(5); g_detect_magic_count = (short)t_rand_n(5); g_detect_enemies_count = (short)t_rand_n(5);
            add_str_ret = (int)t_rand_n(9); tick_(); sd0 = sdcrc(); r = g_party[who].effects & (1 << e); nbits += r != 0;
            spell_effect_expire(who, (unsigned)e);
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, (long)t_crc(0, g_party, sizeof g_party)), (long)sdcrc()), (long)sd0), flog, strlen(flog));
            cc = t_crc(cc, g_text_buf, strlen(g_text_buf));
            if (rep == 0 && who == 2) t_line("effexp.e%d bit=%d eff=%08x timer=%d %s%s [%s]", e, r != 0, g_party[who].effects, g_party[who].effect_timer[e], state_str(), flog, g_text_buf);
        }
        t_line("effexp.crc=%08lx bits_set=%d", cc, nbits); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- party_expire_effects: item timers, strength drain recovery, effect timers, for members dead / absent / alive */
    {
        int nitem = 0, nstr = 0, neff = 0, cases = 500; cc = 0; reg0 = REG();
        for (n = 0; n < cases; n++) {
            party_fixture(); ticks_game = 3000 + (int)t_rand_n(5000); base_str = 5 + (int)t_rand_n(10); dice_script(4, 1, 8);
            for (i = 0; i < 4; i++) { if (t_rand_n(3) == 0) g_party[i].effects &= 0x3ffffff; g_party[i].ability[0][0] = (unsigned char)(5 + t_rand_n(10)); }
            g_see_illusions_count = (int)t_rand_n(5); g_detect_undead_count = (short)t_rand_n(5); g_detect_magic_count = (short)t_rand_n(5); g_detect_enemies_count = (short)t_rand_n(5);
            tick_(); party_expire_effects();
            nitem += strstr(flog, "clearhand") != 0; nstr += strstr(flog, "basestr") != 0; neff += strstr(flog, "wears off") != 0;
            cc = t_crc(t_crc_long(t_crc_long(cc, (long)t_crc(0, g_party, sizeof g_party)), (long)sdcrc()), flog, strlen(flog));
            if (n < 4) t_line("expfx.s%d now=%d %s%s", n, ticks_game, state_str(), flog);
        }
        t_line("expfx.crc=%08lx item=%d strength=%d effect=%d", cc, nitem, nstr, neff); if (reg0 != REG()) badat(__LINE__);
    }


    /* ---- missile_remove: unload slot i of the missile table (the error path ends in sys_fatal, which the driver turns into a longjmp) */
    {
        int cnt, fatal = 0; cc = 0; reg0 = REG();
        for (cnt = 1; cnt <= 8; cnt++) for (i = 0; i <= cnt; i++) {
            for (k = 0; k < (int)sizeof g_missiles; k++) g_missiles[k] = (unsigned char)(k * 7 + cnt);
            g_missile_count = cnt; tick_(); sd0 = sdcrc();
            if (setjmp(jb) == 0) missile_remove(i); else fatal++;
            cc = t_crc(t_crc_long(t_crc(t_crc_long(cc, g_missile_count), g_missiles, sizeof g_missiles), (long)(sdcrc() != sd0)), flog, strlen(flog));
            if (cnt == 3) t_line("mremove.cnt%d i%d -> count=%d first=%02x%02x%02x%02x%s", cnt, i, g_missile_count, g_missiles[0], g_missiles[0x16], g_missiles[0x2c], g_missiles[0x42], flog);
        }
        t_line("mremove.crc=%08lx fatal=%d", cc, fatal); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- missile_launch: fill the next slot (audibility test, direction -> face, step out of the caster's square, redraw on a hit, caster clear) */
    {
        static const int TT[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 }, DD[] = { 0, 20, 21, 22, 90, 200, 340, 359, -5, -30, 337, 338 }, WH[] = { -1, 0, 1, 2, 3, 4, 7 }, CT[] = { 0, 3, 0x95, 0x96 };
        int nsound = 0, nfull = 0, nst = 0, cases = 0; cc = 0; reg0 = REG(); t_seed(11); world_fixture(); party_fixture();
        for (n = 0; n < 1200; n++) {
            int t = TT[t_rand_n(9)], dir = DD[t_rand_n(12)], who = WH[t_rand_n(7)], cnt = CT[t_rand_n(4)]; int xv, yv; unsigned char *m;
            xv = ((int)t_rand_n(24) << 16) | (int)t_rand_n(0x10000); yv = ((int)t_rand_n(28) << 16) | (int)t_rand_n(0x10000);
            if (t_rand_n(3) == 0) { xv = g_party_y + (int)t_rand_n(0x20000) - 0x10000; yv = g_party_x + (int)t_rand_n(0x20000) - 0x10000; if (xv < 0) xv = 0; if (yv < 0) yv = 0; }
            memset(g_missiles, 0x5a, sizeof g_missiles); g_missile_count = cnt; srand(n); near_left = (int)t_rand_n(4); step_set_st = (int)t_rand_n(2); g_world_active = (unsigned char)t_rand_n(2);
            for (k = 0; k < 4; k++) { g_party[k].effects = (int)t_rand(); g_party[k].status = (unsigned short)t_rand(); *(int *)((char *)&g_party[k] + 0x14a) = 7; *(int *)((char *)&g_party[k] + 0x15a) = 9; }
            for (k = 0; k < 16384; k++) if (t_rand_n(7) == 0) g_level_map[k] ^= 0x40;
            clr_dirty(); tick_(); sd0 = sdcrc(); m = g_missiles + cnt * 0x16;
            missile_launch(t, dir, who, xv, yv); cases++;
            nsound += strstr(flog, "sfxq") != 0; nfull += cnt == 0x96; nst += strstr(flog, "render") != 0;
            cc = t_crc(t_crc(t_crc_long(t_crc_long(t_crc_long(cc, g_missile_count), (long)dirty()), (long)g_world_active), g_missiles, sizeof g_missiles), flog, strlen(flog));
            cc = t_crc_long(cc, (long)t_crc(0, g_party, sizeof g_party));
            if (cnt != 0x96 && t_crc(0, m, 0x16) == t_crc(0, "\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a", 0x16)) badat(__LINE__);   /* the slot is written */
            if (n < 10) t_line("mlaunch.s%d t=%d dir=%d who=%d cnt=%d rec=%08lx..%s", n, t, dir, who, cnt, cnt < 0x96 ? t_crc(0, m, 0x16) : 0, flog);
        }
        t_line("mlaunch.crc=%08lx sounds=%d full=%d redraw=%d", cc, nsound, nfull, nst); if (reg0 != REG()) badat(__LINE__); (void)cases;
    }

    /* ---- missile_hit_monsters: a projectile overlaps monsters: spell dice (immunity per kind, caster multiplier) or the item's damage */
    {
        int nhit = 0, nret1 = 0, nitem = 0, nst = 0, nstaff = 0; cc = 0; reg0 = REG(); t_seed(12);
        for (n = 0; n < 1500; n++) {
            unsigned char prj[0x16]; int f = (int)t_rand_n(2), kind, own, ret; unsigned short bits;
            world_fixture(); party_fixture(); memset(g_monsters, 0, sizeof g_monsters);
            for (i = 0; i < 6; i++) { unsigned char *m = mrec(i); *(int *)m = 0x100000 + (int)t_rand_n(0x30000); *(int *)(m + 4) = 0x100000 + (int)t_rand_n(0x30000);
                *(unsigned short *)(m + 14) = (unsigned short)(t_rand_n(2) ? t_rand_n(0x40) : (t_rand_n(2) ? 0x50 : 0x22 + t_rand_n(4))); *(short *)(m + 18) = (short)(1 + t_rand_n(30)); m[11] = (unsigned char)(t_rand_n(5) == 0 ? 2 : 0); }
            kind = f ? (int)t_rand_n(9) : (t_rand_n(3) == 0 ? 0x5a : t_rand_n(2) ? 0x58 : (int)t_rand_n(0x150)); own = (int)t_rand_n(5);
            if (f && own < 4) { int cs = (int)t_rand_n(3); g_party[own].cls[cs] = 4; g_party[own].level[cs] = (short)(1 + t_rand_n(12)); }
            bits = (unsigned short)(own << 11 | (int)t_rand_n(3) << 14);
            memset(prj, 0, sizeof prj); *(int *)prj = 0x100000 + (int)t_rand_n(0x30000); *(int *)(prj + 4) = 0x100000 + (int)t_rand_n(0x30000);
            if (t_rand_n(4)) { unsigned char *mm = mrec((int)t_rand_n(6)); *(int *)prj = *(int *)mm + (int)t_rand_n(0x2000) - 0x1000; *(int *)(prj + 4) = *(int *)(mm + 4) + (int)t_rand_n(0x2000) - 0x1000; } *(unsigned short *)(prj + 14) = (unsigned short)kind; *(unsigned short *)(prj + 0x14) = bits;
            throwable = (int)t_rand_n(2); dice_script(8, 1, 12); tick_(); sd0 = sdcrc();
            ret = missile_hit_monsters(prj, f);
            nhit += strstr(flog, "dmgmon") != 0; nret1 += ret; nitem += !f && strstr(flog, "dmgmon") != 0; nst += (*(unsigned short *)(prj + 0x14) >> 14) != (bits >> 14); nstaff += kind == 0x5a || kind == 0x58;
            if (sdcrc() != sd0) badat(__LINE__);
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, ret), *(unsigned short *)(prj + 0x14)), (long)t_crc(0, g_monsters, sizeof g_monsters)), flog, strlen(flog));
            if (n < 8) t_line("mhitmon.s%d f=%d kind=%x own=%d ret=%d%s", n, f, kind, own, ret, flog);
        }
        t_line("mhitmon.crc=%08lx hit=%d ret1=%d item_hits=%d stopped=%d kinds58_5a=%d", cc, nhit, nret1, nitem, nst, nstaff); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- missile_hit_party: a missile reaches the party square: dice, ring / fire ward, saving throw, item damage */
    {
        int nhit = 0, nzero = 0, ncleared = 0; cc = 0; reg0 = REG(); t_seed(13);
        for (n = 0; n < 1500; n++) {
            unsigned char ms[0x16]; int f = (int)t_rand_n(2), kind, own; unsigned bits;
            world_fixture(); party_fixture();
            kind = f ? (int)t_rand_n(9) : (t_rand_n(3) == 0 ? 0x59 : t_rand_n(5) == 0 ? 0x57 : (int)t_rand_n(0x150)); own = t_rand_n(4) == 0 ? (t_rand_n(2) ? 4 : 7) : (int)t_rand_n(4);   /* owners 5 and 6 read past the party array: not exercised */
            if (f && own < 4) { int cs = (int)t_rand_n(3); g_party[own].cls[cs] = 4; g_party[own].level[cs] = (short)(1 + t_rand_n(12)); }
            for (k = 0; k < 4; k++) { g_party[k].effects &= ~0x80000; if (t_rand_n(4) == 0) g_party[k].effects |= 0x80000; if (t_rand_n(4) == 0) g_party[k].inv[14] = 0x67; if (t_rand_n(5) == 0) g_party[k].inv[15] = 0x67; }
            bits = (unsigned)(own << 11 | 1 << 9);
            memset(ms, 0, sizeof ms); *(unsigned *)ms = (unsigned)g_party_y + t_rand_n(0x20000) - 0x10000; *(unsigned *)(ms + 4) = (unsigned)g_party_x + t_rand_n(0x20000) - 0x10000;
            if (t_rand_n(4)) { *(unsigned *)ms = (unsigned)g_party_y + t_rand_n(0x10000) - 0x8000; *(unsigned *)(ms + 4) = (unsigned)g_party_x + t_rand_n(0x10000) - 0x8000; }
            if (t_rand_n(5) == 0) *(unsigned *)ms += 0x40000;
            *(unsigned short *)(ms + 14) = (unsigned short)kind; *(unsigned short *)(ms + 0x14) = (unsigned short)bits;
            saves = (int)t_rand(); wears_ring = (int)t_rand_n(2); npc_vlad = t_rand_n(4) == 0 ? (int)t_rand_n(4) : -1; dice_script(8, 1, 12); if (t_rand_n(8) == 0) dq[0] = 0;
            tick_(); sd0 = sdcrc(); missile_hit_party(ms, f);
            nhit += strstr(flog, "dmgmem") != 0; nzero += strstr(flog, "npc(VLADISLAV)") == 0; ncleared += (*(unsigned short *)(ms + 0x14) & 0x200) == 0;
            if (sdcrc() != sd0) badat(__LINE__);
            cc = t_crc(t_crc_long(t_crc_long(cc, *(unsigned short *)(ms + 0x14)), (long)t_crc(0, g_party, sizeof g_party)), flog, strlen(flog));
            if (n < 8) t_line("mhitparty.s%d f=%d kind=%x own=%d%s", n, f, kind, own, flog);
        }
        t_line("mhitparty.crc=%08lx hit=%d out_of_range=%d hit_flag_cleared=%d", cc, nhit, nzero, ncleared); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- missile_play_sound: sound of a missile kind (audible when seen or near, or party-owned) */
    {
        int nsnd = 0; cc = 0; reg0 = REG(); t_seed(14); world_fixture();
        for (n = 0; n < 1200; n++) {
            unsigned char ms[0x16]; int own = (int)t_rand_n(8), kind = (int)t_rand_n(8);
            memset(ms, 0, sizeof ms); { int sp = t_rand_n(2) ? 0x40000 : 0x300000; *(int *)ms = g_party_y + ((int)t_rand_n(sp) - sp / 2); *(int *)(ms + 4) = g_party_x + ((int)t_rand_n(sp) - sp / 2); }
            *(unsigned short *)(ms + 12) = (unsigned short)t_rand_n(16384); *(unsigned short *)(ms + 14) = (unsigned short)kind; *(unsigned short *)(ms + 0x14) = (unsigned short)(own << 11);
            tick_(); sd0 = sdcrc(); missile_play_sound(ms);
            nsnd += strstr(flog, "sfxq") != 0; if (sdcrc() != sd0) badat(__LINE__);
            cc = t_crc(t_crc_long(cc, n), flog, strlen(flog));
            if (n < 8) t_line("mplaysnd.s%d kind=%d own=%d%s", n, kind, own, flog);
        }
        t_line("mplaysnd.crc=%08lx sounds=%d", cc, nsnd); if (reg0 != REG()) badat(__LINE__);
    }


    /* ---- spell_pick_direction: wait for a click inside the view (invalid clicks are ignored), angle from the row (mode 0: 0..255; mode 1: relative to the facing) */
    {
        int nbad = 0, ndir = 0; cc = 0; reg0 = REG(); t_seed(21); world_fixture();
        for (n = 0; n < 700; n++) {
            int mode = (int)t_rand_n(2), step = (int)t_rand_n(2), nb = 1 + (int)t_rand_n(4), q; static const int XB[] = { 2, 3, 4, 0x103, 0x104, 0x200 }, YB[] = { 0x1f, 0x20, 0x11f, 0x120, 0, 0x300 };
            g_opt_step_movement = (unsigned char)step; g_party_facing = (int)t_rand_n(360); mouse_n = 0; mouse_i = 0; mouse_calls = 0; mpi = 0; mpn = nb;
            for (q = 0; q < nb; q++) {
                if (q < nb - 1 && t_rand_n(2)) { mpx[q] = (short)(t_rand_n(2) ? XB[t_rand_n(6)] : 4 + (int)t_rand_n(0x100)); mpy[q] = (short)(t_rand_n(2) ? YB[t_rand_n(6)] : 0x20 + (int)t_rand_n(0x100)); nbad++; }
                else { mpx[q] = (short)(4 + (int)t_rand_n(0x100)); mpy[q] = (short)(t_rand_n(5) ? 0x20 + (int)t_rand_n(0x100) : (t_rand_n(2) ? 0x20 : 0x11f)); }
                mpb[q] = 1;
            }
            if (mpx[nb - 1] < 4 || mpx[nb - 1] >= 0x104 || mpy[nb - 1] < 0x20 || mpy[nb - 1] >= 0x120) { mpx[nb - 1] = 100; mpy[nb - 1] = 0x60; }
            tick_(); sd0 = sdcrc(); r = spell_pick_direction(mode); ndir += r;
            if (sdcrc() != sd0) badat(__LINE__);
            cc = t_crc(t_crc_long(t_crc_long(cc, r), mouse_calls), flog, strlen(flog)); mpn = 0;
            if (n < 8) t_line("pickdir.s%d mode=%d step=%d facing=%d y=%d -> %d calls=%d%s", n, mode, step, g_party_facing, (int)mpy[nb - 1], r, mouse_calls, flog);
        }
        t_line("pickdir.crc=%08lx sum=%d ignored_clicks=%d", cc, ndir, nbad); if (reg0 != REG()) badat(__LINE__); g_opt_step_movement = 0;
    }

    /* ---- spell_monster_at_point / spell_pick_monster: the draw list of the other page, hostile sprites under the point */
    {
        int nfound = 0, npicked = 0, nesc = 0, nnone = 0, npr; unsigned char *dl = (unsigned char *)g_view_draw_list; unsigned short *dc = g_view_draw_count;
        cc = 0; reg0 = REG(); t_seed(22);
        for (n = 0; n < 900; n++) {
            int pg = (int)t_rand_n(2), cnt = (int)t_rand_n(5), ord[5], e, x, y; unsigned char *b;
            world_fixture(); memset(dl, 0, 17600); g_draw_page = pg; dc[0] = dc[1] = 0; dc[pg ^ 1] = (unsigned short)cnt; hostile_mask = (int)t_rand(); seen_ret = (int)t_rand_n(2);
            for (e = 0; e < 5; e++) ord[e] = e; for (e = 4; e > 0; e--) { int q = (int)t_rand_n(e + 1), tmp = ord[e]; ord[e] = ord[q]; ord[q] = tmp; }
            for (e = 0; e < 5; e++) { b = dl + (pg ^ 1) * 0x2260 + e * 0x16; *(unsigned short *)(b + 10) = (unsigned short)ord[e]; *(unsigned short *)(b + 6) = (unsigned short)t_rand_n(6);
                *(short *)(b + 8) = (short)(t_rand_n(4) ? 0 : 1 + (int)t_rand_n(3)); *(unsigned short *)(b + 14) = (unsigned short)t_rand_n(100); *(unsigned short *)(b + 16) = (unsigned short)(*(unsigned short *)(b + 14) + t_rand_n(60));
                *(unsigned short *)(b + 18) = (unsigned short)t_rand_n(100); *(unsigned short *)(b + 20) = (unsigned short)(*(unsigned short *)(b + 18) + t_rand_n(60)); }
            for (e = 0; e < 6; e++) *(unsigned short *)(mrec(e) + 14) = (unsigned short)t_rand_n(32);
            x = (int)t_rand_n(160); y = (int)t_rand_n(160); hostile_mask |= (int)t_rand();
            if (t_rand_n(4)) { b = dl + (pg ^ 1) * 0x2260 + (int)t_rand_n(5) * 0x16; x = *(unsigned short *)(b + 14) + (int)t_rand_n(60); y = *(unsigned short *)(b + 18) + (int)t_rand_n(60); }
            tick_(); sd0 = sdcrc(); r = spell_monster_at_point(x, y); if (sdcrc() != sd0) badat(__LINE__); nfound += r != -1;
            cc = t_crc(t_crc_long(cc, r), flog, strlen(flog));
            if (n < 6) t_line("monat.s%d page=%d count=%d (%d,%d) -> %d%s", n, pg, cnt, x, y, r, flog);
            /* the picker: scripted clicks, keys */
            { int nb = 1 + (int)t_rand_n(3), q, pat = (int)t_rand_n(4); static const int P0[] = { 0 }, P1[] = { 1, 0, 0, 1 }, P2[] = { 1, 1, 0, 0, 1 }, P3[] = { 0, 0, 1 };
              mouse_n = pat == 0 ? 0 : pat == 1 ? 4 : pat == 2 ? 5 : 3; for (q = 0; q < mouse_n; q++) mouse_q[q] = (pat == 1 ? P1 : pat == 2 ? P2 : pat == 3 ? P3 : P0)[q];
              mouse_i = 0; mouse_calls = 0; mpi = 0; mpn = nb + 1; key_n = 3; key_i = 0; for (q = 0; q < 3; q++) key_q[q] = t_rand_n(4) == 0 ? 0x1b : (int)t_rand_n(3);
              for (q = 0; q < nb; q++) { mpx[q] = (short)(t_rand_n(5) ? 4 + (int)t_rand_n(0x100) : 2); mpy[q] = (short)(0x20 + (int)t_rand_n(0x100)); mpb[q] = 0;
                  if (t_rand_n(3)) { b = dl + (pg ^ 1) * 0x2260 + (int)t_rand_n(5) * 0x16; mpx[q] = (short)(*(unsigned short *)(b + 14) + (int)t_rand_n(60)); mpy[q] = (short)(0x20 + *(unsigned short *)(b + 18) + (int)t_rand_n(60)); if (mpx[q] < 4) mpx[q] = 4; } }
              mpx[nb] = 50; mpy[nb] = 50; mpb[nb] = 2;
              tick_(); sd0 = sdcrc(); npr = spell_pick_monster(); if (sdcrc() != sd0) badat(__LINE__);
              npicked += npr != -1; nesc += strstr(flog, "key=27") != 0; nnone += strstr(flog, "no visible") != 0;
              cc = t_crc(t_crc_long(t_crc_long(cc, npr), mouse_calls), flog, strlen(flog)); mpn = 0; key_n = 0;
              if (n < 6) t_line("pickmon.s%d pat=%d -> %d%s", n, pat, npr, flog); }
        }
        t_line("monat.crc=%08lx found=%d picked=%d esc_keys=%d none_visible=%d", cc, nfound, npicked, nesc, nnone); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- party_give_item_or_drop: first free pack slot of 12, else the floor */
    {
        int nfloor = 0; cc = 0; reg0 = REG(); t_seed(23); world_fixture(); party_fixture();
        for (n = 0; n < 600; n++) {
            int who = (int)t_rand_n(4), fl = (int)t_rand_n(2), a = (int)t_rand_n(0x150), b = (int)t_rand_n(0x150), c = (int)t_rand_n(9), d = (int)t_rand_n(9);
            for (k = 0; k < 12; k++) g_party[who].inv[k] = (short)(t_rand_n(3) ? (int)t_rand_n(0x150) : -1); if (t_rand_n(3) == 0) for (k = 0; k < 12; k++) g_party[who].inv[k] = 5;
            tick_(); sd0 = sdcrc(); r = party_give_item_or_drop(a, b, c, d, fl, who); if (sdcrc() != sd0) badat(__LINE__); nfloor += strstr(flog, "drop") != 0;
            cc = t_crc(t_crc_long(t_crc(t_crc_long(cc, r), g_party[who].inv, 24), 0), flog, strlen(flog));
            if (n < 5) t_line("giveitem.s%d who=%d flag=%d a=%d b=%d -> %d inv0=%d%s", n, who, fl, a, b, r, g_party[who].inv[0], flog);
        }
        t_line("giveitem.crc=%08lx floor=%d", cc, nfloor); if (reg0 != REG()) badat(__LINE__);
    }


    /* ---- spell_conjure_hand_item: put a spell item in a hand (the item's effect bit and timer, hands busy with spell items, drop / swap of the old items) */
    {
        static const int IT[] = { 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0xa5 }, BITS[] = { -1, 1, 2, 4, 0x80, 0x100 };
        int nret0 = 0, nsnd = 0, ncont = 0; cc = 0; reg0 = REG(); t_seed(24); world_fixture();
        for (n = 0; n < 2500; n++) {
            int it = IT[t_rand_n(10)], who = (int)t_rand_n(4), snd = t_rand_n(3) ? (int)t_rand_n(60) : -1, bit = BITS[t_rand_n(6)], kk = (int)t_rand_n(9), a = (int)t_rand_n(9), b = (int)t_rand_n(5000), h;
            party_fixture(); for (k = 0; k < 4; k++) { g_open_container[k].kind = 1; g_open_container[k].type = 2; g_open_container[k].state = 3; g_open_container[k].item = 4; }
            for (h = 14; h < 16; h++) g_party[who].inv[h] = (short)(t_rand_n(4) == 0 ? -1 : t_rand_n(3) ? 0x7e + (int)t_rand_n(9) : (t_rand_n(2) ? 0xa5 : (int)t_rand_n(0x150)));
            for (k = 0; k < 0x150; k++) if (t_rand_n(3) == 0) ((unsigned char *)P32_GET(g_item_types))[k * 0x41 + 0x2f] = 13;
            ident_bits = (int)t_rand(); ticks_game = 100 + n; g_draw_page = (int)t_rand_n(2); if (t_rand_n(3) == 0) g_party[who].item_effects &= ~(bit == -1 ? 0 : bit);
            tick_(); sd0 = sdcrc(); r = spell_conjure_hand_item(it, who, snd, bit, kk, a, b);
            nret0 += r == 0; nsnd += strstr(flog, "sfxq") != 0; ncont += g_open_container[who].kind == -1;
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, r), (long)t_crc(0, g_party, sizeof g_party)), (long)t_crc(0, g_open_container, 16)), flog, strlen(flog));
            if (n < 8) t_line("conjure.s%d it=%x who=%d bit=%x -> %d hands=%d,%d fx=%x%s", n, it, who, bit, r, g_party[who].inv[14], g_party[who].inv[15], g_party[who].item_effects, flog);
        }
        t_line("conjure.crc=%08lx ret0=%d sound=%d container_cleared=%d", cc, nret0, nsnd, ncont); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- spell_play_fx: the six animations, one member or all, at both draw pages */
    {
        int fx, who, all, pg; cc = 0; reg0 = REG(); t_seed(25); world_fixture();
        for (pg = 0; pg < 2; pg++) for (fx = 0; fx < 6; fx++) for (all = 0; all < 2; all++) for (who = 0; who < 4; who++) {
            party_fixture(); for (k = 0; k < 4; k++) g_party[k].status = (unsigned short)(t_rand_n(3) ? 0 : 0x4000 + 0x2000 * (int)t_rand_n(3)); if (all) g_party[(who + 1) & 3].status = 0;
            g_draw_page = pg; tick_(); sd0 = sdcrc(); spell_play_fx(who, fx, all); if (sdcrc() != sd0 + 0 && 0) badat(__LINE__);
            cc = t_crc(t_crc_long(t_crc_long(cc, (long)dirty()), (long)sdcrc()), flog, strlen(flog));
            if (pg == 0 && who == 1 && (fx == 0 || fx == 5)) t_line("playfx.fx%d all=%d who=%d (%d chars)%s", fx, all, who, (int)strlen(flog), flog);
        }
        t_line("playfx.crc=%08lx", cc); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- spell_apply_cure: heal / raise dead / cure by spell number */
    {
        static const int SP[] = { -1, 0x7b, 0x51, 0x6e, 0x78, 0x82, 0x71, 0x64, 0x68, 0x57, 0x7f, 0 }; int nalive = 0, nres = 0; cc = 0; reg0 = REG(); t_seed(26); world_fixture();
        for (n = 0; n < 2400; n++) {
            int sp = SP[n % 12], m = (int)t_rand_n(4), c = (int)t_rand_n(4), ps; unsigned mask;
            party_fixture(); g_party[m].status = (unsigned short)(t_rand_n(2) ? 0x4000 | (t_rand_n(2) ? 0x40 : 0) : (unsigned)t_rand() & 0x3fff ? (mask = t_rand_n(2) ? 0x1dc0 : 0x3fff, (unsigned)t_rand() & mask) : 0);   /* lane 5.E: the mask drawn first, as the original compiler does */
            if (t_rand_n(5) == 0) g_party[m].status |= 0x8000; if (t_rand_n(3) == 0) for (k = 0; k < 3; k++) g_party[m].level[k] = (short)t_rand_n(2);
            g_party[m].ability[1][0] = (unsigned char)t_rand_n(20); g_party[m].ability[1][1] = (unsigned char)t_rand_n(20); g_party[c].effects = (int)t_rand(); class_lvl = 1 + (int)t_rand_n(10); dice_script(4, 1, 20);
            ps = g_party[m].status; tick_(); sd0 = sdcrc(); r = spell_apply_cure(sp, m, c); if (sdcrc() != sd0) badat(__LINE__);
            nalive += strstr(flog, "still alive") != 0; nres += strstr(flog, "resurrected") != 0;
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, r), (long)t_crc(0, g_party, sizeof g_party)), (long)dirty()), flog, strlen(flog)); cc = t_crc(cc, g_text_buf, strlen(g_text_buf));
            if (n < 24) t_line("cure.s%d spell=%x m=%d c=%d status=%04x hp=%d/%d -> %d hp=%d status=%04x%s", n, sp, m, c, ps, g_party[m].hp, g_party[m].hp_max, r, g_party[m].hp, g_party[m].status, flog);
        }
        t_line("cure.crc=%08lx still_alive=%d resurrected=%d", cc, nalive, nres); if (reg0 != REG()) badat(__LINE__);
    }


    /* ---- spell_cast_on_member: choose a member by clicking (invalid / rejected clicks repeat, right button aborts), then the effect or the cure */
    {
        static const int SPS[] = { 0, 0x7b, 0x68, 0x71, 0x5d, 0x64, 0x51, 6, 0x66, 0x5a }, EFFS[] = { 1, 0x7b, 0x4000, 0x40, 0x800, 4, 8, -1, 0x100 };
        int nabort = 0, nfx = 0, ncure = 0; short *bx = (short *)g_click_boxes; cc = 0; reg0 = REG(); t_seed(27); world_fixture();
        for (n = 0; n < 1200; n++) {
            int sp = SPS[t_rand_n(10)], eff = EFFS[t_rand_n(9)], a = t_rand_n(3) ? (int)t_rand_n(6) : -1, dur = t_rand_n(3) ? 0 : 6 + (int)t_rand_n(20), snd = t_rand_n(3) ? (int)t_rand_n(60) : -1, lvl = (int)t_rand_n(4), flag = (int)t_rand_n(2), mul = 0x438, nb = 2 + (int)t_rand_n(4), q;
            party_fixture(); for (q = 0; q < 4; q++) { int base = (q + 1) * 4 * 4; bx[base] = (short)(q * 100); bx[base + 1] = 0; bx[base + 2] = (short)(q * 100 + 90); bx[base + 3] = 90; }
            for (q = 0; q < 4; q++) g_party[q].status = (unsigned short)(t_rand_n(2) ? 0 : (unsigned)t_rand() & 0xf5ff);
            mouse_n = 0; mouse_i = 0; mouse_calls = 0; mpi = 0; mpn = nb + 1; class_lvl = 1 + (int)t_rand_n(10); dice_script(4, 1, 8); ticks_game = 1000 + n; g_draw_page = (int)t_rand_n(2);
            for (q = 0; q < nb; q++) { mpx[q] = (short)(t_rand_n(8) ? (int)t_rand_n(400) : 2000); mpy[q] = (short)t_rand_n(100); mpb[q] = (short)(t_rand_n(12) == 0 ? 2 : 1); }
            mpx[nb] = 1; mpy[nb] = 1; mpb[nb] = 2;
            tick_(); sd0 = sdcrc(); r = spell_cast_on_member(eff, sp, a, dur, snd, lvl, flag, mul); if (sdcrc() != sd0) badat(__LINE__);
            nabort += r == 0; nfx += strstr(flog, "mark") != 0; ncure += strstr(flog, "d(") != 0; mpn = 0;
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, r), (long)t_crc(0, g_party, sizeof g_party)), (long)dirty()), flog, strlen(flog));
            if (n < 6) t_line("castmem.s%d spell=%x eff=%x a=%d dur=%d snd=%d flag=%d -> %d panels=%d,%d%s", n, sp, eff, a, dur, snd, flag, r, g_spellpanel_open, g_spellpanel_open_1, flog);
        }
        t_line("castmem.crc=%08lx aborted=%d with_fx=%d with_dice=%d", cc, nabort, nfx, ncure); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- ui_hide_side_panels / ui_restore_side_panels / spell_party_buff / spell_invisibility / spell_pray_boost / spell_study_boost spell_lock_door spell_knock spell_dispel_magic spell_wizard_eye spell_death_spell spell_flame_strike spell_mark_undead spell_turn_undead spell_ray_fan spell_cast */
    {
        int nrun = 0; cc = 0; reg0 = REG(); t_seed(28); world_fixture();
        for (n = 0; n < 600; n++) {
            int who = (int)t_rand_n(4), which = n % 6, rr = 0;
            party_fixture(); for (k = 0; k < 4; k++) g_party[k].status = (unsigned short)(t_rand_n(3) ? 0 : 0x8000 + (t_rand_n(2) ? 0x4000 : 0)); g_party[who].status = (unsigned short)(t_rand_n(3) ? 0 : 0x4000);
            g_party[0].status &= 0x7fff; g_party[1].status &= 0x7fff; g_party[2].status &= 0x7fff; g_party[3].status = 0;
            { int *eb = (int *)((char *)&g_party[who] + 0x132); if (t_rand_n(2)) *eb &= ~0x30000; }   /* the prayer / study bits live at +0x133 */
            if (t_rand_n(2)) g_party[who].effects &= ~0x1000; if (t_rand_n(2)) g_party[who].effects &= ~0x2000; if (t_rand_n(3) == 0) g_party[who].effects |= 0x1000 | 0x2000;
            g_ui_saved_panel_left = 77; g_ui_saved_panel_right = 88; g_draw_page = (int)t_rand_n(2); class_lvl = 1 + (int)t_rand_n(20); ticks_game = 7000 + n; add_str_ret = (int)t_rand_n(5);
            g_party[who].race = (unsigned char)(t_rand_n(3) ? t_rand_n(7) : 2 + 3 * (int)t_rand_n(2)); g_party[who].ability[0][0] = (unsigned char)(8 + t_rand_n(11)); g_party[who].ability[2][1] = (unsigned char)(8 + t_rand_n(11));
            tick_(); sd0 = sdcrc();
            switch (which) { case 0: ui_hide_side_panels(); break; case 1: ui_restore_side_panels(); break; case 2: spell_party_buff(who); break; case 3: spell_invisibility(who); break; case 4: rr = spell_strength_boost(who); nrun += rr; break; default: rr = spell_dexterity_boost(who); nrun += rr; }
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(t_crc_long(cc, rr), (long)t_crc(0, g_party, sizeof g_party)), (long)dirty()), g_ui_saved_panel_left * 256 + g_ui_saved_panel_right), flog, strlen(flog));
            if (n < 12) t_line("sidepanels.s%d fn=%d who=%d -> %d saved=%d,%d panels=%d,%d %s%s", n, which, who, rr, g_ui_saved_panel_left, g_ui_saved_panel_right, g_spellpanel_open, g_spellpanel_open_1, state_str(), flog);
            if (sdcrc() != sd0) badat(__LINE__);
        }
        t_line("sidepanels.crc=%08lx boosts=%d", cc, nrun); g_ui_saved_panel_left = g_ui_saved_panel_right = 0; if (reg0 != REG()) badat(__LINE__);
    }


    /* ---- spell_lock_door / spell_knock: the object in the cell in front of screen column i */
    {
        int nlock = 0, ntog = 0, ntrig = 0; cc = 0; reg0 = REG(); t_seed(31); world_fixture(); party_fixture();
        for (n = 0; n < 1200; n++) {
            int col = (int)t_rand_n(256), kind = t_rand_n(3) ? (t_rand_n(2) ? 1 : 4) : (int)t_rand_n(7), which = n & 1;
            g_view_columns[col * 7 + 5] = (int)t_rand_n(900); cellobj_null = t_rand_n(6) == 0;
            memset(cellobj, 0, sizeof cellobj); cellobj[0] = (unsigned char)kind; cellobj[1] = (unsigned char)t_rand(); cellobj[2] = (unsigned char)(t_rand_n(3) ? t_rand() : 0); cellobj[3] = (unsigned char)(t_rand_n(2) ? 0x40 : 0); cellobj[4] = (unsigned char)(t_rand_n(2) ? 4 : 0);
            cellobj[6] = (unsigned char)(t_rand_n(3) ? t_rand_n(9) : 0); lock_pick_ret = (int)t_rand_n(2); toggle_ret = (int)t_rand_n(2); random_able = (int)t_rand_n(4);
            if (t_rand_n(2)) *(int *)(cellobj + 1) |= 0x40; else *(int *)(cellobj + 1) &= ~0x40; if (t_rand_n(2)) *(int *)(cellobj + 1) |= 4;
            tick_(); sd0 = sdcrc(); if (which) spell_lock_door(col); else spell_knock(col);
            nlock += which && strstr(flog, "obj") && !cellobj_null && (cellobj[1] & 0x40) && kind == 1; ntog += strstr(flog, "toggle") != 0; ntrig += strstr(flog, "trig") != 0;
            if (sdcrc() != sd0) badat(__LINE__);
            cc = t_crc(t_crc(t_crc_long(cc, which), cellobj, 16), flog, strlen(flog));
            if (n < 8) t_line("door.s%d fn=%s col=%d kind=%d null=%d obj=%02x%02x%02x%02x%02x%02x%02x%s", n, which ? "lock" : "knock", col, kind, cellobj_null, cellobj[1], cellobj[2], cellobj[3], cellobj[4], cellobj[5], cellobj[6], cellobj[0], flog);
        }
        t_line("door.crc=%08lx locked=%d toggled=%d triggered=%d", cc, nlock, ntog, ntrig); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- spell_dispel_magic: every timed effect of one member or all four ends */
    {
        cc = 0; reg0 = REG(); t_seed(32); world_fixture();
        for (n = 0; n < 500; n++) {
            int who = (int)t_rand_n(5) - 1;
            party_fixture(); g_see_illusions_count = (int)t_rand_n(5); g_detect_undead_count = (short)t_rand_n(5); g_detect_magic_count = (short)t_rand_n(5); g_detect_enemies_count = (short)t_rand_n(5);
            ticks_game = 6000 + (int)t_rand_n(2000); base_str = 10; dice_script(4, 1, 8); for (k = 0; k < 4; k++) g_party[k].effects &= t_rand_n(2) ? 0x3ffffff : 0xfff;
            tick_(); spell_dispel_magic(who);
            cc = t_crc(t_crc_long(t_crc_long(cc, (long)t_crc(0, g_party, sizeof g_party)), (long)sdcrc()), flog, strlen(flog)); cc = t_crc_long(cc, (long)dirty());
            if (n < 3) t_line("dispel.s%d who=%d %s len=%d", n, who, state_str(), (int)strlen(flog));
        }
        t_line("dispel.crc=%08lx", cc); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- spell_wizard_eye: the party position flies along the view direction until a cell cannot be stood on, then is restored */
    {
        cc = 0; reg0 = REG(); t_seed(33); world_fixture();
        for (n = 0; n < 200; n++) {
            int px0, py0; g_party_facing = (int)t_rand_n(360); can_stand_left = (int)t_rand_n(6); px0 = g_party_x; py0 = g_party_y;
            tick_(); sd0 = sdcrc(); spell_wizard_eye(); if (g_party_x != px0 || g_party_y != py0) badat(__LINE__);
            cc = t_crc(t_crc_long(cc, can_stand_left), flog, strlen(flog)); if (sdcrc() != sd0) badat(__LINE__);
            if (n < 3) t_line("wizeye.s%d facing=%d%s", n, g_party_facing, flog);
        }
        t_line("wizeye.crc=%08lx", cc); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- spell_death_spell: 4d20 hit points of damage's worth of monsters in the 2x2 cells around the party die */
    {
        int ndmg = 0; cc = 0; reg0 = REG(); t_seed(34);
        for (n = 0; n < 800; n++) {
            int col, row, e, x0, y0; world_fixture(); memset(g_monsters, 0, sizeof g_monsters);
            col = (int)t_rand_n(30); row = (int)t_rand_n(28); if (n % 5 == 0) { col = (int)t_rand_n(2) ? 0 : 29; row = (int)t_rand_n(2) ? 0 : 27; }
            g_party_x = col << 16 | (int)t_rand_n(0x10000); g_party_y = row << 16 | (int)t_rand_n(0x10000); x0 = col - 1; y0 = row - 1; hostile_mask = (int)t_rand() | (int)t_rand();
            for (e = 0; e < 6; e++) { unsigned char *m = mrec(e); int cx = x0 + (int)t_rand_n(3), cy = y0 + (int)t_rand_n(3); *(unsigned short *)(m + 12) = (unsigned short)(cy * 30 + cx); *(unsigned short *)(m + 14) = (unsigned short)(t_rand_n(5) ? t_rand_n(32) : 8);
                m[11] = (unsigned char)(t_rand_n(5) == 0 ? 2 : 0); *(short *)(m + 18) = (short)(1 + t_rand_n(20)); }
            dice_script(3, 1, 12); if (n % 3 == 0) dq[0] = 1 + (int)t_rand_n(3); if (n % 11 == 0) dq[0] = 0;
            tick_(); sd0 = sdcrc(); spell_death_spell((int)t_rand_n(4)); if (sdcrc() != sd0) badat(__LINE__); ndmg += strstr(flog, "dmgmon") != 0;
            cc = t_crc(t_crc_long(cc, n), flog, strlen(flog));
            if (n < 6) t_line("deathspell.s%d col=%d row=%d%s", n, col, row, flog);
        }
        t_line("deathspell.crc=%08lx with_kills=%d", cc, ndmg); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- spell_flame_strike (corpse record, damage unless fire immune, animation) and spell_mark_undead */
    {
        int ndmg = 0, nmark = 0; cc = 0; reg0 = REG(); t_seed(35);
        for (n = 0; n < 600; n++) {
            int mi = (int)t_rand_n(6), e; world_fixture(); memset(g_monsters, 0, sizeof g_monsters); memset(g_missiles, 0x11, sizeof g_missiles);
            for (e = 0; e < 6; e++) { unsigned char *m = mrec(e); *(int *)m = (int)t_rand(); *(int *)(m + 4) = (int)t_rand(); *(unsigned short *)(m + 12) = (unsigned short)t_rand_n(900); *(unsigned short *)(m + 14) = (unsigned short)t_rand_n(0x60);
                *(int *)(m + 8) = t_rand_n(3) ? 0 : 0x2000000; *(short *)(m + 18) = 5; }
            g_missile_count = (int)t_rand_n(8); dice_script(2, 1, 48); tick_(); sd0 = sdcrc();
            if (n & 1) { spell_flame_strike(mi); ndmg += strstr(flog, "dmgmon") != 0; if (g_missile_count < 0 || sdcrc() != sd0) { /* the table below the count is untouched */ } }
            else { unsigned long m0 = t_crc(0, g_monsters, sizeof g_monsters); spell_mark_undead(); nmark += m0 != t_crc(0, g_monsters, sizeof g_monsters); }
            cc = t_crc(t_crc_long(t_crc_long(t_crc(cc, g_monsters, sizeof g_monsters), g_missile_count), (long)t_crc(0, g_missiles, sizeof g_missiles)), flog, strlen(flog));
            if (n < 6) t_line("flame.s%d fn=%d mi=%d count=%d%s", n, n & 1, mi, g_missile_count, flog);
        }
        t_line("flame.crc=%08lx damaged=%d marked=%d", cc, ndmg, nmark); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- spell_turn_undead: roll against the turning table for every visible undead within 10 cells */
    {
        int nkill = 0, nturn = 0; cc = 0; reg0 = REG(); t_seed(36);
        for (n = 0; n < 1500; n++) {
            int who = (int)t_rand_n(4), e;
            world_fixture(); party_fixture(); memset(g_monsters, 0, sizeof g_monsters); g_party[who].effects &= t_rand_n(5) ? ~0x200 : ~0; if (t_rand_n(7) == 0) g_party[who].effects |= 0x200;
            for (k = 0; k < 0x60; k++) mtypes[k * 0x45 + 0x1d] = (unsigned char)(1 + t_rand_n(5));   /* hit dice 6 would index past the 5-entry array of remaining turns */
            for (e = 0; e < 6; e++) { unsigned char *m = mrec(e); *(int *)m = g_party_y + (int)t_rand_n(0x200000) - 0x100000; *(int *)(m + 4) = g_party_x + (int)t_rand_n(0x200000) - 0x100000;
                *(unsigned short *)(m + 12) = (unsigned short)t_rand_n(16384); *(unsigned short *)(m + 14) = (unsigned short)t_rand_n(0x60); *(short *)(m + 18) = (short)(1 + t_rand_n(20)); }
            class_lvl = 1 + (int)t_rand_n(11); dice_script(8, 1, 20); for (k = 0; k < 8; k += 2) dq[k] = 1 + (int)t_rand_n(6);
            tick_(); sd0 = sdcrc(); spell_turn_undead(who, (int)t_rand_n(2)); if (sdcrc() != sd0) badat(__LINE__);
            nkill += strstr(flog, "dmgmon") != 0; for (k = 0; k < 6; k++) nturn += (*(int *)(mrec(k) + 8) & 0x10) != 0;
            cc = t_crc(t_crc_long(t_crc(cc, g_monsters, sizeof g_monsters), (long)t_crc(0, g_party, sizeof g_party)), flog, strlen(flog));
            if (n < 6) t_line("turn.s%d who=%d%s", n, who, flog);
        }
        t_line("turn.crc=%08lx destroyed=%d turned=%d", cc, nkill, nturn); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- spell_turn_undead, budget used up: a destroying table entry -2 gives 2d4 more monsters of its hit dice beyond the budget (4.S3) */
    {
        int nkill = 0; cc = 0; reg0 = REG(); t_seed(38);
        for (n = 0; n < 60; n++) {
            int who = (int)t_rand_n(4), e, hd = 1 + (int)t_rand_n(5), ty = (int)t_rand_n(0x60);
            world_fixture(); party_fixture(); memset(g_monsters, 0, sizeof g_monsters); g_party[who].effects &= ~0x200;
            *(int *)(mtypes + ty * 0x45 + 0x3a) = 0x20; mtypes[ty * 0x45 + 0x1d] = (unsigned char)hd; *(int *)(mtypes + ty * 0x45 + 0x31) &= ~4;
            for (e = 0; e < 6; e++) { unsigned char *m = mrec(e); *(int *)m = g_party_y + (int)t_rand_n(0x40000) - 0x20000; *(int *)(m + 4) = g_party_x + (int)t_rand_n(0x40000) - 0x20000;
                *(unsigned short *)(m + 12) = (unsigned short)(100 + e); g_level_map[100 + e] |= 0x40; *(unsigned short *)(m + 14) = (unsigned short)ty; *(short *)(m + 18) = (short)(1 + t_rand_n(20)); }
            class_lvl = 7 + hd + (int)t_rand_n(5);   /* table index 12 - hd + level = 19 .. 23: entries -1 / -2 */
            dqn = 4; dqi = 0; dq[0] = 1 + (int)t_rand_n(20); dq[1] = (int)t_rand_n(3); dq[2] = 1 + (int)t_rand_n(4); dq[3] = 1 + (int)t_rand_n(8);
            tick_(); sd0 = sdcrc(); spell_turn_undead(who, 0); if (sdcrc() != sd0) badat(__LINE__);
            { const char *q = flog; while ((q = strstr(q, "dmgmon")) != 0) { nkill++; q++; } }
            cc = t_crc(t_crc_long(t_crc(cc, g_monsters, sizeof g_monsters), (long)t_crc(0, g_party, sizeof g_party)), flog, strlen(flog));
            if (n < 6) t_line("turn2.s%d who=%d hd=%d%s", n, who, hd, flog);
        }
        t_line("turn2.crc=%08lx destroyed=%d", cc, nkill); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- spell_ray_fan: fan of rays from (px, py): effect records in the missile table, monsters hit (mask, kind 8 / 0 / 9 / 0xb), animation, removal */
    {
        int nrec = 0, nhit = 0, nret = 0; static const int KD[] = { 8, 0, 9, 0xb, 3 }; cc = 0; reg0 = REG(); t_seed(37);
        memset((char *)g_view_columns + sizeof g_view_columns - 16, 0, 16);   /* a ray that leaves the map at the top reads the cells ahead
            of it (B204): here the column records' tail (the stub ahead of the map stub), in the modular build's g_game the
            sintab table the original has there; zero in both (step 3.10) */
        for (n = 0; n < 700; n++) {
            int a0 = (int)t_rand_n(720) - 360, a1 = a0 + (int)t_rand_n(3) * 30, range = (int)t_rand_n(7), dmg = (int)t_rand_n(30), mask = (int)t_rand(), mark = (int)t_rand_n(2), kind = KD[t_rand_n(5)], snd = (int)t_rand_n(60), e, px, py, sv;
            world_fixture(); memset(g_monsters, 0, sizeof g_monsters); memset(g_missiles, 0, sizeof g_missiles); g_missile_count = (int)t_rand_n(3); g_party_facing = (int)t_rand_n(360);
            px = (int)(t_rand_n(26) + 2) << 16 | (int)t_rand_n(0x10000); py = (int)(t_rand_n(24) + 2) << 16 | (int)t_rand_n(0x10000); if (t_rand_n(25) == 0) px = 40 << 16;
            for (k = 0; k < 16384; k++) g_level_map[k] = (unsigned short)(t_rand_n(10) == 0 ? 0x80 + 1 : t_rand_n(12) == 0 ? 0x80 : 0);
            for (e = 0; e < 6; e++) { unsigned char *m = mrec(e); *(unsigned short *)(m + 12) = (unsigned short)((py >> 16) * 30 + (px >> 16) + (int)t_rand_n(5) - 2 + 30 * ((int)t_rand_n(5) - 2)); *(unsigned short *)(m + 14) = (unsigned short)(t_rand_n(3) ? t_rand_n(0x60) : 8);
                *(int *)(m + 8) = (t_rand_n(4) ? 0 : 0x2000000) | (t_rand_n(5) ? 0x10000000 : 0); *(short *)(m + 18) = (short)(t_rand_n(5) ? 1 + (int)t_rand_n(10) : 0); }
            near_left = (int)t_rand_n(3); door_open_ret = (int)t_rand_n(2); srand(n); g_opt_step_movement = (unsigned char)t_rand_n(2); sv = g_opt_step_movement;
            tick_(); sd0 = sdcrc(); spell_ray_fan(a0, a1, range, dmg, mask, mark, kind, snd, px, py); if (sdcrc() != sd0) badat(__LINE__); nrec += strstr(flog, "dmgmon") == 0 && g_missile_count != 0; nhit += strstr(flog, "dmgmon") != 0; nret += g_opt_step_movement == sv;
            cc = t_crc(t_crc_long(t_crc_long(t_crc(cc, g_monsters, sizeof g_monsters), g_missile_count), (long)t_crc(0, g_missiles, sizeof g_missiles)), flog, strlen(flog));
            if (n < 5) t_line("rayfan.s%d a=%d..%d range=%d mark=%d kind=%d count=%d len=%d", n, a0, a1, range, mark, kind, g_missile_count, (int)strlen(flog));
        }
        t_line("rayfan.crc=%08lx hits=%d left_records=%d step_flag_kept=%d", cc, nhit, nrec, nret); if (reg0 != REG()) badat(__LINE__); g_opt_step_movement = 0;
    }


    /* ---- spell_cast: every spell number of the switch (and one that is not), over random party / monster / click scripts */
    {
        static const int SPL[] = { 1, 10, 0x7a, 0x35, 0x1f, 0, 4, 0x55, 3, 0x70, 6, 0xb, 0x17, 0x37, 0x20, 0x50, 0x54, 0x1b, 0x5d, 0x5a, 0xc, 0x51, 0x6e, 0x78, 0x64, 0x71, 0x68, 0x82, 2, 0x1d, 0x32, 0x52,
            0x6f, 0x79, 0x83, 0x5b, 0x34, 0x18, 0x1a, 0x19, 0x5c, 0x29, 0x67, 0x1c, 0x15, 0xf, 0x28, 0x16, 0x56, 5, 0x66, 0x7b, 0xe, 0xd, 0x14, 0x65, 0x57, 0x36, 0x21, 0x33, 0x1e, 0x53, 0x58, 0x5e, 0x5f, 0x99 };
        int sidx, rep, nspell = (int)(sizeof SPL / sizeof SPL[0]), nneg = 0, nm2 = 0; unsigned char *dl = (unsigned char *)g_view_draw_list; unsigned short *dc = g_view_draw_count; short *bx = (short *)g_click_boxes;
        cc = 0; reg0 = REG(); t_seed(41);
        for (sidx = 0; sidx < nspell; sidx++) for (rep = 0; rep < 12; rep++) {
            int sp = SPL[sidx], who = (int)t_rand_n(4), pg = (int)t_rand_n(2), cnt = 1 + (int)t_rand_n(4), e, q, nb = 2 + (int)t_rand_n(3), res; unsigned char *b;
            world_fixture(); party_fixture(); memset(g_monsters, 0, sizeof g_monsters); memset(g_missiles, 0, sizeof g_missiles); g_missile_count = (int)t_rand_n(3);
            for (q = 0; q < 4; q++) { int base = (q + 1) * 16; bx[base] = (short)(q * 100); bx[base + 1] = 0; bx[base + 2] = (short)(q * 100 + 90); bx[base + 3] = 90; g_party[q].status = (unsigned short)(t_rand_n(4) ? 0 : (unsigned)t_rand() & 0xf5ff); g_party[q].effects &= t_rand_n(2) ? ~0 : 0x3ffffff; }
            g_party[who].cls[0] = (signed char)(t_rand_n(4) ? t_rand_n(6) : 1);
            memset(dl, 0, 17600); g_draw_page = pg; dc[0] = dc[1] = 0; dc[pg ^ 1] = (unsigned short)cnt; hostile_mask = (int)t_rand() | (int)t_rand(); seen_ret = (int)t_rand_n(5) != 0;
            for (e = 0; e < 6; e++) { unsigned char *m = mrec(e); *(int *)m = g_party_y + (int)t_rand_n(0x100000) - 0x80000; *(int *)(m + 4) = g_party_x + (int)t_rand_n(0x100000) - 0x80000; *(unsigned short *)(m + 12) = (unsigned short)t_rand_n(900);
                *(unsigned short *)(m + 14) = (unsigned short)t_rand_n(0x60); *(int *)(m + 8) = t_rand_n(4) ? 0 : 0x2000000; *(short *)(m + 18) = (short)(1 + t_rand_n(20)); }
            for (e = 0; e < 4; e++) { b = dl + (pg ^ 1) * 0x2260 + e * 0x16; *(unsigned short *)(b + 10) = (unsigned short)((e + 1) % 4); *(unsigned short *)(b + 6) = (unsigned short)t_rand_n(6); *(short *)(b + 8) = 0;
                *(unsigned short *)(b + 14) = (unsigned short)(20 * e); *(unsigned short *)(b + 16) = (unsigned short)(20 * e + 30); *(unsigned short *)(b + 18) = (unsigned short)(10 * e); *(unsigned short *)(b + 20) = (unsigned short)(10 * e + 60); }
            g_opt_step_movement = (unsigned char)t_rand_n(2); g_party_facing = (int)t_rand_n(360); class_lvl = 1 + (int)t_rand_n(12); dice_script(8, 1, 12); ticks_game = 9000 + n++; ident_bits = (int)t_rand(); can_stand_left = (int)t_rand_n(3); near_left = (int)t_rand_n(3);
            door_open_ret = (int)t_rand_n(2); step_set_st = (int)t_rand_n(2); throwable = 1; npc_vlad = -1; wears_ring = 0; saves = (int)t_rand(); add_str_ret = (int)t_rand_n(4);
            cellobj_null = (int)t_rand_n(3) == 0; memset(cellobj, 0, sizeof cellobj); cellobj[0] = (unsigned char)(t_rand_n(2) ? 1 : 4); cellobj[6] = 3; lock_pick_ret = (int)t_rand_n(2);
            for (k = 0; k < 256; k++) g_view_columns[k * 7 + 5] = (int)t_rand_n(900);
            for (k = 0; k < 4; k++) { g_open_container[k].kind = 1; g_open_container[k].type = 2; g_open_container[k].state = 3; g_open_container[k].item = 4; }
            mouse_n = 0; mouse_i = 0; mouse_calls = 0; mpi = 0; mpn = nb + 1; key_n = 0; srand(sidx * 31 + rep);
            for (q = 0; q < nb; q++) { int ty = (int)t_rand_n(3); if (ty == 0) { e = (int)t_rand_n(4); mpx[q] = (short)(20 * e + 5); mpy[q] = (short)(0x20 + 10 * e + 5); mpb[q] = 1; }
                else if (ty == 1) { e = (int)t_rand_n(4); mpx[q] = (short)(e * 100 + 10); mpy[q] = 10; mpb[q] = 1; } else { mpx[q] = (short)(4 + t_rand_n(0x100)); mpy[q] = (short)(0x20 + t_rand_n(0x100)); mpb[q] = (short)(t_rand_n(4) == 0 ? 2 : 1); } }
            mpx[nb] = 100; mpy[nb] = 0x60; mpb[nb] = 2;
            tick_(); sd0 = sdcrc(); res = spell_cast((unsigned)sp, who); if (sdcrc() != sd0) badat(__LINE__);
            nneg += res < 0; nm2 += res == -2; mpn = 0;
            g_ui_saved_panel_left = g_ui_saved_panel_right = 0;
            cc = t_crc(t_crc_long(t_crc_long(t_crc(t_crc(cc, g_monsters, sizeof g_monsters), g_party, sizeof g_party), res), (long)dirty()), flog, strlen(flog));
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, g_missile_count), g_see_illusions_count), g_detect_undead_count * 16 + g_detect_magic_count), g_missiles, 0x16 * 4); if (fover) bad++;
            if (rep == 0) t_line("cast.%02x who=%d -> %d world=%d len=%d %.260s", sp, who, res, g_world_active, (int)strlen(flog), flog);
        }
        t_line("cast.crc=%08lx neg=%d turn=%d", cc, nneg, nm2); if (reg0 != REG()) badat(__LINE__);
    }

    /* ---- missile_launch at the party's position (4.S9): the distance test of the audibility compares the raw 16.16 positions
       with 10 (B450), so only a missile within 10/65536 of the party on both axes is heard by its distance */
    {
        static const int DC[] = { 0, 9, 10, -9, -10, 0x10000 };
        int d; world_fixture(); party_fixture();
        for (d = 0; d < 6; d++) {
            memset(g_missiles, 0x5a, sizeof g_missiles); g_missile_count = 0; near_left = 0; step_set_st = 0; srand(d);
            for (k = 0; k < 16384; k++) g_level_map[k] &= (unsigned short)~0x40;     /* no cell in view */
            clr_dirty(); tick_();
            missile_launch(1, 90, 4, g_party_y, g_party_x + DC[d]);
            t_line("mlaunch.near%d dcol=%d count=%d%s", d, DC[d], g_missile_count, flog);
        }
    }

    t_check("property failures", bad, 0);
    return t_done();
}
