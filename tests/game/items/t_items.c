/* Characterisation test of the item rules of CODE.2's m33df0 (docs/REFACTOR.md, section 5.5): which items a party
   member may use / wield / swap, from the unmodified object build/CODE2/cc/M33DF0.OBJ.  Everything the module imports
   and the driver does not define is a generated stub (a call into it fails the test).
   Fixture: the party records g_party, the level header g_level_header (solo flag, door / entity counts), the item
   table (g_item_types points at the driver's own table of 0x41-byte records filled by the seeded generator, with random
   records in front of it because item -1 is read as record -1), the door list g_fixtures, the entity list
   g_monsters and the cell flags g_level_map are data stubs of OTHER modules that the driver sets by name.
   Callees outside the module are fakes that log their arguments: the quest flag setter quest_flag_set, the panel
   functions party_slot_identified / party_set_slot_identified.
   Per group of cases: the predicates are pure - the CRC of the whole fixture (party, header, table) must be the same
   before and after the group ("nothing else changed"); the state-changing functions (story_use_rod_of_rebirth, member_rearm_hand)
   print what they changed and the CRC of the rest.  Results are a CRC of the sequence plus a histogram, so a changed
   result in any single case shows.  Not asserted: what the rules should be (see the notes in the report). */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
/* covers: party_member_can_act item_is_weapon member_has_class item_is_dagger item_is_hand_spell item_is_throwable item_thief_may_wield item_mage_may_wield member_can_use_item member_hand_can_attack member_hand_usable story_use_rod_of_rebirth member_rearm_hand */
/* branch-review: item_thief_may_wield CODE2 (4.S5)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items.txt
 *   if#1    spell item range (two operands): taken nothrow.s1.33fc4 nothrow.s2.33fc4 (items 0x7e..0x86 of the sweep -2..NIT); below / above the range nothrow.s1.33fc4
 *   if#2    item_is_throwable: taken nothrow.s1.33fc4 (0x2e, 0x2f, ... and the arrow / bullet classes of the seeded table); not taken nothrow.s1.33fc4
 *   if#3    item_is_dagger: taken nothrow.s1.33fc4 (0x2b, 0x68, 0x9f, 0x102, 0x103); not taken nothrow.s1.33fc4
 *   if#4    the short-weapon list (13 operands): each number taken by nothrow.s1.33fc4 nothrow.s2.33fc4 (the sweep covers every item number -2 .. 0x14f); none matched nothrow.s1.33fc4
 *   mutate-branches: 17 of 17 killed (CONFIG=reference)
 */
/* branch-review: member_can_use_item CODE2 (4.S5)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items.txt
 *   if#1    not a weapon (kind 0): item_is_throwable asked use.s1.340a8; weapon usex.340a8
 *   if#2    kind == 1: weapon / missile rules usex.340a8 use.s1.340a8; scroll rules use.s1.340a8 (kind 0 items)
 *   if#3    item != -1: class rules usex.340a8; no item (-1) usex.340a8 (WI[] ends with -1)
 *   if#4    mage: usex.340a8 (class triples with CLASS_MAGE); not a mage usex.340a8
 *   if#5    mage without fighter, thief, paladin (three operands): restricted usex.340a8; each class present usex.340a8 (every triple of six values)
 *   if#6    mage and thief: usex.340a8; mage only usex.340a8
 *   if#7    limited (no fighter, no paladin): mage + thief lists usex.340a8; fighter / paladin present usex.340a8
 *   if#8    else thief: usex.340a8; neither usex.340a8
 *   if#9    limited (no fighter, paladin, cleric; three operands): thief list usex.340a8; one of them present usex.340a8
 *   if#10   cleric && edged (two operands): denied usex.340a8 (class 10 items with a cleric); cleric with class 0 items usex.340a8; no cleric usex.340a8
 *   if#11   no sky && rear rank && a front member present (sky, member, two statuses): taken use.s1.340a8 (sky 0..2, members 2 / 3, a front status not
 *           0x8000); both front members gone usex.340a8 (so = 1); sky 0xff usex.340a8; front rank use.s1.340a8
 *   if#12   item == -1 (the jump to the scroll rules' deny): use.s1.340a8 (item -1 of the pool, rear rank); an item use.s1.340a8
 *   if#13   one-handed && not throwable (two operands): denied use.s1.340a8; two-handed (grip 2) use.s1.340a8 usex.340a8 (f = 1); throwable use.s1.340a8
 *   if#14   mage scroll range (two operands): use.s1.340a8 usex.340a8 (0xa7, 0xb0, 0xc9); outside use.s1.340a8
 *   if#15   no mage and no thief of level 10 (nine operands): denied usex.340a8 (lv 0: levels 9 / 10 / 1 per slot, lv 1: 10 / 9 / 10); allowed usex.340a8 (each slot's mage, each slot's thief at level 10)
 *   if#16   priest scroll range or the extra priest scroll (three operands): usex.340a8 (0xca, 0xe4, 0x12d); outside usex.340a8 (0xe5, 0x26)
 *   if#17   no cleric and no thief of level 10 (nine operands): denied usex.340a8; allowed usex.340a8
 *   mutate-branches: 48 of 48 killed (CONFIG=reference)
 */
