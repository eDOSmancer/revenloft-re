/* Class 3 unit test (fakes with logs), CODE.2 (docs/REFACTOR.md, section 5.5): the SINTAB table loader of m13810 from the
   unmodified object build/CODE.2/cc/M13810.OBJ.
   sintab_load  reads the file SINTAB in 21 reads (the sine/cosine blocks, two 256-byte tables, eight parameters, a 1 KB
                table, the tile count, the shade maximum, a parameter, the shade table, the pool size, then per tile its
                length and bytes) and builds the pointer tables g_tile_data_ptr (tile k at +0x204 of its pool entry) and g_view_scale_table
   sintab_pool_alloc  bump allocator inside the pool: returns the pool address + the bytes handed out so far (a block-scope static of the
                module that is never reset: a second load continues behind the first one's tiles)
   sintab_free  frees the pool pointer
   Fakes: pf_file_open_read / pf_file_read / pf_file_close (a virtual file the driver builds with the game's layout), pf_mem_alloc (a
   bump arena of the driver) and pf_mem_free; each logs its arguments.  Pointers are printed as offsets from the arena or the pool.
   Per case: the log, CRCs of every object the loader wrote and the property "nothing else changed" (all data stubs without the
   objects the loader may write). */
/* branch-review: sintab_load CODE2 (4.S18)
 *   source: src/res/sintab.c at phase3; case ids of tests/expected/code2/sintab.txt
 *   if#1    g_sintab_tile_count > 0: taken load.s1 load.s2 load.s3 load.s4 (1, 2, 17, 100 tiles); not taken load.s0 (0 tiles) load.s5 (-3 tiles: tileptr[0], scale[1] untouched)
 *   loop#1  do ... while (tile < g_sintab_tile_count): exit at the bound load.s1 (one pass) load.s2 load.s3 load.s4 (tileptr list, scale[1..3]); no early exit
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 *   4.A1c: reviewed on the text as lane 4.S18 left it: if#1 and loop#1 above, with the same cases.  The scale table is a
 *           member of the engine's g_view (gv->scale_table, include/c2state.h), no longer of g_game beside the tile
 *           pointers: the loop addresses two objects (other registers; load.s1 .. load.s4 show the tile pointers and
 *           scale[1..3], load.s5 the untouched entries); mutation run on the code before the change (rule 2a)
 *   mutate-branches: 2 of 2 killed (CONFIG=modular, rule 2a: the code as lane 4.S18 left it, before the 4.A1c change)
 */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* covers: sintab_load sintab_pool_alloc sintab_free */
extern void sintab_load(void), sintab_free(void);
extern int sintab_pool_alloc(int n);
extern P32T(void) g_sintab_pool;
extern int g_sintab_pool_size;
extern P32T(char) g_sintab_block_a_part; extern P32T(char) g_sintab_block_a; extern P32T(char) g_sintab_block_b; extern P32T(char) g_shade_table;
extern char g_sintab_table_dl[640], g_sintab_table_hm[640]; extern unsigned char g_sintab_table_400[1024];
extern int g_sintab_param1, g_sintab_param2, g_sintab_param3, g_sintab_param4, g_sintab_param5, g_view_scale, g_sintab_param7, g_view_param_a;
extern int g_sintab_tile_count, g_sintab_shade_max, g_sintab_param12, g_view_scale_table[256];
extern P32T(char) g_tile_data_ptr[256];
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];

static char lg[4000]; static int ll;
static void L(const char *fmt, ...) { va_list a; va_start(a, fmt); ll += vsprintf(lg + ll, fmt, a); va_end(a); if (ll > 3800) { strcpy(lg + 3800, "..."); ll = 3803; } }

static unsigned char arena[0x20000]; static unsigned arena_used;
static unsigned char stream[0x10000]; static unsigned slen, spos; static int overrun;
void *pf_mem_alloc(int n) { void *p = arena + arena_used; L(" alloc(%d)@%u", n, arena_used); arena_used += (unsigned)(n + 3) & ~3u; return p; }
void pf_mem_free(void *p) { L(" free(%s%ld)", p == 0 ? "null" : "arena+", p == 0 ? 0L : (long)((unsigned char *)p - arena)); }
int pf_file_open_read(char *name) { L(" open(%s)", name); spos = 0; return 7; }
void pf_file_read(void *p, unsigned n, int fd)
{
    unsigned k; L(" read(%s,%u,%d)", (unsigned char *)p >= arena && (unsigned char *)p < arena + sizeof arena ? "arena" : "obj", n, fd);
    for (k = 0; k < n; k++) ((unsigned char *)p)[k] = spos < slen ? stream[spos++] : (overrun++, 0xee);
}
void pf_file_close(int fd) { L(" close(%d)", fd); }

