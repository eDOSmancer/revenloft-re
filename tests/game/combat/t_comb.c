/* Characterisation test of the combat arithmetic and advancement of CODE.2's m1c704 (docs/REFACTOR.md, section 5.5),
   from the unmodified objects build/CODE2/cc/M1C704.OBJ (and M33DF0.OBJ, whose item rules the hand selection
   party_select_next_hand calls for real, and M390D0.OBJ for rng_seed_from_ticks, the seeding of rand).  Everything else the objects
   import is a generated stub; a call into one fails the test.
   Fixture: the party records g_party, the level header g_level_header, the item table (g_item_types points at the
   driver's own 0x41-byte records), the entity list g_monsters, the sorted view list g_view_draw_list, the cell flags
   g_level_map and the monster type table g_monster_types are data stubs of OTHER modules that the driver sets by name;
   the small arrays the module indexes beyond the size of their map object (g_portrait_dirty, g_active_hand, g_spellpanel_open,
   g_spellpanel_member, g_view_draw_count, g_draw_page) are defined by the driver, and so are the experience limit tables
   g_xp_table_head / 9c (synthetic, monotone: the runner's init= option did not deliver them in this three-module link, see the report).
   Callees outside these modules are fakes that log their arguments and return scripted values: the dice roll
   dice_roll (scripted: returns what the case says; its arguments are part of the result), the monster
   modifier party_encumbrance_level, the spell table functions spellbook_fit_priest_slots / 13a78 / 13ea4 / 13de4 / 150dc, the message line
   hud_msg_post, the quest flag setter quest_flag_set and the tick pf_ticks.  rand itself is the library's, seeded.
   Per group: the CRC of the sequence of results, the logs and the written state, plus hand-picked lines; the
   property "nothing else changed" is checked on the fixture (party, header, tables) per case with the written
   fields excluded.  What the functions do is recorded, not judged: oddities are in the report. */
/* branch-review: advance_max_hp CODE2 (4.S11)
 *   source: src/game/party/advance.c at phase3; case ids of tests/expected/code2/comb.txt (2500 seeded cases, CRC avghp.cf88:
 *           three class slots, a third of slots 1 / 2 empty, levels 0..23, constitution 0..18)
 *   loop#1  class slots k = 0..2: exit at the bound avghp.cf88 (three classes); early exit by if#1 avghp.cf88
 *   if#1    class code -1: break avghp.cf88 (slot 1 or 2 empty); not taken avghp.cf88
 *   loop#2  levels 1..class level: runs avghp.cf88; no iteration (level 0) avghp.cf88
 *   case#1  0 (slot 0): avghp.cf88
 *   case#2  1 (slot 1): avghp.cf88
 *   case#3  2 (slot 2): avghp.cf88
 *   case#4  4: unreached: B054, the switch tests the slot k (0..2), never 4
 *   case#5  3: unreached: B054 (the switch tests the slot k)
 *   case#6  5: unreached: B054 (the switch tests the slot k)
 *   if#2    lv < 10 (slots 0..2): taken avghp.cf88; not taken (levels 10..23, a quarter of the slots) avghp.cf88
 *   if#3    lv < 11 (case 4): unreached: B054 (the switch tests the slot k)
 *   if#4    lv < 10 (case 3): unreached: B054 (the switch tests the slot k)
 *   if#5    lv < 11 (case 5): unreached: B054 (the switch tests the slot k)
 *   mutate-branches: 7 of 10 killed (CONFIG=reference); survivors: +0xb6 jge, +0xc5 jge, +0xce jge (the level tests of the
 *           cases 4, 3 and 5, unreached: B054)
 */
/* branch-review: advance_drain_level_hp CODE2 (4.S11)
 *   source: src/game/party/advance.c at phase3; case ids of tests/expected/code2/comb.txt (1500 seeded cases, CRC drainhp.d0b0:
 *           class code 0..5, level 1..14 with a quarter 9..12, dice -2..10, hp / maxhp 0..59)
 *   case#1  0: drainhp.s1 (class 0, level 2)
 *   case#2  1: drainhp.d0b0 (class 1 in a sixth of the cases)
 *   case#3  2: drainhp.s3 (class 2); drainhp.s4 (class 2, level 10)
 *   case#4  4: drainhp.d0b0 (class 4 in a sixth of the cases)
 *   case#5  3: drainhp.s0 (class 3, level 10)
 *   case#6  5: drainhp.s2 (class 5, level 8); drainhp.s5 (class 5, level 12); no default (classes 0..5 on every path)
 *   if#1    old_level < 10 (0..2): taken drainhp.s1; not taken drainhp.s4
 *   if#2    old_level < 11 (4): taken / not taken drainhp.d0b0
 *   if#3    old_level < 10 (3): not taken drainhp.s0; taken drainhp.d0b0
 *   if#4    old_level < 11 (5): taken drainhp.s2; not taken drainhp.s5
 *   if#5    loss < 1: taken (dice -2, con bonus <= 0) drainhp.d0b0; not taken drainhp.s1
 *   if#6    maxhp < 1: taken drainhp.d0b0; not taken drainhp.s1
 *   if#7    maxhp > advance_max_hp: taken drainhp.d0b0; not taken drainhp.s0
 *   if#8    hp > maxhp: taken drainhp.d0b0; not taken drainhp.s2
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 */
/* branch-review: advance_drain_level CODE2 (4.S11)
 *   source: src/game/party/advance.c at phase3; case ids of tests/expected/code2/comb.txt (700 seeded cases, CRC drain.d1e0,
 *           eight printed drain.s0 .. drain.s7)
 *   if#1    class slot 1 none: one class drain.s0 drain.s3; not taken drain.s1
 *   if#2    class slot 2 none: two classes drain.s1 drain.s6 drain.s7; three classes drain.s2
 *   if#3    level 1 > level 0 (two classes): drain.d1e0; not taken drain.s1
 *   if#4    level 0 > level 1 (two classes): drain.s7; not taken drain.s1
 *   if#5    level 2 highest (two operands): drain.d1e0 (both operands decided in the seeded cases); not taken drain.s2
 *   if#6    level 1 highest (two operands): drain.s2; not taken drain.d1e0
 *   if#7    level 0 highest (two operands): drain.d1e0; not taken drain.s2
 *   if#8    old level > 1: taken drain.s1; not taken drain.s0 (level 1) drain.s4 (level 0)
 *   if#9    class 0 paladin: drain.s3; not taken drain.s1
 *   if#10   class 0 mage: drain.d1e0; not taken drain.s1
 *   if#11   class 1 mage: drain.s1; not taken drain.s7
 *   if#12   class 2 mage: drain.s2; not taken drain.s1
 *   if#13   class 0 cleric: drain.s7; not taken drain.s1
 *   if#14   class 1 cleric: drain.s7; not taken drain.s1
 *   if#15   class 2 cleric: drain.d1e0; not taken drain.s2
 *   if#16   spell panel open && its member (two operands): taken drain.s1 (d681=2); not open drain.s7; other member drain.d1e0
 *   if#17   old level == 1: taken drain.s0 (dead, fl=4000); not taken drain.s4
 *   if#18   spell panel open && its member (two operands): taken drain.d1e0; not taken drain.s0
 *   mutate-branches: 23 of 23 killed (CONFIG=reference)
 */
