/* @modular CODE2 */
#include "farproc.h"
#include "c2clock.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2pf.h"
#include "c2view.h"
#include "c2world.h"
#define CURSOR_REC (*(struct cursor_state *)g_cursor)
#define MOUSE_REC (*(struct mouse_state *)g_mouse)
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "rescodes.h"
#define MOVE_PANEL_ROW0 0x124           /* the movement panel (compass): rows 0x124..0x187, columns 0x7e..0xc3 */
#define MOVE_PANEL_ROW1 0x187
#define MOVE_PANEL_COL0 0x7e
#define MOVE_PANEL_COL1 0xc3
extern unsigned pf_ticks(void); extern void ui_click_push(int, int, int);
extern unsigned char g_click_defer_pending; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_clock_running, g_game_clock;
#include "records.h"
#define pf_ticks ((int (*)(void))pf_ticks)   /* STANDIN: prototype cast, reproduces the original call code */
extern unsigned char g_mouse[2]; extern struct clip_rect g_last_clip_row;
extern int mouse_is_swift(void); extern void move_reset_limits(void), ui_click_push(int, int, int), kbd_held_remove(int), kbd_held_add(int), gfx_get_clip(void *), gfx_set_clip(int, int, int, int);
extern unsigned char g_ui_screen, g_click_defer_pending, g_opt_double_click_speed; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_cb_clip_row0, g_cb_clip_col0, g_cb_clip_row1, g_cb_clip_col1;
#undef pf_ticks
#include <i86.h>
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
extern void pagestack_push(int);
extern void *res_get(int, int);
extern unsigned char g_cursor_item_image[], g_cursor_save_under[][0x400]; extern unsigned char g_mouse[2];
extern void pf_video_copy_page(int);
extern short g_cursor[2];
#include "world.h"
#include "records.h"
extern void pagestack_push(int);
extern void *res_get(int, int);
extern unsigned char g_cursor_item_image[], g_cursor_save_under[][CURSOR_SAVE_SIZE]; extern unsigned char g_mouse[2];
extern short g_cursor[2];
#include "records.h"
extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern short g_cursor_busy; extern unsigned char g_cursor_save_under[][CURSOR_SAVE_SIZE];
#include "records.h"
#define pf_video_copy_page ((void (*)(unsigned char))pf_video_copy_page)   /* STANDIN: byte-argument prototype cast, reproduces the original call code */
#define pagestack_push ((void (*)(unsigned char))pagestack_push)   /* STANDIN: byte-argument prototype cast, reproduces the original call code */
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
/* @fragment CODE2:m29c80:10 */

#undef pf_video_copy_page
#undef pagestack_push
/* A click started on the border of the 3D view: set the view-zone flag (refined by mouse_click_move). */

void mouse_begin_view_click(void) { g_view_zone_active = 1; }

/* The left button is held at (x, y) (row, column): on the movement panel (compass) the zone under the pointer
   sets the movement intent (g_move_intent_a / _b, from the zone table); on one of the 8 zones around the 3D view
   it sets the intent and the speed limit of the movement axes, scaled by the distance from the view edge, and
   remembers the zone (g_view_zone_active = 3 + index) so the pointer is kept inside it.  The intent requested by the
   keyboard handler is applied (input_drain, step 3.2b) right before the click writes it. */
struct click_zone { short x0, y0, x1, y1, intent_a, intent_b; };
extern struct click_zone g_move_panel_zones[7], g_view_click_zones[8];


