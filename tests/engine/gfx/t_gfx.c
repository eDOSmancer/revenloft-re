/* TWIN TEST (CODE.2 m390d0 / CODE.1 m164b0, all 29 pairs of twins.csv verified by reading both texts: same arms, same order).
   Class 3 unit test: the C side of the video module m390d0 (docs/REFACTOR.md 5.5, class 3 technique), from the
   unmodified object build/CODE2/cc/M390D0.OBJ.  Every callee below the module (the platform video routines pf_video_*,
   the idle hook, the resource lookup, the picture drawer of m3e340) is a driver-side fake that logs its arguments
   (tests/include/lg.h); the output of a case is the function's result, the module's changed data and the ordered log
   of the calls it made.  "Nothing else changed": the CRC of the module's data without the objects a function may write.
   Differences of CODE.1 (expected output identical apart from the lines marked here): the video state is the packed record g_vmode (VID macros
   below address both layouts by offset); mode 0xff calls pf_video_set_text_mode (faked, logs "text_mode()" like CODE.2's pf_video_set_text_mode);
   gfx_draw_image_clipped and gfx_draw_res_mono_clipped RETURN the clip result in CODE.1 (void in CODE.2): printed only for CODE.1 ("returns");
   gfx_draw_res_clip / strips / *_clipped mask interrupts around the depth changes (no observable effect here).
   Arms: every `if` of the module is taken both ways by the sweeps (clip window against positions and image sizes, null / non-null
   images and resources, depth 0..2 of the nesting stack, set_mode text / split / planar cases).
   Quirks found: gfx_put_block draws a zero-height block (h >= 0) where gfx_get_block does not (h > 0); gfx_set_mode with
   a clip window of rows/cols as found; gfx_draw_image_clip's result 2 means "unclipped" even when the image is 0 wide.
   covers: rng_seed_from_ticks gfx_set_mode gfx_set_draw_page gfx_set_show_page gfx_vline gfx_hline gfx_set_palette gfx_set_palette_range gfx_scroll_rows_a gfx_scroll_rows_b gfx_scroll_cols gfx_scroll_cols_back gfx_get_block gfx_put_block gfx_draw_image gfx_draw_image_mono gfx_draw_image_remap gfx_draw_image_clip gfx_draw_image_mono_clip gfx_set_clip gfx_get_clip gfx_draw_res gfx_draw_res_clip gfx_draw_res_strips gfx_draw_image_clipped gfx_draw_res_mono gfx_draw_res_mono_clipped gfx_draw_image_mono_clipped gfx_draw_res_remap */
