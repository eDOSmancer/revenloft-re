/* @modular CODE1 */
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "c1res.h"
#include "vmode.h"
#include "pfcodes.h"
#pragma pack(1)
#pragma pack()
#pragma pack()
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
#include "c2res.h"
/* @fragment CODE2:m390d0:29 */

/* Module data (graphics state). */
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
struct CLIP_INFO g_clip_rec_stack[4] = { 0 };
int g_clip_rec_depth = 0;
/* @fragment CODE1:m164b0:31 */
#include "sizes.h"
/* @fragment CODE2:m390d0:31 */
unsigned char g_pad_5efd8[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */

