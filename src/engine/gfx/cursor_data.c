/* @fragment CODE1:m150c0:1 */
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
/* @modular CODE1 */
#include "c1chgen.h"
#include "c1cursor.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "pfcodes.h"
#include "vmode.h"
struct CRECT { short x, y, w, h; };   /* a rectangle */
struct CSAVE { int x1, x2, y1, y2; struct CRECT save; };   /* clip rectangle (gfx_get_clip) and the saved last-draw rectangle */
extern struct CSAVE g_cursor_clip_save;
struct MCUR { short buttons, y, x, on; char img[522]; };   /* button state, pointer position, mouse present, cursor image */
extern struct MCUR g_cursor;
#include <i86.h>
extern union REGS g_mouse_regs_in, g_mouse_regs_out; extern struct SREGS g_mouse_sregs;
extern struct MCUR g_cursor;
extern struct MCUR g_cursor;
void *memmove(void *, const void *, unsigned); extern short mouse_present(void); extern void mouse_set_range_y(int, int), mouse_set_range_x(int, int), mouse_set_pos(int, int), gfx_set_clip(int, int, int, int); extern short *mouse_read_status(void); extern void *res_get(int, int); extern short g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_draw_depth, g_cursor_drawn_buttons;  extern int g_cursor_res_base; 
extern void mouse_reset(void); extern short g_cursor_draw_depth;
extern void sys_poll_quit(void); extern short *mouse_read_status(void); extern short g_cursor_drawn_buttons;
extern void sys_poll_quit(void), gfx_set_show_page(int); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
#define gfx_set_show_page ((void (*)(unsigned char))gfx_set_show_page)
void *memmove(void *, const void *, unsigned); extern void sys_poll_quit(void), pagestack_push(int), pf_video_copy_page(int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
#undef gfx_set_show_page
#define gfx_set_show_page ((void (*)(unsigned char))gfx_set_show_page)
void *memmove(void *, const void *, unsigned); extern void sys_poll_quit(void), pagestack_push(int), pf_video_copy_rect(int, int, int, int, int, int, int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
#undef gfx_set_show_page
void *memmove(void *, const void *, unsigned); extern void pf_video_copy_rect(int, int, int, int, int, int, int); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y; extern int g_cursor_busy; 
void *memmove(void *, const void *, unsigned); extern void pagestack_push(int), pf_video_copy_page(int), pagestack_pop(void); extern short g_cursor_draw_depth; extern int g_cursor_busy; 
extern void pagestack_push(int), gfx_put_block(unsigned char *, int, int, int, int), pagestack_pop(void); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y; 
extern void pagestack_push(int), gfx_get_block(unsigned char *, int, int, int, int), gfx_draw_image_clipped(int, int, int, void *), pagestack_pop(void); extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;  
/* @fragment CODE1:m150c0:7 */

/* Set while a page flip or copy redraws the cursor; the mouse handler then skips its redraw. */
int g_cursor_busy = 0;
