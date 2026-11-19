/* @fragment CODE2:m390d0:1 */
#include "farproc.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2pf.h"
/* Graphics front end over the platform video routines: video mode, draw / show page, palette, lines, screen blocks,
   clipping window and clipped sprite drawing. Coordinates are (row, column): the row axis is the screen's
   g_gfx_rows axis (200 lines, 400 in the double-height mode), the column axis the 320 pixel axis; the clip window
   is kept in g_clip_row0..g_clip_col1 (columns rounded to multiples of 4).
   Entry points: gfx_set_mode, gfx_set_draw_page, gfx_set_show_page, gfx_set_clip, gfx_draw_image_clip,
   gfx_draw_res and the gfx_draw_res_* family; rng_seed_from_ticks (seeds rand from the BIOS clock). */
/* STANDIN: the 16-bit fields of this module's data block are declared as their bytes (the compiler does not align
   them) and read through a cast; the macros below exist only to reproduce the original code generation. */
extern unsigned char g_gfx_rows[2];

extern unsigned char g_gfx_split_row[2];

extern unsigned char g_last_clip_row[2];

#define g_gfx_rows (*(short *)g_gfx_rows)
#define g_gfx_cols (*(short *)g_gfx_cols)
#define g_gfx_colours (*(short *)g_gfx_colours)
#define g_gfx_planar (*(short *)g_gfx_planar)
#define g_gfx_split_row (*(short *)g_gfx_split_row)
#define g_clip_rect (*(int *)g_clip_row0)
#define g_clip_row0 g_clip_rect
#define g_clip_row1 (*(int *)g_clip_row1)
#define g_clip_col0 (*(int *)g_clip_col0)
#define g_clip_col1 (*(int *)g_clip_col1)
#define g_last_clip_row (*(short *)g_last_clip_row)
#define g_last_clip_col (*(short *)g_last_clip_col)
#define g_last_clip_rows (*(short *)g_last_clip_rows)
#define g_last_clip_cols (*(short *)g_last_clip_cols)
void srand(unsigned);
/* Seed the C random generator with `seed`, or with the low word of the BIOS tick counter (at 0x46c) when `seed` is
   0; returns the seed used. */
unsigned short rng_seed_from_ticks(unsigned short seed)
{
    unsigned short s = seed;   /* STANDIN: copy of the parameter into a local, to reproduce the original code generation */
    if (s == 0) s = *(unsigned short *)0x46c;
    srand(s);
    return s;
}

/* Set video mode `mode` (0xff restores the text mode): records the mode, colour count (256) and whether the mode
   is planar (unchained), clears the split row, selects page 0 for drawing and showing and opens the full-screen
   clip window. */
void gfx_set_mode(int mode)
{
    unsigned char mode_flags;
    if (mode == 0xff) {
        pf_video_set_text_mode();
        g_gfx_mode = 0xff;
        return;
    }
    mode_flags = pf_video_set_mode(mode, &g_gfx_mode);
    g_gfx_colours = 0x100;
    g_gfx_planar = (mode_flags & 4) != 0;
    if (g_gfx_split_row < 0xff) pf_video_set_split_row(0xff);
    g_gfx_show_page = 0;   /* STANDIN: the page stores are repeated, as in the original */
    g_gfx_draw_page = 0;
    pf_video_set_draw_page(0);
    g_gfx_draw_page = 0;
    pf_video_show_page(0);
    g_gfx_show_page = 0;
    gfx_set_clip(0, 0, g_gfx_rows - 1, g_gfx_cols - 1);
    g_gfx_mode = mode & 0x7f;
}

/* Select the page that drawing goes to (0 or 1) and remember it. */
void gfx_set_draw_page(unsigned char page)
{
    pf_video_set_draw_page(page);
    g_gfx_draw_page = page;
}

/* Select the page that is displayed (0 or 1) and remember it. */
void gfx_set_show_page(unsigned char page) { pf_video_show_page(page); g_gfx_show_page = page; }

