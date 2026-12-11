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
#include "p32.h"
extern void save_read(void), level_save_work(int);
extern int save_write(int);
extern int g_level, g_game_clock, g_party_facing, g_party_x, g_party_y;
extern unsigned char g_gfx_show_page, g_palette[768], g_party[0x920], g_quest_flags[0x20];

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
    fprintf(f, "party crc %08lx flags crc %08lx palette crc %08lx\n", crc(0, g_party, 0x920), crc(0, g_quest_flags, 0x20), crc(0, g_palette, 768));
    /* (no CRC or size of the whole data segment: it holds code, constant and heap pointers, and its size is that of
       the link - both depend on the layout, step 3.9z) */
    screen(f); fclose(f);
}
/* resource group g (sys_init opens RES0..RES10 as groups 0..10): every entry made resident by the game's own
   res_load(idx, g), then a line per entry: type and CRC of the block it holds (its length: block_size below); an entry the game had not
   loaded itself is released again by its res_release (all of a group do not fit in memory).  Entries whose blocks hold
   pointers have CRCs that depend on the heap layout: valid while the code is byte-identical (phases 1 - 2). */
/* the 16 bits of the first word named as include/records.h struct res_entry has them: a bit-field unit gcc does not cut short
   (lane 5.C: with only 5 bits named, gcc put `loaded` into the word's second byte, Watcom behind the word) */
struct fk_rec { unsigned short type : 4, locked : 1, bits5 : 3, byte1 : 8; unsigned char loaded; unsigned short used; P32T(uchar) data; };
struct fk_grp { int fh, nloaded, n; P32T(void) rec; };
extern P32T(void) g_res_groups; extern void res_load(int, int), res_release(int, int);
/* The length of the block a type's loader made (lane 5.B: no longer read from the C library's heap header, whose
   rounding is the library's), as the loader computes it from the resource: the entry in the file is magic, type, u16
   length, then `length` bytes (read here; the file position is put back).  A sprite set (type 1) is the 8-byte header
   and the pixel data of the sprite file header at the entry's start (res_sprite_load: count * width * height_div8 * 8,
   + count with a key colour; the block's own header no longer says so after a strip merge); a font block (type 2) the
   4-byte sprite set pointer and the width table (res_font_load: the first word of the entry's 8-byte trailer, + 4),
   its glyph set (glyph_len) the sprite set of that trailer; the sound and music blocks (types 3, 4) and the packed
   blocks (types 6, 7) are the length that follows the entry in the file (4, 2 bytes) and that length (+ 4, + 2; the
   loaders store it in the block's first bytes), a sound bank entry (type 5) has its data size at +22 of the entry
   (+ 0x1b). */
static unsigned long glyph_len;             /* type 2: the length of the font's glyph sprite set */
static unsigned long set_len(const unsigned char *h)    /* a sprite file header: count, width, height / 8, key colour */
{
    unsigned long n = (unsigned long)*(const unsigned short *)h;
    return n * *(const unsigned short *)(h + 2) * h[4] * 8 + (h[5] != 0xff ? n : 0) + 8;
}
static unsigned long entry_size(int g, int k, int type)  /* what the type's loader allocates for entry k */
{
    unsigned char h[28]; int fh = ((struct fk_grp *)P32_GET(g_res_groups))[g].fh; long here = lseek(fh, 0, SEEK_CUR), off = 0; unsigned short len = 0;
    unsigned long n = 0;
    lseek(fh, k * 4L + 4, SEEK_SET); read(fh, &off, 4); lseek(fh, off + 3, SEEK_SET); read(fh, &len, 2);
    if (type == 1 || type == 5) { lseek(fh, off + 5, SEEK_SET); read(fh, h, 28); }
    else if (type == 2) { lseek(fh, off + 5 + len - 8, SEEK_SET); read(fh, h, 8); }
    else { lseek(fh, off + 5 + len, SEEK_SET); read(fh, &n, type == 6 || type == 7 ? 2 : 4); }   /* the length behind the entry */
    lseek(fh, here, SEEK_SET);
    switch (type) {
    case 1: return set_len(h);
    case 2: glyph_len = set_len(h); return (unsigned long)*(unsigned short *)h + 4;
    case 3: case 4: return n + 4;
    case 5: return *(unsigned long *)(h + 22) + 0x1b;
    case 6: case 7: return n + 2;
    }
    return 0;
}
static unsigned long block_size(struct fk_rec *r, int g, int k) { return P32_GET(r->data) ? entry_size(g, k, r->type) : 0; }
static unsigned long font_crc(unsigned char *p, unsigned long z)   /* as in prog_c2.c: the block from byte 4 (the width */
{                                                                   /* table), continued over the glyph set it points to */
    unsigned char *set = P32_GET(*(P32T(uchar) *)p); unsigned long c = crc(0, p + 4, z - 4);
    return set ? crc(c, set, glyph_len) : c;
}
static void resources(int g, int keep)
{
    int k, was_loaded; unsigned long all = 0, z; struct fk_rec *r; FILE *f;
    for (k = 0; k < ((struct fk_grp *)P32_GET(g_res_groups))[g].n; k++) {
        was_loaded = ((struct fk_rec *)P32_GET(((struct fk_grp *)P32_GET(g_res_groups))[g].rec))[k].loaded; fk_auto_keys = 0;
        if (!was_loaded) {                      /* an unused slot of the offset table: the game would stop ("non-resource") */
            long off = 0; unsigned short magic = 0; int fh = ((struct fk_grp *)P32_GET(g_res_groups))[g].fh;
            lseek(fh, k * 4L + 4, SEEK_SET); read(fh, &off, 4); lseek(fh, off, SEEK_SET); read(fh, &magic, 2);
            if (magic != 0x4845) { fk_out("res %d.%d no resource (offset %lx)", g, k, off); continue; }
        }
        res_load(k, g); r = &((struct fk_rec *)P32_GET(((struct fk_grp *)P32_GET(g_res_groups))[g].rec))[k];
        z = block_size(r, g, k);
        f = fopen("DUMP.TXT", "a");
        /* (here) only blocks without heap pointers are hashed: sprite sets and packed blobs whole, a font without its
           sprite set pointer but with the set it points to, the sound blocks not at all - the heap layout under the
           memory limit is not the result */
        if (f) { fprintf(f, "res %d.%d type %d crc %08lx (%lu)\n", g, k, r->type, !P32_GET(r->data) ? 0UL : r->type == 1 || r->type >= 6 ? crc(0, P32_GET(r->data), z) :
                         r->type == 2 && z >= 4 ? font_crc(P32_GET(r->data), z) : 0UL, z); fclose(f); }
        all = crc(all, (unsigned char *)&z, 4);
        if (!was_loaded && !keep) res_release(k, g);     /* released again (by the game's own function): memory stays free */
    }
    fk_out("res %d: %d entries", g, ((struct fk_grp *)P32_GET(g_res_groups))[g].n);
}
/* res limit N: a block of N bytes is taken first, then the C heap is filled with held blocks of falling sizes (1 MB down
   to 16 bytes) until malloc fails for each size, and the N-byte block is given back: from then on the game's
   pf_mem_alloc finds at most about N bytes and makes room by its eviction stages.  The held blocks are never freed and
   not remembered. */
