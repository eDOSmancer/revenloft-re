/* @modular CODE1 CODE2 */
/* vga_modex.c - C reference implementation of src/platform/dos/vga_modex.asm (CODE.1 a19ca0, CODE.2 a39922: the
   same 4920 code bytes, public symbols cut differently): all 25 public routines of each program - mode set, text
   mode, draw / visible page, split row, palette, page copy, row / column scroll, rectangle copy / fill / read /
   write, line, the sprite helpers, the six sprite blits, the sprite remap, and the pixel put (CODE.2) or the pixel
   address register call (CODE.1).  Compiled and linked only in the IMPL=c configuration (`cref` line of
   link/modular/<PROG>/order.txt; docs/refactor/phase3-rules.md, "C references of assembler routines"); the
   assembler stays the DOS default.  The SDL machine and direct programs link it on the VGA model
   (src/platform/host/vga.c); it lives in src/platform/video, VGA code that is platform code by design and not the DOS
   backend's alone (lane 5.S; owner's approval of 2026-12-07; docs/refactor/phase4-rules.md section 8).  This is the
   assembler's C twin, not a portable surface: like the assembler
   it programs the VGA through its ports (outp / outpw / inp, in the same order and with the same values: the index
   registers are left where the assembler leaves them) and writes the video memory at 0xA0000 directly, including
   the write mode 1 latch copies (a byte read of the source, a byte write of the destination).  BIOS int 10h and
   cli / sti are inline instructions (no library calls).
   The module state (raster operation byte, draw page and base, page size, row shifts, split row, the clipped
   blits' working variables, ...) stays in the assembler object's data block: the C reads and writes the same
   variables in the same way, through labels the IMPL=c build makes public (V_* below).  Where the assembler
   patches immediates into its own code (key colour, shade, remap table) the C passes them as values; the
   assembler's copy of the code is not patched.  Original defects are reproduced (docs/refactor/original-bugs.md:
   the positive scroll_cols path reads its latch source from linear memory below the video window, the shaded
   clipped blit steps over skipped planes once instead of in a loop).
   Certified by the tests vga1 .. vga5, vgapx1 / vgapx2, mlib2, remap, scale and the integration tests that draw
   through these routines, with the expected files captured from the assembler (docs/refactor/cref.csv). */
#include <conio.h>
#include <i86.h>
/* @modular CODE1 */
#include "c1xref.h"
#define V_KEEP    s_vga_noclear
#define V_MODE    s_vga_mode
#define V_PAGE    s_vga_page
#define V_SHA     s_vga_row_shift_a
#define V_SHB     s_vga_row_shift_b
#define V_SPLIT   s_vga_split_line
#define V_ROWB    s_vga_row_bytes
#define V_ROWS    s_vga_unused_45
#define V_BASE    s_vga_page_base
#define V_PSZ16   s_vga_page_paragraphs
#define V_SCRATCH s_vga_line_x1
#define V_HEAD    s_vga_line_x2
#define V_TAIL    s_vga_line_dx
#define V_CROWS   s_vga_line_dy
#define V_LEFT    s_vga_blit_flag
#define V_RIGHT   s_vga_blit_a
#define V_COLS    s_vga_blit_b
#define V_PHASE   s_vga_blit_c
#define V_PARTIAL s_vga_blit_mode
#define V_SKIPPED s_vga_blit_d
#define V_PLANES  s_vga_blit_planes
/* @modular CODE2 */
#include "c2xref.h"
#define V_KEEP    s_vga_keep_screen
#define V_MODE    s_vga_mode
#define V_PAGE    s_vga_draw_page
#define V_SHA     s_vga_row_shift_a
#define V_SHB     s_vga_row_shift_b
#define V_SPLIT   s_vga_split_row
#define V_ROWB    s_vga_row_bytes
#define V_ROWS    s_vga_rows
#define V_BASE    s_vga_draw_base
#define V_PSZ16   s_vga_page_size_div16
#define V_SCRATCH s_vga_scratch
#define V_HEAD    s_clip_skip_head
#define V_TAIL    s_clip_skip_tail
#define V_CROWS   s_clip_rows
#define V_LEFT    s_clip_left_bytes
#define V_RIGHT   s_clip_right_bytes
#define V_COLS    s_clip_cols
#define V_PHASE   s_clip_phase
#define V_PARTIAL s_clip_partial_flag
#define V_SKIPPED s_clip_planes_skipped
#define V_PLANES  s_clip_plane_count
/* @modular CODE1 CODE2 */

