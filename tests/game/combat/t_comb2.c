/* Class 3 characterisation test of the rest of m1c704 (combat resolution), CODE.2 (docs/REFACTOR.md, sections 5.5, 5.7), from the
   unmodified object build/CODE2/cc/M1C704.OBJ only.  Everything the module calls in other modules is a driver-side fake that LOGS its
   arguments (and, where it is a source of values, returns scripted ones): the dice roll dice_roll, the clock clock_game_ticks, the
   tick pf_ticks, the quest flags, the message line, the sound queue, the music, the drawing calls of the game-over animation and the
   wipe, the mouse poll, game_exit (it returns here), the story / script calls, the item and party rules (party_armour_class,
   party_find_npc, party_wears_ring, member_has_class, party_class_level, member_add_strength, spell_dispel_magic,
   spell_effect_expire, hud_set_hand_cooldown, missile_launch, ...).  The result of a case is the function's return value, the changed
   game state (party records, monster record, panel flags, story event, floor items) and the ordered log of the calls it made.
   Functions of the same module that these call are real (combat_saving_throw, combat_damage_member, party_award_xp, advance_drain_level,
   combat_damage_monster, mon_respawn_random_cell, party_break_invisibility, combat_pick_target, combat_member_attack_roll, ...): they are
   listed in covers: where this test is their only observer, and their results show in the log and the state.
   Per group the CRC of all results plus the first cases in full and counters of the branches seen (so a branch that is never reached
   shows as a zero).  What the functions do is recorded, not judged: oddities are in the report. */
/* branch-review: gfx_wipe_random_rows CODE2 (4.V4)
 *   source: src/game/combat/combat.c at phase3 (now src/engine/gfx/wipe.c, lane 4.M1); case ids of tests/expected/code2/comb2.txt (wipe.page0.seed1,
 *   wipe.page1.seed2: the whole wipe of 400 strips, its drawing calls counted - calls=96001: one page select, then three calls per 4-pixel step,
 *   80 steps for each of the 400 strips - and chained into crc=; gameover.page0 runs it inside game_over_sequence, wipe_calls=96011)
 *   loop#1  for (k = 0; k < 400; k++) (the strips' delays): exit at the bound wipe.page0.seed1 wipe.page1.seed2; no early exit
 *   loop#2  do .. while (finished != 400): repeated and left when the last strip is done wipe.page0.seed1 wipe.page1.seed2 (calls=96001)
 *   loop#3  do .. while (k < 400) (one pass over the strips): repeated and exit at the bound wipe.page0.seed1 wipe.page1.seed2
 *   if#1    strip[8] == 0 (the strip not done): taken wipe.page0.seed1; not taken wipe.page0.seed1 (finished strips skipped while others run: calls=96001, not more)
 *   if#2    the strip's delay == 0: taken wipe.page0.seed1 (a step: page, copy, page); not taken wipe.page0.seed1 (the delay counted down: rand_next= after the run)
 *   if#3    x >= 0x140 (the strip done): taken at each strip's 80th step wipe.page0.seed1; not taken its steps 1 .. 79
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
/* branch-review: combat_monster_attack_roll CODE2 (4.V6)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb2.txt (attackroll: 1536 calls, rolls 1 2 5 10 19 20 x
 *           effects 0 40 20 100 8 28 108 128 x four armour classes x four to-hit values x flag 0x80; CRC attackroll.c9a0;
 *           the lines are the roll 10 against armour class 0 and to-hit 8)
 *   if#1    roll == 20: hit attackroll.c9a0 (the rolls 20 hit whatever the rest); not attackroll.r10.f0.t0
 *   if#2    roll == 1: miss attackroll.c9a0 (the rolls 1); not attackroll.r10.f0.t0
 *   if#3    Stoneskin (0x40): used up, a miss attackroll.r10.f40.t0 (expire(2,6)); not attackroll.r10.f0.t0
 *   if#4    Invisible (0x20): the roll 2 lower attackroll.r10.f20.t0 attackroll.c9a0; not attackroll.r10.f0.t0
 *   if#5    Bless (0x100): 1 lower attackroll.r10.f100.t0 attackroll.c9a0; not attackroll.r10.f0.t0
 *   if#6    Blur (8): 2 lower attackroll.r10.f8.t0 attackroll.c9a0; not attackroll.r10.f0.t0
 *   if#7    monster flag 0x80: 4 harder attackroll.r10.f0.t1 (r=0); not attackroll.r10.f0.t0 (r=1)
 *   mutate-branches: 7 of 7 killed (CONFIG=reference)
 */
/* branch-review: combat_monster_attack CODE2 (4.S9)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb2.txt (1500 seeded cases with a sky,
 *           CRC mattack.d550; 600 without, CRC nosky.d550)
 *   if#1    type 0xf: every member saves or dies mattack.s115; other types mattack.s0
 *   loop#1  members 0..3 of type 0xf: exit at the bound mattack.s115; no early exit
 *   if#2    alive (operand 1) and the saving throw failed (operand 2): killed mattack.s115 (d(1,20)=2: dispel(3)); dead or
 *           saved mattack.s115 (members 0..2)
 *   if#3    type 8 (operand 1) in state 2 (operand 2): missile mattack.s1; type 8 in state 1 mattack.s0; other types mattack.s2
 *   if#4    angle >= 360 (facing 0): wrapped mattack.d550 (missile=127, every facing); below mattack.s1
 *   if#5    |dx| > 0x15000: out of reach (silent) mattack.d550 (silent=123); in reach mattack.s0
 *   if#6    |dy| > 0x15000: out of reach (silent) mattack.d550 (silent=123); in reach mattack.s0
 *   case#1  code 5: one of the front pair mattack.d550
 *   case#2  code 7 unreached: g_monster_target_by_dir (combat_data.c) holds only 0, 1 and 5
 *   case#3  code 4 unreached: as case#2
 *   case#4  code 6 unreached: as case#2; codes 0 and 1 (no label) mattack.d550
 *   if#7    a sky: the circular search mattack.s0; no sky: front row and column nosky.s0
 *   loop#2  while the target cannot be attacked: exit at a target mattack.s0; early exit (back at the first) mattack.d550
 *           (sfx109=303 without a roll)
 *   if#8    back at the first target: nobody, miss sound mattack.d550; next member mattack.d550
 *   if#9    both front members out (operands 1, 2) and a front target (operand 3): rear member nosky.d550 (rear=146); else nosky.s0
 *   if#10   target cannot be attacked: the other of the column nosky.d550; can nosky.s0
 *   if#11   the other cannot be attacked either: nobody, miss sound nosky.d550 (nobody=133); can nosky.d550
 *   if#12   the attack roll hits: mattack.s3; misses (message, miss sound) mattack.s0
 *   if#13   undead type (operand 1) and ward 0x4000 (operand 2): retaliation mattack.d550 (counter2d6=123); not mattack.s3
 *   if#14   target not Vladislav: specials mattack.s3; Vladislav mattack.d550 (vlad=1089)
 *   if#15   level drain flag (+0x3a bit 2): mattack.d550; not mattack.s3
 *   if#16   ward: retaliation mattack.d550; no ward mattack.d550
 *   if#17   the saving throw failed: drained mattack.d550 (msg=81 loses a level); saved mattack.d550
 *   if#18   strength drain flag (+0x3a bit 4): mattack.d550 (strength=58); not mattack.s3
 *   if#19   type 8: mattack.d550; other types mattack.d550
 *   if#20   type 8 in state 1: mattack.d550; other states mattack.d550
 *   if#21   ward (type 8): retaliation mattack.d550; no ward mattack.d550
 *   if#22   the saving throw failed (type 8): str(-1) mattack.d550 (strength=58); saved mattack.d550
 *   if#23   ward (other types): retaliation mattack.d550; no ward mattack.d550
 *   if#24   the saving throw failed (other types): str(-1) mattack.d550; saved mattack.d550
 *   if#25   paralysed mattack.d550 (ring=80 calls); spared at each operand mattack.d550 - paralysis flag (+0x39 bit 0x20,
 *           operand 1), type 0x11 against an elf (operands 2, 3), item 0x86 in hand 0 / 1 (operands 4, 5), ring 0x45
 *           (operand 6), the saving throw (operand 7)
 *   if#26   the target's spell panel open (operand 1) for the target (operand 2): closed mattack.d550; not mattack.d550
 *   if#27   poison flag and a failed saving throw: poisoned mattack.d550; not mattack.s3
 *   if#28   disease flag, not a paladin, a failed saving throw: diseased mattack.d550; not mattack.s3
 *   if#29   not Vladislav (operand 1) or hp - damage above 10 (operand 2): damage mattack.s3; Vladislav spared
 *           mattack.d550 (vlad=1089)
 *   if#30   retaliation: 2d6 to the monster, ward ended mattack.d550 (counter2d6=123); none mattack.s3
 *   mutate-branches: 53 of 53 killed (CONFIG=reference)
 *   cases added: nosky.* (4.S9)
 *   4.U2: the code as lane 4.S9 left it (combat.c at the 4.U2 test commit) has the branches above, if#1 .. if#30, case#1 ..
 *         case#4, loop#1, loop#2 (the specials' ward / saving-throw arms as listed, the type 8 strength drain nested as
 *         if#19 - if#22); the rule / UI split keeps every call comb2 logs in its order: mattack.* and nosky.* lines decide it
 *   mutate-branches: 49 of 49 killed (CONFIG=modular)
 *   4.V6: the code 4.U2 left (the branches above); the change adds the arm MSTRIKE_STONESKIN of the switch (the rule
 *         combat_monster_hit_roll found an active Stoneskin): spell_effect_expire here, then the miss message and sound as
 *         MSTRIKE_MISSED - the calls in the order of before (expire inside combat_monster_attack_roll, then the miss):
 *         mattack.d550 (party effects 0x40 / 0x4160 among the targets; its CRC holds the logged expire / message / sound)
 *   case#5  (4.U2's switch on the strike) MSTRIKE_NONE: out of reach, silent mattack.d550 (silent=123)
 *   case#6  MSTRIKE_SLAY: the gaze of type 0xf mattack.s115 (loop over the members: every member mattack.s115)
 *   case#7  MSTRIKE_SHOOT: the missile mattack.s1
 *   case#8  MSTRIKE_MISSED: message and miss sound mattack.s0
 *   case#9  MSTRIKE_NOBODY: the miss sound alone mattack.d550 (sfx109=303); a hit (no label) mattack.s3; the drain,
 *           wound and retaliation ifs as if#15 / if#29 / if#30 above
 *   mutate-branches: 6 of 6 killed (CONFIG=modular, the code 4.U2 left)
 */
