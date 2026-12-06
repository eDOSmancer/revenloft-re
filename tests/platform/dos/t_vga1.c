/* TWIN TEST: mode X module a39922 (CODE.1 a19ca0; the code bytes of the two modules are identical), part 1 of 4:
   mode set, draw / visible page, split row, palette, page copy, row and column scroll, rectangle copy.
   The routines drive the emulated VGA of DOSBox-X; every case is observed by reading the device back
   (tests/include/vgahw.h: CRC of all 256 KB of video memory in plane-major order, changed pixel count and the
   first / last changed pixel as absolute row,column; the registers through their index ports; the DAC through
   3C7h / 3C9h) and by the module's own state block, read as offsets from g_vga_state (its first byte; layout of
   the block in the header of the module's source).  Inputs are synthetic; memory is filled with seeded noise.

   Arms (CODE.2 addresses; CODE.1 = - 0x1fc90):
   pf_video_set_mode (mode, info): keep flag = mode & 0x80, mode & 0x7f; page size 0x8000 only for mode 3, every
       other value 0x4000 and 200 rows [mode.*]; the VRAM clear (all four planes, 64 KB) is skipped with the keep
       flag [mode.keep*]; BIOS int 10h AX=13h only when the BIOS mode is not 13h (always taken from text mode at the
       start [mode.first], never after); CRTC 9: mode 3 keeps bits 7..5, other modes write 0x41 [mode.*]; the split
       row is reset to 0xff, start address 0, raster op 0; result 0x0d.  Register bits outside the ones it sets are
       kept [mode.perturb: chain 4, odd/even, dword, byte mode bits set the wrong way before].
   pf_video_set_draw_page (page): page & 0xff, base 0xa0000 + page * page size [page.*, draw.*].
   pf_video_show_page (page): start address high byte = low byte of page * (page size / 0x1000), low byte 0
       [show.*: pages 0..3, a page beyond the window wraps to start 0 in mode 3].
   pf_video_set_split_row (row): line compare = row * 2 (bits 0..7 CRTC 18h, bit 8 -> CRTC 7 bit 4, bit 9 -> CRTC 9
       bit 6), the other bits of 7 and 9 kept [split.*: 0, 1, 0x7f, 0x80, 0xc8, 0xff, 0x100, 0x1ff, 0x200, 0x3ff].
   pf_video_set_palette (rgb, first, count bytes): blocks of 0xc0 bytes with a retrace wait before each; count 0,
       1, 2, 3, 4, 0xbf, 0xc0, 0xc1, 0x180, 0x2ff, 0x300; first 0, 1, 200, 255 (wraps to 0); values above 63
       [pal.*].  Not reached: a negative count (rep outsb of 4 G bytes).
   pf_video_copy_page (dst): latch copy of the draw page's page size bytes to page dst [cpage.*], dst = draw page
       (no change), every pair of pages in both modes.
   pf_video_scroll_cols (v): cx >= 0 (16-bit test): edi = draw base, esi = v / 4 WITHOUT the page base - the
       source is linear memory 0 + v/4, which is not video memory, so every byte written in write mode 1 is the
       latch content of the last video read before the call: the whole draw page becomes the four latch bytes
       repeated [scol.pos*: two cases with different latch contents show it; property latch=1].  This is the
       inferred defect of docs/REFACTOR.md 4.7: the path is reachable (any v from 0 to 0x7fff), the result depends
       on the latches only.  With v = 0x280000 + 4k (cx = 4k >= 0) esi = 0xa0000 + k: the source is page 0 of video
       memory [scol.vram*].  cx < 0: backward copy of page size bytes from base + size - 1 - (-v)/4 to base + size - 1
       [scol.neg*]; on page 0 the last (-v)/4 source bytes lie below 0xa0000 (stale latch again: the latch then
       holds the bytes at 0xa0000 of the four planes), on page 1 they are the end of page 0.
   pf_video_scroll_rows (count, off): dx >= 0: count * 80 bytes from row off to row 0 of the draw page (forward)
       [srow.f*; off + count beyond the page reads the next page]; dx < 0: backward from row -off (exclusive) to the
       page's last row (exclusive end = s_vga_rows) [srow.b*; count > -off reads before the page: page 0 stale
       latch, page 1 the end of page 0]; count 0 copies nothing.
   pf_video_copy_rect (dst page, srow, scol, drow, dcol, rows, cols): (cols + scol&3 + 3) / 4 bytes per row from the
       draw page to page dst at byte dcol / 4 - the destination's phase is ignored [crect.s<sp>d<dp>.w*: source and
       destination phase 0..3, widths 1..9 and 320]; other page / same page; overlapping (forward copy); right and
       bottom edge (no clipping: bytes continue on the next row / page) [crect.edge*].  Afterwards the draw page is
       the old one (low byte of it) [crect.* page=].  Not reached: rows 0 (dec / jnz: 4 G rows).
*/
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "vgahw.h"
#include "vram.h"

