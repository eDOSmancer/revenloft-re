/* Class 3 unit test (call-log fakes), CODE.2 (docs/REFACTOR.md, section 5.5): the options screen of module m13a78 from the
   unmodified object build/CODE.2/cc/M13A78.OBJ: every callee of the module is a fake of tests/unit/t_fk13a78.c that logs its
   arguments (strings and buffers are printed by the hooks of this driver), the mouse is scripted, the files are two scripted
   results.  The module's own data (the option labels, the strip table, the file names) is real, the option bytes and the mouse
   words (other modules) are data stubs set by name.  rand() is the C library's (srand).
   options_save  delete, create + close, open, write the 14 option bytes, close; the open error path (message box 0x36)
   options_load  read the 14 bytes; without the file nothing is called; with it the palette and the two sound switches follow
   options_draw  the ten rows: label, slider or check box position per option value
   options_draw_background  the star field, the frame, the three boxes, the ten strips grabbed, the rows
   options_drag_click_speed / options_drag_palette / options_drag_distancing  the sliders for mouse positions
   options_screen  clicks on all ten rows left and right of the 0xa8 column, the left margin, a click on a slider, leave
   Per case "nothing else changed" is a CRC of the data and bss of the module and of all data stubs, without the objects the
   function may write (the option bytes, the palette words, the draw page, the strip table). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* branch-review: options_drag_click_speed CODE2 (4.V4)
 *   source: src/game/ui/menu.c at phase3; case ids of tests/expected/code2/opts1.txt (the three drag.speed runs: nine mouse steps over the columns 0x80 .. 0x120, 0x10 from three starts)
 *   loop#1  while (mouse_poll_buttons()): body drag.speed; exit (released after the nine steps) drag.speed
 *   if#1    value < 0: taken drag.speed (column 0x80: -1, 0x10: -12); not taken drag.speed (0x9a: 1)
 *   if#2    value > 9: taken drag.speed (column 0x120: 14); not taken drag.speed (0xe0: 8)
 *   if#3    value == g_opt_double_click_speed (continue): taken drag.speed (0x90 / 0x95 after 0x80: 0 again); not taken drag.speed (0x9a: 1, the strip redrawn)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: options_drag_palette CODE2 (4.S12)
 *   source: src/game/ui/menu.c at phase3; case ids of tests/expected/code2/opts1.txt (the three drag.palette runs: nine mouse steps over the columns 0x80 .. 0x120 from three starts)
 *   loop#1  while (mouse_poll_buttons()): body drag.palette; exit (released) drag.palette drag.palette.far
 *   if#1    value < 0: taken drag.palette (column 0x80, 0x10); not taken drag.palette (0x95)
 *   if#2    value > 14: taken drag.palette.far (column 0x130: 16); not taken drag.palette (0x120: 14)
 *   if#3    value == g_opt_palette_intensity (continue): taken drag.palette (0x90 after 0x80: 0 again) drag.palette.far (0x130 twice); not taken drag.palette
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   cases added: drag.palette.far (4.S12)
 *   4.V4: the drawing calls gfx_blit -> gfx_image_blit (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 4 of 4 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 *   4.G3: g_res_base_hud is a member of g_world_data (gd->res_base_hud; include/c2state.h): no -oa memory node,
 *         other registers and addressing; the text is otherwise as lane 4.V4 left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 4 of 4 killed (CONFIG=modular)
 */
/* branch-review: options_drag_distancing CODE2 (4.S12)
 *   source: src/game/ui/menu.c at phase3; case ids of tests/expected/code2/opts1.txt (the three drag.distance runs, fog_range 110 / 120 / 130)
 *   loop#1  while (mouse_poll_buttons()): body drag.distance; exit (released) drag.distance
 *   if#1    value < 0: taken drag.distance (column 0x80, 0x10); not taken drag.distance (0x95)
 *   if#2    value > 0x80: taken drag.distance (column 0x120: 0x90); not taken drag.distance (0xc0)
 *   if#3    value != g_opt_distancing: taken drag.distance; not taken drag.distance (0 again after a clamp to 0)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   4.V4: the drawing calls gfx_blit -> gfx_image_blit (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 5 of 5 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 *   4.U4: reviewed on the text as 4.S12 / 4.V4 left it: loop#1, if#1 .. if#3 above, with the same cases; the limit
 *           computed after the drag (straight-line) goes to view_fog_limit_for (src/game/level/fog.c); mutation run again (rule 2a)
 *   mutate-branches: 5 of 5 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.U4 change)
 *   4.X1: today's code (the record carries its code key since lane 4.X1, phase4-rules section 2 step 4; run again on
 *          the build of 2026-12-01): mutate-branches: 4 of 4 killed (CONFIG=modular)
 */
