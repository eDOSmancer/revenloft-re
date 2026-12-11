/* Class 1 unit test, CODE.2 (docs/REFACTOR.md, section 5.5): the map-cell lookups and the wall-texture swap of m2c0c0,
   from the unmodified object build/CODE2/cc/M2C0C0.OBJ.  The state belongs to other modules and is set through data
   stubs by name: the level header g_level_header (map size w, h; the four texture tables t0..t3, kept apart from
   the other fields by t_crc_except), the per-column object lists g_level_col_wall_objects[x] (entries of 10 bytes: type byte,
   flags in the int at +1 (0x10), row at +4, payload at +6; a list ends at an entry with type 0 and no 0x10 flag) and
   the per-column wall-decoration lists g_level_col_doors[x] (ends at type 0), the replacement table g_wall_tex_swap[10].
   level_find_cell_object (cell x, y -> entry pointer or 0), level_door_open_state (cell number -> decoration word), level_cell_object_facing (cell
   number -> object bits), level_animate_wall_textures (swap + animate the 63 wall textures through the replacement table).
   Randomly built lists, every cell of the map and a margin outside it; negative coordinates are not asked (the
   functions index the column tables with them unchecked). */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* covers: level_find_cell_object level_door_open_state level_cell_object_facing level_animate_wall_textures */
extern unsigned char *level_find_cell_object(int x, int y);
extern unsigned short level_door_open_state(int pos), level_cell_object_facing(int pos);
extern void level_animate_wall_textures(void);
extern P32T(uchar) g_level_col_wall_objects[]; extern P32T(uchar) g_level_col_doors[];
struct REPL { unsigned short from, to; };
extern struct REPL g_wall_tex_swap[10];

static unsigned char pool[40][32 * 10 * 2];  /* per column: object list, then decoration list */

