/* @modular CODE1 */
extern void pf_host_mouse(int event, int buttons, int row, int col, short *extra);   /* step 3.13: the platform's host table */
extern short g_cursor_draw_depth;
extern short g_cursor_drawn_y;
extern short g_cursor_drawn_x;
/* @fragment CODE1:m150c0:2 */
#include "c1chgen.h"
#include "c1cursor.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
/* Mouse pointer drawing of the title / character creation program: the handler behind the INT 33h
   callback, and the cursor sprite drawn with save-under on the two video pages (cursor_show / cursor_hide,
   and the page flip / copy variants that keep the cursor correct). Main entry points: cursor_init,
   cursor_show, cursor_hide, cursor_poll_buttons, cursor_flip_page, cursor_shutdown.
   Coordinates: the game's x runs along the 400-line axis (the driver's vertical coordinate) and y along
   the 320-wide axis (the driver's horizontal coordinate divided by 2). The cursor sprite is 0x20 x 0x10
   pixels; its save-under buffers (one per video page) are 0x400 bytes. */
#define CURSOR_MAX_X 0x18f /* last x (driver vertical range 0..399) */
#define CURSOR_MAX_Y 0x13f /* last y (320 columns) */
#include "pfcodes.h"
#include "vmode.h"
#define g_vmode_show_page (g_vmode.show_page)


/* pf_mouse_event_callback: src/platform/dos/mousedrv.c (lane 4.M1) */
/* @modular CODE1 */

/* The mouse event (step 3.2a: the logic half of the handler; see src/engine/input/hwevent.c): with a SWIFT device (pf_mouse_is_swift)
   row and col are computed from its two position words (range -0x1fc0..0x1fc0, scaled to the screen with rounding).
   When the cursor is drawn (draw depth >= 1) and no page flip is in progress, a changed position makes it erase and
   redraw the cursor with the full screen as clip rectangle (clip and last-draw rectangle are saved around the
   redraw); the new button state is recorded either way.  The cursor record keeps the row in .x and the column in .y. */
void mouse_on_event(int event, int buttons, int row, int col, short *swift_pos)
{
    (void)event;
    if (pf_mouse_is_swift()) {
        row = ((swift_pos[1] + 0x1fc0) * CURSOR_MAX_X + 0x1fa0) / 0x3f40;
        col = ((swift_pos[0] + 0x1fc0) * CURSOR_MAX_Y + 0x1fa0) / 0x3f40;
    }
    if (g_cursor_draw_depth >= 1 && !g_cursor_busy) {
        if (g_cursor_drawn_x != row || g_cursor_drawn_y != col) {
            g_cursor.x = row;
            g_cursor.y = col;
            g_cursor.buttons = buttons;
            g_cursor_clip_save.save.x = g_vmode.last_x;
            g_cursor_clip_save.save.y = g_vmode.last_y;
            g_cursor_clip_save.save.w = g_vmode.last_w;
            g_cursor_clip_save.save.h = g_vmode.last_h;
            gfx_get_clip(&g_cursor_clip_save.x1);
            gfx_set_clip(0, 0, CURSOR_MAX_X, CURSOR_MAX_Y);
            cursor_hide();
            cursor_show();
            gfx_set_clip(g_cursor_clip_save.x1, g_cursor_clip_save.y1, g_cursor_clip_save.x2, g_cursor_clip_save.y2);
            g_vmode.last_x = g_cursor_clip_save.save.x;
            g_vmode.last_y = g_cursor_clip_save.save.y;
            g_vmode.last_w = g_cursor_clip_save.save.w;
            g_vmode.last_h = g_cursor_clip_save.save.h;
        }
        g_cursor.buttons = buttons;
    }
}
#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131 (lane 6.O; include/engpad.h): the pointer of CODE.1's screens put at (row, col) for the game pad, as the mouse
   event moves it (mouse_on_event: the cursor taken off and put on again with the full screen as clip rectangle); the
   driver's pointer goes there too.  CODE.1 has no click ring: mouse_pad_queue does nothing. */