/* covers: pf_video_set_mode pf_video_set_draw_page pf_video_show_page pf_video_set_split_row pf_video_set_palette */
/* covers: pf_video_copy_page pf_video_scroll_cols pf_video_scroll_rows pf_video_copy_rect */
extern unsigned char g_vga_state;
extern int pf_video_set_mode(int mode, unsigned char *info);
extern void pf_video_set_draw_page(int page);
extern void pf_video_show_page(int page);
extern void pf_video_set_split_row(int row);
extern void pf_video_set_palette(unsigned char *rgb, int first, int count);
extern void pf_video_copy_page(int dst);
extern void pf_video_scroll_cols(int v);
extern void pf_video_scroll_rows(int count, int off);
extern void pf_video_copy_rect(int dst, int srow, int scol, int drow, int dcol, int rows, int cols);
extern void pf_video_fill_rect(int row, int col, int rows, int cols, int colour);

static long sv(int off) { return *(long *)(&g_vga_state + off); }
static char *state(char *b)
{
    sprintf(b, "st=%ld,%ld,%ld,%ld,%ld,%ld,%ld,%ld,base+%lx,psz=%lx rop=%d", sv(1), sv(5), sv(9), sv(0xd), sv(0x11), sv(0x15),
            sv(0x19), sv(0x1d), sv(0x21) - 0xa0000L, sv(0x25) * 16, g_vga_state);
    return b;
}
static int bios_mode(void) { return BIOS8(0x49); }
static char *regs(char *b)
{
    sprintf(b, "bios=%02x seq4=%02x gc3=%02x gc5=%02x gc6=%02x crtc9=%02x 14=%02x 17=%02x start=%02x%02x lc=%02x c7=%02x",
            bios_mode(), vh_seq(4), vh_gc(3), vh_gc(5), vh_gc(6), vh_crtc(9), vh_crtc(0x14), vh_crtc(0x17), vh_crtc(0xc), vh_crtc(0xd),
            vh_crtc(0x18), vh_crtc(7));
    return b;
}

static unsigned char info[8];
static int setm(int m) { int r = pf_video_set_mode(m, info); vh_psz = (m & 0x7f) == 3 ? 0x8000L : 0x4000L; return r; }
/* seed 0: compare with zero memory; fill: write the pattern first (else it is already there) */
static int setmode(const char *id, int m, unsigned long seed, int fill)
{
    char b1[160], b2[160], b3[64]; int r;
    memset(info, 0xee, sizeof info);
    if (seed && fill) vh_fill(seed);
    g_vga_state = 0x18;
    r = setm(m);
    sprintf(b3, "ret=%02x info=%02x%02x%02x%02x%02x%02x%02x%02x", r & 0xff, info[0], info[1], info[2], info[3], info[4], info[5], info[6], info[7]);
    t_line("%s %s %s", id, b3, state(b1));
    t_line("%s %s", id, regs(b2));
    if (seed) vh_case(id, "vram"); else { vh_make(0); vh_case(id, "vram-vs-zero"); }
    return r;
}

