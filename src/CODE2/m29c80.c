#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char g_clock_state_stack[16];
/* BSS end */
#include "c2clock.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2pf.h"
#include "c2view.h"
#include "c2world.h"
/* Game clock, mouse driver interface and mouse cursor.  Entry points: clock_tick_hook (timer), the clock
   state stack, mouse_event_callback (called by the mouse driver), mouse_init_cursor, the cursor show/hide pair
   (cursor_show, cursor_hide, cursor_hide_at), the page flips that keep the cursor intact (gfx_page_show*,
   gfx_page_copy_region*) and mouse_poll_move_input (mouse movement as walking input).
   The cursor is a 32 x 16 pixel shape drawn directly into video memory; the pixels under it are saved per page
   (g_cursor_save_under) and put back when it is hidden.  Show and hide nest: g_mouse.on counts the shows. */
/* STANDIN: the cursor record and the mouse record are defined here as their first member's bytes followed by the
   members other modules name as scalars (g_held_item, g_mouse_col, g_mouse_buttons ...); this module reads them
   as records through the first symbol's address, which gives the same code as a record declaration. */
#define CURSOR_REC (*(struct cursor_state *)g_cursor)
#define MOUSE_REC (*(struct mouse_state *)g_mouse)
#define CURSOR_WIDTH 0x20               /* the cursor shape: 32 x 16 pixels */
#define CURSOR_HEIGHT 0x10
#define CURSOR_SAVE_SIZE 0x400          /* bytes saved under the cursor, per page */
#define CURSOR_ITEM_IMAGE_SIZE 0x20a    /* g_cursor_item_image */
#define CURSOR_SHAPES_SIZE 0x1614       /* g_cursor_shapes */
#define RES_CURSOR_SHAPES 0x2f          /* resource of the cursor shapes, from g_res_base_hud */
#define ITEM_TYPE_SIZE 0x41             /* bytes of one item type record */
#define ITEM_TYPE_SPRITE 0x2d           /* offset of its icon resource number */
#define SCAN_HOME 0x47                  /* keyboard scan codes the Swift device presses */
#define SCAN_UP 0x48
#define SCAN_PAGE_UP 0x49
#define SCAN_END 0x4f
#define SCAN_DOWN 0x50
#define SCAN_PAGE_DOWN 0x51
#define SWIFT_THRESHOLD 1000            /* axis deflection that counts as a key press */
#define MOVE_PANEL_ROW0 0x124           /* the movement panel (compass): rows 0x124..0x187, columns 0x7e..0xc3 */
#define MOVE_PANEL_ROW1 0x187
#define MOVE_PANEL_COL0 0x7e
#define MOVE_PANEL_COL1 0xc3
/* Timer interrupt hook, once per raw tick: runs a deferred click (see mouse_event_callback) once its deadline has
   passed, and counts the game clock while it is running. */
extern unsigned pf_ticks(void); extern void ui_click_push(int, int, int);
extern unsigned char g_click_defer_pending; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_clock_running, g_game_clock;
void clock_tick_hook(void)
{
    if (g_click_defer_pending) {
        if (pf_ticks() > g_click_defer_deadline) {
            ui_click_push(g_click_defer_row, g_click_defer_col, 2);
            g_click_defer_pending = 0;
        }
    }
    if (g_clock_running) g_game_clock++;
}

/* The game clock in ticks (0x438 ticks per game hour); it only counts while the clock runs. */
int clock_game_ticks(void) { return g_game_clock; }

/* Push the clock's running flag onto a stack of 14 entries and set it to `running` (non-zero: the clock counts).
   Used to freeze the game clock during level changes and menus; ignored when the stack is full. */
void clock_state_push(int running)
{
    if (g_clock_state_depth < 14) {
        g_clock_state_stack[g_clock_state_depth] = g_clock_running;
        g_clock_state_depth++;
        g_clock_running = running;
    }
}

/* Restore the running flag saved by the last clock_state_push (nothing when the stack is empty). */
void clock_state_pop(void)
{
    if (g_clock_state_depth) g_clock_running = g_clock_state_stack[--g_clock_state_depth];
}

/* Callback of the mouse driver (INT 33h function 0Ch), called for every mouse event with the event mask,
   the button state and the driver position (driver_x is halved to the 0..319 range; the game's "row" is the
   driver's y, 0..399).  On a SWIFT / Cyberman device the position is computed from the device record `swift`
   instead and its three axes are turned into cursor key presses (scan codes 0x47..0x51).  Releasing all buttons
   ends a held movement-panel or view-border click.  In pointer mode a right button press in the lower part of the
   screen (row > 0x113) is held back for the double-click time (g_opt_double_click_speed ticks): a second press
   within that time is queued as a double click (flag 8), otherwise clock_tick_hook queues it later as a single
   click (flag 2).  Other left/right presses are queued with ui_click_push.  Finally the cursor is moved to the
   new position (the clip rectangle is saved around the redraw) and moving it to row 0 asks for the game menu.
   The pragma makes it save every register except eax (it is called from an interrupt stub). */
#include "records.h"
#define pf_ticks ((int (*)(void))pf_ticks)   /* STANDIN: prototype cast, reproduces the original call code */
extern unsigned char g_mouse[2]; extern struct clip_rect g_last_clip_row;
extern int mouse_is_swift(void); extern void move_reset_limits(void), ui_click_push(int, int, int), kbd_held_remove(int), kbd_held_add(int), gfx_get_clip(void *), gfx_set_clip(int, int, int, int);