void mouse_pad_place(int row, int col)
{
    if (row < 0) row = 0;
    if (row > CURSOR_MAX_X) row = CURSOR_MAX_X;
    if (col < 0) col = 0;
    if (col > CURSOR_MAX_Y) col = CURSOR_MAX_Y;
    if (g_cursor.x == row && g_cursor.y == col && g_cursor_drawn_x == row && g_cursor_drawn_y == col) return;
    if (pf_mouse_present()) pf_mouse_set_pos(row, col);
    if (g_cursor_draw_depth >= 1 && !g_cursor_busy) {
        g_cursor.x = (short)row;
        g_cursor.y = (short)col;
        g_cursor_clip_save.save.x = g_vmode.last_x;
        g_cursor_clip_save.save.y = g_vmode.last_y;
        g_cursor_clip_save.save.w = g_vmode.last_w;
        g_cursor_clip_save.save.h = g_vmode.last_h;
        gfx_get_clip(&g_cursor_clip_save.x1);
        gfx_set_clip(0, 0, CURSOR_MAX_X, CURSOR_MAX_Y);
        cursor_hide();
        cursor_show();
        gfx_set_clip(g_cursor_clip_save.x1, g_cursor_clip_save.y1, g_cursor_clip_save.x2, g_cursor_clip_save.y2);
        g_vmode.last_x = g_cursor_clip_save.save.x;
        g_vmode.last_y = g_cursor_clip_save.save.y;
        g_vmode.last_w = g_cursor_clip_save.save.w;
        g_vmode.last_h = g_cursor_clip_save.save.h;
    } else {
        g_cursor.x = (short)row; g_cursor.y = (short)col;
        g_cursor_drawn_x = (short)row; g_cursor_drawn_y = (short)col;
    }
}
void mouse_pad_queue(int row, int col, int buttons) { (void)row; (void)col; (void)buttons; }
void mouse_pad_buttons(int buttons) { if (buttons) g_cursor.buttons = (short)(g_cursor.buttons | buttons); }
void mouse_pad_idle(void) { }           /* lane 6.P: CODE.1's cursor is not hidden for the pad */
#endif
/* @modular CODE2 */
#include "c2state.h"
extern void pf_host_mouse(int event, int buttons, int row, int col, short *extra);   /* step 3.13: the platform's host table */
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
#include "c2res.h"
#include "rescodes.h"
#define SWIFT_THRESHOLD 1000            /* axis deflection that counts as a key press */
#define MOVE_PANEL_ROW0 0x124           /* the movement panel (compass): rows 0x124..0x187, columns 0x7e..0xc3 */
#define MOVE_PANEL_ROW1 0x187
#define MOVE_PANEL_COL0 0x7e
#define MOVE_PANEL_COL1 0xc3
extern void ui_click_push(int, int, int);
extern unsigned char g_click_defer_pending; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_clock_running, g_game_clock;
/* @fragment CODE2:m29c80:3 */

/* Callback of the mouse driver (INT 33h function 0Ch), called for every mouse event with the event mask,
   the button state and the driver position (driver_x is halved to the 0..319 range; the game's "row" is the
   driver's y, 0..399).  Step 3.2a: this is the C entry of the driver half (behind the stub pf_mouse_callback_stub); it
   passes the event on in screen coordinates to mouse_on_event (through the platform's host table, pf_host_mouse,
   since step 3.13: the platform's half, docs/refactor/reclass.csv), which does the rest described here.  On a SWIFT /
   Cyberman device the position is computed from the device record `swift` instead and its three axes are turned
   into cursor key presses (scan codes 0x47..0x51).  Releasing all buttons ends a held movement-panel or view-border
   click.  In pointer mode a right button press in the lower part of the screen (row > 0x113) is held back for the
   double-click time (g_opt_double_click_speed ticks): a second press within that time is queued as a double click
   (flag 8), otherwise clock_tick_hook queues it later as a single click (flag 2).  Other left/right presses are
   queued with ui_click_push.  Finally the cursor is moved to the new position (the clip rectangle is saved around
   the redraw) and moving it to row 0 asks for the game menu.
   The pragma makes it save every register except eax (it is called from an interrupt stub). */
#include "records.h"
extern int pf_mouse_is_swift(void); extern void ui_click_push(int, int, int), pf_key_held_remove(int), pf_key_held_add(int), gfx_set_clip(int, int, int, int);

