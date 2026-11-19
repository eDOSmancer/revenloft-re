/* Helpers of the view integration test (tests/integ/view1.txt), linked into that relinked program only, so that the
   shared fakes (tests/fake/script, the fake backend src/platform/fake) and the layouts of the other integration runs stay as they are.
   The script calls them with `call` (each returns 0, so the log shows no stray eax of a void game function):
     fk_v_cast     view_cast                 fk_v_frame   view_render_frame        fk_v_step   world_step
     fk_v_bits M   DUMP.TXT: number of the 128 x 128 map words with a bit of M set, CRC of the masked words
     fk_v_drawn    DUMP.TXT: CRCs of the four planes of the page drawn to (g_gfx_draw_page; unchained 320 x 400) */
#include <conio.h>
#include "script.h"
extern void view_cast(void), view_render_frame(void), world_step(void);
extern unsigned short g_level_map[128 * 128];
extern unsigned char g_gfx_draw_page;

int fk_v_cast(void) { view_cast(); return 0; }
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
