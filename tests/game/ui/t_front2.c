/* Class 3 unit test with fakes, CODE.2 (lane 4.S12: these functions of m28d90 had no test): the title menu of the
   front end, src/game/ui/frontend.c, from the unmodified object with its real menu hit boxes g_title_menu_items.
   Everything outside the module is a driver-side fake that logs its arguments.
   front_title_menu       driven by a script of mouse steps (position, button): every mouse_poll_buttons call takes
                          the next step and sets g_mouse / g_mouse_col; game_exit and the end of a script leave by
                          longjmp.  Scripts: quit, create characters, load a game (save_screen_load 0), a failed load
                          (1) then quit, the intro again then quit, and a hover walk (no move, a move along the other
                          axis only, off every entry, a click on nothing, two entries) then quit
   front_recolour_cursor  through the colour map handed to the remap (256 bytes from g_text_buf, which the map gives
                          177: the map runs on into the objects behind it, laid out as in the program by span=)
   cursor_reload_shapes   (no caller in the game) the shape table copied from its resource
   front_draw_title_screen  through front_title_menu */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <setjmp.h>
#include "t.h"
/* branch-review: front_title_menu CODE2 (4.S12)
 *   source: src/game/ui/frontend.c at phase3; case ids of tests/expected/code2/front2.txt (scripted mouse steps per case)
 *   if#1    mouse_poll_buttons(): taken menu.quit menu.create menu.load menu.loadfail menu.intro menu.hover (click on nothing); not taken menu.idle and the first step of every case
 *   case#1  0 (the intro again): menu.intro
 *   case#2  1 (load a game): menu.load menu.loadfail
 *   case#3  2 (create characters, exit 10): menu.create
 *   case#4  3 (quit, exit 0): menu.quit menu.loadfail menu.intro menu.hover; no case (selected -1): menu.hover (click at 0x1a0)
 *   if#2    done (save_screen_load() == 0): taken menu.load; not taken menu.loadfail
 *   if#3    g_mouse == last_x && g_mouse_col == last_y: both equal menu.idle (-1,-1) menu.hover (step 2); x equal, y not menu.hover (0x100,0x50); x differs menu.quit
 *   loop#1  for item < 4: early exit on a hit menu.quit (item 3) menu.hover (0x11d item 0, 0x11e item 1); exit at the bound menu.hover (0x1a0) menu.idle (400)
 *   if#4    last_x <= g_title_menu_items[item].right_edge: taken menu.hover (0x11d, the edge of item 0); not taken menu.hover (0x11e for item 0)
 *   if#5    hover == selected: taken menu.idle (400: -1 and -1) menu.hover (0x100,0x50); not taken menu.quit
 *   if#6    hover != -1: taken menu.quit; not taken menu.hover (0x1a0: the panel alone)
 *   loop#2  do ... while (done != 1): exit menu.load; the other cases leave by game_exit (menu.quit menu.create) or at the end of the script (menu.idle)
 *   if#7    selected != 1 (after the loop): not taken menu.load; unreached: taken - done is set only in case 1, where selected is 1 and the continue skips the hover update (the mutant of +0x30a, fading at the exit, is killed by menu.load)
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 */
/* branch-review: front_recolour_cursor CODE2 (4.S12)
 *   source: src/game/ui/frontend.c at phase3; case ids of tests/expected/code2/front2.txt
 *   loop#1  for colour < 256: exit at the bound recolour (the map CRC and its entries) menu.quit; no early exit
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 *   4.V4: the drawing calls gfx_sprite_remap -> gfx_image_remap (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 1 of 1 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 */
/* branch-review: cursor_reload_shapes CODE2 (4.S12)
 *   source: src/game/ui/frontend.c at phase3; case ids of tests/expected/code2/front2.txt
 *   none:   straight-line code (reload: the shape table equals its resource)
 *   mutate-branches: 0 of 0 killed (CONFIG=reference; no conditional jump)
 */
