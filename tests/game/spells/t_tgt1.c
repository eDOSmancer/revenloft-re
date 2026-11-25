/* Spell target pickers through their UI, CODE.2 (docs/REFACTOR.md 6.4 step 3.11, the "before" test of the split of
   spell_pick_direction and spell_pick_monster): the module m186c4 (cast.c) with fakes for the prompt, the page flip,
   the mouse (a press per click of the case, then its release), the key poll and the click queue; the hostile type
   predicate and the sprite screen box answer from the case (tgtcase.c).  Per case the picked value; the calls of
   the UI fakes go to lines of their own ("ui..."), so the result lines are those tgt2 prints for the rules alone. */
#include <stdio.h>
#include <stdlib.h>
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
/* branch-review: spell_pick_monster CODE2 (4.V4)
 *   source: src/game/spells/cast.c at phase3; case ids of tests/expected/code2/tgt1.txt (mon.N: the seeded cases, ui.mon.N their prompt / wait log;
 *   esc.N: the scripted waits added by 4.V4; the rest of the 500 cases in mon.crc / ui.mon.crc)
 *   if#1    !spell_view_has_monster(): taken mon.6 (one entry, no monster sprite) mon.8 mon.12 (count 0: the "no visible creatures" prompt); not taken mon.0 esc.0
 *   loop#1  do .. while (picked == -1): repeated mon.0 (two left clicks miss, polls=6); exit with a monster mon.2 mon.17; left by break mon.0 (the right click) esc.0 esc.1
 *   loop#2  while (mouse_poll_buttons()) (a button held when the wait starts): body esc.0 esc.1 esc.2; exit at once mon.0 (the first poll of each pass is 0);
 *           exit at the release esc.1 esc.2; early exit (Esc) esc.0
 *   if#2    eng_key_peek() == KEY_ESCAPE (the release wait): taken esc.0; not taken esc.1 esc.2 (key 0)
 *   if#3    cancelled (after the release wait): taken esc.0 (-1, no further poll); not taken esc.1 esc.2 mon.0
 *   loop#3  while (!mouse_poll_buttons()) (the press wait): body esc.1 (two polls 0); exit at the press mon.0 esc.2; early exit (Esc) esc.1
 *   if#4    eng_key_peek() == KEY_ESCAPE (the press wait): taken esc.1 (the second peek 0x1b); not taken esc.1 (the first peek 0)
 *   if#5    cancelled (after the press wait): taken esc.1; not taken mon.0 esc.2
 *   if#6    g_mouse_buttons & 2 (the right button cancels): taken mon.0 (the last click) mon.22 (the first click) esc.2; not taken mon.2 mon.0 (the missing left clicks)
 *   mutate-branches: 16 of 16 killed (CONFIG=reference; the reference's function holds the monster test and the hit test of the draw list too: tgt1's seeded cases)
 *   cases added: esc.0 esc.1 esc.2 (4.V4)
 */
/* covers: spell_pick_direction spell_pick_monster */
extern int spell_pick_direction(int), spell_pick_monster(void);
extern short g_mouse, g_mouse_col;   /* the buttons word follows g_mouse_col (the picker reads the mouse record x, y, buttons); not imported by the module, so it is written through g_mouse_col */

static char ulog[600]; static int polls, nextclick;
static void ul(const char *s) { if (strlen(ulog) + strlen(s) < sizeof ulog - 1) strcat(ulog, s); }
/* lane 4.V4: a scripted mode (scr_n > 0) for the waits of spell_pick_monster - each poll answers the next buttons value of
   scr_m (then 0), each key peek the next code of scr_k (then 0); a runaway wait ends the test */
static int scr_n, scr_m[8], scr_k[8], scr_mi, scr_ki;
static void scr_runaway(void) { if (scr_mi + scr_ki > 60) { t_line("runaway: picker wait\nFAILED"); exit(1); } }
int mouse_poll_buttons(void)
{
    struct tgt_click *c;
    if (scr_n) { int b = scr_mi < scr_n ? scr_m[scr_mi] : 0; char t[16]; scr_mi++; polls++; scr_runaway(); g_mouse = 10; g_mouse_col = 40; (&g_mouse_col)[1] = (short)b; sprintf(t, " poll=%d", b); ul(t); return b; }
    if (!(polls++ & 1)) return 0;
    c = &tc.click[nextclick < tc.nclicks ? nextclick : tc.nclicks - 1]; nextclick++;
    g_mouse = c->x; g_mouse_col = c->y; (&g_mouse_col)[1] = c->buttons;
    return c->buttons;
}
int pf_key_peek(void) { if (scr_n) { int k = scr_ki < 8 ? scr_k[scr_ki] : 0; char t[16]; scr_ki++; scr_runaway(); sprintf(t, " key=%d", k); ul(t); return k; } ul(" key"); return 0; }
void hud_msg_post(char *s) { char b[100]; sprintf(b, " msg[%.60s]", s); ul(b); }
void hud_msg_draw(void) { ul(" msgdraw"); }
void hud_msg_expire(void) { ul(" msgexp"); }
void gfx_page_show_back(void) { ul(" showback"); }
void ui_click_flush(void) { ul(" clickflush"); }