/* branch-review: member_hand_can_attack CODE2 (4.S5)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items.txt
 *   if#1    not a weapon: ask item_is_throwable slot.s1.343e0; weapon slot.s1.343e0 (seeded slots 0..6 over the item pool)
 *   if#2    neither: the spell range test slot.s1.343e0; throwable slot.s1.343e0
 *   if#3    spell item range (two operands): slot.s1.343e0 (0x7e, 0x80, 0x86); below / above slot.s1.343e0 (0x7d, 0x87)
 *   if#4    nothing && empty hand (two operands): fists slot.s1.343e0 (item -1); a non-weapon item slot.s1.343e0; a weapon slot.s1.343e0
 *   if#5    the rear-rank rule written out (sky, member, two status operands): blocked slot.s1.343e0 slot.s2.343e0 (sky 0 / 1 / 0xff, statuses of FLS[]); allowed slot.s1.343e0
 *   if#6    !can_act: slot.s1.343e0; can act slot.s1.343e0
 *   mutate-branches: 11 of 11 killed (CONFIG=reference)
 *   4.G3: g_level_header is a member of g_world_data (gd->level_header; include/c2state.h): no -oa memory node,
 *         other registers and addressing; the text is otherwise as lane 4.S5 left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 11 of 11 killed (CONFIG=modular)
 *   mutate-branches: 7 of 7 killed (CONFIG=modular; run again in lane 4.A1d, when the driver changed: the record on file
 *           was of code older than today's, four jumps more)
 */
