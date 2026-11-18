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
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
extern int chargen_class_combo(int p);
extern void chargen_assign_start_equipment(void);
extern struct party_member g_chargen_party[4];
extern unsigned char *g_chargen_item_types;
static const signed char SET[][3] = {
    {0,-1,-1}, {1,-1,-1}, {2,-1,-1}, {3,-1,-1}, {4,-1,-1}, {5,-1,-1},
    {0,5,-1}, {0,3,-1}, {0,4,-1}, {5,0,-1}, {5,3,-1}, {5,4,-1}, {2,0,-1}, {2,3,-1}, {2,5,-1},
    {3,0,-1}, {3,5,-1}, {3,4,-1}, {3,2,-1}, {4,0,-1}, {4,3,-1}, {4,5,-1},
    {0,3,4}, {0,4,5}, {1,2,3}, {2,1,0}
};
#define NSET (sizeof SET / sizeof SET[0])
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

    t_seed(99);
    for (k = 0; k < (int)sizeof block; k++) block[k] = t_rand_n(3);          /* flag byte +0x2f is 1 for a third of the items */
    g_chargen_item_types = block + 0x41;
    for (a = 0; a < (int)NSET; a++) {
        crc = 0;
        for (b = 0; b < (int)NSET; b++) for (race0 = 0; race0 < 6; race0 += (b == a ? 1 : 5)) for (race1 = 0; race1 < 6; race1 += (race0 == 0 || b != a) ? 5 : 100) {
            t_fill(lo, hi, 0x5a);
            memcpy(g_chargen_party[0].cls, SET[a], 3); memcpy(g_chargen_party[1].cls, SET[b], 3);
            g_chargen_party[0].race = race0; g_chargen_party[1].race = race1;
            for (m = 0; m < 21; m++) { g_chargen_party[0].inv[m] = 0x7e7e; g_chargen_party[1].inv[m] = 0x7e7e; }
            g_chargen_item_types = block + 0x41;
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
