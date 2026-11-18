/* Module: gfx_draw_sprite_scaled_x, gfx_draw_sprite_scaled */
/* ---- from build/var/mod/parts/p19be0.c */
/* Module: gfx_draw_sprite_scaled_x, gfx_draw_sprite_scaled */
/* ---- from build/var/mod/parts/p19be0.c */
struct CB { char b[0x18]; };
extern struct CB DAT_0003240c[]; extern int DAT_0003246c;
extern void FUN_0001da18(void), FUN_0001da1a(void), gfx_draw_picture(int, int, int), gfx_blit_scaled_x_keyed(int, int, int, int, int), gfx_blit_scaled_x(int, int, int, int, int);
extern int gfx_draw_image_mono_clip(int, int, int, int, int, struct CB *);
/* gfx_draw_sprite_scaled_x @ 00019be0: draw a line; a vertical one directly, else the clipped (k != 0) or plain line routine */
void gfx_draw_sprite_scaled_x(int k, int a, int b, int d, int e, int f) { if (a == b) { gfx_draw_picture(e, f, d); return; } if (k) gfx_blit_scaled_x_keyed(a, b, d, e, f); else gfx_blit_scaled_x(a, b, d, e, f); }

/* ---- from build/var/mod/parts/p19c44.c */
/* ---- from build/var/mod/parts/p19c44.c */
/* gfx_draw_sprite_scaled */
extern void gfx_blit_scaled_xy(int, int, int, int, int, int, int), gfx_blit_scaled_xy_keyed(int, int, int, int, int, int, int);
void gfx_draw_sprite_scaled(int f, int a, int b, int c, int d, int e, int g, int h) { if (f) gfx_blit_scaled_xy(a, b, c, d, e, g, h); else gfx_blit_scaled_xy_keyed(a, b, c, d, e, g, h); }