/* branch-review: member_hand_usable CODE2 (4.S5)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items.txt.  All cases are the seeded sweeps hand.s1.34478 ..
 *   hand.s6.34478 (12000 calls: classes, levels, status words, cooldowns, both hands from the item pool, the second hand equal to the first
 *   in a fifth of the calls, sky 0xff / 0..2, the front members' statuses); each branch below is decided by the CRC of these lines and the
 *   mutation run (every conditional jump inverted is killed).
 *   if#1    both hands empty (two operands): hand.s1.34478 (inv[15] = inv[14] = -1); one item hand.s1.34478
 *   if#2    rear-rank rule written out, both empty (sky, member, two statuses): blocked hand.s2.34478; allowed hand.s2.34478
 *   if#3    !can_act: hand.s2.34478; can act hand.s2.34478
 *   if#4    two spell items (two operands): hand.s3.34478 (0x7e, 0x80, 0x86 in both hands); one spell item / none hand.s3.34478
 *   if#5    rear-rank rule written out, two spells: blocked hand.s3.34478; allowed hand.s3.34478
 *   if#6    !can_act: hand.s3.34478; can act hand.s3.34478
 *   if#7    status mask 0x7240: hand.s1.34478 (FLS[] 0x40, 0x7240, 0xd040, 0xffff, ...); clear hand.s1.34478
 *   if#8    item0 == -1: hand.s1.34478; an item hand.s1.34478
 *   if#9    rear-rank rule written out (main hand empty): blocked hand.s4.34478; allowed hand.s4.34478
 *   if#10   !can_act: hand.s4.34478; can act hand.s4.34478
 *   if#11   item1 == -1: hand.s1.34478; an item hand.s1.34478
 *   if#12   rear-rank rule written out (off hand empty): blocked hand.s4.34478; allowed hand.s4.34478
 *   if#13   !can_act: hand.s4.34478; can act hand.s4.34478
 *   if#14   item0 a spell item: hand.s5.34478; not hand.s5.34478
 *   if#15   rear-rank rule written out (main-hand spell): blocked hand.s5.34478; allowed hand.s5.34478
 *   if#16   item1 a spell item: hand.s5.34478; not hand.s5.34478
 *   if#17   two weapons (two operands): hand.s1.34478; one weapon / none hand.s1.34478
 *   if#18   equal grips: hand.s6.34478; different hand.s6.34478
 *   if#19   equal grips, two-handed: hand.s6.34478; not hand.s6.34478
 *   if#20   equal grips, item1 two-handed: not taken hand.s6.34478; unreached: taken arm - the grips are equal and item0's is not 2
 *   if#21   fighter / ranger / thief / paladin (four operands): hand.s1.34478; none of them hand.s1.34478
 *   if#22   not two daggers (two operands): hand.s1.34478; two daggers hand.s1.34478 (0x2b, 0x68, 0x9f, 0x102, 0x103 in the pool)
 *   if#23   w1 >= w0: hand.s2.34478; lighter hand.s2.34478
 *   if#24   w0 >= w1: taken hand.s2.34478 (always, once w1 >= w0 failed); unreached: not-taken arm - w1 < w0 implies w0 >= w1
 *   if#25   (other classes) w1 >= w0: hand.s3.34478; lighter hand.s3.34478
 *   if#26   (other classes) w0 >= w1: taken hand.s3.34478; unreached: not-taken arm - implied by w1 < w0
 *   if#27   grip0 > grip1: hand.s4.34478; less hand.s4.34478
 *   if#28   grip0 two-handed: hand.s4.34478; not hand.s4.34478
 *   if#29   grip1 two-handed: not taken hand.s4.34478; unreached: taken arm - grip1 < grip0 <= 2 and grip0 is not 2
 *   if#30   fighter / ranger / thief / paladin (four operands): hand.s4.34478; none hand.s4.34478
 *   if#31   not two daggers: hand.s5.34478; two daggers hand.s5.34478
 *   if#32   w1 >= w0: hand.s5.34478; lighter hand.s5.34478
 *   if#33   (other classes) w1 >= w0: hand.s6.34478; lighter hand.s6.34478
 *   if#34   (other classes) w0 >= w1: taken hand.s6.34478; unreached: not-taken arm - implied by w1 < w0
 *   if#35   grip0 < grip1, grip0 two-handed: taken hand.s1.34478 (grip 2 against grip 3: the fixture draws grips 0..3); not taken hand.s1.34478
 *   if#36   grip1 two-handed: hand.s1.34478; not hand.s1.34478
 *   if#37   fighter / ranger / thief / paladin: hand.s2.34478; none hand.s2.34478
 *   if#38   not two daggers: hand.s2.34478; two daggers hand.s2.34478
 *   if#39   w0 == w1: hand.s3.34478; different hand.s3.34478
 *   if#40   (other classes) w1 >= w0: hand.s4.34478; lighter hand.s4.34478
 *   if#41   (other classes) w0 >= w1: taken hand.s4.34478; unreached: not-taken arm - implied by w1 < w0
 *   if#42   only the main hand a weapon: hand.s5.34478; neither hand.s5.34478
 *   if#43   its grip two-handed: hand.s5.34478; not hand.s5.34478
 *   if#44   only the off hand a weapon: hand.s6.34478; neither hand.s6.34478
 *   if#45   its grip two-handed: hand.s6.34478; not hand.s6.34478
 *   if#46   cooldown hand 0: hand.s1.34478 (1 in 8); none hand.s1.34478
 *   if#47   cooldown hand 1: hand.s1.34478; none hand.s1.34478
 *   if#48   hand == 0: hand.s1.34478; hand 1 hand.s1.34478
 *   if#49   hand == 1: hand.s1.34478; hand 0 hand.s1.34478; unreached: neither 0 nor 1 - B084, `result` unassigned (pinned, not probed: callers pass 0 / 1)
 *   mutate-branches: 89 of 89 killed (CONFIG=reference)
 *   4.G3: g_level_header is a member of g_world_data (gd->level_header; include/c2state.h): no -oa memory node,
 *         other registers and addressing; the text is otherwise as lane 4.S5 left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 86 of 86 killed (CONFIG=modular)
 *   mutate-branches: 62 of 62 killed (CONFIG=modular; run again in lane 4.A1d, when the driver changed: the record on file
 *           was of code older than today's, 24 jumps more)
 */
