/* The party spells (the party buff of effect bit 21, Invisibility) through their UI, CODE.2 (docs/REFACTOR.md 6.4 step 3.11, the "before" test of
   the split of spell_party_buff / spell_invisibility): the module m186c4 (cast.c) with fakes for the sound, the
   party panels and what the spell animation (spell_play_fx, real) draws and waits for; the game callees are the fakes of
   pbfcase.c.  Per case the calls of the game callees and the CRC of the party; the UI calls go to
   lines of their own ("ui..."), so the result lines are those pbf2 prints for the rules alone. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: spell_party_buff spell_invisibility */
extern void spell_party_buff(int), spell_invisibility(int);
extern char pbf_log[]; extern int pbf_caster; void pbf_case(void); unsigned long pbf_state(void);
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
    t_seed(3115);
    for (n = 0; n < 600; n++) {
        pbf_case(); ulog[0] = 0; dex = n & 1; r = 0;
        if (dex) spell_invisibility(pbf_caster); else spell_party_buff(pbf_caster);
        cc = t_crc(t_crc_long(t_crc_long(cc, r), pbf_state()), pbf_log, strlen(pbf_log)); uc = t_crc(uc, ulog, strlen(ulog));
        if (n < 40) { t_line("party.%d %s caster=%d state=%08lx%s", n, dex ? "invis" : "buff", pbf_caster, pbf_state(), pbf_log); t_line("ui.party.%d%s", n, ulog); }
    }
    t_line("party.crc=%08lx", cc);
    t_line("ui.party.crc=%08lx", uc);
    return t_done();
}
