/* Module: rng_seed_from_ticks, gfx_set_mode, gfx_set_draw_page, gfx_set_show_page, gfx_vline, gfx_hline, gfx_set_palette, gfx_set_palette_range, gfx_scroll_rows_a, gfx_scroll_rows_b, gfx_scroll_cols, gfx_scroll_cols_back, gfx_get_block, gfx_put_block, gfx_draw_image, gfx_draw_image_mono, gfx_draw_image_remap, gfx_draw_image_clip, gfx_draw_image_mono_clip, gfx_set_clip, gfx_get_clip, gfx_draw_res, gfx_draw_res_clip, gfx_draw_res_strips, gfx_draw_image_clipped, gfx_draw_res_mono, gfx_draw_res_mono_clipped, gfx_draw_image_mono_clipped, gfx_draw_res_remap */
#include "vmode.h"
#define DAT_000323d4 (VID_000323d4.mode)   /* the object itself is the record */
#define DAT_000323d7 (VID_000323d4.w)
#define DAT_000323d9 (VID_000323d4.h)
#define DAT_000323db (VID_000323d4.fdb)
#define DAT_000323dd (VID_000323d4.fdd)
#define DAT_000323df (VID_000323d4.fdf)
#define DAT_000323e5 (VID_000323d4.fe5)
#define DAT_000323e6 (VID_000323d4.fe6)
#define DAT_000323ed (VID_000323d4.l)
#define DAT_000323f1 (VID_000323d4.r)
#define DAT_000323f5 (VID_000323d4.t)
#define DAT_000323f9 (VID_000323d4.b)
#define DAT_00032401 (VID_000323d4.cx)
#define DAT_00032403 (VID_000323d4.cy)
#define DAT_00032405 (VID_000323d4.cw)
#define DAT_00032407 (VID_000323d4.ch)
/* ---- from build/var/mod/parts/p164b0.c */
/* rng_seed_from_ticks: seed the random generator (0: from the BIOS tick count); returns the seed */
void srand(unsigned);
unsigned short rng_seed_from_ticks(unsigned short seed) { if (!seed) seed = *(unsigned short *)0x46c; srand(seed); return seed; }

/* ---- from build/var/mod/parts/p164dc.c */
/* gfx_set_mode */
extern void vga_restore_text_mode(void), pf_video_set_split_row(int), gfx_set_draw_page(int), gfx_set_show_page(int), gfx_set_clip(int, int, int, int); extern unsigned char pf_video_set_mode(int, unsigned char *);  
void gfx_set_mode(int mode) { unsigned char r; if (mode == 0xff) { vga_restore_text_mode(); DAT_000323d4 = 0xff; return; } r = pf_video_set_mode((unsigned char)mode, &DAT_000323d4); DAT_000323db = 0x100; DAT_000323dd = (r & 4) != 0; if (DAT_000323df < 0xff) pf_video_set_split_row(0xff); DAT_000323e6 = 0; DAT_000323e5 = 0; gfx_set_draw_page(0); gfx_set_show_page(0); gfx_set_clip(0, 0, DAT_000323d7 - 1, DAT_000323d9 - 1); DAT_000323d4 = mode & 0x7f; }

/* ---- from build/var/mod/parts/p16588.c */
/* gfx_set_draw_page */
extern void pf_video_set_draw_page(int); 
void gfx_set_draw_page(unsigned char c) { pf_video_set_draw_page(c); DAT_000323e5 = c; }

/* ---- from build/var/mod/parts/p165a4.c */
/* gfx_set_show_page */
extern void pf_video_show_page(int); 
void gfx_set_show_page(unsigned char c) { pf_video_show_page(c); DAT_000323e6 = c; }

