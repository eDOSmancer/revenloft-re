/* Class 3 unit test, CODE.1 (Watcom 9.5b): the card screens of the character generator (m10010): sheet panel, card
   drawing, the flip and deal animations, screen set-up, the pick animation and the member cards.  The unmodified object
   build/CODE1/cc/M10010.OBJ with drawing / cursor / file / allocator callees replaced by logging fakes (tests/unit/fchgen.c,
   f_chgen.c).  Per case: the ordered log of the calls (count, CRC of the whole log, the beginning) and the changed
   state; "nothing else changed" is checked as a CRC of the module's data and uninitialised data without the objects
   the screens write (page number, text buffer, card table, member card pointers).
   Functions of the module that the targets call are real: chargen_text_load, chargen_draw_card_label, chargen_draw_cards,
   chargen_flip_cards, chargen_deal_cards, chargen_draw_stat_panel (reached from the sheet panel at step 6). */
/* branch-review: chargen_draw_sheet_panel CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen4.txt
 *   if#1    step >= 1 (sex icon): taken sheet.step1.s1; not taken sheet.step0.s1
 *   if#2    step >= 2 (race icon): taken sheet.step2.s1; not taken sheet.step1.s1
 *   if#3    step >= 3 (class icons): taken sheet.step3.s1; not taken sheet.step2.s1
 *   loop#1  k = 2 .. 0: exit at the bound sheet.step3.s1; no early exit
 *   if#4    class_code != -1: drawn sheet.step3.s1; skipped sheet.step3.s5
 *   if#5    step >= 4 (alignment icon): taken sheet.step4.s1; not taken sheet.step3.s1
 *   if#6    step >= 5 (portrait): taken sheet.step5.s1; not taken sheet.step4.s1
 *   if#7    the member is made (name drawn): taken sheet.step5.s4; not taken sheet.step5.s1
 *   if#8    step >= 6 (stat panel): taken sheet.step6.s1; not taken sheet.step5.s1
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 */
/* branch-review: chargen_build_member_cards CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen4.txt
 *   if#1    g_member_card_0 set: freed members.s1; not taken members.s0
 *   if#2    g_member_card_1 set: freed members.s2; not taken members.s0
 *   if#3    member 0 not made ("empty" text card): taken members.s0; not taken (portrait and name) members.s4
 *   if#4    member 1 not made: taken members.s0; not taken members.s4
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: chargen_draw_stat_panel CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen4.txt
 *   loop#1  k < 6 (the abilities): exit at the bound sheet.step6.s1; no early exit
 *   if#1    k == g_stat_selected (highlight on): taken stat.s2.sel0 stat.s3.sel1; not taken stat.s1.sel-1
 *   if#2    k (not strength: plain "%02d"): taken sheet.step6.s1 (k 1..5); not taken sheet.step6.s1 (k 0)
 *   if#3    else the strength percentile (18/xx): taken sheet.step6.s1; not taken (plain "%02d") stat.s23.sel6
 *   if#4    k == g_stat_selected (highlight off): taken stat.s2.sel0; not taken stat.s1.sel-1
 *   if#5    cls[1] != -1 (the plural level label): taken sheet.step6.s1; not taken stat.s8.sel6
 *   if#6    cls[1] != -1 (second level): taken sheet.step6.s1; not taken stat.s8.sel6
 *   if#7    cls[2] != -1 (third level): taken sheet.step6.s1; not taken sheet.step6.s5
 *   if#8    g_stat_selected == 10 (hit points highlighted): taken stat.s12.sel10; not taken stat.s1.sel-1
 *   if#9    g_stat_selected == 10 (highlight off): taken stat.s12.sel10; not taken stat.s1.sel-1
 *   mutate-branches: 10 of 10 killed (CONFIG=reference)
 */
/* branch-review: chargen_flip_cards CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen4.txt
 *   loop#1  k1 = lo .. hi-1 (resources): exit at the bound flip.s0.2-4 flip.s2.6-9; no early exit (continue only)
 *   if#1    next < 0: skipped flip.s3.0-9; loaded flip.s0.2-4
 *   if#2    step 0 flip.s0.2-4 (not: flip.s1.0-6) && next == 1 (not: flip.s4.2-4) (a member card, no resource):
 *           skipped flip.s0.2-4 flip.x0.2-6; not flip.s1.0-6
 *   if#3    k1 == 7 flip.s2.6-9 (not: flip.s0.2-4) && next != 0x14 (not: flip.x1.6-9, the name frame): skipped
 *           flip.s2.6-9; not flip.x1.6-9
 *   if#4    face sprite: loaded with type 1 flip.s1.0-6; type 7 flip.s0.2-4
 *   loop#2  phase[hi - 1] != 11: ends when the last card reaches phase 11, flip.s0.2-4 flip.s2.6-9; no early exit
 *   if#5    step 0 flip.s0.2-4 (not: flip.s1.0-6) && frame < 2 (not: later frames of flip.s0.2-4): background
 *           picture flip.s0.2-4; not flip.s1.0-6
 *   loop#3  k2 - lo <= frame (false: the later cards of flip.s1.0-6) && k2 < hi (false: the late frames of flip.s0.2-4):
 *           phases advanced flip.s0.2-4; exit at either bound flip.s1.0-6
 *   loop#4  k3 = lo .. hi-1 (drawing): exit at the bound flip.s0.2-4; no early exit (continue only)
 *   if#6    next != shown: the changing card flip.s0.2-4; an unchanged card flip.s7.2-4 flip.s1.0-6
 *   if#7    next == -1 (no card): skipped flip.s3.0-9; drawn flip.s0.2-4
 *   if#8    phase 0 (the old card): taken flip.s1.0-6; not taken flip.s0.2-4
 *   if#9    step 0 flip.x0.2-6 (not: flip.s1.0-6) && shown == 1 (not: flip.s0.2-4): old member card flip.x0.2-6;
 *           not flip.s0.2-4
 *   if#10   shown is a face: frame and grey face flip.s1.0-6; not flip.s0.2-4
 *   if#11   k3 == 7 flip.s2.6-9 (not: flip.s0.2-4) && shown != 0x15 (not: flip.s6.6-9): the name sprite flip.s2.6-9;
 *           not flip.s6.6-9
 *   if#12   0 < phase flip.s0.2-4 && phase < 6 (not: flip.s0.2-4 later frames): squeezing the old card flip.s0.2-4;
 *           not flip.s0.2-4 (phase >= 6); unreached: phase > 0 false - phase 0 is if#8 (the counter never goes below 0)
 *   if#13   step 0 flip.x0.2-6 (not: flip.s1.0-6) && shown == 1 (not: flip.s0.2-4): scaled member card flip.x0.2-6;
 *           not flip.s0.2-4
 *   if#14   shown is a face: two scaled sprites flip.s1.0-6; not flip.s0.2-4
 *   if#15   k3 == 7 flip.s2.6-9 (not: flip.s0.2-4) && shown != 0x15 (not: flip.s6.6-9): scaled card sprite flip.s2.6-9;
 *           not flip.s6.6-9
 *   if#16   phase 6 (the line): taken flip.s0.2-4; not taken flip.s0.2-4 (other phases)
 *   if#17   6 < phase flip.s0.2-4 && phase < 12 (not: flip.s0.2-4 at phase 12): opening the new card flip.s0.2-4;
 *           not flip.s1.0-6 (phase 12 and more); unreached: phase > 6 false - phases 0..6 are if#8, if#12, if#16
 *   if#18   step 0 flip.s0.2-4 (not: flip.s1.0-6) && next == 1 (not: flip.s4.2-4): scaled member card flip.s0.2-4
 *           flip.x0.2-6; not flip.s1.0-6
 *   if#19   k3 == 7 flip.s2.6-9 (not: flip.s0.2-4) && next != 0x14 (not: flip.x1.6-9): scaled name sprite flip.s2.6-9;
 *           not flip.x1.6-9
 *   if#20   next is a face: two scaled sprites flip.s1.0-6; not flip.s0.2-4
 *   if#21   phase >= 12 (the new card whole): taken flip.s1.0-6; unreached: not taken - phases 0..11 are the branches
 *           before (the else-if chain has no else)
 *   if#22   step 0 flip.x0.2-6 (not: flip.s1.0-6) && next == 1 (not: flip.s0.2-4): member card flip.x0.2-6;
 *           not flip.s1.0-6
 *   if#23   k3 == 7 flip.s2.6-9 (not: flip.s0.2-4) && next != 0x14 (not: flip.x1.6-9): name sprite flip.s2.6-9;
 *           not flip.x1.6-9
 *   if#24   next is a face: frame and grey face flip.s1.0-6; not flip.s0.2-4
 *   if#25   next == -1 (unchanged and no card): skipped flip.s8.0-6; drawn flip.s1.0-6
 *   if#26   k3 == 7 flip.s9.6-9 (not: flip.s1.0-6) && next != 0x14 (not: flip.x2.6-9): name sprite flip.s9.6-9;
 *           not flip.x2.6-9
 *   if#27   shown is a face (unchanged card): frame and face flip.s1.0-6; not flip.s5.0-6
 *   if#28   frame < 2: captions and copy flip.s0.2-4; page flip (later frames) flip.s0.2-4
 *   if#29   bottom caption != -1: drawn flip.s3.0-9; not flip.s0.2-4
 *   if#30   second caption != -1: drawn flip.s3.0-9; not flip.s0.2-4
 *   mutate-branches: 55 of 55 killed (CONFIG=reference)
 *   cases added: flip.x0.2-6 flip.x1.6-9 flip.x2.6-9 (4.S14)
 *   4.V3: the card's middle line (if#16, phase 6) through the engine's gfx_hline, faked in f_chgen.c as the platform line
 *           it draws (the logged pf_video_draw_line of flip.s0.2-4 is unchanged); the branches are those above
 */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
void flogv(const char *name, const char *kinds, ...);
void flog_reset(void);
void flog_print(const char *label);
extern int flog_n; extern unsigned long flog_crc;
struct fev { int ret, x, y, btn; };
void fscript_file(const char *name, const unsigned char *img, unsigned n);
void fset_res(int w, int h); void fpool_reset(void);
/* covers: chargen_draw_sheet_panel chargen_draw_stat_panel chargen_draw_cards chargen_flip_cards chargen_deal_cards chargen_setup_screen chargen_pick_card_anim chargen_build_member_cards */
extern void chargen_draw_sheet_panel(int step);
extern void chargen_draw_cards(void);
extern void chargen_draw_stat_panel(int y, int x);
extern int g_stat_selected; extern unsigned char g_text_colour_map_hi[];
extern void chargen_flip_cards(int lo, int hi);
extern void chargen_deal_cards(int arg);
extern void chargen_setup_screen(int scr, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9, int b10, int msg);
extern void chargen_pick_card_anim(int sel, int tx, int ty, int arg);
extern void chargen_build_member_cards(void);
extern int g_chargen_text_fd; extern volatile int g_chargen_step; extern int g_chargen_slot;
extern struct party_member g_chargen_party[4]; extern unsigned char g_chargen_made[], g_chargen_made_1;
extern int g_face_res_base; extern int g_card_state[];
#define g_caption_bottom g_card_state[19]    /* the spr field of card 9 and 10: views of the table (no symbols of their own) */
#define g_caption_second g_card_state[21]
extern unsigned char g_draw_page; extern char g_chargen_text_buf[];
extern void *g_member_card_0, *g_member_card_1;
extern char g_chargen_msg[];
static int bad;
static unsigned char timg[1000];
static unsigned char *lo, *hi, *dlo, *dhi;

static void mk_text(void)
{
    int k, pos = 4 + 4 * 64; char s[12];
    for (k = 0; k < 64; k++) {
        int i, n; timg[4 + 4 * k] = (unsigned char)pos; timg[5 + 4 * k] = (unsigned char)(pos >> 8);
        sprintf(s, k & 1 ? "T%d X" : "T%d", k); n = (int)strlen(s); timg[pos] = (unsigned char)n; timg[pos + 1] = 0;
        for (i = 0; i < n; i++) timg[pos + 2 + i] = (unsigned char)(s[i] ^ 0xdc);
        pos += 2 + n;
    }
}
static t_span ex[8]; static int nex;
static void spans(void)
{
    nex = 0;
    ex[nex].p = &g_draw_page; ex[nex++].n = 4;
    ex[nex].p = g_chargen_text_buf; ex[nex++].n = 1024;
    ex[nex].p = g_text_colour_map_hi; ex[nex++].n = 248;      /* the stat panel highlights the selected line through its first byte */
    ex[nex].p = g_card_state; ex[nex++].n = 12 * 8;
    ex[nex].p = &g_member_card_0; ex[nex++].n = 8;
    ex[nex].p = &g_chargen_text_fd; ex[nex++].n = 4;
}
static unsigned long snap(void) { return t_crc_except(lo, hi, ex, 3) ^ t_crc_except(dlo, dhi, ex + 3, 3); }
static void fixture(int step, int seed)
{
    int i; struct party_member *p = &g_chargen_party[1];
    t_seed(seed); g_chargen_step = step; g_chargen_slot = 1; *(int *)&g_draw_page = seed & 1;     /* the generator reads the page number as an int */
    memset(g_chargen_party, 0, sizeof g_chargen_party);
    for (i = 0; i < 4; i++) { sprintf(g_chargen_party[i].name, "HERO%d", i); g_chargen_party[i].face = (unsigned char)t_rand_n(23); g_chargen_party[i].sex = (unsigned char)(t_rand_n(2)); }
    for (i = 0; i < 14; i++) ((unsigned char *)p->ability)[i] = (unsigned char)t_rand_n(20); p->age = (unsigned short)(15 + t_rand_n(200)); p->level[0] = (short)t_rand_n(9); p->level[1] = (short)t_rand_n(5) - 1; p->level[2] = (short)t_rand_n(4); p->hp = (short)t_rand_n(90); p->hp_max = (short)(p->hp + t_rand_n(9));
    g_stat_selected = (int)t_rand_n(12) - 1;
    p->race = (unsigned char)t_rand_n(6); p->alignment = (unsigned char)t_rand_n(9);
    for (i = 0; i < 3; i++) p->cls[i] = (signed char)(t_rand_n(4) == 0 ? -1 : (int)t_rand_n(6));
    g_chargen_made[1] = (unsigned char)(seed & 2 ? 1 : 0); g_chargen_made[0] = 1; g_chargen_made_1 = (unsigned char)(seed & 4 ? 1 : 0);
    g_face_res_base = 0x60; g_caption_bottom = -1; g_caption_second = -1;
    g_chargen_text_fd = 9; fscript_file("T", timg, sizeof timg); fset_res(0x30, 5); fpool_reset();
}
static void cards(int v0, int v1, int v2)      /* new state of the nine cards cycles through the interesting codes */
{
    static const int codes[] = { -1, 1, 0x14, 0x15, 0x2f, 0x60, 0x71, 0x72, 0x3a, 0x0c };
    int k; for (k = 0; k < 9; k++) { g_card_state[2 * k] = codes[(k + v0) % 10]; g_card_state[2 * k + 1] = codes[(k * 3 + v1 + (k == 7 ? v2 : 0)) % 10]; }
}
static void report(const char *nm, unsigned long before)
{
    unsigned long after = snap(); char b[400];
    flog_print(nm);
    sprintf(b, "  state page=%d msg=\"%s\" txt=\"%.12s\" cards=%08lx mc=%d,%d hi=%02x rest=%s", *(int *)&g_draw_page, g_chargen_msg, g_chargen_text_buf,
            t_crc(0, g_card_state, 12 * 8), g_member_card_0 != 0, g_member_card_1 != 0, g_text_colour_map_hi[0], after == before ? "same" : "CHANGED");
    t_line("%s", b); if (after != before) bad++;
}

int main(void)
{
    int step, seed, k; unsigned long before; char nm[60];
    t_stub_counting = 1; mk_text();
    t_check("region", t_region("m10010.bss", &lo, &hi) && t_region("m10010.data", &dlo, &dhi), 1);
    spans();
    /* the sheet panel at every step, with records of both sexes / made flags */
    for (step = 0; step <= 6; step++) for (seed = 1; seed <= 6; seed++) {
        fixture(step, seed); cards(0, 0, 0); before = snap(); flog_reset(); chargen_draw_sheet_panel(step);
        sprintf(nm, "sheet.step%d.s%d", step, seed); report(nm, before);
    }
    /* the statistics panel on its own: every selected line (-1 none, 0..6 the stats, 10 the last line) */
    for (seed = 1; seed <= 24; seed++) {
        fixture(6, seed); g_stat_selected = seed <= 12 ? seed - 2 : (seed == 24 ? 10 : (int)t_rand_n(8));
        before = snap(); flog_reset(); chargen_draw_stat_panel(0x114 + seed, 0x10c); sprintf(nm, "stat.s%d.sel%d", seed, g_stat_selected); report(nm, before);
    }
    /* the card row: every combination of step 0 / other and the card codes, captions off / on */
    for (seed = 0; seed < 12; seed++) {
        fixture(seed % 3 == 0 ? 0 : 3, seed); cards(seed, seed * 2 + 1, seed); if (seed % 4 == 1) { g_caption_bottom = 5; g_caption_second = 4; } if (seed % 4 == 2) g_caption_second = 7; if (seed % 4 == 3) g_caption_bottom = 2;
        before = snap(); flog_reset(); chargen_draw_cards(); sprintf(nm, "cards.s%d", seed); report(nm, before);
    }
    /* flip animation: ranges used by the game, old and new cards differing / equal */
    for (seed = 0; seed < 14; seed++) {
        static const int lo_[] = { 2, 0, 6, 0, 2, 0, 6 }, hi_[] = { 4, 6, 9, 9, 4, 6, 9 };
        static const int st_[] = { 0, 2, 6, 1, 0, 2, 6 };
        fixture(st_[seed % 7], seed); cards(seed, seed + 2, seed / 7); if (seed >= 7) { for (k = 0; k < 9; k++) g_card_state[2 * k] = g_card_state[2 * k + 1]; }
        if (seed == 3) { g_caption_bottom = 6; g_caption_second = 3; }
        before = snap(); flog_reset(); chargen_flip_cards(lo_[seed % 7], hi_[seed % 7]); sprintf(nm, "flip.s%d.%d-%d", seed, lo_[seed % 7], hi_[seed % 7]); report(nm, before);
    }
    /* flip animation, more (4.S14): the member screen's own flips (review: the member cards 1 <-> the buttons, the card
       that becomes a member card again is not the last one) and the name frame 0x14 on card 7, changing and unchanged */
    for (seed = 0; seed < 3; seed++) {
        static const int lo_[] = { 2, 6, 6 }, hi_[] = { 6, 9, 9 }, st_[] = { 0, 6, 6 };
        static const int old_[3][9] = { { -1, -1, 0x2f, 1, 0x15, 0x15, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1, 0x16, 0x15, 0x2e }, { -1, -1, -1, -1, -1, -1, 0x16, 0x14, 0x2e } };
        static const int new_[3][9] = { { -1, -1, 1, 0x2f, 0x60, 0x72, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1, 0x16, 0x14, 0x2e }, { -1, -1, -1, -1, -1, -1, 0x2c, 0x14, 0x2d } };
        fixture(st_[seed], seed);
        for (k = 0; k < 9; k++) { g_card_state[2 * k] = old_[seed][k]; g_card_state[2 * k + 1] = new_[seed][k]; }
        before = snap(); flog_reset(); chargen_flip_cards(lo_[seed], hi_[seed]); sprintf(nm, "flip.x%d.%d-%d", seed, lo_[seed], hi_[seed]); report(nm, before);
    }
    /* deal animation: skipping empty cards, step 0, with and without a sheet panel */
    for (seed = 0; seed < 8; seed++) {
        fixture(seed & 1 ? 0 : 4, seed); cards(seed, seed, 0); if (seed == 5) for (k = 0; k < 9; k++) g_card_state[2 * k + 1] = -1;
        strcpy(g_chargen_msg, "DEAL MSG");
        before = snap(); flog_reset(); chargen_deal_cards(seed % 4 ? seed : 0); sprintf(nm, "deal.s%d", seed); report(nm, before);
    }
    /* screen set-up: message kinds and the three step ranges */
    for (seed = 0; seed < 9; seed++) {
        static const int st_[] = { 0, 1, 2, 3, 6, 6, 5, 4, 0 }, msg_[] = { -1, 0x2b, 5, 0x26, 9, -1, 0x2b, 8, 0x27 };
        fixture(st_[seed], seed); strcpy(g_chargen_msg, "OLD MSG");
        before = snap(); flog_reset();
        chargen_setup_screen(seed % 3, -1, seed, 0xc + seed, 0xd, 4 + seed, 0x60 + seed, 0x62, -1, 0x70 + seed, 8 + seed, -1, msg_[seed]);
        sprintf(nm, "setup.s%d.step%d", seed, st_[seed]); report(nm, before);
    }
    /* the pick animation: selected card / none, step 0 or later, a face card among the others */
    for (seed = 0; seed < 10; seed++) {
        static const int sel_[] = { -1, 0, 4, 8, 2, -1, 7, 1, 3, 5 };
        fixture(seed % 3 == 0 ? 0 : (seed % 3 == 1 ? 2 : 6), seed); cards(seed, seed * 2, 3);
        before = snap(); flog_reset(); chargen_pick_card_anim(sel_[seed], 0x114 - seed * 5, 3 + seed * 7, seed % 7);
        sprintf(nm, "pick.s%d.sel%d", seed, sel_[seed]); report(nm, before);
    }
    /* the two member cards: both slots empty / made, old sprites freed */
    for (seed = 0; seed < 8; seed++) {
        fixture(0, seed); g_member_card_0 = (seed & 1) ? (void *)g_chargen_text_buf : 0; g_member_card_1 = (seed & 2) ? (void *)g_chargen_text_buf : 0;
        g_chargen_made[0] = (unsigned char)((seed >> 2) & 1);
        before = snap(); flog_reset(); chargen_build_member_cards(); sprintf(nm, "members.s%d", seed); report(nm, before);
    }
    t_line("stubs reached:"); t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