/* lane 4.V4: the cases added at the end keep the data stub region as the earlier cases left it (the stubcrc line at the end
   hashes that state): a copy before them, written back after them - the region the stubcrc line hashes, through its view
   where the configuration has one (the modular build's state members, PERTURB's gaps: tests/tstub.c, t.c) */
struct t_viewseg { const unsigned char *p; unsigned n; };
struct t_viewdef { const unsigned char *lo, *hi; const struct t_viewseg *seg; };
extern const struct t_viewdef t_views[];
extern const unsigned char *const t_stubfull_key[2];
extern unsigned char t_stubdata_lo[]; extern const unsigned long t_stubdata_total;
static const struct t_viewseg *stub_segs(void)
{
    static struct t_viewseg raw[2]; const struct t_viewdef *v;
    if (t_stubfull_key[0]) for (v = t_views; v->lo; v++) if (v->lo == t_stubfull_key[0] && v->hi == t_stubfull_key[1]) return v->seg;
    raw[0].p = t_stubdata_lo; raw[0].n = (unsigned)t_stubdata_total; raw[1].p = 0; raw[1].n = 0;
    return raw;
}
static unsigned char *stub_keep(void)
{
    const struct t_viewseg *s; unsigned long n = 0; unsigned char *k, *q;
    for (s = stub_segs(); s->n; s++) if (s->p) n += s->n;
    k = q = malloc(n ? n : 1); if (!k) { t_line("no memory for the stub copy\nFAILED"); exit(1); }
    for (s = stub_segs(); s->n; s++) if (s->p) { memcpy(q, s->p, s->n); q += s->n; }
    return k;
}
static void stub_restore(unsigned char *k)
{
    const struct t_viewseg *s; unsigned char *q = k;
    for (s = stub_segs(); s->n; s++) if (s->p) { memcpy((void *)s->p, q, s->n); q += s->n; }
    free(k);
}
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
    /* cases added by lane 4.V4: spell_pick_monster with the button held when the wait starts and Esc pressed in either wait
       (one monster sprite in the draw list of the other page; the scripts never click on it) */
    { unsigned char *keep_ = stub_keep();   /* lane 4.V4: the stub region as the cases before left it, for the stubcrc line */
    for (n = 0; n < 3; n++) {
        static const int M[3][8] = { { 1 }, { 1, 0, 0, 0 }, { 1, 0, 2 } }, NM[3] = { 1, 4, 3 }, K[3][8] = { { 0x1b }, { 0, 0, 0x1b }, { 0 } };
        int q;
        memset(g_view_draw_list, 0, sizeof g_view_draw_list); memset(g_monsters, 0, sizeof g_monsters);
        g_draw_page = 0; g_view_draw_count[0] = 0; g_view_draw_count[1] = 1;
        *(unsigned short *)(g_view_draw_list + 0x2260 + 6) = 0; *(short *)(g_view_draw_list + 0x2260 + 8) = 0; *(unsigned short *)(g_view_draw_list + 0x2260 + 10) = 0;
        *(short *)(g_view_draw_list + 0x2260 + 0x16 + 8) = 1;
        for (q = 0; q < 8; q++) { scr_m[q] = M[n][q]; scr_k[q] = K[n][q]; }
        scr_n = NM[n]; scr_mi = scr_ki = 0; ulog[0] = 0; polls = 0; nextclick = 0;
        r = spell_pick_monster();
        t_line("esc.%d buttons %d,%d,%d,%d keys %d,%d,%d -> %d polls=%d peeks=%d", n, M[n][0], M[n][1], M[n][2], M[n][3], K[n][0], K[n][1], K[n][2], r, scr_mi, scr_ki);
        t_line("ui.esc.%d%s", n, ulog);
    }
    stub_restore(keep_); }
    scr_n = 0;
    return t_done();
}
