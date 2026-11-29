/* @modular CODE1 CODE2 */
/* The engine's plain drawing primitives (include/engdraw.h; phase 4, lane 4.V4): the fill, the page and rectangle
   copies, the free line and the sprite blit, mirror and remap that the game drew through the pass-throughs of
   gfxsvc.c.  Each is implemented by the platform's mode-X primitive named in engdraw.h, with the caller's arguments
   as they are: no clipping, no cursor handling, no idle hook, no null test (the engine's other drawers do those).
   Made in phase 4: no original. */
#include "engdraw.h"
extern void pf_video_fill_rect(int row, int col, int rows, int cols, int colour);
extern void pf_video_copy_page(int dst);
extern void pf_video_copy_rect(int dst, int srow, int scol, int drow, int dcol, int rows, int cols);
extern void pf_video_draw_line(int row0, int col0, int row1, int col1, int colour);
extern void pf_video_sprite_mirror(unsigned n, unsigned char *pic);

void gfx_rect_fill(int row, int col, int rows, int cols, int colour) { pf_video_fill_rect(row, col, rows, cols, colour); }
void gfx_page_duplicate(int dst) { pf_video_copy_page(dst); }
void gfx_rect_copy(int dst, int srow, int scol, int drow, int dcol, int rows, int cols) { pf_video_copy_rect(dst, srow, scol, drow, dcol, rows, cols); }
void gfx_line(int row0, int col0, int row1, int col1, int colour) { pf_video_draw_line(row0, col0, row1, col1, colour); }
void gfx_image_mirror(int n, void *pic) { pf_video_sprite_mirror(n, pic); }
/* @modular CODE2 */
/* the blit and the remap: CODE.2 only (CODE.1's game draws no sprite through them) */
extern void pf_video_blit(int n, int row, int col, unsigned char *pic);
extern void pf_video_sprite_remap(int n, unsigned char *table, unsigned char *pic);

void gfx_image_blit(int n, int row, int col, void *pic) { pf_video_blit(n, row, col, pic); }
void gfx_image_remap(int n, void *table, void *pic) { pf_video_sprite_remap(n, table, pic); }