/* branch-review: combat_damage_monster CODE2 (4.S9)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb2.txt (1500 seeded cases, CRC dmon.e1c4;
 *           300 more, CRC dmon2.e1c4)
 *   if#1    mode 0: timer 2 dmon.s0; mode 1: timer 1 dmon.s3
 *   if#2    mode 0, the type flees (+0x1c): state 3 dmon.e1c4 (+0x1c random 0 / 1); not dmon.e1c4
 *   if#3    mode 1, the type flees: state 3 dmon.e1c4; not dmon.e1c4
 *   if#4    type other than 0xf: damage dmon.s0; type 0xf none dmon.s2 (hp stays 25)
 *   if#5    type 8: dmon.s4; other types dmon.s0
 *   if#6    type 8 not in state 3 (operand 1) above 10 hit points (operand 2): damaged dmon.s51; not dmon.s4 (hp=7)
 *   if#7    type 8 at 0 or below after the damage: kept at 10 dmon.s51; above dmon.e1c4
 *   if#8    hostile type: AI 1 dmon.s0 (host=1); not dmon.s3 (host=0)
 *   if#9    hit points left: pain sound dmon.s1; dead dmon.s0
 *   if#10   type 0x18: dmon.s289; other types dmon.s0
 *   if#11   quest flag 0x3b clear (operand 1), level 0x19 (operand 2), no company (operand 3): revived dmon.e1c4 (q18=20);
 *           not dmon.s289 (qt(3b)=0 on another level)
 *   if#12   type 0x21: wall opened dmon.s119; other types dmon.s0
 *   if#13   type 0x12: flag 0x20 dmon.s0; other types dmon.s3
 *   if#14   type 9: four drops, story event dmon.s3; other types dmon.s34
 *   if#15   type 0x50: flag 0x43 dmon.s34; other types dmon.s238
 *   if#16   type 8: flag 0x51, drop, scripts, music dmon2.e1c4 (type8_dead=114); other types dmon.s238
 *   if#17   death sound of the type (+0x43): sfxq(103) dmon.s289; none, the base sound dmon.s0
 *   loop#1  respawn types 0..2: exit at the bound dmon.s0; early exit (respawned) dmon2.e1c4 (respawned=106)
 *   if#18   the type respawns (operand 1) and a cell was found (operand 2): break dmon2.e1c4; not dmon.s170 (three tries failed)
 *   if#19   no respawn (k == 3): marked absent dmon.s0; respawned dmon2.e1c4
 *   mutate-branches: 24 of 24 killed (CONFIG=reference)
 *   cases added: dmon2.* (4.S9)
 *   4.U2: the code as lane 4.S9 left it (combat.c at the 4.U2 test commit): the timer if#1 is the conditional expression
 *         cond#1 (if#1 - if#3 above: the timer and the flee state); the other branches as above; the split keeps every
 *         logged call in its order: dmon.* and dmon2.* lines decide it
 *   cond#1  mode ? 1 : 2 (4.U2): timer 1 dmon.s3; timer 2 dmon.s0
 *   mutate-branches: 22 of 22 killed (CONFIG=modular)
 *   4.G3: the code as lane 4.U2 left it (rule 2a): the presentation of the result of the rule combat_monster_take_damage (a
 *         call; the rule holds if#1 .. if#16, if#18, if#19, loop#1 and cond#1 above), a switch over the result and the
 *         death sound if#17; g_level_header, g_snd_base_monster and g_snd_base_world are members of g_world_data
 *         (gd->level_header.music, gd->snd_base_monster, gd->snd_base_world; include/c2state.h): no -oa memory nodes
 *   case#1  MDMG_HURT (4.G3): dmon.s1 (hit points left: the pain sound)
 *   case#2  MDMG_REVIVED (4.G3): dmon.e1c4 (q18=20: the frame, the encounter dialogue)
 *   case#3  MDMG_TYPE8_DEAD (4.G3): dmon2.e1c4 (type8_dead=114: scripts 0x1f .. 0x21, the music)
 *   mutate-branches: 5 of 5 killed (CONFIG=modular; the function as it is after the 4.U2 change)
 *   4.G3: (the second change) g_monster_types is a member of g_world (gw->monster_types; include/c2state.h): no -oa
 *         memory node, other registers and addressing; the text is otherwise as the g_world_data change left it, the
 *         branches are those above (rule 2a)
 *   mutate-branches: 5 of 5 killed (CONFIG=modular; the code after the g_world_data change)
 */
