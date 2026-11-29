/* The strength and dexterity spells through their UI, CODE.2 (docs/REFACTOR.md 6.4 step 3.11, the "before" test of
   the split of spell_strength_boost / spell_dexterity_boost): the module m186c4 (cast.c) with fakes for the sound, the
   party panels and what the spell animation (spell_play_fx, real) draws and waits for; the game callees are the fakes of
   spbcase.c.  Per case the return value, the calls of the game callees and the CRC of the party; the UI calls go to
   lines of their own ("ui..."), so the result lines are those spb2 prints for the rules alone. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: spell_strength_boost spell_dexterity_boost */
extern int spell_strength_boost(int), spell_dexterity_boost(int);
extern char spb_log[]; extern int spb_member; void spb_case(void); unsigned long spb_state(void);
static char ulog[600];
static void ul(const char *s) { if (strlen(ulog) + strlen(s) < sizeof ulog - 1) strcat(ulog, s); }
void snd_sfx_queue(int id, int v, int c, int p) { char b[40]; sprintf(b, " sfxq(%d,%d,%d)", v, c, p); id = id; ul(b); }
void hud_draw_party_panels(int f) { ul(f ? " panels1" : " panels0"); }
void gfx_draw_res(int pg, int r, int c, int id, int g) { char b[40]; sprintf(b, " res(%d,%d,%d)", r, c, g); pg = pg; id = id; ul(b); }
void gfx_page_copy_region(int pg, int a, int b, int c, int d) { pg = pg; a = a; b = b; c = c; d = d; ul(" copy"); }
void hud_msg_post(char *s) { char b[80]; sprintf(b, " msg[%.60s]", s); ul(b); }
void snd_sfx_flush_queue(void) { ul(" sfxflush"); }
void clock_frame_mark(void) { ul(" mark"); }
int clock_wait_ticks(unsigned t, int f) { f = f; t = t; ul(" wait"); return 0; }

int main(void)
{
    int n, r, dex; unsigned long cc = 0, uc = 0;
    t_seed(3113);
    for (n = 0; n < 800; n++) {
        spb_case(); ulog[0] = 0; dex = n & 1;
        r = dex ? spell_dexterity_boost(spb_member) : spell_strength_boost(spb_member);
        cc = t_crc(t_crc_long(t_crc_long(cc, r), spb_state()), spb_log, strlen(spb_log)); uc = t_crc(uc, ulog, strlen(ulog));
        if (n < 40) { t_line("boost.%d %s member=%d -> %d state=%08lx%s", n, dex ? "dex" : "str", spb_member, r, spb_state(), spb_log); t_line("ui.boost.%d%s", n, ulog); }
    }
    t_line("boost.crc=%08lx", cc);
    t_line("ui.boost.crc=%08lx", uc);
    return t_done();
}
