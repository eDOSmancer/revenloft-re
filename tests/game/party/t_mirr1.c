/* The mirror through its UI, CODE.2 (docs/REFACTOR.md 6.4 step 3.11, the "before" test of the split of
   story_mirror_touch): the module m3c800 (move.c) with fakes for the view render, the HUD frame, the page present, the
   picture draw and release, the frame mark, the draw page, the waits and the key peek (Esc at a scripted call), which
   log into lines of their own ("ui..."); the game callees (quest flag test, level change, dice, damage of a member) are
   the fakes of the case generator mirrcase.c and log into the result lines, with the return value and the CRC of the
   changed state.  The result lines are those mirr2 prints for the rule alone. */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "t.h"
/* covers: story_mirror_touch */
extern int story_mirror_touch(int slot);
/* the cases of mirr1 / mirr2: tests/game/party/mirrcase.c */
#define CASES 3000
int mirr_case(void); unsigned long mirr_state_crc(void); extern char mirr_log[400]; extern int mirr_esc_at;

static char ulog[8000]; static int ul, keys;
static void U(const char *fmt, ...)
{
    va_list a; char b[60]; int n;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a);
    if (ul + n < (int)sizeof ulog - 12) { strcpy(ulog + ul, b); ul += n; }
    else if (ul < (int)sizeof ulog - 12) { strcpy(ulog + ul, " OVERFLOW"); ul = sizeof ulog - 12; }
}
void world_step_and_render(void) { U(" render"); }
void gfx_present_page(void) { U(" present"); }
void hud_draw_view_frame(void) { U(" hud"); }
void gfx_draw_resource_picture(int a, int b, int c, int d) { U(" pic(%d,%d,%d,%d)", a, b, c, d); }
void res_release(int a, int b) { U(" rel(%d,%d)", a, b); }
void clock_frame_mark(void) { U(" mark"); }
void gfx_set_draw_page(int p) { U(" page(%d)", p); }
void clock_wait_ticks(unsigned t, int f) { U(" wait(%u,%d)", t, f); }
int pf_key_peek(void) { int k = keys++ == mirr_esc_at ? 0x1b : 0; U(" key=%d", k); return k; }

int main(void)
{
    int n, slot, r; unsigned long cc = 0, uc = 0, after;
    t_seed(3112);
    for (n = 0; n < CASES; n++) {
        slot = mirr_case(); ul = 0; ulog[0] = 0; keys = 0;
        r = story_mirror_touch(slot);
        after = mirr_state_crc();
        cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, n), r), (long)after), mirr_log, strlen(mirr_log)); uc = t_crc(t_crc_long(uc, n), ulog, strlen(ulog));
        if (n < 40) {
            t_line("mirr.%d slot=%d -> %d state=%08lx log:%s", n, slot, r, after, mirr_log);
            t_line("ui.mirr.%d log:%.300s", n, ulog);
        }
    }
    t_line("mirr.crc=%08lx cases=%d", cc, CASES);
    t_line("ui.mirr.crc=%08lx", uc);
    return t_done();
}
