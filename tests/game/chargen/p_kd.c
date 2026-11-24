/* PART of the test chgen1 (tests/unit/t_chgen1.c calls part_kd; the manifest links the parts as test-side files).
   Class 1 / 2 unit test, CODE.1 (Watcom 9.5b): the colour search of m15880 (k-d tree over a 256-colour palette), from
   the unmodified object build/CODE1/cc/M15880.OBJ with generated stubs (docs/REFACTOR.md, 5.5).
     colormatch_insert  insert colour v as node n (axis cycles g?, r, b as the module numbers them; ties go right)
     colormatch_find_grey  palette index closest to (31,31,31) - 16 bit arithmetic, first minimum wins
     colormatch_build  build the tree from a palette (from the grey-most entry down to 0, then up to 255)
     colormatch_nearest  nearest colour search within a box of half width d; -1 while no tree was built
   Fixture: the module's own data (tree g_colormatch_tree, stack g_colormatch_stack, work words g_colormatch_sp / 82 / 84); the
   palettes are seeded pseudo-random, gradients, constants and grey ramps (6-bit components 0..63, and some values
   above 63 to see the arithmetic).  Observed quirk, recorded not asserted: the search is not exact - a query equal to a
   palette entry often finds nothing (-1, the idx of the sentinel node 257): the box test is strict (v > lo) so a colour with
   a component equal to the lower limit, e.g. 0 with d = 0, is never inside; and r + d overflows short for d near 0x7fff.  Results: indexes, CRC of the whole tree, the search's node counter. */
/* branch-review: colormatch_build CODE1 (4.S15)
 *   source: src/engine/gfx/colormatch.c at phase3; case ids of tests/expected/code1/chgen1.txt (build.KIND.SEED: tree CRC, root and nil node, built flag)
 *   loop#1  for (; (short)i > -1; i--) from the grey entry down: exit at the bound build.* (grey entry 0: one pass build.const31.1 build.zero.1; grey entry > 0 build.random.1 build.greyramp.1 build.rgbmix.1)
 *   loop#2  for (; (short)j < 0x100; j++) from the grey entry + 1 up: exit at the bound build.* (255 passes build.const31.1 build.zero.1, fewer build.random.1 build.greyramp.1); a grey entry of 255 (no pass) is not in the palettes
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <string.h>
#include "t.h"
#pragma pack(1)
struct KD { unsigned char c[3]; short idx; short left, right; };
#pragma pack()
extern struct KD g_colormatch_tree[258];
extern short g_colormatch_stack[512];
extern short g_colormatch_sp, g_colormatch_ready, g_colormatch_visited;
extern void colormatch_insert(struct KD v, int n);
extern short colormatch_find_grey(unsigned char *pal);
extern void colormatch_build(unsigned char *pal);
extern short colormatch_nearest(unsigned char r, unsigned char g, unsigned char b, short d);

static unsigned char pal[768];
static void mkpal(int kind, int seed)
{
    int k;
    t_seed(seed);
    for (k = 0; k < 768; k++) switch (kind) {
        case 0: pal[k] = t_rand_n(64); break;                 /* random 6 bit */
        case 1: pal[k] = (k / 3) / 4; break;                  /* grey ramp 0..63 */
        case 2: pal[k] = 31; break;                           /* all the same */
        case 3: pal[k] = (k % 3 == 0) ? (k / 3) / 4 : 63 - (k / 3) / 4; break;
        case 4: pal[k] = t_rand_n(4); break;                  /* few distinct values: many ties */
        case 5: pal[k] = t_rand_n(256); break;                /* 8 bit values */
        default: pal[k] = 0;
    }
}