/* branch-review: advance_gain_level_hp CODE2 (4.S11)
 *   source: src/game/party/advance.c at phase3; case ids of tests/expected/code2/comb.txt (1500 seeded cases, CRC gainhp.dc7c)
 *   if#1    roll < 1: taken gainhp.s2 (dice -2) gainhp.s1 (dice 0); not taken gainhp.s0
 *   case#1  0: gainhp.s1 (slot 0 class 0) gainhp.dc7c
 *   case#2  1: gainhp.dc7c
 *   case#3  2: gainhp.dc7c
 *   case#4  4: gainhp.dc7c
 *   case#5  3: gainhp.dc7c
 *   case#6  5: gainhp.dc7c; no default (the slot passed holds a class 0..5)
 *   if#2    new_level < 10 (0..2): taken gainhp.s1; not taken gainhp.s0 (level 11)
 *   if#3    new_level < 11 (4): taken / not taken gainhp.dc7c
 *   if#4    new_level < 10 (3): taken / not taken gainhp.dc7c
 *   if#5    new_level < 11 (5): taken / not taken gainhp.dc7c
 *   if#6    gain < 1: taken gainhp.dc7c; not taken gainhp.s3
 *   if#7    class slot 1 used: taken / not taken gainhp.dc7c
 *   if#8    class slot 2 used: taken (a third) / not taken (a half) gainhp.dc7c
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 *   5.A: the switch's way past its cases (class code outside 0..5, `ja` past the table): unreached here - comb passes the
 *           classes 0..5; reached through party_award_xp with the class -1 of an empty slot (B1062), comb2 pattack.e5f0,
 *           where the unassigned gain is added (B1063: the original's register holds the caller's new level).  The change
 *           gives that way a `default` arm with the original's value, gain = new_level; the other branches are those above
 *   5.A: mutate-branches: 9 of 9 killed (CONFIG=modular) - the code as lane 4.S11 left it, before the change
 *   5.A: today's code: mutate-branches: 9 of 9 killed (CONFIG=modular) - the `ja` past the cases now reaches the default
 *           arm (gain = new_level, B1063); comb and comb2 unchanged on the modular build (and PERTURB=1)
/* branch-review: combat_find_target_on_side CODE2 (4.S9)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb.txt (1500 seeded cases, CRC farthest.dacc)
 *   loop#1  orders from the highest down: exit at the bound (nothing found, -1) farthest.empty view.s0; early exit (a monster
 *           returned) farthest.dacc (found=332)
 *   loop#2  entry with this draw order: early exit (found) farthest.dacc; exit at the bound
 *           unreached: the draw orders are a permutation of 0..count-1 (view_draw_sprites numbers the entries; the driver
 *           shuffles 0..count-1 likewise), so every order is found
 *   if#1    entry's order == order: break farthest.dacc; next entry farthest.dacc (the orders are shuffled)
 *   if#2    kind != 0 (not a monster): skipped / monster farthest.dacc (a fifth of the entries flagged)
 *   if#3    monster absent (flag 2): skipped / present farthest.dacc (a third of the monsters absent)
 *   if#4    side 0 and column > 0x80: skipped farthest.dacc; side 1 or left column farthest.dacc
 *   if#5    side 1 and column <= 0x80: skipped farthest.dacc; side 0 or right column farthest.dacc
 *   if#6    depth (distance - 0x7d00) >> 3 below 0x3b: skipped / far enough farthest.dacc (distances below 0x7d00 and
 *           near 0x7d00 + 0x1d8 in the fixture)
 *   if#7    flag 0x10 (AI bit 0): returned farthest.dacc (found=332); not flagged: next order farthest.dacc
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 */
/* branch-review: combat_pick_target CODE2 (4.S9)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb.txt (1500 seeded cases, CRC farthest.db94)
 *   if#1    member bit 0 clear (left column): left side first view.s0 (db94(256)); right column view.s1 (db94(1))
 *   if#2    left side found nothing: right side farthest.db94; found farthest.db94 (found=564)
 *   if#3    member bit 0 set (the else branch): taken view.s1 view.s3
 *           unreached: its false arm - the same bit was tested clear by if#1 (the STANDIN redundant test, removed)
 *   if#4    right side found nothing: left side farthest.db94; found farthest.db94
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: party_award_xp CODE2 (4.S9)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb.txt (300 seeded cases, CRC share.dda4)
 *   loop#1  members counted 0..3: exit at the bound share.s0; no early exit
 *   if#1    member can act: counted share.s0; cannot act (status from FLS in a quarter of the members) share.dda4
 *           unreached: no member can act (division by zero, B058) - the driver keeps one member active
 *   if#2    member share 0 (xp below half the count): set to 1 share.dda4 (xp 0..29 in a quarter of the cases); else share.s1
 *   loop#2  members 0..3: exit at the bound share.s0; no early exit
 *   if#3    member cannot act: skipped share.dda4; acts share.s0
 *   if#4    class slot 1 used: two classes share.s0; not share.dda4 (cls[1] -1 in half the members)
 *   if#5    class slot 2 used: three classes share.dda4; not share.s0
 *   loop#3  class slots: exit at the class count share.s0; no early exit
 *   if#6    class share 0: set to 1 share.dda4 (member share 1 over three classes); else share.s1
 *   loop#4  level search: early exit at the first threshold above the experience share.s0; exit at the bound (level 20)
 *           share.top0 share.top1
 *   if#7    threshold above the experience (thousands): break share.s0; next level share.s0
 *   if#8    level changed: gain share.s0 (msg[ gains a level.]); unchanged share.top3 (members at 20 already)
 *   if#9    caster slot >= 0: spell book share.s0 (de4 / ea4); none share.s2 (no de4 / ea4)
 *   if#10   class slot 0 paladin: ea4 share.s1; other de4 share.s0
 *   if#11   level above the level of best_slot: best_slot updated share.dda4 (dead computation, B058)
 *   mutate-branches: 15 of 16 killed (CONFIG=reference); survivors: +0x201 jle (equivalent: the jump of if#11 - best_slot
 *           is never read, B058; the rewrite drops the computation)
 *   cases added: share.top0 .. share.top3 (4.S9)
 */
/* branch-review: level_open_wall_by_monster CODE2 (4.S9)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb.txt (the eight facings)
 *   case#1  dir 0: row + 1 breakwall.face4
 *   case#2  dir 1: row + 1, col - 1 breakwall.face3
 *   case#3  dir 2: col - 1 breakwall.face2
 *   case#4  dir 3: row - 1, col - 1 breakwall.face1
 *   case#5  dir 4: row - 1 breakwall.face0
 *   case#6  dir 5: row - 1, col + 1 breakwall.face7
 *   case#7  dir 6: col + 1 breakwall.face6
 *   case#8  dir 7: row + 1, col + 1 breakwall.face5
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: mon_type18_has_company CODE2 (4.S9)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb.txt (400 seeded cases, CRC count.e0bc)
 *   loop#1  monsters 0 .. n_monsters - 1: exit at the bound count.e0bc; no early exit (no break)
 *   if#1    not absent (operand 1) and type 0x18 (operand 2): counted count.e0bc (true=275); absent / other type count.e0bc
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "dice.h"
#include "t.h"
#include "state.h"
/* branch-review: combat_member_attack_roll CODE2 (4.G3)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb.txt (tohit.monster: 4000 seeded calls, the CRC of
 *   result and log, hit=2726 miss=1274, logged=2015 calls that reach the dice; tohit.roll<d>: the plain roll d against need 10)
 *   if#1    monster flag 8 (always hit): taken tohit.monster (flags 8 / 0x88 of four values: 4000 - 2015 calls return at once); not taken tohit.roll1
 *   if#2    item != -1 (the enchantment byte): taken tohit.monster (two calls in three); not taken tohit.roll1
 *   if#3    use_strength: taken tohit.monster (one call in two); not taken tohit.roll1
 *   if#4    encumbrance level 2: taken tohit.monster (levels 0 .. 5 drawn); not taken tohit.roll1 (level 1)
 *   if#5    encumbrance level 3: taken tohit.monster; not taken tohit.roll1
 *   if#6    encumbrance level 4: taken tohit.monster; not taken tohit.roll1
 *   if#7    monster flag 0x80 (need - 4): taken tohit.monster; not taken tohit.roll1
 *   if#8    EFFECT_BLESS: taken tohit.monster (effects 0x100 / 0x900); not taken tohit.roll1
 *   if#9    effects & 0x800: taken tohit.monster (0x800 / 0x900); not taken tohit.roll1
 *   if#10   inventory slot 20 == 0x54: taken tohit.monster (two calls in three); not taken tohit.roll1
 *   if#11   result >= 20: taken tohit.roll20 tohit.roll21 (r=1); not taken tohit.roll19
 *   if#12   result == 1: taken tohit.roll1 (r=0); not taken tohit.roll2; the last comparison result >= need: tohit.roll10 (r=1) / tohit.roll9 (r=0)
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 */
/* branch-review: combat_apply_resistance CODE2 (4.G3)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb.txt (resist.c910: 5 classes x 6 enchantment bytes x 8
 *   immunity words x 5 damages, with the item and without; resist.fl<immunity>: damage 5 with class 9, class 10, class 11 with
 *   enchantment 0xfd and 1, and no item)
 *   if#1    item != -1: taken resist.fl00008000 (c9=); not taken resist.fl00008000 (none=1: bare hands are blunt)
 *   if#2    the enchantment byte set (class 0xb): taken resist.fl00020000 (c11m253=1) resist.c910 (classes 9, 10 enchanted); not taken resist.fl00008000 (c9=1)
 *   case#1  ITEM_CLASS_BLUNT: resist.fl00008000 (c9=1, none=1)
 *   if#3    immunity & 0x8000: taken resist.fl00008000; not taken resist.fl00000000 (c9=5)
 *   case#2  ITEM_CLASS_EDGED: resist.fl00004000 (c10=1)
 *   if#4    immunity & 0x4000: taken resist.fl00004000; not taken resist.fl00000000 (c10=5)
 *   case#3  11: resist.fl00020000 (c11m253=1 c11m1=1)
 *   if#5    (immunity & 0x20000) && enchantment >= -2: both resist.fl00020000 (B055: the comparison is always true); bit clear resist.fl00040000
 *   if#6    (immunity & 0x40000) && enchantment < -2: bit set resist.fl00040000 (c11m253=5: B055, the comparison is never true); bit clear resist.fl00020000;
 *           unreached: both operands true - B055 (an unsigned char is never below -2)
 *   if#7    adjusted < 1: taken resist.fl00008000 (0 becomes 1) resist.c910 (damages -3, 0); not taken resist.fl00000000
 *   mutate-branches: 12 of 13 killed (CONFIG=reference); survivors: +0x76 je (the bit test of if#6: equivalent - the comparison behind it
 *           is never true, B055, so the bit decides nothing)
 */