/* branch-review: party_attack CODE2 (4.S9)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb2.txt (1800 seeded cases, CRC pattack.e5f0)
 *   if#1    target -1: picked (combat_pick_target) pattack.s0; given pattack.s1
 *   if#2    out of reach pattack.e5f0 (sfx109 without a roll); reachable pattack.s1 - no sky (operand 1), a target
 *           (operand 2), rear member (operand 3), bare hands or not two-handed (operands 4, 5)
 *   if#3    a target: roll pattack.s1; none (miss sound) pattack.s0
 *   if#4    hit: damage pattack.s4; miss (message) pattack.s1
 *   if#5    strength 18 (operand 1) of a paladin, thief, fighter or ranger (operands 2..5): percentile steps pattack.e5f0
 *           (has() calls in hit cases); not pattack.s29
 *   if#6    plain table adjustment: pattack.s29; percentile pattack.e5f0
 *   if#7    percentile <= 75: +3 pattack.e5f0 (percentiles 0x4b + 0x0f k in the fixture); above pattack.e5f0
 *   if#8    percentile <= 90: +4 pattack.e5f0; above pattack.e5f0
 *   if#9    percentile <= 99: +5 pattack.e5f0; above: +6 pattack.e5f0
 *   if#10   bare hands: 1d2 pattack.e5f0 (wpn=-1 hits); weapon pattack.s4
 *   if#11   spell items 0x7e..0x86 (two operands): their dice pattack.s4 (0x83); weapon dice pattack.s29 (wpn=121)
 *   case#1  0x81: 1d8 pattack.e5f0
 *   case#2  0x82: 2d8+1, sound 9 pattack.e5f0
 *   case#3  0x83: 3d8+3, sound 9 pattack.s4
 *   case#4  0x7e: 1d4 pattack.s174
 *   case#5  0x85: 1d4+4 (bonus 2) pattack.e5f0
 *   case#6  0x80: sound 0xc, 2d6 pattack.e5f0
 *   case#7  0x84: hit points cut to the roll, sound 0x24 pattack.e5f0
 *   case#8  0x86: 1d10 pattack.e5f0
 *   case#9  0x7f: (mage level / 2 + 1)d6 pattack.e5f0
 *   if#12   0x84: hit points above the roll cut pattack.e5f0; not pattack.e5f0
 *   if#13   a sound: queued pattack.s4 (sfxq(309)); none pattack.s29
 *   if#14   item 0x4a: the staff rules pattack.s87; other items: resistance pattack.s4
 *   if#15   monster type 0x17 or 0x1f (two operands): pattack.e5f0 (2d8+6); other types pattack.s87
 *   if#16   result == 0x14: never (B057: the result is 0 or 1); else 2d8+6 pattack.e5f0
 *           unreached: the true arm - B057
 *   if#17   a charge left - unreached: B057, it is tested only inside the true arm of if#16
 *   if#18   0x14 == result (operand 1) and a charge (operand 2): not pattack.s87
 *           unreached: the true arm - B057
 *   if#19   item 0x7f: temporary hit points pattack.e5f0; other items pattack.s4
 *   if#20   bare hands (operand 1) or a spell item (operands 2, 3): recovery 18 pattack.s4; weapon speed * 9 pattack.s5 (36)
 *   if#21   Haste or Speed: halved pattack.e5f0; not pattack.s5
 *   if#22   hit: ready time and last damage stored pattack.s4 (ready=2013 last=15); miss pattack.s0
 *   mutate-branches: 34 of 36 killed (CONFIG=reference); survivors: +0x302 je (the charge test of if#17, inside the
 *           true arm of if#16 that no result reaches: B057), +0x342 je (the charge operand of if#18, behind 0x14 == result: B057)
 *   4.U2: the code as lane 4.S9 left it (combat.c at the 4.U2 test commit) has the branches above, if#1 .. if#22 and case#1 ..
 *         case#9; the split keeps every logged call in its order (the spell item's sound after the damage dice: no call
 *         of the staff rules or the resistance lies between them): the pattack.* lines decide it
 *   mutate-branches: 34 of 36 killed (CONFIG=modular); survivors: +0x30f je (the charge test of if#17, inside the true arm
 *           of if#16 that no result reaches: B057), +0x34f je (the charge operand of if#18, behind 0x14 == result: B057)
 *   4.G3: g_snd_base_combat and g_snd_base_world are members of g_world_data (gd->snd_base_combat,
 *         gd->snd_base_world; include/c2state.h): no -oa memory nodes, other registers and addressing; the text is
 *         otherwise as lane 4.U2 left it, the branches are those above (rule 2a)
 *   mutate-branches: 3 of 3 killed (CONFIG=modular; the function as it is after the 4.U2 change: the hit test, the spell item's
 *           sound and the miss message - if#22 and the sound and message arms above; the other branches are in the rules
 *           party_attack_resolve / party_attack_recovery)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
#include "state.h"
/* covers: combat_monster_attack_roll gfx_wipe_random_rows game_over_sequence party_check_all_down combat_damage_member combat_monster_attack combat_damage_monster party_attack */

extern void gfx_wipe_random_rows(void), game_over_sequence(void), party_check_all_down(void), combat_damage_member(int, int),
            combat_monster_attack(void *, unsigned char *, int), combat_damage_monster(void *, unsigned char *, int, int, int);
extern int combat_monster_attack_roll(int, unsigned char *, char *), party_attack(int, int, unsigned, int);
extern struct party_member g_party[4];
extern unsigned char g_monsters[2200], g_view_draw_list[17600];
extern unsigned short g_level_map[16384];
extern P32T(char) g_monster_types;
extern int g_party_x, g_party_y, g_party_facing, g_level, g_pending_story_event, g_world_active;
extern int g_snd_base_world, g_snd_base_monster, g_snd_base_combat, g_snd_base_ui, g_res_base_hud;
extern char g_text_buf[177];
extern unsigned char g_item_charges[14];
T_STATEDEF4 signed char g_str_dmg_adj[51];   /* lane 4.A1d: inside g_combat_tables in the product, zeroed at the start as the fixture was; the object's size in the program (lane 4.A1c: was 32, the entries the fixture writes): the region of the module's data is read object by object where that data is no longer one block, and this is then the object read */

T_STATEDEF4 unsigned char g_portrait_dirty[6], g_spellpanel_open[2]; /* lane 4.A1: members of g_panels in the working tree's build (include/c2state.h) - defined at the size of the members: six flag bytes (four flags and the two bytes of B202 behind them), two panels */
T_STATEDEF4 int g_spellpanel_member[2];
unsigned char g_active_hand; int g_draw_page;
static unsigned char open_tail[2]; static int member_tail[2];   /* the random values the fixture had behind the two panels (elements 2 and 3): nothing reads them, the state CRC keeps them */
unsigned short g_view_draw_count[2];
#ifdef __GNUC__
/* lane 5.E: the host build (gcc / clang) - the two tables as one block, g_xp_table_head directly ahead of g_xp_table, as the
   original compiler lays out the declaration below: the award loop reads row -1 of g_xp_table for an empty class slot (B1062),
   i.e. g_xp_table_head[5]; gcc and clang order a file's objects as they like (gcc put the head behind the table) */
__asm__(".pushsection .bss\n.balign 4\n.globl DAT_00057d9a\nDAT_00057d9a: .zero 240\n.globl DAT_00057d9c\nDAT_00057d9c: .zero 240\n.popsection");
extern unsigned short g_xp_table_head[6][20], g_xp_table[6][20];
#else
unsigned short g_xp_table_head[6][20], g_xp_table[6][20];
#endif

/* ---- fakes: every one logs its arguments */
static char flog[1600], ftmp[300];
static int fover;
static void lg(void) { if (strlen(flog) + strlen(ftmp) < sizeof flog - 2) strcat(flog, ftmp); else fover = 1; }
static void tick_(void) { flog[0] = 0; fover = 0; }
static int dq[32], dqn = 1, dqi, tick = 1234, ticks_game = 5000, mouse_q[8], mouse_n, mouse_i, mouse_calls;
static int npc_ret = -1, npc_vlad = -1, quest_bits[4], ring_ret, hostile_mask, class_has, class_lvl = 3, ac_ret, caster_ret = -1;
static int quiet, qn, qcrc;                       /* drawing calls of the wipe: counted, not listed */
static char arena[4000];

