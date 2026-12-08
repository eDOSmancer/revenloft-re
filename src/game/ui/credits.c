/* @modular CODE2 */
#include "c2state.h"
/* @fragment CODE2:m1ea90:2 */
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2svc.h"
#include "c2snd.h"
#include "c2res.h"
#include "c2text.h"
#include "c2world.h"
/* End-game credits: a scrolling list of centred text lines over the credits backdrop.
   Entry point: credits_run (never returns; it ends the program). */
#define CREDITS_LINE_SIZE 0x50  /* bytes per line buffer; 17 lines are visible */

#include <string.h>

/* Allocates and clears the 17 line buffers. */
void credits_alloc_lines(void)
{
    int i;
    for (i = 0; i < 17; i++) {
        P32_SET(g_credits_lines[i], eng_mem_alloc(CREDITS_LINE_SIZE));
        memset(P32_GET(g_credits_lines[i]), 0, CREDITS_LINE_SIZE);
    }
}

/* Frees the 17 line buffers (credits_run frees them inline instead; this helper is not called). */
void credits_free_lines(void) { int k; for (k = 0; k < 17; k++) eng_mem_free(P32_GET(g_credits_lines[k])); }

/* Scrolls the line buffers up by one and loads the text of credits line (line_no mod 192) into the last
   buffer (resource string 0x371 + line number). */
void credits_scroll_in_line(int line_no)
{
    int k;
    line_no %= 0xc0;
    for (k = 0; k < 16; k++) strcpy(P32_GET(g_credits_lines[k]), P32_GET(g_credits_lines[k + 1]));
    res_string_get(P32_GET(g_credits_lines[16]), line_no + 0x371);
}

/* Scroll position scroll (in pixels of a 16 px line height). Every 16 pixels the buffers are scrolled up and the
   next text line is loaded. With draw set, the 17 lines are drawn centred (x = 160 - width / 2), each
   at y = 82 - scroll mod 16 + 16 * index, and lines flagged in g_credits_underline get a 1 px underline
   (colour 0x1b) 12 px below the text. */
void credits_draw_lines(int scroll, int draw)
{
    int k, line, y, half_width, x;
    if (scroll % 16 == 0) credits_scroll_in_line(scroll / 16 + 16);
    if (draw) {
        line = scroll / 16;
        for (k = 0; k < 17; k++, line++) {
            half_width = text_width(P32_GET(g_credits_lines[k]), 5) / 2;
            x = 0xa0 - half_width;
            y = 0x52 - scroll % 16 + k * 16;
            text_draw_at(y, x, P32_GET(g_credits_lines[k]), 5);
            if (g_credits_underline[line % 0xc0]) gfx_vline(y + 12, x, half_width * 2 + 1, 0x1b);
        }
    }
}

/* The end-game credits: draws the backdrop on both pages, fades the COLORS palette in with a sound effect,
   then scrolls the text (counter wraps at 0xc00) until a mouse click or key press. Fades music and screen out,
   clears both pages and exits the game. */
#include "snd.h"
void credits_run(void)
{
    struct eng_event ev;
    int scroll, k;
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, 0, 0, gd->res_base_hud + 0x65, 0);
    gfx_draw_res(0, 0xc8, 0, gd->res_base_hud + 0x66, 0);
    gfx_rect_fill(0xec, 0x53, 0xa0, 0x78, 0);
    gfx_page_duplicate(g_draw_page ^ 1);
    g_draw_page ^= 1;
    pal_load(g_palette, 0, 0xd, "COLORS", 0x100);
    pal_fill(g_palette, 0x90, 0, 0, 0, 0x6f);
    gfx_set_palette(g_palette);
    pal_load(g_palette, 0, 0xd, "COLORS", 0x100);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, 0, 0, gd->res_base_hud + 0x65, 0);
    gfx_draw_res(0, 0xc8, 0, gd->res_base_hud + 0x66, 0);
    gfx_page_duplicate(g_draw_page ^ 1);
    g_draw_page ^= 1;
    snd_sfx_play(gd->snd_base_ui + 0x11);
    pal_fade_in(g_palette, 0x90, 0xff, 0, 0, 0);
    scroll = 0xaf0;
    credits_alloc_lines();
    while (!mouse_poll_buttons() && !eng_next_event(&ev, ENG_EVENT_PEEK)) {
        clock_frame_mark();
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(0, 0, 0, gd->res_base_hud + 0x65, 0);
        gfx_draw_res(0, 0xc8, 0, gd->res_base_hud + 0x66, 0);
        credits_draw_lines(scroll, 1);
        scroll++;
        gfx_rect_copy(g_draw_page ^ 1, 0x52, 0, 0x52, 0, 0xec, 0x140);
        scroll %= 0xc00;
        credits_draw_lines(scroll, 0);
        scroll++;
        scroll %= 0xc00;
        clock_wait_ticks(1, 0);
    }
    for (k = 0; k < 0x11; k++) eng_mem_free(P32_GET(g_credits_lines[k]));
    snd_music_fade_out(0x9c4);
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    snd_music_wait_fade();
    snd_music_stop();
    gfx_clear_both_pages();
    game_exit(0);
}
