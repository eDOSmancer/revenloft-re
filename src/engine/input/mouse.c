/* @modular CODE1 */
extern void mouse_on_event(int event, int buttons, int row, int col, short *extra);   /* the logic half, below */
extern void pf_host_mouse(int event, int buttons, int row, int col, short *extra);   /* step 3.13: the platform's host table */
extern short g_cursor_draw_depth;
extern short g_cursor_drawn_y;
extern short g_cursor_drawn_x;
extern struct MCUR g_cursor;
extern struct SREGS g_mouse_sregs;
extern union REGS g_mouse_regs_in;
extern union REGS g_mouse_regs_out;
extern struct CSAVE g_cursor_clip_save;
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
#define g_vmode_last_rect (*(struct CRECT *)&g_vmode.last_x)
struct CRECT { short x, y, w, h; };   /* a rectangle */

struct CSAVE { int x1, x2, y1, y2; struct CRECT save; };   /* clip rectangle (gfx_get_clip) and the saved last-draw rectangle */
extern struct CSAVE g_cursor_clip_save;
struct MCUR { short buttons, y, x, on; char img[522]; };   /* button state, pointer position, mouse present, cursor image */
extern struct MCUR g_cursor;

extern void gfx_get_clip(int *);

/* C entry of the INT 33h callback (step 3.2a: the driver half): called by the assembler stub mouse_callback_stub
   (private stack, VGA state saved) with the event mask, the button state, y (the driver's horizontal coordinate,
   0..0x27e) and x (the driver's vertical coordinate) and the position words of the SWIFT device; passes the event on
   to mouse_on_event with the position in screen coordinates (row = x, col = y / 2), through the platform's host table
   (pf_host_mouse, step 3.13: this is the platform's half; docs/refactor/reclass.csv). */
void mouse_event_callback(int event, int buttons, int y, int x, short *swift_pos)
{
    pf_host_mouse(event, buttons, x, y >> 1, swift_pos);
}
/* @modular CODE1 */

/* The mouse event (step 3.2a: the logic half of the handler; see src/engine/input/hwevent.c): with a SWIFT device (mouse_is_swift)
   row and col are computed from its two position words (range -0x1fc0..0x1fc0, scaled to the screen with rounding).
   When the cursor is drawn (draw depth >= 1) and no page flip is in progress, a changed position makes it erase and
   redraw the cursor with the full screen as clip rectangle (clip and last-draw rectangle are saved around the
   redraw); the new button state is recorded either way.  The cursor record keeps the row in .x and the column in .y. */
void mouse_on_event(int event, int buttons, int row, int col, short *swift_pos)
{
    if (mouse_is_swift()) {
        row = ((swift_pos[1] + 0x1fc0) * CURSOR_MAX_X + 0x1fa0) / 0x3f40;
        col = ((swift_pos[0] + 0x1fc0) * CURSOR_MAX_Y + 0x1fa0) / 0x3f40;
    }
    if (g_cursor_draw_depth >= 1 && !g_cursor_busy) {
        if (g_cursor_drawn_x != row || g_cursor_drawn_y != col) {
            g_cursor.x = row;
            g_cursor.y = col;
            g_cursor.buttons = buttons;
            g_cursor_clip_save.save.x = g_vmode_last_rect.x;
            g_cursor_clip_save.save.y = g_vmode_last_rect.y;
            g_cursor_clip_save.save.w = g_vmode_last_rect.w;
            g_cursor_clip_save.save.h = g_vmode_last_rect.h;
            gfx_get_clip(&g_cursor_clip_save.x1);
            gfx_set_clip(0, 0, CURSOR_MAX_X, CURSOR_MAX_Y);
            cursor_hide();
            cursor_show();
            gfx_set_clip(g_cursor_clip_save.x1, g_cursor_clip_save.y1, g_cursor_clip_save.x2, g_cursor_clip_save.y2);
            g_vmode_last_rect.x = g_cursor_clip_save.save.x;
            g_vmode_last_rect.y = g_cursor_clip_save.save.y;
            g_vmode_last_rect.w = g_cursor_clip_save.save.w;
            g_vmode_last_rect.h = g_cursor_clip_save.save.h;
        }
        g_cursor.buttons = buttons;
    }
}
/* @modular CODE2 */
extern void mouse_on_event(int event, int buttons, int row, int col, short *extra);   /* the logic half, below */
extern void pf_host_mouse(int event, int buttons, int row, int col, short *extra);   /* step 3.13: the platform's host table */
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
#define SWIFT_THRESHOLD 1000            /* axis deflection that counts as a key press */
#define MOVE_PANEL_ROW0 0x124           /* the movement panel (compass): rows 0x124..0x187, columns 0x7e..0xc3 */
#define MOVE_PANEL_ROW1 0x187
#define MOVE_PANEL_COL0 0x7e
#define MOVE_PANEL_COL1 0xc3
extern unsigned pf_ticks(void); extern void ui_click_push(int, int, int);
extern unsigned char g_click_defer_pending; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_clock_running, g_game_clock;
/* @fragment CODE2:m29c80:3 */

