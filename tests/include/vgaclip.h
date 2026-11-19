/* The case engine of the clipped blit tests t_vga4.c (pf_video_blit_clip) and t_vga5.c (pf_video_blit_shaded_clip):
   both drivers include it once and supply clip_draw(), clip_mode() and clip_page() (the runner translates names in
   the drivers, not in headers: no game symbol is named here).  C89.

   Clip record (6 ints, as gfx_draw_image_clip / gfx_draw_image_mono_clip of m390d0 compute it, reproduced here
   by mkclip): [0] rows cut at the top * width, [1] rows cut at the bottom * width, [2] visible rows, [3] columns cut
   on the left, [4] columns cut on the right, [5] visible columns; the drawing position is the visible top left.
   mkclip returns 2 when nothing is cut (the wrapper then calls the plain blit; the cases call the clipped blit
   anyway), 1 when clipped, 0 when nothing is visible (the wrapper draws nothing; the asm is not called: rows or
   columns <= 0 would loop 2^32 times).
   Picture layout: see t_vga3.c.  Pixels from a small alphabet; key 0x31 when keyed.  The clipped blits take the
   key from the block when the flag is set and 0xff otherwise, so an unkeyed sprite's 0xff pixels are transparent.
   Each case line: the record, the CRC / changed count / range of video memory and model=<pixels of the visible
   rectangle that differ from the plain model (sprite pixel (y0 + dy, x0 + dx) at (row + dy, col + dx), key and
   0xff transparent; nothing outside the visible rectangle may change)> - a characterisation value, not a property:
   where it is not 0 the original draws something else than the plain model, and the count of such cases is
   printed at the end of each group.  After each group summary a line "<group>.<al|un>.state crc=" with the CRC of
   the blit's working variables after every case of it (the driver's clip_state: the scratch dword and the clip
   variables of the module's state block, which a C implementation of the blit has to leave as the assembler
   does). */
#ifndef VGACLIP_H
#define VGACLIP_H
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "vgahw.h"

/* the driver's: the blit under test, the mode set, the draw page */
static void clip_draw(int n, int row, int col, int *clip, unsigned char *pic);
static void clip_mode(int m);
static void clip_page(int p);
static unsigned long clip_state(unsigned long crc);
static void setm(int m) { clip_mode(m); vh_psz = (m & 0x7f) == 3 ? 0x8000L : 0x4000L; }

static unsigned char pic[8 + 3 * (64 * 160 + 1)];
static int g_w8, g_rows, g_key, g_bsz;
static void mkpic(int w8, int rows, int keyed, unsigned long seed)
{
    long k, n; int b;
    g_w8 = w8; g_rows = rows; g_key = keyed ? 0x31 : 0xff;
    g_bsz = rows * w8 * 8 + (keyed ? 1 : 0);
    pic[0] = (unsigned char)g_bsz; pic[1] = (unsigned char)(g_bsz >> 8); pic[2] = 3; pic[3] = 0;
    pic[4] = (unsigned char)rows; pic[5] = 0; pic[6] = (unsigned char)w8; pic[7] = (unsigned char)(keyed ? 0x80 : 0x05);
    t_seed(seed);
    for (b = 0; b < 3; b++) {
        unsigned char *p = pic + 8 + (long)b * g_bsz;
        if (keyed) *p++ = 0x31;
        for (k = 0, n = (long)rows * w8 * 8; k < n; k++) { int v = (int)t_rand_n(9); p[k] = (unsigned char)(v == 8 ? 0xff : 0x30 + v); }
    }
}
static int spx(int b, int y, int x)
{
    unsigned char *p = pic + 8 + (long)b * g_bsz + (pic[7] & 0x80 ? 1 : 0);
    int wb = g_w8 * 2;
    return p[(long)(x & 3) * g_rows * wb + (long)y * wb + (x >> 2)];
}

static int w_r0, w_r1, w_c0, w_c1;                /* the clip window, inclusive */
static int clip[6], c_row, c_col;
static int mkclip(int row, int col)
{
    int ex, w = g_w8 * 8;
    clip[2] = g_rows; clip[0] = clip[1] = 0;
    ex = w_r0 - row; if (ex > 0) { clip[2] -= ex; clip[0] = ex * w; row = w_r0; }
    ex = row + clip[2] - 1 - w_r1; if (ex > 0) { clip[2] -= ex; clip[1] = ex * w; }
    clip[5] = w; clip[3] = clip[4] = 0;
    ex = w_c0 - col; if (ex > 0) { clip[5] -= ex; clip[3] = ex; col = w_c0; }
    ex = col + clip[5] - 1 - w_c1; if (ex > 0) { clip[5] -= ex; clip[4] = ex; }
    c_row = row; c_col = col;
    if (clip[2] == g_rows && clip[5] == w) return 2;
    return clip[2] > 0 && clip[5] > 0;
}

/* the model; kind 1: shaded by s */
static int g_kind, g_shade;
static long model(int pg, int b)
{
    int y, x, v, want, y0 = clip[0] / (g_w8 * 8), x0 = clip[3]; long bad = 0;
    for (y = 0; y < clip[2]; y++) for (x = 0; x < clip[5]; x++) {
        v = spx(b, y0 + y, x0 + x);
        want = v == g_key ? vh_pat_px(pg, c_row + y, c_col + x) : g_kind == 1 ? (v - g_shade) & 0xff : v;
        if (vh_px(pg, c_row + y, c_col + x) != want) bad++;
    }
    return bad;
}

