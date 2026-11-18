#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "c1res.h"
/* Graphics front end over the platform video routines (the CODE.1 copy of the module that CODE.2 has too): video
   mode, draw / show page, palette, lines, screen blocks, clipping window and clipped sprite drawing.
   Coordinates are (row, col): the first coordinate runs along the 200 line axis (400 in the double-height mode),
   the second along the 320 pixel axis; the clip window is kept in the video state record g_vmode (vmode.h).
   Entry points: gfx_set_mode, gfx_set_draw_page, gfx_set_show_page, gfx_set_clip, gfx_draw_image_clip,
   gfx_draw_res and the gfx_draw_res_* family; rng_seed_from_ticks (seeds rand from the BIOS clock). */
#include "vmode.h"
/* Views of the members of g_vmode (the object itself is the record). The database names say cols / rows / left /
   right / top / bottom; in this program they are: g_vmode_cols = extent of the first (row) coordinate (200 or 400),
   g_vmode_rows = extent of the second (column, 320) coordinate, clip_left / clip_right = first / last row of the
   clip window, clip_top / clip_bottom = first / last column of it. */
#define g_vmode_mode (g_vmode.mode)
#define g_vmode_cols (g_vmode.cols)
#define g_vmode_rows (g_vmode.rows)
#define g_vmode_fdb (g_vmode.unk_db)   /* number of colours (256) */
#define g_vmode_fdd (g_vmode.unk_dd)   /* 1 when the mode is planar (unchained) */
#define g_vmode_fdf (g_vmode.unk_df)   /* split row (0xff: none) */
#define g_vmode_draw_page (g_vmode.draw_page)
#define g_vmode_show_page (g_vmode.show_page)
#define g_vmode_clip_left (g_vmode.clip_left)
#define g_vmode_clip_right (g_vmode.clip_right)
#define g_vmode_clip_top (g_vmode.clip_top)
#define g_vmode_clip_bottom (g_vmode.clip_bottom)
#define g_vmode_last_rect (g_vmode.last_x)     /* rectangle that the last clipped draw covered: row, */
#define g_vmode_last_rect_y (g_vmode.last_y)   /* column, */
#define g_vmode_last_rect_w (g_vmode.last_w)   /* rows, */
#define g_vmode_last_rect_h (g_vmode.last_h)   /* columns */
#define VMODE_TEXT 0xff        /* mode number / state value: text mode */
#define SPLIT_ROW_NONE 0xff    /* no split screen */
#define PALETTE_COLOURS 0x100
#define PALETTE_BYTES 0x300    /* 256 entries of 6-bit R, G, B */
#define CLIP_RECT_BYTES 0x10   /* the four ints of the clip window */

/* Header of a picture or sprite as the clip routines read it: +4 rows (16 bit), +6 columns / 8. */
struct IMAGE_HEADER { int unk_0; unsigned short rows; unsigned char cols_div8; };
/* Clip record filled by the clipped draw functions: data offsets to skip at the start and at the end of the
   sprite, visible rows, columns skipped at the start and at the end, visible columns. */
struct CLIP_INFO { int skip_start, skip_end, rows, col_skip_start, col_skip_end, cols; };

/* Seed the C random generator with `seed`, or with the low word of the BIOS tick counter (at 0x46c) when `seed` is
   0; returns the seed used. */
void srand(unsigned);
unsigned short rng_seed_from_ticks(unsigned short seed) { if (!seed) seed = *(unsigned short *)0x46c; srand(seed); return seed; }

/* Set video mode `mode` (0xff restores the text mode): records the mode, colour count (256) and whether the mode
   is planar (unchained), clears the split row, selects page 0 for drawing and showing and opens the full-screen
   clip window. */