/* Draw a line of `length` pixels in colour `colour` starting at (row, col) and running along the column axis. */
void gfx_vline(int row, int col, int length, unsigned char colour) { pf_video_draw_line(row, col, row, col + length - 1, colour); }

/* Draw a line of `length` pixels in colour `colour` starting at (row, col) and running along the row axis; nothing
   when `length` is 0. */
void gfx_hline(int row, int col, int length, unsigned char colour) { if (length) pf_video_draw_line(row, col, row + length - 1, col, colour); }

/* Load all 256 palette entries (0x300 bytes of 6-bit RGB) from `palette`. */
void gfx_set_palette(int palette) { pf_video_set_palette(palette, 0, 0x300); }

/* Load `count` palette entries (3 bytes each) from `palette` starting at colour `first`. */
void gfx_set_palette_range(int first, int count, int palette) { pf_video_set_palette(palette, first, count * 2 + count); }

/* Scroll the screen contents by `offset` rows (variant a; not called outside this module). */
void gfx_scroll_rows_a(int offset) { pf_video_scroll_rows(g_gfx_rows - offset, offset); }

/* Scroll the screen contents by `offset` rows the other way (variant b; unused). */
void gfx_scroll_rows_b(int offset) { pf_video_scroll_rows(g_gfx_rows - offset, offset - g_gfx_rows); }

/* Scroll the screen sideways by `pixels` (unused). */
void gfx_scroll_cols(int pixels) { pf_video_scroll_cols(pixels); }

/* Scroll the screen sideways by -`pixels` (unused). */
void gfx_scroll_cols_back(int pixels) { pf_video_scroll_cols(-pixels); }

extern void pf_video_read_rect(int, int, int, int, int); extern void pf_video_write_rect(int, int, int, int, int);

/* Copy the screen rectangle at (row, col) of `rows` x `cols` pixels, clipped to the screen, into `buffer`. */
void gfx_get_block(int buffer, int row, int col, int rows, int cols)
{
    if (row < 0) { rows += row; row = 0; }
    if (col < 0) { cols += col; col = 0; }
    if (row + rows > g_gfx_rows) rows = g_gfx_rows - row;
    if (col + cols > g_gfx_cols) cols = g_gfx_cols - col;
    if (rows > 0 && cols > 0) pf_video_read_rect(buffer, row, col, rows, cols);
}

extern void pf_video_read_rect(int, int, int, int, int); extern void pf_video_write_rect(int, int, int, int, int);

/* Copy `buffer` back to the screen rectangle at (row, col) of `rows` x `cols` pixels, clipped to the screen (the
   inverse of gfx_get_block). */
void gfx_put_block(int buffer, int row, int col, int rows, int cols)
{
    if (row < 0) { rows += row; row = 0; }
    if (col < 0) { cols += col; col = 0; }
    if (row + rows > g_gfx_rows) rows = g_gfx_rows - row;
    if (col + cols > g_gfx_cols) cols = g_gfx_cols - col;
    if (rows > 0 && cols >= 0) pf_video_write_rect(buffer, row, col, rows, cols);
}

extern void pf_video_read_rect(int, int, int, int, int); extern void pf_video_write_rect(int, int, int, int, int);

extern void pf_video_blit(int, int, int, int);
/* Draw sprite number `sprite_no` of picture `img` at (row, col) on the draw page; nothing when `img` is 0. */
void gfx_draw_image(int sprite_no, int row, int col, int img)
{
    if (!img) return;
    pf_video_blit(sprite_no, row, col, img);
    sys_idle();
}

extern void pf_video_read_rect(int, int, int, int, int); extern void pf_video_write_rect(int, int, int, int, int);

/* Like gfx_draw_image, but draws the sprite shaded by `shade` palette steps (see pf_video_blit_shaded). */
void gfx_draw_image_mono(int sprite_no, int row, int col, int img, unsigned char shade)
{
    if (!img) return;
    pf_video_blit_shaded(sprite_no, row, col, img, shade);
    sys_idle();
}

