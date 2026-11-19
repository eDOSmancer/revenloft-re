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
   pointers have CRCs that depend on the heap layout: valid while the code is byte-identical (phases 1 - 2), except the
   fonts' pointer to their sprite set (block_crc). */
struct fk_rec { unsigned short type : 4, locked : 1; unsigned char loaded; unsigned short used; unsigned char *data; };
struct fk_grp { int fh, nloaded, n; struct fk_rec *rec; };
extern struct fk_grp *g_res_groups; extern void res_load(int, int), res_release(int, int);
/* the CRC of a resident block; a font (type 2) starts with the pointer to its sprite set, another heap block: it is
   CRCed as the distance between the two, which stays when the heap moves (it moves with the program's uninitialised
   data, which a change of the game can grow: phase 3 step 3.5) */
static unsigned long block_crc(int type, unsigned char *p, unsigned long n)
{
    unsigned long v;
    if (type != 2 || n < 4) return crc(0, p, n);
    v = *(unsigned long *)p - (unsigned long)p;
    return crc(crc(0, (unsigned char *)&v, 4), p + 4, n - 4);
}
static void resources(int g)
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
        z = r->data ? (*(unsigned long *)(r->data - 14) & ~1UL) : 0; z = z > 30 ? z - 30 : 0;
        f = fopen("DUMP.TXT", "a");
        if (f) { fprintf(f, "res %d.%d type %d crc %08lx (%lu)\n", g, k, r->type, r->data ? block_crc(r->type, r->data, z) : 0UL, z); fclose(f); }
        all = crc(all, (unsigned char *)&z, 4);
        if (!was_loaded) res_release(k, g);     /* released again (by the game's own function): memory stays free */
    }
    fk_out("res %d: %d entries", g, g_res_groups[g].n);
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