extern unsigned char g_click_defer_pending, g_opt_double_click_speed; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_cb_clip_row0, g_cb_clip_col0, g_cb_clip_row1, g_cb_clip_col1;
/* pf_mouse_event_callback: src/platform/dos/mousedrv.c (lane 4.M1) */
/* @modular CODE2 */
/* step 3.12: the end of a held click is the game's business too (src/game/ui/pointer.c: move_reset_limits) */
struct pointer_game_ops { int (*target_at)(int row, int col); void (*held_click_ended)(void); };
extern struct pointer_game_ops g_pointer_game_ops;
extern unsigned clock_ticks(void);  /* step 3.3: the engine clock (src/engine/core/engclock.c) */

#include "fixes.h"
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md; docs/REFACTOR.md 6.7 "Status: 6.D"): the mouse event in two parts.  mouse_on_click is the
   button part - the end of a held click, the deferred right click and the double click, the click ring, the SWIFT axes
   as cursor keys (held list, movement intent) - which the input ring's drain applies on the main side
   (src/engine/input/queue.c); mouse_follow is the cursor part, which stays in the driver's callback, inside the stub's
   save and restore of the video state (drawing it per frame would make it lag): the cursor drawn at the new position
   with the clip rectangle saved around it, the callback's button word and position (g_mouse_cb_*) and the game-menu
   request at row 0.  The platform's callback enters mouse_on_driver (sys_register_hooks), which records the button part
   (input_rec_mouse) and draws; mouse_on_event runs both parts at once, as the original did. */
extern void input_rec_mouse(int, int, int, int, short *);

/* The button part of a mouse event, position in screen coordinates; axes: the SWIFT record's words 3..5 (read only for
   an axis event, mask 0x1000 / 0x2000 / 0x4000). */
void mouse_on_click(int event_mask, int buttons, int row, int col, short *axes)
{
    int tmp, event_rest;
    if (!(buttons & 3)) {
        g_move_panel_active = 0;
        g_view_zone_active = 0;
        g_pointer_game_ops.held_click_ended();
    }
    if (!g_ui_screen && g_mouse_pointer_mode == 1 && (event_mask & 8) && row > 0x113) {
        event_rest = event_mask & ~8;
        if (!g_click_defer_pending) {
            g_click_defer_pending = 1;
            tmp = clock_ticks();
            event_mask = event_rest;
            g_click_defer_row = row;
            g_click_defer_col = col;
            g_click_defer_deadline = tmp + g_opt_double_click_speed;
        } else if (clock_ticks() < g_click_defer_deadline) {
            ui_click_push(g_click_defer_row, g_click_defer_col, 8);
            g_click_defer_pending = 0;
            event_mask = event_rest;
        }
    }
    if (g_mouse_pointer_mode == 1 && (event_mask & 0xa)) ui_click_push(row, col, buttons);
    if (event_mask & 0xff80) {
        if (event_mask & 0x1000) {
            pf_key_held_remove(SCAN_UP);
            pf_key_held_remove(SCAN_DOWN);
            if (axes[0] < -SWIFT_THRESHOLD) { pf_key_held_add(SCAN_UP); input_post_move(SCAN_UP); }
            if (axes[0] > SWIFT_THRESHOLD) { pf_key_held_add(SCAN_DOWN); input_post_move(SCAN_DOWN); }
        }
        if (event_mask & 0x4000) {
            pf_key_held_remove(SCAN_HOME);
            pf_key_held_remove(SCAN_PAGE_UP);
            if (axes[2] < -SWIFT_THRESHOLD) { pf_key_held_add(SCAN_PAGE_UP); input_post_move(SCAN_PAGE_UP); }
            if (axes[2] > SWIFT_THRESHOLD) { pf_key_held_add(SCAN_HOME); input_post_move(SCAN_HOME); }
        }
        if (event_mask & 0x2000) {
            pf_key_held_remove(SCAN_END);
            pf_key_held_remove(SCAN_PAGE_DOWN);
            if (axes[1] > SWIFT_THRESHOLD) { pf_key_held_add(SCAN_END); input_post_move(SCAN_END); }
            if (axes[1] < -SWIFT_THRESHOLD) { pf_key_held_add(SCAN_PAGE_DOWN); input_post_move(SCAN_PAGE_DOWN); }
        }
    }
}