extern void input_drain(void);
void mouse_click_move(int x, int y)
{
    int i;
    if (!g_view_zone_active && x >= MOVE_PANEL_ROW0 && x <= MOVE_PANEL_ROW1 && y >= MOVE_PANEL_COL0 && y <= MOVE_PANEL_COL1) {
        g_move_panel_active = 1;
        for (i = 0; i < 7; i++) {
            if (x >= g_move_panel_zones[i].x0 && x <= g_move_panel_zones[i].x1 && y >= g_move_panel_zones[i].y0 && y <= g_move_panel_zones[i].y1) {
                input_drain();      /* step 3.2b: a key's request is applied before the click overwrites it, as before */
                g_move_intent_a = g_move_panel_zones[i].intent_a;
                g_move_intent_b = g_move_panel_zones[i].intent_b;
                return;
            }
        }
    } else if (g_view_zone_active && x >= 4 && x < 0x104 && y >= 0x11 && y < 0x120) {
        g_view_zone_active = 1;
        for (i = 0; i < 8; i++) {
            if (x >= g_view_click_zones[i].x0 && x <= g_view_click_zones[i].x1 && y >= g_view_click_zones[i].y0 && y <= g_view_click_zones[i].y1) {
                input_drain();
                g_move_intent_a = g_view_click_zones[i].intent_a;
                g_move_intent_b = g_view_click_zones[i].intent_b;
                switch (i) {
                case 0: move_set_limit(0, 0x56 - (x - 4)); move_set_limit(1, 0x56 - (y - 0x20)); break;
                case 1: move_set_limit(0, 0x56 - (x - 4)); break;
                case 2: move_set_limit(0, 0x56 - (x - 4)); move_set_limit(1, 0x56 - (0x120 - y)); break;
                case 3: move_set_limit(1, 0x56 - (y - 0x20)); break;
                case 4: move_set_limit(1, 0x56 - (0x120 - y)); break;
                case 5: move_set_limit(2, 0x56 - y + 0x20); break;
                case 6: move_set_limit(0, 0x56 - (0x104 - x)); break;
                case 7: move_set_limit(2, 0x56 - (0x120 - y)); break;
                }
                g_view_zone_active = i + 3;
                return;
            }
        }
    }
}

/* Read the mouse as movement input for this frame (sets g_move_forward, g_move_turn, g_move_strafe).  The
   button state goes to g_mouse.buttons.  In captured mouse-look mode the motion counters (INT 33h function 0Bh)
   give the forward speed (vertical motion) and the turn speed (horizontal motion); holding the right button
   turns the forward axis into a growing drag value (-8 per frame), clamped to +-0xa0.  In pointer mode there is no
   motion; the left button runs mouse_click_move, releasing both buttons ends the held zones.  Without a mouse all three are 0. */
#include "records.h"
#define mouse_read_status ((short *(*)(void))mouse_read_status)   /* STANDIN: prototype cast, reproduces the original call code */
extern short g_cursor[2];
extern unsigned char g_mouse[2];



short mickeys(void);
#pragma aux mickeys = 0xb8 0x0b 0x00 0x00 0x00 0xcd 0x33 value [dx] modify [eax];
short mickeys_y(void);
#pragma aux mickeys_y = value [cx];
void mouse_poll_move_input(void)
{
    if (CURSOR_REC.enabled) {
        sys_poll_quit();
        if (CURSOR_REC.enabled) MOUSE_REC.buttons = *mouse_read_status();
        if (!g_mouse_pointer_mode) {
            g_move_forward = mickeys();
            g_move_turn = mickeys_y();
            g_move_strafe = 0;
            if (MOUSE_REC.buttons & 2) {
                if (!g_mouse_turn_accum) g_mouse_turn_accum = g_move_forward;
                g_mouse_turn_accum -= 8;
                g_move_forward = g_mouse_turn_accum;
            } else g_mouse_turn_accum = 0;
            if (g_move_forward < -0xa0) g_move_forward = -0xa0;
            if (g_move_forward > 0xa0) g_move_forward = 0xa0;
            return;
        }
        g_move_turn = 0;
        g_move_forward = 0;
        g_move_strafe = 0;
        if (MOUSE_REC.buttons) {
            if (MOUSE_REC.buttons & 1) mouse_click_move(MOUSE_REC.x, MOUSE_REC.y);
        } else {
            g_move_panel_active = 0;
            if (g_view_zone_active) {
                g_view_zone_active = 0;
                move_reset_limits();
            }
        }
        return;
    }
    g_move_turn = 0;
    g_move_forward = 0;
    g_move_strafe = 0;
}