extern unsigned char g_ui_screen, g_click_defer_pending, g_opt_double_click_speed; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_cb_clip_row0, g_cb_clip_col0, g_cb_clip_row1, g_cb_clip_col1;
#pragma aux mouse_event_callback modify exact [eax gs];
void mouse_event_callback(int event_mask, int buttons, int driver_x, int driver_y, short *swift)
{
    int tmp, event_rest;
    tmp = mouse_is_swift();
    driver_x >>= 1;
    if (tmp) {
        driver_y = ((swift[1] + 0x1fc0) * 0x18f + 0x1fa0) / 0x3f40;
        driver_x = ((swift[0] + 0x1fc0) * 0x13f + 0x1fa0) / 0x3f40;
    }
    if (!(buttons & 3)) {
        g_move_panel_active = 0;
        g_view_zone_active = 0;
        move_reset_limits();
    }
    if (!g_ui_screen && g_mouse_pointer_mode == 1 && (event_mask & 8) && driver_y > 0x113) {
        event_rest = event_mask & ~8;
        if (!g_click_defer_pending) {
            g_click_defer_pending = 1;
            tmp = pf_ticks();
            event_mask = event_rest;
            g_click_defer_row = driver_y;
            g_click_defer_col = driver_x;
            g_click_defer_deadline = tmp + g_opt_double_click_speed;
        } else if ((unsigned)pf_ticks() < g_click_defer_deadline) {
            ui_click_push(g_click_defer_row, g_click_defer_col, 8);
            g_click_defer_pending = 0;
            event_mask = event_rest;
        }
    }
    if (g_mouse_pointer_mode == 1 && (event_mask & 0xa)) ui_click_push(driver_y, driver_x, buttons);
    if (event_mask & 0xff80) {
        if (event_mask & 0x1000) {
            kbd_held_remove(SCAN_UP);
            kbd_held_remove(SCAN_DOWN);
            if (swift[3] < -SWIFT_THRESHOLD) kbd_held_add(SCAN_UP);
            if (swift[3] > SWIFT_THRESHOLD) kbd_held_add(SCAN_DOWN);
        }
        if (event_mask & 0x4000) {
            kbd_held_remove(SCAN_HOME);
            kbd_held_remove(SCAN_PAGE_UP);
            if (swift[5] < -SWIFT_THRESHOLD) kbd_held_add(SCAN_PAGE_UP);
            if (swift[5] > SWIFT_THRESHOLD) kbd_held_add(SCAN_HOME);
        }
        if (event_mask & 0x2000) {
            kbd_held_remove(SCAN_END);
            kbd_held_remove(SCAN_PAGE_DOWN);
            if (swift[4] > SWIFT_THRESHOLD) kbd_held_add(SCAN_END);
            if (swift[4] < -SWIFT_THRESHOLD) kbd_held_add(SCAN_PAGE_DOWN);
        }
    }
    if (MOUSE_REC.on >= 1 && g_mouse_pointer_mode == 1 && !g_cursor_busy) {
        if (MOUSE_REC.x != driver_y || MOUSE_REC.y != driver_x) {
            g_mouse_cb_buttons = buttons;
            g_cb_saved_clip_x = g_last_clip_row.x;
            g_cb_saved_clip_y = g_last_clip_row.y;
            g_cb_saved_clip_w = g_last_clip_row.w;
            g_mouse_cb_row = driver_y;
            g_cb_saved_clip_h = g_last_clip_row.h;
            g_mouse_cb_col = driver_x;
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

#undef pf_ticks
/* Install mouse_callback_stub as the mouse driver's event handler for the events in event_mask (INT 33h, function 0Ch). */
#include <i86.h>
extern union REGS g_dos_regs_in, g_dos_regs_out; extern struct SREGS g_dos_sregs;

#pragma aux mouse_install_handler modify [eax];
void mouse_install_handler(int event_mask)
{
    void (__far *handler)() = mouse_callback_stub;
    g_dos_regs_in.w.ax = 0xc;
    g_dos_regs_in.w.cx = event_mask;
    g_dos_regs_in.x.edx = FP_OFF(handler);
    g_dos_sregs.es = FP_SEG(handler);
    int386x(0x33, &g_dos_regs_in, &g_dos_regs_out, &g_dos_sregs);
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

void mouse_motion(void);
#pragma aux mouse_motion = 0xb8 0x0b 0x00 0x00 0x00 0xcd 0x33 modify [eax ecx edx];
/* Switch between pointer mode and captured mouse-look mode (g_mouse_pointer_mode 1 / 0).  Entering pointer
   mode puts the pointer back where it was when it was captured; leaving it saves the position.  Reads the
   motion counters once (INT 33h function 0Bh) to reset them. */
void mouse_toggle_capture(void)
{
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
    mouse_motion();
    cursor_show();
}

/* Make item type `item` the item carried on the cursor (-1: none): the cursor shows the item's icon (sprite
   field of the item type) instead of the arrow, loaded into g_cursor_item_image; `identified` says whether the
   item's magic is known. */
#include "records.h"
extern short g_cursor[2];
#include "world.h"
void *memmove(void *, const void *, unsigned);
 extern void *res_get(int, int);
extern unsigned char g_cursor_item_image[];  
void cursor_set_held_item(short item, unsigned char identified)
{
    void *image;
    cursor_hide();
    CURSOR_REC.held_identified = 0;
    CURSOR_REC.sprite = CURSOR_REC.held_item = item;
    if (item != -1) {
        CURSOR_REC.sprite = *(short *)(((char *)g_item_types) + item * ITEM_TYPE_SIZE + ITEM_TYPE_SPRITE);
        CURSOR_REC.held_identified = identified;
        image = res_get(CURSOR_REC.sprite, 1);
        memmove(g_cursor_item_image, image, CURSOR_ITEM_IMAGE_SIZE);
    }
    cursor_show();
}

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
        move_reset_limits();
    }
    *out_x = g_mouse_cb_row;
    *out_y = g_mouse_cb_col;
    *out_buttons = g_mouse_cb_buttons;
    return clamped;
}

/* Show video page `page`; with the cursor shown, draw it on the new page and take it off the old one, so no
   cursor flickers or stays behind. */
#include "records.h"
extern short g_cursor[2];
extern unsigned char g_mouse[2];


void gfx_page_show(int page)
{
    int cursor_x, cursor_y;
    if (CURSOR_REC.enabled && MOUSE_REC.on >= 1) {
        g_cursor_busy = 1;
        cursor_x = MOUSE_REC.x;
        MOUSE_REC.on = 0;
        cursor_y = MOUSE_REC.y;
        MOUSE_REC.page = page;
        cursor_show();
        gfx_set_show_page(page);
        MOUSE_REC.page = page ^ 1;
        cursor_hide_at(cursor_x, cursor_y);
        MOUSE_REC.on = 1;
        g_cursor_busy = 0;
    } else {
        gfx_set_show_page(page);
    }
    MOUSE_REC.page = page;
}

/* Show video page `page` with the cursor carrying `item` (`identified`: its magic is known), as gfx_page_show, but also
   copy the page to the other page and its saved cursor background along, so both pages show the same picture.
   STANDIN: `other_page` is an int local holding page ^ 1; it reproduces the original code generation. */
#include "world.h"
#include "records.h"
void *memmove(void *, const void *, unsigned);
extern void pagestack_push(int);
extern void *res_get(int, int);

extern unsigned char g_cursor_item_image[], g_cursor_save_under[][0x400]; extern unsigned char g_mouse[2];
extern void pf_video_copy_page(int);
extern short g_cursor[2];
void gfx_page_show_with_item(int page, short item, unsigned char identified)
{
    int cursor_x, cursor_y; int other_page; void *image;
    if (CURSOR_REC.enabled && MOUSE_REC.on >= 1) {
        g_cursor_busy = 1;
        if (item != CURSOR_REC.held_item) {
            CURSOR_REC.held_item = item;
            CURSOR_REC.sprite = item;
            if (item != -1) {
                CURSOR_REC.sprite = *(short *)(((char *)g_item_types) + item * ITEM_TYPE_SIZE + ITEM_TYPE_SPRITE);
                image = res_get(CURSOR_REC.sprite, 1);
                memmove(g_cursor_item_image, image, CURSOR_ITEM_IMAGE_SIZE);
            }
        }
        CURSOR_REC.held_identified = identified;
        cursor_x = MOUSE_REC.x;
        MOUSE_REC.on = 0;
        cursor_y = MOUSE_REC.y;
        MOUSE_REC.page = page;
        cursor_show();
        gfx_set_show_page(page);
        pagestack_push(page);
        other_page = page ^ 1;
        pf_video_copy_page(other_page);
        MOUSE_REC.page = page ^ 1;
        memmove(g_cursor_save_under[other_page], g_cursor_save_under[page], CURSOR_SAVE_SIZE);
        cursor_hide_at(cursor_x, cursor_y);
        pagestack_pop();
        MOUSE_REC.on = 1;
        g_cursor_busy = 0;
        MOUSE_REC.page = page;
    } else {
        gfx_set_show_page(page);
        pagestack_push(page);
        pf_video_copy_page(page ^ 1);
        MOUSE_REC.page = page ^ 1;
        pagestack_pop();
    }
}

/* Show video page `page` and copy the region (x, y, w, h) of it to the other page, with the cursor carrying
   `item` (`identified`: magic known); the cursor background saved for the page is copied along. */
#include "world.h"
#include "records.h"
void *memmove(void *, const void *, unsigned);
extern void pagestack_push(int);
extern void *res_get(int, int);

extern unsigned char g_cursor_item_image[], g_cursor_save_under[][CURSOR_SAVE_SIZE]; extern unsigned char g_mouse[2];
extern short g_cursor[2];
void gfx_page_copy_region_with_item(int page, short item, unsigned char identified, int x, int y, int w, int h)
{
    void *image; int cursor_x; int cursor_y; int other_page;
    if (CURSOR_REC.enabled && 1 <= MOUSE_REC.on) {
        g_cursor_busy = 1;
        if (CURSOR_REC.held_item != item) {
            CURSOR_REC.held_item = item;
            CURSOR_REC.sprite = item;
            if (item != -1) {
                CURSOR_REC.sprite = *(short *)(((char *)g_item_types) + item * ITEM_TYPE_SIZE + ITEM_TYPE_SPRITE);
                image = res_get(CURSOR_REC.sprite, 1);
                memmove(g_cursor_item_image, image, CURSOR_ITEM_IMAGE_SIZE);
            }
        }
        CURSOR_REC.held_identified = identified;
        cursor_x = MOUSE_REC.x;
        cursor_y = MOUSE_REC.y;
        MOUSE_REC.on = 0;
        MOUSE_REC.page = page;
        cursor_show();
        gfx_set_show_page(page);
        pagestack_push(page);
        other_page = page ^ 1;
        pf_video_copy_rect(other_page, x, y, x, y, w, h);
        MOUSE_REC.page = 1 ^ page;
        memmove(g_cursor_save_under[other_page], g_cursor_save_under[page], CURSOR_SAVE_SIZE);
        cursor_hide_at(cursor_x, cursor_y);
        pagestack_pop();
        MOUSE_REC.page = page;
        MOUSE_REC.on = 1;
        g_cursor_busy = 0;
    } else {
        gfx_set_show_page(page);
        pagestack_push(page);
        pf_video_copy_rect(1 ^ page, x, y, x, y, w, h);
        MOUSE_REC.page = 1 ^ page;
        pagestack_pop();
    }
}

/* Copy the region (x, y, w, h) of video page `page` to the other page.  When the cursor (32 x 16 pixels) overlaps the
   region it is drawn on the page first and its saved background copied along, so the copy contains no half cursor. */
#include "records.h"
extern short g_cursor[2];
extern unsigned char g_mouse[2];
void *memmove(void *, const void *, unsigned);

extern short g_cursor_busy; extern unsigned char g_cursor_save_under[][CURSOR_SAVE_SIZE];
void gfx_page_copy_region(int page, int x, int y, int w, int h)
{
    int cursor_x, cursor_y, saved_page;
    if (CURSOR_REC.enabled && MOUSE_REC.on >= 1) {
        cursor_x = MOUSE_REC.x;
        g_cursor_busy = 1;
        if (cursor_x + 0x20 < x || cursor_x > x + w || (cursor_y = MOUSE_REC.y) + 0x10 < y || cursor_y > y + h) {
            pf_video_copy_rect(page ^ 1, x, y, x, y, w, h);
        } else {
            saved_page = MOUSE_REC.page;
            MOUSE_REC.on--;
            MOUSE_REC.page = page;
            cursor_show();
            pf_video_copy_rect(page ^ 1, x, y, x, y, w, h);
            memmove(g_cursor_save_under[page ^ 1], g_cursor_save_under[page], CURSOR_SAVE_SIZE);
            cursor_hide_at(cursor_x, cursor_y);
            MOUSE_REC.on++;
            MOUSE_REC.page = saved_page;
        }
        g_cursor_busy = 0;
    } else {
        pf_video_copy_rect(page ^ 1, x, y, x, y, w, h);
    }
}

/* Copy the shown page to the other page (the page stack keeps the draw page) while the cursor background copy
   follows it.  With the cursor shown it is hidden on the way and the show count raised again. */
#include "records.h"
#define pf_video_copy_page ((void (*)(unsigned char))pf_video_copy_page)   /* STANDIN: byte-argument prototype cast, reproduces the original call code */
#define pagestack_push ((void (*)(unsigned char))pagestack_push)   /* STANDIN: byte-argument prototype cast, reproduces the original call code */
extern short g_cursor[2];
extern unsigned char g_mouse[2];
void *memmove(void *, const void *, unsigned);

extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][CURSOR_SAVE_SIZE];
void gfx_page_show_back(void)
{
    int saved_page;
    if (CURSOR_REC.enabled && MOUSE_REC.on >= 1) {
        g_cursor_busy = 1;
        saved_page = MOUSE_REC.page;
        pagestack_push(g_gfx_show_page);
        pf_video_copy_page(g_gfx_show_page ^ 1);
        MOUSE_REC.page = g_gfx_show_page ^ 1;
        memmove(g_cursor_save_under[MOUSE_REC.page], g_cursor_save_under[saved_page], CURSOR_SAVE_SIZE);
        cursor_hide();
        pagestack_pop();
        g_cursor_busy = 0;
        MOUSE_REC.on++;
        MOUSE_REC.page = saved_page;
    } else {
        pagestack_push(g_gfx_show_page);
        pf_video_copy_page(g_gfx_show_page ^ 1);
        pagestack_pop();
    }
}

extern short g_cursor[2];
extern unsigned char g_mouse[2];

extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][CURSOR_SAVE_SIZE];