/* branch-review: mon_respawn_random_cell CODE2 (4.G3)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/comb.txt (place.s<n>: the first six of 300 seeded maps
 *   with the monster's record after the call; place.e0f8: all of them, placed=70; place.small: 200 small open maps with twelve
 *   monsters on the 36 inner cells and the party far away, placed=198)
 *   loop#1  tries < RESPAWN_TRIES: early exit (a cell found) place.s2; exit at the bound place.s0 (result=0)
 *   if#1    the cell seen: taken place.e0f8 (one cell in four); not taken place.s2
 *   if#2    the cell a wall: taken place.e0f8 (one cell in five); not taken place.s2
 *   if#3    the column nearer than RESPAWN_MIN_DISTANCE to the party: taken place.s0 place.e0f8; not taken place.s2 place.small
 *   if#4    the row nearer than RESPAWN_MIN_DISTANCE: taken place.e0f8; not taken place.s2 place.small
 *   loop#2  k < n_monsters: exit at the bound place.s2 place.small; early exit (a monster on the cell) place.small (2 of 200 not placed)
 *   if#5    !absent && cell == cell (break): both place.small; an absent monster on the cell place.small; another cell place.s2
 *   if#6    k >= n_monsters (the cell is free: break): taken place.s2; not taken place.small
 *   if#7    tries != RESPAWN_TRIES: taken place.s2 (result=1, the record filled, d(hit dice,6,0,0)); not taken place.s0
 *   mutate-branches: 10 of 10 killed (CONFIG=reference)
 *   cases added: place.small (4.G3) - the jump of the `absent` test (+0xb6) survived place.s* / place.e0f8: no drawn cell of the
 *           large maps held a monster
 */
/* covers: party_select_next_hand party_strength_hit_bonus combat_member_attack_roll combat_apply_resistance combat_saving_throw combat_saving_throw_spell advance_max_hp advance_drain_level_hp advance_drain_level combat_member_untargetable combat_find_target_on_side combat_pick_target advance_thac0 advance_gain_level_hp party_award_xp level_open_wall_by_monster mon_type18_has_company mon_respawn_random_cell party_break_invisibility */

extern void party_select_next_hand(void), advance_drain_level_hp(int, int, int), advance_drain_level(int), advance_gain_level_hp(int, int, int), party_award_xp(int), level_open_wall_by_monster(void *), party_break_invisibility(int);
extern int party_strength_hit_bonus(int), combat_member_attack_roll(int, char *, char *, int, int), combat_apply_resistance(int, char *, int), combat_saving_throw(int), combat_saving_throw_spell(int, int), advance_max_hp(int);
extern int combat_member_untargetable(int, unsigned char *), combat_find_target_on_side(int), combat_pick_target(unsigned), advance_thac0(int), mon_type18_has_company(void), mon_respawn_random_cell(int);
extern struct party_member g_party[4];
extern unsigned char g_monsters[2200], g_view_draw_list[17600], g_fixtures[1];
extern unsigned short g_level_map[16384];
extern P32T(char) g_monster_types;
extern int g_party_x, g_party_y;
extern char g_text_buf[177];

T_STATEDEF4 unsigned char g_portrait_dirty[6], g_spellpanel_open[2]; /* lane 4.A1: members of g_panels in the working tree's build (include/c2state.h) - defined at the size of the members: six flag bytes (four flags and the two bytes of B202 behind them), two panels */
T_STATEDEF4 int g_spellpanel_member[2];
unsigned char g_active_hand; int g_draw_page;
unsigned short g_view_draw_count[2];
unsigned short g_xp_table_head[6][20], g_xp_table[6][20];   /* experience limits per class and level: synthetic here (see main) */

/* ---- fakes */
static char flog[1000], ftmp[300];
static void lg(void) { if (strlen(flog) + strlen(ftmp) < sizeof flog - 1) strcat(flog, ftmp); else flog[sizeof flog - 2] = '+'; }   /* bounded log */ static int dval, fe_val, r150, tick = 1234;
int dice_roll(int n, int sides, int add, int bonus) { sprintf(ftmp, " d(%d,%d,%d,%d)", n, sides, add, bonus), lg(); return dval; }
int party_encumbrance_level(int i) { sprintf(ftmp, " m(%d)", i), lg(); return fe_val; }
void spellbook_fit_priest_slots(int a, int b) { sprintf(ftmp, " c04(%d,%d)", a, b); lg(); }
void spellbook_fit_mage_slots(int a, int b) { sprintf(ftmp, " a78(%d,%d)", a, b); lg(); }
void spellbook_init_paladin(int a, int b) { sprintf(ftmp, " ea4(%d,%d)", a, b); lg(); }
void spellbook_init_cleric(int a, int b) { sprintf(ftmp, " de4(%d,%d)", a, b); lg(); }
int spell_caster_slot(int a, int b) { sprintf(ftmp, " dc(%d,%d)", a, b), lg(); return r150; }
void hud_msg_post(char *s) { sprintf(ftmp, " msg[%s]", s); lg(); }
void quest_flag_set(int q) { sprintf(ftmp, " q%x", q); lg(); }
unsigned pf_ticks(void) { return (unsigned)tick; }

/* ---- fixture */
#define NIT 0x150
#define PAD 8
static unsigned char tab_[(NIT + PAD) * 0x41];
#define TAB (tab_ + PAD * 0x41)
static const int POOL[] = { -1, 0, 1, 0x26, 0x27, 0x28, 0x29, 0x2b, 0x2e, 0x2f, 0x30, 0x31, 0x41, 0x57, 0x59, 0x5a, 0x5b, 0x68, 0x7d, 0x7e, 0x80, 0x86, 0x87,
                            0x9f, 0xa6, 0xa7, 0xb0, 0xc9, 0xca, 0xd0, 0xe4, 0xe5, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff, 0x102, 0x103, 0x12c, 0x12d, 0x12e };
