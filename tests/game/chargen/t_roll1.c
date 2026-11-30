/* Class 2 unit test with a state fixture (docs/REFACTOR.md, section 5.5 "State fixtures"): the character roll of
   CODE.1, chargen_roll_character (experience and levels chargen_set_start_levels, age chargen_roll_age, abilities chargen_roll_abilities, chargen_roll_hit_points,
   racial limits / class minimums / hit points chargen_apply_limits), from the unmodified object build/CODE1/cc/M10010.OBJ
   with generated stubs.
   Fixture: the module's own globals, set by name - the current slot g_chargen_slot and the four character records
   g_chargen_party (the bytes of the file CHARS); the module's whole uninitialised data (t_region "m10010.bss") is
   filled with a marker first; the rule tables are the module's initialised data (linked with the object).  rand
   is pinned with srand per case.
   Result per case: abilities and hit points in clear, a CRC of the rolled record, and the property "nothing else
   changed": the CRC of the module's uninitialised data without the record (and without the two work variables
   the first run of the prototype found) is the same before and after the call. */
/* branch-review: chargen_set_start_levels CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/roll1.txt
 *   if#1    cls[1] != -1: taken roll.r0.c6.s1 roll.r0.c8.s1; not taken roll.r0.c0.s1
 *   if#2    cls[2] != -1: taken roll.r0.c8.s1; not taken roll.r0.c6.s1
 *   loop#1  k < class_count: exit at the bound roll.r0.c0.s1 (1 class) roll.r0.c6.s1 (2) roll.r0.c8.s1 (3); no early exit
 *   loop#2  level < CLASS_LEVEL_COUNT: early exit (the break of if#3) in every case, roll.r0.c0.s1;
 *           unreached: the exit at the bound - the share of STARTING_XP stays below the 20th threshold of every class
 *   if#3    share / 1000 < threshold: taken (break) roll.r0.c0.s1 at level 6; not taken roll.r0.c0.s1 for levels 0..5
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   4.G1: g_chargen_party, g_chargen_slot now members of the CODE.1 state object (include/c1state.h: cg->party,
 *          cg->slot); the code is the same but for the relocations (gate b with the state map), the branches are those
 *          above
 *   mutate-branches: 6 of 6 killed (CONFIG=modular, the code before 4.G1)
 */
/* branch-review: chargen_roll_age CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/roll1.txt
 *   none:   straight-line code (age = base + dice of the race row) - every roll.* case, e.g. roll.r0.c0.s1 roll.r5.c0.s1
 *   mutate-branches: 0 of 0 killed (CONFIG=reference; no conditional jump)
 *   4.G1: g_chargen_party, g_chargen_slot now members of the CODE.1 state object (include/c1state.h: cg->party,
 *          cg->slot); the code is the same but for the relocations (gate b with the state map), the branches are those
 *          above
 *   mutate-branches: 0 of 0 killed (CONFIG=modular, the code before 4.G1)
 *   4.A1d: the age table is cgr->age[race] (struct age_roll: base, dice, sides; include/c1state.h), where the original
 *          image names the first record's three bytes g_age_base, g_age_dice_count, g_age_dice_sides and the function
 *          indexed each by race * 3: the record's address is computed once and its three bytes are read through it;
 *          straight-line code as above, the same cases (rule 2a)
 *   mutate-branches: 0 of 0 killed (CONFIG=modular, rule 2a: the code as lane 4.G1 left it, before the 4.A1d change)
 */
