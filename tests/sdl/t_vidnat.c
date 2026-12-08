/* t_vidnat.c - lane 5.T (docs/refactor/native-inventory.md section 9, "Result (lane 5.T)"): the direct backend's video
   (src/platform/native/video.c on src/platform/native/display.c: linear pixels, no VGA) against the mode-X
   implementation it replaces there (src/platform/video/vga_modex.c on the VGA model src/platform/host/vga.c with its
   linear storage, as the direct build ran it before).  tools/port/sdltest.py compiles, per program (PROG 1 / 2),
   vga_modex.c with the game's flags and renames its public names to mx_*, the model's pf_video_page_pixels /
   pf_video_address_pixels to mx_* too, and links video.c (the interface's names) and display.c beside them.
   Both get the same pseudo-random calls of every pf_video_* service - mode sets (both modes, the keep bit), text mode,
   draw / shown page, split row, palette (counts not a multiple of 3, more than one block), fill (every raster
   operation, wide rectangles), line (vertical, horizontal, both Bresenham kinds, raster operations), page copy,
   rectangle copy, row and column scrolls (forward, backward; the forward column scroll writes the latch of the last
   read), rectangle read / write (plane-major), pixel put (CODE.2), the six sprite blits (plain, shaded, remapped,
   keyed, clipped by the engine's own clip computation, gfx_draw_image_clip), the sprite helpers (size, chunky store,
   mirror, flip, remap) and the linear pixel services (draw pixel, page pixels; CODE.2: the view's page handle,
   pf_video_page_base / pf_video_address_pixels, against the mode-X address) - and after every call these are compared:
   all 256 KB of pixels, the picture as the front end gets it (pfm_scanout / pf_vga_scanout: shown page, split row, rows
   shown once or twice, text mode) and the palette, the shown address, return values and read buffers, the sprite
   buffers, the held sections of the delivery (the mode-X code's _disable / _enable against video.c's pfn_hold /
   pfn_release, in number).
   Item 1 of lane 5.T: before every mode-X call the VGA's map mask and read map are set to random values (what drawing
   code above the platform may have left), and after it the graphics controller must be in its plain state again
   (mode 40h: write mode 0, read mode 0; raster operation register 0) - so no mode-X service depends on the map mask,
   read map or mode left behind, and none leaves anything else.
   Output: `t_vidnat CODE.n: N calls, M comparisons, K differences`; exit 0 when K is 0.  No SDL, no game data. */
#include <stdio.h>
#include <string.h>
#include "native.h"
#include "machine.h"

/* the mode-X module's state block (its data labels: the assembler object's in the program) */
unsigned char g_vga_state;
#if PROG == 1
unsigned long s_vga_noclear, s_vga_mode, s_vga_page, s_vga_row_shift_a, s_vga_row_shift_b, s_vga_split_line;
unsigned long s_vga_row_bytes, s_vga_unused_45, s_vga_page_base, s_vga_page_paragraphs, s_vga_line_x1;
unsigned long s_vga_line_x2, s_vga_line_dx, s_vga_line_dy, s_vga_blit_flag, s_vga_blit_a, s_vga_blit_b;
unsigned long s_vga_blit_c, s_vga_blit_mode, s_vga_blit_d, s_vga_blit_planes;
#else
unsigned long s_vga_keep_screen, s_vga_mode, s_vga_draw_page, s_vga_row_shift_a, s_vga_row_shift_b;
unsigned long s_vga_split_row, s_vga_row_bytes, s_vga_rows, s_vga_draw_base, s_vga_page_size_div16;
unsigned long s_vga_scratch, s_clip_skip_head, s_clip_skip_tail, s_clip_rows, s_clip_left_bytes;
unsigned long s_clip_right_bytes, s_clip_cols, s_clip_phase, s_clip_partial_flag, s_clip_planes_skipped;
unsigned long s_clip_plane_count;
#endif

