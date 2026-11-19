/* TWIN TEST: mode X module a39922 (CODE.1 a19ca0; identical code bytes), part 3 of 4: the unclipped sprite blits
   pf_video_blit, pf_video_blit_shaded, pf_video_blit_remap.  Observation as in t_vga1.c (tests/include/vgahw.h:
   CRC of all 256 KB of video memory, changed pixel count, first / last changed pixel as page:row,column).
   Picture layout (as the callers build it): u16 +0 block size (bytes of one sprite, + 1 with a key), u16 +2 block
   count, u16 +4 rows, u8 +6 width / 8, u8 +7 flags (bit 7: the block starts with a key colour byte), blocks from
   +8; a block holds 4 planes one after the other, each rows x (2 * width/8) bytes: pixel x of row y is byte
   (x & 3) * rows * w/4 + y * w/4 + x / 4 (w = width in pixels).  Sprite n is block n.  Pixels are drawn at
   (row + y, col + x) of the draw page: plane (col + x) & 3, byte (col + x) / 4 - no clipping at all.
   Each blit case also checks a model of that placement: model=<pixels that differ from the model inside the
   sprite's rectangle> (property: 0 for every case that stays inside the page).

   Arms (CODE.2 addresses; CODE.1 = - 0x1fc90):
   pf_video_blit (n, row, col, pic): flag clear: per plane rows x rep movsw of width/8 words [blit.*.k0];
       flag set: the key byte, then byte by byte skipping pixels equal to the key, (2 * width/8) & 0xff bytes per
       row [blit.*.k1]; the plane mask 0x11 << (col & 3) rotated per plane, destination + 1 when it wraps
       [all phases p0..p3]; sprite index n selects the block [blit.n*]; an unkeyed sprite draws 0xff pixels
       [blit.ff*]; right / bottom edge: bytes continue on the next row / page [blit.edge*]; draw page 1 and the
       16 KB pages [blit.page1, blit.m1*].  Not reached: rows 0 or width 0 (loops of 2^32 / 2^16), width/8 >= 128
       with a key (the byte count wraps).
   pf_video_blit_shaded (..., shade): the same with lodsb / sub al, shade / stosb (shade patched into both
       loops; unkeyed loop counts 2 * width/8 bytes); keyed: the key compare is on the pixel before the
       subtraction [shade.*]; shade 0 gives the plain blit [property same0].
   pf_video_blit_remap (..., table): every pixel through the 256-byte table (address patched into both loops);
       keyed: key compare before the translation [remap.*]; the identity table gives the plain blit [property].
*/
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "vgahw.h"

/* covers: pf_video_blit pf_video_blit_shaded pf_video_blit_remap */
extern int pf_video_set_mode(int mode, unsigned char *info);
extern void pf_video_set_draw_page(int page);
extern void pf_video_blit(int n, int row, int col, unsigned char *pic);
extern void pf_video_blit_shaded(int n, int row, int col, unsigned char *pic, int shade);
extern void pf_video_blit_remap(int n, int row, int col, unsigned char *pic, unsigned char *table);

static unsigned char info[8];
static void setm(int m) { pf_video_set_mode(m, info); vh_psz = (m & 0x7f) == 3 ? 0x8000L : 0x4000L; }

static unsigned char pic[8 + 3 * (400 * 320 / 8 + 1)];
static unsigned char tab[256];
static int g_w8, g_rows, g_key, g_bsz;

/* a picture of 3 sprites, rows x (w8 * 8), keyed or not; pixels from a small alphabet (the key among them) plus 0xff */
static void mkpic(int w8, int rows, int keyed, unsigned long seed)
{
    long k, n; int b;
    g_w8 = w8; g_rows = rows; g_key = keyed ? 0x31 : -1;
    g_bsz = rows * w8 * 8 + (keyed ? 1 : 0);
    pic[0] = (unsigned char)g_bsz; pic[1] = (unsigned char)(g_bsz >> 8); pic[2] = 3; pic[3] = 0;
    pic[4] = (unsigned char)rows; pic[5] = (unsigned char)(rows >> 8); pic[6] = (unsigned char)w8; pic[7] = (unsigned char)(keyed ? 0x80 : 0x05);
    t_seed(seed);
    for (b = 0; b < 3; b++) {
        unsigned char *p = pic + 8 + (long)b * g_bsz;
        if (keyed) *p++ = 0x31;
        for (k = 0, n = (long)rows * w8 * 8; k < n; k++) { int v = (int)t_rand_n(9); p[k] = (unsigned char)(v == 8 ? 0xff : 0x30 + v); }
    }
}
/* pixel x of row y of sprite b */
static int spx(int b, int y, int x)
{
    unsigned char *p = pic + 8 + (long)b * g_bsz + (g_key >= 0 ? 1 : 0);
    int wb = g_w8 * 2;
    return p[(long)(x & 3) * g_rows * wb + (long)y * wb + (x >> 2)];
}
/* kind 0 plain, 1 shaded by s, 2 remapped through tab */
static long model(int pg, int b, int row, int col, int kind, int s)
{
    int y, x, v, want; long bad = 0;
    for (y = 0; y < g_rows; y++) for (x = 0; x < g_w8 * 8; x++) {
        v = spx(b, y, x);
        if (v == g_key) want = vh_pat_px(pg, row + y, col + x);
        else want = kind == 1 ? (v - s) & 0xff : kind == 2 ? tab[v] : v;
        if (vh_px(pg, row + y, col + x) != want) bad++;
    }
    return bad;
}

