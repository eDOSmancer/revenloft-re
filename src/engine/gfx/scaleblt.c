/* @modular CODE1 */
/* scaleblt.c - C reference implementation of the four scaled sprite blitters and the colour map setter of
   src/engine/gfx/x86/scale.asm (CODE.1 a1c7a0).  Compiled and linked only in the IMPL=c configuration (docs/refactor/phase3-rules.md, "C references of
   assembler routines"); the assembler (self-modifying) stays the DOS default.  The values the assembler patches into
   its own loops are locals here, with the widths the patches have: in gfx_blit_scaled_x_mapped_keyed three of the
   16-bit stores land one byte into their 32-bit immediates (docs/REFACTOR.md 4.7; tests/engine/gfx/x86/t_scale.c),
   so that routine adds num * 256 + 0x78 to its accumulators and steps the source column by 2w * 256 + 0x78; the
   reference does the same (a suspected original defect, reproduced on purpose; docs/refactor/original-bugs.md).
   Destination address from pf_video_pixel_address (the draw page of the VGA module), plane mask 0x11 << (col & 3)
   rotated per output column through the sequencer map mask (3C4h index 2, left at 0xff), nothing clipped.  The colour
   map stays in the assembler object (s_blit_colour_map).  Certified by the test scale with the expected file
   captured from the assembler, gfx_set_colour_map by the test remap (docs/refactor/cref.csv). */
#include "c1xref.h"
#include "vram.h"

static unsigned char rol8(unsigned char v, int *carry) { *carry = v >> 7; return (unsigned char)(v << 1 | v >> 7); }

/* where a blit writes: planar - the byte of the draw page from pf_video_pixel_address, the plane of each output column
   through the map mask (rotated, the byte one on when it wraps), rows 80 bytes apart; lane 5.O, linear (built for the
   SDL direct build and the linear host configuration only, docs/refactor/native-inventory.md section 9, (b)) - the
   draw page's pixel from the video interface (pf_video_draw_pixel), one pixel on per output column, rows 320 pixels
   apart, no plane, port or window address; the plane selection is left at 0xff at the end as the planar code leaves
   it while planar routines remain beside these.  The same algorithm text for both: only these macros differ. */
#if defined(PF_VIDEO_LINEAR)
#include "pf_video.h"
typedef unsigned char dpix;
#define DST0(row, col)          pf_video_draw_pixel(row, col)
#define PUT(d, v)               (*(d) = (v))
#define ROWSTEP                 320
#define COLUMN(mask)            ((void)0)
#define NEXT_COLUMN(mask, dst, carry)   ((dst)++)
#else
typedef vbyte dpix;
#define DST0(row, col)          pf_video_pixel_address(row, col)
#define PUT(d, v)               VWR8(d, v)
#define ROWSTEP                 80
#define COLUMN(mask)            VMAPMASK(mask)
#define NEXT_COLUMN(mask, dst, carry)   (mask = rol8(mask, &carry), dst += carry)
#endif

/* the two x blitters: one accumulator step num_add (columns and rows), column step colstep; source pixel
   (c, r) = spr + 9 + r * (8w + 1) + column offset; rows = word +2; map: the colour map or none; the key byte +8 is
   never written */
static void blit_x(unsigned long num_add, unsigned long colstep, unsigned long den, unsigned char *spr, int row, int col, const unsigned char *map)
{
    dpix *dst = DST0(row, col), *d;
    unsigned short w2 = (unsigned short)(spr[6] << 1), cols = (unsigned short)(w2 << 2);
    unsigned long rowstep = (unsigned short)(cols + 1), back = (unsigned short)(cols - 1), rows = *(unsigned short *)(spr + 2);
    unsigned char key = spr[8], mask, smask = 0x11, px, *s = spr + 9, *s0, *sp;
    unsigned long acc = den >> 1, acc2, r, n = cols; int carry;
    mask = (unsigned char)(0x11 << (col & 3) | 0x11 >> (8 - (col & 3)));
    do {
        s0 = s;
        acc += num_add;
        while (acc >= den) {
            acc -= den;
            acc2 = den >> 1;
            COLUMN(mask);
            sp = s; d = dst; r = rows;
            do {
                acc2 += num_add;
                if (acc2 >= den) {
                    px = map ? map[*sp] : *sp;
                    do { if (px != key) PUT(d, px); d += ROWSTEP; acc2 -= den; } while (acc2 >= den);
                }
                sp += rowstep;
            } while (--r);
            NEXT_COLUMN(mask, dst, carry);
        }
        s = s0 + colstep;
        smask = rol8(smask, &carry); if (carry) s -= back;
    } while (--n);
    VMAPMASK(0xff);
}