/* the mode-X implementation (renamed) and the VGA model */
#define BOTH(ret, name, args) extern ret mx_##name args; extern ret name args;
BOTH(int, pf_video_set_mode, (int, unsigned char *))
BOTH(void, pf_video_set_text_mode, (void))
BOTH(void, pf_video_fill_rect, (int, int, int, int, int))
BOTH(void, pf_video_set_palette, (unsigned char *, int, int))
BOTH(void, pf_video_draw_line, (int, int, int, int, int))
BOTH(void, pf_video_scroll_cols, (int))
BOTH(void, pf_video_scroll_rows, (int, int))
BOTH(void, pf_video_set_draw_page, (int))
BOTH(void, pf_video_show_page, (int))
BOTH(void, pf_video_copy_page, (int))
BOTH(void, pf_video_copy_rect, (int, int, int, int, int, int, int))
BOTH(void, pf_video_set_split_row, (int))
BOTH(void, pf_video_read_rect, (unsigned char *, int, int, int, int))
BOTH(void, pf_video_write_rect, (unsigned char *, int, int, int, int))
BOTH(unsigned, pf_video_sprite_data_size, (unsigned, unsigned, unsigned, unsigned, unsigned))
BOTH(void, pf_video_sprite_store_chunky, (unsigned, unsigned, unsigned char *, unsigned char *, unsigned))
BOTH(void, pf_video_sprite_mirror, (unsigned, unsigned char *))
BOTH(void, pf_video_sprite_flip, (unsigned, unsigned char *))
BOTH(void, pf_video_blit, (int, int, int, unsigned char *))
BOTH(void, pf_video_blit_shaded, (int, int, int, unsigned char *, int))
BOTH(void, pf_video_blit_remap, (int, int, int, unsigned char *, unsigned char *))
BOTH(void, pf_video_blit_clip, (int, int, int, int *, unsigned char *))
BOTH(void, pf_video_blit_shaded_clip, (int, int, int, int *, unsigned char *, int))
BOTH(void, pf_video_sprite_remap, (int, unsigned char *, unsigned char *))
BOTH(unsigned char *, pf_video_draw_pixel, (int, int))
BOTH(unsigned char *, pf_video_page_pixels, (int))
#if PROG == 2
BOTH(void, pf_video_put_pixel, (int, int, int))
extern unsigned char *mx_pf_video_address_pixels(unsigned long addr);
extern unsigned long pf_video_page_base(int page);
extern unsigned char *pf_video_address_pixels(unsigned long h);
#endif
extern unsigned inp(unsigned port);
extern unsigned outp(unsigned port, unsigned value);
extern unsigned char *pf_vga_pixels(void);

