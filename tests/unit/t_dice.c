/* Unit test (docs/REFACTOR.md, section 5.5): the dice roll FUN_0002c328 and the quest-flag functions
   FUN_0002c124 / c160 / c1a0 / c1dc of CODE.2, taken from the unmodified object of the byte-exact build
   (build/CODE2/cc/M2C0C0.OBJ - the module that also holds main and the main loop).  Everything else that object
   imports is a generated stub (manifest option `stubs`); a call into a stub ends the test with the stub's name.
   The printed lines are the characterisation ("golden") values: the same driver linked against a later version
   of these functions has to print the same text. */
#include <stdio.h>
#include <stdlib.h>
#include "dice.h"                           /* FUN_0002c328 and its register list */
#include "t.h"
/* covers: FUN_0002c328 FUN_0002c124 FUN_0002c160 FUN_0002c1a0 FUN_0002c1dc */

extern void FUN_0002c124(int), FUN_0002c160(int), FUN_0002c1a0(int);
extern int FUN_0002c1dc(int);
extern int B00072200_ew[8];                 /* the 256 quest flags (defined by the module under test) */

int main(void)
{
    static const int sides[] = { 2, 3, 4, 6, 8, 10, 12, 20, 100 }, adds[] = { -1, 0, 1, 2 }, bonus[] = { -20, -1, 0, 1, 5 };
    int s, n, a, b, r, lo, hi, i, fails = 0; unsigned long c, calls = 0;
    for (s = 0; s < 9; s++) {
        c = 0; srand(sides[s]);                       /* pinned generator: the library's rand, seeded here */
        for (n = 0; n <= 12; n++) for (a = 0; a < 4; a++) for (b = 0; b < 5; b++) {
            r = FUN_0002c328(n, sides[s], adds[a], bonus[b]); calls++;
            lo = n * (1 + adds[a]) + bonus[b]; hi = n * (sides[s] + adds[a]) + bonus[b];
            if (r < 1 || (r != 1 && (r < lo || r > hi))) fails++;   /* property: within the dice range, never below 1 */
            c = t_crc_long(c, r);
        }
        t_line("dice.d%d crc=%08lx", sides[s], c);
    }
    c = 0;                                                       /* quest flags: exhaustive over the 256 bits */
    for (i = 0; i < 256; i++) {
        if (FUN_0002c1dc(i) != 0) fails++;
        FUN_0002c124(i); r = FUN_0002c1dc(i); if (r == 0) fails++;   /* 1, but -1 for bit 31 of a word (signed shift): kept as found */
        c = t_crc_long(c, r);
        FUN_0002c1a0(i); if (FUN_0002c1dc(i) != 0) fails++;
        FUN_0002c1a0(i); FUN_0002c160(i ^ 1); c = t_crc_long(c, B00072200_ew[i / 32]);
    }
    t_line("flags crc=%08lx words=%08x,%08x test30=%d test31=%d", c, B00072200_ew[0], B00072200_ew[7], FUN_0002c1dc(30), FUN_0002c1dc(31));
    t_line("calls=%lu", calls); t_check("property failures (range, flag set / clear)", fails, 0);
    return t_done();
}