extern void vga_restore_text_mode(void), pf_video_set_split_row(int), gfx_set_draw_page(int), gfx_set_show_page(int), gfx_set_clip(int, int, int, int); extern unsigned char pf_video_set_mode(int, unsigned char *);
void gfx_set_mode(int mode)
{
    unsigned char mode_flags;
    if (mode == VMODE_TEXT) {
        vga_restore_text_mode();
        g_vmode_mode = VMODE_TEXT;
        return;
    }
    mode_flags = pf_video_set_mode((unsigned char)mode, &g_vmode_mode);
    g_vmode_fdb = PALETTE_COLOURS;
    g_vmode_fdd = (mode_flags & 4) != 0;
    if (g_vmode_fdf < SPLIT_ROW_NONE) pf_video_set_split_row(SPLIT_ROW_NONE);
    g_vmode_show_page = 0;   /* STANDIN: the page stores are repeated by the two calls below, as in the original */
    g_vmode_draw_page = 0;
    gfx_set_draw_page(0);
    gfx_set_show_page(0);
    gfx_set_clip(0, 0, g_vmode_cols - 1, g_vmode_rows - 1);
    g_vmode_mode = mode & 0x7f;
}

/* Select the page that drawing goes to (0 or 1) and remember it. */
void gfx_set_draw_page(unsigned char page) { pf_video_set_draw_page(page); g_vmode_draw_page = page; }

/* Select the page that is displayed (0 or 1) and remember it. */
void gfx_set_show_page(unsigned char page) { pf_video_show_page(page); g_vmode_show_page = page; }

/* Draw a line of `length` pixels in colour `colour` starting at (row, col) and running along the column axis. */
void gfx_vline(int row, int col, int length, unsigned char colour) { pf_video_draw_line(row, col, row, col + length - 1, colour); }

/* Draw a line of `length` pixels in colour `colour` starting at (row, col) and running along the row axis; nothing
   when `length` is 0. */
void gfx_hline(int row, int col, int length, unsigned char colour) { if (length) pf_video_draw_line(row, col, row + length - 1, col, colour); }

/* Load all 256 palette entries (0x300 bytes of 6-bit RGB) from `palette`. */
extern void pf_video_set_palette(void *, int, int);
void gfx_set_palette(void *palette) { pf_video_set_palette(palette, 0, PALETTE_BYTES); }

/* Load `count` palette entries (3 bytes each) from `palette` starting at colour `first`. */
void gfx_set_palette_range(int first, int count, int palette) { pf_video_set_palette((void *)palette, first, count * 2 + count); }

/* Scroll the screen contents by `offset` rows (variant a). */
void gfx_scroll_rows_a(int offset) { pf_video_scroll_rows(g_vmode_cols - offset, offset); }

/* Scroll the screen contents by `offset` rows the other way (variant b). */
void gfx_scroll_rows_b(int offset) { pf_video_scroll_rows(g_vmode_cols - offset, offset - g_vmode_cols); }

/* Scroll the screen sideways by `pixels`. */
void gfx_scroll_cols(int pixels) { pf_video_scroll_cols(pixels); }

/* Scroll the screen sideways by -`pixels`. */
void gfx_scroll_cols_back(int pixels) { pf_video_scroll_cols(-pixels); }

/* Copy the screen rectangle at (row, col) of `rows` x `cols` pixels, clipped to the screen, into `buffer`. */
void gfx_get_block(int buffer, int row, int col, int rows, int cols)
{
    if (row < 0) { rows += row; row = 0; }
    if (col < 0) { cols += col; col = 0; }
    if (row + rows > g_vmode_cols) rows = g_vmode_cols - row;
    if (col + cols > g_vmode_rows) cols = g_vmode_rows - col;
    if (rows > 0 && cols > 0) pf_video_read_rect(buffer, row, col, rows, cols);
}

/* Copy `buffer` back to the screen rectangle at (row, col) of `rows` x `cols` pixels, clipped to the screen (the
   inverse of gfx_get_block).
   NOTE (original behaviour): the test is `cols >= 0` here but `cols > 0` in gfx_get_block. */
