/* Class 3 unit test (driver-side fakes with a log), CODE.2 (docs/REFACTOR.md, section 5.5; written for step 3.3, whose
   change of the tick reads these two functions need a test that runs them first): the timed parts of the front end
   m28d90 (src/game/ui/frontend.c; unmodified objects).  Everything outside the module is a driver-side fake that logs its
   arguments together with the virtual clock; the functions of the module that these call (front_animate_title_logo,
   front_title_menu) are the real ones.
   pf_ticks         the virtual clock: every read advances it by one (the busy waits of both functions end
                    deterministically); the log shows the clock at every logged call, so each wait's length is visible
   pf_key_peek      Esc (0x1b) once the clock has reached esc_at, else 0
   front_intro_and_title  the config flag +0x72 set (nothing played) / clear with: the opening cinematic skipped, the
                    second cinematic skipped, nothing skipped, Esc during each of the four timed title cards; the title
                    menu at the end is left at its first call (mouse_init_cursor jumps back)
   front_play_title_animation  (no caller in the game) all 82 frames, and Esc during frame 0 and frame 3 */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include "t.h"
#include "p32.h"
/* branch-review: front_intro_and_title CODE2 (4.V2)
 *   source: src/game/ui/frontend.c at phase3; case ids of tests/expected/code2/front1.txt (every result line of this function has the id intro; the line's tag follows in quotes)
 *   if#1    !g_cfg[0x72]: taken intro ("intro played", "intro cine0 skipped"); not taken intro ("intro asked": nothing played, straight to the title menu)
 *   if#2    !skipped after cine_play(0): taken intro ("intro cine12 skipped": page(0) .. cine(12)); not taken intro ("intro cine0 skipped": cine(0)=1, straight to the fade out)
 *   if#3    !skipped (card 0): taken intro ("intro played", "intro esc card0"); not taken intro ("intro cine12 skipped": cine(12)=1, no music(44))
 *   loop#1  while (deadline > clock_ticks()) card 0: exit at the deadline intro ("intro played": 1001 .. 1121); early exit (break) intro ("intro esc card0": 1064; "intro esc at once": 1002)
 *   if#4    eng_key_peek() == KEY_ESCAPE (card 0): taken intro ("intro esc card0", "intro esc at once"); not taken intro ("intro played")
 *   if#5    !skipped (card 1): taken intro ("intro played", "intro esc card1"); not taken intro ("intro esc card0": no pic(138,36,80,0))
 *   loop#2  while (deadline > clock_ticks()) card 1: exit at the deadline intro ("intro played": 1122 .. 1228); early exit intro ("intro esc card1": 1184)
 *   if#6    eng_key_peek() == KEY_ESCAPE (card 1): taken intro ("intro esc card1"); not taken intro ("intro played")
 *   if#7    !skipped (card 2): taken intro ("intro played", "intro esc card2"); not taken intro ("intro esc card1": no palload(..,9,..))
 *   loop#3  while (deadline > clock_ticks()) card 2: exit at the deadline intro ("intro played": 1229 .. 1350); early exit intro ("intro esc card2": 1296)
 *   if#8    eng_key_peek() == KEY_ESCAPE (card 2): taken intro ("intro esc card2"); not taken intro ("intro played")
 *   if#9    !skipped (title background): taken intro ("intro played", "intro esc card3"); not taken intro ("intro esc card2": no pic(0,0,82,0))
 *   loop#4  while (deadline > clock_ticks()) title background: exit at the deadline intro ("intro played": 1351 .. 1406); early exit intro ("intro esc card3": 1368)
 *   if#10   eng_key_peek() == KEY_ESCAPE (background): taken intro ("intro esc card3"); not taken intro ("intro played")
 *   if#11   !skipped -> front_animate_title_logo: taken intro ("intro played": the strips animation); not taken intro ("intro esc card3", "intro cine0 skipped": music_stop)
 *   mutate-branches: 15 of 15 killed (CONFIG=reference)
 */
