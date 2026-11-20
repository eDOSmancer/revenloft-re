/* @fragment CODE1:m19be0:1 */
#include "c1gfx.h"
/* Scaled sprite drawing: horizontal-only and two-axis variants (used for the character card flip). */
struct gfx_row_rec { char b[0x18]; };
extern struct gfx_row_rec g_clip_rec_stack[]; extern int g_clip_rec_depth;
extern void FUN_0001da18(void), FUN_0001da1a(void);
extern int gfx_draw_image_mono_clip(int, int, int, int, int, struct gfx_row_rec *);

/* Draws a sprite scaled horizontally by num/den. Equal numbers (no scaling) draw the plain picture;
   otherwise keyed != 0 selects the transparent-key blit, else the opaque blit. */
void gfx_draw_sprite_scaled_x(int keyed, int num, int den, int d, int e, int f) { if (num == den) { gfx_draw_picture(e, f, d); return; } if (keyed) gfx_blit_scaled_x_mapped_keyed(num, den, (unsigned char *)d, e, f); else gfx_blit_scaled_x_keyed(num, den, (unsigned char *)d, e, f); }

/* Draws a sprite scaled by (a/b, c/d) at a position; opaque if `opaque` is non-zero, else keyed. */
void gfx_draw_sprite_scaled(int opaque, int a, int b, int c, int d, unsigned char *e, int g, int h) { if (opaque) gfx_blit_scaled_xy_mapped(a, b, c, d, e, g, h); else gfx_blit_scaled_xy_keyed(a, b, c, d, e, g, h); }