static void part_mode(void)
{
    static const int modes[] = { 1, 0x81, 0, 2, 4, 0x7f, 0x103, 0xff, 3, 0x83 };
    char id[32]; int k;
    t_line("== mode");
    setmode("mode.first3", 3, 0, 0);                  /* from text mode: BIOS mode set + clear */
    setmode("mode.again3", 3, 11, 1);                 /* already 13h: no BIOS call, the module's clear */
    setmode("mode.keep83", 0x83, 12, 1);
    for (k = 0; k < (int)(sizeof modes / sizeof modes[0]); k++) { sprintf(id, "mode.%x", modes[k]); setmode(id, modes[k], 20 + k, 1); }
    /* perturbed register bits (after the pattern is written): chain 4 on, odd/even on, chain odd/even, dword mode
       on, byte mode off, CRTC 9 all low bits */
    vh_fill(40);
    vh_seq_w(4, vh_seq(4) | 8); vh_gc_w(5, vh_gc(5) | 0x10); vh_gc_w(6, vh_gc(6) | 2);
    vh_crtc_w(0x14, vh_crtc(0x14) | 0x40); vh_crtc_w(0x17, vh_crtc(0x17) & ~0x40); vh_crtc_w(9, 0x9f);
    setmode("mode.perturb83", 0x83, 40, 0);
    vh_fill(41); vh_crtc_w(9, 0x9f); setmode("mode.perturb81", 0x81, 41, 0);
}

static void part_pages(int mode)
{
    static const int pg[] = { 0, 1, 2, 3, 0x101, 4, 0x1ff };
    char b[160], id[40]; int k, n = mode == 3 ? 2 : 4;
    setm(mode); vh_fill(100 + mode);
    for (k = 0; k < 7; k++) {
        pf_video_set_draw_page(pg[k]);
        t_line("page.m%d.%x %s", mode, pg[k], state(b));
    }
    for (k = 0; k < n; k++) {                         /* a mark on each page: where the draw base points */
        pf_video_set_draw_page(k); pf_video_fill_rect(1, 2, 3, 5, 0x5a);
        sprintf(id, "draw.m%d.p%d", mode, k); vh_case(id, "");
    }
    pf_video_set_draw_page(0x101); pf_video_fill_rect(1, 2, 3, 5, 0x5a); sprintf(id, "draw.m%d.p101", mode); vh_case(id, "");
    for (k = 0; k < 7; k++) {
        pf_video_show_page(pg[k]);
        t_line("show.m%d.%x start=%02x%02x %s", mode, pg[k], vh_crtc(0xc), vh_crtc(0xd), state(b));
    }
    pf_video_show_page(0); pf_video_set_draw_page(0);
}

static void part_split(void)
{
    static const int rows[] = { 0, 1, 0x7f, 0x80, 0xc8, 0xff, 0x100, 0x1ff, 0x200, 0x3ff };
    int m, k; char b[160];
    for (m = 1; m <= 3; m += 2) {
        setm(m);
        t_line("split.m%d.init lc=%02x c7=%02x c9=%02x split=%ld", m, vh_crtc(0x18), vh_crtc(7), vh_crtc(9), sv(0x15));
        for (k = 0; k < 10; k++) {
            pf_video_set_split_row(rows[k]);
            t_line("split.m%d.%x lc=%02x c7=%02x c9=%02x split=%ld", m, rows[k], vh_crtc(0x18), vh_crtc(7), vh_crtc(9), sv(0x15));
        }
        /* other bits of CRTC 7 and 9 kept: set them all, then a split */
        vh_crtc_w(7, 0xff); vh_crtc_w(9, 0xbf); pf_video_set_split_row(0x55);
        t_line("split.m%d.keep lc=%02x c7=%02x c9=%02x %s", m, vh_crtc(0x18), vh_crtc(7), vh_crtc(9), state(b));
        vh_crtc_w(7, 0x00); vh_crtc_w(9, 0x00); pf_video_set_split_row(0x2aa);
        t_line("split.m%d.keep0 lc=%02x c7=%02x c9=%02x", m, vh_crtc(0x18), vh_crtc(7), vh_crtc(9));
    }
    setm(3);
}