#define NPOOL (sizeof POOL / sizeof POOL[0])
static const int FLS[] = { 0, 0x40, 0x200, 0x1000, 0x3fff, 0x4000, 0x7240, 0x8000, 0xd040, 0xffff };
static const int CVS[] = { -1, 0, 1, 2, 3, 4, 5 };
static struct party_member sh_p[4]; static struct level_header sh_h;
static void snap(void) { memcpy(sh_p, g_party, sizeof sh_p); memcpy(&sh_h, &g_level_header, sizeof sh_h); }
/* the party and header differ from the snapshot outside the given spans of member `who` (who < 0: any difference) */
static int moved_but(int who, const t_span *ex, int nex)
{
    int i; unsigned long a, b;
    if (memcmp(&sh_h, &g_level_header, sizeof sh_h)) return 1;
    for (i = 0; i < 4; i++) {
        if (i != who) { if (memcmp(&sh_p[i], &g_party[i], sizeof sh_p[i])) return 1; continue; }
        a = t_crc_except(&sh_p[i], (char *)&sh_p[i] + sizeof sh_p[i], 0, 0); (void)a;
        {   /* spans are given as absolute addresses in the live record; translate to the snapshot */
            t_span s2[8]; int k;
            for (k = 0; k < nex; k++) { s2[k].p = (char *)&sh_p[i] + ((const char *)ex[k].p - (char *)&g_party[i]); s2[k].n = ex[k].n; }
            a = t_crc_except(&sh_p[i], (char *)&sh_p[i] + sizeof sh_p[i], s2, nex);
            b = t_crc_except(&g_party[i], (char *)&g_party[i] + sizeof sh_p[i], ex, nex);
            if (a != b) return 1;
        }
    }
    return 0;
}
static int moved(void) { return moved_but(-1, 0, 0); }
static unsigned long tab0;
#define TABOK() (t_crc(0, tab_, sizeof tab_) == tab0)
static int pick(void) { return POOL[t_rand_n(NPOOL)]; }

static void fixture(unsigned long seed)
{
    int k, i; struct item_type *it;
    t_seed(seed);
    memset(g_party, 0, sizeof g_party); memset(&g_level_header, 0, sizeof g_level_header);
    for (k = 0; k < (int)sizeof tab_; k++) tab_[k] = (unsigned char)t_rand();
    for (k = -PAD; k < NIT; k++) {
        it = (struct item_type *)(TAB + k * 0x41);
        it->cls = (unsigned char)(t_rand_n(4) ? t_rand_n(17) : 9 + t_rand_n(7)); it->weight = (unsigned char)t_rand_n(4); it->grip = t_rand_n(4);
    }
    P32_SET(g_item_types, (struct item_type *)TAB); tab0 = t_crc(0, tab_, sizeof tab_);
    g_level_header.sky_set = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
    for (i = 0; i < 4; i++) {
        struct party_member *p = &g_party[i];
        p->status = (unsigned short)FLS[t_rand_n(10)];
        for (k = 0; k < 3; k++) { p->cls[k] = (signed char)CVS[t_rand_n(7)]; p->level[k] = (short)t_rand_n(12); }
        for (k = 0; k < 21; k++) p->inv[k] = (short)pick();
        p->hand_cooldown[0] = (int)t_rand_n(3) == 0; p->hand_cooldown[1] = (int)t_rand_n(3) == 0;
    }
}
static void tick_(void) { flog[0] = 0; }

