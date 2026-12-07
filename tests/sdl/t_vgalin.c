/* t_vgalin.c - lane 5.O (docs/refactor/native-inventory.md section 9, step (a)): the VGA model's linear storage
   (src/platform/host/vga.c compiled with PF_VGA_LINEAR: one byte per pixel, offset o of plane p at pixel 4o + p)
   against its planar storage.  tools/port/sdltest.py compiles vga.c twice and renames the public names of the
   planar object to pl_*, those of the linear object to ln_*; this program drives both with the same pseudo-random
   sequences of register writes and reads (sequencer, graphics controller with every write mode, function, rotate,
   set / reset, bit mask, read mode and read map, CRT controller, DAC, input status), video memory accesses of every
   width inside and outside the window (reads load the latches, write mode 1 copies them), the block forms and BIOS
   mode sets, compares every returned value at once and, every few operations and at the end, the four planes, the
   picture the CRT controller scans out (start address, offset, line compare, max scan line, double scan) and the DAC.
   Output: one line per sequence and the summary `t_vgalin: N operations, M comparisons, K differences`; exit 0 when K
   is 0.  No SDL, no game data. */
#include <stdio.h>
#include <string.h>

extern unsigned pl_inp(unsigned port), ln_inp(unsigned port);
extern unsigned pl_outp(unsigned port, unsigned v), ln_outp(unsigned port, unsigned v);
extern unsigned pl_inpw(unsigned port), ln_inpw(unsigned port);
extern unsigned pl_outpw(unsigned port, unsigned v), ln_outpw(unsigned port, unsigned v);
extern unsigned long pl_pf_vram_read(unsigned long a, int w), ln_pf_vram_read(unsigned long a, int w);
extern void pl_pf_vram_write(unsigned long a, unsigned long v, int w), ln_pf_vram_write(unsigned long a, unsigned long v, int w);
extern void pl_pf_vram_fill(unsigned long a, int c, unsigned long n), ln_pf_vram_fill(unsigned long a, int c, unsigned long n);
extern void pl_pf_vram_copy_to(unsigned long a, const void *s, unsigned long n), ln_pf_vram_copy_to(unsigned long a, const void *s, unsigned long n);
extern unsigned char *pl_pf_vram_block(unsigned long a, unsigned long n), *ln_pf_vram_block(unsigned long a, unsigned long n);
extern unsigned long pl_bios_video(unsigned long ax), ln_bios_video(unsigned long ax);
extern const unsigned char *pl_pf_vga_plane(int p), *ln_pf_vga_plane(int p);
extern int pl_pf_vga_scanout(unsigned char *pix, int maxrows, unsigned char *rgb), ln_pf_vga_scanout(unsigned char *pix, int maxrows, unsigned char *rgb);
extern unsigned pl_pf_vga_start_address(void), ln_pf_vga_start_address(void);
extern unsigned long pl_pf_vga_outside_accesses(void), ln_pf_vga_outside_accesses(void);
extern unsigned char *ln_pf_vga_pixels(void);
extern void pl_pf_vram_map_mask(unsigned m), ln_pf_vram_map_mask(unsigned m), pl_pf_vram_read_map(unsigned p), ln_pf_vram_read_map(unsigned p);
extern void pl_pf_vram_gc_mode(unsigned m), ln_pf_vram_gc_mode(unsigned m);

static unsigned long seed, ops, cmps, diffs;
static unsigned rnd(unsigned n) { seed = seed * 1103515245UL + 12345UL; return (unsigned)((seed >> 8) & 0xffffff) % n; }

static void same(unsigned long a, unsigned long b, const char *what, unsigned long arg)
{
    cmps++;
    if (a != b && diffs++ < 20) printf("  DIFF op %lu %s(%lx): planar %lx linear %lx\n", ops, what, arg, a, b);
}