static unsigned char dac0[768], dac1[768], src[1024];
static void part_pal(void)
{
    static const int cnt[] = { 0, 1, 2, 3, 4, 0xbf, 0xc0, 0xc1, 0x180, 0x2ff, 0x300 }, first[] = { 0, 1, 200, 255 };
    int c, f, k, lo, hi, n; unsigned long crc;
    t_line("== pal");
    for (k = 0; k < 768; k++) dac0[k] = (unsigned char)((k * 7 + 3) & 0x3f);
    t_seed(77); for (k = 0; k < 1024; k++) src[k] = (unsigned char)t_rand_n(256);   /* values above 63 included */
    for (f = 0; f < 4; f++) for (c = 0; c < 11; c++) {
        if (first[f] && cnt[c] > 0xc1) continue;
        vh_dac_write(0, 256, dac0);
        pf_video_set_palette(src + 5, first[f], cnt[c]);
        vh_dac_read(0, 256, dac1);
        for (k = 0, n = 0, lo = -1, hi = -1; k < 768; k++) if (dac1[k] != dac0[k]) { n++; if (lo < 0) lo = k; hi = k; }
        crc = t_crc(0, dac1, 768);
        t_line("pal.f%d.c%x dac=%08lx changed=%d lo=%d hi=%d", first[f], cnt[c], crc, n, lo, hi);
    }
    /* 6-bit masking: the bytes 0..255 as the red / green / blue of colours */
    for (k = 0; k < 768; k++) src[k] = (unsigned char)k;
    vh_dac_write(0, 256, dac0); pf_video_set_palette(src, 0, 0x300); vh_dac_read(0, 256, dac1);
    t_line("pal.mask dac=%08lx c0=%02x%02x%02x c21=%02x%02x%02x c85=%02x%02x%02x", t_crc(0, dac1, 768),
           dac1[0], dac1[1], dac1[2], dac1[63], dac1[64], dac1[65], dac1[255], dac1[256], dac1[257]);
}

/* the latches: a read of video memory byte o (all four planes) */
static void latch(long o) { volatile unsigned char x = VRD8(VH_VRAM + o); (void)x; }

/* page p (of the current page size) of the last read-back equals page q of the pattern; -1 = all of it */
static long same_page(int p, int q, long psz)
{
    long o, bad = 0; int k;
    for (k = 0; k < 4; k++) for (o = 0; o < psz; o++) if (vh_cur[k][p * psz + o] != vh_pat[k][q * psz + o]) bad++;
    return bad;
}

static void part_cpage(int mode)
{
    char id[40], ex[40]; int s, d, n = mode == 3 ? 2 : 4; long psz = mode == 3 ? 0x8000L : 0x4000L; unsigned long c;
    setm(mode); vh_fill(200 + mode);
    for (s = 0; s < n; s++) for (d = 0; d < n; d++) {
        pf_video_set_draw_page(s); pf_video_copy_page(d);
        c = vh_scan();
        sprintf(ex, "dst-differs=%ld", same_page(d, s, psz));
        sprintf(id, "cpage.m%d.%d>%d", mode, s, d); vh_report(id, ex, c);
    }
    pf_video_set_draw_page(0);
}

static void part_scol(int mode)
{
    static const long v[] = { 0, 1, 4, 7, 8, 40, 319, 0x7fff, -1, -4, -5, -8, -40, -319, 0x280000L, 0x280028L, 0x280001L };
    char id[48], ex[64]; int p, k, n = mode == 3 ? 2 : 4, j; long psz = mode == 3 ? 0x8000L : 0x4000L, o, bad; unsigned long c;
    setm(mode); vh_fill(300 + mode);
    for (p = 0; p < n; p += n - 1) for (k = 0; k < (int)(sizeof v / sizeof v[0]); k++) {
        pf_video_set_draw_page(p);
        latch(0x1234);
        pf_video_scroll_cols((int)v[k]);
        c = vh_scan();
        for (j = 0, bad = 0; j < 4; j++) for (o = 0; o < psz; o++) if (vh_cur[j][p * psz + o] != vh_pat[j][0x1234]) bad++;
        sprintf(ex, "latch=%d", bad == 0);
        sprintf(id, "scol.m%d.p%d.%lx", mode, p, v[k]); vh_report(id, ex, c);
    }
    /* the positive path with two different latch contents (the stale latch): only the latch decides */
    for (k = 0; k < 2; k++) {
        pf_video_set_draw_page(1); latch(k ? 0x0777 : 0x2222); pf_video_scroll_cols(12);
        c = vh_scan(); sprintf(ex, "latch=%02x%02x%02x%02x", vh_cur[0][psz], vh_cur[1][psz], vh_cur[2][psz], vh_cur[3][psz]);
        sprintf(id, "scol.m%d.stale%d", mode, k); vh_report(id, ex, c);
    }
    pf_video_set_draw_page(0);
}

