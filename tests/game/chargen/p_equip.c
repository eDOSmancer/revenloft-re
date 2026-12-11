/* PART of the test chgen1 (tests/unit/t_chgen1.c calls part_equip; the manifest links the parts as test-side files).
   Class 1 / 2 unit test, CODE.1 (Watcom 9.5b): starting equipment of m15d90 with the character records of m10010
   (both unmodified objects of the build, generated stubs for the rest).
     chargen_class_combo(p)  class combination index (0..14) of character p from its three classes
     chargen_assign_start_equipment()   fills the item slots inv[0..17] of characters 0 and 1 from the module's table g_start_equipment[index][race];
                      when both have the same index and race, the second one loses every item whose record (a seeded fake
                      item block behind g_chargen_item_types, 0x41 bytes per item, flag at +0x2f) is flagged 1
   Fixture: records g_chargen_party (set per case), item block pointer g_chargen_item_types.  chargen_class_combo leaves its result variable
   unassigned for class pairs outside its table (e.g. 0,1): those are not probed.  "Nothing else changed": the whole
   uninitialised data of m10010 outside the records of characters 0 and 1 is checked with t_crc_except. */
/* branch-review: chargen_class_combo CODE1 (4.0)
 *   source: src/game/chargen/equipment.c at phase3; case ids of tests/expected/code1/chgen1.txt
 *   if#1   C1 == NONE: taken index.0,-1,-1 index.5,-1,-1; not taken index.0,5,-1
 *   if#2   else C2 == NONE: taken index.0,5,-1; not taken (three classes) index.0,3,4
 *   if#3   C0 == FIGHTER: taken index.0,5,-1 index.0,3,-1 index.0,4,-1; not taken index.5,0,-1
 *   if#4   C1 == THIEF: taken index.0,5,-1; not taken index.0,3,-1
 *   if#5   C1 == CLERIC: taken index.0,3,-1; not taken index.0,5,-1
 *   if#6   C1 == MAGE: taken index.0,4,-1; not taken index.0,3,-1
 *   if#7   C0 == THIEF: taken index.5,0,-1 index.5,3,-1 index.5,4,-1; not taken index.2,0,-1
 *   if#8   C1 == FIGHTER: taken index.5,0,-1; not taken index.5,3,-1
 *   if#9   C1 == CLERIC: taken index.5,3,-1; not taken index.5,4,-1
 *   if#10  C1 == MAGE: taken index.5,4,-1; not taken index.5,0,-1
 *   if#11  C0 == RANGER (any partner): taken index.2,0,-1 index.2,3,-1 index.2,5,-1; not taken index.3,0,-1
 *   if#12  C0 == CLERIC: taken index.3,0,-1 index.3,5,-1 index.3,4,-1 index.3,2,-1; not taken index.4,0,-1
 *   if#13  C1 == FIGHTER: taken index.3,0,-1; not taken index.3,5,-1
 *   if#14  C1 == THIEF: taken index.3,5,-1; not taken index.3,4,-1
 *   if#15  C1 == MAGE: taken index.3,4,-1; not taken index.3,2,-1
 *   if#16  C1 == RANGER: taken index.3,2,-1; not taken index.3,0,-1
 *   if#17  C0 == MAGE: taken index.4,0,-1 index.4,3,-1 index.4,5,-1; not taken index.0,5,-1
 *   if#18  C1 == FIGHTER: taken index.4,0,-1; not taken index.4,3,-1
 *   if#19  C1 == CLERIC: taken index.4,3,-1; not taken index.4,5,-1
 *   if#20  C1 == THIEF: taken index.4,5,-1; not taken index.4,0,-1
 *   if#21  else C0 / C1 / C2 == THIEF: C0 triple.5,0,3; C1 triple.0,5,3; C2 triple.0,3,5 index.0,4,5; none triple.3,4,0 index.0,3,4
 *   unsupported pairs (e.g. FIGHTER + PALADIN, or C0 = PALADIN with a partner): the result is unassigned in the original
 *     (the caller's BL; B011, B220) - not probed, inputs outside the function's domain; the rewrite keeps it unassigned
 *   mutate-branches: 23 of 23 killed (CONFIG=reference)
 *   cases added: triple.* (4.0)
 *   4.G1: g_chargen_party now a member of the CODE.1 state object (include/c1state.h: cg->party); the code is the same
 *          but for the relocations (gate b with the state map), the branches are those above
 *   mutate-branches: 23 of 23 killed (CONFIG=modular, the code before 4.G1)
 */
/* branch-review: chargen_assign_start_equipment CODE1 (4.0)
 *   loop#1 member 0..1: both members filled in every equip.set* case; exit after member 1: equip.set0
 *   loop#2 slot 0..9 of the pack: equip.set0.race0 (ten pack slots written, the rest kept 32382)
 *   if#1   same combo and race (two operands): equal equip.dup0 equip.dup5; combo differs equip.set1.race0; race differs equip.set0.race5
 *   loop#3 i 0..9 of member 1 under the rule: equip.dup0
 *   if#2   item of slot i is a container: removed / kept equip.dup0 equip.dup10 (seeded fake item block, flag +0x2f)
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   4.G1: g_chargen_item_types, g_chargen_party now members of the CODE.1 state object (include/c1state.h:
 *          cg->item_types, cg->party); the code is the same but for the relocations (gate b with the state map), the
 *          branches are those above
 *   mutate-branches: 6 of 6 killed (CONFIG=modular, the code before 4.G1)
 */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