/* The cursor part of a mouse event (in the callback). */
static void mouse_follow(int buttons, int row, int col)
{
    if (pnt->mouse.on >= 1 && g_mouse_pointer_mode == 1 && !g_cursor_busy) {
        if (pnt->mouse.x != row || pnt->mouse.y != col) {
            g_mouse_cb_buttons = buttons;
            g_cb_saved_clip_x = vid->last_clip.x;
            g_cb_saved_clip_y = vid->last_clip.y;
            g_cb_saved_clip_w = vid->last_clip.w;
            g_mouse_cb_row = row;
            g_cb_saved_clip_h = vid->last_clip.h;
            g_mouse_cb_col = col;
            gfx_get_clip(&g_cb_clip_row0);
            gfx_set_clip(0, 0, 0x18f, 0x13f);
            cursor_hide();
            cursor_show();
            gfx_set_clip(g_cb_clip_row0, g_cb_clip_row1, g_cb_clip_col0, g_cb_clip_col1);
            vid->last_clip.x = g_cb_saved_clip_x;
            vid->last_clip.y = g_cb_saved_clip_y;
            vid->last_clip.w = g_cb_saved_clip_w;
            vid->last_clip.h = g_cb_saved_clip_h;
        }
        g_mouse_cb_buttons = buttons;
        if (!pnt->mouse.x) g_menu_request = 1;
    }
}

/* The mouse event, both parts at once (the original's handler). */
void mouse_on_event(int event_mask, int buttons, int row, int col, short *swift)
{
    if (pf_mouse_is_swift()) {
        row = ((swift[1] + 0x1fc0) * 0x18f + 0x1fa0) / 0x3f40;
        col = ((swift[0] + 0x1fc0) * 0x13f + 0x1fa0) / 0x3f40;
    }
    mouse_on_click(event_mask, buttons, row, col, swift + 3);
    mouse_follow(buttons, row, col);
}

/* The mouse event as the driver's callback delivers it: the button part recorded for the drain, the cursor drawn. */
void mouse_on_driver(int event_mask, int buttons, int row, int col, short *swift)
{
    if (pf_mouse_is_swift()) {
        row = ((swift[1] + 0x1fc0) * 0x18f + 0x1fa0) / 0x3f40;
        col = ((swift[0] + 0x1fc0) * 0x13f + 0x1fa0) / 0x3f40;
    }
    input_rec_mouse(event_mask, buttons, row, col, swift + 3);
    mouse_follow(buttons, row, col);
}
#else

/* The mouse event (step 3.2a: the logic half of the handler; see src/engine/input/hwevent.c), position in screen coordinates (row
   0..399, col 0..319): what pf_mouse_event_callback above describes, from the SWIFT position and axes on. */
