/* @modular CODE1 */
extern short g_cursor_draw_depth;
extern short g_cursor_drawn_buttons;
extern short g_cursor_drawn_y;
extern short g_cursor_drawn_x;
#include "c1chgen.h"
#include "c1cursor.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "pf_input.h"                  /* pf_mouse_set_cols (lane 5.X) */
#define CURSOR_MAX_X 0x18f /* last x (driver vertical range 0..399) */
#define CURSOR_MAX_Y 0x13f /* last y (320 columns) */
#include "pfcodes.h"
#include "c1res.h"
#include "vmode.h"
#define g_vmode_show_page (g_vmode.show_page)
#include <string.h>
void mouse_install_handler(int event_mask);
/* @fragment CODE1:m150c0:4 */

/* Stores the current pointer position and button state (as last set by the mouse handler) in *out_x,
   *out_y and *out_buttons. */
void cursor_get_state(short *out_x, short *out_y, short *out_buttons) { *out_x = g_cursor.x; *out_y = g_cursor.y; *out_buttons = g_cursor.buttons; }

/* Initialises the pointer when a mouse is present: sets the driver ranges (vertical 0..CURSOR_MAX_X,
   columns 0..0x13f), centres the pointer, takes its position from the status record, resets the draw
   state, copies the cursor image (resource base + 0x2f) into g_cursor, sets the full-screen clip and
   installs the event handler for all events (mask 0xffff). g_cursor.on records whether a mouse exists. */
extern void pf_mouse_set_range_y(int, int), pf_mouse_set_range_x(int, int), pf_mouse_set_pos(int, int), gfx_set_clip(int, int, int, int); extern short *pf_mouse_read_status(void); extern short g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_draw_depth, g_cursor_drawn_buttons;  extern int g_cursor_res_base; 
void cursor_init(void) { short *status; void *image; if (g_cursor.on = pf_mouse_present()) { pf_mouse_set_range_y(0, CURSOR_MAX_X); pf_mouse_set_cols(0, 0x13f); pf_mouse_set_pos(0xc8, 0xa0); status = pf_mouse_read_status(); g_cursor_drawn_x = g_cursor.x = status[3]; g_cursor_drawn_y = g_cursor.y = status[2]; g_cursor_draw_depth = 0; g_cursor.buttons = 0; g_cursor_drawn_buttons = 0; g_cursor_save.pg = g_vmode_show_page; image = res_get(g_cursor_res_base + 0x2f, 0); memmove(g_cursor.img, image, CURSOR_IMAGE_SIZE); gfx_set_clip(0, 0, CURSOR_MAX_X, CURSOR_MAX_Y); mouse_install_handler(0xffff); } }

/* Removes the cursor from the screen if it is drawn and resets the mouse driver (only with a mouse). */
extern short g_cursor_draw_depth;
void cursor_shutdown(void) { if (g_cursor.on) { if (g_cursor_draw_depth) cursor_hide(); pf_mouse_reset(); } }

/* Runs the quit check (sys_poll_quit), then reads the mouse status; returns the button bits (0 without a
   mouse) and also stores them in g_cursor_drawn_buttons. */
extern void sys_poll_quit(void); extern short *pf_mouse_read_status(void); extern short g_cursor_drawn_buttons;
#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131 (lane 6.O; include/engpad.h): the game pad's buttons as the mouse's (src/engine/input/events.c) */
#include "engpad.h"
int cursor_poll_buttons(void) { short *status; int pad = g_epad_buttons_hook ? g_epad_buttons_hook(1) : 0; sys_poll_quit(); if (g_cursor.on) { status = pf_mouse_read_status(); g_cursor_drawn_buttons = (short)(*status | pad); return *status | pad; } if (pad) g_cursor_drawn_buttons = (short)pad; return pad; }
#else
int cursor_poll_buttons(void) { short *status; sys_poll_quit(); if (g_cursor.on) { status = pf_mouse_read_status(); g_cursor_drawn_buttons = *status; return *status; } return 0; }
#endif

