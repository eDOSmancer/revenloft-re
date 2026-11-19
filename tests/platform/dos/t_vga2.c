/* TWIN TEST: mode X module a39922 (CODE.1 a19ca0; identical code bytes), part 2 of 4: rectangle fill, line,
   rectangle read and write.  Observation as in t_vga1.c (tests/include/vgahw.h): CRC of all 256 KB of video
   memory after the case, changed pixel count, first / last changed pixel as page:row,column; for the read the CRC
   of the buffer and how many bytes it wrote.  Video memory is seeded noise; colours differ per case.
   The raster operation byte g_vga_state (graphics controller register 3: 0 replace, 8 AND, 0x10 OR, 0x18 XOR) is
   set by the test directly (the module's own setter is an unnamed routine without callers).

   Arms (CODE.2 addresses; CODE.1 = - 0x1fc90):
   pf_video_fill_rect (row, col, rows, cols, colour): rows <= 0 or cols <= 0 return at once [fill.zero*,
       fill.neg*]; the left mask 0xf << (col & 3); one byte only when cols - 1 <= 3 - (col & 3) (masks and'ed, no
       right byte) [fill.*.w1..w4 by phase], else left byte, middle bytes, right byte when the right mask is not 0
       (it is never 0: the end column's mask has at least plane 0); raster op 0: stosb / rep stosw + stosb per row
       [fill.r0.*], with the fast path rows * 80 / 2 words when the row stride is 0 and both masks are 0x0f
       (column 0, width 320) [fill.r0.full*]; raster op not 0: byte by byte read (latch) and write, middle bytes
       with map mask 0xff, counter in al (fine for the 80 bytes of a row) [fill.r8/r10/r18.*]; right edge and
       bottom edge are not clipped (the next row / page is written) [fill.edge*]; draw page 1 [fill.page1].
   pf_video_draw_line (row0, col0, row1, col1, colour): col1 == col0: vertical, top to bottom from the smaller
       row, |dr| + 1 pixels [line.v*, line.pt* single points]; col1 < col0: the end points are swapped first;
       row1 == row0: horizontal with byte masks (one byte when both ends are in one byte: masks and'ed) [line.h*];
       the sign test `or bh,bh / js` on the left mask is never taken (0xf << 0..3 is below 0x80); else Bresenham,
       x-major when |dr| <= |dc| [line.x*] else y-major [line.y*], rows up or down (row step -80), the plane
       mask rotating with a byte step at plane 3 -> 0; every store reads the byte first (raster ops work)
       [line.rop*]; no clipping [line.edge*].
   pf_video_read_rect (buf, row, col, rows, cols): (cols + col & 3 + 3) / 4 bytes per row, for read map 0..3 all
       rows (plane-major, absolute planes) [read.p<phase>.w<width>]; rows 0 is not reached (dec / jnz: 4 G rows).
   pf_video_write_rect (buf, row, col, rows, cols): the inverse with map masks 1, 2, 4, 8; whole bytes - the pixels
       of the edge bytes outside [col, col + cols) are written too [write.*]; map mask 0xff afterwards; read then
       write of the same rectangle changes nothing [rt.*].
*/
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "vgahw.h"

/* covers: pf_video_fill_rect pf_video_draw_line pf_video_read_rect pf_video_write_rect */
extern unsigned char g_vga_state;
extern int pf_video_set_mode(int mode, unsigned char *info);
extern void pf_video_set_draw_page(int page);
extern void pf_video_fill_rect(int row, int col, int rows, int cols, int colour);
extern void pf_video_draw_line(int row0, int col0, int row1, int col1, int colour);
extern void pf_video_read_rect(unsigned char *buf, int row, int col, int rows, int cols);
extern void pf_video_write_rect(unsigned char *buf, int row, int col, int rows, int cols);

static unsigned char info[8];
static void setm(int m) { pf_video_set_mode(m, info); vh_psz = (m & 0x7f) == 3 ? 0x8000L : 0x4000L; }
static int colour;
static int col_next(void) { colour = (colour * 37 + 11) & 0xff; return colour; }

static void fill(const char *id, int rop, int r, int c, int rows, int cols)
{
    char ex[48];
    g_vga_state = (unsigned char)rop;
    pf_video_fill_rect(r, c, rows, cols, col_next());
    sprintf(ex, "gc3=%02x mm=%02x", vh_gc(3), vh_seq(2));
    g_vga_state = 0;
    vh_case(id, ex);
}

