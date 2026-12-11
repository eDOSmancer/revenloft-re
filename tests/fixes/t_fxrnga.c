/* Fix test (phase 6, docs/fixes.md FIX_B1122), CODE.2: the automap's frame and page, automap_draw_screen_frame and
   automap_redraw_page (src/game/ui/automap.c), with the drawing generator.  The cases, the fakes
   (tests/game/ui/t_fk106c0.c) and the report are those of amap3 (tests/game/ui/t_amap3.c, "frame" and "page" lines).
   amap3's fake of rng_seed_from_ticks logs the call and seeds nothing, so the tiles come from the seed amap3 gives srand;
   here that seed goes to the drawing generator as well, and the fake of the drawing twin rng_draw_seed_from_ticks
   logs the call as the fake of the original logs it (" rng_seed_from_ticks(N)": the same seeding with the same value)
   and seeds nothing either.  Expected (written by hand, tests/expected-fix/code2/fx1122a.txt): amap3's lines
   unchanged - the call log is the default build's picture for the same seed (docs/REFACTOR.md 6.7, 6.C test 3) - but
   "rand next", the game generator's next value: the first value of a generator freshly seeded with amap3's seed
   (6.C test 1), where amap3 shows the value after the frame's draws. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fixes.h"
#include "world.h"
#include "t.h"
extern void rng_draw_seed(unsigned);
extern void fk_L(const char *fmt, ...);
extern void automap_draw_screen_frame(void), automap_redraw_page(int t), automap_edit_note(int x, int y, int ml, void *img), automap_note_mode(void), automap_delete_note_mode(void);
extern char *automap_notes_tail(void);
extern unsigned char g_automap_cells[16384]; extern char g_automap_notes[2048]; extern volatile unsigned char g_automap_live, g_automap_show_notes;
extern short g_automap_width, g_automap_height, g_automap_note_btn_x0, g_automap_note_btn_x1, g_automap_note_btn_y0, g_automap_note_btn_y1, g_automap_del_btn_x0, g_automap_del_btn_x1, g_automap_del_btn_y0, g_automap_del_btn_y1;
extern int g_automap_level, g_draw_page, g_automap_origin_col, g_automap_origin_row, g_automap_floor_seed, g_automap_border_seed, g_res_base_hud;
extern short g_mouse, g_mouse_col; extern unsigned char g_gfx_show_page;
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_pf_key_get)(int, int, int, int, int, int), (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int), (*fk_fn_text_char_width)(int, int, int, int, int, int),
           (*fk_fn_text_width_n)(int, int, int, int, int, int), (*fk_fn_res_string_get)(int, int, int, int, int, int), (*fk_fn_res_get)(int, int, int, int, int, int), (*fk_fn_gfx_grab_sprite)(int, int, int, int, int, int);
extern int fk_ret_pf_ticks, fk_ret_gfx_grab_sprite;

static int keys[40], nkeys, kpos; static short polls[40][3]; static int npolls, ppos, exhausted;
static int h_key(int a, int b, int c, int d, int e, int f) { return kpos < nkeys ? keys[kpos++] : (exhausted++, 27); }
static int h_poll(int a, int b, int c, int d, int e, int f)
{
    if (ppos >= npolls) { exhausted++; g_mouse = g_automap_note_btn_x0; g_mouse_col = g_automap_note_btn_y0; return 1; }
    g_mouse = polls[ppos][1]; g_mouse_col = polls[ppos][2]; return polls[ppos++][0];
}
static int fontdata[2 + 64];
static int h_res(int a, int b, int c, int d, int e, int f) { return (int)fontdata; }   /* the font block: notes are drawn through *(int *)font (res_get must not return null) */
static int h_cw(int c, int font, int x, int d, int e, int f) { return 10; }
static int h_tw(int s, int font, int n, int d, int e, int f) { return n * 5; }
static int h_str(int buf, int n, int c, int d, int e, int f) { sprintf((char *)buf, "S%d", n); return 0; }
static int h_grab(int x, int y, int w, int h, int k, int f) { return 0x1234; }
static int total_exh;
static void rep(const char *tag)
{
    int used = (int)(automap_notes_tail() - g_automap_notes);
    total_exh += exhausted;
    if (fk_len < 700) t_line("%s calls=%d log:%s | origin=%d,%d page=%d notes crc=%08lx used=%d exh=%d", tag, fk_calls, fk_lg, g_automap_origin_col, g_automap_origin_row, g_draw_page, t_crc(0, g_automap_notes, 2048), used, exhausted);
    else t_line("%s calls=%d crc=%08lx head:%.200s | origin=%d,%d page=%d notes crc=%08lx used=%d exh=%d", tag, fk_calls, fk_crc, fk_lg, g_automap_origin_col, g_automap_origin_row, g_draw_page, t_crc(0, g_automap_notes, 2048), used, exhausted);
}

unsigned short rng_draw_seed_from_ticks(unsigned short p) { fk_L(" rng_seed_from_ticks(%d)", (int)p); return 0; }

int main(void)
{
    int k; char s[80];
    t_check("fix.B1122 switch on", FIX_B1122, 1);
    fontdata[0] = 0x777; fk_fn_res_get = h_res;
    t_stub_counting = 1; g_res_base_hud = 1000;
    fk_fn_pf_key_get = h_key; fk_fn_mouse_poll_buttons = h_poll; fk_fn_text_char_width = h_cw; fk_fn_text_width_n = h_tw; fk_fn_res_string_get = h_str; fk_fn_gfx_grab_sprite = h_grab;
    for (k = 0; k < 4; k++) {
        g_draw_page = k & 1; g_level_header.sky_set = (unsigned char)(k < 2 ? 0xff : 5); g_automap_show_notes = (unsigned char)(k & 1); fk_ret_pf_ticks = 12345 + k;
        srand(77 + k); rng_draw_seed(77 + k); fk_reset(); automap_draw_screen_frame();
        sprintf(s, "frame.%d sky=%02x", k, g_level_header.sky_set); rep(s); t_line("  seeds floor=%d border=%d rand next=%d", g_automap_floor_seed, g_automap_border_seed, rand());
    }
    g_automap_width = 5; g_automap_height = 4; memset(g_automap_cells, 1, 20); g_automap_cells[7] = 0xff; g_automap_show_notes = 1; g_automap_live = 0; g_automap_origin_col = -2; g_automap_origin_row = 1; g_automap_level = 4;
    memset(g_automap_cells + 20, 0xff, 100);
    for (k = 0; k < 4; k++) {
        g_draw_page = k & 1; g_automap_border_seed = 500 + k; srand(5 + k); rng_draw_seed(5 + k); fk_reset(); automap_redraw_page(k >> 1);
        sprintf(s, "page.%d title=%d", k, k >> 1); rep(s); t_line("  game next=%d", rand());
    }
    return t_done();
}