/* branch-review: rng_seed_from_ticks CODE1 (4.S15)
 *   source: src/engine/gfx/draw.c at phase3; case ids of tests/expected/code1/gfx.txt
 *   if#1    !seed: taken seed (the seed 0 check: rand after equals srand(result)); not taken seed (1 .. 29521: returned as given)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: rng_seed_from_ticks CODE2 (4.S15)
 *   source: src/engine/gfx/draw.c at phase3; case ids of tests/expected/code2/gfx.txt
 *   if#1    s == 0: taken seed (the seed 0 check); not taken seed (1 .. 29521: returned as given)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: gfx_set_mode CODE1 (4.S15)
 *   source: src/engine/gfx/draw.c at phase3; case ids of tests/expected/code1/gfx.txt
 *   if#1    mode == VMODE_TEXT: taken mode (mode ff: text_mode(), mode byte ff, nothing else stored); not taken mode (13, 12, 01, 93)
 *   if#2    g_vmode_split_row < SPLIT_ROW_NONE: taken mode (split row 200: split_row(255) logged); not taken mode (split row 0xff)
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 */
/* branch-review: gfx_set_mode CODE2 (4.S15)
 *   source: src/engine/gfx/draw.c at phase3; case ids of tests/expected/code2/gfx.txt
 *   if#1    mode == 0xff: taken mode (mode ff: text_mode(), mode byte ff, nothing else stored); not taken mode (13, 12, 01, 93)
 *   if#2    g_gfx_split_row < 0xff: taken mode (split row 200: split_row(255) logged); not taken mode (split row 0xff)
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 */
/* branch-review: gfx_draw_image_clip CODE2 (4.S15)
 *   source: src/engine/gfx/draw.c at phase3; case ids of tests/expected/code2/gfx.txt (image_clip win*: crc of 400 positions per image size and window)
 *   if#1    img == 0: taken image_clip (null -> 0, no call); not taken image_clip win*
 *   if#2    excess > 0 (above row0): taken image_clip (w8 h32 at 0,15 / 15,15 in window 1: skip_start 640 / 160); not taken image_clip (at 70,15 / 99,15)
 *   if#3    excess > 0 (below row1): taken image_clip (at 99,15: skip_end 224); not taken image_clip (at 70,15)
 *   if#4    excess > 0 (left of col0): taken image_clip (at 0,15 .. 99,15: col_skip_start 5); not taken image_clip (at 0,99 .. 99,99)
 *   if#5    excess > 0 (right of col1): taken image_clip (at 0,99 .. 99,99: col_skip_end 71); not taken image_clip (at 0,15 .. 99,15)
 *   if#6    skip == clip[2] && img[6] * 8 == clip[5]: both image_clip win0 (results 2:...); rows differ image_clip (at 15,15 -> 1); columns differ image_clip (at 70,15 -> 1)
 *   if#7    clip[2] > 0 && clip[5] > 0: both image_clip (at 15,15 -> 1); rows <= 0 image_clip (at 0,15 -> 0: rows -12); columns <= 0 image_clip (at 70,99 -> 0: columns -39)
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 */
/* branch-review: gfx_draw_image_mono_clip CODE2 (4.S15)
 *   source: src/engine/gfx/draw.c at phase3; case ids of tests/expected/code2/gfx.txt (mono_clip win*: the sweep of image_clip with shade 0x9b)
 *   if#1    img: taken mono_clip win*; not taken mono_clip (null -> 0, no call)
 *   if#2    excess > 0 (above row0): taken mono_clip (w8 h32 at 0,15 / 15,15 in window 1); not taken mono_clip (at 70,15 / 99,15)
 *   if#3    excess > 0 (below row1): taken mono_clip (at 99,15: skip_end 224); not taken mono_clip (at 70,15)
 *   if#4    excess > 0 (left of col0): taken mono_clip (at 0,15 .. 99,15: col_skip_start 5); not taken mono_clip (at 0,99 .. 99,99)
 *   if#5    excess > 0 (right of col1): taken mono_clip (at 0,99 .. 99,99: col_skip_end 71); not taken mono_clip (at 0,15 .. 99,15)
 *   if#6    skip == clip->rows && img[6] * 8 == clip->cols: both mono_clip win0 (results 2:...); rows differ mono_clip (at 15,15 -> 1); columns differ mono_clip (at 70,15 -> 1)
 *   if#7    clip->rows > 0 && clip->cols > 0: both mono_clip (at 15,15 -> 1); rows <= 0 mono_clip (at 0,15 -> 0); columns <= 0 mono_clip (at 70,99 -> 0)
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "lg.h"
extern unsigned short rng_seed_from_ticks(unsigned short p);
extern void gfx_set_mode(int m), gfx_set_draw_page(unsigned char c), gfx_set_show_page(unsigned char c);
extern void gfx_vline(int x, int y, int h, unsigned char c), gfx_hline(int x, int y, int w, unsigned char c);
extern void gfx_set_palette(int a), gfx_set_palette_range(int first, int n, int pal);
extern void gfx_scroll_rows_a(int x), gfx_scroll_rows_b(int x), gfx_scroll_cols(int v), gfx_scroll_cols_back(int v);
extern void gfx_get_block(int c, int x, int y, int w, int h), gfx_put_block(int c, int x, int y, int w, int h);
extern void gfx_draw_image(int pg, int x, int y, int img), gfx_draw_image_mono(int pg, int x, int y, int img, unsigned char c);
extern void gfx_draw_image_remap(int pg, int x, int y, int img, int c);
extern int gfx_draw_image_clip(int pg, int x, int y, unsigned char *img, int *c);
extern int gfx_draw_image_mono_clip(int pg, int x, int y, unsigned char *img, unsigned char c, int *r);
extern void gfx_set_clip(int x0, int y0, int x1, int y1), gfx_get_clip(void *dst);
extern void gfx_draw_res(int pg, int x, int y, int id, int sub);
extern int gfx_draw_res_clip(int a, int b, int c, int d, int e);
extern void gfx_draw_res_strips(int a, int b, int c, int d);
#ifdef TEST_CODE1
#define CALLR r =
extern int gfx_draw_image_clipped(int a, int b, int c, unsigned char *d);       /* CODE.1 returns the clip result; CODE.2 returns nothing */
extern int gfx_draw_res_mono_clipped(int a, int b, int c, int d, int e, unsigned char g);
#else
#define CALLR
extern void gfx_draw_image_clipped(int a, int b, int c, unsigned char *d);
extern void gfx_draw_res_mono_clipped(int a, int b, int c, int d, int e, unsigned char g);
#endif
extern void gfx_draw_res_mono(int pg, int x, int y, int id, int sub, unsigned char c);
extern int gfx_draw_image_mono_clipped(int pg, int x, int y, unsigned char *img, unsigned char c);
extern void gfx_draw_res_remap(int pg, int x, int y, int id, int sub, int c);
/* the video state block: CODE.2 g_gfx_mode .. (scattered objects), CODE.1 VID_000323d4 (the packed record g_vmode); the layout is the same in
   both (twins.csv pairs the data of the block wrongly, so the block is addressed by its base and offsets): mode +0, msgbox rows +2, rows +3,
   cols +5, colours +7, planar +9, split row +0xb, draw page +0x11, show page +0x12, clip window row0 / row1 / col0 / col1 (ints) +0x19.. +0x25,
   last clipped rectangle (shorts) +0x2d .. +0x33 */