static void part_srow(int mode)
{
    static const int cf[][2] = { { 392, 8 }, { 1, 0 }, { 1, 1 }, { 10, 195 }, { 10, 395 }, { 0, 5 }, { 50, 300 },
                                 { 392, -392 }, { 192, -192 }, { 10, -5 }, { 1, -1 }, { 3, -10 }, { 0, -5 } };
    char id[48]; int p, k, n = mode == 3 ? 2 : 4;
    setm(mode); vh_fill(400 + mode);
    for (p = 0; p < n; p += n - 1) for (k = 0; k < 13; k++) {
        pf_video_set_draw_page(p); latch(0x0100);
        pf_video_scroll_rows(cf[k][0], cf[k][1]);
        sprintf(id, "srow.m%d.p%d.%d.%d", mode, p, cf[k][0], cf[k][1]); vh_case(id, "");
    }
    pf_video_set_draw_page(0);
}

static void part_crect(void)
{
    static const int ws[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 23 };
    char id[64], ex[32]; int sp, dp, w, mode;
    setm(3); vh_fill(500);
    for (sp = 0; sp < 4; sp++) for (dp = 0; dp < 4; dp++) for (w = 0; w < 10; w++) {
        pf_video_set_draw_page(0);
        pf_video_copy_rect(1, 10, 40 + sp, 20, 80 + dp, 3, ws[w]);
        sprintf(ex, "page=%ld", sv(9));
        sprintf(id, "crect.s%dd%d.w%d", sp, dp, ws[w]); vh_case(id, ex);
    }
    pf_video_set_draw_page(1); pf_video_copy_rect(0, 0, 0, 0, 0, 400, 320); vh_case("crect.full1>0", "");
    pf_video_set_draw_page(0); pf_video_copy_rect(0, 5, 9, 50, 101, 7, 33); vh_case("crect.same", "");
    pf_video_set_draw_page(0); pf_video_copy_rect(0, 5, 8, 6, 12, 20, 40); vh_case("crect.overlap.down", "");
    pf_video_set_draw_page(0); pf_video_copy_rect(0, 6, 12, 5, 8, 20, 40); vh_case("crect.overlap.up", "");
    pf_video_set_draw_page(0); pf_video_copy_rect(1, 30, 310, 30, 300, 4, 16); vh_case("crect.edge.right", "");
    pf_video_set_draw_page(0); pf_video_copy_rect(0, 395, 0, 396, 4, 8, 12); vh_case("crect.edge.bottom", "");
    pf_video_set_draw_page(1); pf_video_copy_rect(0x100, 2, 3, 4, 5, 6, 7);
    sprintf(ex, "page=%ld", sv(9)); vh_case("crect.dst100", ex);
    for (mode = 1; mode <= 1; mode++) {
        setm(1); vh_fill(501);
        pf_video_set_draw_page(3); pf_video_copy_rect(1, 190, 1, 0, 2, 10, 50); vh_case("crect.m1.3>1", "");
        pf_video_set_draw_page(2); pf_video_copy_rect(2, 0, 0, 100, 160, 200, 160); vh_case("crect.m1.2>2", "");
    }
    setm(3);
}

int main(void)
{
    t_stub_counting = 1;
    part_mode();
    t_line("== pages");
    part_pages(3); part_pages(1);
    t_line("== split");
    part_split();
    part_pal();
    t_line("== cpage");
    part_cpage(3); part_cpage(1);
    t_line("== scol");
    part_scol(3); part_scol(1);
    t_line("== srow");
    part_srow(3); part_srow(1);
    t_line("== crect");
    part_crect();
    t_line("stubs hit total=%d", t_stub_report());
    return t_done();
}