/* Makes video page `page` the shown page with the cursor on it: draws the cursor on `page`, selects it as
   the shown page, then erases the cursor from the other page (restoring its saved background); the cursor
   page is `page` and the draw depth 1 afterwards. Does nothing but the quit check without a mouse.
   The callers pass an int; the cursor page is its low byte. */
extern void sys_poll_quit(void); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
void cursor_flip_page(int page) { sys_poll_quit(); if (g_cursor.on) { g_cursor_busy = 1; g_cursor_save.pg = page; g_cursor_draw_depth = 0; cursor_show(); gfx_set_show_page(page); g_cursor_save.pg = (unsigned char)page ^ 1; cursor_hide(); g_cursor_save.pg = page; g_cursor_draw_depth = 1; g_cursor_busy = 0; } }

/* Like cursor_flip_page, but also copies the whole page `page` to the other page (page ^ 1) afterwards
   so that both hold the same picture, with the cursor save-under buffer copied along. */
#define g_cursor_save_under (g_cursor_save.buf)
extern void sys_poll_quit(void), pf_video_copy_page(int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy;
void cursor_flip_page_copy(int page) { sys_poll_quit(); if (g_cursor.on) { g_cursor_busy = 1; g_cursor_save.pg = page; g_cursor_draw_depth = 0; cursor_show(); gfx_set_show_page(page); pagestack_push(page); pf_video_copy_page(page ^ 1); g_cursor_save.pg = page ^ 1; memmove(g_cursor_save_under[page ^ 1], g_cursor_save_under[page], CURSOR_SAVE_SIZE); cursor_hide(); pagestack_pop(); g_cursor_save.pg = page; g_cursor_draw_depth = 1; g_cursor_busy = 0; } }

/* Like cursor_flip_page_copy, but copies only the rectangle (x, y, w, h) of page `page` to the other page. */
extern void sys_poll_quit(void), pf_video_copy_rect(int, int, int, int, int, int, int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy;
void cursor_flip_page_copy_rect(int page, int x, int y, int w, int h) { sys_poll_quit(); if (g_cursor.on) { g_cursor_busy = 1; g_cursor_save.pg = page; g_cursor_draw_depth = 0; cursor_show(); gfx_set_show_page(page); pagestack_push(page); pf_video_copy_rect(page ^ 1, x, y, x, y, w, h); g_cursor_save.pg = page ^ 1; memmove(g_cursor_save_under[page ^ 1], g_cursor_save_under[page], CURSOR_SAVE_SIZE); cursor_hide(); pagestack_pop(); g_cursor_save.pg = page; g_cursor_draw_depth = 1; g_cursor_busy = 0; } }

/* Copies the rectangle (x, y, w, h) from page `page` to the other page (page ^ 1). If the cursor box
   (0x20 x 0x10 at the last drawn position) does not overlap the rectangle this is a plain copy; otherwise
   the cursor is drawn into the source page first and the save-under buffer is carried to the other page,
   so both pages stay consistent. Does nothing without a mouse. */
extern void pf_video_copy_rect(int, int, int, int, int, int, int); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y; extern int g_cursor_busy; 
void cursor_copy_rect(int page, int x, int y, int w, int h) { int old_page; if (g_cursor.on) { g_cursor_busy = 1; if (g_cursor_drawn_x + CURSOR_WIDTH < x || g_cursor_drawn_x > x + w || g_cursor_drawn_y + CURSOR_HEIGHT < y || g_cursor_drawn_y > y + h) pf_video_copy_rect(page ^ 1, x, y, x, y, w, h); else { old_page = g_cursor_save.pg; g_cursor_save.pg = page; g_cursor_draw_depth--; cursor_show(); pf_video_copy_rect(page ^ 1, x, y, x, y, w, h); memmove(g_cursor_save_under[page ^ 1], g_cursor_save_under[page], CURSOR_SAVE_SIZE); cursor_hide(); g_cursor_save.pg = old_page; g_cursor_draw_depth++; } g_cursor_busy = 0; } }

/* Before a transition: copies the shown page to the other page and carries the cursor save-under buffer
   along, so both pages hold the same picture; the draw depth goes up by one. Does nothing without a mouse. */
extern void pf_video_copy_page(int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy;
void cursor_sync_pages(void) { int old_page; if (g_cursor.on) { old_page = g_cursor_save.pg; g_cursor_busy = 1; pagestack_push(g_vmode_show_page); pf_video_copy_page(g_vmode_show_page ^ 1); g_cursor_save.pg = g_vmode_show_page ^ 1; memmove(g_cursor_save_under[g_cursor_save.pg], g_cursor_save_under[old_page], CURSOR_SAVE_SIZE); cursor_hide(); pagestack_pop(); g_cursor_save.pg = old_page; g_cursor_busy = 0; g_cursor_draw_depth++; } }
/* @modular CODE2 */
#include "c2state.h"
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
#include "records.h"
#include "world.h"
#include <string.h>
extern void pf_video_copy_page(int);
/* @fragment CODE2:m29c80:5 */

/* Make item type `item` the item carried on the cursor (-1: none): the cursor shows the item's icon (sprite
   field of the item type) instead of the arrow, loaded into g_cursor_item_image; `identified` says whether the
   item's magic is known. */
void cursor_set_held_item(short item, unsigned char identified)
{
    void *image;
    cursor_hide();
    pnt->cursor.held_identified = 0;
    pnt->cursor.sprite = pnt->cursor.held_item = item;
    if (item != -1) {
        pnt->cursor.sprite = *(short *)(((char *)P32_GET(gw->item_types)) + item * ITEM_TYPE_SIZE + ITEM_OFS_ICON);
        pnt->cursor.held_identified = identified;
        image = res_get(pnt->cursor.sprite, 1);
        memmove(pnt->item_image, image, CURSOR_IMAGE_SIZE);
    }
    cursor_show();
}
/* @modular CODE2 */
extern short g_move_panel_active, g_view_zone_active, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons;
int mouse_get_clamped(short *out_x, short *out_y, short *out_buttons);
/* @fragment CODE2:m29c80:7 */

/* Show video page `page`; with the cursor shown, draw it on the new page and take it off the old one, so no
   cursor flickers or stays behind. */
void gfx_page_show(int page)
{
    int cursor_x, cursor_y;
    if (pnt->cursor.enabled && pnt->mouse.on >= 1) {
        g_cursor_busy = 1;
        cursor_x = pnt->mouse.x;
        pnt->mouse.on = 0;
        cursor_y = pnt->mouse.y;
        pnt->mouse.page = page;
        cursor_show();
        gfx_set_show_page(page);
        pnt->mouse.page = page ^ 1;
        cursor_hide_at(cursor_x, cursor_y);
        pnt->mouse.on = 1;
        g_cursor_busy = 0;
    } else {
        gfx_set_show_page(page);
    }
    pnt->mouse.page = page;
}

/* Show video page `page` with the cursor carrying `item` (`identified`: its magic is known), as gfx_page_show, but also
   copy the page to the other page and its saved cursor background along, so both pages show the same picture. */
void gfx_page_show_with_item(int page, short item, unsigned char identified)
{
    int cursor_x, cursor_y; void *image;
    if (pnt->cursor.enabled && pnt->mouse.on >= 1) {
        g_cursor_busy = 1;
        if (item != pnt->cursor.held_item) {
            pnt->cursor.held_item = item;
            pnt->cursor.sprite = item;
            if (item != -1) {
                pnt->cursor.sprite = *(short *)(((char *)P32_GET(gw->item_types)) + item * ITEM_TYPE_SIZE + ITEM_OFS_ICON);
                image = res_get(pnt->cursor.sprite, 1);
                memmove(pnt->item_image, image, CURSOR_IMAGE_SIZE);
            }
        }
        pnt->cursor.held_identified = identified;
        cursor_x = pnt->mouse.x;
        pnt->mouse.on = 0;
        cursor_y = pnt->mouse.y;
        pnt->mouse.page = page;
        cursor_show();
        gfx_set_show_page(page);
        pagestack_push(page);
        pf_video_copy_page(page ^ 1);
        pnt->mouse.page = page ^ 1;
        memmove(g_cursor_save_under[page ^ 1], g_cursor_save_under[page], CURSOR_SAVE_SIZE);
        cursor_hide_at(cursor_x, cursor_y);
        pagestack_pop();
        pnt->mouse.on = 1;
        g_cursor_busy = 0;
        pnt->mouse.page = page;
    } else {
        gfx_set_show_page(page);
        pagestack_push(page);
        pf_video_copy_page(page ^ 1);
        pnt->mouse.page = page ^ 1;
        pagestack_pop();
    }
}

/* Show video page `page` and copy the region (x, y, w, h) of it to the other page, with the cursor carrying
   `item` (`identified`: magic known); the cursor background saved for the page is copied along. */
void gfx_page_copy_region_with_item(int page, short item, unsigned char identified, int x, int y, int w, int h)
{
    void *image; int cursor_x, cursor_y;
    if (pnt->cursor.enabled && pnt->mouse.on >= 1) {
        g_cursor_busy = 1;
        if (pnt->cursor.held_item != item) {
            pnt->cursor.held_item = item;
            pnt->cursor.sprite = item;
            if (item != -1) {
                pnt->cursor.sprite = *(short *)(((char *)P32_GET(gw->item_types)) + item * ITEM_TYPE_SIZE + ITEM_OFS_ICON);
                image = res_get(pnt->cursor.sprite, 1);
                memmove(pnt->item_image, image, CURSOR_IMAGE_SIZE);
            }
        }
        pnt->cursor.held_identified = identified;
        cursor_x = pnt->mouse.x;
        cursor_y = pnt->mouse.y;
        pnt->mouse.on = 0;
        pnt->mouse.page = page;
        cursor_show();
        gfx_set_show_page(page);
        pagestack_push(page);
        pf_video_copy_rect(page ^ 1, x, y, x, y, w, h);
        pnt->mouse.page = page ^ 1;
        memmove(g_cursor_save_under[page ^ 1], g_cursor_save_under[page], CURSOR_SAVE_SIZE);
        cursor_hide_at(cursor_x, cursor_y);
        pagestack_pop();
        pnt->mouse.page = page;
        pnt->mouse.on = 1;
        g_cursor_busy = 0;
    } else {
        gfx_set_show_page(page);
        pagestack_push(page);
        pf_video_copy_rect(page ^ 1, x, y, x, y, w, h);
        pnt->mouse.page = page ^ 1;
        pagestack_pop();
    }
}

/* Copy the region (x, y, w, h) of video page `page` to the other page.  When the cursor (32 x 16 pixels) overlaps the
   region it is drawn on the page first and its saved background copied along, so the copy contains no half cursor. */
void gfx_page_copy_region(int page, int x, int y, int w, int h)
{
    int cursor_x, cursor_y, saved_page;
    if (pnt->cursor.enabled && pnt->mouse.on >= 1) {
        cursor_x = pnt->mouse.x;
        g_cursor_busy = 1;
        if (cursor_x + 0x20 < x || cursor_x > x + w || (cursor_y = pnt->mouse.y) + 0x10 < y || cursor_y > y + h) {
            pf_video_copy_rect(page ^ 1, x, y, x, y, w, h);
        } else {
            saved_page = pnt->mouse.page;
            pnt->mouse.on--;
            pnt->mouse.page = page;
            cursor_show();
            pf_video_copy_rect(page ^ 1, x, y, x, y, w, h);
            memmove(g_cursor_save_under[page ^ 1], g_cursor_save_under[page], CURSOR_SAVE_SIZE);
            cursor_hide_at(cursor_x, cursor_y);
            pnt->mouse.on++;
            pnt->mouse.page = saved_page;
        }
        g_cursor_busy = 0;
    } else {
        pf_video_copy_rect(page ^ 1, x, y, x, y, w, h);
    }
}

/* Copy the shown page to the other page (the page stack keeps the draw page) while the cursor background copy
   follows it.  With the cursor shown it is hidden on the way and the show count raised again. */
void gfx_page_show_back(void)
{
    int saved_page;
    if (pnt->cursor.enabled && pnt->mouse.on >= 1) {
        g_cursor_busy = 1;
        saved_page = pnt->mouse.page;
        pagestack_push(vid->show_page);
        pf_video_copy_page(vid->show_page ^ 1);
        pnt->mouse.page = vid->show_page ^ 1;
        memmove(g_cursor_save_under[pnt->mouse.page], g_cursor_save_under[saved_page], CURSOR_SAVE_SIZE);
        cursor_hide();
        pagestack_pop();
        g_cursor_busy = 0;
        pnt->mouse.on++;
        pnt->mouse.page = saved_page;
    } else {
        pagestack_push(vid->show_page);
        pf_video_copy_page(vid->show_page ^ 1);
        pagestack_pop();
    }
}
/* @fragment CODE1:m150c0:5 */

/* Decrements the draw depth; when it reaches zero, puts the saved background back under the cursor on
   the cursor's page (erases the cursor). Does nothing without a mouse. */
extern void pagestack_pop(void); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y;
void cursor_hide(void) { if (g_cursor.on && !--g_cursor_draw_depth) { pagestack_push(g_cursor_save.pg); gfx_put_block(g_cursor_save_under[g_cursor_save.pg], g_cursor_drawn_x, g_cursor_drawn_y, CURSOR_WIDTH, CURSOR_HEIGHT); pagestack_pop(); } }
/* @fragment CODE2:m29c80:8 */


/* Undo one cursor_show; when the count reaches zero the saved background is put back over the cursor. */
void cursor_hide(void)
{
    if (!pnt->cursor.enabled) return;
    if (--pnt->mouse.on) return;
    pagestack_push(pnt->mouse.page);
    gfx_put_block(g_cursor_save_under[pnt->mouse.page], pnt->mouse.x, pnt->mouse.y, CURSOR_WIDTH, CURSOR_HEIGHT);
    pagestack_pop();
}


/* cursor_hide for a cursor that is at position (cursor_x, cursor_y) instead of the one in g_mouse. */
void cursor_hide_at(int cursor_x, int cursor_y)
{
    if (!pnt->cursor.enabled) return;
    if (--pnt->mouse.on) return;
    pagestack_push(pnt->mouse.page);
    gfx_put_block(g_cursor_save_under[pnt->mouse.page], cursor_x, cursor_y, CURSOR_WIDTH, CURSOR_HEIGHT);
    pagestack_pop();
}
/* @fragment CODE1:m150c0:6 */

/* At draw depth zero, reads the pointer state into the last-drawn position, saves the background under
   the cursor and draws the cursor image on the cursor's page; always increments the depth.
   Does nothing without a mouse. */
extern void pagestack_pop(void); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;
void cursor_show(void) { if (g_cursor.on) { if (!g_cursor_draw_depth) { pagestack_push(g_cursor_save.pg); cursor_get_state(&g_cursor_drawn_x, &g_cursor_drawn_y, &g_cursor_drawn_buttons); gfx_get_block(g_cursor_save_under[g_cursor_save.pg], g_cursor_drawn_x, g_cursor_drawn_y, CURSOR_WIDTH, CURSOR_HEIGHT); gfx_draw_image_clipped(0, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor.img); pagestack_pop(); } g_cursor_draw_depth++; } }
/* @fragment CODE2:m29c80:9 */


extern short g_view_zone_active;
/* step 3.12: what the pointer is over is the game's answer (src/game/ui/pointer.c) */
struct pointer_game_ops { int (*target_at)(int row, int col); void (*held_click_ended)(void); };
extern struct pointer_game_ops g_pointer_game_ops;
/* Show the mouse cursor (nested: only the first show draws).  The first show clamps the pointer position
   (mouse_get_clamped), saves the 32 x 16 pixels under it and draws the shape for the spot under the pointer
   (the game's g_pointer_game_ops.target_at, view_target_at_cursor: 2 = shape 1, 1 = shape 2; the item icon over the arrow while an item is carried; the
   arrow shape of a view-border zone while one is held; otherwise the normal arrow), unless cursor shapes are switched off.
   NOTE: this function is defined here, after cursor_hide_at, on purpose: mouse_toggle_capture ends in a call of
   it, which the compiler turns into a jump, and the layout of the code depends on the order of the definitions. */
#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
int g_cursor_suppressed;                /* FIX_B1131 (lane 6.J): the cursor is not drawn (cursor_set_suppressed) */
#define CURSOR_DRAWN (g_cursor_shapes_enabled && !g_cursor_suppressed)
#else
#define CURSOR_DRAWN g_cursor_shapes_enabled
#endif
void cursor_show(void)
{
    int target;
    if (!pnt->cursor.enabled) return;
    if (!pnt->mouse.on) {
        pagestack_push(pnt->mouse.page);
        mouse_get_clamped(&pnt->mouse.x, &pnt->mouse.y, &pnt->mouse.buttons);
        gfx_get_block(g_cursor_save_under[pnt->mouse.page], pnt->mouse.x, pnt->mouse.y, CURSOR_WIDTH, CURSOR_HEIGHT);
        target = g_pointer_game_ops.target_at(pnt->mouse.x, pnt->mouse.y);
        if (CURSOR_DRAWN) {
            if (target == 2) gfx_draw_image_clipped(1, pnt->mouse.x, pnt->mouse.y, pnt->shapes);
            else if (target == 1) gfx_draw_image_clipped(2, pnt->mouse.x, pnt->mouse.y, pnt->shapes);
            else if (pnt->cursor.sprite != -1) {
                gfx_draw_image_clipped(0, pnt->mouse.x, pnt->mouse.y, pnt->shapes);
                gfx_draw_image_clipped(0, pnt->mouse.x, pnt->mouse.y, pnt->item_image);
            } else if (g_view_zone_active >= 3) gfx_draw_image_clipped(g_view_zone_active, pnt->mouse.x, pnt->mouse.y, pnt->shapes);
            else gfx_draw_image_clipped(0, pnt->mouse.x, pnt->mouse.y, pnt->shapes);
        }
        pagestack_pop();
    }
    pnt->mouse.on++;
}
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131 (docs/fixes.md "B1131"; lane 6.J): the game pad hides the cursor (docs/gamepad.md 6, the owner's decision A).
   A suppressed cursor is handled as a shown one in every respect - the position read and clamped, the background saved
   and put back, the shape test asked, the show count - but its shape (and a carried item's icon) is not drawn.  Turning
   it on or off redraws a cursor that is on the screen once (the show count 1, as in the main loop): it is taken off and
   put on again, as the mouse callback does when the mouse moves (the cursor busy meanwhile, so that the callback leaves
   it alone); in any other state the change shows at the next draw. */
void cursor_set_suppressed(int on)
{
    on = on != 0;
    if (on == g_cursor_suppressed) return;
    if (pnt->cursor.enabled && pnt->mouse.on == 1) {
        g_cursor_busy = 1;
        cursor_hide();
        g_cursor_suppressed = on;
        cursor_show();
        g_cursor_busy = 0;
    } else g_cursor_suppressed = on;
}
#endif