/* Callback of the mouse driver (INT 33h function 0Ch), called for every mouse event with the event mask,
   the button state and the driver position (driver_x is halved to the 0..319 range; the game's "row" is the
   driver's y, 0..399).  Step 3.2a: this is the C entry of the driver half (behind the stub mouse_callback_stub); it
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
#define pf_ticks ((int (*)(void))pf_ticks)   /* STANDIN: prototype cast, reproduces the original call code */
extern unsigned char g_mouse[2]; extern struct clip_rect g_last_clip_row;
extern int mouse_is_swift(void); extern void ui_click_push(int, int, int), kbd_held_remove(int), kbd_held_add(int), gfx_get_clip(void *), gfx_set_clip(int, int, int, int);

extern unsigned char g_ui_screen, g_click_defer_pending, g_opt_double_click_speed; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_cb_clip_row0, g_cb_clip_col0, g_cb_clip_row1, g_cb_clip_col1;
#pragma aux mouse_event_callback modify exact [eax gs];
void mouse_event_callback(int event_mask, int buttons, int driver_x, int driver_y, short *swift)
{
    pf_host_mouse(event_mask, buttons, driver_y, driver_x >> 1, swift);
}
/* @modular CODE2 */
/* step 3.12: the end of a held click is the game's business too (src/game/ui/pointer.c: move_reset_limits) */
struct pointer_game_ops { int (*target_at)(int row, int col); void (*held_click_ended)(void); };
extern struct pointer_game_ops g_pointer_game_ops;
extern void input_post_move(int);   /* step 3.2b: a SWIFT axis key requests its movement intent (src/engine/input/queue.c) */
extern unsigned clock_ticks(void);  /* step 3.3: the engine clock (src/engine/core/engclock.c) */

/* The mouse event (step 3.2a: the logic half of the handler; see src/engine/input/hwevent.c), position in screen coordinates (row
   0..399, col 0..319): what mouse_event_callback above describes, from the SWIFT position and axes on. */
void mouse_on_event(int event_mask, int buttons, int row, int col, short *swift)
{
    int tmp, event_rest;
    tmp = mouse_is_swift();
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
            kbd_held_remove(SCAN_UP);
            kbd_held_remove(SCAN_DOWN);
            if (swift[3] < -SWIFT_THRESHOLD) { kbd_held_add(SCAN_UP); input_post_move(SCAN_UP); }
            if (swift[3] > SWIFT_THRESHOLD) { kbd_held_add(SCAN_DOWN); input_post_move(SCAN_DOWN); }
        }
        if (event_mask & 0x4000) {
            kbd_held_remove(SCAN_HOME);
            kbd_held_remove(SCAN_PAGE_UP);
            if (swift[5] < -SWIFT_THRESHOLD) { kbd_held_add(SCAN_PAGE_UP); input_post_move(SCAN_PAGE_UP); }
            if (swift[5] > SWIFT_THRESHOLD) { kbd_held_add(SCAN_HOME); input_post_move(SCAN_HOME); }
        }
        if (event_mask & 0x2000) {
            kbd_held_remove(SCAN_END);
            kbd_held_remove(SCAN_PAGE_DOWN);
            if (swift[4] > SWIFT_THRESHOLD) { kbd_held_add(SCAN_END); input_post_move(SCAN_END); }
            if (swift[4] < -SWIFT_THRESHOLD) { kbd_held_add(SCAN_PAGE_DOWN); input_post_move(SCAN_PAGE_DOWN); }
        }
    }
    if (MOUSE_REC.on >= 1 && g_mouse_pointer_mode == 1 && !g_cursor_busy) {
        if (MOUSE_REC.x != row || MOUSE_REC.y != col) {
            g_mouse_cb_buttons = buttons;
            g_cb_saved_clip_x = g_last_clip_row.x;
            g_cb_saved_clip_y = g_last_clip_row.y;
            g_cb_saved_clip_w = g_last_clip_row.w;
            g_mouse_cb_row = row;
            g_cb_saved_clip_h = g_last_clip_row.h;
            g_mouse_cb_col = col;
            gfx_get_clip(&g_cb_clip_row0);
            gfx_set_clip(0, 0, 0x18f, 0x13f);
            cursor_hide();
            cursor_show();
            gfx_set_clip(g_cb_clip_row0, g_cb_clip_row1, g_cb_clip_col0, g_cb_clip_col1);
            g_last_clip_row.x = g_cb_saved_clip_x;
            g_last_clip_row.y = g_cb_saved_clip_y;
            g_last_clip_row.w = g_cb_saved_clip_w;
            g_last_clip_row.h = g_cb_saved_clip_h;
        }
        g_mouse_cb_buttons = buttons;
        if (!MOUSE_REC.x) g_menu_request = 1;
    }
}
/* @fragment CODE1:m150c0:3 */

/* Installs the platform's mouse callback (which enters mouse_event_callback) for the events in the mask
   `event_mask` (pf_mouse_install_callback). */
#include "pf_input.h"

void mouse_install_handler(int event_mask) { pf_mouse_install_callback(event_mask); }
/* @fragment CODE2:m29c80:4 */

