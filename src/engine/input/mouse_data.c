/* @fragment CODE2:m29c80:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char g_clock_state_stack[16];
/* BSS end */
/* @modular CODE2 */
#include "c2clock.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2pf.h"
#include "c2view.h"
#include "c2world.h"
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "rescodes.h"
extern unsigned pf_ticks(void); extern void ui_click_push(int, int, int);
extern unsigned char g_click_defer_pending; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_clock_running, g_game_clock;
#include "records.h"
#define pf_ticks ((int (*)(void))pf_ticks)   /* STANDIN: prototype cast, reproduces the original call code */
extern unsigned char g_mouse[2]; extern struct clip_rect g_last_clip_row;
extern int mouse_is_swift(void); extern void move_reset_limits(void), ui_click_push(int, int, int), kbd_held_remove(int), kbd_held_add(int), gfx_get_clip(void *), gfx_set_clip(int, int, int, int);
extern unsigned char g_ui_screen, g_click_defer_pending, g_opt_double_click_speed; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_cb_clip_row0, g_cb_clip_col0, g_cb_clip_row1, g_cb_clip_col1;
#undef pf_ticks
#include <i86.h>
extern union REGS g_dos_regs_in, g_dos_regs_out; extern struct SREGS g_dos_sregs;
#include "records.h"
extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern int mouse_present(void); extern void mouse_set_range_y(int, int), mouse_set_range_x(int, int), mouse_set_pos(int, int), gfx_set_clip(int, int, int, int); extern char *mouse_read_status(void); extern void *res_get(int, int);
extern short g_mouse_cb_buttons, g_mouse_cb_row, g_mouse_cb_col; extern unsigned char g_cursor_save_rects[]; extern unsigned char g_gfx_show_page, g_cursor_shapes[]; extern int g_res_base_hud;
extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern int mouse_present(void); extern void mouse_set_range_y(int, int), mouse_set_range_x(int, int), mouse_set_pos(int, int), gfx_set_clip(int, int, int, int); extern char *mouse_read_status(void); extern void *res_get(int, int);
extern short g_mouse_cb_buttons, g_mouse_cb_row, g_mouse_cb_col; extern unsigned char g_cursor_save_rects[]; extern unsigned char g_gfx_show_page, g_cursor_shapes[]; extern int g_res_base_hud;
#include "records.h"
#define mouse_read_status ((short *(*)(void))mouse_read_status)   /* STANDIN: prototype cast, reproduces the original call code */
extern short g_cursor[2];
extern unsigned char g_mouse[2];
#undef mouse_read_status
#include "records.h"
extern unsigned char g_mouse[2];
extern short g_mouse_pointer_mode; extern int g_mouse_saved_row, g_mouse_saved_col;
#include "records.h"
extern short g_cursor[2];
#include "world.h"
 extern void *res_get(int, int);
extern unsigned char g_cursor_item_image[];  
extern unsigned char g_ui_screen; extern short g_move_panel_active, g_view_zone_active, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons;
#include "records.h"
extern short g_cursor[2];
extern unsigned char g_mouse[2];
#include "world.h"
#include "records.h"
extern void *res_get(int, int);
extern unsigned char g_cursor_item_image[], g_cursor_save_under[][0x400]; extern unsigned char g_mouse[2];
extern short g_cursor[2];
#include "world.h"
#include "records.h"
extern void *res_get(int, int);
extern unsigned char g_cursor_item_image[], g_cursor_save_under[][CURSOR_SAVE_SIZE]; extern unsigned char g_mouse[2];
extern short g_cursor[2];
#include "records.h"
extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern short g_cursor_busy; extern unsigned char g_cursor_save_under[][CURSOR_SAVE_SIZE];
#include "records.h"
extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][CURSOR_SAVE_SIZE];
extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][CURSOR_SAVE_SIZE];
extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][0x400];
extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][0x400];
extern void gfx_draw_image_clipped(int, int, int, unsigned char *); extern short g_view_zone_active; extern unsigned char g_cursor_shapes[], g_cursor_item_image[];
extern short g_cursor_shapes_enabled;
struct click_zone { short x0, y0, x1, y1, intent_a, intent_b; };
extern struct click_zone g_move_panel_zones[7], g_view_click_zones[8];
#include "records.h"
#define mouse_read_status ((short *(*)(void))mouse_read_status)   /* STANDIN: prototype cast, reproduces the original call code */
extern short g_cursor[2];
extern unsigned char g_mouse[2];
/* @fragment CODE2:m29c80:11 */

