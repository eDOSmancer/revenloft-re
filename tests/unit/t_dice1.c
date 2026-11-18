/* Unit test, CODE.1 tool chain (Watcom 9.5b): the dice roll FUN_00010010 of the character generator, from the
   unmodified object build/CODE1/cc/M10010.OBJ with generated stubs (docs/REFACTOR.md, section 5.5). */
#include <stdio.h>
#include <stdlib.h>
#include "t.h"
/* covers: FUN_00010010 */
extern int FUN_00010010(int n, int d, int b, int bonus);
int main(void)
{
    static const int sides[] = { 2, 4, 6, 8, 10, 12, 20, 100 }; int s, n, r, fails = 0; unsigned long sum;
    for (s = 0; s < 8; s++) {
        srand(sides[s]); sum = 0;
        for (n = 0; n <= 10; n++) { r = FUN_00010010(n, sides[s], 0, 0); if (r != 1 && (r < n || r > n * sides[s])) fails++; sum = sum * 31 + r; }
        t_line("dice.d%d sum=%08lx", sides[s], sum);
    }
    t_check("property failures (range)", fails, 0);
    return t_done();
}
