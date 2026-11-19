/* The runner's data stubs initialised from the exact image (manifest option init=, tools/refactor/testrun.py):
   m29c80 linked with stubs; g_opt_double_click_speed (the double-click window of m2c0c0, `= 9` in the source) is named by
   init= and must hold the image's value, g_mouse_turn_accum (also m2c0c0's, not named) must be zero, and the two
   keep the program's order (the data stubs are laid out in address order, each with its map size).
   covers: (none: a test of the test runner) */
#include "t.h"
extern unsigned char g_opt_double_click_speed; extern int g_mouse_turn_accum;
extern int g_move_forward;
int main(void)
{
    t_check("init= object DAT_0005c025 = image value 9", g_opt_double_click_speed, 9);
    t_check("not named by init=: DAT_0005c04c zero", g_mouse_turn_accum, 0);
    t_check("address order kept (c025 before c04c)", (unsigned char *)&g_mouse_turn_accum - &g_opt_double_click_speed > 0, 1);
    /* only the imported objects are stubs: c04c follows c025 at the distance of c025's map size (1), not 0x27 */
    t_line("distance c025 -> c04c in the stub data %d", (int)((unsigned char *)&g_mouse_turn_accum - &g_opt_double_click_speed));
    g_move_forward = 0;
    return t_done();
}
