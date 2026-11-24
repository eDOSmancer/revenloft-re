/* @modular CODE2 */
#include "bssalign.h"
#include "c2clock.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2svc.h"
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
#include "records.h"
#include "world.h"
extern unsigned char g_mouse[2];
extern short g_cursor[2];
extern void *eng_mouse_read_status(void);
/* @fragment CODE2:m29c80:10 */

/* A click started on the border of the 3D view: set the view-zone flag (refined by mouse_click_move). */

void mouse_begin_view_click(void) { g_view_zone_active = 1; }

/* The left button is held at (x, y) (row, column): on the movement panel (compass) the zone under the pointer
   sets the movement intent (g_move_intent_a / _b, from the zone table); on one of the 8 zones around the 3D view
   it sets the intent and the speed limit of the movement axes, scaled by the distance from the view edge, and
   remembers the zone (g_view_zone_active = 3 + index) so the pointer is kept inside it.  The intent requested by the
   keyboard handler is applied (input_drain, step 3.2b) right before the click writes it. */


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
   button state goes to g_mouse.buttons.  In captured mouse-look mode the motion counters of the mouse
   (eng_mouse_get_motion) give the forward speed (vertical motion) and the turn speed (horizontal motion); holding the right button
   turns the forward axis into a growing drag value (-8 per frame), clamped to +-0xa0.  In pointer mode there is no
   motion; the left button runs mouse_click_move, releasing both buttons ends the held zones.  Without a mouse all three are 0. */
#include "c2svc.h"
void mouse_poll_move_input(void)
{
    int forward, turn;
    if (CURSOR_REC.enabled) {
        sys_poll_quit();
        if (CURSOR_REC.enabled) MOUSE_REC.buttons = *(short *)eng_mouse_read_status();   /* the first word of the driver's status record */
        if (!g_mouse_pointer_mode) {
            eng_mouse_get_motion(&forward, &turn);
            g_move_forward = forward;
            g_move_turn = turn;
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
