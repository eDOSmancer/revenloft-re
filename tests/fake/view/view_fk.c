/* Helpers of the view integration test (tests/integ/view1.txt), linked into that relinked program only, so that the
   shared fakes (tests/fake/script, the fake backend src/platform/fake) and the layouts of the other integration runs stay as they are.
   The script calls them with `call` (each returns 0, so the log shows no stray eax of a void game function):
     fk_v_cast     view_cast                 fk_v_frame   view_render_frame        fk_v_step   world_step
     fk_v_bits M   DUMP.TXT: number of the 128 x 128 map words with a bit of M set, CRC of the masked words
     fk_v_drawn    DUMP.TXT: CRCs of the four planes of the page drawn to (g_gfx_draw_page; unchained 320 x 400)
     fk_v_cell C R the map word of cell (C, R) and the map size
     fk_v_wake I DC DR  monster I made an ambient sleeper (flags MONSTER_AMBIENT only, timer 0, state word 0) at the
                   party's cell + (DC, DR), then one view_render_frame; prints the cell's word and the monster's flags,
                   timer and state word (bit 0: move_pending, set by mon_move_ambient when the cell has bit 6 and the
                   party is within 4 cells)
     fk_v_amap     automap_build_cells, then the number of shown cells and the CRC of g_automap_cells */
#include <conio.h>
#include "script.h"
extern void view_cast(void), view_render_frame(void), world_step(void);
extern unsigned short g_level_map[128 * 128];
extern unsigned char g_gfx_draw_page;

#ifdef TEST_MODULAR
extern void level_apply_view_cells(void);
int fk_v_cast(void) { view_cast(); level_apply_view_cells(); return 0; }   /* step 3.7: the cast as the reference's */
#else
int fk_v_cast(void) { view_cast(); return 0; }
#endif
int fk_v_frame(void) { view_render_frame(); return 0; }
int fk_v_step(void) { world_step(); return 0; }
int fk_v_bits(int mask)
{
    long i, n = 0; unsigned long c = 0; unsigned short x;
    for (i = 0; i < 128L * 128; i++) { x = (unsigned short)(g_level_map[i] & mask); if (x) n++; c = fk_crc(c, (unsigned char *)&x, 2); }
    fk_out("  bits %x: %ld words, crc %08lx", mask, n, c);
    return 0;
}
int fk_v_drawn(void)
{
    int p, oldidx, oldmap; unsigned long c[4]; unsigned char *page = (unsigned char *)0xa0000 + g_gfx_draw_page * 0x8000;
    oldidx = inp(0x3ce); outp(0x3ce, 4); oldmap = inp(0x3cf);
    for (p = 0; p < 4; p++) { outp(0x3cf, p); c[p] = fk_crc(0, page, 32000); }
    outp(0x3cf, oldmap); outp(0x3ce, oldidx);
    fk_out("  drawn page %d planes %08lx %08lx %08lx %08lx", g_gfx_draw_page, c[0], c[1], c[2], c[3]);
    return 0;
}
/* step 3.7: a cell's word, the monster wake-up, the automap cells */
extern unsigned char g_level_header[0x2a4];
extern unsigned char g_automap_cells[16384];
extern void automap_build_cells(void);
struct fk_mon { long row, col; unsigned long flags; unsigned short cell, type; short timer, count; unsigned short bits; };
extern struct fk_mon g_monsters[];
static int fk_w(void) { return *(unsigned short *)(g_level_header + 1); }
int fk_v_cell(int col, int row)
{
    fk_out("  cell %d,%d word %04x (of %d x %d)", col, row, g_level_map[row * fk_w() + col], fk_w(), *(unsigned short *)(g_level_header + 3));
    return 0;
}
int fk_v_wake(int i, int dcol, int drow)
{
    extern long g_party_x, g_party_y; struct fk_mon *m = &g_monsters[i];
    int col = (int)(g_party_x >> 16) + dcol, row = (int)(g_party_y >> 16) + drow;
    m->row = ((long)row << 16) | 0x8000; m->col = ((long)col << 16) | 0x8000; m->flags = 0x4000000UL;
    m->cell = (unsigned short)(row * fk_w() + col); m->timer = 0; m->bits = 0;
    view_render_frame();
    fk_out("  wake %d at %+d,%+d (cell %d,%d word %04x): n %d flags %08lx timer %d bits %04x", i, dcol, drow, col, row,
           g_level_map[m->cell], *(short *)(g_level_header + 0x28a), m->flags, m->timer, m->bits);
    return 0;
}
int fk_v_amap(void)
{
    int k, n = 0;
    automap_build_cells();
    for (k = 0; k < 16384; k++) if (g_automap_cells[k] != 0xff) n++;
    fk_out("  automap cells: %d shown, crc %08lx", n, fk_crc(0, g_automap_cells, 16384));
    return 0;
}
/* 4 bytes of initialised data, no use: the dump prints the size of the data from g_automap_cells to the C library's
   ___Argc, which includes the paragraph alignment of the uninitialised data behind _DATA; the modular program has 8
   bytes of _DATA more than the reference (initialised statics of phase-3 objects), and with the helpers above the
   reference's _DATA ended exactly on a paragraph, so that the two printed sizes differed by 16 (layout only) */
int fk_v_data_pad = 1;