static unsigned char pa[400 * 320], pb[400 * 320], ra[768], rb[768];
static void compare_all(void)
{
    int p, ka, kb;
    for (p = 0; p < 4; p++) { cmps++; if (memcmp(pl_pf_vga_plane(p), ln_pf_vga_plane(p), 0x10000) && diffs++ < 20) printf("  DIFF op %lu plane %d\n", ops, p); }
    memset(pa, 0x5a, sizeof pa); memset(pb, 0xa5, sizeof pb);
    ka = pl_pf_vga_scanout(pa, 400, ra); kb = ln_pf_vga_scanout(pb, 400, rb);
    same((unsigned long)ka, (unsigned long)kb, "scanout rows", 0);
    cmps++; if (ka == kb && memcmp(pa, pb, (size_t)ka * 320) && diffs++ < 20) printf("  DIFF op %lu scanout pixels\n", ops);
    cmps++; if (memcmp(ra, rb, sizeof ra) && diffs++ < 20) printf("  DIFF op %lu DAC\n", ops);
    same(pl_pf_vga_start_address(), ln_pf_vga_start_address(), "start", 0);
    same(pl_pf_vga_outside_accesses(), ln_pf_vga_outside_accesses(), "outside", 0);
}

/* an address: mostly inside the window, near the page bounds and the 64 KB wrap now and then, sometimes outside */
static unsigned long addr(void)
{
    switch (rnd(8)) {
    case 0: return 0xa0000UL + 0x8000UL - 8 + rnd(16);
    case 1: return 0xa0000UL + 0x10000UL - 4 + rnd(8);          /* the window's end: an access runs past it */
    case 2: return rnd(2) ? 0x9fffcUL + rnd(4) : 0x1000UL + rnd(64);
    default: return 0xa0000UL + rnd(0x10000);
    }
}

static void one_op(void)
{
    unsigned port, v, k; unsigned long a, x; unsigned char buf[64];
    ops++;
    switch (rnd(20)) {
    case 0: case 1:                                              /* sequencer: map mask mostly */
        v = rnd(4) ? 2 : rnd(8); pl_outp(0x3c4, v); ln_outp(0x3c4, v);
        v = rnd(256); pl_outp(0x3c5, v); ln_outp(0x3c5, v); break;
    case 2: case 3:                                              /* graphics controller: write mode, function, bit mask ... */
        v = rnd(9); pl_outp(0x3ce, v); ln_outp(0x3ce, v);
        v = v == 5 ? 0x40 | rnd(4) | (rnd(4) ? 0 : 8) : v == 8 ? (rnd(2) ? 0xff : rnd(256)) : rnd(256);
        pl_outp(0x3cf, v); ln_outp(0x3cf, v); break;
    case 4:                                                      /* a word write: index and value; or a register service */
        if (rnd(2)) {                                            /* of include/vram.h (VMAPMASK, VREADMAP, VGCMODE) */
            k = rnd(3); v = k == 2 ? 0x40 | rnd(2) : rnd(256);
            if (k == 0) { pl_pf_vram_map_mask(v); ln_pf_vram_map_mask(v); }
            else if (k == 1) { pl_pf_vram_read_map(v & 3); ln_pf_vram_read_map(v & 3); }
            else { pl_pf_vram_gc_mode(v); ln_pf_vram_gc_mode(v); }
            break;
        }
        port = rnd(3) ? 0x3c4 : rnd(2) ? 0x3ce : 0x3d4; v = rnd(0x10000);
        pl_outpw(port, v); ln_outpw(port, v); break;
    case 5:                                                      /* CRT controller: start, offset, line compare, ... */
        v = (unsigned[]){ 0x07, 0x09, 0x0c, 0x0d, 0x11, 0x12, 0x13, 0x14, 0x17, 0x18 }[rnd(10)];
        pl_outp(0x3d4, v); ln_outp(0x3d4, v); v = rnd(256); pl_outp(0x3d5, v); ln_outp(0x3d5, v); break;
    case 6:                                                      /* the DAC */
        if (rnd(3) == 0) { port = rnd(2) ? 0x3c8 : 0x3c7; v = rnd(256); pl_outp(port, v); ln_outp(port, v); }
        k = 1 + rnd(7); while (k--) { v = rnd(256); pl_outp(0x3c9, v); ln_outp(0x3c9, v); }
        break;
    case 7:                                                      /* reads of every port the model decodes */
        port = (unsigned[]){ 0x3c4, 0x3c5, 0x3ce, 0x3cf, 0x3d4, 0x3d5, 0x3cc, 0x3c7, 0x3c8, 0x3c9, 0x3da, 0x60 }[rnd(12)];
        same(pl_inp(port), ln_inp(port), "inp", port); break;
    case 8: case 9: case 10: case 11:                            /* video memory: reads load the latches */
        a = addr(); k = (unsigned[]){ 1, 1, 2, 4 }[rnd(4)];
        same(pl_pf_vram_read(a, (int)k), ln_pf_vram_read(a, (int)k), "read", a); break;
    case 12: case 13: case 14: case 15: case 16:                  /* writes through the write mode in force */
        a = addr(); k = (unsigned[]){ 1, 1, 2, 4 }[rnd(4)]; x = (unsigned long)rnd(0x10000) << 16 | rnd(0x10000);
        pl_pf_vram_write(a, x, (int)k); ln_pf_vram_write(a, x, (int)k); break;
    case 17:                                                      /* the block forms */
        a = addr(); k = 1 + rnd(64);
        if (rnd(3) == 0) { v = rnd(256); pl_pf_vram_fill(a, (int)v, k); ln_pf_vram_fill(a, (int)v, k); }
        else if (rnd(2)) { for (v = 0; v < k; v++) buf[v] = (unsigned char)rnd(256); pl_pf_vram_copy_to(a, buf, k); ln_pf_vram_copy_to(a, buf, k); }
        else { cmps++; if (memcmp(pl_pf_vram_block(a, k), ln_pf_vram_block(a, k), k) && diffs++ < 20) printf("  DIFF op %lu block(%lx, %u)\n", ops, a, k); }
        break;
    case 18:                                                      /* a latch copy: write mode 1 over a read */
        v = 0x41; pl_outpw(0x3ce, v << 8 | 5); ln_outpw(0x3ce, v << 8 | 5);
        a = addr(); same(pl_pf_vram_read(a, 1), ln_pf_vram_read(a, 1), "latch read", a);
        a = addr(); pl_pf_vram_write(a, 0, 1); ln_pf_vram_write(a, 0, 1); break;
    default:                                                      /* BIOS: query, mode 13h with / without clear (rarely) */
        if (rnd(40) == 0) { x = rnd(2) ? 0x13 : 0x93; same(pl_bios_video(x), ln_bios_video(x), "bios", x); }
        else same(pl_bios_video(0x0f00), ln_bios_video(0x0f00), "bios", 0x0f00);
        break;
    }
}

