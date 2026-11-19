/* Spell target pickers through their UI, CODE.2 (docs/REFACTOR.md 6.4 step 3.11, the "before" test of the split of
   spell_pick_direction and spell_pick_monster): the module m186c4 (cast.c) with fakes for the prompt, the page flip,
   the mouse (a press per click of the case, then its release), the key poll and the click queue; the hostile type
   predicate and the sprite screen box answer from the case (tgtcase.c).  Per case the picked value; the calls of
   the UI fakes go to lines of their own ("ui..."), so the result lines are those tgt2 prints for the rules alone. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* the cases of tgt1 / tgt2: tests/game/spells/tgtcase.c */
extern unsigned char g_view_draw_list[17600], g_monsters[2200];
extern unsigned short g_view_draw_count[2];
extern int g_draw_page, g_party_facing;
#define DIR_CASES 400
#define MON_CASES 500
struct tgt_click { short x, y, buttons; };
struct tgt_case { int mode, step, facing, nclicks; struct tgt_click click[6]; };
extern struct tgt_case tc;
void tgt_dir_case(void), tgt_mon_case(void);
/* covers: spell_pick_direction spell_pick_monster */
extern int spell_pick_direction(int), spell_pick_monster(void);
extern short g_mouse, g_mouse_col;   /* the buttons word follows g_mouse_col (the picker reads the mouse record x, y, buttons); not imported by the module, so it is written through g_mouse_col */

static char ulog[600]; static int polls, nextclick;
static void ul(const char *s) { if (strlen(ulog) + strlen(s) < sizeof ulog - 1) strcat(ulog, s); }
int mouse_poll_buttons(void)
{
    struct tgt_click *c;
    if (!(polls++ & 1)) return 0;
    c = &tc.click[nextclick < tc.nclicks ? nextclick : tc.nclicks - 1]; nextclick++;
    g_mouse = c->x; g_mouse_col = c->y; (&g_mouse_col)[1] = c->buttons;
    return c->buttons;
}
int pf_key_peek(void) { ul(" key"); return 0; }
void hud_msg_post(char *s) { char b[100]; sprintf(b, " msg[%.60s]", s); ul(b); }
void hud_msg_draw(void) { ul(" msgdraw"); }
void hud_msg_expire(void) { ul(" msgexp"); }
void gfx_page_show_back(void) { ul(" showback"); }
void ui_click_flush(void) { ul(" clickflush"); }

int main(void)
{
    int n, r; long sum = 0; unsigned long cc = 0, uc = 0;
    t_seed(3110);
    for (n = 0; n < DIR_CASES; n++) {
        tgt_dir_case(); ulog[0] = 0; polls = 0; nextclick = 0;
        r = spell_pick_direction(tc.mode);
        sum += r; cc = t_crc_long(t_crc_long(cc, n), r); uc = t_crc(t_crc_long(uc, polls), ulog, strlen(ulog));
        if (n < 16) {
            t_line("dir.%d mode=%d step=%d facing=%d clicks=%d last=(%d,%d) -> %d", n, tc.mode, tc.step, tc.facing, tc.nclicks, tc.click[tc.nclicks - 1].x, tc.click[tc.nclicks - 1].y, r);
            t_line("ui.dir.%d polls=%d%s", n, polls, ulog);
        }
    }
    t_line("dir.crc=%08lx sum=%ld", cc, sum);
    t_line("ui.dir.crc=%08lx", uc);
    sum = 0; cc = uc = 0;
    for (n = 0; n < MON_CASES; n++) {
        tgt_mon_case(); ulog[0] = 0; polls = 0; nextclick = 0;
        r = spell_pick_monster();
        sum += r != -1; cc = t_crc_long(t_crc_long(cc, n), r); uc = t_crc(t_crc_long(uc, polls), ulog, strlen(ulog));
        if (n < 24) {
            t_line("mon.%d page=%d count=%d clicks=%d -> %d", n, g_draw_page, g_view_draw_count[g_draw_page ^ 1], tc.nclicks, r);
            t_line("ui.mon.%d polls=%d%s", n, polls, ulog);
        }
    }
    t_line("mon.crc=%08lx picked=%ld", cc, sum);
    t_line("ui.mon.crc=%08lx", uc);
    return t_done();
}