int part_kd(void)
{
    static const char *kn[] = { "random", "greyramp", "const31", "rgbmix", "ties", "bits8", "zero" };
    int kind, seed, i, n, q, nq; unsigned char *lo, *hi; unsigned long qcrc, before, after; short best, r;
    t_span ex[1]; int changed = 0, visits, miss, exact;
    t_check("region m15880.bss known", t_region("m15880.bss", &lo, &hi), 1);

    /* before any tree */
    t_line("search.notree r=%d work=%d,%d,%d", colormatch_nearest(1, 2, 3, 4), g_colormatch_sp, g_colormatch_ready, g_colormatch_visited);

    /* closest to mid grey */
    for (kind = 0; kind < 7; kind++) for (seed = 1; seed <= 3; seed++) {
        mkpal(kind, seed * 77 + kind);
        t_line("grey.%s.%d idx=%d", kn[kind], seed, colormatch_find_grey(pal));
    }
    { /* the exact-hit and the first-minimum rule */
      memset(pal, 0, 768); pal[3 * 17] = 31; pal[3 * 17 + 1] = 31; pal[3 * 17 + 2] = 31; pal[3 * 200] = 31; pal[3 * 200 + 1] = 31; pal[3 * 200 + 2] = 31;
      t_line("grey.twohits idx=%d", colormatch_find_grey(pal));
      memset(pal, 63, 768); t_line("grey.allwhite idx=%d", colormatch_find_grey(pal)); }

    /* direct inserts: root = node 0 with right = 0x101 as colormatch_build leaves it */
    for (seed = 1; seed <= 6; seed++) {
        struct KD v;
        t_fill(lo, hi, 0); g_colormatch_tree[0].right = 0x101; g_colormatch_tree[0].left = 0x101;
        t_seed(seed * 31);
        n = 1 + seed * 40;
        for (i = 1; i <= n; i++) {
            v.c[0] = t_rand_n(seed > 3 ? 3 : 64); v.c[1] = t_rand_n(seed > 3 ? 3 : 64); v.c[2] = t_rand_n(seed > 3 ? 3 : 64); v.idx = i * 3; v.left = 5; v.right = 6;
            colormatch_insert(v, i);
        }
        t_line("insert.s%d n=%d crc=%08lx node1=%d,%d,%d idx=%d l=%d r=%d", seed, n, t_crc(0, g_colormatch_tree, sizeof g_colormatch_tree),
               g_colormatch_tree[1].c[0], g_colormatch_tree[1].c[1], g_colormatch_tree[1].c[2], g_colormatch_tree[1].idx, g_colormatch_tree[1].left, g_colormatch_tree[1].right);
    }

    /* build and search */
    for (kind = 0; kind < 7; kind++) for (seed = 1; seed <= 2; seed++) {
        mkpal(kind, seed * 1009 + kind);
        t_fill(lo, hi, 0x5a);
        ex[0].p = g_colormatch_tree; ex[0].n = sizeof g_colormatch_tree;
        g_colormatch_ready = 0;
        before = t_crc_except(lo, hi, ex, 1);
        colormatch_build(pal);
        after = t_crc_except(lo, hi, ex, 1); if (before != after) changed++;
        t_line("build.%s.%d tree=%08lx root=%d,%d,%d,%d built=%d", kn[kind], seed, t_crc(0, g_colormatch_tree, sizeof g_colormatch_tree),
               g_colormatch_tree[0].idx, g_colormatch_tree[0].left, g_colormatch_tree[0].right, g_colormatch_tree[257].idx, g_colormatch_ready);
        /* queries: palette entries themselves, then seeded random colours with several box widths */
        qcrc = 0; visits = 0; nq = 0; miss = 0; exact = 0;
        t_seed(seed + 5);
        for (q = 0; q < 400; q++) {
            int cr, cg, cb, d;
            if (q < 100) { cr = pal[q * 3]; cg = pal[q * 3 + 1]; cb = pal[q * 3 + 2]; d = 0xf; }
            else { cr = t_rand_n(64); cg = t_rand_n(64); cb = t_rand_n(64); d = (q & 3) == 0 ? 0 : (q & 3) == 1 ? 3 : (q & 3) == 2 ? 0xf : 0x40; }
            r = colormatch_nearest(cr, cg, cb, d);
            qcrc = t_crc_long(qcrc, r); qcrc = t_crc_long(qcrc, g_colormatch_visited); visits += g_colormatch_visited; nq++;
            if (q < 100) { if (r == -1) miss++; else if (memcmp(pal + r * 3, pal + q * 3, 3) == 0) exact++; }
        }
        t_line("search.%s.%d queries=%d crc=%08lx visits=%d stack=%d palette-entries: exact=%d none=%d", kn[kind], seed, nq, qcrc, visits, g_colormatch_sp, exact, miss);
    }
    t_check("build/search: changes outside the tree", changed, 0);
    /* a few single queries with their node counters */
    mkpal(0, 4242); colormatch_build(pal);
    for (q = 0; q < 8; q++) {
        static const unsigned char c[8][3] = { {0,0,0}, {63,63,63}, {31,31,31}, {63,0,0}, {0,63,0}, {0,0,63}, {255,255,255}, {10,40,20} };
        static const short dd[4] = { 0, 1, 8, 0x7fff };
        for (i = 0; i < 4; i++) { best = colormatch_nearest(c[q][0], c[q][1], c[q][2], dd[i]); t_line("one.%d.%d -> %d visited=%d", q, i, best, g_colormatch_visited); }
    }
    return 0;
}