typedef unsigned long u32;
#include "vram.h"
#define VBR(a)    VRD8((vbyte *)(a))                       /* a video memory byte at linear address a: read */
#define VBW(a, v) VWR8((vbyte *)(a), v)                    /* write */
#define VWW(a, v) VWR16((volatile unsigned short *)(a), v)  /* a word */
#define LATCH(a)  (sink = VBR(a))    /* a read that only loads the latches (into a volatile local `sink`: a discarded
                                        volatile read is not emitted by the compilers) */
#define ROL8(m)   ((unsigned char)((m) << 1 | (m) >> 7))

/* int 10h with eax = ax; returns eax (function 0Fh: al = the BIOS mode) */
u32 bios_video(u32 ax);                       /* inline (the pragma): no symbol */
#pragma aux bios_video = "int 10h" parm [eax] value [eax] modify [eax ebx ecx edx esi edi];

/* waits until a vertical retrace starts (input status 1 bit 3: first out of a running one) */
static void wait_retrace(void)
{
    while (inp(0x3da) & 8) ;
    while (!(inp(0x3da) & 8)) ;
}

/* clears all four planes of the 64 KB window unless the keep flag of the state block is set (map mask left 0x0f) */
static void vram_clear(void)
{
    volatile u32 *d; u32 n;
    if (V_KEEP != 0) return;
    outpw(0x3c4, 0x0f02);
    d = (volatile u32 *)0xa0000UL;
    for (n = 0x4000; n != 0; n--) VWR32(d++, 0);
}

/* the draw page: page & 0xff, base 0xA0000 + page * page size */
static void set_page(u32 page)
{
    V_PAGE = page & 0xff;
    V_BASE = (V_PAGE * V_PSZ16 + 0xa000UL) << 4;
}

/* CRTC start address (0Ch high, 0Dh low) with interrupts off, then a retrace wait */
static void set_start(u32 hi, u32 lo)
{
    _disable();
    outpw(0x3d4, (unsigned)((hi & 0xff) << 8 | 0x0c));
    outpw(0x3d4, (unsigned)((lo & 0xff) << 8 | 0x0d));
    _enable();
    wait_retrace();
}

/* line compare = row * 2 (16 bits): bits 0..7 CRTC 18h, bit 8 CRTC 7 bit 4, bit 9 CRTC 9 bit 6 */
static void set_split(u32 row)
{
    unsigned lc, hi, v;
    V_SPLIT = row;
    wait_retrace();
    lc = (unsigned)(row << 1) & 0xffff; hi = lc >> 8;
    outpw(0x3d4, (lc & 0xff) << 8 | 0x18);
    outp(0x3d4, 7); v = inp(0x3d5);
    outpw(0x3d4, ((v & 0xef) | (hi & 1) << 4) << 8 | 7);
    outp(0x3d4, 9); v = inp(0x3d5);
    outpw(0x3d4, ((v & 0xbf) | (hi & 2) << 5) << 8 | 9);
}

/* the byte of (row, col) in the draw page: base + (row << a) + (row << a << b) + col / 4 (unsigned, as the
   assembler's shl / shr); the plane is col & 3 */
static u32 pxaddr(u32 row, u32 col)
{
    u32 r = row << (V_SHA & 31);
    return r + (r << (V_SHB & 31)) + (col >> 2) + V_BASE;
}

/* write mode 1 (graphics controller 5 = 0x41), map mask 0x0f: n latch copies, forward or backward */
static void latch_on(void) { outpw(0x3ce, 0x4105); outpw(0x3c4, 0x0f02); }
static void latch_copy_up(u32 d, u32 s, u32 n) { while (n != 0) { VBW(d, VBR(s)); d++; s++; n--; } }
static void latch_copy_down(u32 d, u32 s, u32 n) { while (n != 0) { VBW(d, VBR(s)); d--; s--; n--; } }

