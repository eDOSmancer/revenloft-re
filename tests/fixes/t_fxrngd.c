/* Fix test (phase 6, docs/fixes.md FIX_B1122), CODE.2: a dialog's stone frame, ui_draw_stone_frame (src/game/ui/hud.c),
   with the drawing generator.  The cases and the call log are those of hud2 (tests/game/ui/t_hud2.c, "stone" lines):
   the same sizes and positions, the same logging fakes.  hud2 pins the tile choices with srand(100 + i); here the
   drawing generator gets that seed (rng_draw_seed) and the game's generator gets it too (srand).  Expected (written by
   hand, tests/expected-fix/code2/fx1122d.txt): the "stone" lines are hud2's expected lines unchanged (the picture of
   the default build for the same seed: docs/REFACTOR.md 6.7, 6.C test 3), and after each frame the game's next value
   is the first value of a generator freshly seeded with 100 + i (the frame drew nothing from it: 6.C test 1). */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "fixes.h"
#include "t.h"
extern void ui_draw_stone_frame(int page, int x, int y, int w, int h);
extern void rng_draw_seed(unsigned);
extern int g_res_base_hud;

static char L[5000]; static unsigned long lcrc; static int ln;
static void R(const char *fmt, ...)
{
    char b[120]; va_list a; int n;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a); lcrc = t_crc(lcrc, b, (unsigned)n + 1); ln++;
    if (strlen(L) + (unsigned)n + 2 < sizeof L) { if (L[0]) strcat(L, " "); strcat(L, b); }
}
static void emit(const char *tag, int head)
{
    if ((int)strlen(L) <= head) t_line("%s calls=%d log:%s", tag, ln, L); else t_line("%s calls=%d crc=%08lx head:%.*s", tag, ln, lcrc, head, L);
    L[0] = 0; ln = 0; lcrc = 0;
}
void pagestack_push(int p) { R("push(%d)", p); }
void pagestack_pop(void) { R("pop"); }
void res_load(int a, int b) { R("load(%d,%d)", a, b); }
int gfx_draw_res_clip(int a, int b, int c, int d, int e) { R("clip(%d,%d,%d,%d,%d)", a, b, c, d, e); return 0; }

int main(void)
{
    static const int sz[10][2] = { { 0, 0 }, { 0x40, 0x50 }, { 0x41, 0x51 }, { 0x3f, 0x4f }, { 100, 100 }, { 300, 200 }, { -5, -5 }, { 0x60, 0x90 }, { 0x80, 0x50 }, { 0x40, 0xa0 } };
    int i;
    t_check("fix.B1122 switch on", FIX_B1122, 1);
    t_stub_counting = 1; g_res_base_hud = 1000;
    for (i = 0; i < 10; i++) {
        char t[60];
        srand(100 + i); rng_draw_seed(100 + i); L[0] = 0; ln = 0; lcrc = 0;
        ui_draw_stone_frame(i & 1, 20 + i, 30 + i, sz[i][0], sz[i][1]);
        sprintf(t, "stone w=%d h=%d", sz[i][0], sz[i][1]); emit(t, 200);
        t_line("  game next=%d", rand());
    }
    return t_done();
}