static void build(unsigned seed, int w, int h)
{
    int x, k, n; unsigned char *e;
    t_seed(seed); g_level_header.width = (short)w; g_level_header.height = (short)h;
    memset(pool, 0xa5, sizeof pool);
    for (x = 0; x < 40; x++) { P32_SET(g_level_col_wall_objects[x], 0); P32_SET(g_level_col_doors[x], 0); }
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
            P32_SET(g_level_col_wall_objects[x], pool[x]);
        }
        if (t_rand_n(4) != 0) {                      /* decoration list */
            e = pool[x] + 320; n = t_rand_n(5);
            for (k = 0; k < n; k++, e += 10) { e[0] = (unsigned char)(1 + t_rand_n(5)); e[4] = (unsigned char)t_rand_n(h + 1); e[6] = (unsigned char)t_rand_n(16); e[1] = (unsigned char)t_rand(); }
            e[0] = 0; P32_SET(g_level_col_doors[x], pool[x] + 320);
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
            r = level_find_cell_object(x, y);
            if (r) {
                hits++; c1 = t_crc_long(c1, (r - pool[x]) + 1000 * (r >= pool[x] + 320));   /* which list, which entry */
                if (x >= w || y >= h) bad++;
                ok = r[4] == y; if (!ok) bad++;
            } else c1 = t_crc_long(c1, -1);
        }
        for (pos = 0; pos < w * h + 3 * w; pos++) {
            i = level_door_open_state(pos); j = level_cell_object_facing(pos);
            c2 = t_crc_long(c2, i); c3 = t_crc_long(c3, j);
            if (i != 0x8000 && i != 0) hits2++;
            if (j) hits3++;
        }
        t_line("map.%dx%d.s%u find=%d crc=%08lx deco=%d crc=%08lx obj=%d crc=%08lx", w, h, seed, hits, c1, hits2, c2, hits3, c3);
    }
    /* the results at the edges of one map: past the width, past the height, and the three outcomes of the decoration word */
    build(77, 5, 4);
    t_line("edge e930 %04x %04x %04x %04x", level_door_open_state(0), level_door_open_state(19), level_door_open_state(20), level_door_open_state(24));
    t_line("edge e9a0 %04x %04x %04x %04x", level_cell_object_facing(0), level_cell_object_facing(19), level_cell_object_facing(20), level_cell_object_facing(24));
    t_check("e8c8 x outside the width", (long)level_find_cell_object(5, 0), 0);
    t_check("e8c8 y outside the height", (long)level_find_cell_object(0, 4), 0);

    /* texture swap: tables from a small pool of values (replacement hits, chains, the animated ranges 0x242..0x244 and
       0x245..0x247), eight steps per case so that the animations wrap */
    for (seed = 1; seed <= 6; seed++) {
        static const unsigned short vals[] = { 0, 1, 5, 0x241, 0x242, 0x243, 0x244, 0x245, 0x246, 0x247, 0x248, 0x10, 0x7fff };
        t_span ex[4]; int step; unsigned long chain = 0;
        t_seed(500 + seed);
        for (j = 0; j < 10; j++) { g_wall_tex_swap[j].from = vals[t_rand_n(13)]; g_wall_tex_swap[j].to = vals[t_rand_n(13)]; }
        if (seed == 1) { g_wall_tex_swap[0].from = g_wall_tex_swap[1].from = 5; g_wall_tex_swap[0].to = 0x242; g_wall_tex_swap[1].to = 0x246; }   /* first match only */
        for (i = 0; i < 64; i++) {
            g_level_header.wall_tex0[i] = vals[t_rand_n(13)]; g_level_header.wall_tex1[i] = (short)t_rand(); g_level_header.wall_tex2[i] = vals[t_rand_n(13)]; g_level_header.wall_tex3[i] = (short)t_rand();
        }
        ex[0].p = g_level_header.wall_tex0; ex[0].n = sizeof g_level_header.wall_tex0; ex[1].p = g_level_header.wall_tex1; ex[1].n = sizeof g_level_header.wall_tex1;
        ex[2].p = g_level_header.wall_tex2; ex[2].n = sizeof g_level_header.wall_tex2; ex[3].p = g_level_header.wall_tex3; ex[3].n = sizeof g_level_header.wall_tex3;
        before = t_crc_except(&g_level_header, &g_level_header + 1, ex, 4);
        for (step = 0; step < 8; step++) {
            short l63[4]; l63[0] = g_level_header.wall_tex0[63]; l63[1] = g_level_header.wall_tex1[63]; l63[2] = g_level_header.wall_tex2[63]; l63[3] = g_level_header.wall_tex3[63];
            level_animate_wall_textures();
            chain = t_crc(chain, g_level_header.wall_tex0, 126); chain = t_crc(chain, g_level_header.wall_tex1, 126);
            chain = t_crc(chain, g_level_header.wall_tex2, 126); chain = t_crc(chain, g_level_header.wall_tex3, 126);
            if (l63[0] != g_level_header.wall_tex0[63] || l63[1] != g_level_header.wall_tex1[63] || l63[2] != g_level_header.wall_tex2[63] || l63[3] != g_level_header.wall_tex3[63]) bad++;   /* entry 63 is never touched */
        }
        after = t_crc_except(&g_level_header, &g_level_header + 1, ex, 4);
        t_line("tex.s%u crc=%08lx t0[0..3]=%x,%x,%x,%x t2[0..3]=%x,%x,%x,%x others=%s", seed, chain,
               g_level_header.wall_tex0[0], g_level_header.wall_tex0[1], g_level_header.wall_tex0[2], g_level_header.wall_tex0[3], g_level_header.wall_tex2[0], g_level_header.wall_tex2[1], g_level_header.wall_tex2[2], g_level_header.wall_tex2[3],
               before == after ? "same" : "CHANGED");
        if (before != after) bad++;
    }
    t_check("property failures (entry row, bounds, entry 63, header)", bad, 0);
    return t_done();
}