extern void gfx_put_block(unsigned char *, int, int, int, int); 
/* Undo one cursor_show; when the count reaches zero the saved background is put back over the cursor. */
void cursor_hide(void)
{
    if (!CURSOR_REC.enabled) return;
    if (--MOUSE_REC.on) return;
    pagestack_push(MOUSE_REC.page);
    gfx_put_block(g_cursor_save_under[MOUSE_REC.page], MOUSE_REC.x, MOUSE_REC.y, CURSOR_WIDTH, CURSOR_HEIGHT);
    pagestack_pop();
}

extern short g_cursor[2];
extern unsigned char g_mouse[2];

extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][0x400];

/* cursor_hide for a cursor that is at position (cursor_x, cursor_y) instead of the one in g_mouse. */
void cursor_hide_at(int cursor_x, int cursor_y)
{
    if (!CURSOR_REC.enabled) return;
    if (--MOUSE_REC.on) return;
    pagestack_push(MOUSE_REC.page);
    gfx_put_block(g_cursor_save_under[MOUSE_REC.page], cursor_x, cursor_y, CURSOR_WIDTH, CURSOR_HEIGHT);
    pagestack_pop();
}

extern short g_cursor[2];
extern unsigned char g_mouse[2];

extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][0x400];

extern void gfx_draw_image_clipped(int, int, int, unsigned char *); extern short g_view_zone_active; extern unsigned char g_cursor_shapes[], g_cursor_item_image[];
 extern void gfx_get_block(void *, int, int, int, int); extern int view_target_at_cursor(int, int);