/* branch-review: front_draw_title_screen CODE2 (4.S12)
 *   source: src/game/ui/frontend.c at phase3; case ids of tests/expected/code2/front2.txt
 *   none:   straight-line code (menu.quit: the five pictures, the version text, present, show_back)
 *   mutate-branches: 0 of 0 killed (CONFIG=reference; no conditional jump)
 */
/* covers: front_title_menu front_recolour_cursor cursor_reload_shapes front_draw_title_screen */
extern void front_title_menu(void), front_recolour_cursor(void), cursor_reload_shapes(void);
extern unsigned char g_palette[768], g_opt_music, g_opt_sound, g_cursor_page, g_cursor_shapes[0x1614];
extern char g_text_buf[];
extern int g_draw_page, g_res_base_hud, g_saved_opt_music, g_saved_opt_sound;
extern short g_mouse, g_mouse_col;

static char L[3000]; static unsigned long lcrc; static int ln;
static void R(const char *fmt, ...)
{
    char b[160]; va_list a; int n;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a); lcrc = t_crc(lcrc, b, (unsigned)n + 1); ln++;
    if (strlen(L) + (unsigned)n + 2 < sizeof L) { if (L[0]) strcat(L, " "); strcat(L, b); }
}
static void emit(const char *tag)
{
    if (strlen(L) < 1200) t_line("%s calls=%d log:%s", tag, ln, L);
    else t_line("%s calls=%d crc=%08lx head:%.700s", tag, ln, lcrc, L);
    L[0] = 0; ln = 0; lcrc = 0;
}

static jmp_buf jb; static const short *step; static int nsteps, at, load_result;
static unsigned char shapes_res[0x1614];
int mouse_poll_buttons(void)
{
    if (at >= nsteps) { R("end"); longjmp(jb, 1); }
    g_mouse = step[at * 3]; g_mouse_col = step[at * 3 + 1]; at++;
    R("poll(%d,%d)=%d", g_mouse, g_mouse_col, step[at * 3 - 1]);
    return step[at * 3 - 1];
}
void game_exit(int c) { R("exit(%d)", c); longjmp(jb, 2); }
int save_screen_load(void) { R("load=%d", load_result); return load_result; }
void mouse_init_cursor(void) { R("init_cursor"); }
void cursor_show(void) { R("show"); }
void cursor_hide(void) { R("hide"); }
void pf_video_sprite_remap(int n, unsigned char *map, unsigned char *pic)
{
    R("remap(%d,%s,%s,%08lx)", n, map == (unsigned char *)g_text_buf ? "text_buf" : "?", pic == g_cursor_shapes ? "shapes" : "?", t_crc(0, map, 256));
}
void *res_get(int r, int g) { R("res_get(%d,%d)", r - g_res_base_hud, g); return shapes_res; }
int cine_play(int n) { R("cine(%d)", n); return 0; }
void gfx_set_palette(unsigned char *p) { R("setpal(%d)", p == g_palette); }
void pal_load(unsigned char *p, int a, int b, char *name, int n) { R("palload(%d,%d,%d,%s,%d)", p == g_palette, a, b, name, n); }
void pal_fade_in(unsigned char *p, int a, int b, unsigned char r, unsigned char g, unsigned char bl) { R("fadein(%d,%d,%d,%d,%d,%d)", p == g_palette, a, b, r, g, bl); }
void pal_fade_out(unsigned char *p, int a, int b, unsigned char r, unsigned char g, unsigned char bl) { R("fadeout(%d,%d,%d,%d,%d,%d)", p == g_palette, a, b, r, g, bl); }
void gfx_clear_both_pages(void) { R("clear"); }
void snd_music_stop(void) { R("music_stop"); }
void gfx_set_draw_page(int p) { R("page(%d)", p); }
void gfx_draw_resource_picture(int x, int y, int r, int f) { R("pic(%d,%d,%d,%d)", x, y, r - g_res_base_hud, f); }
void text_draw_at(int y, int x, char *s, int f) { R("text(%d,%d,%s,%d)", y, x, s, f); }
void gfx_present_page(void) { R("present"); }
void gfx_page_show_back(void) { R("show_back"); }

