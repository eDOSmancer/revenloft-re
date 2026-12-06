/* VGA helpers of the video tests, see tests/include/vgat.h.  C89, Watcom 9.5b and 10.0a. */
#include <conio.h>
#include <i86.h>
#include <string.h>
#include "t.h"
#include "vgat.h"
#include "vram.h"

#define VMEM ((volatile unsigned char *)0xa0000)

static void bios_mode(int m)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = (unsigned short)m;
    int386(0x10, &r, &r);
}
void vt_modex(void)
{
    bios_mode(0x13);
    outp(0x3c4, 4); outp(0x3c5, 0x06);          /* chain-4 off, odd/even off, extended memory */
    outpw(0x3ce, 0x4005);                       /* read mode 0, write mode 0, 256-colour shift */
    outpw(0x3ce, 0x0506);                       /* graphics, A0000h 64 KB */
    outpw(0x3ce, 0x0003);                       /* no rotate, raster op copy */
    outpw(0x3ce, 0xff08);                       /* bit mask all */
    outpw(0x3ce, 0x0001);                       /* set/reset off */
    outpw(0x3c4, 0x0f02);
}
void vt_text(void) { bios_mode(3); }
unsigned char *vt_mem(void) { return (unsigned char *)VMEM; }
void vt_planes(int mask) { outpw(0x3c4, (unsigned short)(((mask & 0xff) << 8) | 2)); }
static void readmap(int plane) { outpw(0x3ce, (unsigned short)(((plane & 3) << 8) | 4)); }

unsigned char vt_pat(unsigned long seed, int plane, unsigned off)
{
    unsigned long h = (off + 1UL) * 2654435761UL ^ (seed * 40503UL + (unsigned long)plane * 0x9e3779b9UL);
    h ^= h >> 15; h *= 2246822519UL; h ^= h >> 13;
    return (unsigned char)h;
}
/* the pattern of the last seed, per plane, and a copy buffer for reading a plane back */
static unsigned char pat[4][0x10000u], rd[0x10000u]; static unsigned long pat_seed; static int pat_ok;
static void mkpat(unsigned long seed)
{
    int p; unsigned o;
    if (pat_ok && pat_seed == seed) return;
    for (p = 0; p < 4; p++) for (o = 0; o < 0x10000u; o++) pat[p][o] = vt_pat(seed, p, o);
    pat_seed = seed; pat_ok = 1;
}
void vt_fill(unsigned long seed)
{
    int p;
    mkpat(seed);
    for (p = 0; p < 4; p++) { vt_planes(1 << p); VMEMCPY_TO((void *)VMEM, pat[p], 0x10000u); }
    vt_planes(0x0f);
}
int vt_get(int plane, unsigned off) { readmap(plane); return VRD8(VMEM + (off & 0xffff)); }
void vt_put(int plane, unsigned off, int v) { vt_planes(1 << plane); VWR8(VMEM + (off & 0xffff), (unsigned char)v); vt_planes(0x0f); }

void vt_compare(unsigned long seed, vt_diff *d, long row0, long row1, long col0, long col1, unsigned page_base)
{
    int p; unsigned o; unsigned char v; long rel, r, c;
    mkpat(seed);
    d->changed = d->inside = 0; d->crc = 0; d->first = d->last = -1;
    for (p = 0; p < 4; p++) {
        readmap(p); memcpy(rd, VBLOCK((void *)VMEM, 0x10000u), 0x10000u);
        for (o = 0; o < 0x10000u; o++) {
            v = rd[o];
            if (v == pat[p][o]) continue;
            d->changed++;
            d->crc = t_crc_long(d->crc, (long)p << 16 | o); d->crc = t_crc(d->crc, &v, 1);
            if (d->first < 0 || (long)o < d->first) d->first = (long)o;
            if ((long)o > d->last) d->last = (long)o;
            rel = (long)o - (long)page_base;
            r = rel >= 0 ? rel / 80 : -((-rel + 79) / 80); c = rel - r * 80;
            if (r >= row0 && r < row1 && c >= col0 && c < col1) d->inside++;
        }
    }
}
unsigned long vt_crc_rect(unsigned page_base, int row0, int row1, int col0, int col1)
{
    int p, r, c; unsigned long crc = 0; unsigned char v;
    for (p = 0; p < 4; p++) {
        readmap(p);
        for (r = row0; r < row1; r++) for (c = col0; c < col1; c++) { v = VRD8(VMEM + ((page_base + (unsigned)(r * 80 + c)) & 0xffff)); crc = t_crc(crc, &v, 1); }
    }
    return crc;
}
int vt_pixel(unsigned page_base, int x, int y) { return vt_get(x & 3, page_base + (unsigned)(y * 80 + (x >> 2))); }