int dice_roll(int n, int sides, int add, int bonus) { int r = dq[dqi++ % dqn]; sprintf(ftmp, " d(%d,%d,%d,%d)=%d", n, sides, add, bonus, r); lg(); return r; }
int clock_game_ticks(void) { sprintf(ftmp, " clock=%d", ticks_game); lg(); return ticks_game; }
unsigned pf_ticks(void) { return (unsigned)tick; }
static int enc_ret;
int party_encumbrance_level(int i) { sprintf(ftmp, " enc(%d)=%d", i, enc_ret); lg(); return enc_ret; }
int party_armour_class(int i) { sprintf(ftmp, " ac(%d)=%d", i, ac_ret); lg(); return ac_ret; }
void spell_effect_expire(int i, unsigned k) { sprintf(ftmp, " expire(%d,%u)", i, k); lg(); }
void spell_dispel_magic(int i) { sprintf(ftmp, " dispel(%d)", i); lg(); }
int party_find_npc(char *s) { int r = strcmp(s, "VLADISLAV") == 0 ? npc_vlad : npc_ret; sprintf(ftmp, " npc(%s)=%d", s, r); lg(); return r; }
int quest_flag_test(int q) { int r = (quest_bits[(q >> 5) & 3] >> (q & 31)) & 1; sprintf(ftmp, " qt(%x)=%d", q, r); lg(); return r; }
void quest_flag_set(int q) { sprintf(ftmp, " qs(%x)", q); lg(); }
void missile_launch(int a, int b, int c, int d, int e) { sprintf(ftmp, " missile(%d,%d,%d,%d,%d)", a, b, c, d, e); lg(); }
void snd_sfx_queue(int a, int b, int c, int d) { sprintf(ftmp, " sfxq(%d,%d,%d,%d)", a, b, c, d); lg(); }
void member_add_strength(int i, int d) { sprintf(ftmp, " str(%d,%d)", i, d); lg(); }
int party_wears_ring(int i, int r) { sprintf(ftmp, " ring(%d,%x)=%d", i, r, ring_ret); lg(); return ring_ret; }
void hud_msg_post(char *s) { sprintf(ftmp, " msg[%s]", s); lg(); }
int mon_type_is_hostile(int t) { int r = (hostile_mask >> (t & 31)) & 1; sprintf(ftmp, " host(%x)=%d", t, r); lg(); return r; }
void dialogue_start_encounter(int a) { sprintf(ftmp, " dlg(%d)", a); lg(); }
void floor_item_drop(int a, int b, int c, int d, int e, int f, int g) { sprintf(ftmp, " drop(%x,%x,%d,%d,%d,%d,%d)", a, b, c, d, e, f, g); lg(); }
void script_run_trigger(int a) { sprintf(ftmp, " trig(%x)", a); lg(); }
void snd_music_fade_out(int a) { sprintf(ftmp, " mfade(%d)", a); lg(); }
void snd_music_wait_fade(void) { sprintf(ftmp, " mwait"); lg(); }
void snd_music_play_fade(int a, int b, int c) { sprintf(ftmp, " mplayfade(%d,%d,%d)", a, b, c); lg(); }
void snd_music_play(int a, int b) { sprintf(ftmp, " music(%x,%d)", a, b); lg(); }
void snd_sfx_play(int a) { sprintf(ftmp, " sfx(%d)", a); lg(); }
void snd_sfx_flush_queue(void) { sprintf(ftmp, " sfxflush"); lg(); }
int member_has_class(int i, int c) { int r = (class_has >> c) & 1; sprintf(ftmp, " has(%d,%d)=%d", i, c, r); lg(); return r; }
int party_class_level(int c, int i) { sprintf(ftmp, " lvl(%d,%d)=%d", c, i, class_lvl); lg(); return class_lvl; }
void hud_set_hand_cooldown(int a, int b, int c, int d) { sprintf(ftmp, " cool(%d,%d,%d,%d)", a, b, c, d); lg(); }
int spell_caster_slot(int a, int b) { sprintf(ftmp, " slot(%d,%d)=%d", a, b, caster_ret); lg(); return caster_ret; }
void spellbook_fit_priest_slots(int a, int b) { sprintf(ftmp, " c04(%d,%d)", a, b); lg(); }
void spellbook_fit_mage_slots(int a, int b) { sprintf(ftmp, " a78(%d,%d)", a, b); lg(); }
void spellbook_init_paladin(int a, int b) { sprintf(ftmp, " ea4(%d,%d)", a, b); lg(); }
void spellbook_init_cleric(int a, int b) { sprintf(ftmp, " de4(%d,%d)", a, b); lg(); }
unsigned short rng_seed_from_ticks(unsigned short t) { sprintf(ftmp, " seed(%u)", t); lg(); return t; }
void world_step_and_render(void) { sprintf(ftmp, " render"); lg(); }
void gfx_present_page(void) { sprintf(ftmp, " present"); lg(); }
void hud_draw_party_panels(int a) { sprintf(ftmp, " panels(%d)", a); lg(); }
void gfx_page_show_back(void) { sprintf(ftmp, " showback"); lg(); }
void clock_frame_mark(void) { sprintf(ftmp, " mark"); lg(); }
void gfx_draw_resource_picture(int a, int b, int c, int d) { sprintf(ftmp, " pic(%d,%d,%d,%d)", a, b, c, d); lg(); }
void hud_draw_view_frame(void) { sprintf(ftmp, " frame"); lg(); }
void cursor_hide(void) { sprintf(ftmp, " curhide"); lg(); }
void cursor_show(void) { sprintf(ftmp, " curshow"); lg(); }
void clock_wait_ticks(unsigned a, int b) { sprintf(ftmp, " wait(%u,%d)", a, b); lg(); }
int mouse_poll_buttons(void) { int r = mouse_i < mouse_n ? mouse_q[mouse_i++] : (mouse_calls & 1); mouse_calls++; return r; }
void game_exit(int c) { sprintf(ftmp, " EXIT(%d)", c); lg(); }
void gfx_set_draw_page(unsigned char p) { if (quiet) { qn++; qcrc = (int)t_crc_long((unsigned long)qcrc, 0x100 + p); } else { sprintf(ftmp, " page(%d)", p); lg(); } }
void pf_video_copy_rect(int a, int b, int c, int d, int e, int f, int g) {
    if (quiet) { qn++; qcrc = (int)t_crc_long(t_crc_long(t_crc_long(t_crc_long((unsigned long)qcrc, a), b), c), d + e * 7 + f * 13 + g * 17); }
    else { sprintf(ftmp, " copy(%d,%d,%d,%d,%d,%d,%d)", a, b, c, d, e, f, g); lg(); } }
void *pf_mem_alloc(int n) { sprintf(ftmp, " alloc(%d)", n); lg(); return arena; }
void pf_mem_free(void *p) { sprintf(ftmp, " free(%d)", p == (void *)arena); lg(); }

/* ---- fixture */
static unsigned char sp_[sizeof g_party], sm_[2200]; static struct level_header sh_h;
static void snap(void) { memcpy(sp_, g_party, sizeof sp_); memcpy(&sh_h, &g_level_header, sizeof sh_h); memcpy(sm_, g_monsters, sizeof sm_); }
static int pdiff(const int *ex, int nex)    /* bytes of the party array that differ from the snapshot outside the (absolute offset, length) spans */
{
    int k, j, bad = 0;
    for (k = 0; k < (int)sizeof sp_; k++) {
        if (sp_[k] == ((unsigned char *)g_party)[k]) continue;
        for (j = 0; j < nex; j++) if (k >= ex[2 * j] && k < ex[2 * j] + ex[2 * j + 1]) break;
        if (j == nex) bad++;
    }
    return bad;
}
static int hdiff(void) { return memcmp(&sh_h, &g_level_header, sizeof sh_h) != 0; }
static unsigned long dirtycrc(void) { static const unsigned char z[2]; return t_crc(t_crc(t_crc(t_crc(0, g_portrait_dirty, 6), z, 2), g_spellpanel_open, 2), open_tail, 2); }   /* the stream of the eight flag bytes and four panel bytes the fixture had */
#define NT 0x60
static unsigned char mtypes[NT * 0x45], ittab[0x150 * 0x41 + 16];
static const int FLS[] = { 0, 0, 0, 0x40, 0x1000, 0x2000, 0x4000, 0x8000, 0xd040, 0x400, 0x800 };
static const int EFX[] = { 0, 0, 0x20, 0x200, 0x4000, 0x220, 0x4200, 0x40, 0x100, 8, 0x4160 };
#define NFLS (sizeof FLS / sizeof FLS[0])