static int limited;                         /* res limit has run: res map gives the relation (below) */
static void memlimit(long keep)
{
    void *k = malloc((size_t)keep); unsigned long size;
    for (size = 1UL << 20; size >= 16; size >>= 1) while (malloc((size_t)size) != 0) ;
    if (k) free(k);
    fk_out("res limit %ld %s", keep, k ? "kept" : "no block");
    limited = 1;
}
/* res map: per group the loaded count of the group record, the resident entries (state != 0): number, locked number,
   CRC of their index list.  Lane 5.B: after `res limit`, a group whose unlocked resident entries are the newest of the
   group - every entry read so far (type not 15) from the lowest resident unlocked one on, with older unlocked ones
   evicted - is printed as that relation, without the counts: how many blocks fit under the limit is the C library's
   heap (its block headers, rounding and free list), not the program's.  The line then says that the loaded count is
   the resident count and gives the locked entries (number, CRC of their index list).  (That the cache evicts only
   when an allocation fails, one least recently used entry at a time, is the unit tests' mem1 and res2.) */
static void resmap(void)
{
    int g, k, nres, nlock, lo, older, suffix; unsigned long c, cl; struct fk_rec *r; extern int g_res_group_count;
    for (g = 0; g < g_res_group_count; g++) {
        nres = nlock = 0; c = cl = 0; lo = -1; older = -1; suffix = 1;
        for (k = 0; k < ((struct fk_grp *)P32_GET(g_res_groups))[g].n; k++) {
            r = &((struct fk_rec *)P32_GET(((struct fk_grp *)P32_GET(g_res_groups))[g].rec))[k];
            if (r->loaded) { nres++; nlock += r->locked; c = crc(c, (unsigned char *)&k, sizeof k); if (r->locked) cl = crc(cl, (unsigned char *)&k, sizeof k); else if (lo < 0) lo = k; }
            else if (r->type != 15 && !r->locked) { if (lo < 0) older = k; else suffix = 0; }
        }
        if (limited && lo >= 0 && older >= 0 && suffix) {
            if (((struct fk_grp *)P32_GET(g_res_groups))[g].nloaded == nres) fk_out("res map %d: loaded = resident, locked %d list %08lx, unlocked: the newest of the group", g, nlock, cl);
            else fk_out("res map %d: loaded %d resident %d, locked %d list %08lx, unlocked: the newest of the group", g, ((struct fk_grp *)P32_GET(g_res_groups))[g].nloaded, nres, nlock, cl);
        }
        else fk_out("res map %d: loaded %d resident %d locked %d list %08lx", g, ((struct fk_grp *)P32_GET(g_res_groups))[g].nloaded, nres, nlock, c);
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
