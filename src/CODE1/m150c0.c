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
/* Module: mouse_event_callback, mouse_install_handler, cursor_get_state, cursor_init, cursor_shutdown, cursor_poll_buttons, cursor_flip_page,
   cursor_flip_page_copy, cursor_flip_page_copy_rect, cursor_copy_rect, cursor_sync_pages, cursor_hide, cursor_show */
#include "vmode.h"
#define g_vmode_show_page (g_vmode.show_page)
#define g_vmode_last_rect (*(struct CRECT *)&g_vmode.last_x)
/* ---- from build/var/mod/parts/p150c0.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
struct CRECT { short x, y, w, h; };   /* 0x32401: cursor rectangle */

struct CSAVE { int x1, x2, y1, y2; struct CRECT save; };   /* 0x37178: clip rectangle (gfx_get_clip) and the saved cursor rectangle */
extern struct CSAVE g_cursor_clip_save;
struct MCUR { short shape, y, x, on; char img[522]; };   /* 0x371d4: mouse cursor shape and position, mouse present, cursor image (one object: record cuts of 0x150c0, and its size class) */
extern struct MCUR g_cursor;
extern int mouse_is_swift(void), g_cursor_busy;
extern void gfx_get_clip(int *), gfx_set_clip(int, int, int, int);
extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y;
void mouse_event_callback(int ev, int shape, int y, int x, short *pos)
{
    y >>= 1;
    if (mouse_is_swift()) {
        x = ((pos[1] + 0x1fc0) * 0x18f + 0x1fa0) / 0x3f40;
        y = ((pos[0] + 0x1fc0) * 0x13f + 0x1fa0) / 0x3f40;
    }
    if (g_cursor_draw_depth >= 1 && !g_cursor_busy) {
        if (g_cursor_drawn_x != x || g_cursor_drawn_y != y) {
            g_cursor.x = x;
            g_cursor.y = y;
            g_cursor.shape = shape;
            g_cursor_clip_save.save.x = g_vmode_last_rect.x;
            g_cursor_clip_save.save.y = g_vmode_last_rect.y;
            g_cursor_clip_save.save.w = g_vmode_last_rect.w;
            g_cursor_clip_save.save.h = g_vmode_last_rect.h;
            gfx_get_clip(&g_cursor_clip_save.x1);
            gfx_set_clip(0, 0, 0x18f, 0x13f);
            cursor_hide();
            cursor_show();
            gfx_set_clip(g_cursor_clip_save.x1, g_cursor_clip_save.y1, g_cursor_clip_save.x2, g_cursor_clip_save.y2);
            g_vmode_last_rect.x = g_cursor_clip_save.save.x;
            g_vmode_last_rect.y = g_cursor_clip_save.save.y;
            g_vmode_last_rect.w = g_cursor_clip_save.save.w;
            g_vmode_last_rect.h = g_cursor_clip_save.save.h;
        }
        g_cursor.shape = shape;
    }
}

/* ---- from build/var/mod/parts/p15230.c */
/* mouse_install_handler: installs the mouse handler (int 33h, function 0Ch). FP_OFF/FP_SEG of the far handler directly, no local far pointer: with a `void (__far *h)()` local 9.5b gives the object an empty paragraph-aligned _BSS that moves _BSS from 0x355f8 to 0x35600 in the WLINK link (round 25); same code */
#include <i86.h>
extern union REGS g_mouse_regs_in, g_mouse_regs_out; extern struct SREGS g_mouse_sregs;
extern void __far mouse_callback_stub();
void mouse_install_handler(int m) { g_mouse_regs_in.w.ax = 0xc; g_mouse_regs_in.w.cx = m; g_mouse_regs_in.x.edx = FP_OFF(mouse_callback_stub); g_mouse_sregs.es = FP_SEG(mouse_callback_stub); int386x(0x33, &g_mouse_regs_in, &g_mouse_regs_out, &g_mouse_sregs); }

/* ---- from build/var/mod/parts/p1527c.c */
/* cursor_get_state */
/* struct MCUR: defined above */   /* 0x371d4: mouse cursor shape and position (round 24: one symbol, record cuts of 0x150c0) */
extern struct MCUR g_cursor;
void cursor_get_state(short *a, short *b, short *c) { *a = g_cursor.x; *b = g_cursor.y; *c = g_cursor.shape; }