int main(void)
{
    int k, n, a, b, i, seed, c1, c2; unsigned long c; int ex = 0;
    t_stub_counting = 0;
    { int r, l;                                         /* upper limit (thousands) of level l; the lower limit is the previous one */
      for (r = 0; r < 6; r++) for (l = 0; l < 20; l++) { g_xp_table[r][l] = (unsigned short)((r + 1) * l * 3 + l * l); g_xp_table_head[r][l] = (unsigned short)(l ? g_xp_table[r][l - 1] : 0); } }
    t_check("sizeof(struct PC)", sizeof(struct party_member), 0x248);
    t_check("sizeof(struct ITEM)", sizeof(struct item_type), 0x41);
    t_check("sizeof(struct LEV)", sizeof(struct level_header), 0x2a4);

    /* ---- party_select_next_hand: advance the active hand to the next usable one (uses the real item rules of m33df0) */
    for (seed = 1; seed <= 4; seed++) {
        int hist[8], dirty; memset(hist, 0, sizeof hist); fixture(seed * 211); c = 0; ex = 0;
        for (n = 0; n < 400; n++) {
            int h, ch;
            for (h = 0; h < 4; h++) { g_party[h].status = (unsigned short)(t_rand_n(3) ? 0 : FLS[t_rand_n(10)]); g_party[h].inv[14] = (short)pick(); g_party[h].inv[15] = (short)pick(); }
            g_level_header.sky_set = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
            g_active_hand = (unsigned char)(t_rand_n(8)); memset(g_portrait_dirty, 0, 6); snap(); tick_();
            ch = g_active_hand; party_select_next_hand();
            if (moved()) ex++;
            hist[g_active_hand]++; dirty = g_portrait_dirty[0] | g_portrait_dirty[1] << 1 | g_portrait_dirty[2] << 2 | g_portrait_dirty[3] << 3;
            c = t_crc_long(t_crc_long(t_crc_long(c, g_active_hand), dirty), ch); c = t_crc_long(c, g_portrait_dirty[4] | g_portrait_dirty[5]);
        }
        if (!TABOK()) ex++;
        t_line("hand.s%d crc=%08lx landed=%d,%d,%d,%d,%d,%d,%d,%d", seed, c, hist[0], hist[1], hist[2], hist[3], hist[4], hist[5], hist[6], hist[7]);
        t_check("hand selection changed nothing but the hand and the dirty flags", ex, 0);
    }

    /* ---- party_strength_hit_bonus: hit-point bonus by constitution (character type and level): exhaustive over type 0..24 x level 0..255 */
    fixture(3); c = 0;
    for (n = 0; n < 25; n++) {
        unsigned long cc = 0; int mn = 99, mx = -99, r;
        for (k = 0; k < 256; k++) {
            g_party[1].ability[0][1] = (unsigned char)n; g_party[1].ability[6][1] = (unsigned char)k; snap(); r = party_strength_hit_bonus(1); if (moved()) ex++;
            cc = t_crc_long(cc, r); if (r < mn) mn = r; if (r > mx) mx = r;
        }
        t_line("typebonus.t%d crc=%08lx min=%d max=%d lv0=%d lv50=%d lv51=%d lv99=%d lv100=%d", n, cc, mn, mx,
               (g_party[1].ability[0][1] = (unsigned char)n, g_party[1].ability[6][1] = 0, party_strength_hit_bonus(1)), (g_party[1].ability[6][1] = 50, party_strength_hit_bonus(1)), (g_party[1].ability[6][1] = 51, party_strength_hit_bonus(1)),
               (g_party[1].ability[6][1] = 99, party_strength_hit_bonus(1)), (g_party[1].ability[6][1] = 100, party_strength_hit_bonus(1)));
    }
    t_check("typebonus changed nothing", ex, 0);

    /* ---- combat_member_attack_roll: to-hit roll of a monster against party member i (scripted dice and modifier) */
    {
        static const int OF[] = { 0, 8, 0x80, 0x88 }, DV[] = { -3, 1, 2, 10, 19, 20, 25 }, F132[] = { 0, 0x100, 0x800, 0x900 };
        unsigned char obj[16], tgt[0x30]; int hist[2] = { 0, 0 }, dcalls = 0;
        fixture(8); c = 0; ex = 0;
        for (n = 0; n < 4000; n++) {
            int i2 = t_rand_n(4), item = t_rand_n(3) ? (int)t_rand_n(NIT) : -1, flag = t_rand_n(2), r;
            struct party_member *p = &g_party[i2];
            memset(obj, 0, sizeof obj); *(int *)(obj + 8) = OF[t_rand_n(4)]; memset(tgt, 0, sizeof tgt); tgt[0x21] = (unsigned char)(t_rand_n(3) * 6 - 5);
            p->thac0 = (unsigned char)(t_rand_n(25)); p->effects = F132[t_rand_n(4)]; p->inv[20] = (short)(t_rand_n(3) ? 0x54 : 0); p->ability[0][1] = (unsigned char)t_rand_n(25); p->ability[6][1] = (unsigned char)t_rand_n(120);
            fe_val = t_rand_n(6); dval = DV[t_rand_n(7)];
            tick_(); snap(); r = combat_member_attack_roll(i2, (char *)obj, (char *)tgt, item, flag); if (moved()) ex++;
            c = t_crc(t_crc_long(c, r), flog, strlen(flog)); hist[r != 0]++; dcalls += flog[0] != 0;
        }
        if (!TABOK()) ex++;
        t_line("tohit.monster crc=%08lx hit=%d miss=%d logged=%d", c, hist[1], hist[0], dcalls);
        t_check("monster to-hit changed nothing", ex, 0);
        /* the roll is judged against: natural 20 hits, natural 1 misses, otherwise roll >= need */
        g_party[0].thac0 = 10; g_party[0].effects = 0; g_party[0].inv[20] = 0; fe_val = 1; memset(obj, 0, sizeof obj); memset(tgt, 0, sizeof tgt);
        for (dval = 1; dval <= 21; dval++) { tick_(); a = combat_member_attack_roll(0, (char *)obj, (char *)tgt, -1, 0); t_line("tohit.roll%d r=%d%s", dval, a, flog); }
    }

    /* ---- combat_apply_resistance: damage against the target's resistances */
    {
        static const int DS[] = { -3, 0, 1, 5, 100 }, KC[] = { 0, 9, 10, 11, 12 }, M37[] = { 0, 1, 0xfd, 0xfe, 0x80, 5 }, FL[] = { 0, 0x8000, 0x4000, 0x20000, 0x40000, 0x60000, 0x7c000, 0xffffffff };
        unsigned char obj[0x40]; int d, kc, m, f, cnt[3] = { 0, 0, 0 };
        fixture(9); c = 0;
        for (kc = 0; kc < 5; kc++) for (m = 0; m < 6; m++) {
            struct item_type *it = (struct item_type *)(TAB + 5 * 0x41); it->cls = (unsigned char)KC[kc]; it->enchantment = (unsigned char)M37[m];
            for (f = 0; f < 8; f++) for (d = 0; d < 5; d++) {
                int r; memset(obj, 0, sizeof obj); *(unsigned *)(obj + 0x31) = FL[f];
                r = combat_apply_resistance(DS[d], (char *)obj, 5); c = t_crc_long(c, r); cnt[r > DS[d] ? 2 : r < DS[d] ? 0 : 1]++;
                r = combat_apply_resistance(DS[d], (char *)obj, -1); c = t_crc_long(c, r);
            }
        }
        t_line("resist.c910 crc=%08lx lower=%d same=%d higher=%d", c, cnt[0], cnt[1], cnt[2]);
        for (f = 0; f < 8; f++) {   /* a sample: damage 5 against item class 9 / 10 / 11 (m37 = 0xfd) / no item */
            struct item_type *it = (struct item_type *)(TAB + 5 * 0x41); memset(obj, 0, sizeof obj); *(unsigned *)(obj + 0x31) = FL[f];
            it->enchantment = 0; it->cls = 9; a = combat_apply_resistance(5, (char *)obj, 5); it->cls = 10; b = combat_apply_resistance(5, (char *)obj, 5); it->cls = 11; it->enchantment = 0xfd; c1 = combat_apply_resistance(5, (char *)obj, 5); it->enchantment = 1; c2 = combat_apply_resistance(5, (char *)obj, 5);
            t_line("resist.fl%08x c9=%d c10=%d c11m253=%d c11m1=%d none=%d", FL[f], a, b, c1, c2, combat_apply_resistance(5, (char *)obj, -1));
        }
    }

    /* ---- combat_saving_throw / combat_saving_throw_spell: saving throw and skill check against the class / level tables */
    {
        int cl, lv, r, hit0 = 0, hit1 = 0; unsigned long ca = 0, cb = 0;
        fixture(10);
        for (cl = 0; cl < 6; cl++) for (lv = 0; lv < 23; lv++) for (r = 1; r <= 20; r += (r < 3 || r > 17) ? 1 : 3) {
            int bo;
            g_party[2].cls[0] = (signed char)cl; g_party[2].level[0] = (short)lv; dval = r;
            tick_(); a = combat_saving_throw(2); ca = t_crc(t_crc_long(ca, a), flog, strlen(flog)); hit0 += a;
            for (bo = -3; bo <= 3; bo += 3) { tick_(); b = combat_saving_throw_spell(2, bo); cb = t_crc(t_crc_long(cb, b), flog, strlen(flog)); hit1 += b; }
        }
        t_line("save.cee4 crc=%08lx passes=%d", ca, hit0); t_line("check.cf2c crc=%08lx passes=%d", cb, hit1);
        for (cl = 0; cl < 6; cl++) {                    /* lowest roll that passes, per level 0..22 */
            char buf[200]; buf[0] = 0; g_party[2].cls[0] = (signed char)cl;
            for (lv = 0; lv < 23; lv++) { int th = 0; g_party[2].level[0] = (short)lv; for (dval = 1; dval <= 20; dval++) { tick_(); if (combat_saving_throw(2)) { th = dval; break; } } sprintf(buf + strlen(buf), "%d,", th); }
            t_line("save.cl%d lowest passing roll by level: %s", cl, buf);
        }
    }

    /* ---- advance_max_hp: average hit points per level; the switch tests the slot, not the class (original bug, recorded) */
    {
        int con, lv, cls0, cls1, cls2, cnt = 0, r; unsigned long cc = 0;
        fixture(11); c = 0; ex = 0;
        for (n = 0; n < 2500; n++) {
            struct party_member *p = &g_party[n & 3];
            cls0 = t_rand_n(6); cls1 = t_rand_n(3) ? (int)t_rand_n(6) : -1; cls2 = t_rand_n(3) ? (int)t_rand_n(6) : -1;
            p->cls[0] = (signed char)cls0; p->cls[1] = (signed char)cls1; p->cls[2] = (signed char)cls2;
            for (lv = 0; lv < 3; lv++) p->level[lv] = (short)(t_rand_n(4) ? t_rand_n(14) : 14 + t_rand_n(10));
            con = t_rand_n(19); p->ability[2][1] = (unsigned char)con;
            snap(); r = advance_max_hp(n & 3); if (moved()) ex++; cc = t_crc_long(cc, r); cnt += r;
        }
        t_line("avghp.cf88 crc=%08lx sum=%d", cc, cnt); t_check("cf88 changed nothing", ex, 0);
    }

    /* ---- advance_drain_level_hp: lose the hit points of a level (class k, level l); and advance_gain_level_hp: gain them */
    for (n = 0; n < 2; n++) {
        int cnt = 0; unsigned long cc = 0; ex = 0; fixture(12 + n);
        for (seed = 0; seed < 1500; seed++) {
            int who = t_rand_n(4), kk = t_rand_n(6), l = (int)(t_rand_n(4) ? 1 + t_rand_n(14) : 9 + t_rand_n(4)); struct party_member *p = &g_party[who]; t_span sp[3];
            static const int DV[] = { -2, 0, 1, 4, 6, 10 };
            p->cls[0] = (signed char)t_rand_n(6); p->cls[1] = (signed char)(t_rand_n(3) ? (int)t_rand_n(6) : -1); p->cls[2] = (signed char)(t_rand_n(3) ? (int)t_rand_n(6) : -1);
            for (k = 0; k < 3; k++) p->level[k] = (short)t_rand_n(14);
            p->ability[2][1] = (unsigned char)t_rand_n(19); p->hp = (short)(t_rand_n(60)); p->hp_max = (short)(t_rand_n(60)); dval = DV[t_rand_n(6)];
            sp[0].p = &p->hp; sp[0].n = 4; snap(); tick_();
            if (n == 0) advance_drain_level_hp(who, kk, l);
            else { int slot = t_rand_n(3); if (p->cls[slot] < 0) slot = 0; kk = slot; advance_gain_level_hp(who, slot, l); }
            if (moved_but(who, sp, 1)) ex++;
            c1 = p->hp; c2 = p->hp_max; cc = t_crc(t_crc_long(t_crc_long(cc, c1), c2), flog, strlen(flog)); cnt += c2;
            if (seed < 6) t_line("%s.s%d who=%d slot/class=%d lvl=%d con=%d dice=%d hp=%d maxhp=%d%s", n == 0 ? "drainhp" : "gainhp", seed, who, kk, l, p->ability[2][1], dval, c1, c2, flog);
        }
        t_line("%s crc=%08lx sum_maxhp=%d", n == 0 ? "drainhp.d0b0" : "gainhp.dc7c", cc, cnt);
        t_check("hit point change touched only hp / maxhp", ex, 0);
    }

    /* ---- advance_drain_level: drain one level (rand picks the class on ties; fakes for the spell tables) */
    {
        int cnt[4] = { 0, 0, 0, 0 }; unsigned long cc = 0;
        fixture(14); ex = 0;
        for (n = 0; n < 700; n++) {
            int who = t_rand_n(4), c2n, lvs[3]; struct party_member *p = &g_party[who]; t_span sp[3]; unsigned long rest;
            p->cls[0] = (signed char)t_rand_n(6); p->cls[1] = (signed char)(t_rand_n(2) ? (int)t_rand_n(6) : -1); p->cls[2] = (signed char)(p->cls[1] >= 0 && t_rand_n(2) ? (int)t_rand_n(6) : -1);
            for (k = 0; k < 3; k++) { p->level[k] = (short)(t_rand_n(5) ? 1 + t_rand_n(6) : t_rand_n(2)); if (t_rand_n(3) == 0 && k) p->level[k] = p->level[0]; }
            for (k = 0; k < 3; k++) p->xp[k] = (int)t_rand_n(100000);
            p->hp = (short)t_rand_n(50); p->hp_max = (short)(10 + t_rand_n(50)); p->ability[2][1] = (unsigned char)t_rand_n(19); p->status = (unsigned short)(t_rand_n(2) ? 0 : 0x10); dval = 1 + t_rand_n(8);
            g_spellpanel_open[who / 2] = (unsigned char)t_rand_n(2); g_spellpanel_member[who / 2] = t_rand_n(3) ? who : 3 - who; memset(g_portrait_dirty, 0, 6); memset(g_text_buf, 0x11, sizeof g_text_buf);
            for (k = 0; k < 3; k++) lvs[k] = p->level[k];
            srand(n + 1); snap(); tick_();
            sp[0].p = &p->status; sp[0].n = 2; sp[1].p = &p->hp; sp[1].n = 4; sp[2].p = p->level; sp[2].n = 6;
            { t_span sp2[4]; sp2[0] = sp[0]; sp2[1] = sp[1]; sp2[2] = sp[2]; sp2[3].p = p->xp; sp2[3].n = 12;
              advance_drain_level(who); if (moved_but(who, sp2, 4)) ex++; }
            c2n = (p->level[0] != lvs[0]) + (p->level[1] != lvs[1]) + (p->level[2] != lvs[2]); cnt[c2n]++;
            rest = t_crc(0, p, sizeof *p);
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, rest), g_spellpanel_open[who / 2]), g_portrait_dirty[0] | g_portrait_dirty[1] << 1 | g_portrait_dirty[2] << 2 | g_portrait_dirty[3] << 3), flog, strlen(flog));
            cc = t_crc(cc, g_text_buf, sizeof g_text_buf);
            if (n < 8) t_line("drain.s%d who=%d cls=%d,%d,%d lvl=%d,%d,%d>%d,%d,%d xp=%d,%d,%d hp=%d/%d fl=%04x d681=%d dirty=%d%d%d%d%s", n, who, p->cls[0], p->cls[1], p->cls[2], lvs[0], lvs[1], lvs[2], p->level[0], p->level[1], p->level[2],
                              p->xp[0], p->xp[1], p->xp[2], p->hp, p->hp_max, p->status, g_spellpanel_open[who / 2], g_portrait_dirty[0], g_portrait_dirty[1], g_portrait_dirty[2], g_portrait_dirty[3], flog);
        }
        t_line("drain.d1e0 crc=%08lx unchanged=%d one_class=%d two_classes=%d", cc, cnt[0], cnt[1], cnt[2]);
        t_check("level drain touched only the member's state, level, xp, hp", ex, 0);
    }

    /* ---- combat_member_untargetable: is the member unable to take part (state, effect bits, monster flags) */
    {
        static const int ST[] = { 0, 0x3fff, 0x4000, 0xffff }, F132[] = { 0, 0x20, 0x200, 0x220 }, M1D[] = { 0, 4, 5, 255 }, M3A[] = { 0, 0x20, 0x1f, 0x3f };
        unsigned char m[0x50]; int s, f, a1, a2, cnt = 0; unsigned long cc = 0;
        fixture(15);
        for (s = 0; s < 4; s++) for (f = 0; f < 4; f++) for (a1 = 0; a1 < 4; a1++) for (a2 = 0; a2 < 4; a2++) {
            memset(m, 0, sizeof m); m[0x1d] = (unsigned char)M1D[a1]; *(int *)(m + 0x3a) = M3A[a2];
            g_party[3].status = (unsigned short)ST[s]; g_party[3].effects = F132[f]; r150 = combat_member_untargetable(3, m); cc = t_crc_long(cc, r150); cnt += r150;
        }
        t_line("unable.d4e8 crc=%08lx ones=%d of 256", cc, cnt);
    }

    /* ---- combat_find_target_on_side / combat_pick_target: farthest visible monster on a side of the view */
    {
        unsigned long cc = 0, cd = 0; int found = 0, cnt = 0; ex = 0; fixture(16);
        for (n = 0; n < 1500; n++) {
            int pg = t_rand_n(2), nn = t_rand_n(10), perm[16], side = t_rand_n(2), r, r2; unsigned char *base;
            memset(g_view_draw_list, 0, sizeof g_view_draw_list); memset(g_monsters, 0, 16 * 0x16);
            g_draw_page = pg; g_view_draw_count[pg ^ 1] = (unsigned short)nn; base = g_view_draw_list + (pg ^ 1) * 0x2260;
            for (k = 0; k < 16; k++) perm[k] = k;
            for (k = nn - 1; k > 0; k--) { int j = t_rand_n(k + 1), t = perm[k]; perm[k] = perm[j]; perm[j] = t; }
            for (k = 0; k < nn; k++) {
                unsigned char *rec = base + k * 0x16;
                *(unsigned short *)rec = (unsigned short)(t_rand_n(2) ? 0x60 + t_rand_n(0x40) : 0x80 + t_rand_n(3));
                *(unsigned short *)(rec + 2) = (unsigned short)(t_rand_n(4) ? 0x7d00 + t_rand_n(0x300) : t_rand_n(2) ? 0x7d00 - t_rand_n(8) : 0x7d00 + 0x1d8 + t_rand_n(3));
                *(unsigned short *)(rec + 6) = (unsigned short)t_rand_n(16); *(unsigned short *)(rec + 8) = (unsigned short)(t_rand_n(5) == 0);
                *(unsigned short *)(rec + 10) = (unsigned short)perm[k];
            }
            for (k = 0; k < 16; k++) *(int *)(g_monsters + k * 0x16 + 11) = (int)((t_rand_n(3) == 0 ? 2 : 0) | (t_rand_n(2) ? 0x10 : 0) | t_rand_n(2) << 5);
            snap(); r = combat_find_target_on_side(side); if (moved()) ex++; cc = t_crc_long(cc, r); found += r != -1;
            r2 = combat_pick_target((unsigned)(n & 3) | (n & 1 ? 0 : 0x100) | (unsigned)(t_rand_n(2) << 4)); cd = t_crc_long(cd, r2); cnt += r2 != -1;
            if (n < 6) t_line("view.s%d page=%d count=%d side=%d dacc=%d db94(%d)=%d", n, pg, nn, side, r, (n & 3) | (n & 1 ? 0 : 0x100), r2);
        }
        t_line("farthest.dacc crc=%08lx found=%d of 1500", cc, found); t_line("farthest.db94 crc=%08lx found=%d of 1500", cd, cnt);
        t_check("view search changed nothing", ex, 0);
        g_view_draw_count[0] = 0; g_view_draw_count[1] = 0; g_draw_page = 0;
        t_line("farthest.empty dacc=%d,%d db94=%d,%d", combat_find_target_on_side(0), combat_find_target_on_side(1), combat_pick_target(0), combat_pick_target(1));
    }

    /* ---- advance_thac0: training cost of the highest class level; the class index scales the table pointer by 2 and
       reads a byte pair table that runs across g_thac0_table / 28 / 29 / 32 (kept as found) */
    {
        int c0, c1n, c2n, lv, r; unsigned long cc = 0; int mn = 999, mx = -999; fixture(17);
        for (c0 = 0; c0 < 6; c0++) for (c1n = -1; c1n < 6; c1n++) for (c2n = -1; c2n < 6; c2n += 1) {
            if (c1n == -1 && c2n != -1) continue;
            for (lv = 0; lv < 6; lv++) {
                struct party_member *p = &g_party[1]; p->cls[0] = (signed char)c0; p->cls[1] = (signed char)c1n; p->cls[2] = (signed char)c2n;
                p->level[0] = (short)(1 + lv * 4); p->level[1] = (short)(1 + (lv * 7) % 23); p->level[2] = (short)(1 + (lv * 3 + c0) % 25);
                r = advance_thac0(1); cc = t_crc_long(cc, r); if (r < mn) mn = r; if (r > mx) mx = r;
            }
        }
        t_line("train.dbd4 crc=%08lx min=%d max=%d", cc, mn, mx);
        for (c0 = 0; c0 < 6; c0++) { g_party[1].cls[0] = (signed char)c0; g_party[1].cls[1] = -1; g_party[1].cls[2] = -1; g_party[1].level[0] = 9;
            /* lane 5.E: in the order the original compiler evaluates the arguments (right to left): the level is set to 1 before
               either call, so "lvl9" is the THAC0 at level 1 as well (what the expected file has) */
            { int l1, l9; g_party[1].level[0] = 1; l1 = advance_thac0(1); l9 = advance_thac0(1); t_line("train.cls%d lvl9=%d lvl1=%d", c0, l9, l1); } }
    }

    /* ---- party_award_xp: share experience among the active members and apply level gains */
    {
        unsigned long cc = 0; int gained = 0; ex = 0; fixture(18);
        for (n = 0; n < 300; n++) {
            int xpv = (n % 4 == 0) ? (int)t_rand_n(30) : (int)t_rand_n(60000), pre[4][3], who; t_span sp[1];
            for (who = 0; who < 4; who++) {
                struct party_member *p = &g_party[who];
                p->status = (unsigned short)(t_rand_n(4) == 0 ? FLS[t_rand_n(10)] : 0); p->cls[0] = (signed char)t_rand_n(6);
                p->cls[1] = (signed char)(t_rand_n(2) ? (int)t_rand_n(6) : -1); p->cls[2] = (signed char)(p->cls[1] >= 0 && t_rand_n(2) ? (int)t_rand_n(6) : -1);
                for (k = 0; k < 3; k++) { p->xp[k] = 1500 + (int)t_rand_n(40000); pre[who][k] = p->level[k] = (short)(1 + t_rand_n(9)); }
                p->ability[2][1] = (unsigned char)t_rand_n(19); p->hp = (short)t_rand_n(40); p->hp_max = (short)t_rand_n(40);
            }
            g_party[(n >> 2) & 3].status = 0;                       /* at least one active member (no division by zero) */
            dval = 1 + t_rand_n(8); r150 = (int)t_rand_n(3) - 1; srand(n); snap(); tick_(); memset(g_text_buf, 0x22, sizeof g_text_buf);
            party_award_xp(xpv);
            for (who = 0; who < 4; who++) {
                struct party_member *p = &g_party[who]; unsigned long r1;
                (void)sp;
                r1 = t_crc(0, p, sizeof *p); cc = t_crc_long(cc, (long)r1);
                for (k = 0; k < 3; k++) gained += p->level[k] != pre[who][k];
            }
            cc = t_crc(cc, flog, strlen(flog)); cc = t_crc(cc, g_text_buf, sizeof g_text_buf);
            if (memcmp(&sh_h, &g_level_header, sizeof sh_h)) ex++;
            if (n < 4) t_line("share.s%d xp=%d lvl=%d,%d,%d/%d,%d,%d cost=%d,%d,%d,%d%s", n, xpv, g_party[0].level[0], g_party[0].level[1], g_party[0].level[2],
                              g_party[1].level[0], g_party[1].level[1], g_party[1].level[2], g_party[0].thac0, g_party[1].thac0, g_party[2].thac0, g_party[3].thac0, flog);
        }
        t_line("share.dda4 crc=%08lx level_changes=%d", cc, gained);
        t_check("experience sharing did not touch the header", ex, 0);
    }

    /* ---- level_open_wall_by_monster: the monster breaks the wall decoration of the cell it faces */
    {
        struct { short al, ah, bl, bh; int dir; short s; unsigned short type; short pad; short timer; unsigned short bits; } mo;
        int face; unsigned long cc = 0; fixture(19); g_level_header.width = 9;
        for (face = 0; face < 8; face++) {
            int cell, ch = -1, nch = 0;
            for (k = 0; k < 90; k++) g_level_map[k] = (unsigned short)(0xf0f0 ^ (k * 0x0107));
            memset(&mo, 0, sizeof mo); mo.ah = 4; mo.bh = 5; mo.bits = (unsigned short)(face << 3);
            { unsigned short before[90]; memcpy(before, g_level_map, sizeof before); tick_(); level_open_wall_by_monster(&mo);
              for (cell = 0; cell < 90; cell++) if (before[cell] != g_level_map[cell]) { ch = cell; nch++; } t_line("breakwall.face%d changed_cells=%d cell=%d value=%04x%s", face, nch, ch, ch >= 0 ? g_level_map[ch] : 0, flog); cc = t_crc_long(cc, ch); }
        }
        t_line("breakwall.e028 crc=%08lx", cc);
    }

    /* ---- mon_type18_has_company: monsters of type 0x18 not flagged with 2: is the count anything but one */
    {
        unsigned long cc = 0; int ones = 0; fixture(20);
        for (n = 0; n < 400; n++) {
            int ne = t_rand_n(9), r; memset(g_monsters, 0, 10 * 0x16); g_level_header.n_monsters = (short)ne;
            for (k = 0; k < 10; k++) { *(int *)(g_monsters + k * 0x16 + 11) = (int)(t_rand() & 0xffffff); *(unsigned short *)(g_monsters + k * 0x16 + 14) = (unsigned short)(t_rand_n(2) ? 0x18 : t_rand_n(0x40)); }
            r = mon_type18_has_company(); cc = t_crc_long(cc, r); ones += r;
        }
        t_line("count.e0bc crc=%08lx true=%d of 400", cc, ones);
    }

    /* ---- mon_respawn_random_cell: place monster i on a random free cell (tick fake -> rng_seed_from_ticks -> srand) */
    {
        static unsigned char mt[0x45 * 8]; unsigned long cc = 0; int placed = 0; ex = 0; fixture(21);
        for (k = 0; k < (int)sizeof mt; k++) mt[k] = (unsigned char)t_rand();
        P32_SET(g_monster_types, (char *)mt);
        for (n = 0; n < 300; n++) {
            int mi = t_rand_n(12), r, ne = 1 + t_rand_n(12); unsigned char *mr; unsigned long outside_before, outside_after; t_span sp[1];
            g_level_header.width = (short)(8 + t_rand_n(40)); g_level_header.height = (short)(8 + t_rand_n(40)); g_level_header.n_monsters = (short)ne;
            for (k = 0; k < g_level_header.width * g_level_header.height + 2; k++) {
                /* lane 5.E: the draws one by one, in the order the original compiler makes them (the wall bits, the seen bit,
                   the high byte): the same sequence under every compiler */
                int wall = t_rand_n(5) == 0 ? t_rand_n(7) : 0, seen = t_rand_n(4) == 0 ? 0x40 : 0;
                g_level_map[k] = (unsigned short)(seen | wall | (t_rand() & 0xff00));
            }
            *(short *)((char *)&g_party_x + 2) = (short)(2 + t_rand_n(40)); *(short *)((char *)&g_party_y + 2) = (short)(2 + t_rand_n(40));
            memset(g_monsters, 0, 14 * 0x16);
            for (k = 0; k < 14; k++) { g_monsters[k * 0x16 + 11] = (unsigned char)(t_rand_n(2) << 1 ? 2 : 0); *(unsigned short *)(g_monsters + k * 0x16 + 12) = (unsigned short)t_rand_n(g_level_header.width * g_level_header.height);
                *(unsigned short *)(g_monsters + k * 0x16 + 14) = (unsigned short)t_rand_n(8); *(short *)(g_monsters + k * 0x16 + 18) = (short)(100 + k); }
            tick = (n % 7) ? 100 + n : 0x10000;             /* 0x10000 truncates to the unsigned short 0: rng_seed_from_ticks would read the BIOS tick: avoided */
            if (!(tick & 0xffff)) tick = 77;
            dval = 3 + t_rand_n(10); mr = g_monsters + mi * 0x16; snap();
            outside_before = t_crc(0, g_monsters + 14 * 0x16, 2200 - 14 * 0x16); (void)sp;
            { unsigned char keep[12 * 0x16]; unsigned long cm0, cm1; unsigned short m0[1];
              memcpy(keep, g_monsters, 12 * 0x16); cm0 = t_crc(0, g_level_map, 2 * (g_level_header.width * g_level_header.height + 2)); (void)m0;
              tick_(); r = mon_respawn_random_cell(mi);
              cm1 = t_crc(0, g_level_map, 2 * (g_level_header.width * g_level_header.height + 2)); if (cm0 != cm1) ex++;
              for (k = 0; k < 12; k++) if (k != mi && memcmp(keep + k * 0x16, g_monsters + k * 0x16, 0x16)) ex++;
              if (moved()) ex++;
              outside_after = t_crc(0, g_monsters + 14 * 0x16, 2200 - 14 * 0x16); if (outside_before != outside_after) ex++; }
            placed += r; cc = t_crc(t_crc_long(t_crc(t_crc_long(cc, r), mr, 0x16), rand() & 0xff), flog, strlen(flog));
            if (n < 6) t_line("place.s%d mon=%d w=%d h=%d party=%d,%d result=%d rec=%08x,%08x,%02x%02x%02x%02x cell=%d hp=%d%s", n, mi, g_level_header.width, g_level_header.height, *(short *)((char *)&g_party_x + 2),
                              *(short *)((char *)&g_party_y + 2), r, *(unsigned *)mr, *(unsigned *)(mr + 4), mr[8], mr[9], mr[10], mr[11], *(unsigned short *)(mr + 12), *(short *)(mr + 18), flog);
        }
        t_line("place.e0f8 crc=%08lx placed=%d of 300", cc, placed);
        t_check("monster placement changed only the monster's record", ex, 0);
        /* lane 4.G3: a small open map with the party far away and twelve monsters on its 36 inner cells: whether a drawn
           cell is free depends on the monster that stands there being present (the large maps above never drew such a
           cell: the jump of the `absent` test survived) */
        {   /* the objects the case sets are put back afterwards: the line stubdata.all at the end stays what it was */
        static unsigned char keep_hdr[sizeof g_level_header], keep_map[2 * 66], keep_mon[14 * 0x16]; int keep_x = g_party_x, keep_y = g_party_y;
        memcpy(keep_hdr, &g_level_header, sizeof keep_hdr); memcpy(keep_map, g_level_map, sizeof keep_map); memcpy(keep_mon, g_monsters, sizeof keep_mon);
        cc = 0; placed = 0;
        for (n = 0; n < 200; n++) {
            int mi = t_rand_n(12), r; unsigned char *mr;
            g_level_header.width = 8; g_level_header.height = 8; g_level_header.n_monsters = 12;
            memset(g_level_map, 0, 2 * 66);
            *(short *)((char *)&g_party_x + 2) = 30; *(short *)((char *)&g_party_y + 2) = 30;
            memset(g_monsters, 0, 14 * 0x16);
            for (k = 0; k < 14; k++) { int row;
                g_monsters[k * 0x16 + 11] = (unsigned char)(t_rand_n(2) ? 2 : 0);
                row = t_rand_n(6);                 /* lane 5.E: the row before the column, as the original compiler draws them */
                *(unsigned short *)(g_monsters + k * 0x16 + 12) = (unsigned short)(1 + t_rand_n(6) + 8 * (1 + row));
                *(unsigned short *)(g_monsters + k * 0x16 + 14) = (unsigned short)t_rand_n(8); *(short *)(g_monsters + k * 0x16 + 18) = (short)(100 + k); }
            tick = 300 + n; dval = 3 + t_rand_n(10); mr = g_monsters + mi * 0x16;
            tick_(); r = mon_respawn_random_cell(mi);
            placed += r; cc = t_crc(t_crc_long(t_crc(t_crc_long(cc, r), mr, 0x16), rand() & 0xff), flog, strlen(flog));
        }
        t_line("place.small crc=%08lx placed=%d of 200", cc, placed);
        memcpy(&g_level_header, keep_hdr, sizeof keep_hdr); memcpy(g_level_map, keep_map, sizeof keep_map); memcpy(g_monsters, keep_mon, sizeof keep_mon); g_party_x = keep_x; g_party_y = keep_y;
        }
    }

    /* ---- party_break_invisibility: clear the cast-effect bits */
    {
        unsigned long cc = 0; ex = 0; fixture(22);
        for (n = 0; n < 200; n++) {
            int who = t_rand_n(4), h; t_span sp[1 + 4]; int ns = 0;
            for (h = 0; h < 4; h++) { g_party[h].effects = (int)(t_rand() & 0xff0) ; g_party[h].effect_timer[9] = (int)t_rand_n(5); }
            memset(g_portrait_dirty, 0, 6); snap(); party_break_invisibility(who);
            for (h = 0; h < 4; h++) { cc = t_crc_long(t_crc_long(cc, g_party[h].effects), g_party[h].effect_timer[9]); cc = t_crc_long(cc, g_portrait_dirty[h]); }
            for (h = 0; h < 4; h++) { sp[ns].p = &g_party[h].effects; sp[ns].n = 4; ns++; if (ns == 1) { sp[ns].p = &g_party[h].effect_timer[9]; sp[ns].n = 4; ns++; } break; }
            { int h2, bad = 0; for (h2 = 0; h2 < 4; h2++) { struct party_member *q = &g_party[h2], *o = &sh_p[h2]; t_span s2[2]; s2[0].p = &q->effects; s2[0].n = 4; s2[1].p = &q->effect_timer[9]; s2[1].n = 4;
                { t_span o2[2]; o2[0].p = &o->effects; o2[0].n = 4; o2[1].p = &o->effect_timer[9]; o2[1].n = 4;
                  if (t_crc_except(q, q + 1, s2, 2) != t_crc_except(o, o + 1, o2, 2)) bad++; } } ex += bad; }
            if (n < 4) t_line("clearfx.s%d who=%d f132=%x,%x,%x,%x dirty=%d%d%d%d t9=%d,%d,%d,%d", n, who, g_party[0].effects, g_party[1].effects, g_party[2].effects, g_party[3].effects,
                              g_portrait_dirty[0], g_portrait_dirty[1], g_portrait_dirty[2], g_portrait_dirty[3], g_party[0].effect_timer[9], g_party[1].effect_timer[9], g_party[2].effect_timer[9], g_party[3].effect_timer[9]);
        }
        t_line("clearfx.e578 crc=%08lx", cc);
        t_check("e578 touched only the effect bits, timer 9 and the dirty flags", ex, 0);
    }

    /* ---- party_award_xp at the top of the experience table (4.S9): the class experience is above every threshold of
       its row, so the level search ends at its bound (level 20); members already at 20 gain nothing */
    {
        int who; fixture(23);
        for (n = 0; n < 4; n++) {
            for (who = 0; who < 4; who++) {
                struct party_member *p = &g_party[who];
                p->status = 0; p->cls[0] = (signed char)((who + n) % 6); p->cls[1] = (signed char)(n & 1 ? (who + 2) % 6 : -1); p->cls[2] = -1;
                for (k = 0; k < 3; k++) { p->xp[k] = 900000 + n * 1000; p->level[k] = (short)(n == 3 ? 20 : 19); }
            }
            dval = 3; r150 = n - 1; tick_(); memset(g_text_buf, 0x22, sizeof g_text_buf);
            party_award_xp(400);
            t_line("share.top%d lvl=%d,%d/%d,%d/%d/%d xp=%d thac0=%d,%d%s", n, g_party[0].level[0], g_party[0].level[1], g_party[1].level[0], g_party[1].level[1],
                   g_party[2].level[0], g_party[3].level[0], g_party[0].xp[0], g_party[0].thac0, g_party[3].thac0, flog);
        }
    }
    return t_done();
}