void mouse_on_event(int event_mask, int buttons, int row, int col, short *swift)
{
    int tmp, event_rest;
    tmp = pf_mouse_is_swift();
    if (tmp) {
        row = ((swift[1] + 0x1fc0) * 0x18f + 0x1fa0) / 0x3f40;
        col = ((swift[0] + 0x1fc0) * 0x13f + 0x1fa0) / 0x3f40;
    }
    if (!(buttons & 3)) {
        g_move_panel_active = 0;
        g_view_zone_active = 0;
        g_pointer_game_ops.held_click_ended();
    }
    if (!g_ui_screen && g_mouse_pointer_mode == 1 && (event_mask & 8) && row > 0x113) {
        event_rest = event_mask & ~8;
        if (!g_click_defer_pending) {
            g_click_defer_pending = 1;
            tmp = clock_ticks();
            event_mask = event_rest;
            g_click_defer_row = row;
            g_click_defer_col = col;
            g_click_defer_deadline = tmp + g_opt_double_click_speed;
        } else if (clock_ticks() < g_click_defer_deadline) {
            ui_click_push(g_click_defer_row, g_click_defer_col, 8);
            g_click_defer_pending = 0;
            event_mask = event_rest;
        }
    }
    if (g_mouse_pointer_mode == 1 && (event_mask & 0xa)) ui_click_push(row, col, buttons);
    if (event_mask & 0xff80) {
        if (event_mask & 0x1000) {
            pf_key_held_remove(SCAN_UP);
            pf_key_held_remove(SCAN_DOWN);
            if (swift[3] < -SWIFT_THRESHOLD) { pf_key_held_add(SCAN_UP); input_post_move(SCAN_UP); }
            if (swift[3] > SWIFT_THRESHOLD) { pf_key_held_add(SCAN_DOWN); input_post_move(SCAN_DOWN); }
        }
        if (event_mask & 0x4000) {
            pf_key_held_remove(SCAN_HOME);
            pf_key_held_remove(SCAN_PAGE_UP);
            if (swift[5] < -SWIFT_THRESHOLD) { pf_key_held_add(SCAN_PAGE_UP); input_post_move(SCAN_PAGE_UP); }
            if (swift[5] > SWIFT_THRESHOLD) { pf_key_held_add(SCAN_HOME); input_post_move(SCAN_HOME); }
        }
        if (event_mask & 0x2000) {
            pf_key_held_remove(SCAN_END);
            pf_key_held_remove(SCAN_PAGE_DOWN);
            if (swift[4] > SWIFT_THRESHOLD) { pf_key_held_add(SCAN_END); input_post_move(SCAN_END); }
            if (swift[4] < -SWIFT_THRESHOLD) { pf_key_held_add(SCAN_PAGE_DOWN); input_post_move(SCAN_PAGE_DOWN); }
        }
    }
    if (pnt->mouse.on >= 1 && g_mouse_pointer_mode == 1 && !g_cursor_busy) {
        if (pnt->mouse.x != row || pnt->mouse.y != col) {
            g_mouse_cb_buttons = buttons;
            g_cb_saved_clip_x = vid->last_clip.x;
            g_cb_saved_clip_y = vid->last_clip.y;
            g_cb_saved_clip_w = vid->last_clip.w;
            g_mouse_cb_row = row;
            g_cb_saved_clip_h = vid->last_clip.h;
            g_mouse_cb_col = col;
            gfx_get_clip(&g_cb_clip_row0);
            gfx_set_clip(0, 0, 0x18f, 0x13f);
            cursor_hide();
            cursor_show();
            gfx_set_clip(g_cb_clip_row0, g_cb_clip_row1, g_cb_clip_col0, g_cb_clip_col1);
            vid->last_clip.x = g_cb_saved_clip_x;
            vid->last_clip.y = g_cb_saved_clip_y;
            vid->last_clip.w = g_cb_saved_clip_w;
            vid->last_clip.h = g_cb_saved_clip_h;
        }
        g_mouse_cb_buttons = buttons;
        if (!pnt->mouse.x) g_menu_request = 1;
    }
}
#endif
/* @fragment CODE1:m150c0:3 */

/* Installs the platform's mouse callback (which enters pf_mouse_event_callback) for the events in the mask
   `event_mask` (pf_mouse_install_callback). */
#include "pf_input.h"

void mouse_install_handler(int event_mask) { pf_mouse_install_callback(event_mask); }
/* @fragment CODE2:m29c80:4 */

/* Install the platform's mouse callback (which enters pf_mouse_event_callback) for the events in event_mask
   (pf_mouse_install_callback). */
#include "pf_input.h"

#pragma aux mouse_install_handler modify [eax];
void mouse_install_handler(int event_mask)
{
    pf_mouse_install_callback(event_mask);
}

/* Initialise the mouse and the cursor state when a mouse is present: set the driver's position range, put the
   pointer at the centre, mark the cursor as not shown (on = 0) with no held item, remember the page on show,
   clear the save rectangles, load the cursor shape table (resource base + 0x2f), set the clip rectangle to the
   whole screen and install the event handler for all events. */
#include "records.h"
#include <string.h>
extern int pf_mouse_present(void); extern void pf_mouse_set_range_y(int, int), pf_mouse_set_range_x(int, int), pf_mouse_set_pos(int, int), gfx_set_clip(int, int, int, int);
extern short g_mouse_cb_buttons, g_mouse_cb_row, g_mouse_cb_col;
void mouse_init_cursor(void)
{
    int i; short *status; void *shapes; short pos_x, pos_y;
    pnt->cursor.enabled = pf_mouse_present();
    if (pnt->cursor.enabled) {
        pf_mouse_set_range_y(0, 0x18f);
        pf_mouse_set_cols(0, 0x13f);
        pf_mouse_set_pos(0xc8, 0xa0);
        status = pf_mouse_read_status();
        pnt->mouse.on = 0;
        g_mouse_cb_buttons = 0;
        pnt->mouse.buttons = 0;
        pnt->cursor.sprite = -1;
        pnt->cursor.held_item = -1;
        pnt->cursor.held_identified = 0;
        pos_x = status[3];
        pos_y = status[2];
        g_mouse_cb_row = pos_x;
        g_mouse_cb_col = pos_y;
        pnt->mouse.y = pos_y;
        pnt->mouse.page = vid->show_page;
        pnt->mouse.x = pos_x;
        for (i = 0; i < 2; i++) {
            pnt->save_rects[i].x = -1;
            pnt->save_rects[i].y = -1;
            pnt->save_rects[i].w = -1;
            pnt->save_rects[i].h = -1;
        }
        shapes = res_get(gd->res_base_hud + RES_CURSOR_SHAPES, 0);
        memmove(pnt->shapes, shapes, CURSOR_SHAPES_SIZE);
        gfx_set_clip(0, 0, 0x18f, 0x13f);
        mouse_install_handler(0xffff);
    }
}

