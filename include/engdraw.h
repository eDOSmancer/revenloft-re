/* engdraw.h - the engine's plain drawing primitives for the game (phase 4, lane 4.V4; docs/REFACTOR.md 4.1: the game
   draws through the engine).  Both programs; names made in phase 4 only; src/engine/gfx/prims.c.
   Contract shared by all seven: the operation works on the current draw page (gfx_set_draw_page) or on the picture it is
   given, exactly as the platform's mode-X primitive named at each line does it (src/platform/dos/vga_modex.asm, decision
   7.6 (i)); nothing is clipped to the screen, the mouse cursor is neither hidden nor redrawn, the idle hook is not called
   and a picture is never tested for null.  So these are what the engine's other drawers are not: gfx_page_copy_region /
   gfx_page_show_back carry the cursor along, the image drawers (gfx_draw_image*, gfx_draw_res*) test for a null image
   and call the idle hook.  The platform implements each by the primitive named; the engine adds nothing.
   Coordinates, pages and the picture layout are the platform's (vga_modex.asm documents each routine's stack
   arguments and the picture header it reads); n is a sprite's number in a picture. */
#ifndef ENGDRAW_H
#define ENGDRAW_H

/* rows x cols pixels at (row, col) of the draw page in colour (pf_video_fill_rect) */
extern void gfx_rect_fill(int row, int col, int rows, int cols, int colour);
/* the whole draw page copied onto page dst (pf_video_copy_page) */
extern void gfx_page_duplicate(int dst);
/* rows x cols pixels at (srow, scol) of the draw page copied to (drow, dcol) of page dst (pf_video_copy_rect) */
extern void gfx_rect_copy(int dst, int srow, int scol, int drow, int dcol, int rows, int cols);
/* a straight line of any direction from (row0, col0) to (row1, col1), both ends drawn (pf_video_draw_line) */
extern void gfx_line(int row0, int col0, int row1, int col1, int colour);
/* CODE.2 only (prims.c): sprite n of picture pic drawn with its top left corner at (row, col); the key colour is skipped when the picture has
   one (pf_video_blit) */
extern void gfx_image_blit(int n, int row, int col, void *pic);
/* sprite n of picture pic mirrored left to right in place (pf_video_sprite_mirror of the mode-X module) */
extern void gfx_image_mirror(int n, void *pic);
/* CODE.2 only: sprite n of picture pic recoloured in place through the 256-byte table, the key colour left as it is
   (pf_video_sprite_remap of the mode-X module) */
extern void gfx_image_remap(int n, void *table, void *pic);

#endif
