/* Class 1 unit test, CODE.2 (docs/REFACTOR.md, section 5.5): the map-cell lookups and the wall-texture swap of m2c0c0,
   from the unmodified object build/CODE2/cc/M2C0C0.OBJ.  The state belongs to other modules and is set through data
   stubs by name: the level header B00075618_b1 (map size w, h; the four texture tables t0..t3, kept apart from
   the other fields by t_crc_except), the per-column object lists DAT_0005cb3c[x] (entries of 10 bytes: type byte,
   flags in the int at +1 (0x10), row at +4, payload at +6; a list ends at an entry with type 0 and no 0x10 flag) and
   the per-column wall-decoration lists DAT_0005cd3c[x] (ends at type 0), the replacement table DAT_0005bfbc[10].
   FUN_0002e8c8 (cell x, y -> entry pointer or 0), FUN_0002e930 (cell number -> decoration word), FUN_0002e9a0 (cell
   number -> object bits), FUN_0002edac (swap + animate the 63 wall textures through the replacement table).
   Randomly built lists, every cell of the map and a margin outside it; negative coordinates are not asked (the
   functions index the column tables with them unchecked). */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* covers: FUN_0002e8c8 FUN_0002e930 FUN_0002e9a0 FUN_0002edac */
extern unsigned char *FUN_0002e8c8(int x, int y);
extern unsigned short FUN_0002e930(int pos), FUN_0002e9a0(int pos);
extern void FUN_0002edac(void);
extern unsigned char *DAT_0005cb3c[], *DAT_0005cd3c[];
struct REPL { unsigned short from, to; };
extern struct REPL DAT_0005bfbc[10];

static unsigned char pool[40][32 * 10 * 2];  /* per column: object list, then decoration list */

static void build(unsigned seed, int w, int h)
{
    int x, k, n; unsigned char *e;
    t_seed(seed); B00075618_b1.w = (short)w; B00075618_b1.h = (short)h;
    memset(pool, 0xa5, sizeof pool);
    for (x = 0; x < 40; x++) { DAT_0005cb3c[x] = 0; DAT_0005cd3c[x] = 0; }
    for (x = 0; x < w; x++) {
        if (t_rand_n(5) != 0) {                      /* object list: usually present */
            e = pool[x]; n = t_rand_n(6);
            for (k = 0; k < n; k++, e += 10) {
                e[0] = (unsigned char)(t_rand_n(3) ? 1 + t_rand_n(7) : 0);
                *(int *)(e + 1) = (int)t_rand() | (e[0] ? 0 : 0x10);   /* type 0 only with the 0x10 flag */
                e[1] = (unsigned char)((e[1] & 0xef) | (e[0] ? (t_rand_n(2) << 4) : 0x10));
                e[4] = (unsigned char)t_rand_n(h + 1); e[5] = (unsigned char)t_rand(); e[6] = (unsigned char)t_rand_n(16);
                e[7] = e[8] = e[9] = (unsigned char)t_rand();
            }
            memset(e, 0, 10); *(int *)(e + 1) = (int)(t_rand() & 0xffffffefUL); e[0] = 0;   /* terminator: type 0, no 0x10 */
            DAT_0005cb3c[x] = pool[x];
        }
        if (t_rand_n(4) != 0) {                      /* decoration list */
            e = pool[x] + 320; n = t_rand_n(5);
            for (k = 0; k < n; k++, e += 10) { e[0] = (unsigned char)(1 + t_rand_n(5)); e[4] = (unsigned char)t_rand_n(h + 1); e[6] = (unsigned char)t_rand_n(16); e[1] = (unsigned char)t_rand(); }
            e[0] = 0; DAT_0005cd3c[x] = pool[x] + 320;
        }
    }
}