/* branch-review: front_play_title_animation CODE2 (4.V2)
 *   source: src/game/ui/frontend.c at phase3; case ids of tests/expected/code2/front1.txt (every result line of this function has the id animation; the line's tag follows in quotes)
 *   loop#1  for (frame = 0; frame < 0x52; frame++): exit at the bound animation ("animation all frames returned=0", calls=332); early exit (if (skipped) break) animation ("animation esc frame 0", "animation esc frame 3")
 *   if#1    frame == 0: taken animation ("animation all frames": blit 0:00, wait(18,0), fadein); not taken animation ("animation all frames": frames 1.., blit n:ff)
 *   loop#2  while (frame_end > clock_ticks()): exit at the frame end animation ("animation all frames": 5001 .. 5019 ..); early exit (break on Esc) animation ("animation esc frame 0": clock 5005; "animation esc frame 3")
 *   if#2    eng_key_peek() == KEY_ESCAPE: taken animation ("animation esc frame 0", "animation esc frame 3"); not taken animation ("animation all frames")
 *   if#3    skipped (break): taken animation ("animation esc frame 0", "animation esc frame 3" returned=1); not taken animation ("animation all frames" returned=0)
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 *   4.V4: the drawing calls gfx_blit, gfx_copy_page -> gfx_image_blit, gfx_page_duplicate (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 6 of 6 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 */
/* branch-review: front_animate_title_logo CODE2 (4.G3)
 *   source: src/game/ui/frontend.c at phase3; case ids of tests/expected/code2/front1.txt (the function runs in "intro played" only: the
 *   14 frames of the logo strips are in its call log, calls=141 crc=)
 *   loop#1  step < 15: exit at the bound intro ("intro played": 14 frames); no early exit
 *   loop#2  logo < 4 (the positions): exit at the bound intro ("intro played"); no early exit
 *   loop#3  logo < 4 (gfx_draw_res_strips): exit at the bound intro ("intro played": four strips per frame); no early exit
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* covers: front_intro_and_title front_play_title_animation front_animate_title_logo */
extern void front_intro_and_title(void); extern int front_play_title_animation(void);
extern unsigned char g_palette[768], g_opt_music, g_opt_sound; extern P32T(uchar) g_cfg;
extern int g_draw_page, g_res_base_hud, g_saved_opt_music, g_saved_opt_sound;

static char L[3000]; static unsigned long lcrc; static int ln;
static unsigned long clk; static unsigned long esc_at; static long peeks;
static void R(const char *fmt, ...)
{
    char b[120]; va_list a; int n;
    n = sprintf(b, "%lu:", clk); va_start(a, fmt); n += vsprintf(b + n, fmt, a); va_end(a); lcrc = t_crc(lcrc, b, (unsigned)n + 1); ln++;
    if (strlen(L) + (unsigned)n + 2 < sizeof L) { if (L[0]) strcat(L, " "); strcat(L, b); }
}
static void emit(const char *tag, int head)
{
    if ((int)strlen(L) <= head) t_line("%s calls=%d peeks=%ld clock=%lu log:%s", tag, ln, peeks, clk, L);
    else t_line("%s calls=%d peeks=%ld clock=%lu crc=%08lx head:%.*s", tag, ln, peeks, clk, lcrc, head, L);
    L[0] = 0; ln = 0; lcrc = 0;
}
static jmp_buf jb; static int armed, cine_result[2], cine_calls;
static unsigned char images[0x52][16];