void gfx_put_block(int buffer, int row, int col, int rows, int cols)
{
    if (row < 0) { rows += row; row = 0; }
    if (col < 0) { cols += col; col = 0; }
    if (row + rows > g_vmode_cols) rows = g_vmode_cols - row;
    if (col + cols > g_vmode_rows) cols = g_vmode_rows - col;
    if (rows > 0 && cols >= 0) pf_video_write_rect(buffer, row, col, rows, cols);
}

/* Draw sprite number `sprite_no` of picture `img` at (row, col) on the draw page; nothing when `img` is 0. */
void gfx_draw_image(int sprite_no, int row, int col, int img) { if (img) { pf_video_blit(sprite_no, row, col, (void *)img); sys_idle(); } }

/* Like gfx_draw_image, but draws the sprite shaded by `shade` palette steps (see pf_video_blit_shaded). */
extern void pf_video_blit_shaded(int, int, int, unsigned char *, int);
void gfx_draw_image_mono(int sprite_no, int row, int col, int img, unsigned char shade) { if (img) { pf_video_blit_shaded(sprite_no, row, col, (unsigned char *)img, shade); sys_idle(); } }

/* Like gfx_draw_image, but every colour goes through the colour remap table `remap`. */
void gfx_draw_image_remap(int sprite_no, int row, int col, int img, int remap) { if (img) { pf_video_blit_remap(sprite_no, row, col, (void *)img, remap); sys_idle(); } }

/* Clip sprite `img` (header: +4 rows as a 16-bit word, +6 columns / 8) placed at (row, col) against the clip window.
   Fills the clip record `clip`, remembers the visible rectangle in g_vmode_last_rect*, and draws: returns 2 when
   drawn unclipped, 1 when drawn clipped, 0 when nothing is visible (also for a null image). */
extern void pf_video_blit_clip(int, int, int, struct CLIP_INFO *, struct IMAGE_HEADER *);

int gfx_draw_image_clip(int sprite_no, int row, int col, struct IMAGE_HEADER *img, struct CLIP_INFO *clip)
{
    int excess;
    sys_idle();
    if (!img) return 0;
    clip->rows = img->rows;
    clip->skip_start = 0;
    clip->skip_end = 0;
    excess = g_vmode_clip_left - row;
    if (excess > 0) {
        clip->rows -= excess;
        clip->skip_start = excess * (img->cols_div8 * 8);
        row = g_vmode_clip_left;
    }
    excess = row + clip->rows - 1 - g_vmode_clip_right;
    if (excess > 0) {
        clip->rows -= excess;
        clip->skip_end = excess * (img->cols_div8 * 8);
    }
    clip->cols = img->cols_div8 * 8;
    clip->col_skip_start = 0;
    clip->col_skip_end = 0;
    excess = g_vmode_clip_top - col;
    if (excess > 0) {
        clip->cols -= excess;
        clip->col_skip_start = excess;
        col = g_vmode_clip_top;
    }
    excess = col + clip->cols - 1 - g_vmode_clip_bottom;
    if (excess > 0) {
        clip->cols -= excess;
        clip->col_skip_end = excess;
    }
    g_vmode_last_rect = row;
    g_vmode_last_rect_y = col;
    g_vmode_last_rect_w = clip->rows;
    g_vmode_last_rect_h = clip->cols;
    if (img->rows == clip->rows && img->cols_div8 * 8 == clip->cols) {
        pf_video_blit(sprite_no, row, col, img);
        return 2;
    }
    if (clip->rows > 0 && clip->cols > 0) {
        pf_video_blit_clip(sprite_no, row, col, clip, img);
        return 1;
    }
    return 0;
}

/* Like gfx_draw_image_clip, but the sprite is drawn shaded by `shade` palette steps; `clip` receives the clip
   record. Returns 2 = unclipped, 1 = clipped, 0 = nothing drawn. */
extern void pf_video_blit_shaded_clip(int, int, int, struct CLIP_INFO *, unsigned char *, int);