static void part_fill(void)
{
    static const int ws[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 13, 37, 316 };
    static const int rops[] = { 0, 0x18, 8, 0x10 };
    char id[48]; int ro, ph, w, h;
    t_line("== fill");
    setm(3); vh_fill(1000);
    for (ro = 0; ro < 4; ro++) for (ph = 0; ph < 4; ph++) for (w = 0; w < 12; w++) for (h = 1; h <= 3; h += 2) {
        if (ro >= 2 && (h == 3 || (w != 0 && w != 4 && w != 8 && w != 10))) continue;
        if (ro == 1 && h == 3) continue;
        sprintf(id, "fill.r%x.p%d.w%d.h%d", rops[ro], ph, ws[w], h);
        fill(id, rops[ro], 7, 40 + ph, h, ws[w]);
    }
    fill("fill.r0.full", 0, 10, 0, 5, 320);           /* stride 0, masks 0x0f0f: rep stosw over rows * 80 */
    fill("fill.r0.full1", 0, 0, 0, 1, 320);
    fill("fill.r0.fullpage", 0, 0, 0, 400, 320);
    fill("fill.r18.full", 0x18, 10, 0, 5, 320);
    fill("fill.r0.c1w319", 0, 10, 1, 5, 319);
    fill("fill.r0.c0w319", 0, 10, 0, 5, 319);
    fill("fill.r0.c0w324", 0, 10, 0, 2, 324);
    fill("fill.zero.rows", 0, 10, 10, 0, 5);
    fill("fill.zero.cols", 0, 10, 10, 5, 0);
    fill("fill.neg.rows", 0, 10, 10, -3, 5);
    fill("fill.neg.cols", 0, 10, 10, 5, -7);
    fill("fill.edge.right", 0, 20, 317, 3, 9);
    fill("fill.edge.right18", 0x18, 20, 317, 3, 9);
    fill("fill.edge.bottom", 0, 398, 100, 14, 6);
    fill("fill.r3", 3, 30, 30, 2, 11);                /* raster op byte with rotate count 3 */
    pf_video_set_draw_page(1); fill("fill.page1", 0, 1, 1, 2, 7); pf_video_set_draw_page(0);
    setm(1); vh_fill(1001);
    pf_video_set_draw_page(3); fill("fill.m1.p3", 0, 195, 300, 10, 30); fill("fill.m1.p3.r10", 0x10, 5, 5, 3, 6);
    fill("fill.m1.p3.full", 0, 0, 0, 200, 320);
    pf_video_set_draw_page(0);
}

static void line(const char *id, int rop, int r0, int c0, int r1, int c1)
{
    char ex[48];
    g_vga_state = (unsigned char)rop;
    pf_video_draw_line(r0, c0, r1, c1, col_next());
    sprintf(ex, "gc3=%02x", vh_gc(3));
    g_vga_state = 0;
    vh_case(id, ex);
}

static void part_line(void)
{
    static const int d[][2] = { { 0, 0 }, { 0, 1 }, { 0, 2 }, { 0, 3 }, { 0, 4 }, { 0, 5 }, { 0, 6 }, { 0, 7 }, { 0, 8 },
        { 0, 9 }, { 0, 23 }, { 0, -1 }, { 0, -6 }, { 0, -23 }, { 1, 0 }, { 6, 0 }, { -6, 0 }, { 3, 10 }, { -3, 10 },
        { 3, -10 }, { -3, -10 }, { 10, 3 }, { -10, 3 }, { 10, -3 }, { -10, -3 }, { 7, 7 }, { -7, 7 }, { 7, -7 },
        { 1, 2 }, { 2, 1 }, { 1, 40 }, { 40, 1 }, { 39, -2 }, { 5, 13 }, { 13, 5 } };
    char id[48]; int k, ph;
    t_line("== line");
    setm(3); vh_fill(2000);
    for (k = 0; k < (int)(sizeof d / sizeof d[0]); k++) for (ph = 0; ph < 4; ph++) {
        sprintf(id, "line.%d.%d.p%d", d[k][0], d[k][1], ph);
        line(id, 0, 100, 120 + ph, 100 + d[k][0], 120 + ph + d[k][1]);
    }
    line("line.rop8.x", 8, 50, 50, 55, 70); line("line.rop10.y", 0x10, 50, 50, 70, 55); line("line.rop18.h", 0x18, 50, 49, 50, 70);
    line("line.rop18.v", 0x18, 50, 51, 60, 51); line("line.rop18.x", 0x18, 60, 51, 50, 80);
    line("line.long.x", 0, 0, 0, 399, 319); line("line.long.y", 0, 399, 0, 0, 319); line("line.long.h", 0, 200, 319, 200, 0);
    line("line.long.v", 0, 399, 160, 0, 160);
    line("line.edge.right", 0, 30, 310, 34, 330); line("line.edge.hright", 0, 31, 315, 31, 325);
    line("line.edge.bottom", 0, 395, 20, 410, 22);
    setm(1); vh_fill(2001);
    pf_video_set_draw_page(2); line("line.m1.p2.x", 0, 0, 0, 199, 319); line("line.m1.p2.h", 0, 199, 3, 199, 300);
    pf_video_set_draw_page(0);
}

