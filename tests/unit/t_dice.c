/* Unit test (docs/REFACTOR.md, section 5.5): the dice roll dice_roll and the quest-flag functions
   quest_flag_set / c160 / c1a0 / c1dc of CODE.2, taken from the unmodified object of the byte-exact build
   (build/CODE2/cc/M2C0C0.OBJ - the module that also holds main and the main loop).  Everything else that object
   imports is a generated stub (manifest option `stubs`); a call into a stub ends the test with the stub's name.
   The printed lines are the characterisation ("golden") values: the same driver linked against a later version
   of these functions has to print the same text. */
#include <stdio.h>
#include <stdlib.h>
#include "dice.h"                           /* dice_roll and its register list */
#include "t.h"
/* covers: dice_roll quest_flag_set quest_flag_clear quest_flag_toggle quest_flag_test */

extern void quest_flag_set(int), quest_flag_clear(int), quest_flag_toggle(int);
extern int quest_flag_test(int);
extern int g_quest_flags[8];                 /* the 256 quest flags (defined by the module under test) */

int main(void)
{
    static const int sides[] = { 2, 3, 4, 6, 8, 10, 12, 20, 100 }, adds[] = { -1, 0, 1, 2 }, bonus[] = { -20, -1, 0, 1, 5 };
    int s, n, a, b, r, lo, hi, i, fails = 0; unsigned long c, calls = 0;
    for (s = 0; s < 9; s++) {
        c = 0; srand(sides[s]);                       /* pinned generator: the library's rand, seeded here */
        for (n = 0; n <= 12; n++) for (a = 0; a < 4; a++) for (b = 0; b < 5; b++) {
            r = dice_roll(n, sides[s], adds[a], bonus[b]); calls++;
            lo = n * (1 + adds[a]) + bonus[b]; hi = n * (sides[s] + adds[a]) + bonus[b];
            if (r < 1 || (r != 1 && (r < lo || r > hi))) fails++;   /* property: within the dice range, never below 1 */
            c = t_crc_long(c, r);
        }
        t_line("dice.d%d crc=%08lx", sides[s], c);
    }
    c = 0;                                                       /* quest flags: exhaustive over the 256 bits */
    for (i = 0; i < 256; i++) {
        if (quest_flag_test(i) != 0) fails++;
        quest_flag_set(i); r = quest_flag_test(i); if (r == 0) fails++;   /* 1, but -1 for bit 31 of a word (signed shift): kept as found */
        c = t_crc_long(c, r);
        quest_flag_toggle(i); if (quest_flag_test(i) != 0) fails++;
        quest_flag_toggle(i); quest_flag_clear(i ^ 1); c = t_crc_long(c, g_quest_flags[i / 32]);
    }
    t_line("flags crc=%08lx words=%08x,%08x test30=%d test31=%d", c, g_quest_flags[0], g_quest_flags[7], quest_flag_test(30), quest_flag_test(31));
    t_line("calls=%lu", calls); t_check("property failures (range, flag set / clear)", fails, 0);
    return t_done();
}