static unsigned long one(const char *id, int kind, int s, int pg, int b, int row, int col, int check)
{
    char ex[32]; unsigned long c;
    if (kind == 0) pf_video_blit(b, row, col, pic);
    else if (kind == 1) pf_video_blit_shaded(b, row, col, pic, s);
    else pf_video_blit_remap(b, row, col, pic, tab);
    c = vh_scan();
    ex[0] = 0;
    if (check) { long m = model(pg, b, row, col, kind, s); sprintf(ex, "model=%ld", m); t_prop("sprite placement as modelled", m == 0); }
    if (id) vh_report(id, ex, c); else vh_restore();      /* id 0: a comparison run, not printed */
    return c;
}

static void mktab(int k)
{
    int i;
    t_seed(900 + k);
    for (i = 0; i < 256; i++) tab[i] = (unsigned char)(k == 0 ? i : k == 1 ? 255 - i : t_rand_n(256));
}

int main(void)
{
    static const int w8s[] = { 1, 2, 3, 4, 5, 9, 40 }, rws[] = { 1, 3, 7 }, shades[] = { 0, 1, 0x10, 0xff };
    char id[64]; int w, r, ph, k, s, t; unsigned long c0, c1;
    t_stub_counting = 1;
    setm(3); vh_fill(4000);
    t_line("== blit");
    for (w = 0; w < 7; w++) for (r = 0; r < 3; r++) for (k = 0; k < 2; k++) for (ph = 0; ph < 4; ph++) {
        if (w8s[w] == 40 && ph) continue;
        mkpic(w8s[w], rws[r], k, 100 + w * 10 + r * 2 + k);
        sprintf(id, "blit.w%d.r%d.k%d.p%d", w8s[w], rws[r], k, ph);
        one(id, 0, 0, 0, 1, 20, w8s[w] == 40 ? 0 : 100 + ph, 1);
    }
    for (k = 0; k < 2; k++) for (t = 0; t < 3; t++) {
        mkpic(2, 3, k, 300 + k); sprintf(id, "blit.n%d.k%d", t, k); one(id, 0, 0, 0, t, 40, 41, 1);
    }
    mkpic(1, 4, 0, 310); sprintf(id, "blit.ff.k0"); one(id, 0, 0, 0, 0, 60, 60, 1);
    mkpic(3, 5, 1, 311); one("blit.edge.right.k1", 0, 0, 0, 0, 70, 310, 0);
    mkpic(3, 5, 0, 312); one("blit.edge.right.k0", 0, 0, 0, 0, 70, 311, 0);
    mkpic(2, 9, 1, 313); one("blit.edge.bottom.k1", 0, 0, 0, 0, 396, 50, 0);
    mkpic(2, 9, 0, 314); one("blit.edge.bottom.k0", 0, 0, 0, 0, 397, 51, 0);
    pf_video_set_draw_page(1); mkpic(2, 3, 1, 315); one("blit.page1", 0, 0, 1, 0, 5, 6, 1); pf_video_set_draw_page(0);
    t_line("== shade");
    for (w = 0; w < 3; w += 2) for (k = 0; k < 2; k++) for (ph = 0; ph < 4; ph++) for (s = 0; s < 4; s++) {
        mkpic(w8s[w], 3, k, 500 + w * 10 + k);
        sprintf(id, "shade.w%d.k%d.p%d.s%x", w8s[w], k, ph, shades[s]);
        c1 = one(id, 1, shades[s], 0, 2, 30, 200 + ph, 1);
        if (s == 0) { c0 = one(0, 0, 0, 0, 2, 30, 200 + ph, 0); t_prop("shade 0 = plain blit", c0 == c1); }
    }
    mkpic(40, 2, 0, 520); one("shade.w40.k0", 1, 3, 0, 0, 100, 0, 1);
    mkpic(40, 2, 1, 521); one("shade.w40.k1", 1, 3, 0, 1, 100, 0, 1);
    mkpic(3, 5, 1, 522); one("shade.edge.right", 1, 2, 0, 0, 70, 309, 0);
    t_line("== remap");
    for (t = 0; t < 3; t++) for (w = 0; w < 3; w += 2) for (k = 0; k < 2; k++) for (ph = 0; ph < 4; ph++) {
        mktab(t); mkpic(w8s[w], 3, k, 600 + w * 10 + k);
        sprintf(id, "remap.t%d.w%d.k%d.p%d", t, w8s[w], k, ph);
        c1 = one(id, 2, 0, 0, 1, 33, 250 + ph, 1);
        if (t == 0) { c0 = one(0, 0, 0, 0, 1, 33, 250 + ph, 0); t_prop("identity remap = plain blit", c0 == c1); }
    }
    mktab(1); mkpic(40, 2, 1, 620); one("remap.w40.k1", 2, 0, 0, 0, 120, 0, 1);
    mktab(2); mkpic(3, 5, 0, 621); one("remap.edge.bottom", 2, 0, 0, 0, 398, 5, 0);
    t_line("== m1");
    setm(1); vh_fill(4001);
    pf_video_set_draw_page(3);
    mkpic(5, 7, 1, 700); one("blit.m1.p3", 0, 0, 3, 0, 190, 33, 1);
    mkpic(5, 7, 0, 701); one("blit.m1.p3.edge", 0, 0, 3, 0, 196, 33, 0);
    mkpic(2, 3, 1, 702); one("shade.m1.p3", 1, 0x20, 3, 0, 10, 10, 1);
    mktab(2); mkpic(2, 3, 0, 703); one("remap.m1.p3", 2, 0, 3, 0, 11, 13, 1);
    pf_video_set_draw_page(0);
    setm(3);
    t_line("stubs hit total=%d", t_stub_report());
    return t_done();
}
