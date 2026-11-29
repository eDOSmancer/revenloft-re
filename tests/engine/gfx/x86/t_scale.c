/* Unit test (class 4 "device": runs on the emulated VGA of DOSBox-X, docs/REFACTOR.md 4.7 and step 3.9), CODE.1
   (Watcom 9.5b): the four self-modifying scaled blitters of a1c7a0 (src/engine/gfx/x86/scale.asm), unmodified object
   build/CODE1/cc/A1C7A0.OBJ, with the VGA module a19ca0 (pf_video_pixel_address, and pf_video_set_mode /
   pf_video_set_draw_page to set the page layout: mode 1 = 16 KB pages, mode 3 = 32 KB pages).  tests/vgat.c fills the
   four planes with a known pattern; after each call the whole video memory is compared with it (changed bytes, CRC of
   the changed (plane, offset, value) triples, first / last changed offset relative to the page).
   Arguments (stack): the x routines (num, den, sprite, row, col), the xy routines (num_x, den_x, num_y, den_y, sprite,
   row, col); (row, col) goes to pf_video_pixel_address: byte row * 80 + col / 4 of the draw page, plane col & 3.  Nothing
   is clipped.  Sprite header: word +0 = S, word +2 = A, word +4 = B, byte +6 = w, byte +8 = key colour, pixels from +9.
   Source columns c = 0 .. 8w - 1 (outer loop, output plane mask 0x11 << plane rotated per output column, the byte
   address advancing on the carry); source rows r (inner loop, output row + 80 per written row).  A source column
   (row) is written floor(acc / den) times: the accumulator starts at den / 2, gets + num per column (row), - den per
   output column (row); the row accumulator restarts at den / 2 for every output column.
   gfx_blit_scaled_x_keyed       one num / den for both directions; rows = A; src(c, r) = 9 + r * (8w + 1) + (c & 3) * 2w
                                 + (c >> 2); pixels equal to the key colour are not written.
   gfx_blit_scaled_x_mapped_keyed  the same loops, every pixel mapped through the colour map before the key test, BUT
                                 three self-modifying stores are one byte off (4.7): the 16-bit stores into the
                                 immediates of "add edx, num" (twice: column and row accumulator) and of "add esi, 2w"
                                 (source column step) hit bytes 1..2 of the 32-bit immediate, whose byte 0 is 0x78 and
                                 byte 3 is 0.  Effect (as run): num acts as 256 * num + 0x78 and the column step is
                                 512 w + 0x78.  num = 0 therefore draws (as 120 / den); the source columns are read
                                 from far behind the sprite (the test gives the routine a 128 KB buffer of known bytes).
                                 Ratios (256 num + 120) / den much above 1 write past the video memory and are not run:
                                 that covers every ratio the other blitters are called with (num < den, small numbers).
   gfx_blit_scaled_xy_keyed      separate num_x / den_x (columns) and num_y / den_y (rows); rows = B; src(c, r) = 9 +
                                 (c & 3) * (S / 4) + (c >> 2) + r * 2w; key colour skipped.
   gfx_blit_scaled_xy_mapped     as xy_keyed with every pixel mapped through the colour map, no key test (opaque).
   Cases: ratios of the game (chargen: num_x 0 .. 6 over 10 and over 6, 1 / 1 vertically) and others (enlarging,
   shrinking, unequal); w 1 .. 3; A / B 1, 5, 16; the four plane alignments of col; the right edge (col 316 .. 319:
   output runs into the next row, nothing clips); both pages of both page sizes; identity and seeded colour maps (set
   with gfx_set_colour_map, tested by t_remap); key colours present in about a quarter of the pixels.
   Arms: accumulator below / reaching den on the first step, repeated output (ratio > 1), dropped source (< 1), num = 0
   (x_keyed / xy: nothing drawn; x_mapped_keyed: drawn, see above), key equal / not equal, plane mask carry.
   Property (an assertion beyond the captured values): for ratio 1 (num = den; x_mapped_keyed: num = 0, den = 120) every
   output pixel equals the source formula above (through the map; key pixels keep the pattern) and nothing outside
   the bytes of the 8w x rows output pixels change (at most one changed byte per non-key pixel, all between the first
   and the last of their offsets). */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "vgat.h"
/* covers: gfx_blit_scaled_x_mapped_keyed gfx_blit_scaled_x_keyed gfx_blit_scaled_xy_keyed gfx_blit_scaled_xy_mapped */
extern void gfx_blit_scaled_x_mapped_keyed(int num, int den, unsigned char *spr, int row, int col);
extern void gfx_blit_scaled_x_keyed(int num, int den, unsigned char *spr, int row, int col);
extern void gfx_blit_scaled_xy_keyed(int nx, int dx, int ny, int dy, unsigned char *spr, int row, int col);
extern void gfx_blit_scaled_xy_mapped(int nx, int dx, int ny, int dy, unsigned char *spr, int row, int col);
extern void gfx_set_colour_map(unsigned char *tab);
extern int pf_video_set_mode(int mode, unsigned char *info);
extern void pf_video_set_draw_page(int page);

