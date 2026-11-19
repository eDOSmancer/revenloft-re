/* @modular CODE1 */
extern struct MSAVE { unsigned char pg; unsigned char buf[2][0x400]; } g_cursor_save;
extern short g_cursor_draw_depth;
extern short g_cursor_drawn_buttons;
extern short g_cursor_drawn_y;
extern short g_cursor_drawn_x;
extern struct MCUR g_cursor;
#include "c1chgen.h"
#include "c1cursor.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#define CURSOR_MAX_X 0x18f /* last x (driver vertical range 0..399) */
#define CURSOR_MAX_Y 0x13f /* last y (320 columns) */
#include "pfcodes.h"
#include "vmode.h"
#define g_vmode_show_page (g_vmode.show_page)
struct MCUR { short buttons, y, x, on; char img[522]; };   /* button state, pointer position, mouse present, cursor image */
extern struct MCUR g_cursor;
#include <i86.h>
void mouse_install_handler(int event_mask);
/* @fragment CODE1:m150c0:4 */

/* Stores the current pointer position and button state (as last set by the mouse handler) in *out_x,
   *out_y and *out_buttons. */
extern struct MCUR g_cursor;
void cursor_get_state(short *out_x, short *out_y, short *out_buttons) { *out_x = g_cursor.x; *out_y = g_cursor.y; *out_buttons = g_cursor.buttons; }

/* Initialises the pointer when a mouse is present: sets the driver ranges (vertical 0..CURSOR_MAX_X,
   horizontal 0..0x27e), centres the pointer, takes its position from the status record, resets the draw
   state, copies the cursor image (resource base + 0x2f) into g_cursor, sets the full-screen clip and
   installs the event handler for all events (mask 0xffff). g_cursor.on records whether a mouse exists. */
extern struct MCUR g_cursor;
void *memmove(void *, const void *, unsigned); extern short mouse_present(void); extern void mouse_set_range_y(int, int), mouse_set_range_x(int, int), mouse_set_pos(int, int), gfx_set_clip(int, int, int, int); extern short *mouse_read_status(void); extern void *res_get(int, int); extern short g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_draw_depth, g_cursor_drawn_buttons;  extern int g_cursor_res_base; 
void cursor_init(void) { short *status; void *image; if (g_cursor.on = mouse_present()) { mouse_set_range_y(0, CURSOR_MAX_X); mouse_set_range_x(0, 0x27e); mouse_set_pos(0xc8, 0xa0); status = mouse_read_status(); g_cursor_drawn_x = g_cursor.x = status[3]; g_cursor_drawn_y = g_cursor.y = status[2]; g_cursor_draw_depth = 0; g_cursor.buttons = 0; g_cursor_drawn_buttons = 0; g_cursor_save.pg = g_vmode_show_page; image = res_get(g_cursor_res_base + 0x2f, 0); memmove(g_cursor.img, image, CURSOR_IMAGE_SIZE); gfx_set_clip(0, 0, CURSOR_MAX_X, CURSOR_MAX_Y); mouse_install_handler(0xffff); } }

/* Removes the cursor from the screen if it is drawn and resets the mouse driver (only with a mouse). */
extern void mouse_reset(void); extern short g_cursor_draw_depth;
void cursor_shutdown(void) { if (g_cursor.on) { if (g_cursor_draw_depth) cursor_hide(); mouse_reset(); } }

/* Runs the quit check (sys_poll_quit), then reads the mouse status; returns the button bits (0 without a
   mouse) and also stores them in g_cursor_drawn_buttons. */
extern void sys_poll_quit(void); extern short *mouse_read_status(void); extern short g_cursor_drawn_buttons;
int cursor_poll_buttons(void) { short *status; sys_poll_quit(); if (g_cursor.on) { status = mouse_read_status(); g_cursor_drawn_buttons = *status; return *status; } return 0; }

/* Makes video page `page` the shown page with the cursor on it: draws the cursor on `page`, selects it as
   the shown page, then erases the cursor from the other page (restoring its saved background); the cursor
   page is `page` and the draw depth 1 afterwards. Does nothing but the quit check without a mouse.
   STANDIN: old-style (K&R) definition; the callers push an int and the body reads the byte, a prototype
   with unsigned char would make them narrow it. */
extern void sys_poll_quit(void), gfx_set_show_page(int); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
void cursor_flip_page(page) unsigned char page; { sys_poll_quit(); if (g_cursor.on) { g_cursor_busy = 1; g_cursor_save.pg = page; g_cursor_draw_depth = 0; cursor_show(); gfx_set_show_page(page); g_cursor_save.pg = page ^ 1; cursor_hide(); g_cursor_save.pg = page; g_cursor_draw_depth = 1; g_cursor_busy = 0; } }