extern int chargen_class_combo(int p);
extern void chargen_assign_start_equipment(void);
extern struct party_member g_chargen_party[4];
extern P32T(uchar) g_chargen_item_types;
static const signed char SET[][3] = {
    {0,-1,-1}, {1,-1,-1}, {2,-1,-1}, {3,-1,-1}, {4,-1,-1}, {5,-1,-1},
    {0,5,-1}, {0,3,-1}, {0,4,-1}, {5,0,-1}, {5,3,-1}, {5,4,-1}, {2,0,-1}, {2,3,-1}, {2,5,-1},
    {3,0,-1}, {3,5,-1}, {3,4,-1}, {3,2,-1}, {4,0,-1}, {4,3,-1}, {4,5,-1},
    {0,3,4}, {0,4,5}, {1,2,3}, {2,1,0}
};
#define NSET (sizeof SET / sizeof SET[0])
static const signed char TRI[][3] = { {5,0,3}, {0,5,3}, {0,3,5}, {3,4,0} };
#define NTRI (sizeof TRI / sizeof TRI[0])
static unsigned char block[0x41 * 0x150 + 0x41];

int part_equip(void)
{
    int a, b, race0, race1, k, m, changed = 0; unsigned char *lo, *hi; t_span ex[1]; unsigned long before, after, crc, lines = 0;
    t_check("region m10010.bss known", t_region("m10010.bss", &lo, &hi), 1);
    ex[0].p = g_chargen_party; ex[0].n = 2 * sizeof(struct party_member);

    for (a = 0; a < (int)NSET; a++) {
        t_fill(lo, hi, 0x5a);
        for (k = 0; k < 4; k++) memcpy(g_chargen_party[k].cls, SET[(a + k) % NSET], 3);
        t_line("index.%d,%d,%d p0=%d p1=%d p2=%d p3=%d", SET[a][0], SET[a][1], SET[a][2], chargen_class_combo(0), chargen_class_combo(1), chargen_class_combo(2), chargen_class_combo(3));
    }
    /* phase 4 branch review (4.0): the three operands of the triple test, each the first that is the thief */
    for (a = 0; a < (int)NTRI; a++) {
        t_fill(lo, hi, 0x5a);
        for (k = 0; k < 4; k++) memcpy(g_chargen_party[k].cls, TRI[a], 3);
        t_line("triple.%d,%d,%d p0=%d p3=%d", TRI[a][0], TRI[a][1], TRI[a][2], chargen_class_combo(0), chargen_class_combo(3));
    }

    t_seed(99);
    for (k = 0; k < (int)sizeof block; k++) block[k] = t_rand_n(3);          /* flag byte +0x2f is 1 for a third of the items */
    P32_SET(g_chargen_item_types, block + 0x41);
    for (a = 0; a < (int)NSET; a++) {
        crc = 0;
        for (b = 0; b < (int)NSET; b++) for (race0 = 0; race0 < 6; race0 += (b == a ? 1 : 5)) for (race1 = 0; race1 < 6; race1 += (race0 == 0 || b != a) ? 5 : 100) {
            t_fill(lo, hi, 0x5a);
            memcpy(g_chargen_party[0].cls, SET[a], 3); memcpy(g_chargen_party[1].cls, SET[b], 3);
            g_chargen_party[0].race = race0; g_chargen_party[1].race = race1;
            for (m = 0; m < 21; m++) { g_chargen_party[0].inv[m] = 0x7e7e; g_chargen_party[1].inv[m] = 0x7e7e; }
            P32_SET(g_chargen_item_types, block + 0x41);
            before = t_crc_except(lo, hi, ex, 1);
            chargen_assign_start_equipment();
            after = t_crc_except(lo, hi, ex, 1); if (before != after) changed++;
            crc = t_crc(crc, g_chargen_party[0].inv, 42); crc = t_crc(crc, g_chargen_party[1].inv, 42); lines++;
        }
        t_line("equip.set%d crc=%08lx", a, crc);
    }
    t_line("equip.cases=%lu", lines);
    /* every row of the table for one race, as plain values, first character */
    for (a = 0; a < (int)NSET; a++) {
        for (race0 = 0; race0 < 6; race0 += 5) {
            memcpy(g_chargen_party[0].cls, SET[a], 3); memcpy(g_chargen_party[1].cls, SET[(a + 7) % NSET], 3);
            g_chargen_party[0].race = race0; g_chargen_party[1].race = (race0 + 1) % 6;
            for (m = 0; m < 21; m++) { g_chargen_party[0].inv[m] = 0x7e7e; g_chargen_party[1].inv[m] = 0x7e7e; }
            chargen_assign_start_equipment();
            printf("equip.set%d.race%d inv=", a, race0);
            for (m = 0; m < 21; m++) printf("%d,", g_chargen_party[0].inv[m]);
            t_line("");
        }
    }
    /* the duplicate rule: identical sets and races for both characters */
    for (a = 0; a < (int)NSET; a += 5) {
        memcpy(g_chargen_party[0].cls, SET[a], 3); memcpy(g_chargen_party[1].cls, SET[a], 3);
        g_chargen_party[0].race = 2; g_chargen_party[1].race = 2;
        chargen_assign_start_equipment();
        printf("equip.dup%d inv0=", a); for (m = 0; m < 12; m++) printf("%d,", g_chargen_party[0].inv[m]);
        printf(" inv1="); for (m = 0; m < 12; m++) printf("%d,", g_chargen_party[1].inv[m]); t_line("");
    }
    t_check("cases that changed data outside the records 0 and 1", changed, 0);
    return 0;
}