extern short g_cursor_shapes_enabled;
/* Show the mouse cursor (nested: only the first show draws).  The first show clamps the pointer position
   (mouse_get_clamped), saves the 32 x 16 pixels under it and draws the shape for the spot under the pointer
   (view_target_at_cursor: 2 = shape 1, 1 = shape 2; the item icon over the arrow while an item is carried; the
   arrow shape of a view-border zone while one is held; otherwise the normal arrow), unless cursor shapes are switched off.
   NOTE: this function is defined here, after cursor_hide_at, on purpose: mouse_toggle_capture ends in a call of
   it, which the compiler turns into a jump, and the layout of the code depends on the order of the definitions. */
void cursor_show(void)
{
    int target;
    if (!CURSOR_REC.enabled) return;
    if (!MOUSE_REC.on) {
        pagestack_push(MOUSE_REC.page);
        mouse_get_clamped(&MOUSE_REC.x, &MOUSE_REC.y, &MOUSE_REC.buttons);
        gfx_get_block(g_cursor_save_under[MOUSE_REC.page], MOUSE_REC.x, MOUSE_REC.y, CURSOR_WIDTH, CURSOR_HEIGHT);
        target = view_target_at_cursor(MOUSE_REC.x, MOUSE_REC.y);
        if (g_cursor_shapes_enabled) {
            if (target == 2) gfx_draw_image_clipped(1, MOUSE_REC.x, MOUSE_REC.y, g_cursor_shapes);
            else if (target == 1) gfx_draw_image_clipped(2, MOUSE_REC.x, MOUSE_REC.y, g_cursor_shapes);
            else if (CURSOR_REC.sprite != -1) {
                gfx_draw_image_clipped(0, MOUSE_REC.x, MOUSE_REC.y, g_cursor_shapes);
                gfx_draw_image_clipped(0, MOUSE_REC.x, MOUSE_REC.y, g_cursor_item_image);
            } else if (g_view_zone_active >= 3) gfx_draw_image_clipped(g_view_zone_active, MOUSE_REC.x, MOUSE_REC.y, g_cursor_shapes);
            else gfx_draw_image_clipped(0, MOUSE_REC.x, MOUSE_REC.y, g_cursor_shapes);
        }
        pagestack_pop();
    }
    MOUSE_REC.on++;
}

