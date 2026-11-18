/* Class 2 unit test, CODE.1 (Watcom 9.5b): the palette remap tables of the character generator m10010 with the real
   colour search of m15880 linked (both unmodified objects of the build, generated stubs for the rest).
     FUN_00014a0c  five fade levels of the palette towards white: B00035ff8_eu[lv][k] = nearest colour (FUN_00015a34 builds
                   the k-d tree, FUN_00015b64 searches it)
     FUN_00014b18  grey ramp tables: B00035af8_eu[5][256] (luma classes against the first 0x1c colours), then the
                   assembler FUN_0001cbd4 (a1c7a0, scaling code) is given the table; here a fake of the driver that records
                   its argument and the CRC of the table at that moment
   Fixture: the palette B000364f8_eu (768 bytes) of several kinds, seeded; the whole uninitialised data of m10010 is
   marked first and shown unchanged outside the output tables (t_crc_except).  The tail bytes of both output tables beyond
   what the C source writes are looked at too (the 14a0c table is 5 x 256 bytes). */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: FUN_00014a0c FUN_00014b18 */
extern void FUN_00014a0c(void);
extern void FUN_00014b18(void);
extern unsigned char B000364f8_eu[768];
extern unsigned char B00035ff8_eu[1024];    /* really 5 x 256 bytes up to the palette */
extern unsigned char B00035af8_eu[1280];
static int fake_calls; static void *fake_arg; static unsigned long fake_crc;
void FUN_0001cbd4(void *tab) { fake_calls++; fake_arg = tab; fake_crc = t_crc(0, tab, 1280); }

static void mkpal(int kind, int seed)
{
    int k;
    t_seed(seed);
    for (k = 0; k < 768; k++) switch (kind) {
        case 0: B000364f8_eu[k] = t_rand_n(64); break;
        case 1: B000364f8_eu[k] = (k / 3) / 4; break;                    /* grey ramp, entry 0 black */
        case 2: B000364f8_eu[k] = 63 - (k / 3) / 4; break;               /* descending ramp */
        case 3: B000364f8_eu[k] = ((k / 3) < 0x1c) ? (k / 3) * 2 : t_rand_n(64); break; /* first 28 entries ascending red */
        case 4: B000364f8_eu[k] = 63; break;
        case 5: B000364f8_eu[k] = 0; break;
        default: B000364f8_eu[k] = t_rand_n(8) * 9;
    }
}

int main(void)
{
    int kind, seed, changed = 0; unsigned char *lo, *hi; t_span ex[1]; unsigned long before, after;
    t_check("region m10010.bss known", t_region("m10010.bss", &lo, &hi), 1);
    for (kind = 0; kind < 7; kind++) for (seed = 1; seed <= (kind == 0 ? 4 : 1); seed++) {
        mkpal(kind, seed * 313 + kind);
        t_fill(lo, hi, 0x5a); mkpal(kind, seed * 313 + kind);
        ex[0].p = B00035ff8_eu; ex[0].n = 1280;
        before = t_crc_except(lo, hi, ex, 1);
        FUN_00014a0c();
        after = t_crc_except(lo, hi, ex, 1); if (before != after) changed++;
        t_line("fade.k%d.s%d crc=%08lx lv0=%02x%02x%02x lv4=%02x%02x%02x", kind, seed, t_crc(0, B00035ff8_eu, 1280),
               B00035ff8_eu[0], B00035ff8_eu[1], B00035ff8_eu[2], B00035ff8_eu[1024 + 7], B00035ff8_eu[1024 + 100], B00035ff8_eu[1279]);
        t_fill(lo, hi, 0x5a); mkpal(kind, seed * 313 + kind);
        ex[0].p = B00035af8_eu; ex[0].n = 1280; fake_calls = 0;
        before = t_crc_except(lo, hi, ex, 1);
        FUN_00014b18();
        after = t_crc_except(lo, hi, ex, 1); if (before != after) changed++;
        t_line("grey.k%d.s%d crc=%08lx t0=%u,%u,%u,%u,%u,%u,%u,%u calls=%d arg_is_table=%d crc_at_call=%08lx", kind, seed, t_crc(0, B00035af8_eu, 1280),
               B00035af8_eu[0], B00035af8_eu[1], B00035af8_eu[2], B00035af8_eu[3], B00035af8_eu[100], B00035af8_eu[200], B00035af8_eu[255], B00035af8_eu[256 + 7],
               fake_calls, fake_arg == (void *)B00035af8_eu, fake_crc);
    }
    t_check("cases that changed data outside the output tables", changed, 0);
    return t_done();
}