/* With a mouse present: hide the cursor if it is shown, then reset the mouse driver. */
void mouse_refresh_cursor(void)
{
    if (pnt->cursor.enabled) {
        if (pnt->mouse.on) cursor_hide();
        pf_mouse_reset();
    }
}

/* Poll the mouse: the button state goes to g_mouse.buttons; returns its left and right button bits (0 without a mouse).
   Also lets the quit key be handled (sys_poll_quit). */
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131 (lane 6.O; include/engpad.h): the game pad's buttons as the mouse's - A the left one, B the right one, or what
   the screen open makes of them (src/engine/input/events.c epad_mouse_buttons, a step of the pad in the wait) */
#include "engpad.h"
int mouse_poll_buttons(void)
{
    int pad = g_epad_buttons_hook ? g_epad_buttons_hook(1) : 0;
    sys_poll_quit();
    if (pnt->cursor.enabled) {
        short *status = pf_mouse_read_status();
        pnt->mouse.buttons = (short)(*status | pad);
        return (*status | pad) & 3;
    }
    if (pad) pnt->mouse.buttons = (short)pad;
    return pad & 3;
}
/* lane 6.O: the pointer the screens read put at (row, col) for the pad, as the mouse callback moves it (mouse_follow: the
   cursor taken off and put on again at the new place, the clip rectangle saved around it); the cursor is not drawn for
   the pad (cursor_set_suppressed) and the driver's pointer goes there too.  Never row 0 (the menu bar's request). */
extern void cursor_set_suppressed(int on);
static int mp_row = -1, mp_col;          /* lane 6.P: where mouse_pad_place last put the pointer (-1: the mouse has it) */
void mouse_pad_place(int row, int col)
{
    if (row < 1) row = 1;
    if (row > 0x18f) row = 0x18f;
    if (col < 0) col = 0;
    if (col > 0x13f) col = 0x13f;
    mp_row = row; mp_col = col;
    if (pnt->mouse.x == row && pnt->mouse.y == col && g_mouse_cb_row == row && g_mouse_cb_col == col) return;
    cursor_set_suppressed(1);
    if (pf_mouse_present()) pf_mouse_set_pos(row, col);
    g_mouse_cb_row = (short)row;
    g_mouse_cb_col = (short)col;
    if (pnt->mouse.on >= 1 && !g_cursor_busy) {
        g_cb_saved_clip_x = vid->last_clip.x;
        g_cb_saved_clip_y = vid->last_clip.y;
        g_cb_saved_clip_w = vid->last_clip.w;
        g_cb_saved_clip_h = vid->last_clip.h;
        gfx_get_clip(&g_cb_clip_row0);
        gfx_set_clip(0, 0, 0x18f, 0x13f);
        cursor_hide();
        cursor_show();
        gfx_set_clip(g_cb_clip_row0, g_cb_clip_row1, g_cb_clip_col0, g_cb_clip_col1);
        vid->last_clip.x = g_cb_saved_clip_x;
        vid->last_clip.y = g_cb_saved_clip_y;
        vid->last_clip.w = g_cb_saved_clip_w;
        vid->last_clip.h = g_cb_saved_clip_h;
    } else {                                    /* a cursor not shown (or busy): the place itself */
        pnt->mouse.x = (short)row;
        pnt->mouse.y = (short)col;
    }
}
/* lane 6.O: a click at (row, col) with the buttons queued as the mouse callback queues one (the 3D view, the inventory,
   the automap: ui_click_push) */