int main(void)
{
    static const unsigned long seeds[] = { 1, 0x5eed, 0xc0ffee, 0x13579bdf, 20261207 };
    unsigned s; unsigned long n;
    /* the layout claim of the linear storage, by hand: a byte written to plane p at offset o is pixel 4o + p */
    pl_bios_video(0x13); ln_bios_video(0x13);
    pl_outpw(0x3c4, 0x0402); ln_outpw(0x3c4, 0x0402);
    pl_pf_vram_write(0xa0000UL + 0x50, 0x77, 1); ln_pf_vram_write(0xa0000UL + 0x50, 0x77, 1);
    cmps++; if (ln_pf_vga_pixels()[4 * 0x50 + 2] != 0x77 && diffs++ < 20) printf("  DIFF pixel 4 * 0x50 + 2 is %02x, not 77\n", ln_pf_vga_pixels()[4 * 0x50 + 2]);
    cmps++; if (pl_pf_vga_plane(2)[0x50] != 0x77 && diffs++ < 20) printf("  DIFF planar plane 2 offset 0x50\n");
    compare_all();
    for (s = 0; s < sizeof seeds / sizeof seeds[0]; s++) {
        unsigned long d0 = diffs;
        seed = seeds[s];
        pl_bios_video(0x13); ln_bios_video(0x13);
        for (n = 0; n < 200000; n++) { one_op(); if (n % 5000 == 4999) compare_all(); }
        compare_all();
        printf("sequence %u (seed %lx): 200000 operations, %lu differences\n", s, seeds[s], diffs - d0);
    }
    printf("t_vgalin: %lu operations, %lu comparisons, %lu differences\n", ops, cmps, diffs);
    return diffs != 0;
}
