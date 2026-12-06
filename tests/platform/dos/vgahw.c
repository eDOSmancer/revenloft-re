/* VGA read-back helpers of the mode X tests (tests/platform/dos/t_vga*.c), declared in tests/include/vgahw.h;
   linked as link=platform/dos/vgahw.c.  C89, no game symbols; Watcom 9.5b and 10.0a.  The emulated VGA (DOSBox-X) is the device under test's memory: the four planes
   of the 64 KB window at 0xA0000 (256 KB, every page of both page sizes) are filled with a seeded pattern before a
   case and read back after it.

   Observation of a case (vh_obs): CRC-32 of the whole video memory in plane-major order (plane 0 bytes 0..0xFFFF,
   then planes 1, 2, 3 - pixel (offset * 4 + plane) of the linear 256 KB), the number of pixels that differ from
   the pattern, and the first / last differing pixel (lowest / highest linear pixel index offset * 4 + plane) as
   page:row,column for pages of vh_psz bytes (the test sets it to the page size of the mode under test: 0x8000 or
   0x4000; row = byte in page / 80, column = byte in page % 80 * 4 + plane).  The CRC is over the pixels only.
   vh_restore() then writes the pattern back where it changed.

   Register state the helpers set before a case (vh_regs): sequencer map mask 0x0F, graphics controller set/reset
   0, enable set/reset 0, rotate / function 0, read map 0, mode 0x40 (write mode 0, 256-colour shift), bit mask
   0xFF - the state the BIOS mode 13h set leaves and the routines assume. */
#include <stdio.h>
#include <string.h>
#include <conio.h>
#include "t.h"
#include "vgahw.h"
#include "vram.h"

unsigned char vh_pat[4][0x10000];      /* the pattern, per plane */
unsigned char vh_cur[4][0x10000];      /* the last read-back */
long vh_lo[4], vh_hi[4];               /* changed byte range per plane of the last read-back (lo > hi: none) */
unsigned long vh_n;                    /* changed pixels of the last read-back */
long vh_psz = 0x8000L;                 /* page size for the page:row,column of the report */

void vh_seq_w(int i, int v) { outp(0x3c4, i); outp(0x3c5, v); }
int vh_seq(int i) { outp(0x3c4, i); return inp(0x3c5); }
void vh_gc_w(int i, int v) { outp(0x3ce, i); outp(0x3cf, v); }
int vh_gc(int i) { outp(0x3ce, i); return inp(0x3cf); }
int vh_crtc(int i) { outp(0x3d4, i); return inp(0x3d5); }
void vh_crtc_w(int i, int v) { outp(0x3d4, i); outp(0x3d5, v); }

void vh_regs(void)
{
    vh_seq_w(2, 0x0f); vh_gc_w(0, 0); vh_gc_w(1, 0); vh_gc_w(3, 0); vh_gc_w(4, 0); vh_gc_w(5, 0x40); vh_gc_w(8, 0xff);
}

/* the pattern: seeded noise, every byte of every plane; seed 0 gives all zero */
void vh_make(unsigned long seed)
{
    int p; long o;
    t_seed(seed);
    for (p = 0; p < 4; p++) for (o = 0; o < 0x10000L; o++) vh_pat[p][o] = seed ? (unsigned char)(t_rand() >> 24) : 0;
}
void vh_write_all(void)
{
    int p;
    vh_regs();
    for (p = 0; p < 4; p++) { vh_seq_w(2, 1 << p); VMEMCPY_TO((void *)VH_VRAM, vh_pat[p], 0x10000); }
    vh_seq_w(2, 0x0f);
}
void vh_fill(unsigned long seed) { vh_make(seed); vh_write_all(); }

/* read all planes into vh_cur (leaves the latches holding the last byte of the window) */
void vh_read(void)
{
    int p;
    for (p = 0; p < 4; p++) { vh_gc_w(4, p); memcpy(vh_cur[p], VBLOCK((void *)VH_VRAM, 0x10000), 0x10000); }
    vh_gc_w(4, 0);
}