#ifdef TEST_CODE1
extern unsigned char VID_000323d4[];
#define VID VID_000323d4
#else
extern unsigned char g_gfx_mode[];
#define VID g_gfx_mode
#endif
#define VMODE (VID[0])
#define VDRAW (VID[0x11])
#define VSHOW (VID[0x12])
#define VROWS (*(short *)(VID + 3))
#define VCOLS (*(short *)(VID + 5))
#define VCOLOURS (*(short *)(VID + 7))
#define VPLANAR (*(short *)(VID + 9))
#define VSPLIT (*(short *)(VID + 0xb))
#define VCLIP ((int *)(VID + 0x19))
#define VLAST_ROW (*(short *)(VID + 0x2d))
#define VLAST_COL (*(short *)(VID + 0x2f))
#define VLAST_ROWS (*(short *)(VID + 0x31))
#define VLAST_COLS (*(short *)(VID + 0x33))
#ifdef TEST_CODE1
extern int DAT_0003246c;
#define CLIPDEPTH DAT_0003246c
extern int DAT_0003240c[24];                     /* the clip record stack (twins.csv pairs it with nothing) */
#define CLIPSTACK DAT_0003240c
#else
extern int g_clip_rec_depth;
#define CLIPDEPTH g_clip_rec_depth
extern int g_clip_rec_stack[24];                 /* 4 records of 24 bytes */
#define CLIPSTACK g_clip_rec_stack
#endif

/* images: header 4 bytes, u16 width at +4, byte height/8 at +6 */
static unsigned char imgs[4][16];
static int idx(const void *p) { int k; for (k = 0; k < 4; k++) if (p == imgs[k]) return k; return p ? 99 : -1; }
static int set_mode_ret, set_mode_poke = -1, res_ret = -1;

