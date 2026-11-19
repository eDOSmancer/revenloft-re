/* @fragment CODE2:m1ea90:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
void *g_credits_lines[17];
/* BSS end */
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2pf.h"
#include "c2snd.h"
/* End-game credits: a scrolling list of centred text lines over the credits backdrop.
   Entry point: credits_run (never returns; it ends the program). */
#define CREDITS_LINE_SIZE 0x50  /* bytes per line buffer; 17 lines are visible */

/* Allocates and clears the 17 line buffers. */
extern void *mem_alloc(int); void *memset(void *, int, unsigned);
extern void *g_credits_lines[17];
void credits_alloc_lines(void)
{
    int i;
    for (i = 0; i < 17; i++) {
        g_credits_lines[i] = mem_alloc(CREDITS_LINE_SIZE);
        memset(g_credits_lines[i], 0, CREDITS_LINE_SIZE);
    }
}

/* Frees the 17 line buffers (credits_run frees them inline instead; this helper is not called). */
extern void mem_free(void *); extern void *g_credits_lines[17];
void credits_free_lines(void) { int k; for (k = 0; k < 17; k++) mem_free(g_credits_lines[k]); }

/* Scrolls the line buffers up by one and loads the text of credits line (line_no mod 192) into the last
   buffer (resource string 0x371 + line number). */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern void res_string_get(void *, int);
extern char *g_credits_lines[17];
void credits_scroll_in_line(int line_no)
{
    int k;
    line_no %= 0xc0;
    for (k = 0; k < 16; k++) strcpy(g_credits_lines[k], g_credits_lines[k + 1]);
    res_string_get(g_credits_lines[16], line_no + 0x371);
}

/* Scroll position scroll (in pixels of a 16 px line height). Every 16 pixels the buffers are scrolled up and the
   next text line is loaded. With draw set, the 17 lines are drawn centred (x = 160 - width / 2), each
   at y = 82 - scroll mod 16 + 16 * index, and lines flagged in g_credits_underline get a 1 px underline
   (colour 0x1b) 12 px below the text. */
/* STANDIN: y is computed from the line index in each iteration (with a start value set before the loop); this keeps y + 12 from becoming a separate induction variable. */
extern void credits_scroll_in_line(int), text_draw_at(int, int, char *, int), pf_video_draw_line(int, int, int, int, int); extern int text_width(char *, int);
extern char *g_credits_lines[17]; extern unsigned char g_credits_underline[];
void credits_draw_lines(int scroll, int draw)
{
    int k, line, y, w, xl, yb;
    if (scroll % 16 == 0) credits_scroll_in_line(scroll / 16 + 16);
    if (draw) {
        y = 0x52 - scroll % 16;
        line = scroll / 16;
        for (k = 0; k < 17; k++) {
            w = text_width(g_credits_lines[k], 5) / 2;
            xl = 0xa0 - w;
            y = 0x52 - scroll % 16 + k * 16;
            text_draw_at(y, xl, g_credits_lines[k], 5);
            if (g_credits_underline[line % 0xc0]) { yb = y + 12; pf_video_draw_line(yb, xl, yb, w + 0xa0, 0x1b); }
            line++;
        }
    }
}

/* The end-game credits: draws the backdrop on both pages, fades the COLORS palette in with a sound effect,
   then scrolls the text (counter wraps at 0xc00) until a mouse click or key press. Fades music and screen out,
   clears both pages and exits the game. */
#include "snd.h"
extern void pf_video_copy_page(int), pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), sys_wait_ticks(unsigned, int), pal_fade_out(unsigned char *, int, int, unsigned char, unsigned char, unsigned char);

extern int g_draw_page, g_res_base_hud, g_snd_base_ui; extern unsigned char g_palette[]; extern void *g_credits_lines[17];
void credits_run(void)
{
    int scroll, k;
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
    scroll = 0xaf0;
    credits_alloc_lines();
    while (!mouse_poll_buttons() && !pf_key_peek()) {
        sys_frame_mark();
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(0, 0, 0, g_res_base_hud + 0x65, 0);
        gfx_draw_res(0, 0xc8, 0, g_res_base_hud + 0x66, 0);
        credits_draw_lines(scroll, 1);
        scroll++;
        pf_video_copy_rect(g_draw_page ^ 1, 0x52, 0, 0x52, 0, 0xec, 0x140);
        scroll %= 0xc00;
        credits_draw_lines(scroll, 0);
        scroll++;
        scroll %= 0xc00;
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

/* Per credits line (192 lines): 1 = draw an underline below it (headings). */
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
