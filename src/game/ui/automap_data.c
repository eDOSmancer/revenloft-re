/* @fragment CODE2:m106c0:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
short g_automap_width;
short g_automap_height;
int g_automap_border_seed;
int g_automap_level;
int g_automap_floor_seed;
int g_automap_origin_col;
int g_automap_origin_row;
/* BSS end */
/* @modular CODE2 */
#include "c2amap.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2mon.h"
#include "c2pf.h"
#include "c2spell.h"
#include "c2text.h"
#include "c2world.h"
#include "codes.h"
#include "keys.h"
#include "world.h"
#include "world.h"
extern volatile unsigned char g_automap_live; extern short g_automap_saved_fixture_count; extern char *g_automap_saved_fixtures;
#include "world.h"
#include "world.h"
#include "world.h"
int abs(int);
#pragma intrinsic(abs)
#include "world.h"
#include "world.h"
extern unsigned char g_automap_cells[];  extern unsigned g_automap_wall_tiles[];
#include "world.h"
extern unsigned char g_automap_cells[];
  extern int g_res_base_hud;
extern int g_res_base_hud;
#include "world.h"
extern unsigned char g_automap_cells[];
extern void gfx_draw_res(int, int, int, int, int); extern int g_res_base_hud;
extern void gfx_set_clip(int, int, int, int); extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_res_clip(int, int, int, int, int);
extern int g_res_base_hud;
extern char *res_get(int, int); extern void gfx_set_clip(int, int, int, int), gfx_draw_image_clipped(int, int, int, int); extern int text_width_n(char *, int, int);
extern char g_automap_notes[];
#include "world.h"
 extern unsigned char g_automap_show_notes, g_automap_title[]; extern int g_automap_level;
#include "world.h"
extern unsigned char g_automap_cells[];
extern unsigned char g_automap_cells[];
extern unsigned short rng_seed_from_ticks(unsigned short); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), text_draw_at(int, int, char *, int);
extern unsigned char g_automap_legend_tiles[];
extern int g_res_base_hud;
extern unsigned char g_automap_cells[];
extern char g_automap_notes[];
extern unsigned char g_automap_cells[];
extern unsigned char g_automap_cells[];
#include <ctype.h>
#include "world.h"
extern char g_automap_notes[];
#include "world.h"
extern unsigned short rng_seed_from_ticks(unsigned short); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_page_show(int);
extern int g_res_base_hud;
#include "world.h"
#define text_width_n ((int (*)(short *, int, int))text_width_n)
extern void gfx_page_show(int);
#undef text_width_n
#include <i86.h>
#include <stdio.h>
extern unsigned char g_crlf[];
extern char g_automap_notes[];
#include <stdio.h>
#include "world.h"
extern unsigned char g_automap_cells[], g_automap_print_glyphs_low[], g_crlf[];
extern char g_automap_file_name[];
#include "world.h"
#define g_automap_cells ((char *)g_automap_cells)
extern int g_level; extern char g_automap_notes[], g_level_work_path[]; extern unsigned char g_automap_title[]; extern short g_automap_saved_fixture_count;
#undef g_automap_cells
#include "world.h"
struct automap_button { short x0, y0, x1, y1; };
extern struct automap_button g_automap_buttons[];
extern volatile unsigned char g_automap_live; extern unsigned char g_automap_scroll_cmd, g_automap_show_notes, g_status_tint_4[];
extern int g_level, g_res_base_hud;
extern void gfx_page_show(int);
#include "world.h"
extern void gfx_page_show(int);
extern unsigned char g_automap_scroll_cmd; extern int g_draw_page; 
#include "world.h"
extern unsigned char g_text_buf[], g_ui_screen; extern volatile unsigned char g_automap_live; extern unsigned char g_held_item_flag, g_automap_cells[]; extern int g_automap_level, g_level, g_draw_page; extern short g_held_item, g_mouse_buttons, g_automap_saved_fixture_count; extern char g_automap_notes[];
/* @fragment CODE2:m106c0:5 */

/* Initialised data of the module: the map class bytes, the notes buffer, the button rectangles, the legend
   tiles, the file name template AUTOMAPS\AUTO???.MAP, the wall tile and printer glyph tables and the saved-level
   state. */
unsigned char g_automap_cells[16384] = { 0 };
char g_automap_notes[2048] = { 0 };
unsigned char g_crlf[2] = { 0xd, 10 };
struct automap_button g_automap_buttons[4] = { 0xb4, 3, 0xda, 0xc, 0xb4, 0xe7, 0xda, 0xf0, 6, 0x6e, 0x18, 0x84, 0x177, 0x6e, 0x18a, 0x84 };
short g_automap_note_btn_x0 = 0xa8;
short g_automap_note_btn_y0 = 0xf8;
short g_automap_note_btn_x1 = 0xe5;
short g_automap_note_btn_y1 = 0x119;
short g_automap_del_btn_x0 = 0xf3;
short g_automap_del_btn_y0 = 0xf5;
short g_automap_del_btn_x1 = 0x10e;
short g_automap_del_btn_y1 = 0x11e;
unsigned char g_automap_buttons_rest[56] = { 0xae, 0, 0x24, 1, 0xbb, 0, 0x2e, 1, 0xf3, 0, 0x24, 1, 0, 1, 0x2e, 1, 0x1a, 1, 0, 1, 0x32, 1, 0x2f, 1, 0x36, 1, 0, 1, 0x4e, 1, 0x2f, 1, 0x52, 1, 0, 1, 0x6a, 1, 0x2f, 1, 0x6e, 1, 0, 1, 0x86, 1, 0x2f, 1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };   /* unnamed data */
unsigned char g_automap_scroll_cmd = 0;
volatile unsigned char g_automap_live = 1;
unsigned char g_automap_legend_tiles[13] = { 6, 0x22, 0x2a, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38 };
unsigned char g_automap_show_notes = 1;
char g_automap_file_name[22] = {
    0x41, 0x55, 0x54, 0x4f, 0x4d, 0x41, 0x50, 0x53, 0x5c, 0x41, 0x55, 0x54, 0x4f, 0x3f, 0x3f, 0x3f,
    0x2e, 0x4d, 0x41, 0x50, 0, 0x6f
};
unsigned g_automap_wall_tiles[8] = { 6, 0xf, 0xe, 5, 0xc, 4, 0, 10 };
unsigned char g_automap_pad_0d[1] = { 0xd };   /* unnamed data */
unsigned char g_automap_print_glyphs_low[31] = { 0, 0, 0, 1, 0, 0, 0, 3, 0, 0, 0, 9, 0, 0, 0, 2, 0, 0, 0, 7, 0, 0, 0, 8, 0, 0, 0, 0xb };
unsigned char g_automap_print_glyph_solid = 0xdb;
unsigned char g_automap_print_glyphs[23] = { 0xdf, 0xdc, 0xdd, 0xde, 0xdf, 0xdc, 0xdd, 0xde, 0xcd, 0xcd, 0xba, 0xba, 0xfa, 0xfa, 0xfa, 0xfa, 0xe9, 0xb0, 9, 0xb2, 1, 0xf3, 0 };   /* unnamed data */
char *g_automap_saved_fixtures = 0;
short g_automap_saved_fixture_count = 0;
unsigned char g_automap_pad_4e[2] = { 0x1a, 1 };   /* STANDIN: bytes before the next name; alignment filler in the original (compiler buffer contents), reproduced only to keep the data layout */
struct automap_notes g_automap_saved_notes = { 0 };
unsigned char g_automap_title[52] = { 0 };

