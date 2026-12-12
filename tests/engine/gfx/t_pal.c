/* TWIN TEST: palette arithmetic of m42150 (CODE.1: m1be70), unmodified objects, on synthetic palettes: brighten by
   the light level of the configuration block (pal_apply_brightness), copy (pal_copy), set (pal_fill), blend towards
   a colour (pal_blend_toward), rotate (pal_rotate).  The callees outside the module (show palette, wait) are counting
   stubs.  Properties: hand-checked values of copy / set / rotate / blend; the CRC lines are captured, and the two
   programs' expected files must agree (make test lists the twin differences). */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* covers: pal_apply_brightness pal_copy pal_fill pal_blend_toward pal_rotate */
extern void pal_apply_brightness(unsigned char *pal);
extern void pal_copy(char *dst, int di, char *src, int si, int n);
extern void pal_fill(char *pal, int start, char r, char g, char b, int n);
extern void pal_blend_toward(unsigned char *pal, int first, int n, int mul, int sh, unsigned char *target);
extern void pal_rotate(unsigned char *pal, int a, int b, int n);
extern P32T(char) g_cfg;

static unsigned char pal[768], ref[768], blk[256];
static void fill(unsigned long seed) { int k; t_seed(seed); for (k = 0; k < 768; k++) pal[k] = (unsigned char)t_rand_n(64); memcpy(ref, pal, 768); }

int main(void)
{
    int lvl, k, ok; static unsigned char tgt[3] = { 63, 0, 32 };
    t_stub_counting = 1; P32_SET(g_cfg, (char *)blk);
    for (lvl = 0; lvl <= 70; lvl += 10) { fill(lvl); blk[0x6c] = (unsigned char)lvl; pal_apply_brightness(pal); t_line("brighten.l%d crc=%08lx", lvl, t_crc(0, pal, 768)); }
    t_check("brighten at level 0 changes nothing", (fill(1), blk[0x6c] = 0, pal_apply_brightness(pal), memcmp(pal, ref, 768)), 0);
    fill(2); pal_copy((char *)pal, 10, (char *)ref, 100, 5);
    t_check("copy: 5 entries from 100 to 10", memcmp(pal + 30, ref + 300, 15) == 0 && memcmp(pal, ref, 30) == 0 && memcmp(pal + 45, ref + 45, 768 - 45) == 0, 1);
    fill(3); pal_fill((char *)pal, 7, 1, 2, 3, 4);
    for (k = 0, ok = 1; k < 4; k++) if (pal[21 + 3 * k] != 1 || pal[22 + 3 * k] != 2 || pal[23 + 3 * k] != 3) ok = 0;
    t_check("set: 4 entries from 7 to (1,2,3)", ok && memcmp(pal, ref, 21) == 0 && memcmp(pal + 33, ref + 33, 768 - 33) == 0, 1);
    for (k = 0; k <= 8; k += 2) { fill(4); pal_blend_toward(pal, 16, 32, k, 3, tgt); t_line("blend.m%d crc=%08lx", k, t_crc(0, pal, 768)); }
    fill(5); pal_blend_toward(pal, 0, 256, 0, 3, tgt); t_check("blend with factor 0 gives the target", pal[300] == 63 && pal[301] == 0 && pal[302] == 32, 1);
    fill(6); pal_rotate(pal, 32, 0, 8); t_line("rotate crc=%08lx", t_crc(0, pal, 768));
    t_check("rotate: 8 entries, the set is unchanged", t_crc(0, pal, 96) == t_crc(0, ref, 96) && memcmp(pal + 96 + 24, ref + 96 + 24, 768 - 120) == 0, 1);
    printf("stubs hit:"); t_stub_report(); t_line("");
    return t_done();
}