#undef pf_video_copy_page
#undef pagestack_push
/* A click started on the border of the 3D view: set the view-zone flag (refined by mouse_click_move). */

void mouse_begin_view_click(void) { g_view_zone_active = 1; }

/* The left button is held at (x, y) (row, column): on the movement panel (compass) the zone under the pointer
   sets the movement intent (g_move_intent_a / _b, from the zone table); on one of the 8 zones around the 3D view
   it sets the intent and the speed limit of the movement axes, scaled by the distance from the view edge, and
   remembers the zone (g_view_zone_active = 3 + index) so the pointer is kept inside it. */
struct click_zone { short x0, y0, x1, y1, intent_a, intent_b; };
extern struct click_zone g_move_panel_zones[7], g_view_click_zones[8];


void mouse_click_move(int x, int y)
{
    int i;
    if (!g_view_zone_active && x >= MOVE_PANEL_ROW0 && x <= MOVE_PANEL_ROW1 && y >= MOVE_PANEL_COL0 && y <= MOVE_PANEL_COL1) {
        g_move_panel_active = 1;
        for (i = 0; i < 7; i++) {
            if (x >= g_move_panel_zones[i].x0 && x <= g_move_panel_zones[i].x1 && y >= g_move_panel_zones[i].y0 && y <= g_move_panel_zones[i].y1) {
                g_move_intent_a = g_move_panel_zones[i].intent_a;
                g_move_intent_b = g_move_panel_zones[i].intent_b;
                return;
            }
        }
    } else if (g_view_zone_active && x >= 4 && x < 0x104 && y >= 0x11 && y < 0x120) {
        g_view_zone_active = 1;
        for (i = 0; i < 8; i++) {
            if (x >= g_view_click_zones[i].x0 && x <= g_view_click_zones[i].x1 && y >= g_view_click_zones[i].y0 && y <= g_view_click_zones[i].y1) {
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
