/* @modular CODE1 */
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "c1res.h"
#include "vmode.h"
#include "pfcodes.h"
struct S24 { char b[0x18]; };   /* one clip record (6 ints, see struct CLIP_INFO) */
extern void _disable(void), _enable(void);  extern int g_clip_rec_depth; extern struct S24 g_clip_rec_stack[];
#pragma pack(1)
#pragma pack()
#pragma pack()
#include <i86.h>
#include <string.h>
/* @fragment CODE1:m164b0:29 */

/* Module data (graphics state record, clip record stack and its depth counter). */
int g_dos_error_code = 0;   /* type from another module's declaration */
struct video_mode g_vmode = { 0 };
unsigned char g_pad_00032409[3] = { 0x72, 0x63, 0x65 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
/* @modular CODE2 */
#include "farproc.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2pf.h"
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
struct CLIP_INFO { int skip_start, skip_end, rows, col_skip_start, col_skip_end, cols; };
int gfx_draw_image_mono_clip(int sprite_no, int row, int col, unsigned char *img, unsigned char shade, struct CLIP_INFO *clip);
#undef g_clip_row0
#define g_clip_row0 ((unsigned char *)&g_clip_rect)
void *memcpy(void *, const void *, unsigned);
#pragma intrinsic(memcpy)
extern unsigned char *res_get(int, int); extern void sys_idle(void);
#undef g_clip_row0
#define g_clip_row0 g_clip_rect
#define res_get ((int (*)(int, int))res_get)
struct S24 { char b[24]; };
extern int g_clip_rec_depth; extern struct S24 g_clip_rec_stack[];
#undef res_get
#define res_get ((int (*)(int, int))res_get)
#undef res_get
#define res_get ((unsigned char *(*)(int, int))res_get)
extern int g_clip_rec_depth; extern struct S24 g_clip_rec_stack[];
extern int g_clip_rec_depth; extern struct S24 g_clip_rec_stack[];
#undef res_get
extern int gfx_draw_image_mono_clip(int sprite_no, int row, int col, unsigned char *img, unsigned char shade, struct CLIP_INFO *clip);
#define gfx_draw_image_mono_clip ((void (*)(int, int, int, int, int, struct S24 *))gfx_draw_image_mono_clip)
#define res_get ((int (*)(int, int))res_get)
extern int g_clip_rec_depth; extern struct S24 g_clip_rec_stack[];
#undef gfx_draw_image_mono_clip
#undef res_get
extern int gfx_draw_image_mono_clip(int sprite_no, int row, int col, unsigned char *img, unsigned char shade, struct CLIP_INFO *clip);
#define g_clip_rec_stack ((struct CLIP_INFO *)g_clip_rec_stack)
#define gfx_draw_image_mono_clip ((int (*)(int, int, int, int, unsigned char, struct CLIP_INFO *))gfx_draw_image_mono_clip)
#define pf_video_blit_remap ((void (*)(int, int, int, unsigned char *, int))pf_video_blit_remap)
#define res_get ((unsigned char *(*)(int, int))res_get)
/* @fragment CODE2:m390d0:29 */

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
/* @fragment CODE1:m164b0:30 CODE2:m390d0:30 */
struct S24 g_clip_rec_stack[4] = { 0 };
int g_clip_rec_depth = 0;
/* @fragment CODE1:m164b0:31 */
#include "sizes.h"
/* @fragment CODE2:m390d0:31 */
unsigned char g_pad_5efd8[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */

