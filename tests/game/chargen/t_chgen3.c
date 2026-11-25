/* Class 1/2 unit test, CODE.1 (Watcom 9.5b): chargen_hit_test of the character generator (m10010), unmodified object
   with generated stubs.  The click position is mapped to a card (1..9), the back button 0, the accept card 0xff or -1,
   for each step the generator can be in (step 6 selects cards 7..9, 3 and 5 also test the accept card).  Scans a grid
   over the screen and probes every edge of every rectangle of the game's own position table (+-1). */
/* branch-review: chargen_hit_test CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen3.txt
 *   if#1    step == CHARGEN_STEP_REVIEW: cards 6..8 grid.step6 edge.step6.k6; cards 0..5 grid.step0 edge.step0.k0
 *   loop#1  card < card_end: exit at the bound in every call grid.step0 grid.step6; no early exit
 *   if#2    inside card: x >= left (false: edge.step0.k0 low=) && x < right (false: edge.step0.k0 hi=) && y >= top
 *           (false: the probes above the edges, edge.step0) && y < bottom (false: edge.step0): hit edge.step0.k0 in=;
 *           outside grid.step0
 *   if#3    back card: x >= 0x114 (false: back.step0 second probe) && x < 0x18e (false: back.step0 fifth) && y >= 0x10c
 *           (false: back.step0 third) && y < 0x13c (false: back.step0 sixth): HIT_BACK back.step0 (first, fourth probe);
 *           not grid.step0
 *   if#4    accept card: step 3 or 5 (grid.step3 grid.step5; other steps grid.step0) && x >= accept x (false:
 *           edge.step3.k9 low=) && x < its right (false: edge.step3.k9 hi=) && y >= top (false: edge.step3) && y < bottom
 *           (false: edge.step3): HIT_ACCEPT edge.step3.k9 in=; not grid.step0 grid.step3
 *   mutate-branches: 16 of 16 killed (CONFIG=reference)
 *   4.G1: g_chargen_step now a member of the CODE.1 state object (include/c1state.h: cg->step); the code is the same
 *          but for the relocations (gate b with the state map), the branches are those above
 *   mutate-branches: 16 of 16 killed (CONFIG=modular, the code before 4.G1)
 */
#include <stdio.h>
#include "t.h"
/* covers: chargen_hit_test */
extern int chargen_hit_test(int x, int y);
extern volatile int g_chargen_step;
extern int g_card_pos[];
int main(void)
{
    static const int steps[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
    int s, x, y, k, d, r, cnt[258], i, nz; unsigned long crc;
    for (s = 0; s < 8; s++) {
        g_chargen_step = steps[s]; crc = 0; for (i = 0; i < 258; i++) cnt[i] = 0;
        for (x = 0; x < 0x1a0; x += 3) for (y = 0; y < 0x150; y += 3) {
            r = chargen_hit_test(x, y); crc = t_crc(crc, &r, sizeof r); cnt[r < 0 ? 257 : r]++;
        }
        for (nz = 0, i = 0; i < 258; i++) if (cnt[i]) nz++;
        t_line("grid.step%d crc=%08lx kinds=%d none=%d back=%d accept=%d", steps[s], crc, nz, cnt[257], cnt[0], cnt[255]);
        for (i = 0; i < 10; i++) if (cnt[i]) t_line("  grid.step%d.card%d=%d", steps[s], i, cnt[i]);
        /* edges of the 9 card rectangles (122 x 48), the accept rectangle and the back button */
        crc = 0;
        for (k = 0; k < 10; k++) {
            int px, py;
            if (k < 9) { px = g_card_pos[2 * k]; py = g_card_pos[2 * k + 1]; } else { px = g_card_pos[26]; py = g_card_pos[9]; }
            for (d = -1; d <= 1; d++) {
                int xs[8], ys[8], j, m;
                xs[0] = px - 1; xs[1] = px; xs[2] = px + 0x79; xs[3] = px + 0x7a; ys[0] = py - 1; ys[1] = py; ys[2] = py + 0x2f; ys[3] = py + 0x30;
                for (j = 0; j < 4; j++) for (m = 0; m < 4; m++) { r = chargen_hit_test(xs[j] + 0 * d, ys[m]); crc = t_crc(crc, &r, sizeof r); }
                if (d == 0) t_line("edge.step%d.k%d at %d,%d: in=%d low=%d hi=%d", steps[s], k, px, py, chargen_hit_test(px + 1, py + 1), chargen_hit_test(px - 1, py), chargen_hit_test(px + 0x7a, py + 0x30));
            }
        }
        t_line("edge.step%d crc=%08lx", steps[s], crc);
        /* the back button 0x114,0x10c .. 0x18d,0x13b */
        t_line("back.step%d %d %d %d %d %d %d", steps[s], chargen_hit_test(0x114, 0x10c), chargen_hit_test(0x113, 0x10c), chargen_hit_test(0x114, 0x10b),
               chargen_hit_test(0x18d, 0x13b), chargen_hit_test(0x18e, 0x13b), chargen_hit_test(0x18d, 0x13c));
    }
    return t_done();
}