/* ---- from build/var/mod/parts/p165c0.c */
struct SB { short size; unsigned short n; };
extern unsigned char DAT_00032930, DAT_00032919, DAT_0003291a, DAT_0003291c; extern char B00038904_eu[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_draw_line(int, int, int, int, int), pf_video_blit_shaded(int, int, int, unsigned char *, int), sys_idle(void);
extern int FUN_0001d280(int, int, char *);
/* gfx_vline @ 000165c0: vertical line of length c at (a, b) */
void gfx_vline(int a, int b, int c, unsigned char d) { pf_video_draw_line(a, b, a, b + c - 1, d); }

/* ---- from build/var/mod/parts/p165e8.c */
#define SB T5_SB
struct SB { short size; unsigned short n; };
extern unsigned char DAT_00032930, DAT_00032919, DAT_0003291a, DAT_0003291c; extern char B00038904_eu[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_draw_line(int, int, int, int, int), pf_video_blit_shaded(int, int, int, unsigned char *, int), sys_idle(void);
extern int FUN_0001d280(int, int, char *);
/* gfx_hline @ 000165e8: horizontal line of length c at (a, b) */
void gfx_hline(int a, int b, int c, unsigned char d) { if (c) pf_video_draw_line(a, b, a + c - 1, b, d); }

#undef SB
/* ---- from build/var/mod/parts/p16618.c */
/* gfx_set_palette */
extern void pf_video_set_palette(void *, int, int);
void gfx_set_palette(void *p) { pf_video_set_palette(p, 0, 0x300); }

/* ---- from build/var/mod/parts/p16634.c */
extern short *DAT_00032a9c; extern unsigned short **B00038988_eu; extern char B00038904_eu[], DAT_00038922[];
extern void gfx_draw_picture_part_clip(int, int, int, int, int), gfx_draw_picture_part(int, int, int, int, int), pf_video_set_palette(void *, int, int), pf_video_scroll_rows(int, int);
extern unsigned short **res_get(int, int); extern int FUN_0001d2ad(char *);
struct SR { short size, n, w; unsigned char h, f; };
/* gfx_set_palette_range @ 00016634 */
void gfx_set_palette_range(int a, int b, int c) { pf_video_set_palette((void *)c, a, b * 2 + b); }

/* ---- from build/var/mod/parts/p16654.c */
extern unsigned char DAT_0003291b, DAT_0003291c; extern char B0003892f_eu[];  extern char *DAT_00032b08;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* gfx_scroll_rows_a @ 00016654 */
void gfx_scroll_rows_a(int x) { pf_video_scroll_rows(DAT_000323d7 - x, x); }

/* ---- from build/var/mod/parts/p16674.c */
#define SR T9_SR
extern short *DAT_00032a9c; extern unsigned short **B00038988_eu; extern char B00038904_eu[], DAT_00038922[];
extern void gfx_draw_picture_part_clip(int, int, int, int, int), gfx_draw_picture_part(int, int, int, int, int), pf_video_set_palette(void *, int, int), pf_video_scroll_rows(int, int);
extern unsigned short **res_get(int, int); extern int FUN_0001d2ad(char *);
struct SR { short size, n, w; unsigned char h, f; };
/* gfx_scroll_rows_b @ 00016674 */
void gfx_scroll_rows_b(int x) { pf_video_scroll_rows(DAT_000323d7 - x, x - DAT_000323d7); }

#undef SR
/* ---- from build/var/mod/parts/p16694.c */
extern unsigned char DAT_0003291d, DAT_00032b01; extern int DAT_00032b1c, DAT_00032b18;
extern void pf_video_scroll_cols(int), sys_poll_quit(void), FUN_0001da6c(int);
/* gfx_scroll_cols @ 00016694 */
void gfx_scroll_cols(int a) { pf_video_scroll_cols(a); }

/* ---- from build/var/mod/parts/p166a8.c */
extern unsigned char DAT_0003291b, DAT_0003291c; extern char B0003892f_eu[];  extern char *DAT_00032b08;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* gfx_scroll_cols_back @ 000166a8 */
void gfx_scroll_cols_back(int a) { pf_video_scroll_cols(-a); }

/* ---- from build/var/mod/parts/p166c0.c */
/* gfx_get_block */
extern void pf_video_read_rect(int, int, int, int, int); 
void gfx_get_block(int c, int x, int y, int w, int h) { if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > DAT_000323d7) w = DAT_000323d7 - x; if (y + h > DAT_000323d9) h = DAT_000323d9 - y; if (w > 0 && h > 0) pf_video_read_rect(c, x, y, w, h); }

/* ---- from build/var/mod/parts/p16744.c */
/* gfx_put_block */
extern void pf_video_write_rect(int, int, int, int, int); 
void gfx_put_block(int c, int x, int y, int w, int h) { if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > DAT_000323d7) w = DAT_000323d7 - x; if (y + h > DAT_000323d9) h = DAT_000323d9 - y; if (w > 0 && h >= 0) pf_video_write_rect(c, x, y, w, h); }

/* ---- from build/var/mod/parts/p167c8.c */
/* gfx_draw_image */
extern void pf_video_blit(int, int, int, void *), sys_idle(void);
void gfx_draw_image(int a, int b, int c, int d) { if (d) { pf_video_blit(a, b, c, (void *)d); sys_idle(); } }

/* ---- from build/var/mod/parts/p167f4.c */
#define SB T15_SB
struct SB { short size; unsigned short n; };
extern unsigned char DAT_00032930, DAT_00032919, DAT_0003291a, DAT_0003291c; extern char B00038904_eu[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_draw_line(int, int, int, int, int), pf_video_blit_shaded(int, int, int, unsigned char *, int), sys_idle(void);
extern int FUN_0001d280(int, int, char *);
/* gfx_draw_image_mono @ 000167f4 */
void gfx_draw_image_mono(int a, int b, int c, int d, unsigned char e) { if (d) { pf_video_blit_shaded(a, b, c, (unsigned char *)d, e); sys_idle(); } }

#undef SB
/* ---- from build/var/mod/parts/p16824.c */
/* gfx_draw_image_remap */
extern void pf_video_blit_remap(int, int, int, void *, int), sys_idle(void);
void gfx_draw_image_remap(int a, int b, int c, int d, int e) { if (d) { pf_video_blit_remap(a, b, c, (void *)d, e); sys_idle(); } }

/* ---- from build/var/mod/parts/p16854.c */
struct S { int id; unsigned short w; unsigned char rows; };
struct C { int skipl, skipr, w, skipt, skipb, h; };
extern void sys_idle(void), pf_video_blit_clip(int, int, int, struct C *, struct S *);


int gfx_draw_image_clip(int pg, int x, int y, struct S *s, struct C *c)
{
    int d;
    sys_idle();
    if (!s) return 0;
    c->w = s->w;
    c->skipl = 0;
    c->skipr = 0;
    d = DAT_000323ed - x;
    if (d > 0) {
        c->w -= d;
        c->skipl = d * (s->rows * 8);
        x = DAT_000323ed;
    }
    d = x + c->w - 1 - DAT_000323f1;
    if (d > 0) {
        c->w -= d;
        c->skipr = d * (s->rows * 8);
    }
    c->h = s->rows * 8;
    c->skipt = 0;
    c->skipb = 0;
    d = DAT_000323f5 - y;
    if (d > 0) {
        c->h -= d;
        c->skipt = d;
        y = DAT_000323f5;
    }
    d = y + c->h - 1 - DAT_000323f9;
    if (d > 0) {
        c->h -= d;
        c->skipb = d;
    }
    DAT_00032401 = x;
    DAT_00032403 = y;
    DAT_00032405 = c->w;
    DAT_00032407 = c->h;
    if (s->w == c->w && s->rows * 8 == c->h) {
        pf_video_blit(pg, x, y, s);
        return 2;
    }
    if (c->w > 0 && c->h > 0) {
        pf_video_blit_clip(pg, x, y, c, s);
        return 1;
    }
    return 0;
}

/* ---- from build/var/mod/parts/p16a04.c */
/* gfx_draw_image_mono_clip @ 00016a04: draw sprite img at (x, y) on page pg clipped to the window: 2 = unclipped, 1 = clipped, 0 = nothing drawn (CODE.2 FUN_00039564) */
struct R { int l, r, w, t, b, h; };
extern void sys_idle(void), pf_video_blit_shaded(int, int, int, unsigned char *, int), pf_video_blit_shaded_clip(int, int, int, struct R *, unsigned char *, int);
 
int gfx_draw_image_mono_clip(int pg, int x, int y, unsigned char *img, unsigned char c, struct R *r)
{
    int d;
    sys_idle();
    if (img) {
        r->w = *(unsigned short *)(img + 4);
        r->l = 0;
        r->r = 0;
        d = DAT_000323ed - x;
        if (d > 0) {
            r->w -= d;
            r->l = d * (img[6] * 8);
            x = DAT_000323ed;
        }
        d = x + r->w - 1 - DAT_000323f1;
        if (d > 0) {
            r->w -= d;
            r->r = d * (img[6] * 8);
        }
        r->h = img[6] * 8;
        r->t = 0;
        r->b = 0;
        d = DAT_000323f5 - y;
        if (d > 0) {
            r->h -= d;
            r->t = d;
            y = DAT_000323f5;
        }
        d = y + r->h - 1 - DAT_000323f9;
        if (d > 0) {
            r->h -= d;
            r->b = d;
        }
        DAT_00032401 = x;
        DAT_00032403 = y;
        DAT_00032405 = r->w;
        DAT_00032407 = r->h;
        if (*(unsigned short *)(img + 4) == r->w && img[6] * 8 == r->h) {
            pf_video_blit_shaded(pg, x, y, img, c);
            return 2;
        }
        if (r->w > 0 && r->h > 0) {
            pf_video_blit_shaded_clip(pg, x, y, r, img, c);
            return 1;
        }
    }
    return 0;
}

/* ---- from build/var/mod/parts/p16bc0.c */
/* gfx_set_clip */
 
void gfx_set_clip(int l, int t, int r, int b) { if (l < 0) l = 0; if (t < 0) t = 0; if (r >= DAT_000323d7) r = DAT_000323d7 - 1; if (b >= DAT_000323d9) b = DAT_000323d9 - 1; t &= ~3; b = b / 4 * 4 + 3; DAT_000323ed = l; DAT_000323f5 = t; DAT_000323f1 = r; DAT_000323f9 = b; }

/* ---- from build/var/mod/parts/p16c44.c */
/* gfx_get_clip */
void *memcpy(void *, const void *, unsigned);
void gfx_get_clip(void *p) { memcpy(p, &DAT_000323ed, 0x10); }

/* ---- from build/var/mod/parts/p16c60.c */
/* gfx_draw_res */
extern void *res_get(int, int); extern void sys_idle(void);
void gfx_draw_res(int a, int b, int c, int id, int sub) { void *p = res_get(id, sub); if (p) { pf_video_blit(a, b, c, p); sys_idle(); } }

/* ---- from build/var/mod/parts/p16c98.c */
/* gfx_draw_res_clip */
struct S24 { char b[0x18]; };
extern void _disable(void), _enable(void);  extern void *res_get(int, int); extern int DAT_0003246c; extern struct S24 DAT_0003240c[];
int gfx_draw_res_clip(int a, int b, int c, int id, int sub) { struct S24 *p; int r; _disable(); p = &DAT_0003240c[DAT_0003246c++]; _enable(); r = gfx_draw_image_clip(a, b, c, res_get(id, sub), (struct C *)p); _disable(); DAT_0003246c--; _enable(); return r; }

/* ---- from build/var/mod/parts/p16d00.c */
#pragma pack(1)
struct RE { unsigned char lo, f1, f2; unsigned short f3; int f5; };
#pragma pack()
struct RF { int fh, n, count; struct RE *tab; };
extern int DAT_0003246c;
extern unsigned char *res_get(int, int); extern void _disable(void), _enable(void), gfx_draw_picture_clip(int, int, unsigned char *);
/* gfx_draw_res_strips @ 00016d00: draw resource (c, d) at (a, b) with interrupts briefly masked around the busy counter */
void gfx_draw_res_strips(int a, int b, int c, int d) { unsigned char *p; p = res_get(c, d); if (p) { _disable(); DAT_0003246c++; _enable(); gfx_draw_picture_clip(a, b, p); _disable(); DAT_0003246c--; _enable(); } }

#pragma pack()
/* ---- from build/var/mod/parts/p16d54.c */
/* gfx_draw_image_clipped */
int gfx_draw_image_clipped(int a, int b, int c, int d) { struct S24 *p; int r; _disable(); p = &DAT_0003240c[DAT_0003246c++]; _enable(); r = gfx_draw_image_clip(a, b, c, (struct S *)d, (struct C *)p); _disable(); DAT_0003246c--; _enable(); return r; }

/* ---- from build/var/mod/parts/p16dac.c */
#include <i86.h>
#include <string.h>
extern unsigned char *res_get(int, int); extern void pf_video_blit_shaded(int, int, int, unsigned char *, int), sys_idle(void);
extern int lib_int386(int, union REGS *, union REGS *), FUN_0001cec8(int, union REGS *, union REGS *, struct SREGS *);
/* gfx_draw_res_mono @ 00016dac: draw resource sprite (d, e) at (a, b) with mode c and colour k, then poll the keyboard */
void gfx_draw_res_mono(int a, int b, int c, int d, int e, unsigned char k) { unsigned char *p; p = res_get(d, e); if (p) { pf_video_blit_shaded(a, b, c, p, k); sys_idle(); } }

/* ---- from build/var/mod/parts/p16de8.c */
extern void _disable(void), _enable(void), pf_drive_set(int);
extern int FUN_0001da48(int, unsigned *), pf_drive_get(void), FUN_0001d991(int), FUN_0001d9a6(char *);
extern unsigned char *res_get(int, int); extern char *pf_selector_base(unsigned short);
/* gfx_draw_res_mono_clipped @ 00016de8: as gfx_draw_image_mono_clipped, the image given as resource (d, e) */
int gfx_draw_res_mono_clipped(int a, int b, int c, int d, int e, unsigned char k) { struct S24 *p; int r; _disable(); p = &DAT_0003240c[DAT_0003246c++]; _enable(); r = gfx_draw_image_mono_clip(a, b, c, res_get(d, e), k, (struct R *)p); _disable(); DAT_0003246c--; _enable(); return r; }

/* ---- from build/var/mod/parts/p16e50.c */
extern void _disable(void), _enable(void), gfx_draw_picture(int, int, int), gfx_blit_scaled_x_keyed(int, int, int, int, int), gfx_blit_scaled_x(int, int, int, int, int);

/* gfx_draw_image_mono_clipped @ 00016e50: call gfx_draw_image_mono_clip with the next free context block (taken and released with interrupts masked) */
int gfx_draw_image_mono_clipped(int a, int b, int c, int d, unsigned char e) { struct S24 *p; int r; _disable(); p = &DAT_0003240c[DAT_0003246c++]; _enable(); r = gfx_draw_image_mono_clip(a, b, c, (unsigned char *)d, e, (struct R *)p); _disable(); DAT_0003246c--; _enable(); return r; }

/* ---- from build/var/mod/parts/p16eb0.c */
/* gfx_draw_res_remap */
extern void *res_get(int, int); extern void sys_idle(void);
void gfx_draw_res_remap(int a, int b, int c, int id, int sub, int e) { void *p = res_get(id, sub); if (p) { pf_video_blit_remap(a, b, c, p, e); sys_idle(); } }

/* ---- module data _DATA 000323d0-00032470 (docs/data/dataown.CODE1.csv: certain (ref; some shared)), generated by tools/data2c.py */
int DAT_000323d0 = 0;   /* type from another module's declaration */
struct VMODE VID_000323d4 = { 0 };
unsigned char DAT_00032409[3] = { 0x72, 0x63, 0x65 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
struct S24 DAT_0003240c[4] = { 0 };
int DAT_0003246c = 0;
/* ---- end of module data _DATA */