int pf_video_set_mode(int mode, unsigned char *info)
{
    u32 rows; unsigned v;
    V_KEEP = (u32)mode & 0x80;
    V_MODE = (u32)mode & 0x7f;
    V_SPLIT = 0xc8; V_ROWB = 0x50; V_BASE = 0xa0000UL; V_PAGE = 0;
    g_vga_state = 0;
    V_PSZ16 = 0x400; V_SHA = 4; V_SHB = 2;
    vram_clear();
    if (V_MODE == 3) V_PSZ16 = 0x800;
    if ((bios_video(0x0f00) & 0xff) != 0x13) bios_video(0x13);
    outpw(0x3ce, (unsigned)g_vga_state << 8 | 3);
    outp(0x3c4, 4); outp(0x3c5, (inp(0x3c5) & 0xf7) | 4);
    outp(0x3ce, 5); outp(0x3cf, inp(0x3cf) & 0xef);
    outp(0x3ce, 6); outp(0x3cf, inp(0x3cf) & 0xfd);
    vram_clear();
    outp(0x3d4, 9); v = inp(0x3d5); outp(0x3d5, V_MODE == 3 ? v & 0xe0 : 0x41);
    outp(0x3d4, 0x14); outp(0x3d5, inp(0x3d5) & 0xbf);
    outp(0x3d4, 0x17); outp(0x3d5, inp(0x3d5) | 0x40);
    set_start(0, 0);
    set_split(0xff);
    rows = V_MODE == 3 ? 400 : 200;
    V_ROWS = rows;
    V_KEEP = 0;
    info[1] = 2;
    *(unsigned short *)(info + 3) = (unsigned short)rows;
    *(unsigned short *)(info + 5) = 320;
    return 0x0d;
}

/* the text mode switch of both programs (pf_video_set_text_mode in both since lane 4.R1) */
static void text_mode(void)
{
    vram_clear();
    bios_video(3);
}

/* rows <= 0 or cols <= 0: nothing.  Left mask 0x0f << phase; the end column's mask ~(0xf0 sar (3 - end phase));
   one byte when the rectangle ends in its first byte (masks and'ed); stride = row bytes - middle - 1, minus 1 in
   the low 16 bits when there is a right byte.  Raster op not 0: every byte read (latches) and written, the middle
   count in a byte register; raster op 0: plain stores, the full-width fast path when the stride is 0 and both
   masks are 0x0f (compared with the high half of the row register, as the assembler does). */
void pf_video_fill_rect(int row, int col, int rows, int cols, int colour)
{
    u32 a, mid, stride, r, n, ph, e; unsigned lm, rm, rop, c = (unsigned)colour & 0xff, cw; volatile unsigned char sink;
    if (rows <= 0 || cols <= 0) return;
    a = pxaddr((u32)row, (u32)col); ph = (u32)col & 3;
    lm = (0x0f << ph) & 0xff;
    mid = (u32)cols - 1;
    if (mid <= 3 - ph) {
        e = (mid + ph) & 0xff;
        rm = ~(unsigned)(-16 >> ((e ^ 3) & 31)) & 0xff;
        lm &= rm; rm = 0; mid = 0;
    } else {
        mid = mid - (3 - ph) - 1;
        e = mid & 3; mid -= e;
        rm = ~(unsigned)(-16 >> (e ^ 3)) & 0xff;
        mid >>= 2;
    }
    stride = V_ROWB - mid - 1;
    if (rm != 0) stride = (stride & 0xffff0000UL) | ((stride - 1) & 0xffff);
    rop = g_vga_state;
    outpw(0x3ce, rop << 8 | 3);
    if (rop != 0) {
        r = (u32)rows;
        do {
            outpw(0x3c4, lm << 8 | 2);
            LATCH(a); VBW(a, (unsigned char)c); a++;
            if (mid != 0) {
                outpw(0x3c4, 0xff02);
                n = mid & 0xff; if (n == 0) n = 0x100;
                do { LATCH(a); VBW(a, (unsigned char)c); a++; } while (--n);
            }
            if (rm != 0) { outpw(0x3c4, rm << 8 | 2); LATCH(a); VBW(a, (unsigned char)c); a++; }
            a += stride;
        } while (--r);
        outpw(0x3ce, 3);
        return;
    }
    cw = c << 8 | c;
    if (stride == 0 && (((u32)row & 0xffff0000UL) | lm << 8 | rm) == 0x0f0fUL) {
        outpw(0x3c4, 0xff02);
        n = (V_ROWB * (u32)rows) >> 1;
        while (n != 0) { VWW(a, (unsigned short)cw); a += 2; n--; }
        return;
    }
    r = (u32)rows;
    do {
        outpw(0x3c4, lm << 8 | 2);
        VBW(a, (unsigned char)c); a++;
        outpw(0x3c4, 0xff02);
        if (mid != 0) {
            for (n = mid >> 1; n != 0; n--) { VWW(a, (unsigned short)cw); a += 2; }
            if (mid & 1) { VBW(a, (unsigned char)c); a++; }
        }
        if (rm != 0) { outpw(0x3c4, rm << 8 | 2); VBW(a, (unsigned char)c); a++; }
        a += stride;
    } while (--r);
}

/* the index (first & 0xff) to 3C8h, then count bytes to 3C9h in blocks of 0xc0, a retrace wait before each block
   and before the last test (a signed compare: count <= 0xc0 ends the blocks) */
