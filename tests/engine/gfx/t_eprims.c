/* TWIN TEST, modular-only (lane 4.V4, docs/REFACTOR.md 6.5): the engine's plain drawing primitives of include/engdraw.h
   (src/engine/gfx/prims.c) at their boundary.  Each primitive must make exactly one call of the platform primitive its
   contract names, with the caller's arguments unchanged and in their order, and nothing else: the platform routines
   are logging fakes here (any other call would be a stub of the generated table and fail the test).  Every argument
   value is distinct (and sign / high-word values are among them), so a dropped, swapped or truncated argument shows.
   New functions (phase 4): no reference and no phase 3 build to take a golden from, so the expectations are properties
   (t_check against the values passed) and the expected file was written from the modular build. */
/* covers: gfx_rect_fill gfx_page_duplicate gfx_rect_copy gfx_line gfx_image_blit gfx_image_mirror gfx_image_remap  (blit and remap: CODE.2) */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "engdraw.h"

static char lg[160]; static int ncalls;
static void L(const char *s) { strcpy(lg, s); ncalls++; }
void pf_video_fill_rect(int row, int col, int rows, int cols, int colour) { char b[160]; sprintf(b, "pf_video_fill_rect(%d,%d,%d,%d,%d)", row, col, rows, cols, colour); L(b); }
void pf_video_copy_page(int dst) { char b[160]; sprintf(b, "pf_video_copy_page(%d)", dst); L(b); }
void pf_video_copy_rect(int dst, int srow, int scol, int drow, int dcol, int rows, int cols) { char b[160]; sprintf(b, "pf_video_copy_rect(%d,%d,%d,%d,%d,%d,%d)", dst, srow, scol, drow, dcol, rows, cols); L(b); }
void pf_video_draw_line(int row0, int col0, int row1, int col1, int colour) { char b[160]; sprintf(b, "pf_video_draw_line(%d,%d,%d,%d,%d)", row0, col0, row1, col1, colour); L(b); }
static unsigned char pic_a[16], pic_b[16], table[256];
static const char *P(void *p) { return p == pic_a ? "pic_a" : p == pic_b ? "pic_b" : p == table ? "table" : p == 0 ? "null" : "other"; }
#ifndef TEST_CODE1
void pf_video_blit(int n, int row, int col, unsigned char *pic) { char b[160]; sprintf(b, "pf_video_blit(%d,%d,%d,%s)", n, row, col, P(pic)); L(b); }
void pf_video_sprite_remap(int n, unsigned char *tab, unsigned char *pic) { char b[160]; sprintf(b, "gfx_remap_sprite(%d,%s,%s)", n, P(tab), P(pic)); L(b); }
#endif
void pf_video_sprite_mirror(unsigned n, unsigned char *pic) { char b[160]; sprintf(b, "gfx_mirror_sprite(%u,%s)", n, P(pic)); L(b); }

static void expect(const char *what, const char *want)
{
    t_line("%s: calls=%d %s", what, ncalls, lg);
    t_check(what, ncalls == 1 && strcmp(lg, want) == 0, 1);
    ncalls = 0; lg[0] = 0;
}

int main(void)
{
    gfx_rect_fill(11, 22, 33, 44, 55); expect("rect_fill", "pf_video_fill_rect(11,22,33,44,55)");
    gfx_rect_fill(-1, 0x12345, 0, 239, 256); expect("rect_fill.wide", "pf_video_fill_rect(-1,74565,0,239,256)");
    gfx_page_duplicate(1); expect("page_duplicate.1", "pf_video_copy_page(1)");
    gfx_page_duplicate(0); expect("page_duplicate.0", "pf_video_copy_page(0)");
    gfx_rect_copy(1, 2, 3, 4, 5, 6, 7); expect("rect_copy", "pf_video_copy_rect(1,2,3,4,5,6,7)");
    gfx_rect_copy(0, -2, 0x10000, 239, 319, 0x7fffffff, -7); expect("rect_copy.wide", "pf_video_copy_rect(0,-2,65536,239,319,2147483647,-7)");
    gfx_line(10, 20, 30, 40, 50); expect("line", "pf_video_draw_line(10,20,30,40,50)");
    gfx_line(-5, 0x20000, 6, -7, 0x1ff); expect("line.wide", "pf_video_draw_line(-5,131072,6,-7,511)");
#ifndef TEST_CODE1   /* the blit and the remap are CODE.2's only */
    gfx_image_blit(3, 100, 200, pic_a); expect("image_blit", "pf_video_blit(3,100,200,pic_a)");
    gfx_image_blit(0x10001, -1, 0, 0); expect("image_blit.null", "pf_video_blit(65537,-1,0,null)");
#endif
    gfx_image_mirror(2, pic_b); expect("image_mirror", "gfx_mirror_sprite(2,pic_b)");
    gfx_image_mirror(0, pic_a); expect("image_mirror.0", "gfx_mirror_sprite(0,pic_a)");
#ifndef TEST_CODE1
    gfx_image_remap(4, table, pic_a); expect("image_remap", "gfx_remap_sprite(4,table,pic_a)");
    gfx_image_remap(-1, pic_b, table); expect("image_remap.swapped", "gfx_remap_sprite(-1,pic_b,table)");
#endif
    return t_done();
}