static unsigned char src[0x20000L], map[256];
static unsigned long seed = 7; static int bad, mode, page; static unsigned base;

static void mkspr(unsigned S, unsigned A, unsigned B, unsigned w, int key, unsigned long sd)
{
    long k;
    t_seed(sd);
    for (k = 0; k < (long)sizeof src; k++) src[k] = (unsigned char)(t_rand_n(4) == 0 ? key : t_rand());
    src[0] = (unsigned char)S; src[1] = (unsigned char)(S >> 8); src[2] = (unsigned char)A; src[3] = (unsigned char)(A >> 8);
    src[4] = (unsigned char)B; src[5] = (unsigned char)(B >> 8); src[6] = (unsigned char)w; src[7] = 0; src[8] = (unsigned char)key;
}
static void mkmap(int kind)
{
    int i; t_seed(500 + kind);
    for (i = 0; i < 256; i++) map[i] = (unsigned char)(kind == 0 ? i : kind == 1 ? 255 - i : (int)t_rand_n(256));
    gfx_set_colour_map(map);
}
static void setpage(int m, int p)
{
    static unsigned char info[16];
    if (m != mode) { pf_video_set_mode(m, info); mode = m; }
    pf_video_set_draw_page(p); page = p; base = (unsigned)p * (m == 3 ? 0x8000u : 0x4000u);
}

/* ratio-1 property: the pixel of source column c, row r at (row + r, col + c) */
static long srcoff(int kind, unsigned S, unsigned w, unsigned c, unsigned r)
{
    switch (kind) {
    case 0: return 9L + r * (8L * w + 1) + (c & 3) * 2L * w + (c >> 2);
    case 1: { long step = 512L * w + 0x78; return 9L + r * (8L * w + 1) + (long)(c & 3) * step + (long)(c >> 2) * (4 * step - (8L * w - 1)); }
    default: return 9L + (c & 3) * (long)(S / 4) + (c >> 2) + r * 2L * w;
    }
}
static long nexp, lo, hi;
static int check1(int kind, unsigned S, unsigned w, unsigned rows, int row, int col)
{
    unsigned c, r; int errs = 0, want, got, mapped = kind == 1 || kind == 3; long o;
    nexp = 0; lo = 0x7fffffffL; hi = -1;
    for (c = 0; c < 8 * w; c++) for (r = 0; r < rows; r++) {
        int x = col + (int)c, y = row + (int)r;
        unsigned off = base + (unsigned)(y * 80 + x / 4);
        o = srcoff(kind, S, w, c, r);
        want = mapped ? map[src[o]] : src[o];
        if (kind != 3 && want == src[8]) want = vt_pat(seed, x & 3, off); else nexp++;
        if ((long)off < lo) lo = (long)off;
        if ((long)off > hi) hi = (long)off;
        got = vt_get(x & 3, off);
        if (got != want) errs++;
    }
    return errs;
}

static void run(int kind, const char *id, int nx, int dx, int ny, int dy, int row, int col, int ratio1, unsigned S, unsigned w, unsigned rows)
{
    vt_diff d; int e = -1; char line[200];
    vt_modex(); vt_fill(seed);
    switch (kind) {
    case 0: gfx_blit_scaled_x_keyed(nx, dx, src, row, col); break;
    case 1: gfx_blit_scaled_x_mapped_keyed(nx, dx, src, row, col); break;
    case 2: gfx_blit_scaled_xy_keyed(nx, dx, ny, dy, src, row, col); break;
    default: gfx_blit_scaled_xy_mapped(nx, dx, ny, dy, src, row, col);
    }
    vt_compare(seed, &d, 0, 0, 0, 0, base);
    if (ratio1) { e = check1(kind, S, w, rows, row, col); if (e || d.changed > nexp || (d.changed && (d.first < lo || d.last > hi))) bad++; }
    sprintf(line, "%s m%d.p%d changed=%ld crc=%08lx first=%ld last=%ld", id, mode, page, d.changed, d.crc,
            d.first < 0 ? -1L : d.first - (long)base, d.last < 0 ? -1L : d.last - (long)base);
    if (ratio1) t_line("%s ratio1: written<=%ld wrong=%d", line, nexp, e); else t_line("%s", line);
}