void pf_video_set_palette(unsigned char *rgb, int first, int count)
{
    long left = count; u32 n;
    outp(0x3c8, (unsigned)first & 0xff);
    for (;;) {
        wait_retrace();
        if (left <= 0xc0) break;
        for (n = 0xc0; n != 0; n--) outp(0x3c9, *rgb++);
        left -= 0xc0;
    }
    if (left != 0) { n = (u32)left; do outp(0x3c9, *rgb++); while (--n); }
}

/* raster op to graphics controller 3 (reset to 0 at the end).  col1 == col0: vertical, top down from the smaller
   row (a signed compare); else col1 < col0 (sign of the difference) swaps the end points; row1 == row0: horizontal
   with byte masks; else Bresenham: x-major when |dr| <= |dc| (signed), rows stepping by -80 when row1 < row0, the
   map mask stepping 1, 2, 4, 8 and a byte on wrap, sent after every pixel; every store reads the byte first.  The
   state block's scratch dword holds the map mask word afterwards (the assembler's high half there is the caller's
   eax: not reproduced, nothing reads it). */
void pf_video_draw_line(int row0, int col0, int row1, int col1, int colour)
{
    u32 dc, dr, step, major, minor, err, e_lt, e_ge, a, n, t; unsigned mask, lm, rm; unsigned char c = (unsigned char)colour;
    volatile unsigned char sink;
    outpw(0x3ce, (unsigned)g_vga_state << 8 | 3);
    step = V_ROWB;
    dc = (u32)col1 - (u32)col0;
    if (dc == 0) {
        t = (u32)row0; n = (u32)row1 - (u32)row0;
        if (row1 < row0) { n = (u32)row0 - (u32)row1; t = (u32)row1; }
        n++;
        a = pxaddr(t, (u32)col0);
        outpw(0x3c4, ((1u << (col0 & 3)) & 0xff) << 8 | 2);
        do { LATCH(a); VBW(a, c); a += step; } while (--n);
        outpw(0x3ce, 3);
        return;
    }
    if (dc & 0x80000000UL) {
        dc = 0 - dc;
        t = (u32)col1; col1 = col0; col0 = (int)t;
        t = (u32)row1; row1 = row0; row0 = (int)t;
    }
    dr = (u32)row1 - (u32)row0;
    if (dr == 0) {
        a = pxaddr((u32)row0, (u32)col0);
        lm = (0x0f << (col0 & 3)) & 0xff;
        rm = ~(unsigned)(-16 >> ((col1 & 3) ^ 3)) & 0xff;
        n = ((u32)col1 >> 2) - ((u32)col0 >> 2);
        /* (the assembler's test of bit 7 of the left mask is never taken: 0x0f << 0..3 is below 0x80) */
        if (n == 0) rm &= lm;
        else {
            outpw(0x3c4, lm << 8 | 2); LATCH(a); VBW(a, c); a++;
            if (--n != 0) {
                outpw(0x3c4, 0xff02);
                do { LATCH(a); VBW(a, c); a++; } while (--n);
            }
        }
        outpw(0x3c4, rm << 8 | 2); LATCH(a); VBW(a, c);
        outpw(0x3ce, 3);
        return;
    }
    if (dr & 0x80000000UL) { dr = 0 - dr; step = 0 - step; }
    if ((long)dr > (long)dc) { major = dr; minor = dc; } else { major = dc; minor = dr; }
    e_lt = minor << 1; err = e_lt - major; e_ge = err - major;
    a = pxaddr((u32)row0, (u32)col0);
    mask = (1u << (col0 & 3)) & 0xff;
    outpw(0x3c4, mask << 8 | 2);
    n = major + 1;
    if ((long)dr <= (long)dc) {
        do {
            LATCH(a); VBW(a, c);
            mask = (mask << 1) & 0x0f; if (mask == 0) { mask = 1; a++; }
            outpw(0x3c4, mask << 8 | 2);
            if (err & 0x80000000UL) err += e_lt; else { err += e_ge; a += step; }
        } while (--n);
    } else {
        do {
            LATCH(a); VBW(a, c); a += step;
            if (err & 0x80000000UL) err += e_lt;
            else {
                mask = (mask << 1) & 0x0f; if (mask == 0) { mask = 1; a++; }
                outpw(0x3c4, mask << 8 | 2);
                err += e_ge;
            }
        } while (--n);
    }
    V_SCRATCH = (u32)mask << 8 | 2;
    outpw(0x3ce, 3);
}

/* v >= 0 (a 16-bit test): a forward latch copy of a page size of bytes to the draw page from linear address v / 4 -
   without the page base (original defect: below the video window, so every byte written is the latch content of
   the last video read before the call); v < 0: backward from base + size - 1 - (-v) / 4 to base + size - 1 */
void pf_video_scroll_cols(int v)
{
    u32 d, s, n;
    if ((short)v >= 0) {
        d = V_BASE; s = (u32)v >> 2;
        latch_on();
        latch_copy_up(d, s, V_PSZ16 << 4);
    } else {
        n = V_PSZ16 << 4;
        d = V_BASE + n - 1; s = d - ((0 - (u32)v) >> 2);
        latch_on();
        latch_copy_down(d, s, n);
    }
    outpw(0x3ce, 0x4005);
}

/* off >= 0 (16-bit test): count rows from row off to row 0, forward; off < 0: backward from row -off (exclusive)
   to the page's last row (exclusive end = the rows of the state block) */
void pf_video_scroll_rows(int count, int off)
{
    u32 s, d, n;
    if ((short)off >= 0) {
        s = pxaddr((u32)off, 0); d = V_BASE; n = (u32)count * V_ROWB;
        latch_on();
        latch_copy_up(d, s, n);
    } else {
        s = pxaddr(0 - (u32)off, 0); d = pxaddr(V_ROWS, 0);
        n = (u32)count * V_ROWB;
        latch_on();
        latch_copy_down(d - 1, s - 1, n);
    }
    outpw(0x3ce, 0x4005);
}

void pf_video_set_draw_page(int page)
{
    set_page((u32)page);
}

/* start address high byte = low byte of page * (page size / 0x1000), low byte 0 */
void pf_video_show_page(int page)
{
    set_start((u32)page * (V_PSZ16 >> 4), 0);
}

/* the draw page onto page dst: page size bytes (a 16-bit shift of the paragraph count, as the assembler) */
void pf_video_copy_page(int dst)
{
    u32 d = ((u32)dst * V_PSZ16 + 0xa000UL) << 4;
    latch_on();
    latch_copy_up(d, V_BASE, (V_PSZ16 & 0xffff0000UL) | ((V_PSZ16 << 4) & 0xffff));
    outpw(0x3ce, 0x4005);
}

/* (cols + scol & 3 + 3) / 4 bytes per row from the draw page to page dst at byte dcol / 4 (the destination's phase
   is ignored); the destination address is taken with the draw page switched to dst and back (its low byte) */
void pf_video_copy_rect(int dst, int srow, int scol, int drow, int dcol, int rows, int cols)
{
    u32 s, d, old, w, dstep, sstep, r, n;
    s = pxaddr((u32)srow, (u32)scol);
    cols += scol & 3;
    old = V_PAGE & 0xff;
    set_page((u32)dst);
    dstep = V_ROWB;
    d = pxaddr((u32)drow, (u32)dcol);
    set_page(old);
    latch_on();
    w = ((u32)cols + 3) >> 2;
    dstep -= w; sstep = V_ROWB - w;
    r = (u32)rows;
    do {
        for (n = w; n != 0; n--) { VBW(d, VBR(s)); d++; s++; }
        d += dstep; s += sstep;
    } while (--r);
    outpw(0x3ce, 0x4005);
}

void pf_video_set_split_row(int row)
{
    set_split((u32)row);
}

/* for read map 0..3: rows x (cols + col & 3 + 3) / 4 bytes into buf (plane-major); read map left at 3 */
void pf_video_read_rect(unsigned char *buf, int row, int col, int rows, int cols)
{
    u32 s0 = pxaddr((u32)row, (u32)col), s, w, skip, r, n; unsigned plane;
    w = ((u32)cols + ((u32)col & 3) + 3) >> 2;
    skip = V_ROWB - w;
    for (plane = 0; plane < 4; plane++) {
        outpw(0x3ce, plane << 8 | 4);
        s = s0; r = (u32)rows;
        do {
            for (n = w; n != 0; n--) { *buf++ = VBR(s); s++; }
            s += skip;
        } while (--r);
    }
}

/* the inverse with map masks 1, 2, 4, 8 (whole bytes); map mask 0xff afterwards */
void pf_video_write_rect(unsigned char *buf, int row, int col, int rows, int cols)
{
    u32 d0 = pxaddr((u32)row, (u32)col), d, w, skip, r, n; unsigned mask;
    w = ((u32)cols + ((u32)col & 3) + 3) >> 2;
    skip = V_ROWB - w;
    for (mask = 1; mask < 0x10; mask <<= 1) {
        outpw(0x3c4, mask << 8 | 2);
        d = d0; r = (u32)rows;
        do {
            for (n = w; n != 0; n--) { VBW(d, *buf++); d++; }
            d += skip;
        } while (--r);
    }
    outpw(0x3c4, 0xff02);
}

/* b * c * a * 8, + a unless e is 0xff (d is not used) */
unsigned pf_video_sprite_data_size(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e)
{
    u32 r = (u32)b * c * a << 3;
    (void)d;
    if (e != 0xff) r += a;
    return (unsigned)r;
}

/* block blk of img: the key byte first unless it is 0xff, then w / 4 groups of 4 source bytes spread over the four
   planes (byte i of a group at offset i * w / 4) */
void pf_video_sprite_store_chunky(unsigned blk, unsigned w, unsigned char *src, unsigned char *img, unsigned key)
{
    unsigned char *d; u32 n, k;
    d = img + 8 + (u32)*(unsigned short *)img * blk;
    if ((key & 0xff) != 0xff) *d++ = (unsigned char)key;
    n = w >> 2; k = n;
    do {
        d[0] = src[0]; d[n] = src[1]; d[2 * n] = src[2]; d[3 * n] = src[3];
        src += 4; d++;
    } while (--k);
}

/* swaps the bytes of two planes' rows end to end: rows rows of w bytes, the second plane at offset off (16-bit) */
static void mirror_pair(unsigned char *s, unsigned short off, unsigned short rows, unsigned short w)
{
    unsigned char *d, t, u; unsigned short k;
    do {
        d = s + off; k = w;
        do { t = *s; u = *d; *d = t; *s = u; d--; s++; } while (--k);
    } while (--rows);
}

/* block blk mirrored left / right: plane 0 <-> 3 and 1 <-> 2, every row reversed; the assembler's 16-bit sizes:
   w = (byte 6 * 2) & 0xff, plane = rows * w & 0xffff */
void pf_video_sprite_mirror(unsigned blk, unsigned char *img)
{
    unsigned char *s; unsigned short h, w, p;
    s = img + 8 + (u32)*(unsigned short *)img * blk;
    h = *(unsigned short *)(img + 4);
    w = (unsigned char)(img[6] << 1);
    if (img[7] & 0x80) s++;
    p = (unsigned short)(h * w);
    mirror_pair(s, (unsigned short)(p * 3 + w - 1), h, w);
    mirror_pair(s + p, (unsigned short)(p + w - 1), h, w);
}

/* block blk flipped top / bottom: per plane rows / 2 row pairs swapped */
void pf_video_sprite_flip(unsigned blk, unsigned char *img)
{
    unsigned char *s, *d, *p, t, u; u32 h, w, last, n, k, planes;
    s = img + 8 + (u32)*(unsigned short *)img * blk;
    h = *(unsigned short *)(img + 4);
    w = img[6];
    if (img[7] & 0x80) s++;
    last = (h - 1) * w << 1;
    w <<= 1;
    planes = 4;
    do {
        p = s; n = h >> 1; d = s + last;
        do {
            k = w;
            do { t = *s; u = *d; *d = t; *s = u; d++; s++; } while (--k);
            d -= w; d -= w;
        } while (--n);
        s = p + last + w;
    } while (--planes);
}

/* the unclipped blits (n, row, col, pic [, shade / table]): block n, rows (u16 +4) x width / 8 (byte +6) per plane;
   map mask 0x11 << (col & 3), rotated per plane, the destination one byte on when it wraps (plane 3 -> 0); kind 0
   plain, 1 shade subtracted, 2 through the table.  Unkeyed: every pixel; keyed (flag bit 7): the first byte is the
   key, pixels equal to it (before the shade / table) are skipped, (2 * width/8) & 0xff bytes per row.  The
   counters are those of each assembler loop (16-bit rows / planes where the assembler counts in dx); the keyed
   blits leave the row count in the scratch dword. */