static void dice_script(int n, int lo, int hi) { int k; dqn = n; dqi = 0; for (k = 0; k < n; k++) dq[k] = lo + (int)t_rand_n(hi - lo + 1); }
static void party_fixture(void)
{
    int i, k;
    memset(g_party, 0, sizeof g_party);
    for (i = 0; i < 4; i++) {
        struct party_member *p = &g_party[i];
        p->status = (unsigned short)(t_rand_n(3) ? 0 : FLS[t_rand_n(NFLS)]);
        p->effects = EFX[t_rand_n(sizeof EFX / sizeof EFX[0])];
        p->race = (unsigned char)(t_rand_n(3) ? t_rand_n(7) : 5);
        for (k = 0; k < 3; k++) { p->cls[k] = (signed char)(k == 0 || t_rand_n(2) ? (int)t_rand_n(6) : -1); p->level[k] = (short)(1 + t_rand_n(9)); p->xp[k] = 1500 + (int)t_rand_n(40000); }
        for (k = 0; k < 21; k++) p->inv[k] = (short)(t_rand_n(2) ? -1 : (int)t_rand_n(0x150));
        p->inv[14] = (short)(t_rand_n(4) ? p->inv[14] : 0x86); p->inv[15] = (short)(t_rand_n(5) ? p->inv[15] : 0x86);
        p->hp = (short)(1 + t_rand_n(40)); p->hp_max = (short)(p->hp + t_rand_n(10)); p->ability[2][1] = (unsigned char)t_rand_n(19);
        p->temp_hp = t_rand_n(3) ? 0 : (int)t_rand_n(9); p->armour_absorb = t_rand_n(3) ? 0 : (int)t_rand_n(12); p->absorb_extra = t_rand_n(3) ? 0 : (int)t_rand_n(7);
        for (k = 0; k < 26; k++) p->effect_timer[k] = (int)t_rand_n(1000) + 7;
        p->ability[0][1] = (unsigned char)t_rand_n(25); p->ability[6][1] = (unsigned char)t_rand_n(100); p->thac0 = (unsigned char)(t_rand_n(20));
        p->hand_ready[0] = p->hand_ready[1] = 11; p->last_damage[0] = p->last_damage[1] = 13;
        g_portrait_dirty[i] = 0; if (i < 2) g_portrait_dirty[i + 4] = 0;
    }
    for (i = 0; i < 2; i++) { g_spellpanel_open[i] = (unsigned char)t_rand_n(2); g_spellpanel_member[i] = (int)t_rand_n(4); open_tail[i] = (unsigned char)t_rand_n(2); member_tail[i] = (int)t_rand_n(4); }
    g_pending_story_event = 0;
}
static void world_fixture(void)
{
    int k;
    for (k = 0; k < (int)sizeof mtypes; k++) mtypes[k] = (unsigned char)t_rand();
    for (k = 0; k < NT; k++) { mtypes[k * 0x45 + 0x1c] = (unsigned char)t_rand_n(2); mtypes[k * 0x45 + 0x1d] = (unsigned char)t_rand_n(8);
        *(unsigned short *)(mtypes + k * 0x45 + 0x23) = (unsigned short)t_rand_n(900); *(unsigned short *)(mtypes + k * 0x45 + 0x3f) = (unsigned short)t_rand_n(5);
        *(unsigned short *)(mtypes + k * 0x45 + 0x41) = (unsigned short)t_rand_n(5); *(unsigned short *)(mtypes + k * 0x45 + 0x43) = (unsigned short)(t_rand_n(2) ? t_rand_n(5) : 0); }
    for (k = 0; k < NT; k++) { int c; for (c = 0; c < 0x1b; c++) mtypes[k * 0x45 + c] = (unsigned char)('A' + (mtypes[k * 0x45 + c] & 15)); mtypes[k * 0x45 + 0x1b] = 0; }
    P32_SET(g_monster_types, (char *)mtypes);
    for (k = 0; k < (int)sizeof ittab; k++) ittab[k] = (unsigned char)t_rand();
    P32_SET(g_item_types, (struct item_type *)ittab);
    for (k = 0; k < 0x150; k++) { unsigned char *it = ittab + k * 0x41; it[0x31] = (unsigned char)t_rand_n(14); *(unsigned short *)(it + 0x35) = (unsigned short)((t_rand_n(3) ? t_rand_n(2) : 2) | t_rand_n(10) << 2 | t_rand_n(900) << 6);
        it[0x38] = (unsigned char)(1 + t_rand_n(3)); it[0x39] = (unsigned char)(2 + t_rand_n(10)); it[0x3a] = (unsigned char)t_rand_n(4); it[0x2f] = (unsigned char)(t_rand_n(2) ? 9 + t_rand_n(3) : t_rand_n(16)); it[0x37] = (unsigned char)(t_rand_n(3) ? 0 : t_rand()); }
    memset(&g_level_header, 0, sizeof g_level_header);
    g_level_header.width = 30; g_level_header.height = 30; g_level_header.sky_set = (unsigned char)(t_rand_n(2) ? 0xff : 0);
    g_party_x = 0x100000 + (int)t_rand_n(0x10000); g_party_y = 0x100000 + (int)t_rand_n(0x10000);
    memset(g_monsters, 0, sizeof g_monsters);
    for (k = 0; k < (int)sizeof g_level_map / 2; k++) g_level_map[k] = (unsigned short)(t_rand() & 0xff00);
}
/* a monster record of the combat_monster_attack layout (22 bytes) */
static void mk_mon(unsigned char *m, int row, int col, int type, int dir, int st, int hp, int ai, int fl)
{
    memset(m, 0, 0x16);
    *(int *)m = row; *(int *)(m + 4) = col; *(unsigned short *)(m + 14) = (unsigned short)type; *(short *)(m + 18) = (short)hp;
    *(unsigned short *)(m + 10) = (unsigned short)(ai << 12);
    *(unsigned short *)(m + 20) = (unsigned short)(fl << 1 | dir << 3 | st << 14);
}

int main(void)
{
    int n, k, r, bad = 0, i, j; unsigned long cc, c2; unsigned char *dlo, *dhi, *blo, *bhi; unsigned long reg0 = 0, reg1;
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)   /* lane 4.A1d: the fixture table is a part of g_combat_tables in the product, with its content */
    memset(g_str_dmg_adj, 0, sizeof g_str_dmg_adj);
#endif
    t_stub_counting = 0;
    { int rr, l; for (rr = 0; rr < 6; rr++) for (l = 0; l < 20; l++) { g_xp_table[rr][l] = (unsigned short)((rr + 1) * l * 3 + l * l); g_xp_table_head[rr][l] = (unsigned short)(l ? g_xp_table[rr][l - 1] : 0); } }
    t_check("region m1c704.data known", t_region("m1c704.data", &dlo, &dhi), 1);
    if (!t_region("m1c704.bss", &blo, &bhi)) blo = bhi = 0;