static void put(const void *p, unsigned n) { memcpy(stream + slen, p, n); slen += n; }
static void putint(int v) { put(&v, 4); }
static void putrand(unsigned n) { unsigned k; for (k = 0; k < n; k++) stream[slen++] = (unsigned char)t_rand(); }
static void build(unsigned seed, int tiles, int shade_max, int pool_size, int maxlen)
{
    int k, n; short len; t_seed(seed * 2654435761UL + 1); slen = 0;
    putrand(0x708); putrand(0xe10); putrand(0x100); putrand(0x100);
    for (k = 0; k < 8; k++) putint((int)t_rand());
    putrand(0x400); putint(tiles); putint(shade_max); putint((int)t_rand());
    putrand((unsigned)(shade_max + 1) * 2); putint(pool_size);
    for (k = 0; k < tiles; k++) { n = (int)t_rand_n(maxlen + 1); len = (short)n; put(&len, 2); putrand((unsigned)n); }
}

static unsigned long crcs(void)
{
    unsigned long c = 0; int k, cnt = g_sintab_tile_count;
    c = t_crc(c, P32_GET(g_sintab_block_a), 0x708); c = t_crc(c, P32_GET(g_sintab_block_b), 0xe10); c = t_crc(c, g_sintab_table_dl, 0x100); c = t_crc(c, g_sintab_table_hm, 0x100);
    c = t_crc_long(c, g_sintab_param1); c = t_crc_long(c, g_sintab_param2); c = t_crc_long(c, g_sintab_param3); c = t_crc_long(c, g_sintab_param4);
    c = t_crc_long(c, g_sintab_param5); c = t_crc_long(c, g_view_scale); c = t_crc_long(c, g_sintab_param7); c = t_crc_long(c, g_view_param_a);
    c = t_crc(c, g_sintab_table_400, 0x400); c = t_crc_long(c, g_sintab_tile_count); c = t_crc_long(c, g_sintab_shade_max); c = t_crc_long(c, g_sintab_param12);
    c = t_crc(c, P32_GET(g_shade_table), (g_sintab_shade_max + 1) * 2); c = t_crc_long(c, g_sintab_pool_size);
    if (cnt > 100) cnt = 100;
    for (k = 0; k < cnt + 2; k++) c = t_crc_long(c, g_view_scale_table[k]);
    return c;
}