extern void pf_video_read_rect(int, int, int, int, int); extern void pf_video_write_rect(int, int, int, int, int);

/* Like gfx_draw_image, but every colour goes through the colour remap table `remap`. */
void gfx_draw_image_remap(int sprite_no, int row, int col, int img, int remap)
{
    if (!img) return;
    pf_video_blit_remap(sprite_no, row, col, img, remap);
    sys_idle();
}

/* STANDIN: local re-typing of the assembler routine (image as unsigned char *, no result) to reproduce the original code generation */
#define pf_video_blit ((void (*)(int, int, int, unsigned char *))pf_video_blit)
/* Clip sprite `img` (header: +4 rows as a 16-bit word, +6 columns / 8) placed at (row, col) against the clip window.
   Fills the clip record `clip` (six ints, see struct CLIP_INFO: data offsets to skip at the start and the end,
   visible rows, columns skipped at the start and at the end, visible columns), remembers the visible rectangle in
   g_last_clip_*, and draws: returns 2 when drawn unclipped, 1 when drawn clipped, 0 when nothing is visible
   (also for a null image). */
int gfx_draw_image_clip(int sprite_no, int row, int col, unsigned char *img, int *clip)
{
    int excess, skip;
    sys_idle();
    if (img == 0) return 0;
    clip[2] = *(unsigned short *)(img + 4);
    excess = g_clip_row0 - row;
    clip[0] = 0;
    clip[1] = 0;
    if (excess > 0) {
        clip[2] -= excess;
        row = img[6] * 8;
        skip = excess * row;
        row = g_clip_row0;
        clip[0] = skip;
    }
    excess = clip[2] + row - 1 - g_clip_row1;
    if (excess > 0) {
        clip[2] -= excess;
        clip[1] = excess * (img[6] * 8);
    }
    clip[5] = img[6] * 8;
    excess = g_clip_col0 - col;
    clip[3] = 0;
    clip[4] = 0;
    if (excess > 0) {
        clip[3] = excess;
        clip[5] -= excess;
        col = g_clip_col0;
    }
    excess = col + clip[5] - 1 - g_clip_col1;
    if (excess > 0) {
        clip[4] = excess;
        clip[5] -= excess;
    }
    g_last_clip_col = col;
    g_last_clip_rows = clip[2];
    g_last_clip_cols = clip[5];
    skip = *(unsigned short *)(img + 4);
    g_last_clip_row = row;
    if (skip == clip[2] && img[6] * 8 == clip[5]) {
        pf_video_blit(sprite_no, row, col, img);
        return 2;
    }
    if (clip[2] > 0 && clip[5] > 0) {
        pf_video_blit_clip(sprite_no, row, col, clip, img);
        return 1;
    }
    return 0;
}

#undef pf_video_blit
/* STANDIN: local re-typing of the assembler routine, to reproduce the original code generation */
#define pf_video_blit_shaded ((void (*)(int, int, int, unsigned char *, unsigned char))pf_video_blit_shaded)
/* Clip record filled by the clipped draw functions: data offsets to skip at the start and at the end of the
   sprite, visible rows, columns skipped at the start and at the end, visible columns. */
struct CLIP_INFO { int skip_start, skip_end, rows, col_skip_start, col_skip_end, cols; };
extern void pf_video_blit_shaded_clip(int, int, int, struct CLIP_INFO *, unsigned char *, unsigned char);

/* Like gfx_draw_image_clip, but the sprite is drawn shaded by `shade` palette steps; `clip` receives the clip
   record. Returns 2 = unclipped, 1 = clipped, 0 = nothing drawn. */
