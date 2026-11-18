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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* covers: chargen_roll_character chargen_set_start_levels chargen_roll_age chargen_roll_abilities chargen_roll_hit_points chargen_apply_limits dice_roll */
extern void chargen_roll_character(void);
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
    t_check("cases that changed data outside the record", changed, 0);
    return t_done();
}