/* branch-review: chargen_roll_abilities CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/roll1.txt
 *   loop#1  k < 6: exit at the bound in every case roll.r0.c0.s1; no early exit
 *   if#1    str >= 18 roll.r0.c0.s2 (not: roll.r0.c0.s1) && race != halfling roll.r0.c0.s2 (halfling: roll.r2.c0.s1) &&
 *           (cls[0] paladin roll.r5.c7.s1 || cls[0] ranger roll.r0.c2.s2 || cls[0] fighter roll.r0.c0.s2 || cls[1] fighter
 *           || cls[2] fighter; none of the five: roll.r3.c4.s1): percentile rolled roll.r0.c0.s2; not roll.r3.c4.s1;
 *           unreached: cls[1] / cls[2] fighter true - the caller (chargen_roll_character from chargen_step_review, after
 *           chargen_step_class's chargen_order_classes) never has the fighter in a later slot (fighter pairs are put fighter
 *           first, triples fighter / mage / x)
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 *   4.G1: g_chargen_party, g_chargen_slot now members of the CODE.1 state object (include/c1state.h: cg->party,
 *          cg->slot); the code is the same but for the relocations (gate b with the state map), the branches are those
 *          above
 *   mutate-branches: 8 of 8 killed (CONFIG=modular, the code before 4.G1)
 */
/* branch-review: chargen_roll_hit_points CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/roll1.txt
 *   if#1    cls[1] != -1: taken roll.r0.c6.s1; not taken roll.r0.c0.s1
 *   if#2    cls[2] != -1: taken roll.r0.c8.s1; not taken roll.r0.c6.s1
 *   loop#1  k < class_count: exit at the bound roll.r0.c0.s1 (1 class) roll.r0.c8.s1 (3); no early exit
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 *   4.G1: g_chargen_party, g_chargen_slot now members of the CODE.1 state object (include/c1state.h: cg->party,
 *          cg->slot); the code is the same but for the relocations (gate b with the state map), the branches are those
 *          above
 *   mutate-branches: 3 of 3 killed (CONFIG=modular, the code before 4.G1)
 */