/* STANDIN: calls gfx_set_show_page through an unsigned char parameter type, as the original code does */
#define gfx_set_show_page ((void (*)(unsigned char))gfx_set_show_page)
/* Like cursor_flip_page, but also copies the whole page `page` to the other page (page ^ 1) afterwards
   so that both hold the same picture, with the cursor save-under buffer copied along. */
#define g_cursor_save_under (g_cursor_save.buf)
void *memmove(void *, const void *, unsigned); extern void sys_poll_quit(void), pagestack_push(int), pf_video_copy_page(int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
void cursor_flip_page_copy(int page) { sys_poll_quit(); if (g_cursor.on) { g_cursor_busy = 1; g_cursor_save.pg = page; g_cursor_draw_depth = 0; cursor_show(); gfx_set_show_page(page); pagestack_push(page); pf_video_copy_page(page ^ 1); g_cursor_save.pg = page ^ 1; memmove(g_cursor_save_under[page ^ 1], g_cursor_save_under[page], CURSOR_SAVE_SIZE); cursor_hide(); pagestack_pop(); g_cursor_save.pg = page; g_cursor_draw_depth = 1; g_cursor_busy = 0; } }

#undef gfx_set_show_page
/* STANDIN: calls gfx_set_show_page through an unsigned char parameter type, as the original code does */
#define gfx_set_show_page ((void (*)(unsigned char))gfx_set_show_page)
/* Like cursor_flip_page_copy, but copies only the rectangle (x, y, w, h) of page `page` to the other page. */
void *memmove(void *, const void *, unsigned); extern void sys_poll_quit(void), pagestack_push(int), pf_video_copy_rect(int, int, int, int, int, int, int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
void cursor_flip_page_copy_rect(int page, int x, int y, int w, int h) { sys_poll_quit(); if (g_cursor.on) { g_cursor_busy = 1; g_cursor_save.pg = page; g_cursor_draw_depth = 0; cursor_show(); gfx_set_show_page(page); pagestack_push(page); pf_video_copy_rect(page ^ 1, x, y, x, y, w, h); g_cursor_save.pg = page ^ 1; memmove(g_cursor_save_under[page ^ 1], g_cursor_save_under[page], CURSOR_SAVE_SIZE); cursor_hide(); pagestack_pop(); g_cursor_save.pg = page; g_cursor_draw_depth = 1; g_cursor_busy = 0; } }

#undef gfx_set_show_page
/* Copies the rectangle (x, y, w, h) from page `page` to the other page (page ^ 1). If the cursor box
   (0x20 x 0x10 at the last drawn position) does not overlap the rectangle this is a plain copy; otherwise
   the cursor is drawn into the source page first and the save-under buffer is carried to the other page,
   so both pages stay consistent. Does nothing without a mouse. */
void *memmove(void *, const void *, unsigned); extern void pf_video_copy_rect(int, int, int, int, int, int, int); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y; extern int g_cursor_busy; 
void cursor_copy_rect(int page, int x, int y, int w, int h) { int old_page; if (g_cursor.on) { g_cursor_busy = 1; if (g_cursor_drawn_x + CURSOR_WIDTH < x || g_cursor_drawn_x > x + w || g_cursor_drawn_y + CURSOR_HEIGHT < y || g_cursor_drawn_y > y + h) pf_video_copy_rect(page ^ 1, x, y, x, y, w, h); else { old_page = g_cursor_save.pg; g_cursor_save.pg = page; g_cursor_draw_depth--; cursor_show(); pf_video_copy_rect(page ^ 1, x, y, x, y, w, h); memmove(g_cursor_save_under[page ^ 1], g_cursor_save_under[page], CURSOR_SAVE_SIZE); cursor_hide(); g_cursor_save.pg = old_page; g_cursor_draw_depth++; } g_cursor_busy = 0; } }

/* Before a transition: copies the shown page to the other page and carries the cursor save-under buffer
   along, so both pages hold the same picture; the draw depth goes up by one. Does nothing without a mouse. */
void *memmove(void *, const void *, unsigned); extern void pagestack_push(int), pf_video_copy_page(int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
void cursor_sync_pages(void) { int old_page; if (g_cursor.on) { old_page = g_cursor_save.pg; g_cursor_busy = 1; pagestack_push(g_vmode_show_page); pf_video_copy_page(g_vmode_show_page ^ 1); g_cursor_save.pg = g_vmode_show_page ^ 1; memmove(g_cursor_save_under[g_cursor_save.pg], g_cursor_save_under[old_page], CURSOR_SAVE_SIZE); cursor_hide(); pagestack_pop(); g_cursor_save.pg = old_page; g_cursor_busy = 0; g_cursor_draw_depth++; } }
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
void *memmove(void *, const void *, unsigned);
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
/* @fragment CODE2:m29c80:5 */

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
        CURSOR_REC.sprite = *(short *)(((char *)g_item_types) + item * ITEM_TYPE_SIZE + ITEM_OFS_ICON);
        CURSOR_REC.held_identified = identified;
        image = res_get(CURSOR_REC.sprite, 1);
        memmove(g_cursor_item_image, image, CURSOR_IMAGE_SIZE);
    }
    cursor_show();
}
/* @modular CODE2 */
extern unsigned char g_ui_screen; extern short g_move_panel_active, g_view_zone_active, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons;
int mouse_get_clamped(short *out_x, short *out_y, short *out_buttons);
/* @fragment CODE2:m29c80:7 */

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
                CURSOR_REC.sprite = *(short *)(((char *)g_item_types) + item * ITEM_TYPE_SIZE + ITEM_OFS_ICON);
                image = res_get(CURSOR_REC.sprite, 1);
                memmove(g_cursor_item_image, image, CURSOR_IMAGE_SIZE);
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
                CURSOR_REC.sprite = *(short *)(((char *)g_item_types) + item * ITEM_TYPE_SIZE + ITEM_OFS_ICON);
                image = res_get(CURSOR_REC.sprite, 1);
                memmove(g_cursor_item_image, image, CURSOR_IMAGE_SIZE);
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
/* @fragment CODE1:m150c0:5 */

/* Decrements the draw depth; when it reaches zero, puts the saved background back under the cursor on
   the cursor's page (erases the cursor). Does nothing without a mouse. */
extern void pagestack_push(int), gfx_put_block(unsigned char *, int, int, int, int), pagestack_pop(void); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y; 
void cursor_hide(void) { if (g_cursor.on && !--g_cursor_draw_depth) { pagestack_push(g_cursor_save.pg); gfx_put_block(g_cursor_save_under[g_cursor_save.pg], g_cursor_drawn_x, g_cursor_drawn_y, CURSOR_WIDTH, CURSOR_HEIGHT); pagestack_pop(); } }
/* @fragment CODE2:m29c80:8 */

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
/* @fragment CODE1:m150c0:6 */

/* At draw depth zero, reads the pointer state into the last-drawn position, saves the background under
   the cursor and draws the cursor image on the cursor's page; always increments the depth.
   Does nothing without a mouse. */
extern void pagestack_push(int), gfx_get_block(unsigned char *, int, int, int, int), gfx_draw_image_clipped(int, int, int, void *), pagestack_pop(void); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;  
void cursor_show(void) { if (g_cursor.on) { if (!g_cursor_draw_depth) { pagestack_push(g_cursor_save.pg); cursor_get_state(&g_cursor_drawn_x, &g_cursor_drawn_y, &g_cursor_drawn_buttons); gfx_get_block(g_cursor_save_under[g_cursor_save.pg], g_cursor_drawn_x, g_cursor_drawn_y, CURSOR_WIDTH, CURSOR_HEIGHT); gfx_draw_image_clipped(0, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor.img); pagestack_pop(); } g_cursor_draw_depth++; } }
/* @fragment CODE2:m29c80:9 */

extern short g_cursor[2];
extern unsigned char g_mouse[2];

extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][0x400];

extern void gfx_draw_image_clipped(int, int, int, unsigned char *); extern short g_view_zone_active; extern unsigned char g_cursor_shapes[], g_cursor_item_image[];
 extern void gfx_get_block(void *, int, int, int, int);
extern short g_cursor_shapes_enabled;
/* step 3.12: what the pointer is over is the game's answer (src/game/ui/pointer.c) */
struct pointer_game_ops { int (*target_at)(int row, int col); void (*held_click_ended)(void); };
extern struct pointer_game_ops g_pointer_game_ops;
/* Show the mouse cursor (nested: only the first show draws).  The first show clamps the pointer position
   (mouse_get_clamped), saves the 32 x 16 pixels under it and draws the shape for the spot under the pointer
   (the game's g_pointer_game_ops.target_at, view_target_at_cursor: 2 = shape 1, 1 = shape 2; the item icon over the arrow while an item is carried; the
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
        target = g_pointer_game_ops.target_at(MOUSE_REC.x, MOUSE_REC.y);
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