int gfx_draw_image_mono_clip(int sprite_no, int row, int col, unsigned char *img, unsigned char shade, struct CLIP_INFO *clip)
{
    int excess;
    sys_idle();
    if (img) {
        clip->rows = *(unsigned short *)(img + 4);
        clip->skip_start = 0;
        clip->skip_end = 0;
        excess = g_vmode_clip_left - row;
        if (excess > 0) {
            clip->rows -= excess;
            clip->skip_start = excess * (img[6] * 8);
            row = g_vmode_clip_left;
        }
        excess = row + clip->rows - 1 - g_vmode_clip_right;
        if (excess > 0) {
            clip->rows -= excess;
            clip->skip_end = excess * (img[6] * 8);
        }
        clip->cols = img[6] * 8;
        clip->col_skip_start = 0;
        clip->col_skip_end = 0;
        excess = g_vmode_clip_top - col;
        if (excess > 0) {
            clip->cols -= excess;
            clip->col_skip_start = excess;
            col = g_vmode_clip_top;
        }
        excess = col + clip->cols - 1 - g_vmode_clip_bottom;
        if (excess > 0) {
            clip->cols -= excess;
            clip->col_skip_end = excess;
        }
        g_vmode_last_rect = row;
        g_vmode_last_rect_y = col;
        g_vmode_last_rect_w = clip->rows;
        g_vmode_last_rect_h = clip->cols;
        if (*(unsigned short *)(img + 4) == clip->rows && img[6] * 8 == clip->cols) {
            pf_video_blit_shaded(sprite_no, row, col, img, shade);
            return 2;
        }
        if (clip->rows > 0 && clip->cols > 0) {
            pf_video_blit_shaded_clip(sprite_no, row, col, clip, img, shade);
            return 1;
        }
    }
    return 0;
}

/* Set the clipping window to rows row0..row1 and columns col0..col1, limited to the screen; the first column is
   rounded down and the last up so that the window covers whole groups of 4 columns (VGA planes). */
void gfx_set_clip(int row0, int col0, int row1, int col1) { if (row0 < 0) row0 = 0; if (col0 < 0) col0 = 0; if (row1 >= g_vmode_cols) row1 = g_vmode_cols - 1; if (col1 >= g_vmode_rows) col1 = g_vmode_rows - 1; col0 &= ~3; col1 = col1 / 4 * 4 + 3; g_vmode_clip_left = row0; g_vmode_clip_top = col0; g_vmode_clip_right = row1; g_vmode_clip_bottom = col1; }

/* Copy the clip window (four ints: first row, last row, first column, last column) to `dst`. */
void *memcpy(void *, const void *, unsigned);
void gfx_get_clip(void *dst) { memcpy(dst, &g_vmode_clip_left, CLIP_RECT_BYTES); }

/* Draw sprite number `sprite_no` of the picture resource (res_id, res_group) at (row, col); nothing when the
   resource is not loaded. */
extern void *res_get(int, int);
void gfx_draw_res(int sprite_no, int row, int col, int res_id, int res_group) { void *img = res_get(res_id, res_group); if (img) { pf_video_blit(sprite_no, row, col, img); sys_idle(); } }

/* Draw sprite `sprite_no` of the picture resource (res_id, res_group) at (row, col) clipped to the clip window,
   using the next free clip record of the nesting stack g_gfx_rows (the database names g_gfx_rows / g_gfx_cols
   are the stack and its depth counter in this program; the counter is changed with interrupts masked); returns
   gfx_draw_image_clip's result (2, 1 or 0). */
struct S24 { char b[0x18]; };   /* one clip record (6 ints, see struct CLIP_INFO) */
extern void _disable(void), _enable(void);  extern int g_gfx_cols; extern struct S24 g_gfx_rows[];
int gfx_draw_res_clip(int sprite_no, int row, int col, int res_id, int res_group) { struct S24 *slot; int result; _disable(); slot = &g_gfx_rows[g_gfx_cols++]; _enable(); result = gfx_draw_image_clip(sprite_no, row, col, res_get(res_id, res_group), (struct CLIP_INFO *)slot); _disable(); g_gfx_cols--; _enable(); return result; }