static void menu(const char *tag, const short *s, int n, int load)
{
    char t[80]; int r;
    step = s; nsteps = n; at = 0; load_result = load;
    g_draw_page = 0; g_cursor_page = 7; g_opt_music = 0; g_opt_sound = 0; g_saved_opt_music = 1; g_saved_opt_sound = 1;
    memset(g_cursor_shapes, 0x5a, sizeof g_cursor_shapes); memset(g_palette, 0x33, 768);
    L[0] = 0; ln = 0; lcrc = 0;
    r = setjmp(jb);
    if (!r) front_title_menu();
    sprintf(t, "%s left=%s steps=%d", tag, r == 0 ? "returned" : r == 1 ? "script" : "exit", at); emit(t);
    t_line("  after: music=%d sound=%d cursor_page=%d page=%d shapes=%08lx palette=%08lx", g_opt_music, g_opt_sound, g_cursor_page, g_draw_page,
           t_crc(0, g_cursor_shapes, sizeof g_cursor_shapes), t_crc(0, g_palette, 768));
}

#define N(a) (int)(sizeof a / sizeof a[0] / 3)
static const short s_quit[] = { 0x150, 0x40, 0, 0x150, 0x40, 1 };
static const short s_create[] = { 0x130, 0x40, 0, 0x130, 0x40, 1 };
static const short s_load[] = { 0x125, 0x40, 0, 0x125, 0x40, 1 };
static const short s_loadfail[] = { 0x125, 0x40, 0, 0x125, 0x40, 1, 0x150, 0x40, 0, 0x150, 0x40, 1 };
static const short s_intro[] = { 0x100, 0x40, 0, 0x100, 0x40, 1, 0x100, 0x40, 0, 0x150, 0x40, 0, 0x150, 0x40, 1 };
static const short s_hover[] = { 0x100, 0x40, 0, 0x100, 0x40, 0, 0x100, 0x50, 0, 0x11d, 0x50, 0, 0x11e, 0x50, 0, 0x1a0, 0x50, 0, 0x1a0, 0x50, 1,
                                 0x12c, 0x50, 0, 0x13d, 0x60, 0, 0x18f, 0x60, 0, 0x18f, 0x60, 1 };
static const short s_idle[] = { -1, -1, 0, 0x190, 0, 0 };

int main(void)
{
    int k;
    t_stub_counting = 1; g_res_base_hud = 2000;
    for (k = 0; k < (int)sizeof shapes_res; k++) shapes_res[k] = (unsigned char)(k * 7 + 3);
    /* ---- front_recolour_cursor alone: the map (identity but for 19 entries) */
    memset(g_text_buf, 0xee, 177);
    front_recolour_cursor(); emit("recolour");
    t_line("  map: [0]=%d [8]=%d [0x53]=%d [0x5c]=%d [0xb0]=%d [0xff]=%d", (unsigned char)g_text_buf[0], (unsigned char)g_text_buf[8],
           (unsigned char)g_text_buf[0x53], (unsigned char)g_text_buf[0x5c], (unsigned char)g_text_buf[0xb0], ((unsigned char *)g_text_buf)[0xff]);
    /* ---- cursor_reload_shapes */
    memset(g_cursor_shapes, 0, sizeof g_cursor_shapes);
    cursor_reload_shapes(); emit("reload");
    t_line("  shapes=%08lx resource=%08lx", t_crc(0, g_cursor_shapes, sizeof g_cursor_shapes), t_crc(0, shapes_res, sizeof shapes_res));
    /* ---- front_title_menu */
    menu("menu.quit", s_quit, N(s_quit), 0);
    menu("menu.create", s_create, N(s_create), 0);
    menu("menu.load", s_load, N(s_load), 0);
    menu("menu.loadfail", s_loadfail, N(s_loadfail), 1);
    menu("menu.intro", s_intro, N(s_intro), 0);
    menu("menu.hover", s_hover, N(s_hover), 0);
    menu("menu.idle", s_idle, N(s_idle), 0);
    t_stub_report(); t_check("stub report above", 1, 1);
    return t_done();
}