int main(void)
{
    static const int gx[][4] = { { 0, 10, 1, 1 }, { 1, 10, 1, 1 }, { 3, 10, 1, 1 }, { 6, 10, 1, 1 }, { 1, 6, 1, 1 }, { 5, 6, 1, 1 }, { 6, 6, 1, 1 },
                                 { 3, 2, 1, 1 }, { 1, 1, 3, 2 }, { 2, 3, 4, 5 }, { 5, 4, 7, 4 }, { 7, 3, 1, 2 }, { 1, 1, 1, 1 }, { 9, 9, 9, 9 } };
    static const int xr[][2] = { { 1, 1 }, { 1, 2 }, { 2, 3 }, { 3, 2 }, { 2, 1 }, { 5, 4 }, { 1, 3 }, { 7, 10 }, { 0, 5 }, { 10, 10 } };
    static const int xm[][2] = { { 0, 120 }, { 0, 240 }, { 0, 100 }, { 0, 60 }, { 1, 376 }, { 1, 500 }, { 1, 752 }, { 2, 632 }, { 2, 1264 }, { 3, 1000 } };
    static const unsigned ws[] = { 1, 2, 3 }, hs[] = { 1, 5, 16 };
    int k, a, b, al, m, p, kind; char id[80];
    t_stub_counting = 1;
    setpage(3, 0); mkmap(0);
    /* x_keyed and x_mapped_keyed: ratios, sizes, alignments */
    for (kind = 0; kind < 2; kind++) for (k = 0; k < 10; k++) for (a = 0; a < 3; a++) for (b = 0; b < 3; b++) {
        int nx = kind ? xm[k][0] : xr[k][0], dx = kind ? xm[k][1] : xr[k][1], r1 = kind ? (nx == 0 && dx == 120) : nx == dx;
        al = (k + a + b) & 3;
        mkspr(0, hs[b], 0, ws[a], 0x37, 1000 + kind * 100 + k * 10 + a * 3 + b);
        if (kind) mkmap(k & 1 ? 2 : 1);
        sprintf(id, "%s.%d/%d.w%u.h%u.a%d", kind ? "xmap" : "x", nx, dx, ws[a], hs[b], al);
        run(kind, id, nx, dx, 0, 0, 40 + b, 100 + al, r1, 0, ws[a], hs[b]);
    }
    /* xy_keyed and xy_mapped: the game's ratios and others */
    for (kind = 2; kind < 4; kind++) for (k = 0; k < 14; k++) for (a = 0; a < 3; a++) for (b = 0; b < 3; b++) {
        unsigned S = 8 * ws[a] * hs[b] + (k == 13 ? 4 : 0);
        int r1 = gx[k][0] == gx[k][1] && gx[k][2] == gx[k][3];
        al = (k + a * 2 + b) & 3;
        mkspr(S, 0, hs[b], ws[a], 0x37, 2000 + kind * 100 + k * 10 + a * 3 + b);
        if (kind == 3) mkmap(k & 1 ? 2 : 1);
        sprintf(id, "%s.%d/%d,%d/%d.w%u.h%u.a%d%s", kind == 2 ? "xy" : "xymap", gx[k][0], gx[k][1], gx[k][2], gx[k][3], ws[a], hs[b], al, k == 13 ? ".S+4" : "");
        run(kind, id, gx[k][0], gx[k][1], gx[k][2], gx[k][3], 60 + b, 200 + al, r1, S, ws[a], hs[b]);
    }
    /* pages and page sizes, and the right edge (no clipping: the output runs into the next row) */
    for (m = 1; m <= 3; m += 2) for (p = 0; p < 2; p++) for (kind = 0; kind < 4; kind++) for (al = 0; al < 4; al++) {
        unsigned S = 8 * 2 * 5;
        setpage(m, p); mkmap(2);
        mkspr(S, 5, 5, 2, 0x55, 3000 + m * 100 + p * 10 + kind * 4 + al);
        sprintf(id, "edge.k%d.c%d", kind, 316 + al);
        if (kind == 1) run(kind, id, 0, 120, 0, 0, 150, 316 + al, 1, S, 2, 5);
        else run(kind, id, 1, 1, 1, 1, 150, 316 + al, 1, S, 2, 5);
        sprintf(id, "page.k%d.a%d", kind, al);
        if (kind == 1) run(kind, id, 0, 90, 0, 0, 10, 8 + al, 0, S, 2, 5);
        else run(kind, id, 4, 3, 5, 4, 10, 8 + al, 0, S, 2, 5);
    }
    /* num is a 16-bit immediate of the x routines (x_mapped_keyed: one byte up), a 32-bit stack value of the xy
       routines (step 3.9: the widths a C version must keep) */
    setpage(3, 0); mkmap(2);
    mkspr(8 * 2 * 5, 5, 5, 2, 0x37, 4000);
    run(0, "x.num10001/1", 0x10001L, 1, 0, 0, 30, 20, 0, 0, 2, 5);
    run(1, "xmap.num10000/120", 0x10000L, 120, 0, 0, 30, 20, 0, 0, 2, 5);
    run(2, "xy.10001/10001,30001/30001", 0x10001L, 0x10001L, 0x30001L, 0x30001L, 30, 20, 0, 8 * 2 * 5, 2, 5);
    run(3, "xymap.10000/20001,1/1", 0x10000L, 0x20001L, 1, 1, 30, 20, 0, 8 * 2 * 5, 2, 5);
    vt_text();
    t_line("stubs hit total=%d", t_stub_report());
    t_check("property failures", bad, 0);
    return t_done();
}