/* branch-review: options_save CODE2 (4.V1)
 *   source: src/game/ui/menu.c at phase3; case ids of tests/expected/code2/opts1.txt
 *   if#1    file == -1: taken save.error (message box 0x36, no write); not taken save.ok (write of the 14 bytes, close)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: options_load CODE2 (4.V1)
 *   source: src/game/ui/menu.c at phase3; case ids of tests/expected/code2/opts1.txt
 *   if#1    file != -1: taken load.file (read, close, palette, sound switches); not taken load.nofile (nothing else called)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* covers: options_save options_load options_draw options_draw_background options_drag_click_speed options_drag_palette options_drag_distancing options_screen */
extern void options_save(void), options_load(void), options_draw(void), options_draw_background(void), options_drag_click_speed(void),
            options_drag_palette(void), options_drag_distancing(void), options_screen(void);
extern unsigned char g_opt_double_click_speed, g_opt_floors, g_opt_ceiling, g_opt_sky, g_opt_sprite_dither, g_opt_distancing, g_opt_sound, g_opt_music,
                     g_opt_palette_intensity, g_opt_step_movement, g_view_fog_limit;
extern int g_draw_page, g_palette_set; extern int g_res_base_hud; extern P32T(char) g_cfg; extern P32T(void) g_ui_saved_strips[10];
extern unsigned char g_mouse_col[2], g_mouse[2], g_mouse_buttons[2];
extern P32T(char) g_game_opt_name;
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_pf_file_delete)(int, int, int, int, int, int), (*fk_fn_pf_file_open_rw)(int, int, int, int, int, int), (*fk_fn_pf_file_open_read)(int, int, int, int, int, int),
           (*fk_fn_pf_file_write)(int, int, int, int, int, int), (*fk_fn_pf_file_read)(int, int, int, int, int, int), (*fk_fn_pf_file_create)(int, int, int, int, int, int),
           (*fk_fn_ui_msgbox)(int, int, int, int, int, int), (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int), (*fk_fn_gfx_grab_sprite)(int, int, int, int, int, int),
           (*fk_fn_res_sprite_free)(int, int, int, int, int, int), (*fk_fn_interact_toggle_step_mode)(int, int, int, int, int, int);
extern long fk_ret_pf_file_open_rw, fk_ret_pf_file_open_read;
extern void fk_L(const char *fmt, ...);

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{ return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n); }

/* hooks */
static int h_delete(int s, int b, int c, int d, int e, int f) { fk_L("[%s]", (char *)s); return 0; }
static int h_open(int s, int b, int c, int d, int e, int f) { fk_L("[%s]", (char *)s); return (int)fk_ret_pf_file_open_rw; }
static int h_open_r(int s, int b, int c, int d, int e, int f) { fk_L("[%s]", (char *)s); return (int)fk_ret_pf_file_open_read; }
static int h_write(int p, int n, int fd, int d, int e, int f) { fk_L("[crc %08lx]", t_crc(0, (void *)p, (unsigned)n)); return n; }
static unsigned char optfile[14] = { 3, 1, 0, 1, 1, 70, 1, 0, 9, 1, 1, 0, 0, 0 };
static int h_read(int p, int n, int fd, int d, int e, int f) { memcpy((void *)p, optfile, 14); return 14; }
static int h_msgbox(int s, int mode, int c, int d, int e, int f) { fk_L("[%s]", (char *)s); return 0; }
static int h_free(int p, int b, int c, int d, int e, int f) { return 0; }
static int gcount;
static int h_grab(int x, int y, int w, int h, int k, int f) { return 0x1000 + ++gcount; }
static int toggles;
static int h_toggle(int a, int b, int c, int d, int e, int f) { toggles++; g_opt_step_movement ^= 1; return 0; }

/* the mouse script: {buttons returned, column, row, button mask}; end of script: mode 0 returns 0, mode 1 presses the right button */
typedef struct { int r, col, row, btn; } ms_t;
static ms_t script[64]; static int nscript, pos, endmode;
static int h_poll(int a, int b, int c, int d, int e, int f)
{
    ms_t *m;
    if (pos >= nscript) { if (endmode) { *(short *)g_mouse_buttons = 2; return 1; } return 0; }
    m = &script[pos++];
    *(short *)g_mouse_col = (short)m->col; *(short *)g_mouse = (short)m->row; *(short *)g_mouse_buttons = (short)m->btn;
    return m->r;
}
static void ms(int r, int col, int row, int btn) { script[nscript].r = r; script[nscript].col = col; script[nscript].row = row; script[nscript++].btn = btn; }
static void ms_reset(int mode) { nscript = 0; pos = 0; endmode = mode; }

