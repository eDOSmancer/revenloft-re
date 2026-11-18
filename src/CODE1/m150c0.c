/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct MSAVE { unsigned char pg; unsigned char buf[2][0x400]; } g_cursor_save;   /* 0x373ee: the page the cursor is drawn on and what was under it, per page */
short g_cursor_draw_depth;
short g_cursor_drawn_buttons;
short g_cursor_drawn_y;
short g_cursor_drawn_x;
struct MCUR g_cursor;
struct SREGS g_mouse_sregs;
union REGS g_mouse_regs_in;
union REGS g_mouse_regs_out;
struct CSAVE g_cursor_clip_save;
char g_chargen_msg[56];
/* BSS end */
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
#define CURSOR_W 0x20 /* cursor sprite size */
#define CURSOR_H 0x10
#define CURSOR_SAVE_SIZE 0x400 /* bytes of one save-under buffer */
#define CURSOR_IMAGE_SIZE 0x20a /* bytes of the cursor image */
#include "vmode.h"
#define g_vmode_show_page (g_vmode.show_page)
#define g_vmode_last_rect (*(struct CRECT *)&g_vmode.last_x)
struct CRECT { short x, y, w, h; };   /* a rectangle */

struct CSAVE { int x1, x2, y1, y2; struct CRECT save; };   /* clip rectangle (gfx_get_clip) and the saved last-draw rectangle */
extern struct CSAVE g_cursor_clip_save;
struct MCUR { short buttons, y, x, on; char img[522]; };   /* button state, pointer position, mouse present, cursor image */
extern struct MCUR g_cursor;

extern void gfx_get_clip(int *);

/* C handler behind the INT 33h callback stub (mouse_callback_stub). Arguments: the event mask (unused),
   the button state, y (driver horizontal coordinate, halved here) and x (driver vertical coordinate),
   and the position words of the SWIFT device. With a SWIFT device (mouse_is_swift) x and y are
   computed from its two position words (range -0x1fc0..0x1fc0, scaled to the screen with rounding).
   When the cursor is drawn (draw depth >= 1) and no page flip is in progress, a changed position makes it
   erase and redraw the cursor with the full screen as clip rectangle (clip and last-draw rectangle are
   saved around the redraw); the new button state is recorded either way. */
void mouse_event_callback(int event, int buttons, int y, int x, short *swift_pos)
{
    y >>= 1;
    if (mouse_is_swift()) {
        x = ((swift_pos[1] + 0x1fc0) * CURSOR_MAX_X + 0x1fa0) / 0x3f40;
        y = ((swift_pos[0] + 0x1fc0) * CURSOR_MAX_Y + 0x1fa0) / 0x3f40;
    }
    if (g_cursor_draw_depth >= 1 && !g_cursor_busy) {
        if (g_cursor_drawn_x != x || g_cursor_drawn_y != y) {
            g_cursor.x = x;
            g_cursor.y = y;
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

/* Installs mouse_callback_stub as the driver's event handler (INT 33h fn 0Ch) for the events in the
   mask `event_mask`. STANDIN: FP_OFF / FP_SEG of the far handler are used directly instead of a local far
   pointer, because such a local would give the object an empty paragraph-aligned _BSS and shift the
   layout; the generated code is the same. */
#include <i86.h>
extern union REGS g_mouse_regs_in, g_mouse_regs_out; extern struct SREGS g_mouse_sregs;

void mouse_install_handler(int event_mask) { g_mouse_regs_in.w.ax = 0xc; g_mouse_regs_in.w.cx = event_mask; g_mouse_regs_in.x.edx = FP_OFF(mouse_callback_stub); g_mouse_sregs.es = FP_SEG(mouse_callback_stub); int386x(0x33, &g_mouse_regs_in, &g_mouse_regs_out, &g_mouse_sregs); }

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
void cursor_copy_rect(int page, int x, int y, int w, int h) { int old_page; if (g_cursor.on) { g_cursor_busy = 1; if (g_cursor_drawn_x + CURSOR_W < x || g_cursor_drawn_x > x + w || g_cursor_drawn_y + CURSOR_H < y || g_cursor_drawn_y > y + h) pf_video_copy_rect(page ^ 1, x, y, x, y, w, h); else { old_page = g_cursor_save.pg; g_cursor_save.pg = page; g_cursor_draw_depth--; cursor_show(); pf_video_copy_rect(page ^ 1, x, y, x, y, w, h); memmove(g_cursor_save_under[page ^ 1], g_cursor_save_under[page], CURSOR_SAVE_SIZE); cursor_hide(); g_cursor_save.pg = old_page; g_cursor_draw_depth++; } g_cursor_busy = 0; } }

/* Before a transition: copies the shown page to the other page and carries the cursor save-under buffer
   along, so both pages hold the same picture; the draw depth goes up by one. Does nothing without a mouse. */
void *memmove(void *, const void *, unsigned); extern void pagestack_push(int), pf_video_copy_page(int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
void cursor_sync_pages(void) { int old_page; if (g_cursor.on) { old_page = g_cursor_save.pg; g_cursor_busy = 1; pagestack_push(g_vmode_show_page); pf_video_copy_page(g_vmode_show_page ^ 1); g_cursor_save.pg = g_vmode_show_page ^ 1; memmove(g_cursor_save_under[g_cursor_save.pg], g_cursor_save_under[old_page], CURSOR_SAVE_SIZE); cursor_hide(); pagestack_pop(); g_cursor_save.pg = old_page; g_cursor_busy = 0; g_cursor_draw_depth++; } }

/* Decrements the draw depth; when it reaches zero, puts the saved background back under the cursor on
   the cursor's page (erases the cursor). Does nothing without a mouse. */
extern void pagestack_push(int), gfx_put_block(unsigned char *, int, int, int, int), pagestack_pop(void); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y; 
void cursor_hide(void) { if (g_cursor.on && !--g_cursor_draw_depth) { pagestack_push(g_cursor_save.pg); gfx_put_block(g_cursor_save_under[g_cursor_save.pg], g_cursor_drawn_x, g_cursor_drawn_y, CURSOR_W, CURSOR_H); pagestack_pop(); } }

/* At draw depth zero, reads the pointer state into the last-drawn position, saves the background under
   the cursor and draws the cursor image on the cursor's page; always increments the depth.
   Does nothing without a mouse. */
extern void pagestack_push(int), gfx_get_block(unsigned char *, int, int, int, int), gfx_draw_image_clipped(int, int, int, void *), pagestack_pop(void); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;  
void cursor_show(void) { if (g_cursor.on) { if (!g_cursor_draw_depth) { pagestack_push(g_cursor_save.pg); cursor_get_state(&g_cursor_drawn_x, &g_cursor_drawn_y, &g_cursor_drawn_buttons); gfx_get_block(g_cursor_save_under[g_cursor_save.pg], g_cursor_drawn_x, g_cursor_drawn_y, CURSOR_W, CURSOR_H); gfx_draw_image_clipped(0, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor.img); pagestack_pop(); } g_cursor_draw_depth++; } }

/* Set while a page flip or copy redraws the cursor; the mouse handler then skips its redraw. */
int g_cursor_busy = 0;
