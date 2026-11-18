/* Class 2 unit test, CODE.1 (Watcom 9.5b): the palette remap tables of the character generator m10010 with the real
   colour search of m15880 linked (both unmodified objects of the build, generated stubs for the rest).
     chargen_build_fade_tables  five fade levels of the palette towards white: g_fade_tables[lv][k] = nearest colour (colormatch_build builds
                   the k-d tree, colormatch_nearest searches it)
     chargen_build_grey_tables  grey ramp tables: g_grey_tables[5][256] (luma classes against the first 0x1c colours), then the
                   assembler gfx_set_colour_map (a1c7a0, scaling code) is given the table; here a fake of the driver that records
                   its argument and the CRC of the table at that moment
   Fixture: the palette g_palette (768 bytes) of several kinds, seeded; the whole uninitialised data of m10010 is
   marked first and shown unchanged outside the output tables (t_crc_except).  The tail bytes of both output tables beyond
   what the C source writes are looked at too (the 14a0c table is 5 x 256 bytes). */
#include <stdio.h>
#include <string.h>
#include "t.h"
extern void chargen_build_fade_tables(void);
extern void chargen_build_grey_tables(void);
extern unsigned char g_palette[768];
extern unsigned char g_fade_tables[1024];    /* really 5 x 256 bytes up to the palette */
extern unsigned char g_grey_tables[1280];
static int fake_calls; static void *fake_arg; static unsigned long fake_crc;
void gfx_set_colour_map(void *tab) { fake_calls++; fake_arg = tab; fake_crc = t_crc(0, tab, 1280); }

static void mkpal(int kind, int seed)
{
    int k;
    t_seed(seed);
    for (k = 0; k < 768; k++) switch (kind) {
        case 0: g_palette[k] = t_rand_n(64); break;
        case 1: g_palette[k] = (k / 3) / 4; break;                    /* grey ramp, entry 0 black */
        case 2: g_palette[k] = 63 - (k / 3) / 4; break;               /* descending ramp */
        case 3: g_palette[k] = ((k / 3) < 0x1c) ? (k / 3) * 2 : t_rand_n(64); break; /* first 28 entries ascending red */
        case 4: g_palette[k] = 63; break;
        case 5: g_palette[k] = 0; break;
        default: g_palette[k] = t_rand_n(8) * 9;
    }
}

int part_palmap(void)
{
    int kind, seed, changed = 0; unsigned char *lo, *hi; t_span ex[1]; unsigned long before, after;
    t_check("region m10010.bss known", t_region("m10010.bss", &lo, &hi), 1);
    for (kind = 0; kind < 7; kind++) for (seed = 1; seed <= (kind == 0 ? 4 : 1); seed++) {
        mkpal(kind, seed * 313 + kind);
        t_fill(lo, hi, 0x5a); mkpal(kind, seed * 313 + kind);
        ex[0].p = g_fade_tables; ex[0].n = 1280;
        before = t_crc_except(lo, hi, ex, 1);
        chargen_build_fade_tables();
        after = t_crc_except(lo, hi, ex, 1); if (before != after) changed++;
        t_line("fade.k%d.s%d crc=%08lx lv0=%02x%02x%02x lv4=%02x%02x%02x", kind, seed, t_crc(0, g_fade_tables, 1280),
               g_fade_tables[0], g_fade_tables[1], g_fade_tables[2], g_fade_tables[1024 + 7], g_fade_tables[1024 + 100], g_fade_tables[1279]);
        t_fill(lo, hi, 0x5a); mkpal(kind, seed * 313 + kind);
        ex[0].p = g_grey_tables; ex[0].n = 1280; fake_calls = 0;
        before = t_crc_except(lo, hi, ex, 1);
        chargen_build_grey_tables();
        after = t_crc_except(lo, hi, ex, 1); if (before != after) changed++;
        t_line("grey.k%d.s%d crc=%08lx t0=%u,%u,%u,%u,%u,%u,%u,%u calls=%d arg_is_table=%d crc_at_call=%08lx", kind, seed, t_crc(0, g_grey_tables, 1280),
               g_grey_tables[0], g_grey_tables[1], g_grey_tables[2], g_grey_tables[3], g_grey_tables[100], g_grey_tables[200], g_grey_tables[255], g_grey_tables[256 + 7],
               fake_calls, fake_arg == (void *)g_grey_tables, fake_crc);
    }
    t_check("cases that changed data outside the output tables", changed, 0);
    return 0;
}
