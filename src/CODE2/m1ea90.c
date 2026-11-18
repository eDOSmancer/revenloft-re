#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
void *g_credits_lines[17];
/* BSS end */
/* Module: credits_alloc_lines, credits_free_lines, credits_scroll_in_line, credits_draw_lines, credits_run */
/* ---- from build/var/mod/parts/p1ea90.c */
/* credits_alloc_lines @ 0001ea90 */
extern void *mem_alloc(int); void *memset(void *, int, unsigned);
extern void *g_credits_lines[17];
void credits_alloc_lines(void)
{
    int i;
    for (i = 0; i < 17; i++) {
        g_credits_lines[i] = mem_alloc(0x50);
        memset(g_credits_lines[i], 0, 0x50);
    }
}

/* ---- from build/var/mod/parts/p1eabc.c */
/* credits_free_lines @ 0001eabc: free the 17 buffers */
extern void mem_free(void *); extern void *g_credits_lines[17];
void credits_free_lines(void) { int k; for (k = 0; k < 17; k++) mem_free(g_credits_lines[k]); }

/* ---- from build/var/mod/parts/p1ead8.c */
/* credits_scroll_in_line @ 0001ead8: scroll the message lines up and load a new last line */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern void res_string_get(void *, int);
extern char *g_credits_lines[17];
void credits_scroll_in_line(int n)
{
    int k;
    n %= 0xc0;
    for (k = 0; k < 16; k++) strcpy(g_credits_lines[k], g_credits_lines[k + 1]);
    res_string_get(g_credits_lines[16], n + 0x371);
}

/* ---- from build/var/mod/parts/p1eb3c.c */
/* credits_draw_lines: y is computed from k in each iteration (with the start value set before the loop), which keeps y + 12 from becoming a separate induction variable */
/* credits_draw_lines @ 0001eb3c: scroll and redraw the seventeen message lines */
extern void credits_scroll_in_line(int), text_draw_at(int, int, char *, int), pf_video_draw_line(int, int, int, int, int); extern int text_width(char *, int);
extern char *g_credits_lines[17]; extern unsigned char g_credits_underline[];
void credits_draw_lines(int n, int flag)
{
    int k, line, y, w, xl, yb;
    if (n % 16 == 0) credits_scroll_in_line(n / 16 + 16);
    if (flag) {
        y = 0x52 - n % 16;
        line = n / 16;
        for (k = 0; k < 17; k++) {
            w = text_width(g_credits_lines[k], 5) / 2;
            xl = 0xa0 - w;
            y = 0x52 - n % 16 + k * 16;
            text_draw_at(y, xl, g_credits_lines[k], 5);
            if (g_credits_underline[line % 0xc0]) { yb = y + 12; pf_video_draw_line(yb, xl, yb, w + 0xa0, 0x1b); }
            line++;
        }
    }
}

/* ---- from build/var/mod/parts/p1ec1c.c */
/* credits_run @ 0001ec1c: the end-game credits scroll: fade the COLORS palette in, scroll the text until a click or key, then clean up */
#include "snd.h"
extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), pf_video_fill_rect(int, int, int, int, int), pf_video_copy_page(int), pal_load(unsigned char *, int, int, char *, int), pal_fill(char *, int, char, char, char, int), gfx_set_palette(unsigned char *), pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), credits_alloc_lines(void), sys_frame_mark(void), credits_draw_lines(int, int), pf_video_copy_rect(int, int, int, int, int, int, int), sys_wait_ticks(unsigned, int), pal_fade_out(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), gfx_clear_both_pages(void), game_exit(int);
extern int mouse_poll_buttons(void), pf_key_peek(void);
extern int g_draw_page, g_res_base_hud, g_snd_base_ui; extern unsigned char g_palette[]; extern void *g_credits_lines[17];
void credits_run(void)
{
    int t, k;
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, 0, 0, g_res_base_hud + 0x65, 0);
    gfx_draw_res(0, 0xc8, 0, g_res_base_hud + 0x66, 0);
    pf_video_fill_rect(0xec, 0x53, 0xa0, 0x78, 0);
    pf_video_copy_page(g_draw_page ^ 1);
    g_draw_page ^= 1;
    pal_load(g_palette, 0, 0xd, "COLORS", 0x100);
    pal_fill(g_palette, 0x90, 0, 0, 0, 0x6f);
    gfx_set_palette(g_palette);
    pal_load(g_palette, 0, 0xd, "COLORS", 0x100);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, 0, 0, g_res_base_hud + 0x65, 0);
    gfx_draw_res(0, 0xc8, 0, g_res_base_hud + 0x66, 0);
    pf_video_copy_page(g_draw_page ^ 1);
    g_draw_page ^= 1;
    snd_sfx_play(g_snd_base_ui + 0x11);
    pal_fade_in(g_palette, 0x90, 0xff, 0, 0, 0);
    t = 0xaf0;
    credits_alloc_lines();
    while (!mouse_poll_buttons() && !pf_key_peek()) {
        sys_frame_mark();
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(0, 0, 0, g_res_base_hud + 0x65, 0);
        gfx_draw_res(0, 0xc8, 0, g_res_base_hud + 0x66, 0);
        credits_draw_lines(t, 1);
        t++;
        pf_video_copy_rect(g_draw_page ^ 1, 0x52, 0, 0x52, 0, 0xec, 0x140);
        t %= 0xc00;
        credits_draw_lines(t, 0);
        t++;
        t %= 0xc00;
        sys_wait_ticks(1, 0);
    }
    for (k = 0; k < 0x11; k++) mem_free(g_credits_lines[k]);
    snd_music_fade_out(0x9c4);
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    snd_music_wait_fade();
    snd_music_stop();
    gfx_clear_both_pages();
    game_exit(0);
}

/* ---- module data _DATA 00056cd8-00056d98 (docs/data/dataown.CODE2.csv: inferred), generated by tools/data2c.py */
unsigned char g_credits_underline[192] = {
    1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0,
    0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1,
    0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1,
    0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0,
    0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0,
    0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0,
    1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0,
    0, 0, 1, 0, 0, 0, 0, 1
};
/* ---- end of module data _DATA */