static int g_cases, g_off;
static unsigned long g_scrc;
static void ccase(const char *id, int pg, int b, int row, int col)
{
    char ex[96]; unsigned long c; long m, inside; int r = mkclip(row, col);
    if (r == 0) { t_line("%s invisible (not drawn by the wrapper)", id); return; }
    clip_draw(b, c_row, c_col, clip, pic);
    g_scrc = clip_state(g_scrc);
    c = vh_scan(); m = model(pg, b);
    inside = (long)clip[2] * clip[5];
    sprintf(ex, "r=%d at=%d,%d rec=%d,%d,%d,%d,%d,%d model=%ld", r, c_row, c_col, clip[0], clip[1], clip[2], clip[3], clip[4], clip[5], m);
    vh_report(id, ex, c);
    g_cases++; if (m || vh_n > (unsigned long)inside) g_off++;
}

/* the cases of one group (sprite w8 x rows, keyed or not).  The game's windows are aligned: gfx_set_clip rounds
   the first column down to a multiple of 4 and the last up to 3 mod 4; the asm relies on it.  Group "al": window
   rows 50..149, columns 100..219; group "un": the windows the game never makes (first column 101..103, last
   column 220..222), where the original draws shifted pixels - recorded as they are. */
static void cgroup(const char *name, int w8, int rows, int keyed, unsigned long seed)
{
    char id[64]; int c0, l, w = w8 * 8, r;
    mkpic(w8, rows, keyed, seed);
    g_cases = g_off = 0; g_scrc = 0;
    w_r0 = 50; w_r1 = 149; w_c0 = 100; w_c1 = 219;
    sprintf(id, "%s.in", name); ccase(id, 0, 1, 60, 105);
    for (l = 1; l < w; l++) { sprintf(id, "%s.left%d", name, l); ccase(id, 0, 1, 70, 100 - l); }
    for (l = 1; l < w; l++) { sprintf(id, "%s.right%d", name, l); ccase(id, 0, 1, 80, 219 - w + 1 + l); }
    for (r = 1; r < rows; r++) {
        sprintf(id, "%s.top%d", name, r); ccase(id, 0, 2, 50 - r, 150 + r);
        sprintf(id, "%s.bottom%d", name, r); ccase(id, 0, 0, 149 - rows + 1 + r, 151 + r);
    }
    sprintf(id, "%s.corner.tl", name); ccase(id, 0, 1, 50 - 1, 100 - 3);
    sprintf(id, "%s.corner.tr", name); ccase(id, 0, 1, 50 - 1, 219 - w + 1 + 2);
    sprintf(id, "%s.corner.bl", name); ccase(id, 0, 1, 149 - rows + 2, 100 - 5);
    sprintf(id, "%s.corner.br", name); ccase(id, 0, 1, 149 - rows + 2, 219 - w + 1 + 6);
    sprintf(id, "%s.out.left", name); ccase(id, 0, 1, 70, 100 - w);
    sprintf(id, "%s.out.right", name); ccase(id, 0, 1, 70, 220);
    sprintf(id, "%s.out.top", name); ccase(id, 0, 1, 50 - rows, 120);
    sprintf(id, "%s.out.bottom", name); ccase(id, 0, 1, 150, 120);
    w_c0 = 104; w_c1 = 104 + w / 2 - 1;           /* a window narrower than the sprite: both sides cut */
    for (l = 1; l < w / 2; l += (w > 16 ? 3 : 1)) { sprintf(id, "%s.both%d", name, l); ccase(id, 0, 1, 90, 104 - l); }
    t_line("%s.al cases=%d differ-from-model=%d", name, g_cases, g_off);
    t_line("%s.al.state crc=%08lx", name, g_scrc);
    g_cases = g_off = 0; g_scrc = 0;
    for (c0 = 101; c0 < 104; c0++) {
        w_c0 = c0; w_c1 = c0 + 119;
        for (l = 1; l < w; l += (w > 16 ? 2 : 1)) { sprintf(id, "%s.un.left%d.c%d", name, l, c0); ccase(id, 0, 1, 70, c0 - l); }
        for (l = 1; l < w; l += (w > 16 ? 2 : 1)) { sprintf(id, "%s.un.right%d.c%d", name, l, c0 + 119); ccase(id, 0, 1, 80, c0 + 119 - w + 1 + l); }
    }
    w_c0 = 101; w_c1 = 220;
    sprintf(id, "%s.un.corner.tl", name); ccase(id, 0, 1, 50 - 1, 101 - 3);
    sprintf(id, "%s.un.corner.br", name); ccase(id, 0, 1, 149 - rows + 2, 220 - w + 1 + 6);
    t_line("%s.un cases=%d differ-from-model=%d", name, g_cases, g_off);
    t_line("%s.un.state crc=%08lx", name, g_scrc);
}

static void clip_main(int kind, int shade)
{
    g_kind = kind; g_shade = shade;
    setm(3); vh_fill(kind ? 6000 : 5000);
    cgroup("w1.k1", 1, 4, 1, 11);
    cgroup("w1.k0", 1, 4, 0, 12);
    cgroup("w2.k1", 2, 3, 1, 13);
    cgroup("w2.k0", 2, 3, 0, 14);
    cgroup("w5.k1", 5, 2, 1, 15);
    setm(1); vh_fill(kind ? 6001 : 5001);         /* 16 KB pages, draw page 3 */
    clip_page(3);
    { int save = g_cases; mkpic(3, 6, 1, 16); w_r0 = 0; w_r1 = 199; w_c0 = 0; w_c1 = 319; g_cases = 0; g_scrc = 0;
      ccase("m1.p3.bottom", 3, 0, 195, 50); ccase("m1.p3.left", 3, 0, 20, -5); ccase("m1.p3.right", 3, 0, 192, 300); g_cases = save;
      t_line("m1.p3.state crc=%08lx", g_scrc); }
    clip_page(0);
    setm(3);
}
#endif