/* branch-review: story_use_rod_of_rebirth CODE2 (4.S5)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items.txt
 *   loop#1  fixtures 0 .. n_fixtures - 1: exit at the bound door.s7 door.s8 door.s21 (no fixture matches); early exit (return) door.s1 door.s2
 *   if#1    type 0x9b && cell flag 0x40 (two operands): taken door.s1 (fixture 0) door.s2 (fixture 1); type 0x9c door.s2 (fixture 0); 0x9b on a cell without
 *           the flag door.s7
 *   loop#2  monsters 0 .. n_monsters - 1: exit at the bound door.s1 (n_monsters 1 .. 6 in every case)
 *   if#2    type 0x2c: flag bit cleared door.s2 door.s3; other types door.s1
 *   if#3    type 0x29: set door.s2; other door.s1
 *   if#4    type 0x2a: cleared door.s3; other door.s1
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 */

extern int party_member_can_act(int), item_is_weapon(unsigned), member_has_class(int, int), item_is_dagger(int), item_is_hand_spell(unsigned);
extern int item_is_throwable(int), item_thief_may_wield(int), item_mage_may_wield(unsigned), member_can_use_item(int, int, int *), member_hand_can_attack(int, int), member_hand_usable(int, int);
extern void story_use_rod_of_rebirth(void), member_rearm_hand(int, int, int);
extern struct party_member g_party[4];
extern unsigned char g_fixtures[9900], g_monsters[2200], g_portrait_dirty[8];
extern unsigned short g_level_map[16384];

#define NIT 0x150
#define PAD 8
static unsigned char tab_[(NIT + PAD) * 0x41];
#define TAB (tab_ + PAD * 0x41)

/* fakes */
static char flog[600];
void quest_flag_set(int q) { sprintf(flog + strlen(flog), " q%x", q); }
unsigned char party_slot_identified(int a, int b) { sprintf(flog + strlen(flog), " g(%d,%d)", a, b); return (unsigned char)(a * 16 + b + 1); }
void party_set_slot_identified(int a, int b, int c) { sprintf(flog + strlen(flog), " p(%d,%d,%d)", a, b, c); }

static const int POOL[] = { -1, 0, 1, 0x26, 0x27, 0x28, 0x29, 0x2b, 0x2e, 0x2f, 0x30, 0x31, 0x41, 0x57, 0x59, 0x5a, 0x5b, 0x68, 0x7d, 0x7e, 0x80, 0x86, 0x87,
                            0x9f, 0xa6, 0xa7, 0xb0, 0xc9, 0xca, 0xd0, 0xe4, 0xe5, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff, 0x102, 0x103, 0x12c, 0x12d, 0x12e };
#define NPOOL (sizeof POOL / sizeof POOL[0])
static const int FLS[] = { 0, 0x40, 0x200, 0x1000, 0x3fff, 0x4000, 0x7240, 0x8000, 0xd040, 0xffff };
static const int LVS[] = { 0, 1, 9, 10, 11, 20 };
static const int CVS[] = { -1, 0, 1, 2, 3, 4, 5 };

static unsigned long state_crc(void)
{
    unsigned long c = t_crc(0, g_party, sizeof g_party);
    c = t_crc(c, &g_level_header, sizeof g_level_header);
    return t_crc(c, tab_, sizeof tab_);
}
static struct party_member sh_p[4]; static struct level_header sh_h;
static void snap(void) { memcpy(sh_p, g_party, sizeof sh_p); memcpy(&sh_h, &g_level_header, sizeof sh_h); }
static int moved(void) { return memcmp(sh_p, g_party, sizeof sh_p) || memcmp(&sh_h, &g_level_header, sizeof sh_h); }
static unsigned long tab0;
#define TABOK() (t_crc(0, tab_, sizeof tab_) == tab0)
static int pick(void) { return POOL[t_rand_n(NPOOL)]; }

static void fixture(unsigned long seed)
{
    int k, i; struct item_type *it;
    t_seed(seed);
    memset(g_party, 0, sizeof g_party); memset(&g_level_header, 0, sizeof g_level_header);
    for (k = 0; k < (int)sizeof tab_; k++) tab_[k] = (unsigned char)t_rand();
    for (k = -PAD; k < NIT; k++) {                       /* bytes the rules read: class, weight, kind bits */
        it = (struct item_type *)(TAB + k * 0x41);
        it->cls = (unsigned char)(t_rand_n(4) ? t_rand_n(17) : 9 + t_rand_n(7)); it->weight = (unsigned char)t_rand_n(4);
        it->grip = t_rand_n(4);
    }
    P32_SET(g_item_types, (struct item_type *)TAB); tab0 = t_crc(0, tab_, sizeof tab_);
    g_level_header.sky_set = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
    for (i = 0; i < 4; i++) {
        struct party_member *p = &g_party[i];
        p->status = (unsigned short)FLS[t_rand_n(10)];
        for (k = 0; k < 3; k++) { p->cls[k] = (signed char)CVS[t_rand_n(7)]; p->level[k] = (short)LVS[t_rand_n(6)]; }
        for (k = 0; k < 21; k++) p->inv[k] = (short)pick();
        p->hand_cooldown[0] = (int)t_rand_n(3) == 0; p->hand_cooldown[1] = (int)t_rand_n(3) == 0;
    }
}