/* the two xy blitters: columns num_x / den_x, rows num_y / den_y; source pixel (c, r) = spr + 9 + r * 2w + column
   offset (step S / 4, back S - 1 every fourth column; S = word +0); rows = word +4; map: the colour map and no key
   test, or the key test and no map */
static void blit_xy(unsigned long nx, unsigned long dx, unsigned long ny, unsigned long dy, unsigned char *spr, int row, int col, const unsigned char *map)
{
    dpix *dst = DST0(row, col), *d;
    unsigned short w2 = (unsigned short)(spr[6] << 1), S = *(unsigned short *)spr;
    unsigned long n = (unsigned short)(w2 << 2), back = (unsigned short)(S - 1), colstep = (unsigned short)(S >> 2), rows = *(unsigned short *)(spr + 4);
    unsigned char key = spr[8], mask, smask = 0x11, px, *s = spr + 9, *s0, *sp;
    unsigned long acc = dx >> 1, acc2, r; int carry;
    mask = (unsigned char)(0x11 << (col & 3) | 0x11 >> (8 - (col & 3)));
    do {
        s0 = s;
        acc += nx;
        while (acc >= dx) {
            acc -= dx;
            acc2 = dy >> 1;
            COLUMN(mask);
            sp = s; d = dst; r = rows;
            do {
                acc2 += ny;
                if (acc2 >= dy) {
                    if (map) { px = map[*sp]; do { PUT(d, px); d += ROWSTEP; acc2 -= dy; } while (acc2 >= dy); }
                    else { px = *sp; do { if (px != key) PUT(d, px); d += ROWSTEP; acc2 -= dy; } while (acc2 >= dy); }
                }
                sp += w2;
            } while (--r);
            NEXT_COLUMN(mask, dst, carry);
        }
        s = s0 + colstep;
        smask = rol8(smask, &carry); if (carry) s -= back;
    } while (--n);
    VMAPMASK(0xff);
}

void gfx_blit_scaled_x_mapped_keyed(int num, int den, unsigned char *spr, int row, int col)
{
    blit_x(((unsigned long)(unsigned short)num << 8) | 0x78, ((unsigned long)(unsigned short)(spr[6] << 1) << 8) | 0x78,   /* the one-byte-off patches */
           (unsigned long)den, spr, row, col, s_blit_colour_map);
}

void gfx_blit_scaled_x_keyed(int num, int den, unsigned char *spr, int row, int col)
{
    blit_x((unsigned short)num, (unsigned short)(spr[6] << 1), (unsigned long)den, spr, row, col, 0);
}

void gfx_blit_scaled_xy_keyed(int num_x, int den_x, int num_y, int den_y, unsigned char *spr, int row, int col)
{
    blit_xy((unsigned long)num_x, (unsigned long)den_x, (unsigned long)num_y, (unsigned long)den_y, spr, row, col, 0);
}

void gfx_blit_scaled_xy_mapped(int num_x, int den_x, int num_y, int den_y, unsigned char *spr, int row, int col)
{
    blit_xy((unsigned long)num_x, (unsigned long)den_x, (unsigned long)num_y, (unsigned long)den_y, spr, row, col, s_blit_colour_map);
}

/* the 256 bytes of table into the colour map (rep movsd of 0x40 dwords) */
void gfx_set_colour_map(unsigned char *table)
{
    unsigned long *d = (unsigned long *)s_blit_colour_map, *s = (unsigned long *)table, n;
    for (n = 0x40; n != 0; n--) *d++ = *s++;
}
