/* Prototype class 2 unit test (docs/REFACTOR.md, section 5.5 "State fixtures"): the character roll of CODE.1,
   FUN_00013884 (experience and levels FUN_00013208, age FUN_000132f4, abilities FUN_0001334c, FUN_000137c0, racial
   limits / class minimums / hit points FUN_00013404), from the unmodified object build/CODE1/cc/M10010.OBJ with
   generated stubs:  tools/refactor/testexe.py CODE.1 tests/proto/t_roll1.c m10010 --stubs
   Fixture: the module's own globals, set by name - the current slot DAT_000304cc and the four character records
   B000367f8_eu (the bytes of the file CHARS), every record filled with a marker first; the rule tables are the
   module's initialised data (linked with the object, untouched).  rand is pinned with srand per case.
   Result per case: abilities and hit points in clear, a CRC of the rolled record, and one CRC over everything else
   in the module's uninitialised data (the other three records included): "nothing else changed" is the property
   that all cases print the same `rest` value as the fixture did before the call. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
/* covers: FUN_00013884 FUN_00013208 FUN_000132f4 FUN_0001334c FUN_000137c0 FUN_00013404 FUN_00010010 */
extern void FUN_00013884(void);
extern int DAT_000304cc;                    /* current character slot */
extern struct PC B000367f8_eu[4];           /* the character records */
extern unsigned char B000355f8_eu[];        /* first object of the module's uninitialised data ... */
extern int B0003713c_eu;                    /* ... and the last one */
extern int B0003711c_eu, B00037118_eu;      /* found by the first run of this test: FUN_00013404 leaves its hit point sum and
                                               lowest level in these two module variables; printed, then taken out of `rest` */
static int unexpected;
void test_unexpected(int k) { unexpected++; printf("unexpected call into stub %d (see STUBS.TXT)\n", k); }

static unsigned long crc(unsigned long c, const void *p, unsigned n)
{
    const unsigned char *b = p; int k;
    c = ~c; while (n--) { c ^= *b++; for (k = 0; k < 8; k++) c = c & 1 ? (c >> 1) ^ 0xedb88320UL : c >> 1; }
    return ~c;
}
static unsigned long rest(int slot)         /* the module's uninitialised data without the record of `slot` */
{
    unsigned char *lo = B000355f8_eu, *hi = (unsigned char *)(&B0003713c_eu + 1), *r = (unsigned char *)&B000367f8_eu[slot];
    return crc(crc(0, lo, (unsigned)(r - lo)), r + sizeof(struct PC), (unsigned)(hi - (r + sizeof(struct PC))));
}
static const signed char CLS[][3] = { {0,-1,-1}, {1,-1,-1}, {2,-1,-1}, {3,-1,-1}, {4,-1,-1}, {5,-1,-1}, {0,3,-1}, {1,4,-1}, {0,3,4} };

int main(void)
{
    int slot, race, c, seed, k, fails = 0, cases = 0, w1, w2; unsigned long before, after; struct PC *p;
    if (sizeof(struct PC) != 0x248) printf("struct PC is %u bytes\n", (unsigned)sizeof(struct PC)), fails++;
    for (race = 0; race < 6; race++) for (c = 0; c < 9; c++) for (seed = 1; seed <= 2; seed++) {
        slot = (race + c + seed) & 3;
        memset(B000355f8_eu, 0x5a, (unsigned)((unsigned char *)(&B0003713c_eu + 1) - B000355f8_eu));      /* marker everywhere */
        p = &B000367f8_eu[slot]; memset(p, 0, sizeof *p);
        p->race = race; p->sex = seed & 1; memcpy(p->cls, CLS[c], 3); strcpy(p->name, "TEST");
        DAT_000304cc = slot; srand(seed * 1000 + race * 16 + c); before = rest(slot);
        FUN_00013884();
        w1 = B0003711c_eu; w2 = B00037118_eu; B0003711c_eu = B00037118_eu = 0x5a5a5a5a;
        after = rest(slot); cases++; if (before != after) fails++;
        printf("roll.r%d.c%d.s%d slot=%d ab=", race, c, seed, slot); for (k = 0; k < 12; k++) printf("%02x", p->ab[k]);
        printf(" str=%d hp=%d/%d lvl=%d,%d,%d xp=%d,%d,%d age=%u work=%d,%d crc=%08lx rest=%s\n", p->f32, p->hp, p->maxhp, p->lvl[0], p->lvl[1], p->lvl[2],
               p->xp[0], p->xp[1], p->xp[2], *(unsigned short *)&p->f18, w1, w2, crc(0, p, sizeof *p), before == after ? "same" : "CHANGED");
    }
    printf("%d cases, %d changed something outside the record, %d calls into stubs\n%s\n", cases, fails, unexpected, fails || unexpected ? "FAILED" : "PASSED");
    return fails || unexpected;
}