#pragma pack(1)
#pragma pack()
/* Draw all sprites of the picture resource (res_id, res_group) stacked at (row, col), clipped (gfx_draw_picture_clip);
   one clip record of the nesting stack is reserved meanwhile (interrupts masked while the counter changes).
   Nothing when the resource is not loaded. */
extern unsigned char *res_get(int, int); extern void gfx_draw_picture_clip(int, int, unsigned char *);
void gfx_draw_res_strips(int row, int col, int res_id, int res_group) { unsigned char *picture; picture = res_get(res_id, res_group); if (picture) { _disable(); g_gfx_cols++; _enable(); gfx_draw_picture_clip(row, col, picture); _disable(); g_gfx_cols--; _enable(); } }

#pragma pack()
/* Draw sprite `sprite_no` of picture `img` at (row, col) clipped to the clip window, with the next free clip record
   of the nesting stack; returns 2, 1 or 0 as gfx_draw_image_clip. */
int gfx_draw_image_clipped(int sprite_no, int row, int col, int img) { struct S24 *slot; int result; _disable(); slot = &g_gfx_rows[g_gfx_cols++]; _enable(); result = gfx_draw_image_clip(sprite_no, row, col, (struct IMAGE_HEADER *)img, (struct CLIP_INFO *)slot); _disable(); g_gfx_cols--; _enable(); return result; }

#include <i86.h>
#include <string.h>
/* Like gfx_draw_res, but the sprite is drawn shaded by `shade` palette steps. */
void gfx_draw_res_mono(int sprite_no, int row, int col, int res_id, int res_group, unsigned char shade) { unsigned char *img; img = res_get(res_id, res_group); if (img) { pf_video_blit_shaded(sprite_no, row, col, img, shade); sys_idle(); } }

/* Like gfx_draw_res_clip, but the sprite is drawn shaded by `shade` palette steps; returns 2, 1 or 0 as
   gfx_draw_image_mono_clip. */
int gfx_draw_res_mono_clipped(int sprite_no, int row, int col, int res_id, int res_group, unsigned char shade) { struct S24 *slot; int result; _disable(); slot = &g_gfx_rows[g_gfx_cols++]; _enable(); result = gfx_draw_image_mono_clip(sprite_no, row, col, res_get(res_id, res_group), shade, (struct CLIP_INFO *)slot); _disable(); g_gfx_cols--; _enable(); return result; }

/* Draw sprite `sprite_no` of picture `img` at (row, col) shaded by `shade` palette steps and clipped to the clip
   window, with the next free clip record of the nesting stack; returns 2, 1 or 0 as gfx_draw_image_mono_clip. */
int gfx_draw_image_mono_clipped(int sprite_no, int row, int col, int img, unsigned char shade) { struct S24 *slot; int result; _disable(); slot = &g_gfx_rows[g_gfx_cols++]; _enable(); result = gfx_draw_image_mono_clip(sprite_no, row, col, (unsigned char *)img, shade, (struct CLIP_INFO *)slot); _disable(); g_gfx_cols--; _enable(); return result; }

/* Like gfx_draw_res, but every colour goes through the colour remap table `remap`. */
extern void *res_get(int, int);
void gfx_draw_res_remap(int sprite_no, int row, int col, int res_id, int res_group, int remap) { void *img = res_get(res_id, res_group); if (img) { pf_video_blit_remap(sprite_no, row, col, img, remap); sys_idle(); } }

/* Module data (graphics state record, clip record stack and its depth counter). */
int g_gfx_mode = 0;   /* type from another module's declaration */
struct video_mode g_vmode = { 0 };
unsigned char g_pad_00032409[3] = { 0x72, 0x63, 0x65 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
struct S24 g_gfx_rows[4] = { 0 };
int g_gfx_cols = 0;
#include "sizes.h"
