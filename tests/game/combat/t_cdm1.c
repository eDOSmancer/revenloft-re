/* Member damage through its UI, CODE.2 (docs/REFACTOR.md 6.4 step 3.11, the "before" test of the split of
   combat_damage_member): the module m1c704 (combat.c) with fakes for everything the game over sequence draws, plays and
   waits for (game_exit returns here and is recorded as "over=1"); the game callees are the fakes of cdmcase.c.  Per
   case the calls of the game callees, the game over flag and the CRC of the party, portrait flags, spell panels and
   the pending story event; the UI calls go to lines of their own ("ui..."), so the result lines are those cdm2 prints
   for the rules alone. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
/* covers: combat_damage_member */
extern void combat_damage_member(int, int);
extern char cdm_log[]; extern int cdm_member, cdm_dmg; void cdm_case(void); unsigned long cdm_state(void);
static char ulog[400]; static int over, polls, copies;
static void ul(const char *s) { if (strlen(ulog) + strlen(s) < sizeof ulog - 1) strcat(ulog, s); }
void world_step_and_render(void) { ul(" render"); }
void gfx_present_page(void) { ul(" present"); }
void hud_draw_party_panels(int f) { ul(f ? " panels1" : " panels0"); }
void snd_sfx_flush_queue(void) { ul(" sfxflush"); }
void gfx_page_show_back(void) { ul(" showback"); }
void gfx_set_draw_page(int p) { p = p; }
void clock_frame_mark(void) { ul(" mark"); }
void gfx_draw_resource_picture(int r, int c, int id, int g) { char b[32]; sprintf(b, " pic(%d,%d)", id, g); r = r; c = c; ul(b); }
void hud_draw_view_frame(void) { ul(" frame"); }
void snd_music_play(int s, int l) { char b[24]; sprintf(b, " music(%d,%d)", s, l); ul(b); }
void cursor_hide(void) { ul(" hide"); }
void cursor_show(void) { ul(" show"); }
void snd_sfx_play(int s) { char b[24]; sprintf(b, " sfx(%d)", s); ul(b); }
void clock_wait_ticks(unsigned t, int f) { char b[24]; sprintf(b, " wait(%u)", t); f = f; ul(b); }
int mouse_poll_buttons(void) { return polls++ & 1; }
void game_exit(int c) { char b[24]; sprintf(b, " exit(%d)", c); ul(b); over = 1; }
void *pf_mem_alloc(unsigned n) { return malloc(n); }
void pf_mem_free(void *p) { free(p); }
void pf_video_copy_rect(int a, int b, int c, int d, int e, int f, int g) { copies++; }

int main(void)
{
    int n; unsigned long cc = 0, uc = 0;
    t_seed(3111); srand(5);
    for (n = 0; n < 1500; n++) {
        cdm_case(); ulog[0] = 0; over = 0; polls = 0; copies = 0;
        combat_damage_member(cdm_member, cdm_dmg);
        cc = t_crc(t_crc_long(t_crc_long(cc, cdm_state()), over), cdm_log, strlen(cdm_log));
        uc = t_crc(t_crc_long(uc, copies), ulog, strlen(ulog));
        if (n < 30 || over && n < 400) {
            t_line("dmg.%d member=%d dmg=%d over=%d state=%08lx%s", n, cdm_member, cdm_dmg, over, cdm_state(), cdm_log);
            if (over) t_line("ui.dmg.%d copies=%d%s", n, copies, ulog);
        }
    }
    t_line("dmg.crc=%08lx", cc);
    t_line("ui.dmg.crc=%08lx", uc);
    return t_done();
}