/* read back, compare with the pattern; returns the CRC */
unsigned long vh_scan(void)
{
    int p; long o; unsigned long c = 0;
    vh_regs(); vh_read(); vh_n = 0;
    for (p = 0; p < 4; p++) {
        c = t_crc(c, vh_cur[p], 0x8000); c = t_crc(c, vh_cur[p] + 0x8000, 0x8000);
        vh_lo[p] = 0x10000L; vh_hi[p] = -1;
        if (memcmp(vh_cur[p], vh_pat[p], 0x10000) == 0) continue;
        for (o = 0; o < 0x10000L; o++) if (vh_cur[p][o] != vh_pat[p][o]) { if (vh_lo[p] > o) vh_lo[p] = o; vh_hi[p] = o; vh_n++; }
    }
    return c;
}

/* "crc=... n=... lo=r,c hi=r,c" of the last scan into buf */
char *vh_text(char *buf, unsigned long crc)
{
    long lo = -1, hi = -1, a; int p;
    for (p = 0; p < 4; p++) {
        if (vh_hi[p] < 0) continue;
        a = vh_lo[p] * 4 + p; if (lo < 0 || a < lo) lo = a;
        a = vh_hi[p] * 4 + p; if (a > hi) hi = a;
    }
    if (lo < 0) { sprintf(buf, "crc=%08lx n=0", crc); return buf; }
    sprintf(buf, "crc=%08lx n=%lu lo=%ld:%ld,%ld hi=%ld:%ld,%ld", crc, vh_n, (lo >> 2) / vh_psz, (lo >> 2) % vh_psz / 80,
            (lo >> 2) % vh_psz % 80 * 4 + (lo & 3), (hi >> 2) / vh_psz, (hi >> 2) % vh_psz / 80, (hi >> 2) % vh_psz % 80 * 4 + (hi & 3));
    return buf;
}

/* the pattern back where the last scan saw a change */
void vh_restore(void)
{
    int p;
    vh_regs();
    for (p = 0; p < 4; p++) if (vh_hi[p] >= 0) {
        vh_seq_w(2, 1 << p); VMEMCPY_TO((void *)(VH_VRAM + vh_lo[p]), vh_pat[p] + vh_lo[p], (unsigned)(vh_hi[p] - vh_lo[p] + 1));
        vh_lo[p] = 0x10000L; vh_hi[p] = -1;
    }
    vh_seq_w(2, 0x0f);
}

/* print one case line "<id> <extra> crc=.. n=.. lo= hi=" of the scan that returned c, restore */
void vh_report(const char *id, const char *extra, unsigned long c)
{
    char b[96];
    t_line("%s%s%s %s", id, extra && *extra ? " " : "", extra ? extra : "", vh_text(b, c));
    vh_restore();
}
/* scan + report; returns the CRC */
unsigned long vh_case(const char *id, const char *extra)
{
    unsigned long c = vh_scan();
    vh_report(id, extra, c);
    return c;
}

/* the pixel (page of vh_psz bytes, row, column) in the last read-back / in the pattern */
int vh_px(int pg, long r, long c) { return vh_cur[c & 3][pg * vh_psz + r * 80 + (c >> 2)]; }
int vh_pat_px(int pg, long r, long c) { return vh_pat[c & 3][pg * vh_psz + r * 80 + (c >> 2)]; }

/* the DAC: n colours from index first into rgb (3 bytes each) */
void vh_dac_read(int first, int n, unsigned char *rgb)
{
    int k;
    outp(0x3c7, first);
    for (k = 0; k < 3 * n; k++) rgb[k] = (unsigned char)inp(0x3c9);
}
void vh_dac_write(int first, int n, const unsigned char *rgb)
{
    int k;
    outp(0x3c8, first);
    for (k = 0; k < 3 * n; k++) outp(0x3c9, rgb[k]);
}
