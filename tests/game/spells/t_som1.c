/* The member target picker of the spells through its UI, CODE.2 (docs/REFACTOR.md 6.4 step 3.11, the "before" test of
   the split of spell_cast_on_member): the module m186c4 (cast.c) with fakes for the party panels, the prompt, the mouse
   (a press per click of the case, then its release), the sound, the click queue and what the real spell animation
   draws and waits for; the game callees are the fakes of somcase.c.  Per case the return value, the calls of the game
   callees and the CRC of the party; the UI calls go to lines of their own ("ui..."), so the result lines are those
   som2 prints for the rules alone. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: spell_cast_on_member */
extern int spell_cast_on_member(int, int, int, int, int, int, int, int);
struct som_click { short x, y, buttons; };
extern char som_log[]; extern int som_mask, som_spell, som_anim, som_duration, som_sound, som_caster, som_unit, som_nclicks; extern struct som_click som_click[4];
void som_case(void); unsigned long som_state(void);
extern short g_mouse, g_mouse_col;   /* the buttons word follows g_mouse_col (the picker reads the mouse record x, y, buttons) */
static char ulog[900]; static int polls, nextclick;
static void ul(const char *s) { if (strlen(ulog) + strlen(s) < sizeof ulog - 1) strcat(ulog, s); }
int mouse_poll_buttons(void)
{
    struct som_click *c;
    if (!(polls++ & 1)) return 0;
    c = &som_click[nextclick < som_nclicks ? nextclick : som_nclicks - 1]; nextclick++;
    g_mouse = c->x; g_mouse_col = c->y; (&g_mouse_col)[1] = c->buttons;
    return c->buttons;
}
void snd_sfx_queue(int id, int v, int c, int p) { char b[40]; sprintf(b, " sfxq(%d,%d,%d)", v, c, p); id = id; ul(b); }
void hud_draw_party_panels(int f) { ul(f ? " panels1" : " panels0"); }
void hud_msg_post(char *s) { char b[80]; sprintf(b, " msg[%.60s]", s); ul(b); }
void hud_msg_draw(void) { ul(" msgdraw"); }
void hud_msg_expire(void) { ul(" msgexp"); }
void ui_click_flush(void) { ul(" clickflush"); }
void gfx_draw_res(int pg, int r, int c, int id, int g) { char b[40]; sprintf(b, " res(%d,%d,%d)", r, c, g); pg = pg; id = id; ul(b); }
void gfx_page_copy_region(int pg, int a, int b, int c, int d) { pg = pg; a = a; b = b; c = c; d = d; ul(" copy"); }
void snd_sfx_flush_queue(void) { ul(" sfxflush"); }
void clock_frame_mark(void) { ul(" mark"); }
int clock_wait_ticks(unsigned t, int f) { f = f; t = t; ul(" wait"); return 0; }

int main(void)
{
    int n, r; unsigned long cc = 0, uc = 0;
    t_seed(3114);
    for (n = 0; n < 1000; n++) {
        som_case(); ulog[0] = 0; polls = 0; nextclick = 0;
        r = spell_cast_on_member(som_mask, som_spell, som_anim, som_duration, som_sound, som_caster, 0, som_unit);
        cc = t_crc(t_crc_long(t_crc_long(cc, r), som_state()), som_log, strlen(som_log)); uc = t_crc(t_crc_long(uc, polls), ulog, strlen(ulog));
        if (n < 40) { t_line("som.%d spell=%d mask=%x clicks=%d -> %d state=%08lx%s", n, som_spell, som_mask, som_nclicks, r, som_state(), som_log); t_line("ui.som.%d polls=%d%s", n, polls, ulog); }
    }
    t_line("som.crc=%08lx", cc);
    t_line("ui.som.crc=%08lx", uc);
    return t_done();
}