void mouse_pad_queue(int row, int col, int buttons) { ui_click_push(row, col, buttons); }
/* lane 6.O: the pad's buttons put into the pointer record as the cursor's show puts the callback's there (a screen that
   reads the record itself: the magnifying glass); a button the mouse holds stays */
void mouse_pad_buttons(int buttons) { if (buttons) pnt->mouse.buttons = (short)(pnt->mouse.buttons | buttons); }
/* lane 6.P: a step of a screen with the pad idle: a pointer the mouse moved since the pad put it is the mouse's - the cursor
   drawn again (docs/gamepad.md: the cursor shown at mouse input) */
void mouse_pad_idle(void)
{
    if (mp_row < 0 || (g_mouse_cb_row == mp_row && g_mouse_cb_col == mp_col)) return;
    mp_row = -1;
    cursor_set_suppressed(0);
}
#else
int mouse_poll_buttons(void)
{
    sys_poll_quit();
    if (pnt->cursor.enabled) {
        short *status = pf_mouse_read_status();
        pnt->mouse.buttons = *status;
        return *status & 3;
    }
    return 0;
}
#endif

extern short g_mouse_pointer_mode; extern int g_mouse_saved_row, g_mouse_saved_col;

#include "pf_input.h"
/* Switch between pointer mode and captured mouse-look mode (g_mouse_pointer_mode 1 / 0).  Entering pointer
   mode puts the pointer back where it was when it was captured; leaving it saves the position.  Reads the
   motion counters once (pf_mouse_get_motion) to reset them. */
void mouse_toggle_capture(void)
{
    int drow, dcol;
    cursor_hide();
    g_mouse_pointer_mode ^= 1;
    if (g_mouse_pointer_mode == 1) {
        pf_mouse_set_pos(g_mouse_saved_row, g_mouse_saved_col);
        pnt->mouse.x = g_mouse_saved_row;
        pnt->mouse.y = g_mouse_saved_col;
    } else {
        g_mouse_saved_row = pnt->mouse.x;
        g_mouse_saved_col = pnt->mouse.y;
    }
    pf_mouse_get_motion(&drow, &dcol);
    cursor_show();
}
/* @modular CODE2 */
#include "world.h"
/* @fragment CODE2:m29c80:6 */

/* Return the pointer position and button state of the last mouse callback in *out_x, *out_y and *out_buttons.
   While the movement panel (rows 0x124..0x187, columns 0x7e..0xc3) or a view-border zone (rows 4..0x103, columns
   0x11..0x11f) is being held, the pointer is kept inside that area and set back with pf_mouse_set_pos; returns 1 then.
   On other screens the held states are cleared. */

extern short g_move_panel_active, g_view_zone_active, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons;
int mouse_get_clamped(short *out_x, short *out_y, short *out_buttons)
{
    int clamped, x, y;
    clamped = 0;
    if (g_ui_screen == 0) {
        if (g_move_panel_active) {
            if (g_mouse_cb_row < MOVE_PANEL_ROW0) g_mouse_cb_row = 0x124;
            else if (g_mouse_cb_row > MOVE_PANEL_ROW1) g_mouse_cb_row = 0x187;
            if (g_mouse_cb_col < MOVE_PANEL_COL0) g_mouse_cb_col = 0x7e;
            else if (g_mouse_cb_col > MOVE_PANEL_COL1) g_mouse_cb_col = 0xc3;
            pf_mouse_set_pos(g_mouse_cb_row, g_mouse_cb_col);
            clamped = 1;
        }
        if (g_view_zone_active) {
            x = g_mouse_cb_row;
            y = g_mouse_cb_col;
            if (x < 4) x = 4;
            else if (x >= 0x104) x = 0x103;
            if (y < 0x11) y = 0x11;
            else if (y >= 0x120) y = 0x11f;
            if (g_mouse_cb_row != x || g_mouse_cb_col != y) {
                pf_mouse_set_pos(x, y);
                g_mouse_cb_row = x;
                g_mouse_cb_col = y;
            }
            clamped = 1;
        }
    } else {
        g_move_panel_active = 0;
        g_view_zone_active = 0;
        g_pointer_game_ops.held_click_ended();
    }
    *out_x = g_mouse_cb_row;
    *out_y = g_mouse_cb_col;
    *out_buttons = g_mouse_cb_buttons;
    return clamped;
}