/* ---- from build/var/mod/parts/p152ac.c */
extern void mouse_install_handler(int m); /* module prototype */
/* cursor_init */
/* struct MCUR: defined above */   /* 0x371d4: mouse cursor shape and position (round 24: one symbol, record cuts of 0x150c0) */
extern struct MCUR g_cursor;
void *memmove(void *, const void *, unsigned); extern short mouse_present(void); extern void mouse_set_range_y(int, int), mouse_set_range_x(int, int), mouse_set_pos(int, int), gfx_set_clip(int, int, int, int); extern short *mouse_read_status(void); extern void *res_get(int, int); extern short g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_draw_depth, g_cursor_drawn_buttons;  extern int g_cursor_res_base; 
void cursor_init(void) { short *p; void *q; if (g_cursor.on = mouse_present()) { mouse_set_range_y(0, 0x18f); mouse_set_range_x(0, 0x27e); mouse_set_pos(0xc8, 0xa0); p = mouse_read_status(); g_cursor_drawn_x = g_cursor.x = p[3]; g_cursor_drawn_y = g_cursor.y = p[2]; g_cursor_draw_depth = 0; g_cursor.shape = 0; g_cursor_drawn_buttons = 0; g_cursor_save.pg = g_vmode_show_page; q = res_get(g_cursor_res_base + 0x2f, 0); memmove(g_cursor.img, q, 0x20a); gfx_set_clip(0, 0, 0x18f, 0x13f); mouse_install_handler(0xffff); } }

/* ---- from build/var/mod/parts/p1538c.c */
extern void cursor_hide(void); /* module prototype */
/* cursor_shutdown */
extern void mouse_reset(void); extern short g_cursor_draw_depth;
void cursor_shutdown(void) { if (g_cursor.on) { if (g_cursor_draw_depth) cursor_hide(); mouse_reset(); } }

/* ---- from build/var/mod/parts/p153b4.c */
/* cursor_poll_buttons: poll the input device; its current value (0 without one) */
extern void sys_poll_quit(void); extern short *mouse_read_status(void); extern short g_cursor_drawn_buttons;
int cursor_poll_buttons(void) { short *p; sys_poll_quit(); if (g_cursor.on) { p = mouse_read_status(); g_cursor_drawn_buttons = *p; return *p; } return 0; }

/* ---- from build/var/mod/parts/p153e4.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
/* cursor_flip_page: old-style definition (the callers push an int, the body reads the byte; a prototype with unsigned char makes them narrow it) */
extern void sys_poll_quit(void), gfx_set_show_page(int); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
void cursor_flip_page(pg) unsigned char pg; { sys_poll_quit(); if (g_cursor.on) { g_cursor_busy = 1; g_cursor_save.pg = pg; g_cursor_draw_depth = 0; cursor_show(); gfx_set_show_page(pg); g_cursor_save.pg = pg ^ 1; cursor_hide(); g_cursor_save.pg = pg; g_cursor_draw_depth = 1; g_cursor_busy = 0; } }