int main(void)
{
    int k, n, a, b, i, seed, cases, hist[8]; unsigned long c, s0; int kind;
    int ex = 0;
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)   /* lane 4.A1d: the charge table is a member of g_combat_tables in the product, with its
       content; a zero data stub in the reference's and the phase 3 build's run of this test - the same start here */
    { extern unsigned char g_item_charges[]; memset(g_item_charges, 0, 14); }
#endif
    t_stub_counting = 0;
    t_check("sizeof(struct ITEM)", sizeof(struct item_type), 0x41);
    t_check("sizeof(struct PC)", sizeof(struct party_member), 0x248);

    /* 33ee4 / 33f34: exhaustive over the item numbers */
    c = 0; n = 0; for (k = -2; k < 0x240; k++) { a = item_is_dagger(k); c = t_crc_long(c, a); n += a; }
    c = t_crc_long(c, item_is_dagger(0x10000)); c = t_crc_long(c, item_is_dagger(0x7fffffff));
    t_line("special.33ee4 crc=%08lx hits=%d", c, n);
    c = 0; n = 0; for (k = -2; k < 0x240; k++) { a = item_is_hand_spell((unsigned)k); c = t_crc_long(c, a); n += a; }
    t_line("range.33f34 crc=%08lx hits=%d", c, n);
    t_line("range.33f34 edges %d %d %d %d", item_is_hand_spell(0x7d), item_is_hand_spell(0x7e), item_is_hand_spell(0x86), item_is_hand_spell(0x87));
    c = 0; n = 0; for (k = -2; k < 0x240; k++) { a = item_mage_may_wield((unsigned)k); c = t_crc_long(c, a); n += a; }
    t_line("monk.34060 crc=%08lx hits=%d", c, n);

    /* table driven: the item class byte decides; two tables */
    for (seed = 1; seed <= 2; seed++) {
        fixture(seed * 77); s0 = state_crc();
        c = 0; n = 0; for (k = -2; k < NIT; k++) { a = item_is_weapon((unsigned)k); c = t_crc_long(c, a); n += a; }
        t_line("wield.s%d.33e58 crc=%08lx hits=%d", seed, c, n);
        c = 0; n = 0; for (k = -2; k < NIT; k++) { a = item_is_throwable(k); c = t_crc_long(c, a); n += a; }
        t_line("thrown.s%d.33f50 crc=%08lx hits=%d", seed, c, n);
        c = 0; n = 0; for (k = -2; k < NIT; k++) { a = item_thief_may_wield(k); c = t_crc_long(c, a); n += a; }
        t_line("nothrow.s%d.33fc4 crc=%08lx hits=%d", seed, c, n);
        t_check("pure predicates changed nothing", state_crc() == s0, 1);
    }

    /* 33eac: class membership; exhaustive over the class triples and v */
    fixture(5); s0 = state_crc(); c = 0; n = 0;
    for (a = 0; a < 7; a++) for (b = 0; b < 7; b++) for (i = 0; i < 7; i++) for (k = -2; k < 8; k++) {
        g_party[(a + b + i) & 3].cls[0] = (signed char)CVS[a]; g_party[(a + b + i) & 3].cls[1] = (signed char)CVS[b]; g_party[(a + b + i) & 3].cls[2] = (signed char)CVS[i];
        snap(); cases = member_has_class((a + b + i) & 3, k); c = t_crc_long(c, cases); n += cases;
        if (moved()) ex++;
    }
    t_line("class.33eac crc=%08lx hits=%d", c, n);
    t_check("33eac changed nothing", ex, 0);

    /* 33e1c: solo flag x n x the first two members' state words */
    ex = 0; c = 0; n = 0; fixture(6);
    for (a = 0; a < 3; a++) for (b = 0; b < 6; b++) for (i = 0; i < 10; i++) for (k = 0; k < 10; k++) {
        g_level_header.sky_set = (unsigned char)(a == 0 ? 0xff : a == 1 ? 0 : 1); g_party[0].status = (unsigned short)FLS[i]; g_party[1].status = (unsigned short)FLS[k];
        snap(); cases = party_member_can_act(b - 1); c = t_crc_long(c, cases); n += cases; if (moved()) ex++;
    }
    t_line("standing.33e1c crc=%08lx ones=%d of %d", c, n, 3 * 6 * 100);
    t_check("33e1c changed nothing", ex, 0);

    /* (the item table is checked at the end of each group below) */
    /* 340a8: may member p use item it (also the kind it reports); table-driven over the pool, seeded party */
    for (seed = 1; seed <= 3; seed++) {
        fixture(seed * 1001); s0 = state_crc(); c = 0; cases = 0; memset(hist, 0, sizeof hist);
        for (n = 0; n < 1500; n++) {
            int p = t_rand_n(4), it = t_rand_n(3) ? pick() : (int)t_rand_n(NIT);
            struct party_member *pc = &g_party[p];
            for (k = 0; k < 3; k++) { pc->cls[k] = (signed char)CVS[t_rand_n(7)]; pc->level[k] = (short)LVS[t_rand_n(6)]; }
            pc->status = (unsigned short)FLS[t_rand_n(10)]; g_level_header.sky_set = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
            kind = 0x5a5a; snap(); a = member_can_use_item(p, it, &kind);
            if (moved()) ex++;
            c = t_crc_long(t_crc_long(c, a), kind); hist[(a ? 1 : 0) + 2 * (kind == 1 ? 1 : kind == 0 ? 0 : 2)]++; if (a != 0 && a != 1) hist[6]++;
        }
        if (!TABOK()) ex++;
        t_line("use.s%d.340a8 crc=%08lx ok0k0=%d ok1k0=%d ok0k1=%d ok1k1=%d other_kind=%d other_ok=%d", seed, c, hist[0], hist[1], hist[2], hist[3], hist[4] + hist[5], hist[6]);
    }
    t_check("340a8 changed nothing (except the state it is given)", ex, 0);


    /* 340a8 structured: every class triple (6 values) x the items of each rule x solo flag x the table's class / kind
       bits of the item (class 10 / 0; kind bits 2 / 0) for a member of the pair that decides the solo rule */
    {
        static const int WI[] = { 0x26, 0x2e, 0x30, 0x31, 0x5b, 0x7e, 0x86, 0xa6, 0xa7, 0xc9, 0xca, 0xe4, 0xe5, 0x12d, -1 };
        static const int CV6[] = { -1, 0, 1, 3, 4, 5 };
        int x, y, z, w, t, f, so, lv, r, kk; unsigned long cc = 0; int h0 = 0, h1 = 0;
        fixture(999); g_party[0].status = 0; g_party[1].status = 0x8000; ex = 0;
        for (x = 0; x < 6; x++) for (y = 0; y < 6; y++) for (z = 0; z < 6; z++) for (w = 0; w < (int)(sizeof WI / sizeof WI[0]); w++)
            for (t = 0; t < 2; t++) for (f = 0; f < 2; f++) for (so = 0; so < 2; so++) for (lv = 0; lv < 2; lv++) {
                struct item_type *it = (struct item_type *)(TAB + (WI[w] < 0 ? -1 : WI[w]) * 0x41); int pp = (so == 0) ? 0 : 2;
                it->cls = (unsigned char)(t ? 10 : 0); it->grip = f ? 2 : 0; g_level_header.sky_set = (unsigned char)(so == 0 ? 0xff : 0);
                if (so) { g_party[0].status = 0x8000; g_party[1].status = 0x8000; } else { g_party[0].status = 0; g_party[1].status = 0x8000; }
                g_party[pp].cls[0] = (signed char)CV6[x]; g_party[pp].cls[1] = (signed char)CV6[y]; g_party[pp].cls[2] = (signed char)CV6[z];
                g_party[pp].level[0] = (short)(lv ? 10 : 9); g_party[pp].level[1] = (short)(lv ? 9 : 10); g_party[pp].level[2] = (short)(lv ? 10 : 1);
                if (so == 0 && pp == 0) { g_level_header.sky_set = 0xff; pp = 2; g_party[2] = g_party[0]; }
                kk = 0x5a; snap(); r = member_can_use_item(pp, WI[w], &kk); if (moved()) ex++;
                cc = t_crc_long(t_crc_long(cc, r), kk); if (r) h1++; else h0++;
            }
        t_line("usex.340a8 crc=%08lx ok0=%d ok1=%d", cc, h0, h1);
        t_check("340a8 structured changed nothing", ex, 0);
    }

    /* 343e0: may member i change the item in equipment slot k */
    for (seed = 1; seed <= 2; seed++) {
        fixture(seed * 313); c = 0; memset(hist, 0, sizeof hist);
        for (n = 0; n < 800; n++) {
            int p = t_rand_n(4), sl = t_rand_n(7);
            g_party[0].status = (unsigned short)FLS[t_rand_n(10)]; g_party[1].status = (unsigned short)FLS[t_rand_n(10)];
            g_level_header.sky_set = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
            *(short *)((char *)&g_party[p] + 0x5c + sl * 2) = (short)pick();
            snap(); a = member_hand_can_attack(p, sl); if (moved()) ex++;
            c = t_crc_long(c, a); hist[a & 7]++;
        }
        if (!TABOK()) ex++;
        t_line("slot.s%d.343e0 crc=%08lx zero=%d one=%d other=%d", seed, c, hist[0], hist[1], 800 - hist[0] - hist[1]);
    }
    t_check("343e0 changed nothing", ex, 0);

    /* 34478: may the member use the hand (0 left, 1 right); the pair of items in the hands is the interesting input */
    for (seed = 1; seed <= 6; seed++) {
        fixture(seed * 4001); c = 0; memset(hist, 0, sizeof hist);
        for (n = 0; n < 2000; n++) {
            int p = t_rand_n(4), h = t_rand_n(2);
            struct party_member *pc = &g_party[p];
            for (k = 0; k < 3; k++) { pc->cls[k] = (signed char)CVS[t_rand_n(7)]; pc->level[k] = (short)LVS[t_rand_n(6)]; }
            pc->status = (unsigned short)(t_rand_n(3) ? 0 : FLS[t_rand_n(10)]); pc->hand_cooldown[0] = t_rand_n(8) == 0; pc->hand_cooldown[1] = t_rand_n(8) == 0;
            pc->inv[14] = (short)pick(); pc->inv[15] = t_rand_n(5) == 0 ? pc->inv[14] : (short)pick();
            g_party[0].status = (unsigned short)FLS[t_rand_n(10)]; g_party[1].status = (unsigned short)FLS[t_rand_n(10)];
            g_level_header.sky_set = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
            snap(); a = member_hand_usable(p, h); if (moved()) ex++;
            c = t_crc_long(c, a); hist[a & 7]++;
        }
        if (!TABOK()) ex++;
        t_line("hand.s%d.34478 crc=%08lx zero=%d one=%d other=%d", seed, c, hist[0], hist[1], 2000 - hist[0] - hist[1]);
    }
    t_check("34478 changed nothing", ex, 0);
    /* hand other than 0 / 1: the result variable is not set (kept as found: the return value is whatever the register held) */

    /* 356c4: remove the 0x9b door whose cell flag is set, update the entities */
    for (seed = 1; seed <= 24; seed++) {
        unsigned char ids[] = { 0x29, 0x2a, 0x2c, 0x2b, 0x10 }; unsigned long dcrc, ecrc, mcrc, hcrc, pcrc;
        t_seed(seed * 91); memset(g_fixtures, 0, sizeof g_fixtures); memset(g_monsters, 0, sizeof g_monsters); memset(g_level_map, 0, 2 * 64);
        memset(g_party, 0x33, sizeof g_party); memset(&g_level_header, 0, sizeof g_level_header);
        g_level_header.n_fixtures = (short)(1 + seed % 7); g_level_header.n_monsters = (short)(seed % 6 + 1); g_level_header.width = 8;
        for (k = 0; k < 7; k++) {
            *(unsigned short *)(g_fixtures + k * 0x16 + 14) = (unsigned short)(t_rand_n(3) ? 0x9b : 0x9c);
            *(unsigned short *)(g_fixtures + k * 0x16 + 12) = (unsigned short)t_rand_n(32); g_fixtures[k * 0x16 + 3] = (unsigned char)(k + 1);
        }
        for (k = 0; k < 32; k++) { int seen;  /* lane 5.E: the seen bit drawn before the word, as the original compiler does */
            *(unsigned short *)((char *)g_level_map + k * 2) = (unsigned short)(t_rand_n(3) ? (seen = t_rand_n(3) ? 0x40 : 0, (t_rand() & 0xffff) | seen) : 0); }
        for (k = 0; k < 6; k++) { *(int *)(g_monsters + k * 0x16 + 11) = (int)(t_rand() & 0xffffff); *(unsigned short *)(g_monsters + k * 0x16 + 14) = ids[(k + seed) % 5]; }
        pcrc = t_crc(0, g_party, sizeof g_party);
        flog[0] = 0; dcrc = t_crc(0, g_fixtures, 7 * 0x16); ecrc = t_crc(0, g_monsters, 6 * 0x16); mcrc = t_crc(0, g_level_map, 64);
        hcrc = t_crc(0, &g_level_header, sizeof g_level_header);
        story_use_rod_of_rebirth();
        t_line("door.s%d ndoor=%d nent=%d kinds=%04x,%04x,%04x,%04x,%04x,%04x,%04x dir=%03x,%03x,%03x,%03x,%03x,%03x ent=%08x,%08x,%08x,%08x,%08x,%08x doors=%s ents=%s cells=%s hdr=%s party=%s flog=%s dcrc=%08lx ecrc=%08lx", seed, g_level_header.n_fixtures, g_level_header.n_monsters,
               *(unsigned short *)(g_fixtures + 14), *(unsigned short *)(g_fixtures + 14 + 0x16), *(unsigned short *)(g_fixtures + 14 + 0x2c), *(unsigned short *)(g_fixtures + 14 + 0x42), *(unsigned short *)(g_fixtures + 14 + 0x58), *(unsigned short *)(g_fixtures + 14 + 0x6e), *(unsigned short *)(g_fixtures + 14 + 0x84),
               g_fixtures[3], g_fixtures[3 + 0x16], g_fixtures[3 + 0x2c], g_fixtures[3 + 0x42], g_fixtures[3 + 0x58], g_fixtures[3 + 0x6e],
               *(int *)(g_monsters + 11), *(int *)(g_monsters + 11 + 0x16), *(int *)(g_monsters + 11 + 0x2c), *(int *)(g_monsters + 11 + 0x42), *(int *)(g_monsters + 11 + 0x58), *(int *)(g_monsters + 11 + 0x6e),
               dcrc == t_crc(0, g_fixtures, 7 * 0x16) ? "same" : "CHANGED", ecrc == t_crc(0, g_monsters, 6 * 0x16) ? "same" : "CHANGED", mcrc == t_crc(0, g_level_map, 64) ? "same" : "CHANGED",
               hcrc == t_crc(0, &g_level_header, sizeof g_level_header) ? "same" : "CHANGED", pcrc == t_crc(0, g_party, sizeof g_party) ? "same" : "CHANGED", flog[0] ? flog : "-",
               t_crc(0, g_fixtures, 7 * 0x16), t_crc(0, g_monsters, 6 * 0x16));
    }

    /* 35cac: move an item from the pack (slots 0..11) into equipment slot */
    for (seed = 1; seed <= 10; seed++) {
        int who = seed & 3, slot = seed % 7, item = (seed & 1) ? 50 + seed : -5; unsigned long before, after; struct party_member *pc = &g_party[who]; unsigned char dirty0;
        fixture(seed * 17); for (k = 0; k < 21; k++) pc->inv[k] = (short)(100 + k);
        if (seed <= 8) pc->inv[seed % 12] = (short)item;
        if (seed == 9) { pc->inv[3] = 77; pc->inv[9] = 77; item = 77; }
        if (seed == 10) item = 120;                          /* item in the equipment area only: not found */
        memset(g_portrait_dirty, 0, 8); flog[0] = 0; before = state_crc(); dirty0 = g_portrait_dirty[who];
        member_rearm_hand(who, slot, item); after = state_crc();
        t_line("equip.s%d who=%d slot=%d item=%d inv=%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d eq=%d dirty=%d>%d%s state=%s", seed, who, slot, item, pc->inv[0], pc->inv[1], pc->inv[2], pc->inv[3], pc->inv[4], pc->inv[5],
               pc->inv[6], pc->inv[7], pc->inv[8], pc->inv[9], pc->inv[10], pc->inv[11], pc->inv[14 + slot], dirty0, g_portrait_dirty[who], flog, before == after ? "same" : "CHANGED");
    }
    return t_done();
}