void sys_idle(void) { lg("idle", 0); }
int pf_boot_ticks(void) { return 0x1234; }     /* the BIOS tick counter through the platform (phase 4: rng_seed_from_ticks; the reference reads 0x46c itself); not logged, the seed 0 result is not compared */
int *res_get(int a, int b) { lg("res_get", 2, a, b); return res_ret < 0 ? 0 : (int *)imgs[res_ret]; }
void gfx_draw_picture_clip(int a, int b, int c) { lg("picture_clip", 4, a, b, idx((void *)c), CLIPDEPTH); }
int pf_video_set_mode(int m, unsigned char *mode) { lg("set_mode", 2, m, *mode); if (set_mode_poke >= 0) *mode = (unsigned char)set_mode_poke; return set_mode_ret; }
void pf_video_set_text_mode(void) { lg("text_mode", 0); }
#ifdef TEST_CODE1
void FUN_00019df4(void) { lg("text_mode", 0); }     /* CODE.1: pf_video_set_text_mode, its name of the text-mode routine (the fake above is the CODE.2 name) */
#endif
void pf_video_set_split_row(int r) { lg("split_row", 1, r); }
void pf_video_set_draw_page(int p) { lg("draw_page", 1, p); }
void pf_video_show_page(int p) { lg("show_page", 1, p); }
void pf_video_draw_line(int a, int b, int c, int d, int e) { lg("line", 5, a, b, c, d, e); }
void pf_video_set_palette(int a, int b, int c) { lg("palette", 3, a, b, c); }
void pf_video_scroll_rows(int a, int b) { lg("scroll_rows", 2, a, b); }
void pf_video_scroll_cols(int a) { lg("scroll_cols", 1, a); }
void pf_video_read_rect(int a, int b, int c, int d, int e) { lg("read_rect", 5, a, b, c, d, e); }
void pf_video_write_rect(int a, int b, int c, int d, int e) { lg("write_rect", 5, a, b, c, d, e); }
void pf_video_blit(int pg, int x, int y, unsigned char *img) { lg("blit", 4, pg, x, y, idx(img)); }
void pf_video_blit_shaded(int pg, int x, int y, unsigned char *img, int c) { lg("blit_shaded", 5, pg, x, y, idx(img), c & 0xff); }
void pf_video_blit_remap(int pg, int x, int y, unsigned char *img, int c) { lg("blit_remap", 5, pg, x, y, idx(img), c); }
void pf_video_blit_clip(int pg, int x, int y, int *c, unsigned char *img) { lg("blit_clip", 11, pg, x, y, c[0], c[1], c[2], c[3], c[4], c[5], idx(img), 0); }
void pf_video_blit_shaded_clip(int pg, int x, int y, int *r, unsigned char *img, int c) { lg("blit_shaded_clip", 11, pg, x, y, r[0], r[1], r[2], r[3], r[4], r[5], idx(img), c & 0xff); }

static unsigned char *dlo, *dhi;
static unsigned long snap(const t_span *ex, int n) { return t_crc_except(dlo, dhi, ex, n); }
static int bad;

/* run f() and check that nothing changed in the module's data but the spans in ex[0..n) */
static t_span ex[8]; static int nex; static unsigned long before;
static int nb;
static void begin(void) { nb++; before = snap(ex, nex); }
static void end(void) { if (snap(ex, nex) != before) { bad++; t_line("CHANGED outside the allowed set at check %d", nb); } }
static void spans(void) { nex = 0; }
static void span(void *p, unsigned n) { ex[nex].p = p; ex[nex].n = n; nex++; }

