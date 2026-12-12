/* Class 3 unit test with fakes, CODE.2 (lane 4.S12: the functions of m1ea90 had no test): the end-game credits,
   src/game/ui/credits.c, from the unmodified object with its real underline table g_credits_underline.  Everything
   outside the module is a driver-side fake that logs its arguments.
   credits_alloc_lines    the 17 line buffers: allocation size and the clearing of buffers that come back dirty
   credits_free_lines     the 17 buffers handed back in order (no caller in the game)
   credits_scroll_in_line the buffers moved up by one and the resource string of (line mod 192) loaded into the last;
                          line numbers below, at and above 192 and negative ones (C's remainder keeps the sign)
   credits_draw_lines     scroll positions on and off a 16 pixel boundary, with and without drawing, line numbers
                          that wrap past 192 (the underline table is read at line mod 192)
   credits_run            the whole screen loop ended by a click or a key after n frames (the scroll counter starts at
                          0xaf0 and wraps at 0xc00 inside the run of 0x80 frames); game_exit returns here */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* branch-review: credits_alloc_lines CODE2 (4.S12)
 *   source: src/game/ui/credits.c at phase3; case ids of tests/expected/code2/cred1.txt
 *   loop#1  for i < 17: exit at the bound alloc alloc.buffers (17 allocations, every byte cleared); no early exit
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: credits_free_lines CODE2 (4.S12)
 *   source: src/game/ui/credits.c at phase3; case ids of tests/expected/code2/cred1.txt
 *   loop#1  for k < 17: exit at the bound free (17 frees in order); no early exit
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: credits_scroll_in_line CODE2 (4.S12)
 *   source: src/game/ui/credits.c at phase3; case ids of tests/expected/code2/cred1.txt
 *   loop#1  for k < 16 (strcpy, inline: its copy loop is the other jumps): exit at the bound scroll.0 scroll.5 scroll.191 scroll.192 scroll.200 scroll.383 scroll.-1 scroll.-200; no early exit
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: credits_draw_lines CODE2 (4.S12)
 *   source: src/game/ui/credits.c at phase3; case ids of tests/expected/code2/cred1.txt
 *   if#1    scroll % 16 == 0: taken draw.0.1 draw.10.0 draw.20.1 draw.af0.1 draw.bf0.1; not taken draw.5.1 draw.5.0 draw.af7.1 draw.bff.1 draw.bff.0
 *   if#2    draw: taken draw.0.1 draw.5.1 draw.20.1 draw.af0.1 draw.af7.1 draw.bf0.1 draw.bff.1; not taken draw.5.0 draw.10.0 draw.bff.0
 *   loop#1  for k < 17: exit at the bound draw.0.1 draw.5.1 draw.af0.1 draw.bff.1 (line numbers wrap past 192 in draw.bf0.1 draw.bff.1); no early exit
 *   if#3    g_credits_underline[line % 0xc0]: taken draw.0.1 (line 0, 4) draw.bf0.1; not taken draw.0.1 (line 1) draw.af0.1
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   4.V3: the underline (if#3) through the engine's gfx_vline, faked in the driver as the platform line it draws (the
 *           logged line(...) of draw.0.1 is unchanged); the branches are those above
 */
/* branch-review: credits_run CODE2 (4.S12)
 *   source: src/game/ui/credits.c at phase3; case ids of tests/expected/code2/cred1.txt
 *   loop#1  while (!mouse_poll_buttons() && !eng_key_peek()): mouse operand ends it run.click0 run.click3 run.click144; key operand ends it run.key2; body run.click3 run.key2 run.click144 (the counter wraps at 0xc00)
 *   loop#2  for k < 0x11 (the frees): exit at the bound run.click0 run.click3 run.key2 run.click144
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 *   4.V4: the drawing calls gfx_fill_rect, gfx_copy_page, gfx_copy_rect -> gfx_rect_fill, gfx_page_duplicate, gfx_rect_copy (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 3 of 3 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 */
/* covers: credits_alloc_lines credits_free_lines credits_scroll_in_line credits_draw_lines credits_run */
extern void credits_alloc_lines(void), credits_free_lines(void), credits_scroll_in_line(int), credits_draw_lines(int, int), credits_run(void);
extern P32T(char) g_credits_lines[17]; extern unsigned char g_credits_underline[192], g_palette[];
extern int g_draw_page, g_res_base_hud, g_snd_base_ui;