static void rep(const char *tag)
{
    if (fk_len < 700) t_line("%s calls=%d log:%s", tag, fk_calls, fk_lg);
    else t_line("%s calls=%d crc=%08lx head:%.260s", tag, fk_calls, fk_crc, fk_lg);
}
static void opts(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j)
{
    g_opt_double_click_speed = (unsigned char)a; g_opt_floors = (unsigned char)b; g_opt_ceiling = (unsigned char)c; g_opt_sky = (unsigned char)d; g_opt_sprite_dither = (unsigned char)e;
    g_opt_distancing = (unsigned char)f; g_opt_sound = (unsigned char)g; g_opt_music = (unsigned char)h; g_opt_palette_intensity = (unsigned char)i; g_opt_step_movement = (unsigned char)j;
}
static void show(void)
{
    t_line("  opts %d %d %d %d %d %d %d %d %d %d fog=%d page=%d", g_opt_double_click_speed, g_opt_floors, g_opt_ceiling, g_opt_sky, g_opt_sprite_dither, g_opt_distancing,
           g_opt_sound, g_opt_music, g_opt_palette_intensity, g_opt_step_movement, g_view_fog_limit, g_draw_page);
}

int main(void)
{
    int bad = 0, i, k, x, y; unsigned long before, after; t_span ex[17]; static char cfg[0x80];
    t_check("region m13a78.data known", t_region("m13a78.data", &dlo, &dhi), 1);
    t_check("region m13a78.bss known", t_region("m13a78.bss", &blo, &bhi), 1);
    t_stub_counting = 1;
    P32_SET(g_cfg, cfg); g_res_base_hud = 1000;
    fk_fn_pf_file_delete = h_delete; fk_fn_pf_file_open_rw = h_open; fk_fn_pf_file_open_read = h_open_r; fk_fn_pf_file_write = h_write; fk_fn_pf_file_read = h_read;
    fk_fn_ui_msgbox = h_msgbox; fk_fn_mouse_poll_buttons = h_poll; fk_fn_gfx_grab_sprite = h_grab; fk_fn_res_sprite_free = h_free; fk_fn_interact_toggle_step_mode = h_toggle;
    ex[0].p = &g_opt_double_click_speed; ex[0].n = 1; ex[1].p = &g_opt_floors; ex[1].n = 1; ex[2].p = &g_opt_ceiling; ex[2].n = 1; ex[3].p = &g_opt_sky; ex[3].n = 1;
    ex[4].p = &g_opt_sprite_dither; ex[4].n = 1; ex[5].p = &g_opt_distancing; ex[5].n = 1; ex[6].p = &g_opt_sound; ex[6].n = 1; ex[7].p = &g_opt_music; ex[7].n = 1;
    ex[8].p = &g_opt_palette_intensity; ex[8].n = 1; ex[9].p = &g_opt_step_movement; ex[9].n = 1; ex[10].p = &g_view_fog_limit; ex[10].n = 1;
    ex[16].p = &g_opt_double_click_speed; ex[16].n = 14;   /* options_load reads the 14 bytes of the option block */
    ex[11].p = &g_draw_page; ex[11].n = 4; ex[12].p = g_ui_saved_strips; ex[12].n = sizeof g_ui_saved_strips; ex[13].p = g_mouse_col; ex[13].n = 2; ex[14].p = g_mouse; ex[14].n = 2; ex[15].p = g_mouse_buttons; ex[15].n = 2;
    g_palette_set = 3; opts(2, 1, 0, 1, 0, 40, 1, 1, 7, 0);

    /* ---- options_save */
    for (k = 0; k < 2; k++) {
        fk_ret_pf_file_open_rw = k ? -1 : 5; fk_reset(); before = snap(ex, 17); options_save(); after = snap(ex, 17);
        if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        rep(k ? "save.error" : "save.ok");
    }
    /* ---- options_load: no file, then the file */
    for (k = 0; k < 2; k++) {
        fk_ret_pf_file_open_read = k ? 6 : -1; memset(cfg, 0x55, sizeof cfg); opts(0, 0, 0, 0, 0, 0, 0, 0, 0, 0); fk_reset();
        before = snap(ex, 17); options_load(); after = snap(ex, 17); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        rep(k ? "load.file" : "load.nofile"); show(); t_line("  cfg[0x6c]=%d cfg[0x6b]=%d", cfg[0x6c], cfg[0x6b]);
    }
    /* ---- options_draw: each option at its extremes, on both draw pages */
    for (k = 0; k < 5; k++) {
        static const unsigned char v[5][10] = { { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 9, 1, 1, 1, 1, 128, 1, 1, 14, 1 }, { 4, 1, 0, 1, 0, 64, 0, 1, 7, 0 }, { 1, 0, 1, 0, 1, 1, 1, 0, 1, 1 }, { 5, 1, 1, 0, 0, 100, 0, 0, 3, 1 } };
        opts(v[k][0], v[k][1], v[k][2], v[k][3], v[k][4], v[k][5], v[k][6], v[k][7], v[k][8], v[k][9]); g_draw_page = k & 1; fk_reset();
        before = snap(ex, 17); options_draw(); after = snap(ex, 17); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        rep("draw");
    }
    /* ---- options_draw_background */
    srand(4711); g_draw_page = 0; gcount = 0; fk_reset(); before = snap(ex, 17); options_draw_background(); after = snap(ex, 17);
    if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
    rep("background"); show(); { char s[120]; s[0] = 0; for (i = 0; i < 10; i++) sprintf(s + strlen(s), " %x", (unsigned)P32_GET(g_ui_saved_strips[i])); t_line("  strips%s", s); }
    /* ---- the sliders */
    {
        static const int cols[] = { 0x80, 0x90, 0x95, 0x9a, 0xa0, 0xc0, 0xe0, 0x120, 0x10 };
        for (k = 0; k < 3; k++) {
            for (i = 0; i < 3; i++) {
                opts(i * 3, 0, 0, 0, 0, i * 50, 0, 0, i * 5, 0); g_level_header.fog_range = (short)(30 + 40 * k + 10 * i);
                ms_reset(0); for (x = 0; x < 9; x++) ms(1, cols[(x + i * 3) % 9], 0, 1);
                fk_reset(); before = snap(ex, 17);
                if (k == 0) options_drag_click_speed(); else if (k == 1) options_drag_palette(); else options_drag_distancing();
                after = snap(ex, 17); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
                rep(k == 0 ? "drag.speed" : k == 1 ? "drag.palette" : "drag.distance"); show();
            }
        }
    }
    /* ---- the palette slider past its end (lane 4.S12): the value 16 clamped to 14, then 13 */
    opts(0, 0, 0, 0, 0, 0, 0, 0, 2, 0); ms_reset(0); ms(1, 0x130, 0, 1); ms(1, 0x130, 0, 1); ms(1, 0x110, 0, 1);
    fk_reset(); before = snap(ex, 17); options_drag_palette(); after = snap(ex, 17); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
    rep("drag.palette.far"); show();
    /* ---- options_screen: one click per call, then the right button */
    {
        static const int cols[] = { 0x80, 0xb0, 0x70, 0x90, 0x9c, 0xff, 0x170 };
        static const int sc[13][3] = { {0,0x80,3}, {1,0x80,3}, {1,0xb0,3}, {2,0x80,3}, {3,0x80,3}, {4,0x80,3}, {5,0x80,3}, {6,0x80,3}, {7,0x80,3}, {8,0x80,3}, {9,0x80,3},
                                        {2,0x70,3}, {3,0x80,25} };
        g_level_header.music = 5; srand(99);
        for (k = 0; k < 15; k++) {
            int row = k < 13 ? sc[k][0] : k == 13 ? 0 : 4; x = k < 13 ? sc[k][1] : 0x80;
            y = k < 13 ? 15 + 30 * row + sc[k][2] : (k == 13 ? 10 : 15 + 30 * 4 + 24);
            opts(2, 1, 0, 1, 0, 40, 1, 0, 7, 0); g_draw_page = 0; toggles = 0; gcount = 0;
            ms_reset(0); ms(0, 0, 0, 0); ms(1, x, y, 1);
            if (row == 0 || row == 5 || row == 8 || k == 13) { for (i = 0; i < 4; i++) ms(1, cols[(i + k) % 7], 0, 1); ms(0, 0, 0, 0); }
            ms(0, 0, 0, 0); ms(1, 0, 0, 2);
            fk_reset(); before = snap(ex, 17); options_screen(); after = snap(ex, 17);
            if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
            t_line("screen.%d click x=%d y=%d script used %d of %d, toggles=%d", k, x, y, pos, nscript, toggles); rep("  screen"); show();
        }
    }
    t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