int main(void)
{
    static const int dims[][2] = { { 1, 1 }, { 3, 2 }, { 7, 5 }, { 16, 9 }, { 30, 30 }, { 32, 4 } };
    int d, x, y, pos, hits, hits2, hits3, ok, i, j, bad = 0; unsigned long c1, c2, c3, c4, before, after; unsigned char *r;
    unsigned seed;
    for (d = 0; d < 6; d++) for (seed = 1; seed <= 3; seed++) {
        int w = dims[d][0], h = dims[d][1];
        build(d * 10 + seed, w, h);
        c1 = c2 = c3 = c4 = 0; hits = hits2 = hits3 = 0;
        for (x = 0; x < w + 2; x++) for (y = 0; y < h + 2; y++) {
            r = FUN_0002e8c8(x, y);
            if (r) {
                hits++; c1 = t_crc_long(c1, (r - pool[x]) + 1000 * (r >= pool[x] + 320));   /* which list, which entry */
                if (x >= w || y >= h) bad++;
                ok = r[4] == y; if (!ok) bad++;
            } else c1 = t_crc_long(c1, -1);
        }
        for (pos = 0; pos < w * h + 3 * w; pos++) {
            i = FUN_0002e930(pos); j = FUN_0002e9a0(pos);
            c2 = t_crc_long(c2, i); c3 = t_crc_long(c3, j);
            if (i != 0x8000 && i != 0) hits2++;
            if (j) hits3++;
        }
        t_line("map.%dx%d.s%u find=%d crc=%08lx deco=%d crc=%08lx obj=%d crc=%08lx", w, h, seed, hits, c1, hits2, c2, hits3, c3);
    }
    /* the results at the edges of one map: past the width, past the height, and the three outcomes of the decoration word */
    build(77, 5, 4);
    t_line("edge e930 %04x %04x %04x %04x", FUN_0002e930(0), FUN_0002e930(19), FUN_0002e930(20), FUN_0002e930(24));
    t_line("edge e9a0 %04x %04x %04x %04x", FUN_0002e9a0(0), FUN_0002e9a0(19), FUN_0002e9a0(20), FUN_0002e9a0(24));
    t_check("e8c8 x outside the width", (long)FUN_0002e8c8(5, 0), 0);
    t_check("e8c8 y outside the height", (long)FUN_0002e8c8(0, 4), 0);

    /* texture swap: tables from a small pool of values (replacement hits, chains, the animated ranges 0x242..0x244 and
       0x245..0x247), eight steps per case so that the animations wrap */
    for (seed = 1; seed <= 6; seed++) {
        static const unsigned short vals[] = { 0, 1, 5, 0x241, 0x242, 0x243, 0x244, 0x245, 0x246, 0x247, 0x248, 0x10, 0x7fff };
        t_span ex[4]; int step; unsigned long chain = 0;
        t_seed(500 + seed);
        for (j = 0; j < 10; j++) { DAT_0005bfbc[j].from = vals[t_rand_n(13)]; DAT_0005bfbc[j].to = vals[t_rand_n(13)]; }
        if (seed == 1) { DAT_0005bfbc[0].from = DAT_0005bfbc[1].from = 5; DAT_0005bfbc[0].to = 0x242; DAT_0005bfbc[1].to = 0x246; }   /* first match only */
        for (i = 0; i < 64; i++) {
            B00075618_b1.t0[i] = vals[t_rand_n(13)]; B00075618_b1.t1[i] = (short)t_rand(); B00075618_b1.t2[i] = vals[t_rand_n(13)]; B00075618_b1.t3[i] = (short)t_rand();
        }
        ex[0].p = B00075618_b1.t0; ex[0].n = sizeof B00075618_b1.t0; ex[1].p = B00075618_b1.t1; ex[1].n = sizeof B00075618_b1.t1;
        ex[2].p = B00075618_b1.t2; ex[2].n = sizeof B00075618_b1.t2; ex[3].p = B00075618_b1.t3; ex[3].n = sizeof B00075618_b1.t3;
        before = t_crc_except(&B00075618_b1, &B00075618_b1 + 1, ex, 4);
        for (step = 0; step < 8; step++) {
            short l63[4]; l63[0] = B00075618_b1.t0[63]; l63[1] = B00075618_b1.t1[63]; l63[2] = B00075618_b1.t2[63]; l63[3] = B00075618_b1.t3[63];
            FUN_0002edac();
            chain = t_crc(chain, B00075618_b1.t0, 126); chain = t_crc(chain, B00075618_b1.t1, 126);
            chain = t_crc(chain, B00075618_b1.t2, 126); chain = t_crc(chain, B00075618_b1.t3, 126);
            if (l63[0] != B00075618_b1.t0[63] || l63[1] != B00075618_b1.t1[63] || l63[2] != B00075618_b1.t2[63] || l63[3] != B00075618_b1.t3[63]) bad++;   /* entry 63 is never touched */
        }
        after = t_crc_except(&B00075618_b1, &B00075618_b1 + 1, ex, 4);
        t_line("tex.s%u crc=%08lx t0[0..3]=%x,%x,%x,%x t2[0..3]=%x,%x,%x,%x others=%s", seed, chain,
               B00075618_b1.t0[0], B00075618_b1.t0[1], B00075618_b1.t0[2], B00075618_b1.t0[3], B00075618_b1.t2[0], B00075618_b1.t2[1], B00075618_b1.t2[2], B00075618_b1.t2[3],
               before == after ? "same" : "CHANGED");
        if (before != after) bad++;
    }
    t_check("property failures (entry row, bounds, entry 63, header)", bad, 0);
    return t_done();
}