static char L[1400]; static unsigned long lcrc; static int ln;
static void R(const char *fmt, ...)
{
    char b[160]; va_list a; int n;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a); lcrc = t_crc(lcrc, b, (unsigned)n + 1); ln++;
    if (strlen(L) + (unsigned)n + 2 < sizeof L) { if (L[0]) strcat(L, " "); strcat(L, b); }
}
static void emit(const char *tag)
{
    if (strlen(L) < 1000) t_line("%s calls=%d log:%s", tag, ln, L);
    else t_line("%s calls=%d crc=%08lx head:%.600s", tag, ln, lcrc, L);
    L[0] = 0; ln = 0; lcrc = 0;
}

static char pool[17][0x50]; static int nalloc;
static int bufno(void *p) { int k; for (k = 0; k < 17; k++) if (p == pool[k]) return k; return -1; }
void *pf_mem_alloc(int n) { void *p = pool[nalloc % 17]; R("alloc(%d)=%d", n, nalloc % 17); nalloc++; return p; }
void pf_mem_free(void *p) { R("free(%d)", bufno(p)); }
void res_string_get(char *dst, int id) { R("str(%d,%d)", bufno(dst), id); sprintf(dst, "S%d", id); }
int text_width(char *s, int font) { int w = (int)strlen(s) * 7 + font; R("w(%s,%d)=%d", s, font, w); return w; }
void text_draw_at(int y, int x, char *s, int font) { R("t(%d,%d,%s,%d)", y, x, s, font); }
void pf_video_draw_line(int a, int b, int c, int d, int e) { R("line(%d,%d,%d,%d,%d)", a, b, c, d, e); }
/* lane 4.V3: the engine's line along the second coordinate (src/engine/gfx/draw.c; the test gfx checks it) as the platform
   line it draws; the code of the reference calls pf_video_draw_line itself */
void gfx_vline(int a, int b, int n, unsigned char c) { pf_video_draw_line(a, b, a, b + n - 1, c); }
/* the screen loop */
static int frames, frames_to_click, by_key;
void gfx_set_draw_page(int p) { R("page(%d)", p); }
void gfx_draw_res(int f, int x, int y, int r, int k) { R("res(%d,%d,%d,%d,%d)", f, x, y, r - g_res_base_hud, k); }
void pf_video_fill_rect(int a, int b, int c, int d, int e) { R("fill(%d,%d,%d,%d,%d)", a, b, c, d, e); }
void pf_video_copy_page(int p) { R("copy_page(%d)", p); }
void pf_video_copy_rect(int a, int b, int c, int d, int e, int f, int g) { R("copy_rect(%d,%d,%d,%d,%d,%d,%d)", a, b, c, d, e, f, g); }
void pal_load(unsigned char *p, int a, int b, char *name, int n) { R("palload(%d,%d,%d,%s,%d)", p == g_palette, a, b, name, n); }
void pal_fill(unsigned char *p, int a, int b, int c, int d, int e) { R("palfill(%d,%d,%d,%d,%d,%d)", p == g_palette, a, b, c, d, e); }
void gfx_set_palette(unsigned char *p) { R("setpal(%d)", p == g_palette); }
void pal_fade_in(unsigned char *p, int a, int b, unsigned char r, unsigned char g, unsigned char bl) { R("fadein(%d,%d,%d,%d,%d,%d)", p == g_palette, a, b, r, g, bl); }
void pal_fade_out(unsigned char *p, int a, int b, unsigned char r, unsigned char g, unsigned char bl) { R("fadeout(%d,%d,%d,%d,%d,%d)", p == g_palette, a, b, r, g, bl); }
void snd_sfx_play(int s) { R("sfx(%d)", s - g_snd_base_ui); }
int mouse_poll_buttons(void) { int r = !by_key && frames >= frames_to_click; R("mouse=%d", r); return r; }
int pf_key_peek(void) { int r = by_key && frames >= frames_to_click ? 0x1b : 0; R("key=%d", r); return r; }
void clock_frame_mark(void) { R("mark"); }
void clock_wait_ticks(int t, int f) { frames++; R("wait(%d,%d)", t, f); }
void snd_music_fade_out(int t) { R("music_fade(%d)", t); }
void snd_music_wait_fade(void) { R("music_wait"); }
void snd_music_stop(void) { R("music_stop"); }
void gfx_clear_both_pages(void) { R("clear"); }
void game_exit(int c) { R("exit(%d)", c); }