#undef pf_ticks
/* Install the platform's mouse callback (which enters mouse_event_callback) for the events in event_mask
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
extern short g_cursor[2];
extern unsigned char g_mouse[2];
void *memmove(void *, const void *, unsigned);
extern int mouse_present(void); extern void mouse_set_range_y(int, int), mouse_set_range_x(int, int), mouse_set_pos(int, int), gfx_set_clip(int, int, int, int); extern char *mouse_read_status(void); extern void *res_get(int, int);
extern short g_mouse_cb_buttons, g_mouse_cb_row, g_mouse_cb_col; extern unsigned char g_cursor_save_rects[]; extern unsigned char g_gfx_show_page, g_cursor_shapes[]; extern int g_res_base_hud;
void mouse_init_cursor(void)
{
    int i, j; char *status; void *shapes; short pos_x, pos_y;
    CURSOR_REC.enabled = mouse_present();
    if (CURSOR_REC.enabled) {
        mouse_set_range_y(0, 0x18f);
        mouse_set_range_x(0, 0x27e);
        mouse_set_pos(0xc8, 0xa0);
        status = mouse_read_status();
        MOUSE_REC.on = 0;
        g_mouse_cb_buttons = 0;
        MOUSE_REC.buttons = 0;
        CURSOR_REC.sprite = -1;
        CURSOR_REC.held_item = -1;
        CURSOR_REC.held_identified = 0;
        pos_x = *(short *)(status + 6);
        pos_y = *(short *)(status + 4);
        g_mouse_cb_row = pos_x;
        g_mouse_cb_col = pos_y;
        MOUSE_REC.y = pos_y;
        MOUSE_REC.page = g_gfx_show_page;
        MOUSE_REC.x = pos_x;
        for (i = 0; i < 2; i++)
            for (j = 0; j < 4; j++) *(short *)((char *)&g_cursor_save_rects + (i * 8 + j * 2)) = -1;
        shapes = res_get(g_res_base_hud + RES_CURSOR_SHAPES, 0);
        memmove(g_cursor_shapes, shapes, CURSOR_SHAPES_SIZE);
        gfx_set_clip(0, 0, 0x18f, 0x13f);
        mouse_install_handler(0xffff);
    }
}

extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern int mouse_present(void); extern void mouse_set_range_y(int, int), mouse_set_range_x(int, int), mouse_set_pos(int, int), gfx_set_clip(int, int, int, int); extern char *mouse_read_status(void); extern void *res_get(int, int);
extern short g_mouse_cb_buttons, g_mouse_cb_row, g_mouse_cb_col; extern unsigned char g_cursor_save_rects[]; extern unsigned char g_gfx_show_page, g_cursor_shapes[]; extern int g_res_base_hud;

extern void mouse_reset(void);
/* With a mouse present: hide the cursor if it is shown, then reset the mouse driver. */
void mouse_refresh_cursor(void)
{
    if (CURSOR_REC.enabled) {
        if (MOUSE_REC.on) cursor_hide();
        mouse_reset();
    }
}

/* Poll the mouse: the button state goes to g_mouse.buttons; returns its left and right button bits (0 without a mouse).
   Also lets the quit key be handled (sys_poll_quit). */
#include "records.h"
#define mouse_read_status ((short *(*)(void))mouse_read_status)   /* STANDIN: prototype cast, reproduces the original call code */
extern short g_cursor[2];
extern unsigned char g_mouse[2];


int mouse_poll_buttons(void)
{
    sys_poll_quit();
    if (CURSOR_REC.enabled) {
        short *status = mouse_read_status();
        MOUSE_REC.buttons = *status;
        return *status & 3;
    }
    return 0;
}

#undef mouse_read_status
#include "records.h"
extern unsigned char g_mouse[2];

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
        mouse_set_pos(g_mouse_saved_row, g_mouse_saved_col);
        MOUSE_REC.x = g_mouse_saved_row;
        MOUSE_REC.y = g_mouse_saved_col;
    } else {
        g_mouse_saved_row = MOUSE_REC.x;
        g_mouse_saved_col = MOUSE_REC.y;
    }
    pf_mouse_get_motion(&drow, &dcol);
    cursor_show();
}
/* @modular CODE2 */
#include "records.h"
extern short g_cursor[2];
#include "world.h"
void *memmove(void *, const void *, unsigned);
 extern void *res_get(int, int);
/* @fragment CODE2:m29c80:6 */

/* Return the pointer position and button state of the last mouse callback in *out_x, *out_y and *out_buttons.
   While the movement panel (rows 0x124..0x187, columns 0x7e..0xc3) or a view-border zone (rows 4..0x103, columns
   0x11..0x11f) is being held, the pointer is kept inside that area and set back with mouse_set_pos; returns 1 then.
   On other screens the held states are cleared. */

extern unsigned char g_ui_screen; extern short g_move_panel_active, g_view_zone_active, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons;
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
            mouse_set_pos(g_mouse_cb_row, g_mouse_cb_col);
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
                mouse_set_pos(x, y);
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