/* branch-review: chargen_apply_limits CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/roll1.txt
 *   loop#1  k < 6 (racial limits): exit at the bound in every case roll.r0.c0.s1; no early exit
 *   if#1    score < race minimum + adjustment: raised roll.r2.c1.s1 roll.r4.c2.s1; not roll.r0.c0.s1
 *   if#2    score > race maximum + adjustment: lowered roll.r0.c0.s2 roll.r0.c4.s1; not roll.r0.c0.s1
 *   if#3    str == 18 limits.str18 (not: roll.r0.c0.s1) && percentile == 0 limits.str18 (not: limits.pct150 roll.r0.c0.s2):
 *           percentile set to 1 limits.str18 limits.str18.mage roll.r3.c4.s1; not roll.r0.c0.s1
 *   if#4    str < 18 roll.r0.c0.s1 || not fighter-type (cls[0] paladin roll.r5.c7.s1, cls[0] ranger roll.r0.c2.s2, cls[1]
 *           ranger limits.ranger2, cls[2] ranger, cls[0] fighter roll.r0.c0.s2 limits.str18, cls[1] fighter, cls[2] fighter;
 *           none: limits.str18.mage roll.r3.c4.s1): percentile cleared roll.r0.c0.s1 limits.str18.mage; kept limits.str18
 *           limits.ranger2 roll.r0.c0.s2; unreached: cls[2] ranger, cls[1] / cls[2] fighter true - the callers (the roll
 *           after chargen_step_class's chargen_order_classes, chargen_stat_adjust on the same record) never have them
 *           (ranger only with a cleric first, fighter pairs fighter first, triples fighter / mage / thief or cleric)
 *   loop#2  k < 6 (class minimums): exit at the bound in every case roll.r0.c0.s1; no early exit
 *   loop#3  j < 3: exit at the bound in every case roll.r0.c0.s1; no early exit
 *   if#5    cls[j] != -1 (not: roll.r0.c0.s1 j = 1) && score < class minimum (not: roll.r0.c0.s2): raised roll.r0.c0.s1
 *           roll.r0.c7.s1; not roll.r0.c0.s2
 *   if#6    cls[1] != -1: taken roll.r0.c6.s1; not taken roll.r0.c0.s1
 *   if#7    cls[2] != -1: taken roll.r0.c8.s1; not taken roll.r0.c6.s1
 *   loop#4  k < class_count (hit point sum): exit at the bound roll.r0.c0.s1 roll.r0.c8.s1; no early exit
 *   loop#5  j < level[k]: exit at the bound roll.r0.c0.s1; zero passes limits.hp0
 *   if#8    die < 1: unreached - g_class_hit_die of the six classes is 10, 10, 10, 8, 4, 6; not taken roll.r0.c0.s1
 *   if#9    level[k] < g_hp_min: taken roll.r0.c0.s1; not taken roll.r0.c6.s1 (equal levels)
 *   loop#6  k < class_count (highest level): exit at the bound roll.r0.c0.s1 roll.r0.c8.s1; no early exit
 *   if#10   level[k] > max_level: taken roll.r0.c0.s1; not taken roll.r0.c6.s1
 *   if#11   cls[1] == ranger: taken limits.ranger2; not taken roll.r0.c0.s1
 *   if#12   constitution bonus < 0: cleared limits.con3 limits.con3.cleric; not roll.r0.c0.s1
 *   if#13   g_hp_max < g_hp_min: not taken roll.r0.c0.s1; unreached: taken - the average of die x level (dice of 4 and
 *           more) is never below the lowest level, and both get the same bonus
 *   if#14   hp_max < g_hp_min: raised roll.r1.c4.s2 roll.r3.c8.s2; not roll.r0.c0.s1
 *   if#15   hp_max > g_hp_max: lowered limits.hp1000; not roll.r0.c0.s1
 *   if#16   hp_max == 0: set to 1 limits.hp0; not roll.r0.c0.s1
 *   if#17   percentile > 100: capped limits.pct150; not roll.r0.c0.s2
 *   mutate-branches: 34 of 34 killed (CONFIG=reference)
 *   cases added: limits.* (4.S14)
 *   4.G1: g_hp_max, g_hp_min, g_chargen_party, g_chargen_slot now members of the CODE.1 state object
 *          (include/c1state.h: cg->hp_max, cg->hp_min, cg->party, cg->slot); the code is the same but for the
 *          relocations (gate b with the state map), the branches are those above
 *   mutate-branches: 34 of 34 killed (CONFIG=modular, the code before 4.G1)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* covers: chargen_roll_character chargen_set_start_levels chargen_roll_age chargen_roll_abilities chargen_roll_hit_points chargen_apply_limits dice_roll */
extern void chargen_roll_character(void), chargen_apply_limits(void);
extern int g_chargen_slot;                    /* current character slot */
extern struct party_member g_chargen_party[4];           /* the character records */
extern int g_hp_max, g_hp_min;      /* chargen_apply_limits leaves its hit point sum and lowest level here */
static const signed char CLS[][3] = { {0,-1,-1}, {1,-1,-1}, {2,-1,-1}, {3,-1,-1}, {4,-1,-1}, {5,-1,-1}, {0,3,-1}, {1,4,-1}, {0,3,4} };

