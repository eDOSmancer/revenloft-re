/* @fragment CODE2:m29c80:1 */
/* Uninitialised data of this module. */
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
#include "records.h"
#include <i86.h>
#include "world.h"
/* @fragment CODE2:m29c80:11 */

/* Module data: the cursor's saved background, click zones, clock state (the cursor and mouse records: g_pointer,
   src/engine/input/pstate.c, include/c2state.h; lane 4.A1) */
unsigned char g_cursor_save_under[2][0x400] = { 0 };
struct click_ring g_click_queue = { 0 };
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
int g_game_clock = 0;
int g_clock_running = 0;
unsigned char g_clock_state_depth = 0;
int g_mouse_saved_row = 0;
int g_mouse_saved_col = 0;
