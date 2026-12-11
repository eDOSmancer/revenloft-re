/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#if FIX_B1130 && !defined(__WATCOMC__)
#include "viewscn.h"   /* FIX_B1130: the camera (docs/fixes.md) */
#endif
/* misc.c - C reference implementation of the routines of src/engine/gfx/x86/misc.asm (CODE.2 a373e7) other than the
   mouse callback stub and the unreferenced helpers: gfx_put_linear_row, cine_copy_planar_picture,
   cine_apply_column_delta, cine_unpack_rle_frame, view_draw_compass.  Compiled and linked only in the IMPL=c
   configuration (docs/refactor/phase3-rules.md, "C references of assembler routines"); the assembler stays the DOS
   default.  Like the assembler these write the mode-X planes directly: sequencer map mask (3C4h index 2) and
   graphics controller read map (3CEh index 4) through outpw, the video memory at 0xA0000 through plain pointers,
   in the same order; the registers are left as the assembler leaves them.  The compass edge table stays in the
   assembler object (s_compass_edge_shade).  Certified by the test misc with the expected file captured from the
   assembler (docs/refactor/cref.csv). */
#include "c2xref.h"
#include "c2res.h"
#include "vram.h"

#if defined(PF_VIDEO_LINEAR)
/* lane 5.O (docs/refactor/native-inventory.md section 9, (b)): the linear implementation, built for the SDL direct
   build and the linear host configuration only (the original compilers and the planar configurations compile the
   planar one below): the page's pixels from the video interface (pf_video_page_pixels: rows of 320 bytes), no plane,
   port or window address.  The planar routine writes through the graphics controller in its plain state (write mode 0,
   replace, all bits), as every caller leaves it; the plane selection is left as the planar routine leaves it while
   planar routines remain beside these (VMAPMASK at the end).  Proof: the tests of the routine and the integration runs
   on the linear host configuration (make test HOST=1 VIDEO=linear), against the expected files the assembler gave. */
#include "pf_video.h"
/* the 4 * count pixels of src from pixel 16 * col4 of row `row` on (the planar destination byte col4 * 4) */
void gfx_put_linear_row(unsigned char *src, int row, int col4, int count, int page)
{
    unsigned char *d = pf_video_page_pixels(page) + (unsigned long)row * 320UL + ((unsigned long)col4 << 4);
    unsigned long n = (unsigned long)count << 2;
    do *d++ = *src++; while (--n);
    VMAPMASK(0xff);
}

/* the picture's four planes (0x5000 bytes each, the frame's plane-major format) to the pixels from 4 * 0xff0 on */
void cine_copy_planar_picture(int page)
{
    unsigned char *s = P32_GET(g_cine_buf), *d = pf_video_page_pixels(page) + 0xff0UL * 4UL; unsigned long n; int plane;
    for (plane = 0; plane < 4; plane++)
        for (n = 0; n < 0x5000UL; n++) d[n * 4UL + (unsigned long)plane] = *s++;
    VMAPMASK(8);
}
#else
/* one row of linear pixels to a page: dest = 0xA0000 + page * 0x8000 + row * 80 + col4 * 4; plane p (map mask 0x11
   rotated) gets count bytes src[p], src[p + 4], ...; the map mask is left at 0xff */
void gfx_put_linear_row(unsigned char *src, int row, int col4, int count, int page)
{
    unsigned long dst = VPAGE(page);
    unsigned char mask = 0x11, *s; vbyte *d; unsigned long n; int plane;
    dst += (unsigned long)row * 80UL; dst += (unsigned long)col4 << 2;
    for (plane = 0; plane < 4; plane++) {
        VMAPMASK(mask);
        mask = (unsigned char)(mask << 1 | mask >> 7);
        s = src + plane; d = (vbyte *)dst; n = (unsigned long)count;
        do { VWR8(d++, *s); s += 4; } while (--n);
    }
    VMAPMASK(0xff);
}

/* frame type 8: 4 x 0x5000 bytes from the start of g_cine_buf (g_cine_pos is not used) to the page from byte 0xff0,
   plane p with map mask 1 << p (left at 8) */
void cine_copy_planar_picture(int page)
{
    unsigned char *s = P32_GET(g_cine_buf); vbyte *d; unsigned long base = VPAGE(page) + 0xff0UL, n; int plane;
    for (plane = 0; plane < 4; plane++) {
        VMAPMASK((unsigned char)(1 << plane));
        d = (vbyte *)base;
        for (n = 0; n < 0x5000UL; n++) VWR8(d++, *s++);
    }
}
#endif

static unsigned long cine_u16(void) { unsigned long v = *(unsigned short *)(P32_GET(g_cine_buf) + g_cine_pos); g_cine_pos += 2; return v; }
static unsigned long cine_u8(void) { unsigned long v = P32_GET(g_cine_buf)[g_cine_pos]; g_cine_pos++; return v; }

#if defined(PF_VIDEO_LINEAR)
/* lane 5.O, linear (see gfx_put_linear_row): the runs down column x of the page's pixels */
void cine_apply_column_delta(int page)
{
    unsigned long x = 0, groups, pairs, row, n; unsigned char *px = pf_video_page_pixels(page), *d, mask = 0; int any = 0;
    groups = cine_u16();
    while (groups) {
        x += cine_u16();
        pairs = cine_u16();
        row = 0;
        mask = (unsigned char)(0x11 << (x & 3)); any = 1;
        while (pairs) {
            row += cine_u16();
            n = cine_u16();
            d = px + row * 320UL + x;
            do { *d = (unsigned char)cine_u8(); d += 320; row++; } while (--n);
            pairs--;
        }
        groups--;
    }
    if (any) VMAPMASK(mask);
}
#else
/* frame type 3: groups of (column skip, pairs of (row skip, run of n bytes down the column)); the column is kept
   across groups, the row restarts at 0 in each; map mask 0x11 << (x & 3) per group */
void cine_apply_column_delta(int page)
{
    unsigned long x = 0, groups, pairs, row, n; vbyte *d;
    groups = cine_u16();
    while (groups) {
        x += cine_u16();
        pairs = cine_u16();
        row = 0;
        VMAPMASK((unsigned char)(0x11 << (x & 3)));
        while (pairs) {
            row += cine_u16();
            n = cine_u16();
            d = (vbyte *)(row * 80UL + (x >> 2) + VPAGE(page));
            do { VWR8(d, (unsigned char)cine_u8()); d += 80; row++; } while (--n);
            pairs--;
        }
        groups--;
    }
}
#endif

/* frame type 2: 400 rows of PackBits runs (c < 0x80: c + 1 literals, else the next byte 0x101 - c times) decoded into
   g_text_buf until a row has 320 pixels or more (the excess stays in g_text_buf), each row put on the page */
void cine_unpack_rle_frame(int page)
{
    unsigned char *s = P32_GET(g_cine_buf) + g_cine_pos, *d, v; long n; unsigned long c; int row = 0;
    do {
        n = 0; d = (unsigned char *)g_text_buf;
        do {
            c = *s++; g_cine_pos++;
            if (!(c & 0x80)) {
                c++; n += (long)c; g_cine_pos += (int)c;
                do *d++ = *s++; while (--c);
            } else {
                c = 0x101 - c; n += (long)c;
                v = *s++; g_cine_pos++;
                do *d++ = v; while (--c);
            }
        } while (n < 0x140);
        gfx_put_linear_row((unsigned char *)g_text_buf, row, 0, 0x50, page);
        row++;
    } while (row != 0x190);
}

#if defined(PF_VIDEO_LINEAR)
/* lane 5.S (docs/refactor/native-inventory.md section 9, (b)), linear (see gfx_put_linear_row): the edge shading of
   the planar text below on the pixels - column col of the ribbon is the pixel column col from the first pixel of
   g_view_page_base + 0x5663 (pf_video_address_pixels: the byte column's first pixel; the planar routine's rotating
   map mask and read map select pixel col & 3 of byte column 0x5663 + col / 4), rows 320 bytes apart.  The register
   selections (mode, map mask, read map) stay where the planar text makes them, so the registers are left as it leaves
   them (40h, 88h, 3); the latches, which only its reads load, are not reproduced (their one user, the write mode 1
   copies of src/platform/video/vga_modex.c, loads them by a read of its own source first). */
