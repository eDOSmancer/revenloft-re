/* Test harness of the CODE.2 integration runs (docs/REFACTOR.md 5.6): the program-specific script commands and the
   script's `call` events, for the fake platform backend src/platform/fake/irq_c2.c (which calls fk_quiet_point from the
   main loop's Space latch, once per iteration) and tests/fake/script/script.c (fk_program_command).
     dump / screen LABEL / res G     state and screen CRCs, resource group listings (DUMP.TXT)
     call load / save N / savelevel / dump / exit N    at the quiet point; the virtual clock stands still meanwhile
   (fk_frozen). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <io.h>
#include "script.h"
#include "vram.h"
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
    for (plane = 0; plane < 4; plane++) { outp(0x3cf, plane); fprintf(f, " %08lx", crc(0, VBLOCK(page, 32000), 32000)); }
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
   loaded itself is released again by its res_release (all of a group do not fit in memory).  The CRC does not depend on
   where the heap lies: a font block (type 2) starts with a pointer to its glyph sprite set, so its CRC is that of the
   block from byte 4 (the width table) continued over the sprite set it points to (the only block type that holds a
   pointer: sprite sets, sound, music and packed blocks are plain data). */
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
static void resources(int g)
{
    int k, was_loaded; unsigned long all = 0, z, c; struct fk_rec *r; FILE *f;
    for (k = 0; k < ((struct fk_grp *)P32_GET(g_res_groups))[g].n; k++) {
        was_loaded = ((struct fk_rec *)P32_GET(((struct fk_grp *)P32_GET(g_res_groups))[g].rec))[k].loaded; fk_auto_keys = 0;
        if (!was_loaded) {                      /* an unused slot of the offset table: the game would stop ("non-resource") */
            long off = 0; unsigned short magic = 0; int fh = ((struct fk_grp *)P32_GET(g_res_groups))[g].fh;
            lseek(fh, k * 4L + 4, SEEK_SET); read(fh, &off, 4); lseek(fh, off, SEEK_SET); read(fh, &magic, 2);
            if (magic != 0x4845) { fk_out("res %d.%d no resource (offset %lx)", g, k, off); continue; }
        }
        res_load(k, g); r = &((struct fk_rec *)P32_GET(((struct fk_grp *)P32_GET(g_res_groups))[g].rec))[k];
        z = block_size(r, g, k);
        if (!P32_GET(r->data)) c = 0;
        else if (r->type == 2 && z >= 4) { unsigned char *set = P32_GET(*(P32T(uchar) *)P32_GET(r->data)); c = crc(0, P32_GET(r->data) + 4, z - 4); if (set) c = crc(c, set, glyph_len); }
        else c = crc(0, P32_GET(r->data), z);
        f = fopen("DUMP.TXT", "a");
        if (f) { fprintf(f, "res %d.%d type %d crc %08lx (%lu)\n", g, k, r->type, c, z); fclose(f); }
        all = crc(all, (unsigned char *)&z, 4);
        if (!was_loaded) res_release(k, g);     /* released again (by the game's own function): memory stays free */
    }
    fk_out("res %d: %d entries", g, ((struct fk_grp *)P32_GET(g_res_groups))[g].n);
}
int fk_program_command(const char *w, int n, char a[5][48])
{
    n = n;
    if (!strcmp(w, "res")) resources((int)fk_value(a[0]));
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