int main(void)
{
    int k, i, j, x, y, w, h, r, c[6], rec[8], n; unsigned long crc; unsigned s;
    t_stub_counting = 1;
    t_check("region m390d0.data known", t_region(V("m164b0.data", "m390d0.data"), &dlo, &dhi), 1);
    for (k = 0; k < 4; k++) { memset(imgs[k], 0xA0 + k, 16); }

    /* rng_seed_from_ticks: a given seed is returned and seeds rand; 0 takes the BIOS tick word (not compared) */
    for (s = 1; s < 70000UL; s = s * 3 + 7) {
        unsigned short v = rng_seed_from_ticks((unsigned short)s); int a, b;
        a = rand(); srand(v); b = rand();
        t_line("seed %u -> %u rand-matches-srand=%d", (unsigned short)s, v, a == b);
    }
    { unsigned short v = rng_seed_from_ticks(0); int a = rand(); srand(v); t_check("seed 0: rand after equals srand(result)", a == rand(), 1); }

    /* gfx_set_clip + gfx_get_clip: sweep; the stored window is read back */
    VROWS = 320; VCOLS = 200;
    { static const int v[] = { -5, 0, 1, 3, 4, 5, 100, 198, 199, 200, 319, 320, 400 }; crc = 0;
      for (i = 0; i < 13; i++) for (j = 0; j < 13; j++) {
        int a0 = v[i], b0 = v[j], a1 = v[(i * 5 + j * 3) % 13], b1 = v[(i * 7 + j) % 13];
        spans(); span(VCLIP, 16); begin(); gfx_set_clip(a0, b0, a1, b1); gfx_get_clip(rec); end();
        crc = t_crc(crc, rec, 16);
        if (i == j || i == 0 || j == 0) t_line("clip %d %d %d %d -> %d %d %d %d", a0, b0, a1, b1, rec[0], rec[1], rec[2], rec[3]); }
      t_line("clip sweep crc=%08lx", crc); }
    VROWS = 100; VCOLS = 50; gfx_set_clip(-1, -1, 500, 500); gfx_get_clip(rec);
    t_line("clip to a 100x50 screen -> %d %d %d %d (order of the record: row0 row1 col0 col1)", rec[0], rec[1], rec[2], rec[3]);
    VROWS = 320; VCOLS = 200;

    /* page and line / palette / scroll wrappers */
    for (i = 0; i < 3; i++) { int p = i * 100 + 1; lg_reset(); spans(); span(&VDRAW, 1); begin(); gfx_set_draw_page((unsigned char)p); end();
        t_line("draw_page %d -> page=%d", p & 0xff, VDRAW); lg_dump("  draw_page"); }
    for (i = 0; i < 3; i++) { int p = i * 100 + 1; lg_reset(); spans(); span(&VSHOW, 1); begin(); gfx_set_show_page((unsigned char)p); end();
        t_line("show_page %d -> page=%d", p & 0xff, VSHOW); lg_dump("  show_page"); }
    { static const int v[] = { -3, 0, 1, 7, 319 }; static const int ww[] = { -2, 0, 1, 2, 300 };
      for (i = 0; i < 5; i++) { spans(); begin();
        gfx_vline(v[i], 10 + i, ww[i], (unsigned char)(0x80 + i)); lg_dump("vline"); gfx_hline(v[i], 10 + i, ww[i], (unsigned char)(0x80 + i)); lg_dump("hline");
        gfx_set_palette(i * 1000); lg_dump("palette"); gfx_set_palette_range(v[i], ww[i], i + 77); lg_dump("palette_range");
        gfx_scroll_rows_a(v[i]); lg_dump("scroll_rows_a"); gfx_scroll_rows_b(v[i]); lg_dump("scroll_rows_b");
        gfx_scroll_cols(v[i]); lg_dump("scroll_cols"); gfx_scroll_cols_back(v[i]); lg_dump("scroll_cols_back"); end(); } }

    /* gfx_set_mode: the 0xff text mode, and modes with / without the split row, planar bit, scripted mode byte */
    { static const int modes[] = { 0xff, 0x13, 0x12, 0x01, 0x93 };
      for (i = 0; i < 5; i++) for (j = 0; j < 4; j++) {
        int r0 = (j & 1) ? 4 : 0; set_mode_ret = r0 | ((j & 2) ? 0x40 : 0x01); set_mode_poke = (j & 2) ? 0x55 : -1;
        VROWS = 640; VCOLS = 480; VSPLIT = (j & 2) ? 0xff : 200; VMODE = 0x22; VCOLOURS = 0; VPLANAR = 9;
        VSHOW = VDRAW = 7; CLIPDEPTH = 0; lg_reset();
        spans(); span(&VMODE, 1); span(&VCOLOURS, 2); span(&VPLANAR, 2); span(&VSHOW, 1); span(&VDRAW, 1);
        span(VCLIP, 16); begin(); gfx_set_mode(modes[i]); end();
        gfx_get_clip(rec);
        t_line("mode %02x ret=%02x: mode=%02x colours=%d planar=%d draw=%d show=%d clip=%d,%d,%d,%d", modes[i], set_mode_ret & 0xff, VMODE, VCOLOURS, VPLANAR,
               VDRAW, VSHOW, rec[0], rec[1], rec[2], rec[3]);
        lg_dump("  mode"); } set_mode_poke = -1; }
    VROWS = 320; VCOLS = 200; gfx_set_clip(0, 0, 319, 199);

    /* gfx_get_block / gfx_put_block: clipping of the rectangle to the screen 320 x 200 */
    { static const int p[] = { -50, -1, 0, 1, 100, 310, 319, 320, 330 }; static const int sz[] = { -3, 0, 1, 10, 50, 400 };
      unsigned long cg = 0, cp = 0;
      for (i = 0; i < 9; i++) for (j = 0; j < 9; j++) for (k = 0; k < 6; k++) { w = sz[k]; h = sz[(k + i) % 6];
        lg_reset(); spans(); begin(); gfx_get_block(3, p[i], p[j], w, h); end(); for (n = 0; n < lg_n; n++) cg = t_crc(cg, lg_text[n], strlen(lg_text[n]));
        if (lg_n) cg = t_crc_long(cg, 1);
        if (k == 2 || i == j) { char buf[80]; strcpy(buf, lg_n ? lg_text[0] : "none"); t_line("get_block %d %d %d %d -> %s", p[i], p[j], w, h, buf); }
        lg_reset(); begin(); gfx_put_block(4, p[i], p[j], w, h); end(); for (n = 0; n < lg_n; n++) cp = t_crc(cp, lg_text[n], strlen(lg_text[n]));
        if (lg_n) cp = t_crc_long(cp, 1);
        if (k == 2 || i == j) { char buf[80]; strcpy(buf, lg_n ? lg_text[0] : "none"); t_line("put_block %d %d %d %d -> %s", p[i], p[j], w, h, buf); } }
      t_line("block sweep crc get=%08lx put=%08lx", cg, cp); lg_reset(); }
    gfx_put_block(1, 5, 5, 4, 0); lg_dump("put_block zero height");
    gfx_get_block(1, 5, 5, 4, 0); lg_dump("get_block zero height");

    /* image draws with a page: zero image does nothing, otherwise draw + idle */
    for (i = 0; i < 2; i++) { gfx_draw_image(1, 2, 3, i * 4); lg_dump("draw_image"); gfx_draw_image_mono(1, 2, 3, i * 4, 0x1ff); lg_dump("draw_image_mono");
        gfx_draw_image_remap(1, 2, 3, i * 4, 77); lg_dump("draw_image_remap"); }
    /* the same through the resource lookup */
    for (i = -1; i < 3; i += 2) { res_ret = i;
        gfx_draw_res(1, 2, 3, 4, 5); lg_dump("draw_res"); gfx_draw_res_mono(1, 2, 3, 4, 5, 0x1c3); lg_dump("draw_res_mono");
        gfx_draw_res_remap(1, 2, 3, 4, 5, 66); lg_dump("draw_res_remap"); gfx_draw_res_strips(7, 8, 4, 5); lg_dump("draw_res_strips");
        CLIPDEPTH = 1; r = gfx_draw_res_clip(1, 2, 3, 4, 5); lg_dump("draw_res_clip"); t_line("  -> %d depth=%d", r, CLIPDEPTH); CLIPDEPTH = 0; }

    /* clipped draws: image header width (u16 at +4) and height byte (+6, times 8) swept against two clip windows */
    { static const int win[2][4] = { { 0, 0, 319, 199 }, { 20, 21, 99, 58 } };
      static const int iw[] = { 1, 8, 30 }, ih[] = { 1, 4 };
      static const int pos[] = { -50, -30, -29, -8, -1, 0, 5, 15, 20, 21, 24, 60, 70, 95, 99, 100, 120, 300, 319, 330 };
      for (k = 0; k < 2; k++) { gfx_set_clip(win[k][0], win[k][1], win[k][2], win[k][3]); gfx_get_clip(rec);
        t_line("window %d: %d %d %d %d", k, rec[0], rec[1], rec[2], rec[3]);
        for (i = 0; i < 3; i++) for (j = 0; j < 2; j++) { int kind; unsigned long cc[2]; int cnt[2][3];
          memset(imgs[0], 0, 16); *(unsigned short *)(imgs[0] + 4) = (unsigned short)iw[i]; imgs[0][6] = (unsigned char)ih[j];
          for (kind = 0; kind < 2; kind++) { cc[kind] = 0; memset(cnt[kind], 0, sizeof cnt[kind]); }
          for (x = 0; x < 20; x++) for (y = 0; y < 20; y++) {
            for (kind = 0; kind < 2; kind++) {
                int cr[6]; unsigned long v = 0;
                for (n = 0; n < 6; n++) cr[n] = 0x7777; lg_reset(); spans(); span(&VLAST_ROW, 2); span(&VLAST_COL, 2); span(&VLAST_ROWS, 2); span(&VLAST_COLS, 2);
                begin();
                r = kind ? gfx_draw_image_mono_clip(2, pos[x], pos[y], imgs[0], 0x9b, cr) : gfx_draw_image_clip(2, pos[x], pos[y], imgs[0], cr);
                end();
                for (n = 0; n < 6; n++) v = t_crc_long(v, cr[n]);
                v = t_crc_long(v, r); v = t_crc_long(v, VLAST_ROW); v = t_crc_long(v, VLAST_COL); v = t_crc_long(v, VLAST_ROWS); v = t_crc_long(v, VLAST_COLS);
                for (n = 0; n < lg_n; n++) v = t_crc(v, lg_text[n], strlen(lg_text[n]));
                cc[kind] = t_crc_long(cc[kind], (long)v); cnt[kind][r]++;
                if (k == 1 && i == 1 && j == 1 && (x == 5 || x == 7 || x == 12 || x == 14) && (y == 7 || y == 14)) {
                    t_line("%s w%d h%d at %d,%d -> %d rec=%d,%d,%d,%d,%d,%d last=%d,%d,%d,%d", kind ? "mono_clip" : "image_clip", iw[i], ih[j] * 8, pos[x], pos[y], r,
                           cr[0], cr[1], cr[2], cr[3], cr[4], cr[5], VLAST_ROW, VLAST_COL, VLAST_ROWS, VLAST_COLS);
                    lg_dump("  log"); } } }
          for (kind = 0; kind < 2; kind++) t_line("%s win%d w%d h%d: crc=%08lx results 0:%d 1:%d 2:%d", kind ? "mono_clip" : "image_clip", k, iw[i], ih[j] * 8, cc[kind], cnt[kind][0], cnt[kind][1], cnt[kind][2]); }
      }
      /* null image */
      r = gfx_draw_image_clip(1, 2, 3, 0, c); t_line("image_clip null -> %d", r); lg_dump("  log");
      r = gfx_draw_image_mono_clip(1, 2, 3, 0, 4, c); t_line("mono_clip null -> %d", r); lg_dump("  log");
      /* the nesting-stack wrappers */
      gfx_set_clip(10, 8, 200, 150); memset(imgs[1], 0, 16); *(unsigned short *)(imgs[1] + 4) = 30; imgs[1][6] = 2; memset(CLIPSTACK, 0x66, 4 * 24);
      for (k = 0; k < 3; k++) { CLIPDEPTH = k; res_ret = 1;
        spans(); span(&VLAST_ROW, 2); span(&VLAST_COL, 2); span(&VLAST_ROWS, 2); span(&VLAST_COLS, 2); span(&CLIPDEPTH, 4);
        span(CLIPSTACK, 96); begin();
        r = gfx_draw_res_clip(1, 5, 6, 11, 12); end(); lg_dump("draw_res_clip");
        t_line("  res_clip depth0=%d -> %d depth=%d rec=%d,%d,%d,%d,%d,%d", k, r, CLIPDEPTH, CLIPSTACK[k * 6], CLIPSTACK[k * 6 + 1], CLIPSTACK[k * 6 + 2], CLIPSTACK[k * 6 + 3], CLIPSTACK[k * 6 + 4], CLIPSTACK[k * 6 + 5]);
        begin(); CALLR gfx_draw_image_clipped(1, 5, 6, imgs[1]); end(); lg_dump("draw_image_clipped");
#ifdef TEST_CODE1
        t_line("  image_clipped returns %d", r);
#endif
        t_line("  image_clipped depth=%d rec=%d,%d,%d,%d,%d,%d", CLIPDEPTH, CLIPSTACK[k * 6], CLIPSTACK[k * 6 + 1], CLIPSTACK[k * 6 + 2], CLIPSTACK[k * 6 + 3], CLIPSTACK[k * 6 + 4], CLIPSTACK[k * 6 + 5]);
        begin(); CALLR gfx_draw_res_mono_clipped(1, 5, 6, 11, 12, 0x2d); end(); lg_dump("draw_res_mono_clipped");
#ifdef TEST_CODE1
        t_line("  res_mono_clipped returns %d", r);
#endif
        t_line("  res_mono_clipped depth=%d rec=%d,%d,%d,%d,%d,%d", CLIPDEPTH, CLIPSTACK[k * 6], CLIPSTACK[k * 6 + 1], CLIPSTACK[k * 6 + 2], CLIPSTACK[k * 6 + 3], CLIPSTACK[k * 6 + 4], CLIPSTACK[k * 6 + 5]);
        begin(); r = gfx_draw_image_mono_clipped(1, 5, 6, imgs[1], 0x2d); end(); lg_dump("draw_image_mono_clipped"); t_line("  -> %d depth=%d", r, CLIPDEPTH);
        res_ret = 2; begin(); gfx_draw_res_strips(7, 8, 4, 5); end(); lg_dump("draw_res_strips");
        res_ret = -1; begin(); r = gfx_draw_res_clip(1, 5, 6, 11, 12); end(); lg_dump("draw_res_clip (no resource)"); t_line("  -> %d depth=%d", r, CLIPDEPTH); }
      CLIPDEPTH = 0;
    }
    t_check("nothing else changed (property failures)", bad, 0);
    return t_done();
}
