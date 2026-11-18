/* The runner's data stubs initialised from the exact image (manifest option init=, tools/refactor/testrun.py):
   m29c80 linked with stubs; DAT_0005c025 (the double-click window of m2c0c0, `= 9` in the source) is named by
   init= and must hold the image's value, DAT_0005c04c (also m2c0c0's, not named) must be zero, and the two
   keep the program's order (the data stubs are laid out in address order, each with its map size).
   covers: (none: a test of the test runner) */
#include "t.h"
extern unsigned char DAT_0005c025; extern int DAT_0005c04c;
extern int DAT_0005c6e8;
int main(void)
{
    t_check("init= object DAT_0005c025 = image value 9", DAT_0005c025, 9);
    t_check("not named by init=: DAT_0005c04c zero", DAT_0005c04c, 0);
    t_check("address order kept (c025 before c04c)", (unsigned char *)&DAT_0005c04c - &DAT_0005c025 > 0, 1);
    /* only the imported objects are stubs: c04c follows c025 at the distance of c025's map size (1), not 0x27 */
    t_line("distance c025 -> c04c in the stub data %d", (int)((unsigned char *)&DAT_0005c04c - &DAT_0005c025));
    DAT_0005c6e8 = 0;
    return t_done();
}
