/* Trigger scripts through their UI, CODE.2 (docs/REFACTOR.md 6.4 step 3.11, the "before" test of the split of
   script_run_trigger): the module m10010 (trigger.c) with fakes for everything the interpreter does for the player -
   the story dialogue, the redraw, the cinematic, the missile launch (it renders), the sound effect and music calls, the
   text page (page flip, cursor, stone frame, string, text, page show) and the mouse wait - which log into lines of their
   own ("ui..."); the rule part's callees (quest flags, cell object lookup, door toggle, NPC lookup) are the fakes of the
   case generator trigcase.c and log into the result lines, with the CRC of the changed state.  The result lines are
   those trig2 prints for the rule alone. */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "t.h"
/* covers: script_run_trigger */
extern void script_run_trigger(int n);
/* the cases of trig1 / trig2: tests/game/script/trigcase.c */
#define CASES 3000
int trig_case(void); unsigned long trig_state_crc(void); extern char trig_log[1200];

static char ulog[1200]; static int ul, polls;
static void U(const char *fmt, ...)
{
    va_list a; char b[100]; int n;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a);
    if (ul + n < (int)sizeof ulog - 12) { strcpy(ulog + ul, b); ul += n; }
    else if (ul < (int)sizeof ulog - 12) { strcpy(ulog + ul, " OVERFLOW"); ul = sizeof ulog - 12; }
}
void dialogue_start_encounter(int n) { U(" dlg%d", n); }
void view_render_frame(void) { U(" render"); }
int cine_play(int n) { U(" cine%d", n); return 0; }
void missile_launch(int a, int b, int c, int d, int e) { U(" missile(%d,%d,%d,%08x,%08x)", a, b, c, d, e); }
void snd_sfx_queue(int a, int b, int c, int d) { U(" sfx(%d,%d,%d,%d)", a, b, c, d); }
void snd_music_fade_out(int a) { U(" fade(%d)", a); }
void snd_music_wait_fade(void) { U(" waitfade"); }
void snd_music_play(int a, int b) { U(" music(%d,%d)", a, b); }
void gfx_set_draw_page(unsigned char a) { U(" page(%d)", a); }
void cursor_hide(void) { U(" curoff"); }
void cursor_show(void) { U(" curon"); }
void pf_video_copy_page(int a) { U(" copy(%d)", a); }
void ui_draw_stone_frame(int a, int b, int c, int d, int e) { U(" frame(%d,%d,%d,%d,%d)", a, b, c, d, e); }
void res_string_get(unsigned char *p, int n) { U(" str(%d)", n); strcpy((char *)p, "TXT"); }
int gfx_draw_text_wrapped(int a, int b, int c, int d, int e, unsigned char *p, int f) { U(" text(%d,%d,%d,%d,%d,%s,%d)", a, b, c, d, e, p, f); return 0; }
void gfx_page_show(int a) { U(" show(%d)", a); }
void gfx_page_show_with_item(int a, short b, unsigned char c) { U(" showitem(%d,%d,%d)", a, b, c); }
int mouse_poll_buttons(void)            /* per text page: held for a while, released, pressed after some polls, released */
{
    static const unsigned char seq[] = { 1, 1, 0, 0, 0, 1, 1, 0 }; int r = seq[polls % 8];
    polls++; U(" m%d", r); return r;
}

int main(void)
{
    int n, id; unsigned long cc = 0, uc = 0, after;
    t_seed(3111);
    for (n = 0; n < CASES; n++) {
        id = trig_case(); ul = 0; ulog[0] = 0; polls = 0;
        script_run_trigger(id);
        after = trig_state_crc();
        cc = t_crc(t_crc_long(t_crc_long(cc, n), (long)after), trig_log, strlen(trig_log)); uc = t_crc(t_crc_long(uc, n), ulog, strlen(ulog));
        if (n < 40) {
            t_line("trig.%d id=%d state=%08lx log:%s", n, id, after, trig_log);
            t_line("ui.trig.%d log:%s", n, ulog);
        }
    }
    t_line("trig.crc=%08lx cases=%d", cc, CASES);
    t_line("ui.trig.crc=%08lx", uc);
    return t_done();
}