static void blit(u32 n, u32 row, u32 col, unsigned char *pic, int kind, unsigned shade, unsigned char *tab)
{
    u32 d, p, h, w8, stride, r, k, planes; unsigned mask; unsigned char *s, key;
    d = pxaddr(row, col);
    mask = (0x11 << (col & 3)) & 0xff;
    h = *(unsigned short *)(pic + 4); w8 = pic[6];
    s = pic + 8 + (u32)*(unsigned short *)pic * n;
    if (!(pic[7] & 0x80)) {
        stride = V_ROWB - (w8 << 1);
        outpw(0x3c4, mask << 8 | 2);
        planes = 4;
        for (;;) {
            p = d; r = h;
            do {
                if (kind == 0) for (k = w8 << 1; k != 0; k--) { VBW(p, *s++); p++; }
                else if (kind == 1) { k = w8 << 1; do { VBW(p, (unsigned char)(*s++ - shade)); p++; } while (--k); }
                else { k = (w8 << 1) & 0xffff; do { VBW(p, tab[*s++]); p++; } while (--k); }
                p += stride;
            } while (--r);
            if (--planes == 0) break;
            if (mask & 0x80) d++;
            mask = ROL8(mask);
            outpw(0x3c4, mask << 8 | 2);
        }
        return;
    }
    stride = V_ROWB - (w8 << 1);
    key = *s++;
    outpw(0x3c4, mask << 8 | 2);
    V_SCRATCH = h;
    planes = 4;
    for (;;) {
        p = d; r = kind == 1 ? V_SCRATCH : V_SCRATCH & 0xffff;
        if (r == 0 && kind != 1) r = 0x10000UL;
        do {
            k = (w8 << 1) & 0xff;
            do {
                if (*s == key) { p++; s++; }
                else if (kind == 0) { VBW(p, *s++); p++; }
                else if (kind == 1) { VBW(p, (unsigned char)(*s++ - shade)); p++; }
                else { VBW(p, tab[*s++]); p++; }
            } while (--k);
            p += stride;
        } while (--r);
        if (--planes == 0) break;
        if (mask & 0x80) d++;
        mask = ROL8(mask);
        outpw(0x3c4, mask << 8 | 2);
    }
}

void pf_video_blit(int n, int row, int col, unsigned char *pic)
{
    blit((u32)n, (u32)row, (u32)col, pic, 0, 0, 0);
}

void pf_video_blit_shaded(int n, int row, int col, unsigned char *pic, int shade)
{
    blit((u32)n, (u32)row, (u32)col, pic, 1, (unsigned)shade & 0xff, 0);
}

void pf_video_blit_remap(int n, int row, int col, unsigned char *pic, unsigned char *table)
{
    blit((u32)n, (u32)row, (u32)col, pic, 2, 0, table);
}

/* the clipped blits (n, row, col, clip record, pic [, shade]): record [0] / 4 and [1] / 4 bytes skipped per plane at
   the top / bottom, [2] rows, left bytes ([3] + 3) / 4, right bytes [4] / 4 (partial flag [4] != 0), columns per
   row ([5] + [4] & 3) / 4 or 1 (and, with no right cut, 4 - [5] planes skipped and one left byte less); map mask
   0x11 rotated by (col + 4 - ([3] & 3)) & 3; the key from the block or 0xff.  On each plane wrap the destination
   steps one byte and the left bytes, right bytes and columns change as below - all in the state block, as the
   assembler keeps them.  shaded: the skipped planes are stepped over once, not in a loop (original defect), and
   the rows are counted in 16 bits. */
static void blit_clip(u32 n, u32 row, u32 col, u32 *c, unsigned char *pic, int shaded, unsigned shade)
{
    u32 d, p, q, stride, r, k, planes; unsigned mask, sh; unsigned char *s, key;
    V_PARTIAL = 0; V_SKIPPED = 0;
    V_HEAD = c[0] >> 2; V_TAIL = c[1] >> 2; V_CROWS = c[2];
    V_LEFT = (c[3] + 3) >> 2;
    V_PHASE = c[4] & 3;
    q = c[4];
    if (q != 0) { V_PARTIAL = 1; q >>= 2; }
    V_RIGHT = q;
    q = (c[5] + V_PHASE) >> 2;
    if (q == 0) {
        q = 1;
        if (V_PARTIAL != 1) { V_SKIPPED = 4 - c[5]; V_LEFT--; q = 1; }
    }
    V_COLS = q;
    V_PHASE = c[3] & 3;
    d = pxaddr(row, col);
    sh = (unsigned)((col & 3) + 4 - V_PHASE) & 3;
    mask = shaded ? (0x11 << sh) & 0xff : (0x11 << sh | 0x11 >> (8 - sh)) & 0xff;
    q = *(unsigned short *)pic;
    s = pic + 8 + q * n;
    key = 0xff;
    if (pic[7] & 0x80) key = *s++;
    V_PLANES = 4;
    q >>= 2;
    k = V_SKIPPED;
    if (shaded) { if (k != 0) { s += q; k--; V_PLANES--; mask = ROL8(mask); } }
    else while (k != 0) { s += q; k--; V_PLANES--; mask = ROL8(mask); }
    r = V_CROWS;
    stride = V_ROWB - V_COLS - V_RIGHT;
    outpw(0x3c4, mask << 8 | 2);
    V_SCRATCH = r;
    planes = V_PLANES;
    for (;;) {
        p = d; r = shaded ? r & 0xffff : r;
        s += V_HEAD;
        do {
            k = V_COLS;
            s += V_LEFT;
            do {
                if (*s == key) { p++; s++; }
                else if (shaded) { VBW(p, (unsigned char)(*s++ - shade)); p++; }
                else { VBW(p, *s++); p++; }
            } while (--k);
            k = V_RIGHT; p += k; s += k;
            p += stride;
        } while (--r);
        r = V_SCRATCH;
        s += V_TAIL;
        if (--planes == 0) return;
        if (mask & 0x80) {
            mask = ROL8(mask);
            d++;
            if (V_LEFT != 0) {
                V_LEFT--; stride--; d--;
                if (V_PARTIAL != 0) V_RIGHT++; else V_COLS++;
            } else if (V_PARTIAL != 0) {
                V_RIGHT++;
                if (--V_COLS == 0) return;
            }
        } else mask = ROL8(mask);
        outpw(0x3c4, mask << 8 | 2);
    }
}

