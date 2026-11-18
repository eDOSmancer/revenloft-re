/* Prototype unit test, CODE.1 tool chain (Watcom 9.5b): the dice roll FUN_00010010 of the character generator, from
   the unmodified object build/CODE1/cc/M10010.OBJ with generated stubs (tools/refactor/testexe.py CODE.1 ... --stubs). */
#include <stdio.h>
#include <stdlib.h>
extern int FUN_00010010(int n, int d, int b, int bonus);
void test_unexpected(int k) { printf("FAILED: call into stub %d (see STUBS.TXT)\n", k); exit(2); }
int main(void)
{
    static const int sides[] = { 2, 4, 6, 8, 10, 12, 20, 100 }; int s, n, r, fails = 0; unsigned long sum;
    for (s = 0; s < 8; s++) {
        srand(sides[s]); sum = 0;
        for (n = 0; n <= 10; n++) { r = FUN_00010010(n, sides[s], 0, 0); if (r != 1 && (r < n || r > n * sides[s])) fails++; sum = sum * 31 + r; }
        printf("dice d%-3d sum %08lx\n", sides[s], sum);
    }
    printf("%s\n", fails ? "FAILED" : "PASSED");
    return fails != 0;
}
