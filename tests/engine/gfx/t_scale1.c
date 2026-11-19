/* Class 3 unit test, CODE.1: the scaled sprite drawing front ends of m19be0 (gfx_draw_sprite_scaled_x, gfx_draw_sprite_scaled) and the two
   empty application hooks (app_tick_hook, m1dde0; app_exit_hook, m1ede0), from the unmodified objects of the exact build.  The blitters the
   front ends dispatch to are driver-side fakes that log the request with all its arguments.
   covers: gfx_draw_sprite_scaled_x gfx_draw_sprite_scaled app_tick_hook app_exit_hook
   Arms:
     gfx_draw_sprite_scaled_x   num == den -> gfx_draw_picture(e, f, d) (keyed is ignored); else keyed != 0 -> gfx_blit_scaled_x_mapped_keyed, keyed == 0 ->
                                gfx_blit_scaled_x_keyed (the argument order passed on: num, den, d, e, f)
     gfx_draw_sprite_scaled     opaque != 0 -> the mapped xy blit, else the keyed xy blit
     the hooks                  empty: the driver calls them and checks that nothing else happens (no stub is called).  A mutant that replaces
                                their first byte by RET is identical to them: `--mutate` reports app_tick_hook / app_exit_hook as surviving, which is
                                inherent (they are one RET already). */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "lg.h"
extern void gfx_draw_sprite_scaled_x(int, int, int, int, int, int), gfx_draw_sprite_scaled(int, int, int, int, int, int, int, int);
extern void app_tick_hook(void), app_exit_hook(void);

void gfx_draw_picture(int a, int b, int c) { lg("draw_picture", 3, a, b, c); }
void gfx_blit_scaled_x_keyed(int a, int b, int c, int d, int e) { lg("blit_x_keyed", 5, a, b, c, d, e); }
void gfx_blit_scaled_x_mapped_keyed(int a, int b, int c, int d, int e) { lg("blit_x_mapped_keyed", 5, a, b, c, d, e); }
void gfx_blit_scaled_xy_mapped(int a, int b, int c, int d, int e, int f, int g) { lg("blit_xy_mapped", 7, a, b, c, d, e, f, g); }
void gfx_blit_scaled_xy_keyed(int a, int b, int c, int d, int e, int f, int g) { lg("blit_xy_keyed", 7, a, b, c, d, e, f, g); }

int main(void)
{
    int k, m, n; static const int nums[] = { 1, 7, -3 }, dens[] = { 1, 8, -3, 7 };
    t_line("scale1 start");
    for (k = 0; k < 3; k++) for (m = 0; m < 4; m++) for (n = 0; n < 3; n++) {
        lg_reset(); gfx_draw_sprite_scaled_x(n, nums[k], dens[m], 100 + n, 200 + k, 300 + m);
        t_line("scaled_x keyed=%d num=%d den=%d", n, nums[k], dens[m]); lg_dump("   log");
    }
    for (k = 0; k < 3; k++) { lg_reset(); gfx_draw_sprite_scaled(k - 1 == 0 ? 0 : k, 1, 2, 3, 4, 5, 6, 7 + k); t_line("scaled opaque=%d", k - 1 == 0 ? 0 : k); lg_dump("   log"); }
    lg_reset(); app_tick_hook(); app_exit_hook(); lg_dump("hooks");
    t_line("stub calls: %d", t_stub_report());
    return t_done();
}