/* ---- from build/var/mod/parts/p15454.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
#define gfx_set_show_page ((void (*)(unsigned char))gfx_set_show_page)
/* cursor_flip_page_copy */
#define g_cursor_save_under (g_cursor_save.buf)
void *memmove(void *, const void *, unsigned); extern void sys_poll_quit(void), pagestack_push(int), pf_video_copy_page(int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
void cursor_flip_page_copy(int pg) { sys_poll_quit(); if (g_cursor.on) { g_cursor_busy = 1; g_cursor_save.pg = pg; g_cursor_draw_depth = 0; cursor_show(); gfx_set_show_page(pg); pagestack_push(pg); pf_video_copy_page(pg ^ 1); g_cursor_save.pg = pg ^ 1; memmove(g_cursor_save_under[pg ^ 1], g_cursor_save_under[pg], 0x400); cursor_hide(); pagestack_pop(); g_cursor_save.pg = pg; g_cursor_draw_depth = 1; g_cursor_busy = 0; } }

#undef gfx_set_show_page
/* ---- from build/var/mod/parts/p1550c.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
#define gfx_set_show_page ((void (*)(unsigned char))gfx_set_show_page)
/* cursor_flip_page_copy_rect */
void *memmove(void *, const void *, unsigned); extern void sys_poll_quit(void), pagestack_push(int), pf_video_copy_rect(int, int, int, int, int, int, int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
void cursor_flip_page_copy_rect(int pg, int x, int y, int w, int h) { sys_poll_quit(); if (g_cursor.on) { g_cursor_busy = 1; g_cursor_save.pg = pg; g_cursor_draw_depth = 0; cursor_show(); gfx_set_show_page(pg); pagestack_push(pg); pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h); g_cursor_save.pg = pg ^ 1; memmove(g_cursor_save_under[pg ^ 1], g_cursor_save_under[pg], 0x400); cursor_hide(); pagestack_pop(); g_cursor_save.pg = pg; g_cursor_draw_depth = 1; g_cursor_busy = 0; } }

#undef gfx_set_show_page
/* ---- from build/var/mod/parts/p155dc.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
void *memmove(void *, const void *, unsigned); extern void pf_video_copy_rect(int, int, int, int, int, int, int); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y; extern int g_cursor_busy; 
void cursor_copy_rect(int pg, int x, int y, int w, int h) { int old; if (g_cursor.on) { g_cursor_busy = 1; if (g_cursor_drawn_x + 0x20 < x || g_cursor_drawn_x > x + w || g_cursor_drawn_y + 0x10 < y || g_cursor_drawn_y > y + h) pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h); else { old = g_cursor_save.pg; g_cursor_save.pg = pg; g_cursor_draw_depth--; cursor_show(); pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h); memmove(g_cursor_save_under[pg ^ 1], g_cursor_save_under[pg], 0x400); cursor_hide(); g_cursor_save.pg = old; g_cursor_draw_depth++; } g_cursor_busy = 0; } }

/* ---- from build/var/mod/parts/p156dc.c */
extern void cursor_hide(void); /* module prototype */
/* cursor_sync_pages */
void *memmove(void *, const void *, unsigned); extern void pagestack_push(int), pf_video_copy_page(int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
void cursor_sync_pages(void) { int old; if (g_cursor.on) { old = g_cursor_save.pg; g_cursor_busy = 1; pagestack_push(g_vmode_show_page); pf_video_copy_page(g_vmode_show_page ^ 1); g_cursor_save.pg = g_vmode_show_page ^ 1; memmove(g_cursor_save_under[g_cursor_save.pg], g_cursor_save_under[old], 0x400); cursor_hide(); pagestack_pop(); g_cursor_save.pg = old; g_cursor_busy = 0; g_cursor_draw_depth++; } }

/* ---- from build/var/mod/parts/p15780.c */
/* cursor_hide */
extern void pagestack_push(int), gfx_put_block(unsigned char *, int, int, int, int), pagestack_pop(void); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y; 
void cursor_hide(void) { if (g_cursor.on && !--g_cursor_draw_depth) { pagestack_push(g_cursor_save.pg); gfx_put_block(g_cursor_save_under[g_cursor_save.pg], g_cursor_drawn_x, g_cursor_drawn_y, 0x20, 0x10); pagestack_pop(); } }

/* ---- from build/var/mod/parts/p157dc.c */
extern void cursor_get_state(short *a, short *b, short *c); /* module prototype */
/* cursor_show */
extern void pagestack_push(int), gfx_get_block(unsigned char *, int, int, int, int), gfx_draw_image_clipped(int, int, int, void *), pagestack_pop(void); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;  
void cursor_show(void) { if (g_cursor.on) { if (!g_cursor_draw_depth) { pagestack_push(g_cursor_save.pg); cursor_get_state(&g_cursor_drawn_x, &g_cursor_drawn_y, &g_cursor_drawn_buttons); gfx_get_block(g_cursor_save_under[g_cursor_save.pg], g_cursor_drawn_x, g_cursor_drawn_y, 0x20, 0x10); gfx_draw_image_clipped(0, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor.img); pagestack_pop(); } g_cursor_draw_depth++; } }

/* ---- module data _DATA 0003097c-00030980 (docs/data/dataown.CODE1.csv: certain), generated by tools/data2c.py */
int g_cursor_busy = 0;
/* ---- end of module data _DATA */