#undef mouse_read_status

/* Module data: cursor and mouse records, click zones, clock state */
short g_cursor[2] = { 0 };
short g_held_item = 0;
unsigned char g_held_item_flag = 0;
unsigned char g_cursor_item_image[522] = { 0 };
unsigned char g_cursor_shapes[5652] = { 0 };
unsigned char g_cursor_save_rects[2] = { 0 };
unsigned char g_cursor_save_rects_1[2] = { 0 };
unsigned char g_cursor_save_rects_2[2] = { 0 };
unsigned char g_cursor_save_rects_3[2] = { 0 };
unsigned char g_cursor_save_rects_4[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
unsigned char g_mouse[2] = { 0 };
unsigned char g_mouse_col[2] = { 0 };
unsigned char g_mouse_buttons[2] = { 0 };
unsigned char g_cursor_shown_count[2] = { 0, 0 };
unsigned char g_cursor_page = 0;
unsigned char g_cursor_save_under[2][0x400] = { 0 };
unsigned char g_click_queue[122] = { 0 };
short g_mouse_cb_row = 0;
short g_mouse_cb_col = 0;
short g_mouse_cb_buttons = 0;
short g_cursor_busy = 0;
short g_view_zone_active = 0;
short g_move_panel_active = 0;
short g_cursor_shapes_enabled = 1;
short g_menu_request = 0;
short g_cb_saved_clip_x = 0;
short g_cb_saved_clip_y = 0;
short g_cb_saved_clip_w = 0;
short g_cb_saved_clip_h = 0;
int g_cb_clip_row0 = 0;
int g_cb_clip_col0 = 0;
int g_cb_clip_row1 = 0;
int g_cb_clip_col1 = 0;
struct click_zone g_move_panel_zones[7] = {
    0x124, 0x95, 0x144, 0xab, 3, -1,
    0x135, 0x7e, 0x155, 0x94, 1, -1,
    0x135, 0xac, 0x155, 0xc2, 1, 1,
    0x145, 0x95, 0x165, 0xab, 0, -1,
    0x156, 0x7e, 0x175, 0x94, 2, -1,
    0x156, 0xac, 0x175, 0xc2, 2, 1,
    0x166, 0x95, 0x185, 0xab, 0, 1
};
struct click_zone g_view_click_zones[8] = {
    4, 0x11, 0x58, 0x74, 4, -1,
    4, 0x75, 0x58, 0xca, 0, -1,
    4, 0xcb, 0x58, 0x11f, 4, 1,
    0x58, 0x11, 0xae, 0x74, 1, -1,
    0x58, 0xcb, 0xae, 0x11f, 1, 1,
    0xaf, 0x11, 0x103, 0x74, 2, -1,
    0xaf, 0x75, 0x103, 0xca, 0, 1,
    0xaf, 0xcb, 0x103, 0x11f, 2, 1
};
unsigned g_click_defer_deadline = 0;
int g_click_defer_row = 0;
int g_click_defer_col = 0;
unsigned char g_click_defer_pending = 0;
unsigned char g_level_save_inhibit = 0;
struct SREGS g_dos_sregs = { 0 };
unsigned char g_pad_0005a7aa[2] = { 1, 0 };   /* STANDIN: padding bytes that reproduce the original alignment fill (compiler buffer contents) */
union REGS g_dos_regs_in = { 0 };
union REGS g_dos_regs_out = { 0 };
int g_game_clock = 0;
int g_clock_running = 0;
unsigned char g_clock_state_depth = 0;
unsigned char g_pad_0005a7ed[3] = { 0, 0xca, 0 };   /* STANDIN: padding bytes that reproduce the original alignment fill (compiler buffer contents) */
int g_mouse_saved_row = 0;
int g_mouse_saved_col = 0;