/* the held sections: the mode-X code's cli / sti, the direct backend's hold / release */
static unsigned long mx_holds, mx_releases, nv_holds, nv_releases, nv_waits;
void _disable(void) { mx_holds++; }
void _enable(void) { mx_releases++; }
int pfn_hold(void) { nv_holds++; return 0; }
void pfn_release(int s) { (void)s; nv_releases++; }
void pfn_wait_retrace(void) { nv_waits++; }
unsigned long pfm_crc32(unsigned long c, const unsigned char *p, unsigned long n)
{
    int k;
    c = ~c & 0xffffffffUL;
    while (n--) { c ^= *p++; for (k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xedb88320UL : c >> 1; }
    return ~c & 0xffffffffUL;
}

static unsigned long seed = 1, calls, cmps, diffs; static const char *op = "";
static unsigned rnd(unsigned n) { seed = seed * 1103515245UL + 12345UL; return (unsigned)((seed >> 8) & 0xffffff) % n; }
static void same(unsigned long a, unsigned long b, const char *what)
{
    cmps++;
    if (a != b && diffs++ < 25) printf("  DIFF call %lu %s: %s mode-X %lx native %lx\n", calls, op, what, a, b);
}
static void same_mem(const unsigned char *a, const unsigned char *b, unsigned long n, const char *what)
{
    unsigned long k;
    cmps++;
    if (memcmp(a, b, n) == 0) return;
    for (k = 0; k < n && a[k] == b[k]; k++) ;
    if (diffs++ < 25) printf("  DIFF call %lu %s: %s at %lu: mode-X %02x native %02x\n", calls, op, what, k, a[k], b[k]);
}

/* item 1: what drawing code above the platform may leave in the VGA (map mask, read map) before a mode-X call */
static void scramble(void) { outp(0x3c4, 2); outp(0x3c5, rnd(16)); outp(0x3ce, 4); outp(0x3cf, rnd(4)); }
static unsigned gc(unsigned r) { outp(0x3ce, r); return inp(0x3cf); }

static unsigned char mx_pix[320 * 400], nv_pix[320 * 400], mx_rgb[768], nv_rgb[768];
static void compare(void)
{
    int a, b;
    same(gc(5), 0x40, "graphics mode after the call (40h)");
    same(gc(3), 0, "raster operation register after the call");
    same(gc(8), 0xff, "bit mask after the call");
    same(gc(1), 0, "set / reset enable after the call");
    same_mem(pf_vga_pixels(), pfn_disp.px, PFN_PIXELS, "pixels");
    a = pf_vga_scanout(mx_pix, 400, mx_rgb); b = pfm_scanout(nv_pix, 400, nv_rgb);
    same((unsigned long)a, (unsigned long)b, "rows shown");
    if (a == b && a > 0) same_mem(mx_pix, nv_pix, 320UL * (unsigned long)a, "picture");
    same_mem(mx_rgb, nv_rgb, 768, "palette");
    same(pf_vga_start_address(), pfm_shown_address(), "shown address");
    same(mx_holds, nv_holds, "held sections"); same(mx_releases, nv_releases, "released sections");
}

/* a sprite: header (block size, rows, width / 8, keyed flag), nblk blocks of plane-major data (key byte first) */
static unsigned char spr_mx[3][8 + 3 * 1024], spr_nv[3][8 + 3 * 1024], table[256];
static unsigned make_sprite(unsigned char *s, int keyed)
{
    unsigned h = 1 + rnd(24), w8 = 1 + rnd(5), size = 4 * h * 2 * w8 + (keyed ? 1 : 0), k;
    memset(s, 0, 8);
    *(unsigned short *)s = (unsigned short)size; *(unsigned short *)(s + 4) = (unsigned short)h; s[6] = (unsigned char)w8;
    s[7] = keyed ? 0x80 : 0;
    for (k = 0; k < 3 * size; k++) s[8 + k] = (unsigned char)(rnd(3) == 0 ? 0x2a : rnd(256));
    if (keyed) for (k = 0; k < 3; k++) s[8 + k * size] = 0x2a;
    return size;
}
/* the engine's clip computation (src/engine/gfx/draw.c gfx_draw_image_clip): 1 when the blit is a clipped one */
static int clip_for(unsigned char *img, int *row, int *col, int c[6], int r0, int c0, int r1, int c1)
{
    int ex;
    c[2] = *(unsigned short *)(img + 4); c[0] = 0; c[1] = 0;
    ex = r0 - *row; if (ex > 0) { c[2] -= ex; c[0] = ex * (img[6] * 8); *row = r0; }
    ex = *row + c[2] - 1 - r1; if (ex > 0) { c[2] -= ex; c[1] = ex * (img[6] * 8); }
    c[5] = img[6] * 8; c[3] = 0; c[4] = 0;
    ex = c0 - *col; if (ex > 0) { c[5] -= ex; c[3] = ex; *col = c0; }
    ex = *col + c[5] - 1 - c1; if (ex > 0) { c[5] -= ex; c[4] = ex; }
    if (*(unsigned short *)(img + 4) == c[2] && img[6] * 8 == c[5]) return 0;
    return c[2] > 0 && c[5] > 0 ? 1 : -1;
}

static void one_call(void)
{
    static unsigned char buf_mx[64000], buf_nv[64000], info_mx[8], info_nv[8], pal[900];
    int k = (int)rnd(40), a, b, c, d, e, f, g; unsigned u;
    scramble();
    if (k == 0) {
        static const int modes[] = { 3, 0x83, 0x13, 0x93 };
        int m = modes[rnd(4)];
        op = "set_mode"; memset(info_mx, 0, 8); memset(info_nv, 0, 8);
        same((unsigned long)mx_pf_video_set_mode(m, info_mx), (unsigned long)pf_video_set_mode(m, info_nv), "returned");
        same_mem(info_mx, info_nv, 8, "mode info");
    } else if (k == 1 && rnd(8) == 0) {
        op = "set_text_mode"; mx_pf_video_set_text_mode(); pf_video_set_text_mode();
    } else if (k == 2) {
        a = (int)rnd(4); op = "set_draw_page"; mx_pf_video_set_draw_page(a); pf_video_set_draw_page(a);
    } else if (k == 3) {
        a = (int)rnd(5); op = "show_page"; mx_pf_video_show_page(a); pf_video_show_page(a);
    } else if (k == 4) {
        a = (int)rnd(4) ? (int)rnd(256) : 0xff; op = "set_split_row"; mx_pf_video_set_split_row(a); pf_video_set_split_row(a);
    } else if (k == 5) {
        for (u = 0; u < sizeof pal; u++) pal[u] = (unsigned char)rnd(256);
        a = (int)rnd(256); b = (int)rnd(4) ? (int)rnd(40) : (int)rnd(800); op = "set_palette";
        mx_pf_video_set_palette(pal, a, b); pf_video_set_palette(pal, a, b);
    } else if (k <= 9) {
        a = (int)rnd(420); b = (int)rnd(330); c = 1 + (int)rnd(rnd(8) ? 60 : 400); d = 1 + (int)rnd(rnd(10) ? 330 : 1200); e = (int)rnd(256);
        if (rnd(10) == 0) c = -(int)rnd(3); if (rnd(20) == 0) d = -(int)rnd(3);
        u = rnd(3) ? 0 : rnd(256); g_vga_state = (unsigned char)u; pfn_video_set_rop(u);
        op = "fill_rect"; mx_pf_video_fill_rect(a, b, c, d, e); pf_video_fill_rect(a, b, c, d, e);
    } else if (k <= 13) {
        a = (int)rnd(420); b = (int)rnd(320); c = (int)rnd(420); d = (int)rnd(320); e = (int)rnd(256);
        f = (int)rnd(4); if (f == 0) d = b; else if (f == 1) c = a;
        u = rnd(3) ? 0 : rnd(256); g_vga_state = (unsigned char)u; pfn_video_set_rop(u);
        op = "draw_line"; mx_pf_video_draw_line(a, b, c, d, e); pf_video_draw_line(a, b, c, d, e);
    } else if (k == 14 && rnd(4) == 0) {
        a = (int)rnd(4); op = "copy_page"; mx_pf_video_copy_page(a); pf_video_copy_page(a);
    } else if (k <= 16) {
        a = (int)rnd(4); b = (int)rnd(400); c = (int)rnd(320); d = (int)rnd(400); e = (int)rnd(320); f = 1 + (int)rnd(60); g = 1 + (int)rnd(120);
        op = "copy_rect"; mx_pf_video_copy_rect(a, b, c, d, e, f, g); pf_video_copy_rect(a, b, c, d, e, f, g);
    } else if (k == 17 && rnd(4) == 0) {
        a = (int)rnd(3) == 0 ? (int)rnd(0x400) : -(int)rnd(0x400); op = "scroll_cols"; mx_pf_video_scroll_cols(a); pf_video_scroll_cols(a);
    } else if (k == 18 && rnd(4) == 0) {
        a = 1 + (int)rnd(100); b = rnd(2) ? (int)rnd(100) : -(int)rnd(100); op = "scroll_rows"; mx_pf_video_scroll_rows(a, b); pf_video_scroll_rows(a, b);
    } else if (k <= 21) {
        a = (int)rnd(420); b = (int)rnd(320); c = 1 + (int)rnd(40); d = 1 + (int)rnd(100);
        memset(buf_mx, 0x55, sizeof buf_mx); memset(buf_nv, 0x55, sizeof buf_nv);
        op = "read_rect"; mx_pf_video_read_rect(buf_mx, a, b, c, d); pf_video_read_rect(buf_nv, a, b, c, d);
        same_mem(buf_mx, buf_nv, sizeof buf_mx, "rectangle read");
    } else if (k <= 23) {
        a = (int)rnd(420); b = (int)rnd(320); c = 1 + (int)rnd(40); d = 1 + (int)rnd(100);
        for (u = 0; u < 4 * 40 * 28; u++) buf_mx[u] = (unsigned char)rnd(256);
        op = "write_rect"; mx_pf_video_write_rect(buf_mx, a, b, c, d); pf_video_write_rect(buf_mx, a, b, c, d);
    } else if (k <= 25) {
#if PROG == 2
        a = (int)rnd(420); b = (int)rnd(320); c = (int)rnd(256);
        u = rnd(3) ? 0 : rnd(256); g_vga_state = (unsigned char)u; pfn_video_set_rop(u);
        op = "put_pixel"; mx_pf_video_put_pixel(a, b, c); pf_video_put_pixel(a, b, c);
#else
        op = "draw_pixel"; a = (int)rnd(400); b = (int)rnd(320);
        same((unsigned long)(mx_pf_video_draw_pixel(a, b) - pf_vga_pixels()), (unsigned long)(pf_video_draw_pixel(a, b) - pfn_disp.px), "draw pixel");
#endif
    } else if (k <= 33) {                       /* the blits */
        int keyed = (int)rnd(2), n = (int)rnd(3), kind = (int)rnd(5), clip[6], row, col; unsigned char *mx, *nv;
        unsigned s = rnd(3);
        make_sprite(spr_mx[s], keyed); memcpy(spr_nv[s], spr_mx[s], sizeof spr_mx[s]); mx = spr_mx[s]; nv = spr_nv[s];
        for (u = 0; u < 256; u++) table[u] = (unsigned char)rnd(256);
        row = (int)rnd(440) - 20; col = (int)rnd(360) - 20; a = (int)rnd(256);
        if (kind <= 2) {
            if (row < 0) row = -row; if (col < 0) col = -col;
            if (kind == 0) { op = "blit"; mx_pf_video_blit(n, row, col, mx); pf_video_blit(n, row, col, nv); }
            else if (kind == 1) { op = "blit_shaded"; mx_pf_video_blit_shaded(n, row, col, mx, a); pf_video_blit_shaded(n, row, col, nv, a); }
            else { op = "blit_remap"; mx_pf_video_blit_remap(n, row, col, mx, table); pf_video_blit_remap(n, row, col, nv, table); }
        } else {
            int r0 = (int)rnd(200), c0 = (int)rnd(160), r1 = r0 + (int)rnd(200), c1 = c0 + (int)rnd(160);
            if (clip_for(mx, &row, &col, clip, r0, c0, r1, c1) == 1) {
                if (kind == 3) { op = "blit_clip"; mx_pf_video_blit_clip(n, row, col, clip, mx); pf_video_blit_clip(n, row, col, clip, nv); }
                else { op = "blit_shaded_clip"; mx_pf_video_blit_shaded_clip(n, row, col, clip, mx, a); pf_video_blit_shaded_clip(n, row, col, clip, nv, a); }
            } else op = "no clipped blit";
        }
        same_mem(mx, nv, sizeof spr_mx[s], "sprite");
    } else if (k <= 37) {                       /* the sprite helpers */
        unsigned s = rnd(3), size = make_sprite(spr_mx[s], (int)rnd(2)); int n = (int)rnd(3), w = 4 * (1 + (int)rnd(12));
        memcpy(spr_nv[s], spr_mx[s], sizeof spr_mx[s]);
        for (u = 0; u < 256; u++) table[u] = (unsigned char)rnd(256);
        for (u = 0; u < 64; u++) buf_mx[u] = (unsigned char)rnd(256);
        switch (k) {
        case 34: op = "sprite_mirror"; mx_pf_video_sprite_mirror((unsigned)n, spr_mx[s]); pf_video_sprite_mirror((unsigned)n, spr_nv[s]); break;
        case 35: op = "sprite_flip"; if (*(unsigned short *)(spr_mx[s] + 4) >= 2) { mx_pf_video_sprite_flip((unsigned)n, spr_mx[s]); pf_video_sprite_flip((unsigned)n, spr_nv[s]); } break;
        case 36: op = "sprite_remap"; mx_pf_video_sprite_remap(n, table, spr_mx[s]); pf_video_sprite_remap(n, table, spr_nv[s]); break;
        default:
            op = "sprite_store_chunky"; u = rnd(2) ? 0xff : rnd(256);
            if ((unsigned)w <= 8 * spr_mx[s][6]) { mx_pf_video_sprite_store_chunky((unsigned)n, (unsigned)w, buf_mx, spr_mx[s], u); pf_video_sprite_store_chunky((unsigned)n, (unsigned)w, buf_mx, spr_nv[s], u); }
            (void)size;
            break;
        }
        same_mem(spr_mx[s], spr_nv[s], sizeof spr_mx[s], "sprite");
    } else {                                    /* the linear services */
        a = (int)rnd(4); op = "page_pixels";
        same((unsigned long)(mx_pf_video_page_pixels(a) - pf_vga_pixels()), (unsigned long)(pf_video_page_pixels(a) - pfn_disp.px), "page pixels");
        b = (int)rnd(400); c = (int)rnd(320);
        same((unsigned long)(mx_pf_video_draw_pixel(b, c) - pf_vga_pixels()), (unsigned long)(pf_video_draw_pixel(b, c) - pfn_disp.px), "draw pixel");
#if PROG == 2
        a = (int)rnd(2); d = (int)rnd(0x8000); op = "page handle";   /* the 400-row mode's two pages: the view's */
        same((unsigned long)(mx_pf_video_address_pixels(0xa0000UL + ((unsigned long)a << 15) + (unsigned long)d) - pf_vga_pixels()),
             (unsigned long)(pf_video_address_pixels(pf_video_page_base(a) + (unsigned long)d) - pfn_disp.px), "view page handle + offset");
        same(pf_video_page_base(a) & 0xffffUL, 0, "handle: no byte column of its own");
#endif
    }
    calls++;
    compare();
}

/* lane 5.X: the clipped blits with a row count past 0xffff (no sprite of the game has one, and the random calls above
   stay below 25 rows): the shaded one counts its rows in 16 bits - 0x10003 rows draw 3 per plane - the plain one in 32
   (0x10003 rows, the window's end reached after 819).  Lane 5.T's surviving mutant of video.c (the shaded blit's
   `r & 0xffff` dropped) draws 0x10003 rows there and differs from the mode-X code */
static unsigned char big_mx[8 + 4 * 2 * 0x10010], big_nv[sizeof big_mx];
static void big_rows(void)
{
    int clip[6], shaded; unsigned long u; unsigned char info[8];
    op = "set_mode before the long blits"; mx_pf_video_set_mode(3, info); pf_video_set_mode(3, info); calls++; compare();
    for (shaded = 1; shaded >= 0; shaded--) {
        memset(big_mx, 0, 8);
        *(unsigned short *)big_mx = (unsigned short)(4 * 2 * 3); *(unsigned short *)(big_mx + 4) = 3; big_mx[6] = 1; big_mx[7] = 0;
        for (u = 8; u < sizeof big_mx; u++) big_mx[u] = (unsigned char)rnd(255);     /* no 0xff: the unkeyed blit's key */
        memcpy(big_nv, big_mx, sizeof big_mx);
        clip[0] = 0; clip[1] = 0; clip[2] = 0x10003; clip[3] = 0; clip[4] = 0; clip[5] = 8;
        mx_pf_video_set_draw_page(0); pf_video_set_draw_page(0); scramble();
        if (shaded) { op = "blit_shaded_clip, 0x10003 rows"; mx_pf_video_blit_shaded_clip(0, 4, 4, clip, big_mx, 7); pf_video_blit_shaded_clip(0, 4, 4, clip, big_nv, 7); }
        else { op = "blit_clip, 0x10003 rows"; mx_pf_video_blit_clip(0, 4, 4, clip, big_mx); pf_video_blit_clip(0, 4, 4, clip, big_nv); }
        calls++;
        compare();
    }
}

int main(void)
{
    unsigned char info[8]; int k; unsigned long nseq = 0;
    static const unsigned n_calls = 60000;
    /* a sequence of size functions: equal results for the same arguments */
    for (k = 0; k < 200; k++) {
        unsigned a = rnd(2000), b = rnd(50), c = rnd(9), e = rnd(2) ? 0xff : rnd(255); op = "sprite_data_size";
        same(mx_pf_video_sprite_data_size(a, b, c, 7, e), pf_video_sprite_data_size(a, b, c, 7, e), "size");
    }
    /* before the first mode set both are in text mode with nothing shown */
    calls = 0; op = "start"; compare();
    mx_pf_video_set_mode(3, info); pf_video_set_mode(3, info); compare();
    for (nseq = 0; nseq < n_calls; nseq++) one_call();
    big_rows();
    printf("t_vidnat CODE.%d: %lu calls, %lu comparisons, %lu differences (map mask / read map scrambled before every mode-X call; %lu retrace waits)\n",
           PROG, calls, cmps, diffs, nv_waits);
    return diffs != 0;
}