int main(void)
{
    int bad = 0, k, r, i; unsigned long before, after; t_span ex[24]; unsigned seed;
    unsigned char *poolbase;
    t_check("stub data present", t_stubdata_size() > 1000, 1);
    t_stub_counting = 1;
    ex[0].p = &g_sintab_block_a; ex[0].n = 4; ex[1].p = &g_sintab_block_a_part; ex[1].n = 4; ex[2].p = &g_sintab_block_b; ex[2].n = 4; ex[3].p = &g_shade_table; ex[3].n = 4;
    ex[4].p = g_sintab_table_dl; ex[4].n = 0x100; ex[5].p = g_sintab_table_hm; ex[5].n = 0x100; ex[6].p = &g_sintab_param1; ex[6].n = 4; ex[7].p = &g_sintab_param2; ex[7].n = 4;
    ex[8].p = &g_sintab_param3; ex[8].n = 4; ex[9].p = &g_sintab_param4; ex[9].n = 4; ex[10].p = &g_sintab_param5; ex[10].n = 4; ex[11].p = &g_view_scale; ex[11].n = 4;
    ex[12].p = &g_sintab_param7; ex[12].n = 4; ex[13].p = &g_view_param_a; ex[13].n = 4; ex[14].p = g_sintab_table_400; ex[14].n = 0x400; ex[15].p = &g_sintab_tile_count; ex[15].n = 4;
    ex[16].p = &g_sintab_shade_max; ex[16].n = 4; ex[17].p = &g_sintab_param12; ex[17].n = 4; ex[18].p = g_view_scale_table; ex[18].n = sizeof g_view_scale_table;
    ex[19].p = g_tile_data_ptr; ex[19].n = sizeof g_tile_data_ptr;
    /* (g_sintab_pool_size is module data, not a stub) */

    /* sintab_load: tile counts 0, 1, 2, 17, 100 and a negative count, several tile length ranges */
    {
        static const int tiles[] = { 0, 1, 2, 17, 100, -3 }; static const int ml[] = { 0, 9, 300, 40, 150, 5 };
        for (seed = 0; seed < 6; seed++) {
            int n = tiles[seed], pool = 100 * 160 + 64, offs0, offs1, offs2, offlast = -1; unsigned long c1, c2;
            memset(arena, 0, sizeof arena); arena_used = 0; overrun = 0; ll = 0; lg[0] = 0;
            memset(g_tile_data_ptr, 0, sizeof g_tile_data_ptr); memset(g_view_scale_table, 0x5a, sizeof g_view_scale_table);
            build(seed, n, 20 + (int)seed * 3, pool, ml[seed]);
            before = t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, 20);
            sintab_load();
            after = t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, 20); if (before != after) { bad++; t_line("STATE CHANGED"); }
            c1 = crcs(); poolbase = (unsigned char *)P32_GET(g_sintab_pool);
            offs0 = (int)((unsigned char *)P32_GET(g_sintab_block_a) - arena); offs1 = (int)((unsigned char *)P32_GET(g_sintab_block_b) - arena); offs2 = (int)((unsigned char *)P32_GET(g_shade_table) - arena);
            t_line("load.s%u tiles=%d consumed=%u/%u overrun=%d block_a=%d part=%d block_b=%d shade=%d pool=%ld", seed, n, spos, slen, overrun, offs0,
                   (int)((unsigned char *)P32_GET(g_sintab_block_a_part) - arena - offs0), offs1, offs2, (long)(poolbase - arena));
            t_line("load.s%u crc=%08lx pool_size=%d log:%s", seed, c1, g_sintab_pool_size, lg);
            if (n > 0) {
                char w[200]; w[0] = 0;
                for (k = 0; k <= (n < 12 ? n : 11); k++) sprintf(w + strlen(w), " %ld", (long)(P32_GET(g_tile_data_ptr[k]) - (char *)poolbase));
                t_line("load.s%u tileptr[0..]%s ... last=%ld scale[1..3]=%d,%d,%d", seed, w, (long)(P32_GET(g_tile_data_ptr[n]) - (char *)poolbase), g_view_scale_table[1], g_view_scale_table[2], g_view_scale_table[3]);
                c2 = t_crc(0, poolbase, 64 * 100); t_line("load.s%u pool bytes crc=%08lx (first 6400)", seed, c2);
                offlast = (int)(P32_GET(g_tile_data_ptr[n]) - (char *)poolbase);
            } else t_line("load.s%u tileptr[0]=%ld scale[0]=%d scale[1]=%d", seed, (long)(P32_GET(g_tile_data_ptr[0]) - (char *)0 == 0 ? 0 : 1), g_view_scale_table[0], g_view_scale_table[1]);
            (void)offlast;
        }
    }
    /* a second load continues behind the tiles of the first (the static counter is not reset) */
    memset(arena, 0, sizeof arena); arena_used = 0; overrun = 0; ll = 0; build(50, 3, 4, 2000, 100); sintab_load();
    { unsigned char *pb = (unsigned char *)P32_GET(g_sintab_pool); int f1 = (int)(P32_GET(g_tile_data_ptr[1]) - (char *)pb) - 0x204, f2 = (int)(P32_GET(g_tile_data_ptr[2]) - (char *)pb) - 0x204, f3 = (int)(P32_GET(g_tile_data_ptr[3]) - (char *)pb) - 0x204;
      t_line("load.again tile offsets in the pool %d %d %d (counter carried over from the loads above)", f1, f2, f3); }

    /* sintab_pool_alloc: base values and sizes, including 0 and negative (a pool pointer is an int here) */
    {
        static const int bases[] = { 0, 1000, -4096, 0x7ffffff0 }; static const int sz[] = { 0, 1, 7, 100, 0x204, 1000, -8 };
        for (k = 0; k < 4; k++) {
            char w[200]; w[0] = 0; *(int *)&g_sintab_pool = bases[k];
            for (i = 0; i < 7; i++) { r = sintab_pool_alloc(sz[i]); sprintf(w + strlen(w), " %d>%d", sz[i], r - bases[k]); }
            t_line("alloc.base%d (return - base):%s", k, w);
        }
    }
    /* sintab_free: null, and an arena pointer */
    ll = 0; lg[0] = 0; P32_SET(g_sintab_pool, 0); sintab_free(); P32_SET(g_sintab_pool, arena + 123); sintab_free(); t_line("free log:%s", lg);
    P32_SET(g_sintab_pool, 0);
    t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