void pf_video_blit_clip(int n, int row, int col, int *clip, unsigned char *pic)
{
    blit_clip((u32)n, (u32)row, (u32)col, (u32 *)clip, pic, 0, 0);
}

void pf_video_blit_shaded_clip(int n, int row, int col, int *clip, unsigned char *pic, int shade)
{
    blit_clip((u32)n, (u32)row, (u32)col, (u32 *)clip, pic, 1, (unsigned)shade & 0xff);
}

/* every byte of block n through the table; keyed (flag bit 7): the first byte is the key, bytes equal to it are
   kept, and the loop runs block size times from the byte after the key (one byte past the block) */
void pf_video_sprite_remap(int n, unsigned char *table, unsigned char *pic)
{
    u32 cnt = *(unsigned short *)pic; unsigned char *p = pic + 8 + cnt * (u32)n, key;
    if (pic[7] & 0x80) {
        key = *p++;
        do { if (*p != key) *p = table[*p]; p++; } while (--cnt);
    } else {
        do { *p = table[*p]; p++; } while (--cnt);
    }
}
#if defined(PF_VIDEO_LINEAR)
/* lane 5.O, the linear target (the VGA model's linear storage, src/platform/host/vga.c PF_VGA_LINEAR): the pixel
   (row, col) of the draw page - the byte pxaddr gives, in the storage where offset o of plane p is pixel 4o + p */
extern unsigned char *pf_vga_pixels(void);
unsigned char *pf_video_draw_pixel(int row, int col)
{
    return pf_vga_pixels() + ((pxaddr((u32)row, (u32)col) - 0xa0000UL) << 2) + ((u32)col & 3);
}
#endif
/* @modular CODE1 */

void pf_video_set_text_mode(void)
{
    text_mode();
}

/* register call (c1xref.h): edx = row, ecx = col -> ebx = the byte address, ecx = col & 3; every other register kept
   (the scaled blitters of src/engine/gfx/x86/scale.asm use cl after the call).  The results leave through an empty
   inline sequence that takes them in ebx / ecx and the row in edx (the compilers do not keep a parameter register
   of a register call for the caller by themselves; eax, esi and edi they save). */
unsigned char *addr_out(u32 a, u32 plane, u32 row);    /* inline (the pragma): no symbol */
#pragma aux addr_out = "" parm [ebx] [ecx] [edx] value [ebx] modify exact [];
unsigned char *pf_video_pixel_address(int row, int col)
{
    return addr_out(pxaddr((u32)row, (u32)col), (u32)col & 3, (u32)row);
}
/* @modular CODE2 */

void pf_video_set_text_mode(void)
{
    text_mode();
}

/* read map = plane, map mask 1 << plane, graphics controller 3 = the raster op, a read (latches), the store, register
   3 back to 0 */
void pf_video_put_pixel(int row, int col, int colour)
{
    u32 a = pxaddr((u32)row, (u32)col), plane = (u32)col & 3; volatile unsigned char sink;
    outpw(0x3ce, (unsigned)(plane << 8 | 4));
    outpw(0x3c4, ((1u << plane) & 0xff) << 8 | 2);
    outpw(0x3ce, (unsigned)g_vga_state << 8 | 3);
    LATCH(a);
    VBW(a, (unsigned char)colour);
    outpw(0x3ce, 3);
}

#include "fixes.h"
#if FIX_B1130 && !defined(__WATCOMC__)
/* FIX_B1130 (include/pf_video.h; native builds only): this platform shows no frames between the world steps - the game
   draws one frame per step, as without the switch */
int (*pf_video_present_next)(unsigned from_tick, unsigned to_tick, unsigned *frac);
#endif