unsigned pf_ticks(void) { return (unsigned)++clk; }
int pf_key_peek(void) { peeks++; return clk >= esc_at ? 0x1b : 0; }
void sys_quit_enable(void) { R("quit_enable"); }
void clock_frame_mark(void) { R("mark"); }
void clock_wait_ticks(unsigned t, int f) { R("wait(%u,%d)", t, f); }
void gfx_set_palette(unsigned char *p) { R("setpal(%d)", p == g_palette); }
void pal_load(unsigned char *p, int a, int b, char *name, int n) { R("palload(%d,%d,%d,%s,%d)", p == g_palette, a, b, name, n); }
void pal_fade_in(unsigned char *p, int a, int b, unsigned char r, unsigned char g, unsigned char bl) { R("fadein(%d,%d,%d,%d,%d,%d)", p == g_palette, a, b, r, g, bl); }
void pal_fade_out(unsigned char *p, int a, int b, unsigned char r, unsigned char g, unsigned char bl) { R("fadeout(%d,%d,%d,%d,%d,%d)", p == g_palette, a, b, r, g, bl); }
void gfx_set_draw_page(int p) { R("page(%d)", p); }
void gfx_set_show_page(int p) { R("show(%d)", p); }
void gfx_clear_both_pages(void) { R("clear"); }
int cine_play(int n) { int r = cine_result[cine_calls++ & 1]; R("cine(%d)=%d", n, r); return r; }
void snd_music_stop(void) { R("music_stop"); }
void snd_music_play_fade(int a, int b, int c) { R("music(%d,%d,%d)", a, b, c); }
void gfx_draw_resource_picture(int x, int y, int r, int f) { R("pic(%d,%d,%d,%d)", x, y, r - g_res_base_hud, f); }
void gfx_draw_res_strips(int x, int y, int r, int f) { R("strips(%d,%d,%d,%d)", x, y, r - g_res_base_hud, f); }
void res_load(int r, int g) { R("res_load(%d,%d)", r - g_res_base_hud, g); }
unsigned char *res_get(int r, int g) { int k = r - g_res_base_hud - 0x7e; R("res_get(%d,%d)", r - g_res_base_hud, g); return images[k >= 0 && k < 0x52 ? k : 0]; }
void pf_video_blit(int a, int b, int c, unsigned char *p) { R("blit(%d,%d,%d,%d:%02x)", a, b, c, (int)(p - images[0]) / 16, p[8]); }
void pf_video_copy_page(int p) { R("copy_page(%d)", p); }
void mouse_init_cursor(void) { R("title_menu"); if (armed) { armed = 0; longjmp(jb, 1); } }

static void intro(const char *tag, int asked, int cine0, int cine1, unsigned long esc)
{
    static unsigned char cfg[256];
    memset(cfg, 0, sizeof cfg); cfg[0x72] = (unsigned char)asked; P32_SET(g_cfg, cfg);
    clk = 1000; esc_at = esc ? 1000 + esc : 0xffffffffUL; peeks = 0; cine_result[0] = cine0; cine_result[1] = cine1; cine_calls = 0;
    g_draw_page = 0; g_opt_music = 0; g_opt_sound = 2; g_saved_opt_music = g_saved_opt_sound = -1;
    L[0] = 0; ln = 0; lcrc = 0; armed = 1;
    if (!setjmp(jb)) front_intro_and_title();
    t_check("intro left at the title menu", armed, 0); armed = 0;
    emit(tag, 2400);
    t_line("  after: music=%d sound=%d saved=%d,%d page=%d", g_opt_music, g_opt_sound, g_saved_opt_music, g_saved_opt_sound, g_draw_page);
}
static void animation(const char *tag, unsigned long esc)
{
    int r, k;
    memset(images, 0, sizeof images); for (k = 0; k < 0x52; k++) images[k][8] = (unsigned char)k;
    clk = 5000; esc_at = esc ? 5000 + esc : 0xffffffffUL; peeks = 0; g_draw_page = 1;
    L[0] = 0; ln = 0; lcrc = 0;
    r = front_play_title_animation();
    { char t[60]; sprintf(t, "%s returned=%d", tag, r); emit(t, 900); }
}

int main(void)
{
    t_stub_counting = 1; g_res_base_hud = 2000;
    /* ---- front_intro_and_title */
    intro("intro asked", 1, 0, 0, 0);
    intro("intro cine0 skipped", 0, 1, 0, 0);
    intro("intro cine12 skipped", 0, 0, 1, 0);
    intro("intro played", 0, 0, 0, 0);
    intro("intro esc card0", 0, 0, 0, 0x40);
    intro("intro esc card1", 0, 0, 0, 0xb8);
    intro("intro esc card2", 0, 0, 0, 0x128);
    intro("intro esc card3", 0, 0, 0, 0x170);
    intro("intro esc at once", 0, 0, 0, 1);
    /* ---- front_play_title_animation */
    animation("animation all frames", 0);
    animation("animation esc frame 0", 5);
    animation("animation esc frame 3", 0x40);
    t_stub_report(); t_check("stub report above", 1, 1);
    return t_done();
}