static void compass_shade(void)
{
    unsigned char *p = pf_video_address_pixels((unsigned long)(g_view_page_base + 0x5663)), *q, v;
    unsigned char mask = 0x11, plane = 0; int col, k;
    VGCMODE(0x40);
    for (col = 0; col < 40; col++) {
        VMAPMASK(mask);
        VREADMAP(plane);
        v = s_compass_edge_shade[col]; q = p + col;
        if (v == 8) {
            *q = 0x0d; q += 320; *q = 0x50; q += 320;
            for (k = 0; k < 10; k++) { *q = (unsigned char)(*q - v); q += 320; }
            *q = 0x50; q += 320; *q = 0x0d;
        } else if (v == 6) {
            *q = 0x50; q += 320;
            for (k = 0; k < 12; k++) { *q = (unsigned char)(*q - v); q += 320; }
            *q = 0x50;
        } else if (v != 0) {
            for (k = 0; k < 14; k++) { *q = (unsigned char)(*q - v); q += 320; }
        }
        plane = (unsigned char)((plane + 1) & 3);
        mask = (unsigned char)(mask << 1 | mask >> 7);
    }
}
#else
/* the edge shading of the compass ribbon: 40 columns of 14 rows from g_view_page_base + 0x5663, per column the
   value v of the edge table: 0 untouched; 8: 0x0d, 0x50, 10 rows minus 8, 0x50, 0x0d; 6: 0x50, 12 rows minus 6,
   0x50; else 14 rows minus v.  Map mask 0x11 and read map 0 rotated per column (left at 0x88 / 3). */
static void compass_shade(void)
{
    vbyte *p = (vbyte *)(g_view_page_base + 0x5663), *q;
    unsigned char mask = 0x11, plane = 0, v, carry; int col, k;
    VGCMODE(0x40);
    for (col = 0; col < 40; col++) {
        VMAPMASK(mask);
        VREADMAP(plane);
        v = s_compass_edge_shade[col]; q = p;
        if (v == 8) {
            VWR8(q, 0x0d); q += 80; VWR8(q, 0x50); q += 80;
            for (k = 0; k < 10; k++) { VSUB8(q, v); q += 80; }
            VWR8(q, 0x50); q += 80; VWR8(q, 0x0d);
        } else if (v == 6) {
            VWR8(q, 0x50); q += 80;
            for (k = 0; k < 12; k++) { VSUB8(q, v); q += 80; }
            VWR8(q, 0x50);
        } else if (v != 0) {
            for (k = 0; k < 14; k++) { VSUB8(q, v); q += 80; }
        }
        plane = (unsigned char)((plane + 1) & 3);
        carry = (unsigned char)(mask >> 7); mask = (unsigned char)(mask << 1 | carry); p += carry;
    }
}

#endif

/* the compass: offset = 0x8c - (facing * 192 + 180) / 360 (unsigned, 64-bit intermediate; 16 bits sign-extended),
   folded into 0x14 .. 0xd3; nothing when the offset is the one last drawn on this page; else the ribbon image twice
   through the clip window, the edge shading, the full-screen clip back */
void view_draw_compass(void)
{
#if FIX_B1130 && !defined(__WATCOMC__)
    unsigned long f = (unsigned long)CAMERA_OR(facing, gvr->party_facing), q; int off, *last; int *img;   /* FIX_B1130 */
#else
    unsigned long f = (unsigned long)gvr->party_facing, q; int off, *last; int *img;
#endif
    q = 8UL * (f / 15UL) + (16UL * (f % 15UL) + 15UL) / 30UL;        /* = (192 f + 180) / 360 = (16 f + 15) / 30 */
    off = (short)(0x8cUL - q);
    if (off <= 0x13) off += 0xc0;
    if (off > 0xd3) off -= 0xc0;
    last = vid->draw_page ? &g_compass_last_angle_page1 : &g_compass_last_angle;   /* the cache word of the page */
    if (off == *last) return;
    *last = off;
    gfx_set_clip(0x114, 0x8e, 0x121, 0xb1);
    img = res_get(gd->res_base_hud + 0x2c, 0);
    gfx_draw_image_clipped(0, 0x114, 0xa0 - off, img);
    gfx_draw_image_clipped(0, 0x114, 0xa0 - off + 0xc0, img);
    compass_shade();
    gfx_set_clip(0, 0, 0x18f, 0x13f);
}
