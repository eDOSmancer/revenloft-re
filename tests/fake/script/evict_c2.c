/* Test harness of the CODE.2 cache eviction run (tests/integ/evict1.txt, docs/REFACTOR.md 6.4 step 3.8): the harness
   tests/fake/script/prog_c2.c with three more forms of the `res` command.  A copy, not an addition to prog_c2.c: the
   other integration runs print the size of the data between the game's first data object and the library's (dump),
   and their heap addresses (font blocks in `res`) move with the harness's own data, so prog_c2.c must not grow.
   Keep the common part identical to prog_c2.c.  From prog_c2.c: the program-specific script commands and the
   script's `call` events, for the fake platform backend src/platform/fake/irq_c2.c (which calls fk_quiet_point from the
   main loop's Space latch, once per iteration) and tests/fake/script/script.c (fk_program_command).
     dump / screen LABEL / res G     state and screen CRCs, resource group listings (DUMP.TXT)
     res keep G                      as res G, but the entries stay resident (the cache evicts as it needs)
     res limit N / res map           leave only N bytes of C heap free (the memory limit of the cache eviction test) /
                                     list the resident entries of every resource group
     call load / save N / savelevel / dump / exit N    at the quiet point; the virtual clock stands still meanwhile
   (fk_frozen). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <io.h>
#include "script.h"
extern void save_read(void), level_save_work(int);
extern int save_write(int);
extern int g_level, g_game_clock, g_party_facing, g_party_x, g_party_y;
extern unsigned char g_gfx_show_page, g_palette[768], g_party[0x920], g_quest_flags[0x20];
extern unsigned char g_automap_cells, ___Argc;  /* first game data object, first library object behind the game's data */

int fk_frozen;                              /* a command or call event runs: the virtual clock stands still */
#define crc fk_crc
static void screen(FILE *f)                 /* CRCs of the four planes of the shown page (unchained 320 x 400) */
{
    int plane, oldidx, oldmap; unsigned char *page = (unsigned char *)0xa0000 + g_gfx_show_page * 0x8000;
    oldidx = inp(0x3ce); outp(0x3ce, 4); oldmap = inp(0x3cf);
    fprintf(f, "shown page %d planes", g_gfx_show_page);
    for (plane = 0; plane < 4; plane++) { outp(0x3cf, plane); fprintf(f, " %08lx", crc(0, page, 32000)); }
    outp(0x3cf, oldmap); outp(0x3ce, oldidx);
    fprintf(f, "\n");
}
static void dump(void)
{
    FILE *f = fopen("DUMP.TXT", "a");
    if (!f) return;
    fprintf(f, "frame %lu clock %lu gameclock %d level %d pos %08x,%08x facing %d\n", fk_frames, fk_clock, g_game_clock, g_level, g_party_x, g_party_y, g_party_facing);
    fprintf(f, "party crc %08lx flags crc %08lx palette crc %08lx data crc %08lx (%lu bytes)\n", crc(0, g_party, 0x920), crc(0, g_quest_flags, 0x20),
            crc(0, g_palette, 768), crc(0, &g_automap_cells, (unsigned long)(&___Argc - &g_automap_cells)), (unsigned long)(&___Argc - &g_automap_cells));
    screen(f); fclose(f);
}
/* resource group g (sys_init opens RES0..RES10 as groups 0..10): every entry made resident by the game's own
   res_load(idx, g), then a line per entry: type and CRC of the block it holds (length from the C library's
   heap header behind the allocator's 10-byte header, minus 16: no padding byte counted); an entry the game had not
   loaded itself is released again by its res_release (all of a group do not fit in memory).  Entries whose blocks hold
   pointers have CRCs that depend on the heap layout: valid while the code is byte-identical (phases 1 - 2). */