int gfx_draw_image_mono_clip(int sprite_no, int row, int col, unsigned char *img, unsigned char shade, struct CLIP_INFO *clip)
{
    int excess, skip;
    sys_idle();
    if (img) {
        clip->rows = *(unsigned short *)(img + 4);
        excess = g_clip_row0 - row;
        clip->skip_start = 0;
        clip->skip_end = 0;
        if (excess > 0) {
            clip->rows -= excess;
            row = img[6] * 8;
            skip = excess * row;
            row = g_clip_row0;
            clip->skip_start = skip;
        }
        excess = clip->rows + row - 1 - g_clip_row1;
        if (excess > 0) {
            clip->rows -= excess;
            clip->skip_end = excess * (img[6] * 8);
        }
        clip->cols = img[6] * 8;
        excess = g_clip_col0 - col;
        clip->col_skip_start = 0;
        clip->col_skip_end = 0;
        if (excess > 0) {
            clip->col_skip_start = excess;
            clip->cols -= excess;
            col = g_clip_col0;
        }
        excess = col + clip->cols - 1 - g_clip_col1;
        if (excess > 0) {
            clip->col_skip_end = excess;
            clip->cols -= excess;
        }
        g_last_clip_col = col;
        g_last_clip_rows = clip->rows;
        g_last_clip_cols = clip->cols;
        skip = *(unsigned short *)(img + 4);
        g_last_clip_row = row;
        if (skip == clip->rows && img[6] * 8 == clip->cols) {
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

#undef pf_video_blit_shaded
/* Set the clipping window to rows row0..row1 and columns col0..col1, limited to the screen; the first column is
   rounded down and the last up so that the window covers whole groups of 4 columns (VGA planes). */
void gfx_set_clip(int row0, int col0, int row1, int col1)
{
    if (row0 < 0) row0 = 0;
    if (col0 < 0) col0 = 0;
    if (row1 >= g_gfx_rows) row1 = g_gfx_rows - 1;
    if (col1 >= g_gfx_cols) col1 = g_gfx_cols - 1;
    col0 &= ~3;
    col1 = (col1 / 4) * 4 + 3;
    g_clip_row1 = row1;
    g_clip_col0 = col0;
    g_clip_col1 = col1;
    g_clip_row0 = row0;
}

#undef g_clip_row0
#define g_clip_row0 ((unsigned char *)&g_clip_rect)
/* STANDIN: local re-typing of the assembler routine (image as unsigned char *, no result) to reproduce the original code generation */
#define pf_video_blit ((void (*)(int, int, int, unsigned char *))pf_video_blit)

void *memcpy(void *, const void *, unsigned);
#pragma intrinsic(memcpy)

/* Copy the clip window (four ints: row0, row1, col0, col1) to `dst`. */
void gfx_get_clip(void *dst) { memcpy(dst, g_clip_row0, 16); }

extern unsigned char *res_get(int, int); extern void sys_idle(void);
/* Draw sprite number `sprite_no` of the picture resource (res_id, res_group) at (row, col); nothing when the
   resource is not loaded. */
void gfx_draw_res(int sprite_no, int row, int col, int res_id, int res_group)
{
    unsigned char *img = res_get(res_id, res_group);
    if (!img) return;
    pf_video_blit(sprite_no, row, col, img);
    sys_idle();
}

#undef g_clip_row0
#define g_clip_row0 g_clip_rect
#undef pf_video_blit
/* STANDIN: local re-typing of gfx_draw_image_clip and res_get (image passed as int), to reproduce the original code generation */
#define gfx_draw_image_clip ((int (*)(int, int, int, int, struct S24 *))gfx_draw_image_clip)
#define res_get ((int (*)(int, int))res_get)

/* A clip record in the nesting stack (6 ints, see struct CLIP_INFO). */
struct S24 { char b[24]; };

extern int g_clip_rec_depth; extern struct S24 g_clip_rec_stack[];
/* Draw sprite `sprite_no` of the picture resource (res_id, res_group) at (row, col) clipped to the clip window,
   using the next free clip record of the nesting stack; returns gfx_draw_image_clip's result (2, 1 or 0). */
int gfx_draw_res_clip(int sprite_no, int row, int col, int res_id, int res_group)
{
    struct S24 *slot = &g_clip_rec_stack[g_clip_rec_depth++];
    int result = gfx_draw_image_clip(sprite_no, row, col, res_get(res_id, res_group), slot);   /* STANDIN: result kept in a local across the depth decrement, to reproduce the register allocation */
    g_clip_rec_depth--;
    return result;
}

#undef gfx_draw_image_clip
#undef res_get
/* STANDIN: local re-typing of res_get (result as int), to reproduce the original code generation */
#define res_get ((int (*)(int, int))res_get)
/* Draw all sprites of the picture resource (res_id, res_group) stacked at (row, col), clipped (gfx_draw_picture_clip);
   one clip record of the nesting stack is reserved meanwhile. Nothing when the resource is not loaded. */
void gfx_draw_res_strips(int row, int col, int res_id, int res_group)
{
    int picture = res_get(res_id, res_group);
    if (picture) { g_clip_rec_depth++; gfx_draw_picture_clip(row, col, picture); g_clip_rec_depth--; }
}

#undef res_get
/* STANDIN: local re-typing of gfx_draw_image_clip, pf_video_blit_shaded and res_get, to reproduce the original code generation */
#define gfx_draw_image_clip ((void (*)(int, int, int, int, struct S24 *))gfx_draw_image_clip)
#define pf_video_blit_shaded ((void (*)(int, int, int, unsigned char *, unsigned char))pf_video_blit_shaded)
#define res_get ((unsigned char *(*)(int, int))res_get)
extern int g_clip_rec_depth; extern struct S24 g_clip_rec_stack[];
/* Draw sprite `sprite_no` of picture `img` at (row, col) clipped to the clip window, with the next free clip record
   of the nesting stack (result ignored). */
void gfx_draw_image_clipped(int sprite_no, int row, int col, int img)
{
    gfx_draw_image_clip(sprite_no, row, col, img, &g_clip_rec_stack[g_clip_rec_depth++]);
    g_clip_rec_depth--;
}

extern int g_clip_rec_depth; extern struct S24 g_clip_rec_stack[];

/* Like gfx_draw_res, but the sprite is drawn shaded by `shade` palette steps. */
void gfx_draw_res_mono(int sprite_no, int row, int col, int res_id, int res_group, unsigned char shade)
{
    unsigned char *img = res_get(res_id, res_group);
    if (!img) return;
    pf_video_blit_shaded(sprite_no, row, col, img, shade);
    sys_idle();
}

#undef gfx_draw_image_clip
#undef pf_video_blit_shaded
#undef res_get
extern int gfx_draw_image_mono_clip(int sprite_no, int row, int col, unsigned char *img, unsigned char shade, struct CLIP_INFO *clip);
/* STANDIN: local re-typing of gfx_draw_image_mono_clip and res_get, to reproduce the original code generation */
#define gfx_draw_image_mono_clip ((void (*)(int, int, int, int, int, struct S24 *))gfx_draw_image_mono_clip)
#define res_get ((int (*)(int, int))res_get)
extern int g_clip_rec_depth; extern struct S24 g_clip_rec_stack[];
/* Like gfx_draw_res_clip, but the sprite is drawn shaded by `shade` palette steps (result ignored). */
void gfx_draw_res_mono_clipped(int sprite_no, int row, int col, int res_id, int res_group, unsigned char shade)
{
    gfx_draw_image_mono_clip(sprite_no, row, col, res_get(res_id, res_group), shade, &g_clip_rec_stack[g_clip_rec_depth++]);
    g_clip_rec_depth--;
}

#undef gfx_draw_image_mono_clip
#undef res_get
extern int gfx_draw_image_mono_clip(int sprite_no, int row, int col, unsigned char *img, unsigned char shade, struct CLIP_INFO *clip);
/* STANDIN: the clip record stack is viewed as an array of struct CLIP_INFO and the helper routines are re-typed locally, to reproduce the original code generation */
#define g_clip_rec_stack ((struct CLIP_INFO *)g_clip_rec_stack)

#define gfx_draw_image_mono_clip ((int (*)(int, int, int, int, unsigned char, struct CLIP_INFO *))gfx_draw_image_mono_clip)
#define pf_video_blit_remap ((void (*)(int, int, int, unsigned char *, int))pf_video_blit_remap)
#define res_get ((unsigned char *(*)(int, int))res_get)
/* Draw sprite `sprite_no` of picture `img` at (row, col) shaded by `shade` palette steps and clipped to the clip
   window, with the next free clip record of the nesting stack; returns 2, 1 or 0 as gfx_draw_image_mono_clip. */
int gfx_draw_image_mono_clipped(int sprite_no, int row, int col, int img, unsigned char shade)
{
    int result = gfx_draw_image_mono_clip(sprite_no, row, col, img, shade, &g_clip_rec_stack[g_clip_rec_depth++]);
    g_clip_rec_depth--;
    return result;
}

/* Like gfx_draw_res, but every colour goes through the colour remap table `remap`. */
void gfx_draw_res_remap(int sprite_no, int row, int col, int res_id, int res_group, int remap)
{
    unsigned char *img = res_get(res_id, res_group);
    if (!img) return;
    pf_video_blit_remap(sprite_no, row, col, img, remap);
    sys_idle();
}

#undef g_clip_rec_stack
#undef gfx_draw_image_mono_clip
#undef pf_video_blit_remap
#undef res_get

/* Module data (graphics state). */
#undef g_gfx_rows
#undef g_gfx_cols
#undef g_gfx_colours
#undef g_gfx_planar
#undef g_gfx_split_row
#undef g_clip_row0
#undef g_clip_row1
#undef g_clip_col0
#undef g_clip_col1
#undef g_last_clip_row
#undef g_last_clip_col
#undef g_last_clip_rows
#undef g_last_clip_cols
unsigned char g_gfx_mode = 0;
unsigned char g_gfx_page_count[1] = { 0 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
unsigned char g_gfx_msgbox_rows = 0;   /* type from another module's declaration */
unsigned char g_gfx_rows[2] = { 0 };
unsigned char g_gfx_cols[2] = { 0 };
unsigned char g_gfx_colours[2] = { 0 };
unsigned char g_gfx_planar[2] = { 0 };
unsigned char g_gfx_split_row[2] = { 0 };
unsigned char g_pad_5ef49[4] = { 0, 0, 0, 0 };   /* no name in the sources */
unsigned char g_gfx_draw_page = 0;
unsigned char g_gfx_show_page = 0;
unsigned char g_pad_5ef4f[4] = { 0, 0, 0, 0 };   /* no name in the sources */
unsigned char g_gfx_unknown_182[2] = { 0 };   /* a field at an unaligned address, named by other modules only: bytes */
unsigned char g_clip_row0[4] = { 0 };
unsigned char g_clip_row1[4] = { 0 };
unsigned char g_clip_col0[4] = { 0 };
unsigned char g_clip_col1[4] = { 0 };
unsigned char g_pad_5ef65[3] = { 0, 0, 0 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
unsigned char g_gfx_flag68 = 0;   /* type from another module's declaration */
unsigned char g_last_clip_row[2] = { 0 };
unsigned char g_last_clip_col[2] = { 0 };
unsigned char g_last_clip_rows[2] = { 0 };
unsigned char g_last_clip_cols[2] = { 0 };
unsigned char g_pad_5ef71[3] = { 0x45, 0x20, 0x20 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
struct S24 g_clip_rec_stack[4] = { 0 };
int g_clip_rec_depth = 0;
unsigned char g_pad_5efd8[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */

