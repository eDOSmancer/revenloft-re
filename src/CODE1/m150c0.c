/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct MSAVE { unsigned char pg; unsigned char buf[2][0x400]; } B000373ee_eu;   /* 0x373ee: the page the cursor is drawn on and what was under it, per page */
short B000373ec_eu;
short B000373ea_eu;
short B000373e8_eu;
short B000373e6_eu;
struct MCUR B000371d4_eu;
struct SREGS B000371c8_eu;
union REGS B000371ac_eu;
union REGS B00037190_eu;
struct CSAVE B00037178_eu;
char B00037140_eu[56];
/* BSS end */
/* Module: mouse_event_callback, mouse_install_handler, cursor_get_state, cursor_init, cursor_shutdown, cursor_poll_buttons, cursor_flip_page,
   cursor_flip_page_copy, cursor_flip_page_copy_rect, cursor_copy_rect, cursor_sync_pages, cursor_hide, cursor_show */
#include "vmode.h"
#define g_vmode_show_page (g_vmode.fe6)
#define g_vmode_last_rect (*(struct CRECT *)&g_vmode.cx)
/* ---- from build/var/mod/parts/p150c0.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
struct CRECT { short x, y, w, h; };   /* 0x32401: cursor rectangle */

struct CSAVE { int x1, x2, y1, y2; struct CRECT save; };   /* 0x37178: clip rectangle (gfx_get_clip) and the saved cursor rectangle */
extern struct CSAVE B00037178_eu;
struct MCUR { short shape, y, x, on; char img[522]; };   /* 0x371d4: mouse cursor shape and position, mouse present, cursor image (one object: record cuts of 0x150c0, and its size class) */
extern struct MCUR B000371d4_eu;
extern int mouse_is_swift(void), g_cursor_busy;
extern void gfx_get_clip(int *), gfx_set_clip(int, int, int, int);
extern short B000373ec_eu, B000373e6_eu, B000373e8_eu;
void mouse_event_callback(int ev, int shape, int y, int x, short *pos)
{
    y >>= 1;
    if (mouse_is_swift()) {
        x = ((pos[1] + 0x1fc0) * 0x18f + 0x1fa0) / 0x3f40;
        y = ((pos[0] + 0x1fc0) * 0x13f + 0x1fa0) / 0x3f40;
    }
    if (B000373ec_eu >= 1 && !g_cursor_busy) {
        if (B000373e6_eu != x || B000373e8_eu != y) {
            B000371d4_eu.x = x;
            B000371d4_eu.y = y;
            B000371d4_eu.shape = shape;
            B00037178_eu.save.x = g_vmode_last_rect.x;
            B00037178_eu.save.y = g_vmode_last_rect.y;
            B00037178_eu.save.w = g_vmode_last_rect.w;
            B00037178_eu.save.h = g_vmode_last_rect.h;
            gfx_get_clip(&B00037178_eu.x1);
            gfx_set_clip(0, 0, 0x18f, 0x13f);
            cursor_hide();
            cursor_show();
            gfx_set_clip(B00037178_eu.x1, B00037178_eu.y1, B00037178_eu.x2, B00037178_eu.y2);
            g_vmode_last_rect.x = B00037178_eu.save.x;
            g_vmode_last_rect.y = B00037178_eu.save.y;
            g_vmode_last_rect.w = B00037178_eu.save.w;
            g_vmode_last_rect.h = B00037178_eu.save.h;
        }
        B000371d4_eu.shape = shape;
    }
}

/* ---- from build/var/mod/parts/p15230.c */
/* mouse_install_handler: installs the mouse handler (int 33h, function 0Ch). FP_OFF/FP_SEG of the far handler directly, no local far pointer: with a `void (__far *h)()` local 9.5b gives the object an empty paragraph-aligned _BSS that moves _BSS from 0x355f8 to 0x35600 in the WLINK link (round 25); same code */
#include <i86.h>
extern union REGS B000371ac_eu, B00037190_eu; extern struct SREGS B000371c8_eu;
extern void __far mouse_callback_stub();
void mouse_install_handler(int m) { B000371ac_eu.w.ax = 0xc; B000371ac_eu.w.cx = m; B000371ac_eu.x.edx = FP_OFF(mouse_callback_stub); B000371c8_eu.es = FP_SEG(mouse_callback_stub); int386x(0x33, &B000371ac_eu, &B00037190_eu, &B000371c8_eu); }

/* ---- from build/var/mod/parts/p1527c.c */
/* cursor_get_state */
/* struct MCUR: defined above */   /* 0x371d4: mouse cursor shape and position (round 24: one symbol, record cuts of 0x150c0) */
extern struct MCUR B000371d4_eu;
void cursor_get_state(short *a, short *b, short *c) { *a = B000371d4_eu.x; *b = B000371d4_eu.y; *c = B000371d4_eu.shape; }

/* ---- from build/var/mod/parts/p152ac.c */
extern void mouse_install_handler(int m); /* module prototype */
/* cursor_init */
/* struct MCUR: defined above */   /* 0x371d4: mouse cursor shape and position (round 24: one symbol, record cuts of 0x150c0) */
extern struct MCUR B000371d4_eu;
void *memmove(void *, const void *, unsigned); extern short mouse_present(void); extern void mouse_set_range_y(int, int), mouse_set_range_x(int, int), mouse_set_pos(int, int), gfx_set_clip(int, int, int, int); extern short *mouse_read_status(void); extern void *res_get(int, int); extern short B000373e6_eu, B000373e8_eu, B000373ec_eu, B000373ea_eu;  extern int B00037134_eu; 
void cursor_init(void) { short *p; void *q; if (B000371d4_eu.on = mouse_present()) { mouse_set_range_y(0, 0x18f); mouse_set_range_x(0, 0x27e); mouse_set_pos(0xc8, 0xa0); p = mouse_read_status(); B000373e6_eu = B000371d4_eu.x = p[3]; B000373e8_eu = B000371d4_eu.y = p[2]; B000373ec_eu = 0; B000371d4_eu.shape = 0; B000373ea_eu = 0; B000373ee_eu.pg = g_vmode_show_page; q = res_get(B00037134_eu + 0x2f, 0); memmove(B000371d4_eu.img, q, 0x20a); gfx_set_clip(0, 0, 0x18f, 0x13f); mouse_install_handler(0xffff); } }

/* ---- from build/var/mod/parts/p1538c.c */
extern void cursor_hide(void); /* module prototype */
/* cursor_shutdown */
extern void mouse_reset(void); extern short B000373ec_eu;
void cursor_shutdown(void) { if (B000371d4_eu.on) { if (B000373ec_eu) cursor_hide(); mouse_reset(); } }

/* ---- from build/var/mod/parts/p153b4.c */
/* cursor_poll_buttons: poll the input device; its current value (0 without one) */
extern void sys_poll_quit(void); extern short *mouse_read_status(void); extern short B000373ea_eu;
int cursor_poll_buttons(void) { short *p; sys_poll_quit(); if (B000371d4_eu.on) { p = mouse_read_status(); B000373ea_eu = *p; return *p; } return 0; }

/* ---- from build/var/mod/parts/p153e4.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
/* cursor_flip_page: old-style definition (the callers push an int, the body reads the byte; a prototype with unsigned char makes them narrow it) */
extern void sys_poll_quit(void), gfx_set_show_page(int); extern short B000373ec_eu; extern int g_cursor_busy; 
void cursor_flip_page(pg) unsigned char pg; { sys_poll_quit(); if (B000371d4_eu.on) { g_cursor_busy = 1; B000373ee_eu.pg = pg; B000373ec_eu = 0; cursor_show(); gfx_set_show_page(pg); B000373ee_eu.pg = pg ^ 1; cursor_hide(); B000373ee_eu.pg = pg; B000373ec_eu = 1; g_cursor_busy = 0; } }

/* ---- from build/var/mod/parts/p15454.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
#define gfx_set_show_page ((void (*)(unsigned char))gfx_set_show_page)
/* cursor_flip_page_copy */
#define g_cursor_save_under (B000373ee_eu.buf)
void *memmove(void *, const void *, unsigned); extern void sys_poll_quit(void), pagestack_push(int), pf_video_copy_page(int), pagestack_pop(void); extern short B000373ec_eu; extern int g_cursor_busy; 
void cursor_flip_page_copy(int pg) { sys_poll_quit(); if (B000371d4_eu.on) { g_cursor_busy = 1; B000373ee_eu.pg = pg; B000373ec_eu = 0; cursor_show(); gfx_set_show_page(pg); pagestack_push(pg); pf_video_copy_page(pg ^ 1); B000373ee_eu.pg = pg ^ 1; memmove(g_cursor_save_under[pg ^ 1], g_cursor_save_under[pg], 0x400); cursor_hide(); pagestack_pop(); B000373ee_eu.pg = pg; B000373ec_eu = 1; g_cursor_busy = 0; } }

#undef gfx_set_show_page
/* ---- from build/var/mod/parts/p1550c.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
#define gfx_set_show_page ((void (*)(unsigned char))gfx_set_show_page)
/* cursor_flip_page_copy_rect */
void *memmove(void *, const void *, unsigned); extern void sys_poll_quit(void), pagestack_push(int), pf_video_copy_rect(int, int, int, int, int, int, int), pagestack_pop(void); extern short B000373ec_eu; extern int g_cursor_busy; 
void cursor_flip_page_copy_rect(int pg, int x, int y, int w, int h) { sys_poll_quit(); if (B000371d4_eu.on) { g_cursor_busy = 1; B000373ee_eu.pg = pg; B000373ec_eu = 0; cursor_show(); gfx_set_show_page(pg); pagestack_push(pg); pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h); B000373ee_eu.pg = pg ^ 1; memmove(g_cursor_save_under[pg ^ 1], g_cursor_save_under[pg], 0x400); cursor_hide(); pagestack_pop(); B000373ee_eu.pg = pg; B000373ec_eu = 1; g_cursor_busy = 0; } }

#undef gfx_set_show_page
/* ---- from build/var/mod/parts/p155dc.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
void *memmove(void *, const void *, unsigned); extern void pf_video_copy_rect(int, int, int, int, int, int, int); extern short B000373ec_eu, B000373e6_eu, B000373e8_eu; extern int g_cursor_busy; 
void cursor_copy_rect(int pg, int x, int y, int w, int h) { int old; if (B000371d4_eu.on) { g_cursor_busy = 1; if (B000373e6_eu + 0x20 < x || B000373e6_eu > x + w || B000373e8_eu + 0x10 < y || B000373e8_eu > y + h) pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h); else { old = B000373ee_eu.pg; B000373ee_eu.pg = pg; B000373ec_eu--; cursor_show(); pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h); memmove(g_cursor_save_under[pg ^ 1], g_cursor_save_under[pg], 0x400); cursor_hide(); B000373ee_eu.pg = old; B000373ec_eu++; } g_cursor_busy = 0; } }

/* ---- from build/var/mod/parts/p156dc.c */
extern void cursor_hide(void); /* module prototype */
/* cursor_sync_pages */
void *memmove(void *, const void *, unsigned); extern void pagestack_push(int), pf_video_copy_page(int), pagestack_pop(void); extern short B000373ec_eu; extern int g_cursor_busy; 
void cursor_sync_pages(void) { int old; if (B000371d4_eu.on) { old = B000373ee_eu.pg; g_cursor_busy = 1; pagestack_push(g_vmode_show_page); pf_video_copy_page(g_vmode_show_page ^ 1); B000373ee_eu.pg = g_vmode_show_page ^ 1; memmove(g_cursor_save_under[B000373ee_eu.pg], g_cursor_save_under[old], 0x400); cursor_hide(); pagestack_pop(); B000373ee_eu.pg = old; g_cursor_busy = 0; B000373ec_eu++; } }

/* ---- from build/var/mod/parts/p15780.c */
/* cursor_hide */
extern void pagestack_push(int), gfx_put_block(unsigned char *, int, int, int, int), pagestack_pop(void); extern short B000373ec_eu, B000373e6_eu, B000373e8_eu; 
void cursor_hide(void) { if (B000371d4_eu.on && !--B000373ec_eu) { pagestack_push(B000373ee_eu.pg); gfx_put_block(g_cursor_save_under[B000373ee_eu.pg], B000373e6_eu, B000373e8_eu, 0x20, 0x10); pagestack_pop(); } }

/* ---- from build/var/mod/parts/p157dc.c */
extern void cursor_get_state(short *a, short *b, short *c); /* module prototype */
/* cursor_show */
extern void pagestack_push(int), gfx_get_block(unsigned char *, int, int, int, int), gfx_draw_image_clipped(int, int, int, void *), pagestack_pop(void); extern short B000373ec_eu, B000373e6_eu, B000373e8_eu, B000373ea_eu;  
void cursor_show(void) { if (B000371d4_eu.on) { if (!B000373ec_eu) { pagestack_push(B000373ee_eu.pg); cursor_get_state(&B000373e6_eu, &B000373e8_eu, &B000373ea_eu); gfx_get_block(g_cursor_save_under[B000373ee_eu.pg], B000373e6_eu, B000373e8_eu, 0x20, 0x10); gfx_draw_image_clipped(0, B000373e6_eu, B000373e8_eu, B000371d4_eu.img); pagestack_pop(); } B000373ec_eu++; } }

/* ---- module data _DATA 0003097c-00030980 (docs/data/dataown.CODE1.csv: certain), generated by tools/data2c.py */
int g_cursor_busy = 0;
/* ---- end of module data _DATA */
