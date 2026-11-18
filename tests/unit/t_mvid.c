/* TWIN TEST: the video-state helpers of m390d0 (CODE.1: m164b0) that do no drawing: random seeding FUN_000390d0
   (a non-zero seed is returned and seeds rand; seed 0 takes the BIOS tick: only a property), page selectors
   FUN_000391b0 / FUN_000391c8 (callees FUN_00039fec / FUN_00039ffc faked: they record the page), the clip window
   FUN_000396c0 (clamped to the screen size, top and bottom rounded to rows of four) and its reader FUN_00039738
   (copies the 16 bytes of the window).  The video state block is addressed by its base: CODE.1 VID_000323d4,
   CODE.2 DAT_0005ef3c (twins.csv pairs the other symbols of the block wrongly; offsets are the same in both:
   width at +3, height at +5, current page +0x11, second page +0x12, clip left / right / top / bottom at
   +0x19 / +0x1d / +0x21 / +0x25). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
/* covers: FUN_000390d0 FUN_000391b0 FUN_000391c8 FUN_000396c0 FUN_00039738 */
extern unsigned short FUN_000390d0(unsigned short);
extern void FUN_000391b0(unsigned char), FUN_000391c8(unsigned char), FUN_000396c0(int, int, int, int), FUN_00039738(void *);
#ifdef TEST_CODE1
extern unsigned char VID_000323d4[];
#define VID VID_000323d4
#else
extern unsigned char DAT_0005ef3c[];
#define VID DAT_0005ef3c
#endif
static int fa, fb, na, nb;
void FUN_00039fec(int p) { fa = p; na++; }
void FUN_00039ffc(int p) { fb = p; nb++; }

int main(void)
{
    static const unsigned seeds[] = { 1, 2, 255, 256, 12345, 65535 };
    static const int v[] = { -5, -1, 0, 1, 3, 4, 5, 100, 199, 200, 319, 320, 1000 };
    int i, j, k, l, n = 0; unsigned short r; unsigned long c; unsigned char w[16], pg;
    t_stub_counting = 1;
    for (i = 0; i < 6; i++) {
        r = FUN_000390d0((unsigned short)seeds[i]); c = 0; for (k = 0; k < 8; k++) c = t_crc_long(c, rand());
        t_line("seed.%u ret=%u rand-crc=%08lx", seeds[i], r, c);
    }
    r = FUN_000390d0(0); t_prop("seed 0 returns the BIOS tick (low word, within 2 ticks)", (unsigned short)(*(unsigned short *)0x46c - r) <= 2);
    for (i = 0; i < 6; i++) {
        pg = (unsigned char)(i * 51); FUN_000391b0(pg); FUN_000391c8((unsigned char)(255 - pg));
        t_line("page.%d a=%d(%d) b=%d(%d) bytes=%d,%d", i, fa, na, fb, nb, VID[0x11], VID[0x12]);
    }
    VID[3] = 0x40; VID[4] = 0x01; VID[5] = 200; VID[6] = 0;       /* 320 x 200 */
    for (i = 0; i < 13; i++) for (j = 0; j < 13; j += 3) for (k = 0; k < 13; k += 4) for (l = 0; l < 13; l += 3) {
        FUN_000396c0(v[i], v[j], v[k], v[l]); FUN_00039738(w);
        c = t_crc(0, w, 16); n++;
        if (n % 5 == 0 || (i == 12 && j == 12)) t_line("clip.%d,%d,%d,%d left,right,top,bottom=%d,%d,%d,%d crc=%08lx", v[i], v[j], v[k], v[l],
            *(int *)(VID + 0x19), *(int *)(VID + 0x1d), *(int *)(VID + 0x21), *(int *)(VID + 0x25), c);
    }
    t_line("clip cases=%d", n);
    VID[3] = 0; VID[4] = 0; VID[5] = 0; VID[6] = 0; FUN_000396c0(0, 0, 0, 0); t_line("zero screen: %d,%d,%d,%d", *(int *)(VID + 0x19), *(int *)(VID + 0x1d), *(int *)(VID + 0x21), *(int *)(VID + 0x25));
    return t_done();
}