#define GUARD 64
static unsigned char buf[4 * 400 * 82 + GUARD], wbuf[4 * 30 * 82];
static void part_rect(void)
{
    static const int ws[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 31 };
    char id[48], ex[80]; int ph, w, h, n, k, used, rows; unsigned long c;
    t_line("== rect");
    setm(3); vh_fill(3000);
    for (ph = 0; ph < 4; ph++) for (w = 0; w < 10; w++) for (h = 1; h <= 3; h += 2) {
        memset(buf, 0xcc, 4 * 3 * 12 + GUARD);
        pf_video_read_rect(buf, 33, 60 + ph, h, ws[w]);
        for (k = 0, used = 0; k < 4 * 3 * 12 + GUARD; k++) if (buf[k] != 0xcc) used = k + 1;
        n = 4 * h * ((ws[w] + ph + 3) / 4);
        sprintf(ex, "buf=%08lx last=%d mm=%02x gc4=%02x", t_crc(0, buf, n), used, vh_seq(2), vh_gc(4));
        c = vh_scan();
        sprintf(id, "read.p%d.w%d.h%d", ph, ws[w], h); vh_report(id, ex, c);
        /* the bytes the read gives back must be the pattern's (property) */
        for (k = 0; k < n; k++) {
            int pl = k / (n / 4), rr = k % (n / 4) / (n / (4 * h)), bb = k % (n / (4 * h));
            if (buf[k] != vh_pat[pl][(33 + rr) * 80 + (60 + ph) / 4 + bb]) { t_prop("read gives the pattern", 0); break; }
        }
    }
    memset(buf, 0xcc, sizeof buf);
    pf_video_read_rect(buf, 0, 0, 400, 320); rows = 400;
    for (k = 0, used = 0; k < (int)sizeof buf; k++) if (buf[k] != 0xcc) used = k + 1;
    t_line("read.full buf=%08lx last=%d", t_crc(0, buf, 4 * rows * 80), used);
    for (ph = 0; ph < 4; ph++) for (w = 0; w < 10; w++) for (h = 1; h <= 3; h += 2) {
        t_seed(ph * 100 + w * 3 + h); for (k = 0; k < (int)sizeof wbuf; k++) wbuf[k] = (unsigned char)t_rand_n(256);
        pf_video_write_rect(wbuf, 50, 90 + ph, h, ws[w]);
        sprintf(ex, "mm=%02x", vh_seq(2));
        sprintf(id, "write.p%d.w%d.h%d", ph, ws[w], h); vh_case(id, ex);
    }
    t_seed(5); for (k = 0; k < (int)sizeof wbuf; k++) wbuf[k] = (unsigned char)t_rand_n(256);
    pf_video_write_rect(wbuf, 396, 300, 8, 20); vh_case("write.edge.bottom", "");
    pf_video_write_rect(wbuf, 10, 316, 3, 9); vh_case("write.edge.right", "");
    for (ph = 0; ph < 4; ph++) {                      /* round trip: read, write back */
        pf_video_read_rect(buf, 70, 3 + ph, 9, 17 + ph);
        pf_video_write_rect(buf, 70, 3 + ph, 9, 17 + ph);
        sprintf(id, "rt.p%d", ph); c = vh_case(id, ""); t_prop("round trip changes nothing", vh_n == 0);
    }
    setm(1); vh_fill(3001);
    pf_video_set_draw_page(3);
    memset(buf, 0xcc, 4 * 10 * 12 + GUARD); pf_video_read_rect(buf, 190, 301, 10, 19);
    t_line("read.m1.p3 buf=%08lx", t_crc(0, buf, 4 * 10 * 6 + GUARD));
    pf_video_write_rect(wbuf, 195, 2, 9, 13); vh_case("write.m1.p3", "");
    pf_video_set_draw_page(0);
}

int main(void)
{
    t_stub_counting = 1;
    part_fill();
    part_line();
    part_rect();
    setm(3);
    t_line("stubs hit total=%d", t_stub_report());
    return t_done();
}