struct fk_rec { unsigned short type : 4, locked : 1; unsigned char loaded; unsigned short used; unsigned char *data; };
struct fk_grp { int fh, nloaded, n; struct fk_rec *rec; };
extern struct fk_grp *g_res_groups; extern void res_load(int, int), res_release(int, int);
static unsigned long block_size(unsigned char *p)      /* the bytes of a mem_alloc block (heap headers, see above) */
{
    unsigned long z = p ? (*(unsigned long *)(p - 14) & ~1UL) : 0;
    return z > 30 ? z - 30 : 0;
}
static unsigned long font_crc(unsigned char *p, unsigned long z)   /* as in prog_c2.c: the block from byte 4 (the width */
{                                                                   /* table), continued over the glyph set it points to */
    unsigned char *set = *(unsigned char **)p; unsigned long c = crc(0, p + 4, z - 4);
    return set ? crc(c, set, block_size(set)) : c;
}
static void resources(int g, int keep)
{
    int k, was_loaded; unsigned long all = 0, z; struct fk_rec *r; FILE *f;
    for (k = 0; k < g_res_groups[g].n; k++) {
        was_loaded = g_res_groups[g].rec[k].loaded; fk_auto_keys = 0;
        if (!was_loaded) {                      /* an unused slot of the offset table: the game would stop ("non-resource") */
            long off = 0; unsigned short magic = 0; int fh = g_res_groups[g].fh;
            lseek(fh, k * 4L + 4, SEEK_SET); read(fh, &off, 4); lseek(fh, off, SEEK_SET); read(fh, &magic, 2);
            if (magic != 0x4845) { fk_out("res %d.%d no resource (offset %lx)", g, k, off); continue; }
        }
        res_load(k, g); r = &g_res_groups[g].rec[k];
        z = block_size(r->data);
        f = fopen("DUMP.TXT", "a");
        /* (here) only blocks without heap pointers are hashed: sprite sets and packed blobs whole, a font without its
           sprite set pointer but with the set it points to, the sound blocks not at all - the heap layout under the
           memory limit is not the result */
        if (f) { fprintf(f, "res %d.%d type %d crc %08lx (%lu)\n", g, k, r->type, !r->data ? 0UL : r->type == 1 || r->type >= 6 ? crc(0, r->data, z) :
                         r->type == 2 && z >= 4 ? font_crc(r->data, z) : 0UL, z); fclose(f); }
        all = crc(all, (unsigned char *)&z, 4);
        if (!was_loaded && !keep) res_release(k, g);     /* released again (by the game's own function): memory stays free */
    }
    fk_out("res %d: %d entries", g, g_res_groups[g].n);
}
/* res limit N: a block of N bytes is taken first, then the C heap is filled with held blocks of falling sizes (1 MB down
   to 16 bytes) until malloc fails for each size, and the N-byte block is given back: from then on the game's
   mem_alloc finds at most about N bytes and makes room by its eviction stages.  The held blocks are never freed and
   not remembered (no static data here: the harness's data lies inside the range of dump's data size). */
static void memlimit(long keep)
{
    void *k = malloc((size_t)keep); unsigned long size;
    for (size = 1UL << 20; size >= 16; size >>= 1) while (malloc((size_t)size) != 0) ;
    if (k) free(k);
    fk_out("res limit %ld %s", keep, k ? "kept" : "no block");
}
/* res map: per group the loaded count of the group record, the resident entries (state != 0): number, locked number,
   CRC of their index list */
static void resmap(void)
{
    int g, k, nres, nlock; unsigned long c; extern int g_res_group_count;
    for (g = 0; g < g_res_group_count; g++) {
        nres = nlock = 0; c = 0;
        for (k = 0; k < g_res_groups[g].n; k++) if (g_res_groups[g].rec[k].loaded) { nres++; nlock += g_res_groups[g].rec[k].locked; c = crc(c, (unsigned char *)&k, sizeof k); }
        fk_out("res map %d: loaded %d resident %d locked %d list %08lx", g, g_res_groups[g].nloaded, nres, nlock, c);
    }
}
int fk_program_command(const char *w, int n, char a[5][48])
{
    n = n;
    if (!strcmp(w, "res") && !strcmp(a[0], "limit")) memlimit(fk_value(a[1]));
    else if (!strcmp(w, "res") && !strcmp(a[0], "map")) resmap();
    else if (!strcmp(w, "res") && !strcmp(a[0], "keep")) resources((int)fk_value(a[1]), 1);
    else if (!strcmp(w, "res")) resources((int)fk_value(a[0]), 0);
    else if (!strcmp(w, "dump")) dump();
    else if (!strcmp(w, "screen")) { FILE *f = fopen("DUMP.TXT", "a"); if (f) { fprintf(f, "%s ", a[0]); screen(f); fclose(f); } }
    else return 0;
    return 1;
}
void fk_quiet_point(void)                    /* the script's call events (main loop, between two frames) */
{
    int k, a;
    for (;;) {
        fk_cmd_ok = 1; k = fk_next(); fk_cmd_ok = 0;
        if (k != FK_CALL) break;
        k = fk_arg(0); a = fk_arg(1); fk_pop(); fk_frozen = 1;
        if (k == FK_LOAD) save_read();
        else if (k == FK_SAVE) fk_log("save returned %d", save_write(a));
        else if (k == FK_SAVELEVEL) level_save_work(g_level);
        else if (k == FK_DUMP) dump();
        else if (k == FK_EXIT) { fk_log("exit %d", a); exit(a); }
        fk_frozen = 0;
    }
}
