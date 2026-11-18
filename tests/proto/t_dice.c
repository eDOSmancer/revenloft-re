/* Prototype unit test (docs/REFACTOR.md, section 5.5): the dice roll FUN_0002c328 and the quest-flag functions
   FUN_0002c124 / c160 / c1a0 / c1dc of CODE.2, taken from the unmodified object of the byte-exact build
   (build/CODE2/cc/M2C0C0.OBJ - the module that also holds main and the main loop).  Everything else that object
   imports is a generated stub (tools/refactor/testexe.py --stubs); a call into a stub ends the test with a message.
   The printed lines are the characterisation ("golden") values: the same driver linked against a later version
   of these functions has to print the same text. */
#include <stdio.h>
#include <stdlib.h>
#include "dice.h"                           /* FUN_0002c328 and its register list */

extern void FUN_0002c124(int), FUN_0002c160(int), FUN_0002c1a0(int);
extern int FUN_0002c1dc(int);
extern int B00072200_ew[8];                 /* the 256 quest flags (defined by the module under test) */

void test_unexpected(int k) { printf("FAILED: call into stub %d (see STUBS.TXT)\n", k); exit(2); }

static unsigned long crc_add(unsigned long c, long v)
{
    int k, j;
    for (j = 0; j < 4; j++) { c ^= (v >> (8 * j)) & 0xff; for (k = 0; k < 8; k++) c = (c >> 1) ^ (0xedb88320UL & (0 - (c & 1))); }
    return c;
}

int main(void)
{
    static const int sides[] = { 2, 3, 4, 6, 8, 10, 12, 20, 100 }, adds[] = { -1, 0, 1, 2 }, bonus[] = { -20, -1, 0, 1, 5 };
    int s, n, a, b, r, lo, hi, i, fails = 0; unsigned long c, calls = 0;
    for (s = 0; s < 9; s++) {
        c = 0xffffffffUL; srand(sides[s]);                       /* pinned generator: the library's rand, seeded here */
        for (n = 0; n <= 12; n++) for (a = 0; a < 4; a++) for (b = 0; b < 5; b++) {
            r = FUN_0002c328(n, sides[s], adds[a], bonus[b]); calls++;
            lo = n * (1 + adds[a]) + bonus[b]; hi = n * (sides[s] + adds[a]) + bonus[b];
            if (r < 1 || (r != 1 && (r < lo || r > hi))) fails++;   /* property: within the dice range, never below 1 */
            c = crc_add(c, r);
        }
        printf("dice d%-3d crc %08lx\n", sides[s], ~c);
    }
    c = 0xffffffffUL;                                            /* quest flags: exhaustive over the 256 bits */
    for (i = 0; i < 256; i++) {
        if (FUN_0002c1dc(i) != 0) fails++;
        FUN_0002c124(i); r = FUN_0002c1dc(i); if (r == 0) fails++;   /* 1, but -1 for bit 31 of a word (signed shift): kept as found */
        c = crc_add(c, r);
        FUN_0002c1a0(i); if (FUN_0002c1dc(i) != 0) fails++;
        FUN_0002c1a0(i); FUN_0002c160(i ^ 1); c = crc_add(c, B00072200_ew[i / 32]);
    }
    printf("flags crc %08lx words %08x %08x test(30) %d test(31) %d\n", ~c, B00072200_ew[0], B00072200_ew[7], FUN_0002c1dc(30), FUN_0002c1dc(31));
    printf("%lu dice calls, %d property failures\n%s\n", calls, fails, fails ? "FAILED" : "PASSED");
    return fails != 0;
}