static void show_lines(const char *tag)
{
    char b[400]; int k; b[0] = 0;
    for (k = 0; k < 17; k++) { if (k) strcat(b, ","); strcat(b, P32_GET(g_credits_lines[k])); }
    t_line("%s lines=%s", tag, b);
}
static void fresh(void)
{
    int k;
    for (k = 0; k < 17; k++) { memset(pool[k], 0, 0x50); sprintf(pool[k], "B%d", k); P32_SET(g_credits_lines[k], pool[k]); }
}
static void scroll(int line_no) { char t[40]; R("scroll"); credits_scroll_in_line(line_no); sprintf(t, "scroll.%d", line_no); emit(t); show_lines("  after"); }
static void draw(int pos, int on) { char t[40]; credits_draw_lines(pos, on); sprintf(t, "draw.%x.%d", pos, on); emit(t); show_lines("  after"); }
static void run(const char *tag, int n, int key)
{
    char t[60];
    fresh(); nalloc = 0; frames = 0; frames_to_click = n; by_key = key; g_draw_page = 1;
    credits_run();
    sprintf(t, "%s frames=%d page=%d", tag, frames, g_draw_page); emit(t);
    show_lines("  after");
}

int main(void)
{
    int k, dirty;
    t_stub_counting = 1; g_res_base_hud = 3000; g_snd_base_ui = 500;
    /* ---- credits_alloc_lines: the buffers come back dirty, every byte is cleared */
    memset(pool, 0xa5, sizeof pool); nalloc = 0;
    credits_alloc_lines();
    for (dirty = 0, k = 0; k < 17 * 0x50; k++) dirty += ((char *)pool)[k] != 0;
    emit("alloc");
    t_line("alloc.buffers %d,%d,%d dirty=%d", bufno(P32_GET(g_credits_lines[0])), bufno(P32_GET(g_credits_lines[8])), bufno(P32_GET(g_credits_lines[16])), dirty);
    /* ---- credits_free_lines */
    fresh(); credits_free_lines(); emit("free");
    /* ---- credits_scroll_in_line */
    fresh(); scroll(0); scroll(5); scroll(191); scroll(192); scroll(200); scroll(383); scroll(-1); scroll(-200);
    /* ---- credits_draw_lines */
    fresh(); draw(0, 1); draw(5, 1); draw(5, 0); draw(16, 0); draw(32, 1); draw(0xaf0, 1); draw(0xaf7, 1); draw(0xbf0, 1); draw(0xbff, 1); draw(0xbff, 0);
    /* ---- credits_run */
    run("run.click0", 0, 0);
    run("run.click3", 3, 0);
    run("run.key2", 2, 1);
    run("run.click144", 0x90, 0);
    t_stub_report(); t_check("stub report above", 1, 1);
    return t_done();
}