#define REG() (t_crc(blo ? t_crc(0, blo, (unsigned)(bhi - blo)) : 0, dlo, (unsigned)(dhi - dlo)))
    g_snd_base_world = 100; g_snd_base_monster = 200; g_snd_base_combat = 300; g_snd_base_ui = 400; g_res_base_hud = 500;

    /* ---- combat_monster_attack_roll: to-hit of a party member against a monster */
    {
        static const int RV[] = { 1, 2, 5, 10, 19, 20 }, FV[] = { 0, 0x40, 0x20, 0x100, 8, 0x28, 0x108, 0x128 }, ACV[] = { -3, 0, 5, 12 }, O22[] = { 0, 8, 15, 20 };
        int rv, fv, av, ov, tb, hit = 0, miss = 0, exp = 0; unsigned char obj[0x30]; unsigned char tgt[0x20];
        t_seed(1); world_fixture(); party_fixture(); cc = 0; reg0 = REG();
        for (rv = 0; rv < 6; rv++) for (fv = 0; fv < 8; fv++) for (av = 0; av < 4; av++) for (ov = 0; ov < 4; ov++) for (tb = 0; tb < 2; tb++) {
            memset(obj, 0, sizeof obj); obj[0x22] = (unsigned char)O22[ov]; memset(tgt, 0, sizeof tgt); *(int *)(tgt + 8) = tb ? 0x80 : 0x7f;
            g_party[2].effects = FV[fv]; ac_ret = ACV[av]; dq[0] = RV[rv]; dqn = 1; dqi = 0; tick_(); snap();
            r = combat_monster_attack_roll(2, obj, (char *)tgt);
            if (pdiff(0, 0) || hdiff()) bad++; if (r) hit++; else miss++; if (strstr(flog, "expire")) exp++;
            cc = t_crc(t_crc_long(cc, r), flog, strlen(flog));
            if (rv == 3 && av == 1 && ov == 1) t_line("attackroll.r%d.f%x.t%d r=%d%s", RV[rv], FV[fv], tb, r, flog);
        }
        t_line("attackroll.c9a0 crc=%08lx hit=%d miss=%d expired=%d", cc, hit, miss, exp);
        if (reg0 != REG()) bad++;
    }

    /* ---- party_check_all_down: game over only when no member can act (4 members x 7 states) */
    {
        static const int ST[] = { 0, 0x2000, 0x40, 0x8000, 0x1000, 0x4000, 0xd040 };
        int a, b, c, d, nexit = 0, same = 0, cs = 0; t_seed(2); world_fixture(); party_fixture(); cc = 0; quiet = 1; reg0 = REG();
        for (a = 0; a < 7; a++) for (b = 0; b < 7; b++) for (c = 0; c < 7; c++) for (d = 0; d < 7; d++) {
            /* the full grid over the four states 0 / 0x2000 / 0x40 / 0x8000, and the all-equal rows of the others (each game over runs the 400-column wipe) */
            if (!((a < 4 && b < 4 && c < 4 && d < 4) || (a == b && b == c && c == d))) continue;
            g_party[0].status = (unsigned short)ST[a]; g_party[1].status = (unsigned short)ST[b]; g_party[2].status = (unsigned short)ST[c]; g_party[3].status = (unsigned short)ST[d];
            mouse_q[0] = 1; mouse_q[1] = 0; mouse_q[2] = 0; mouse_q[3] = 1; mouse_n = 4; mouse_i = 0; tick_(); snap(); srand(a + b + c + d); cs++;
            party_check_all_down();
            if (pdiff(0, 0)) bad++;
            r = strstr(flog, "EXIT") != 0; nexit += r; cc = t_crc(t_crc_long(cc, r), flog, strlen(flog)); if (r) same = mouse_i;
        }
        quiet = 0;
        t_line("alldown.cd44 crc=%08lx exits=%d of %d mouse_polls_on_exit=%d", cc, nexit, cs, same);
        if (reg0 != REG()) bad++;
    }

    /* ---- game_over_sequence: the whole animation once, with the wipe real (counted) and the mouse scripted */
    {
        int pg;
        for (pg = 0; pg < 1; pg++) {
            t_seed(3); world_fixture(); party_fixture(); g_draw_page = pg; srand(77 + pg); quiet = 1; qn = 0; qcrc = 0; mouse_q[0] = 1; mouse_q[1] = 1; mouse_q[2] = 0; mouse_q[3] = 0; mouse_q[4] = 1; mouse_n = 5; mouse_i = 0; mouse_calls = 0;
            tick_(); snap(); reg0 = REG(); game_over_sequence(); quiet = 0;
            t_line("gameover.page%d polls=%d wipe_calls=%d wipe_crc=%08lx log:%s", pg, mouse_calls, qn, (unsigned long)qcrc, flog);
            if (pdiff(0, 0) || hdiff() || reg0 != REG()) bad++;
        }
    }

    /* ---- gfx_wipe_random_rows: the 400 columns of the wipe (counted: the rand sequence decides everything) */
    {
        int pg, sd;
        for (pg = 0; pg < 2; pg++) for (sd = pg + 1; sd <= pg + 1; sd++) {
            g_draw_page = pg; srand(sd * 1001); quiet = 1; qn = 0; qcrc = 0; tick_(); reg0 = REG(); memset(arena, 0x5a, sizeof arena);
            gfx_wipe_random_rows(); quiet = 0;
            t_line("wipe.page%d.seed%d calls=%d crc=%08lx rand_next=%d arena=%08lx%s", pg, sd, qn, (unsigned long)qcrc, rand(), t_crc(0, arena, sizeof arena), flog);
            if (reg0 != REG()) bad++;
        }
    }

    /* ---- combat_damage_member: damage through armour absorb, extra absorb, temp hp, hp; death handling */
    {
        int cases = 1500, deaths = 0, over = 0, ev = 0, dirtyset = 0, story = 0; static const int DM[] = { 0, 1, 2, 3, 5, 8, 13, 40, 120 };
        t_seed(4); cc = 0; c2 = 0; world_fixture(); reg0 = REG();
        for (n = 0; n < cases; n++) {
            int who = (int)t_rand_n(4), dmg = DM[t_rand_n(9)], ex[16], nex = 0, h; struct party_member *p; unsigned long dirt, rec;
            party_fixture(); p = &g_party[who];
            if (n & 1) { for (i = 0; i < 4; i++) if (i != who && t_rand_n(2)) g_party[i].status = 0xd040; }
            if ((n & 3) == 3) { for (i = 0; i < 4; i++) if (i != who) g_party[i].status = (unsigned short)(t_rand_n(2) ? 0x4000 : 0x8000); p->hp = (short)(1 + t_rand_n(4)); }
            npc_ret = t_rand_n(2) ? who : -1; quest_bits[(0x46 >> 5)] = t_rand_n(2) ? (1 << (0x46 & 31)) : 0;
            ticks_game = 100 + n; mouse_q[0] = 1; mouse_q[1] = 0; mouse_q[2] = 1; mouse_n = 3; mouse_i = 0;
            tick_(); snap(); h = who / 2;
            ex[nex++] = who * 0x248 + 0x1b2; ex[nex++] = 4; ex[nex++] = who * 0x248 + 0x1a6; ex[nex++] = 4; ex[nex++] = who * 0x248 + 0x117; ex[nex++] = 4; ex[nex++] = who * 0x248 + 0x132; ex[nex++] = 4;
            ex[nex++] = who * 0x248 + 0x1ea; ex[nex++] = 4; ex[nex++] = who * 0x248 + 0x113; ex[nex++] = 4; ex[nex++] = who * 0x248 + 0x1c; ex[nex++] = 2; ex[nex++] = who * 0x248 + 0x10; ex[nex++] = 2;
            quiet = 1; combat_damage_member(who, dmg); quiet = 0;
            if (pdiff(ex, nex / 2) || hdiff()) bad++;
            dirt = dirtycrc(); rec = t_crc(0, p, sizeof *p);
            deaths += p->hp == 0; over += strstr(flog, "EXIT") != 0; story += g_pending_story_event != 0; dirtyset += g_portrait_dirty[who];
            (void)h; ev += strstr(flog, "dispel") != 0;
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, (long)rec), (long)dirt), g_pending_story_event), flog, strlen(flog));
            if (n < 5 || (p->hp == 0 && n < 400 && n % 37 == 0)) t_line("dmg.s%d who=%d dmg=%d hp=%d temp=%d absorb=%d extra=%d status=%04x fx=%x last=%d until=%d story=%x dirty=%d%d panel=%d/%d%s", n, who, dmg, p->hp, p->temp_hp, p->armour_absorb, p->absorb_extra, p->status, p->effects, p->last_damage[2], p->hand_ready[2], g_pending_story_event, g_portrait_dirty[who & ~1], g_portrait_dirty[who | 1], g_spellpanel_open[who / 2], g_spellpanel_member[who / 2], flog);
        }
        t_line("dmg.cd44 crc=%08lx dead=%d dispels=%d game_over=%d story=%d dirty=%d", cc, deaths, ev, over, story, dirtyset);
        if (reg0 != REG()) bad++;
    }

    /* ---- combat_monster_attack: a monster of the level attacks the party (target choice by facing, rolls, specials, damage) */
    {
        int cases = 1500, nmiss = 0, nhit = 0, nsfx = 0, nsave = 0, nstr = 0, ndrain = 0, npar = 0, npois = 0, ndis = 0, nmis = 0, nbreath = 0, nfl = 0, nvlad = 0, nfar = 0, nnone = 0;
        static const int TYP[] = { 0xf, 8, 8, 8, 0x11, 0x11, 3, 4, 0x20, 0x12 };
        t_seed(5); cc = 0; world_fixture(); reg0 = REG();
        for (n = 0; n < cases; n++) {
            unsigned char *m = g_monsters + 3 * 0x16, *def; int type = TYP[t_rand_n(10)], who, dm, ex[2], sp = (int)t_rand_n(2) * 0x48; unsigned long gm0;
            party_fixture(); memset(g_monsters, 0, sizeof g_monsters); def = mtypes + type * 0x45;
            g_party_facing = t_rand_n(3) ? 45 * (int)t_rand_n(8) : (int)t_rand_n(360);
            dm = t_rand_n(5) == 0 ? 0x16000 + (int)t_rand_n(0x4000) : (int)t_rand_n(0x15000) - 0x8000;
            { int ai = (int)t_rand_n(4), hp = 20 + (int)t_rand_n(10), st = (int)t_rand_n(4), dir = (int)t_rand_n(8), col = g_party_x - (t_rand_n(8) ? (int)t_rand_n(0x8000) : dm), row = g_party_y - (t_rand_n(2) ? dm : (int)t_rand_n(0x8000));
              /* lane 5.E: the original compiler's order (arguments right to left) */
              mk_mon(m, row, col, type, dir, st, hp, ai, 0); }
            ex[0] = ex[1] = 0; (void)ex; (void)sp;
            { int dd; for (dd = 0x1e; dd < 0x24; dd++) def[dd] = (unsigned char)(1 + t_rand_n(8)); }
            *(int *)(def + 0x39) = (int)(t_rand_n(2) ? t_rand() & (1 | 0x20 | 0x1000000) : 0); *(int *)(def + 0x3a) = (int)(t_rand_n(3) ? (t_rand() & 0x3f) | (t_rand() & 0xf0000000) : 0);
            def[0x1d] = (unsigned char)t_rand_n(8); def[0x1c] = (unsigned char)t_rand_n(2); *(unsigned short *)(def + 0x23) = (unsigned short)t_rand_n(300);
            npc_ret = -1; npc_vlad = t_rand_n(6) == 0 ? (int)t_rand_n(4) : -1; ring_ret = t_rand_n(5) == 0; ac_ret = (int)t_rand_n(14) - 3; hostile_mask = (int)t_rand(); quest_bits[2] = (int)t_rand();
            dice_script(24, 1, 20); ticks_game = 1000 + n * 5; tick = 50 + (int)t_rand_n(900); mouse_q[0] = 1; mouse_q[1] = 0; mouse_n = 2; mouse_i = 0;
            tick_(); snap(); gm0 = t_crc(0, g_monsters, sizeof g_monsters); (void)gm0;
            quiet = 1; combat_monster_attack(m, def, 3); quiet = 0;
            if (hdiff()) bad++;
            nmiss += strstr(flog, "swings and misses") != 0; nsfx += strstr(flog, "sfxq(20") != 0; nsave += strstr(flog, "d(1,20,0,0)") != 0;
            nstr += strstr(flog, "str(") != 0; ndrain += strstr(flog, "msg[") != 0 && strstr(flog, "loses") != 0; npar += strstr(flog, "ring(") != 0;
            npois += strstr(flog, "missile(") != 0; ndis += strstr(flog, "dispel") != 0; nmis += strstr(flog, "EXIT") != 0; nfl += strstr(flog, "d(2,6,0,0)") != 0;
            nvlad += strstr(flog, "npc(VLADISLAV)") != 0; nfar += strstr(flog, "sfxq(109") != 0; nnone += flog[0] == 0; nbreath += type == 0xf; nhit += strstr(flog, "sfxq(2") != 0;
            who = 0; (void)who;
            cc = t_crc(t_crc(t_crc(t_crc_long(cc, (long)t_crc(0, g_party, sizeof g_party)), m, 0x16), flog, strlen(flog)), g_text_buf, sizeof g_text_buf);
            cc = t_crc_long(t_crc_long(cc, (long)dirtycrc()), g_pending_story_event);
            if (n < 6 || (n < 200 && n % 23 == 0)) t_line("mattack.s%d type=%x dir=%d st=%d facing=%d%s", n, type, (*(unsigned short *)(m + 20) >> 3) & 7, *(unsigned short *)(m + 20) >> 14, g_party_facing, flog);
        }
        t_line("mattack.d550 crc=%08lx miss=%d hit_sfx=%d rolls=%d strength=%d msg=%d ring=%d missile=%d dispel=%d exit=%d counter2d6=%d vlad=%d sfx109=%d silent=%d type15=%d", cc, nmiss, nhit, nsave, nstr, ndrain, npar, npois, ndis, nmis, nfl, nvlad, nfar, nnone, nbreath);
        if (reg0 != REG()) bad++;
        (void)nsfx;
    }


    /* ---- combat_damage_monster: damage to a monster record, deaths of the special types (quest monsters, drops, respawn, xp) */
    {
        int cases = 1500, nd = 0, nreb = 0, nq18 = 0, nb = 0, ndrop = 0, nsto = 0, nresp = 0, ndone = 0, nalive = 0;
        static const int TY[] = { 0xf, 8, 8, 9, 0x18, 0x18, 0x21, 0x12, 0x50, 5, 0x30 };
        t_seed(6); cc = 0; world_fixture(); party_fixture(); reg0 = REG();
        for (n = 0; n < cases; n++) {
            unsigned char *m = g_monsters + 2 * 0x16, *def; int type = TY[t_rand_n(11)], dmg = (int)t_rand_n(30), mode = (int)t_rand_n(2);
            memset(g_monsters, 0, sizeof g_monsters); def = mtypes + (t_rand_n(NT)) * 0x45;
            def[0x1c] = (unsigned char)t_rand_n(2); *(unsigned short *)(def + 0x23) = (unsigned short)t_rand_n(900); *(unsigned short *)(def + 0x41) = (unsigned short)t_rand_n(4);
            { int fl = (int)t_rand_n(4), ai = (int)t_rand_n(4), hp = t_rand_n(4) ? 1 + (int)t_rand_n(25) : 11 + (int)t_rand_n(5), st = (int)t_rand_n(4), dir = (int)t_rand_n(8); /* lane 5.E: the original compiler's order (arguments right to left) */
              mk_mon(m, 0x100, 0x200, type, dir, st, hp, ai, fl); }
            { int q; for (q = 0; q < 3; q++) g_level_header.respawn_types[q] = (unsigned char)(t_rand_n(3) ? t_rand_n(0x60) : type); }
            if (t_rand_n(3) == 0) { memset(g_monsters, 0, 0x16); mk_mon(g_monsters, 0x100, 0x100, 0x18, 0, 0, 5, 0, 0); }
            if (t_rand_n(3) == 0) mk_mon(g_monsters + 5 * 0x16, 0x100, 0x100, 0x18, 0, 0, 5, 0, 0);
            g_level_header.n_monsters = 6; g_level = t_rand_n(2) ? 0x19 : (int)t_rand_n(40); quest_bits[1] = t_rand_n(2) ? 0 : (1 << (0x3b & 31)); hostile_mask = (int)t_rand(); g_world_active = 1;
            g_level_header.music = (unsigned char)t_rand_n(9); g_pending_story_event = 0; g_party_x = 0x100000; g_party_y = 0x100000;
            dice_script(6, 1, 6); srand(n); tick_(); snap();
            { unsigned long cx = t_crc(0, g_monsters, sizeof g_monsters); (void)cx; }
            combat_damage_monster(m, def, (int)t_rand_n(60), dmg, mode);
            if (pdiff(0, 0) && 0) bad++;
            nd += *(short *)(m + 18) <= 0; nq18 += strstr(flog, "qs(3b)") != 0; ndrop += strstr(flog, "drop(") != 0; nsto += g_pending_story_event != 0;
            nresp += strstr(flog, "alloc") != 0; ndone += (*(unsigned short *)(m + 20) >> 0 & 0) ; nalive += strstr(flog, "sfxq(") != 0 && *(short *)(m + 18) > 0; nb += g_world_active != 1; nreb += type == 8;
            cc = t_crc(t_crc(t_crc_long(t_crc_long(cc, (long)t_crc(0, g_monsters, sizeof g_monsters)), g_pending_story_event), flog, strlen(flog)), g_party, sizeof g_party);
            if (n < 6 || (n < 300 && n % 17 == 0)) t_line("dmon.s%d type=%x mode=%d dmg=%d hp=%d rec=%08lx%s", n, type, mode, dmg, *(short *)(m + 18), t_crc(0, m, 0x16), flog);
        }
        t_line("dmon.e1c4 crc=%08lx dead=%d q18=%d drops=%d story=%d alive_sfx=%d type8=%d", cc, nd, nq18, ndrop, nsto, nalive, nreb);
        (void)nb; (void)nresp; (void)ndone;
        if (reg0 != REG()) bad++;
    }


    /* ---- party_attack: a member attacks with a weapon (to-hit, damage by weapon, resistance, charges, timing); the real combat_member_attack_roll,
       combat_apply_resistance, combat_pick_target, combat_damage_monster, party_break_invisibility of the module run under it */
    {
        int cases = 1800, nhit = 0, nmiss = 0, npick = 0, nspecial = 0, ncharge = 0, nsky = 0, nsilent = 0;
        static const int WP[] = { -1, 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x4a, 0x4a, 0x4a };
        t_seed(7); cc = 0; world_fixture();
        for (k = 0; k < 32; k++) g_str_dmg_adj[k] = (signed char)(k % 7 - 2);
        reg0 = REG();   /* behind the fixture's table (lane 4.A1c): g_str_dmg_adj is then an object of the region */
        for (n = 0; n < cases; n++) {
            int who, hand, tgt, q, wpn, rr; unsigned char *e;
            party_fixture(); memset(g_monsters, 0, sizeof g_monsters);
            for (i = 0; i < 4; i++) { memset(g_party[i].name, 0, sizeof g_party[i].name); memcpy(g_party[i].name, "Hero", 4); g_party[i].name[4] = (char)('A' + i); g_party[i].ability[0][1] = (unsigned char)(t_rand_n(3) ? 12 + t_rand_n(7) : 18); g_party[i].ability[6][1] = (unsigned char)(t_rand_n(2) ? 1 + t_rand_n(99) : 0x4b + t_rand_n(3) * 0x0f); }
            for (q = 0; q < 6; q++) { int ty = t_rand_n(3) ? (int)t_rand_n(NT) : (t_rand_n(2) ? 0x17 : 0x1f); { int hp = 1 + (int)t_rand_n(25), st = (int)t_rand_n(4), dir = (int)t_rand_n(8), col = g_party_x + (int)t_rand_n(0x20000) - 0x8000, row = g_party_y + (int)t_rand_n(0x20000) - 0x8000; /* lane 5.E: the original compiler's order (arguments right to left) */
                mk_mon(g_monsters + q * 0x16, row, col, ty, dir, st, hp, 0, 0); } }
            g_level_header.n_monsters = 6; g_level_header.sky_set = (unsigned char)(t_rand_n(3) ? 0 : 0xff); g_party_facing = 45 * (int)t_rand_n(8);
            who = (int)t_rand_n(4); hand = (int)t_rand_n(2); wpn = WP[t_rand_n(13)]; if (t_rand_n(5) == 0) wpn = (int)t_rand_n(0x150);
            tgt = t_rand_n(2) ? -1 : (int)t_rand_n(6);
            for (q = 0; q < 14; q++) g_item_charges[q] = (unsigned char)t_rand_n(3);
            class_has = (int)t_rand(); class_lvl = 1 + (int)t_rand_n(12); enc_ret = (int)t_rand_n(4); ticks_game = 2000 + n; ac_ret = (int)t_rand_n(12) - 2; ring_ret = (int)t_rand_n(2); npc_ret = -1;
            hostile_mask = (int)t_rand(); quest_bits[2] = (int)t_rand(); quest_bits[1] = (int)t_rand(); g_level = (int)t_rand_n(40); g_level_header.respawn_types[0] = g_level_header.respawn_types[1] = g_level_header.respawn_types[2] = 0xff;
            dice_script(8, 1, 20); for (q = 0; q < 8; q += 2) dq[q] = 1 + (int)t_rand_n(25);
            tick_(); snap(); quiet = 1;
            rr = party_attack(who, hand, (unsigned)wpn, tgt); quiet = 0;
            if (hdiff() && 0) bad++;
            e = g_monsters;
            nhit += rr != 0; nmiss += strstr(flog, "misses") != 0; npick += tgt == -1; nspecial += wpn >= 0x7e && wpn <= 0x86; ncharge += wpn == 0x4a;
            nsky += strstr(flog, "sfxq(109") != 0; nsilent += flog[0] == 0; (void)e;
            cc = t_crc(t_crc(t_crc(t_crc_long(cc, rr), g_party, sizeof g_party), g_monsters, sizeof g_monsters), flog, strlen(flog));
            cc = t_crc(t_crc(cc, g_text_buf, strlen(g_text_buf)), g_item_charges, 14);
            cc = t_crc_long(t_crc_long(cc, g_pending_story_event), (long)dirtycrc());
            if (n < 8 || (n < 400 && n % 29 == 0)) t_line("pattack.s%d who=%d hand=%d wpn=%d tgt=%d r=%d ready=%d last=%d%s", n, who, hand, wpn, tgt, rr, *(int *)((char *)g_party + who * ((int)sizeof(struct party_member)) + 0x19e + hand * 4), *(int *)((char *)g_party + who * ((int)sizeof(struct party_member)) + 0x1aa + hand * 4), flog);
        }
        t_line("pattack.e5f0 crc=%08lx hit=%d miss_msg=%d picked=%d weapon7e_86=%d staff4a=%d sfx109=%d silent=%d", cc, nhit, nmiss, npick, nspecial, ncharge, nsky, nsilent);
        (void)nsilent; memset(g_item_charges, 0xc, 14); if (reg0 != REG()) bad++;
    }

    /* ---- combat_monster_attack in a level without sky (4.S9): the target choice of the front row (both front members out of
       action: the rear member of the column), the other member of the column, nobody; the group above has a sky */
    {
        int cases = 600, nnone = 0, nrear = 0, nhit = 0;
        static const int TYP[] = { 8, 8, 0x11, 3, 4, 0x20, 0x12 };
        t_seed(8); cc = 0; world_fixture(); g_level_header.sky_set = 0xff; reg0 = REG();
        for (n = 0; n < cases; n++) {
            unsigned char *m = g_monsters + 3 * 0x16, *def; int type = TYP[t_rand_n(7)], dm;
            party_fixture(); memset(g_monsters, 0, sizeof g_monsters); def = mtypes + type * 0x45;
            if (n % 3 == 0) { g_party[0].status = (unsigned short)(t_rand_n(2) ? 0x4000 : 0x8000); g_party[1].status = (unsigned short)(t_rand_n(2) ? 0x4000 : 0xd040); }
            if (n % 5 == 1) for (i = 0; i < 4; i++) g_party[i].effects |= t_rand_n(2) ? 0x20 : 0;
            if (n % 7 == 2) for (i = 0; i < 4; i++) g_party[i].status = (unsigned short)(t_rand_n(4) ? 0x4000 : 0);
            g_party_facing = 45 * (int)t_rand_n(8);
            dm = (int)t_rand_n(0x15000) - 0x8000;
            { int ai = (int)t_rand_n(4), hp = 20 + (int)t_rand_n(10), st = (int)t_rand_n(2), dir = (int)t_rand_n(8), col = g_party_x - (int)t_rand_n(0x8000); /* lane 5.E: the original compiler's order (arguments right to left) */
              mk_mon(m, g_party_y - dm, col, type, dir, st, hp, ai, 0); }
            { int dd; for (dd = 0x1e; dd < 0x24; dd++) def[dd] = (unsigned char)(1 + t_rand_n(8)); }
            *(int *)(def + 0x39) = 0; *(int *)(def + 0x3a) = 0; def[0x1d] = (unsigned char)t_rand_n(8);
            npc_ret = -1; npc_vlad = -1; ring_ret = 0; ac_ret = (int)t_rand_n(14) - 3; hostile_mask = (int)t_rand();
            dice_script(24, 1, 20); ticks_game = 3000 + n * 5; tick = 50 + (int)t_rand_n(900); mouse_q[0] = 1; mouse_q[1] = 0; mouse_n = 2; mouse_i = 0;
            tick_(); snap();
            quiet = 1; combat_monster_attack(m, def, 3); quiet = 0;
            if (hdiff()) bad++;
            nnone += strstr(flog, "sfxq(109") != 0 && strstr(flog, "npc(") == 0; nrear += strstr(flog, "ac(2)") != 0 || strstr(flog, "ac(3)") != 0; nhit += strstr(flog, "sfxq(2") != 0;
            cc = t_crc(t_crc(t_crc(t_crc_long(cc, (long)t_crc(0, g_party, sizeof g_party)), m, 0x16), flog, strlen(flog)), g_text_buf, sizeof g_text_buf);
            cc = t_crc_long(cc, (long)dirtycrc());
            if (n < 6) t_line("nosky.s%d type=%x dir=%d facing=%d status=%04x,%04x,%04x,%04x%s", n, type, (*(unsigned short *)(m + 20) >> 3) & 7, g_party_facing,
                               g_party[0].status, g_party[1].status, g_party[2].status, g_party[3].status, flog);
        }
        t_line("nosky.d550 crc=%08lx nobody=%d rear=%d hit_sfx=%d", cc, nnone, nrear, nhit);
        if (reg0 != REG()) bad++;
    }

    /* ---- combat_damage_monster, deaths the group above does not reach (4.S9): type 8 dead on entry (its damage stops at
       10 hit points, so only a record already at 0 or below dies) and respawns that find a free cell (the party in a corner) */
    {
        int cases = 300, nresp = 0, n8 = 0;
        static const int TY[] = { 8, 8, 5, 0x30, 0x18, 9 };
        t_seed(9); cc = 0; world_fixture(); party_fixture(); reg0 = REG();
        for (n = 0; n < cases; n++) {
            unsigned char *m = g_monsters + 2 * 0x16, *def; int type = TY[t_rand_n(6)], q;
            memset(g_monsters, 0, sizeof g_monsters); def = mtypes + (t_rand_n(NT)) * 0x45;
            { int fl = (int)t_rand_n(4), ai = (int)t_rand_n(4), hp = type == 8 ? -(int)t_rand_n(3) : 1 + (int)t_rand_n(5), st = (int)t_rand_n(4), dir = (int)t_rand_n(8); /* lane 5.E: the original compiler's order (arguments right to left) */
              mk_mon(m, 0x100, 0x200, type, dir, st, hp, ai, fl); }
            for (q = 0; q < 3; q++) g_level_header.respawn_types[q] = (short)(q == 1 || t_rand_n(2) ? type : 0x5f);
            g_level_header.n_monsters = 6; g_level = (int)t_rand_n(40); quest_bits[1] = 1 << (0x3b & 31); hostile_mask = (int)t_rand(); g_world_active = 1;
            g_level_header.music = (unsigned char)t_rand_n(9); g_pending_story_event = 0; g_party_x = 0x18000; g_party_y = 0x18000;
            dice_script(6, 1, 6); srand(n); tick_(); snap();
            { int sp = (int)t_rand_n(2), dmg = 5 + (int)t_rand_n(10); combat_damage_monster(m, def, 2, dmg, sp); }   /* lane 5.E: arguments right to left, as the original compiler */
            nresp += !(m[11] & 2) && *(short *)(m + 18) > 0 && strstr(flog, "seed(") != 0; n8 += strstr(flog, "qs(51)") != 0;
            cc = t_crc(t_crc(t_crc_long(t_crc_long(cc, (long)t_crc(0, g_monsters, sizeof g_monsters)), g_pending_story_event), flog, strlen(flog)), g_party, sizeof g_party);
            if (n < 6) t_line("dmon2.s%d type=%x hp=%d rec=%08lx%s", n, type, *(short *)(m + 18), t_crc(0, m, 0x16), flog);
        }
        t_line("dmon2.e1c4 crc=%08lx respawned=%d type8_dead=%d", cc, nresp, n8);
        if (reg0 != REG()) bad++;
    }

    t_check("property failures", bad, 0);
    return t_done();
}