int main(void)
{
    int slot, race, c, seed, k, changed = 0, w1, w2; unsigned long before, after; struct party_member *p; unsigned char *lo, *hi;
    t_span ex[3];
    t_check("sizeof(struct PC)", sizeof(struct party_member), 0x248);
    t_check("region m10010.bss known", t_region("m10010.bss", &lo, &hi), 1);
    for (race = 0; race < 6; race++) for (c = 0; c < 9; c++) for (seed = 1; seed <= 2; seed++) {
        slot = (race + c + seed) & 3; p = &g_chargen_party[slot];
        ex[0].p = p; ex[0].n = sizeof *p; ex[1].p = &g_hp_max; ex[1].n = 4; ex[2].p = &g_hp_min; ex[2].n = 4;
        t_fill(lo, hi, 0x5a);
        memset(p, 0, sizeof *p);
        p->race = race; p->sex = seed & 1; memcpy(p->cls, CLS[c], 3); strcpy(p->name, "TEST");
        g_chargen_slot = slot; srand(seed * 1000 + race * 16 + c); before = t_crc_except(lo, hi, ex, 3);
        chargen_roll_character();
        w1 = g_hp_max; w2 = g_hp_min;
        after = t_crc_except(lo, hi, ex, 3); if (before != after) changed++;
        printf("roll.r%d.c%d.s%d slot=%d ab=", race, c, seed, slot); for (k = 0; k < 12; k++) printf("%02x", ((unsigned char *)p->ability)[1 + k]);
        t_line(" str=%d hp=%d/%d lvl=%d,%d,%d xp=%d,%d,%d age=%u work=%d,%d crc=%08lx rest=%s", p->ability[0][0], p->hp, p->hp_max, p->level[0], p->level[1], p->level[2],
               p->xp[0], p->xp[1], p->xp[2], *(unsigned short *)&p->age, w1, w2, t_crc(0, p, sizeof *p), before == after ? "same" : "CHANGED");
    }
    /* chargen_apply_limits on its own, records the rolls do not produce (phase 4 lane 4.S14): the class minimum or a stat
       edit leaves strength 18 without a percentile, a percentile above 100, a ranger as second class (cleric / ranger),
       a constitution with a negative bonus, hit points above the maximum, a member without levels and hit points */
    {
        static const struct { const char *nm; signed char race, c0, c1, c2; unsigned char str, pct, con; short lv0, lv1, hp_max; } L[] = {
            { "str18", 0, 0, -1, -1, 18, 0, 12, 5, 0, 30 },   { "str18.mage", 0, 4, -1, -1, 18, 0, 12, 5, 0, 12 },
            { "pct150", 0, 0, -1, -1, 18, 150, 12, 5, 0, 30 }, { "ranger2", 0, 3, 2, -1, 18, 40, 12, 5, 5, 20 },
            { "con3", 0, 0, -1, -1, 12, 0, 3, 5, 0, 20 },      { "con3.cleric", 0, 3, -1, -1, 12, 0, 3, 5, 0, 20 },
            { "hp1000", 0, 0, -1, -1, 12, 0, 12, 5, 0, 1000 }, { "hp0", 0, 0, -1, -1, 12, 0, 12, 0, 0, 0 }
        };
        int i;
        for (i = 0; i < (int)(sizeof L / sizeof L[0]); i++) {
            slot = i & 3; p = &g_chargen_party[slot];
            ex[0].p = p; ex[0].n = sizeof *p; ex[1].p = &g_hp_max; ex[1].n = 4; ex[2].p = &g_hp_min; ex[2].n = 4;
            t_fill(lo, hi, 0x5a);
            memset(p, 0, sizeof *p);
            p->race = L[i].race; p->cls[0] = L[i].c0; p->cls[1] = L[i].c1; p->cls[2] = L[i].c2; strcpy(p->name, "TEST");
            for (k = 0; k < 6; k++) p->ability[k][0] = 12;
            p->ability[0][0] = L[i].str; p->ability[6][0] = L[i].pct; p->ability[2][0] = L[i].con;
            p->level[0] = L[i].lv0; p->level[1] = L[i].lv1; p->hp_max = L[i].hp_max;
            g_chargen_slot = slot; before = t_crc_except(lo, hi, ex, 3);
            chargen_apply_limits();
            w1 = g_hp_max; w2 = g_hp_min;
            after = t_crc_except(lo, hi, ex, 3); if (before != after) changed++;
            printf("limits.%s slot=%d ab=", L[i].nm, slot); for (k = 0; k < 14; k++) printf("%02x", ((unsigned char *)p->ability)[k]);
            t_line(" hp=%d ac=%d work=%d,%d crc=%08lx rest=%s", p->hp_max, p->ac_base, w1, w2, t_crc(0, p, sizeof *p), before == after ? "same" : "CHANGED");
        }
    }
    t_check("cases that changed data outside the record", changed, 0);
    return t_done();
}
