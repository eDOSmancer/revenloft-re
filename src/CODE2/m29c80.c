#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char g_clock_state_stack[16];
/* BSS end */
/* Module: clock_tick_hook, clock_game_ticks, clock_state_push, clock_state_pop, mouse_event_callback, mouse_install_handler, mouse_init_cursor,
   mouse_refresh_cursor, mouse_poll_buttons, mouse_toggle_capture, cursor_set_held_item, mouse_get_clamped, gfx_page_show, gfx_page_show_with_item,
   gfx_page_copy_region_with_item, gfx_page_copy_region, gfx_page_show_back, cursor_hide, cursor_hide_at, cursor_show, mouse_begin_view_click,
   mouse_click_move, mouse_poll_move_input */
/* STANDIN: the cursor record (0x585fc) and the mouse record (0x59e31) are defined here as their first member's bytes
   followed by the members other modules name as scalars (g_held_item / 58602, g_mouse_col / 35 / 37 / 39: -oa memory
   nodes there); this module reads them as records through the first symbol's address, which gives the same code as a
   record declaration (no -oa node) */
#define CURSV (*(struct cursor_state *)g_cursor)
#define MOUSEV (*(struct mouse_state *)g_mouse)
/* ---- from build/var/mod/parts/p29c80.c */
/* clock_tick_hook @ 00029c80 */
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

/* ---- from build/var/mod/parts/p29cc4.c */
/* clock_game_ticks @ 00029cc4: getter */
extern int g_game_clock;
int clock_game_ticks(void) { return g_game_clock; }

/* ---- from build/var/mod/parts/p29ccc.c */
/* clock_state_push @ 00029ccc: push onto a small undo stack (14 entries) */
extern unsigned char g_clock_state_depth;
extern int g_clock_running;
extern unsigned char g_clock_state_stack[16];
void clock_state_push(int v)
{
    if (g_clock_state_depth < 14) {
        g_clock_state_stack[g_clock_state_depth] = g_clock_running;
        g_clock_state_depth++;
        g_clock_running = v;
    }
}

/* ---- from build/var/mod/parts/p29cf4.c */
/* clock_state_pop @ 00029cf4: pop from the undo stack (module flag -oa caches the counter in dl) */
extern unsigned char g_clock_state_depth;
extern int g_clock_running;
extern unsigned char g_clock_state_stack[16];
void clock_state_pop(void)
{
    if (g_clock_state_depth) g_clock_running = g_clock_state_stack[--g_clock_state_depth];
}

/* ---- from build/var/mod/parts/p29d18.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
/* mouse_event_callback @ 00029d18: mouse driver event callback (event mask ev, buttons btn, position x/y or the joystick record p): queue clicks, auto-repeat the map clicks, turn joystick deflection into cursor keys and redraw the cursor (saves every register but eax) */
#include "records.h"
#define pf_ticks ((int (*)(void))pf_ticks)
extern unsigned char g_mouse[2]; extern struct clip_rect g_last_clip_row;
extern int mouse_is_swift(void); extern void move_reset_limits(void), ui_click_push(int, int, int), kbd_held_remove(int), kbd_held_add(int), gfx_get_clip(void *), gfx_set_clip(int, int, int, int);
extern short g_move_panel_active, g_view_zone_active, g_mouse_pointer_mode, g_cursor_busy, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons, g_menu_request, g_cb_saved_clip_x, g_cb_saved_clip_y, g_cb_saved_clip_w, g_cb_saved_clip_h;
extern unsigned char g_ui_screen, g_click_defer_pending, g_opt_double_click_speed; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_cb_clip_row0, g_cb_clip_col0, g_cb_clip_row1, g_cb_clip_col1;
#pragma aux mouse_event_callback modify exact [eax gs];
void mouse_event_callback(int ev, int btn, int x, int y, short *p)
{
    int t, e;
    t = mouse_is_swift();
    x >>= 1;
    if (t) {
        y = ((p[1] + 0x1fc0) * 0x18f + 0x1fa0) / 0x3f40;
        x = ((p[0] + 0x1fc0) * 0x13f + 0x1fa0) / 0x3f40;
    }
    if (!(btn & 3)) {
        g_move_panel_active = 0;
        g_view_zone_active = 0;
        move_reset_limits();
    }
    if (!g_ui_screen && g_mouse_pointer_mode == 1 && (ev & 8) && y > 0x113) {
        e = ev & ~8;
        if (!g_click_defer_pending) {
            g_click_defer_pending = 1;
            t = pf_ticks();
            ev = e;
            g_click_defer_row = y;
            g_click_defer_col = x;
            g_click_defer_deadline = t + g_opt_double_click_speed;
        } else if ((unsigned)pf_ticks() < g_click_defer_deadline) {
            ui_click_push(g_click_defer_row, g_click_defer_col, 8);
            g_click_defer_pending = 0;
            ev = e;
        }
    }
    if (g_mouse_pointer_mode == 1 && (ev & 0xa)) ui_click_push(y, x, btn);
    if (ev & 0xff80) {
        if (ev & 0x1000) {
            kbd_held_remove(0x48);
            kbd_held_remove(0x50);
            if (p[3] < -1000) kbd_held_add(0x48);
            if (p[3] > 1000) kbd_held_add(0x50);
        }
        if (ev & 0x4000) {
            kbd_held_remove(0x47);
            kbd_held_remove(0x49);
            if (p[5] < -1000) kbd_held_add(0x49);
            if (p[5] > 1000) kbd_held_add(0x47);
        }
        if (ev & 0x2000) {
            kbd_held_remove(0x4f);
            kbd_held_remove(0x51);
            if (p[4] > 1000) kbd_held_add(0x4f);
            if (p[4] < -1000) kbd_held_add(0x51);
        }
    }
    if (MOUSEV.on >= 1 && g_mouse_pointer_mode == 1 && !g_cursor_busy) {
        if (MOUSEV.x != y || MOUSEV.y != x) {
            g_mouse_cb_buttons = btn;
            g_cb_saved_clip_x = g_last_clip_row.x;
            g_cb_saved_clip_y = g_last_clip_row.y;
            g_cb_saved_clip_w = g_last_clip_row.w;
            g_mouse_cb_row = y;
            g_cb_saved_clip_h = g_last_clip_row.h;
            g_mouse_cb_col = x;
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
        g_mouse_cb_buttons = btn;
        if (!MOUSEV.x) g_menu_request = 1;
    }
}

#undef pf_ticks
/* ---- from build/var/mod/parts/p2a064.c */
/* mouse_install_handler @ 0002a064: install the mouse event handler for event mask m (INT 33h function 0Ch) */
#include <i86.h>
extern union REGS g_dos_regs_in, g_dos_regs_out; extern struct SREGS g_dos_sregs;
extern void __far mouse_callback_stub();
#pragma aux mouse_install_handler modify [eax];
void mouse_install_handler(int m)
{
    void (__far *h)() = mouse_callback_stub;
    g_dos_regs_in.w.ax = 0xc;
    g_dos_regs_in.w.cx = m;
    g_dos_regs_in.x.edx = FP_OFF(h);
    g_dos_sregs.es = FP_SEG(h);
    int386x(0x33, &g_dos_regs_in, &g_dos_regs_out, &g_dos_sregs);
}

/* ---- from build/var/mod/parts/p2a0b0.c */
extern void mouse_install_handler(int m); /* module prototype */
extern void cursor_hide(void); /* module prototype */
/* mouse_init_cursor @ 0002a0b0: initialise the mouse driver and the cursor state */
#include "records.h"
extern short g_cursor[2];
extern unsigned char g_mouse[2];
void *memmove(void *, const void *, unsigned);
extern int mouse_present(void); extern void mouse_set_range_y(int, int), mouse_set_range_x(int, int), mouse_set_pos(int, int), gfx_set_clip(int, int, int, int); extern char *mouse_read_status(void); extern void *res_get(int, int);
extern short g_mouse_cb_buttons, g_mouse_cb_row, g_mouse_cb_col; extern unsigned char g_cursor_save_rects[]; extern unsigned char g_gfx_show_page, g_cursor_shapes[]; extern int g_res_base_hud;
void mouse_init_cursor(void)
{
    int k, j; char *p; void *q; short mx, my;
    CURSV.enabled = mouse_present();
    if (CURSV.enabled) {
        mouse_set_range_y(0, 0x18f);
        mouse_set_range_x(0, 0x27e);
        mouse_set_pos(0xc8, 0xa0);
        p = mouse_read_status();
        MOUSEV.on = 0;
        g_mouse_cb_buttons = 0;
        MOUSEV.buttons = 0;
        CURSV.sprite = -1;
        CURSV.held_item = -1;
        CURSV.held_identified = 0;
        mx = *(short *)(p + 6);
        my = *(short *)(p + 4);
        g_mouse_cb_row = mx;
        g_mouse_cb_col = my;
        MOUSEV.y = my;
        MOUSEV.page = g_gfx_show_page;
        MOUSEV.x = mx;
        for (k = 0; k < 2; k++)
            for (j = 0; j < 4; j++) *(short *)((char *)&g_cursor_save_rects + (k * 8 + j * 2)) = -1;
        q = res_get(g_res_base_hud + 0x2f, 0);
        memmove(g_cursor_shapes, q, 0x1614);
        gfx_set_clip(0, 0, 0x18f, 0x13f);
        mouse_install_handler(0xffff);
    }
}

extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern int mouse_present(void); extern void mouse_set_range_y(int, int), mouse_set_range_x(int, int), mouse_set_pos(int, int), gfx_set_clip(int, int, int, int); extern char *mouse_read_status(void); extern void *res_get(int, int);
extern short g_mouse_cb_buttons, g_mouse_cb_row, g_mouse_cb_col; extern unsigned char g_cursor_save_rects[]; extern unsigned char g_gfx_show_page, g_cursor_shapes[]; extern int g_res_base_hud;

extern void mouse_reset(void);
/* mouse_refresh_cursor @ 0002a1d0: refresh the mouse cursor (redraw it when it is shown) */
void mouse_refresh_cursor(void)
{
    if (CURSV.enabled) {
        if (MOUSEV.on) cursor_hide();
        mouse_reset();
    }
}

/* ---- from build/var/mod/parts/p2a1f4.c */
/* mouse_poll_buttons @ 0002a1f4: poll the mouse buttons (stored in g_mouse_buttons); returns the left/right bits */
#include "records.h"
#define mouse_read_status ((short *(*)(void))mouse_read_status)
extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern void sys_poll_quit(void); 

int mouse_poll_buttons(void)
{
    sys_poll_quit();
    if (CURSV.enabled) {
        short *p = mouse_read_status();
        MOUSEV.buttons = *p;
        return *p & 3;
    }
    return 0;
}

#undef mouse_read_status
/* ---- from build/var/mod/parts/p2a220.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
/* m2a220: mouse_toggle_capture ends in a call of cursor_show (defined in f2a9f8.c after cursor_hide_at), which 10.0a turns into a jump
   and lays cursor_show's head behind (see the note there). */
#include "records.h"
extern unsigned char g_mouse[2];
extern void mouse_set_pos(int, int);
extern short g_mouse_pointer_mode; extern int g_mouse_saved_row, g_mouse_saved_col;

void mouse_motion(void);
#pragma aux mouse_motion = 0xb8 0x0b 0x00 0x00 0x00 0xcd 0x33 modify [eax ecx edx];
/* mouse_toggle_capture @ 0002a220: toggle mouse capture: restore or save the cursor position, reset the motion counters, redraw the cursor (falls into cursor_show) */
void mouse_toggle_capture(void)
{
    cursor_hide();
    g_mouse_pointer_mode ^= 1;
    if (g_mouse_pointer_mode == 1) {
        mouse_set_pos(g_mouse_saved_row, g_mouse_saved_col);
        MOUSEV.x = g_mouse_saved_row;
        MOUSEV.y = g_mouse_saved_col;
    } else {
        g_mouse_saved_row = MOUSEV.x;
        g_mouse_saved_col = MOUSEV.y;
    }
    mouse_motion();
    cursor_show();
}

/* ---- from build/var/mod/parts/p2a344.c */
extern void cursor_hide(void); /* module prototype */
extern void cursor_show(void); /* module prototype */
/* cursor_set_held_item @ 0002a344: select the item held in hand (tail-calls cursor_show) */
#include "records.h"
extern short g_cursor[2];
#include "world.h"
void *memmove(void *, const void *, unsigned);
 extern void *res_get(int, int);
extern unsigned char g_cursor_item_image[];  
void cursor_set_held_item(short a, unsigned char b)
{
    void *p;
    cursor_hide();
    CURSV.held_identified = 0;
    CURSV.sprite = CURSV.held_item = a;
    if (a != -1) {
        CURSV.sprite = *(short *)(((char *)g_item_types) + a * 0x41 + 0x2d);
        CURSV.held_identified = b;
        p = res_get(CURSV.sprite, 1);
        memmove(g_cursor_item_image, p, 0x20a);
    }
    cursor_show();
}

/* ---- from build/var/mod/parts/p2a3b8.c */
/* mouse_get_clamped @ 0002a3b8: read the mouse position, clamping it to the active region; returns 1 when it was clamped/active */
extern void mouse_set_pos(int, int), move_reset_limits(void);
extern unsigned char g_ui_screen; extern short g_move_panel_active, g_view_zone_active, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons;
int mouse_get_clamped(short *px, short *py, short *pb)
{
    int r, x, y;
    r = 0;
    if (g_ui_screen == 0) {
        if (g_move_panel_active) {
            if (g_mouse_cb_row < 0x124) g_mouse_cb_row = 0x124;
            else if (g_mouse_cb_row > 0x187) g_mouse_cb_row = 0x187;
            if (g_mouse_cb_col < 0x7e) g_mouse_cb_col = 0x7e;
            else if (g_mouse_cb_col > 0xc3) g_mouse_cb_col = 0xc3;
            mouse_set_pos(g_mouse_cb_row, g_mouse_cb_col);
            r = 1;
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
            r = 1;
        }
    } else {
        g_move_panel_active = 0;
        g_view_zone_active = 0;
        move_reset_limits();
    }
    *px = g_mouse_cb_row;
    *py = g_mouse_cb_col;
    *pb = g_mouse_cb_buttons;
    return r;
}

/* ---- from build/var/mod/parts/p2a510.c */
extern void cursor_hide_at(int x, int y); /* module prototype */
extern void cursor_show(void); /* module prototype */
/* gfx_page_show @ 0002a510: show page p; with the mouse cursor active, hide it on the old page and redraw it on the new one */
#include "records.h"
extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern void gfx_set_show_page(unsigned char);
extern short g_cursor_busy; 
void gfx_page_show(int p)
{
    int x, y;
    if (CURSV.enabled && MOUSEV.on >= 1) {
        g_cursor_busy = 1;
        x = MOUSEV.x;
        MOUSEV.on = 0;
        y = MOUSEV.y;
        MOUSEV.page = p;
        cursor_show();
        gfx_set_show_page(p);
        MOUSEV.page = p ^ 1;
        cursor_hide_at(x, y);
        MOUSEV.on = 1;
        g_cursor_busy = 0;
    } else {
        gfx_set_show_page(p);
    }
    MOUSEV.page = p;
}

/* ---- from build/var/mod/parts/p2a5b0.c */
extern void cursor_hide_at(int x, int y); /* module prototype */
extern void cursor_show(void); /* module prototype */
/* MATCH in round 47 (module 0x29c80 -oa) with the held item and its flag as one record (struct HELD g_held_item, .id / .f; include/records.h): the two scalars were -oa memory nodes whose presence ordered the 4-savings tie group (round 38's tietrace class A, t32 before t28); as members they are none. No other change. */
/* NEAR MISS Round 38 (module 0x29c80, real 10.0a): q is an int. 10.0a narrows `x ^ 1` to the narrowest register part (xor al,1 in the else branch, also for an int argument); in ESI, which has no byte part, that is the 16-bit xor si,1, used unextended because q is 32-bit: the original's mov esi,ebx before the call / xor si,1 / push esi / index without movsx come out exactly (24 -> 31 lines only by a 1-byte shift: same size 372). Left: the memmove destination address is formed in ESI in place (orig: mov eax,esi and the address in EAX); tietrace class A: forcing the 4-savings group with t32 before t28 gives 0 lines; tiewhat: insert a node of savings 0-1 at pre-sort 3 or 11, or 5-19 at 13/14/22; sibling spellings (g_held_item != spr, 1 <= g_cursor_shown_count, 1 ^ pg: 7 combinations) neutral. */
/* Round 18 (module 0x29c80, 9 lines): pf_video_copy_page takes a byte page (the else branch pushes eax after xor al,1), while the if branch computes q with xor si,1 and indexes g_cursor_save_under with esi unextended. pf_video_copy_page(short) / (unsigned char) with q short, unsigned short or int: 11-23 lines (worse). Round 27 (re-derived, 0 compiles): the original loads pg as a dword into ebx; gfx_set_show_page gets movzx bl (unsigned char parameter), pagestack_push ebx (int), pf_video_copy_page a char-typed value pushed unextended (else: mov eax,ebx; xor al,1); in the if branch q = pg ^ 1 is formed by a 16-bit xor si,1 and used unextended both as the pf_video_copy_page argument and as the g_cursor_save_under index (mov eax,esi; shl eax,10). An index used without movsx/movzx after a 16-bit op is what 10.0a does for a value whose upper half it knows (copy of the dword pg): the candidates are q as a 16-bit view of a copy of pg (e.g. union or q = pg; ((short *)&q)[0] ^= 1), not tested for lack of budget. */
/* NEAR MISS 372/372 (-3s -ox -oe -oa -ot, module 0x29c80; the other differences in context are call targets shifted by the parked cursor_show). 2026-11-10 (module round, task B4): first difference at 0x2a679: the original copies pg to esi (q) before pagestack_push(pg), xors si 16-bit after the call, pushes esi unextended and indexes the memmove destination through eax = esi; ours computes q after the call (mov eax,ebx; xor al,1; movsx esi,ax). Q1: pagestack_push preserves esi in both. Q2: q is live from before the call in the original (assigned before it). Q3: n/a. Q4: n/a. Tried (3): int q + pf_video_copy_page(short) + q = pg before the call, q ^= 1 after (38 lines); short q with the same statements (12, unchanged); short q + short prototype (17). */
/* NEAR MISS ~8 instr: same open problem as wip/f2a724.c. The original does q = pg in esi before pagestack_push(pg), then a 16-bit `xor si,1`, pushes esi unextended to pf_video_copy_page, and indexes g_cursor_save_under with esi copied to eax (no extension). Findings: a short q fixes the spr*0x41 operand order; a pf_video_copy_page(short) prototype pushes a short unextended; int q gives xor si,1 only with the short prototype. No combination tried gives all three */
/* gfx_page_show_with_item @ 0002a5b0: flip to page pg with the mouse cursor showing item spr (shape c); copies the palette page across */
#include "world.h"
#include "records.h"
void *memmove(void *, const void *, unsigned);
extern void gfx_set_show_page(unsigned char), pagestack_push(int), pf_video_copy_rect(int, int, int, int, int, int, int), pagestack_pop(void);
extern void *res_get(int, int);
extern short g_cursor_busy;
extern unsigned char g_cursor_item_image[], g_cursor_save_under[][0x400]; extern unsigned char g_mouse[2];
extern void pf_video_copy_page(int);
extern short g_cursor[2];
void gfx_page_show_with_item(int pg, short spr, unsigned char c)
{
    int mx, my; int q; void *img;
    if (CURSV.enabled && MOUSEV.on >= 1) {
        g_cursor_busy = 1;
        if (spr != CURSV.held_item) {
            CURSV.held_item = spr;
            CURSV.sprite = spr;
            if (spr != -1) {
                CURSV.sprite = *(short *)(((char *)g_item_types) + spr * 0x41 + 0x2d);
                img = res_get(CURSV.sprite, 1);
                memmove(g_cursor_item_image, img, 0x20a);
            }
        }
        CURSV.held_identified = c;
        mx = MOUSEV.x;
        MOUSEV.on = 0;
        my = MOUSEV.y;
        MOUSEV.page = pg;
        cursor_show();
        gfx_set_show_page(pg);
        pagestack_push(pg);
        q = pg ^ 1;
        pf_video_copy_page(q);
        MOUSEV.page = pg ^ 1;
        memmove(g_cursor_save_under[q], g_cursor_save_under[pg], 0x400);
        cursor_hide_at(mx, my);
        pagestack_pop();
        MOUSEV.on = 1;
        g_cursor_busy = 0;
        MOUSEV.page = pg;
    } else {
        gfx_set_show_page(pg);
        pagestack_push(pg);
        pf_video_copy_page(pg ^ 1);
        MOUSEV.page = pg ^ 1;
        pagestack_pop();
    }
}

/* ---- from build/var/mod/parts/p2a724.c */
extern void cursor_hide_at(int x, int y); /* module prototype */
extern void cursor_show(void); /* module prototype */
/* MATCH (round 47, module 0x29c80 -oa): the cursor record (struct cursor_state g_cursor: on, spr, id, f) and the mouse record (struct mouse_state g_mouse: x, y, b, on, pg) as one symbol each (include/records.h). As eight scalars they were eight -oa memory nodes; the grid of round 47 (which of them are members) gives 0 lines for this function and for gfx_page_show_with_item only with all eight as members. No other change; the notes below describe the scalar forms. */
/* NEAR MISS (round 47) 10 -> 6 instruction lines, 416 -> 420/420 bytes in module 0x29c80: the held item and its flag as one record (struct HELD, as gfx_page_show_with_item which matches with it): spr is in esi at entry as the original and everything equals it except the memmove destination: the original copies q (mov eax,esi; shl eax,0xa; add eax,OFFSET; push eax), ours shifts esi in place. Named with the real trace: the shift temp t36 has EAX and ESI at moves-saved 2 only if the + OFFSET temp t40 was allocated before it (as t32 before t28 in gfx_page_show_with_item); here t36 precedes t40 in the 4-savings tie group. Replay (tw.py): removing mx or my or one of the temps of the image block, or inserting one node of any savings at pre-sort 17..33 (the memory nodes and parameters) gives it. 22 compiles, none: six sibling spellings and their combination, the three final stores in the listing's order, q assigned in the argument, pg ^ 1 in the else branch (all the same 6); 0x585fc / 0x585fe as members of the held record (8-15), the mouse position / state 0x59e31..0x59e39 as one record (8-18). Most likely untested cause: one more global of this function is a scalar memory node in the original (or the held flag is not in the record while the id is), i.e. the exact extent of the 0x585fc.. and 0x59e31.. records. */
/* NEAR MISS Round 38 (module 0x29c80 with gfx_page_show_with_item's int q, real 10.0a): the whole q / memmove / else tail now equals the original (int q: xor si,1, address through eax); the 86 lines (416/420 bytes) are only the top: spr in EAX/AX here, ESI in the original (gfx_page_show_with_item's spr takes EDX in both), and the encodings that follow from it (cwde vs movsx eax,si, ax vs si stores: the 4 bytes). tietrace class C (no tie order: spr t3 savings 4); 7 sibling spellings from gfx_page_show_with_item (spr != g_cursor_shown_count >= 1, declaration order) neutral. */
/* NEAR MISS (round 19): 9 lines in module 0x29c80 (-oa). First difference: spr is loaded into esi at entry in the original (ours eax, the g_cursor_shown_count temp then takes esi instead of eax), and the original converts spr with `movsx eax,si` between the two stores g_held_item = spr / DAT_000585fe = spr (the int copy conflicts with spr, so they get two registers); ours stores both and widens in place (cwde). Then the item-table address operand tie of recipe 42. Not explained: what keeps eax..ecx from spr in the original. Tried: DAT_000585fe = g_held_item = spr (9), the DAT_000585fe store moved after the -1 test head (9). 3 real compiles. Round 27 (re-derived, 0 compiles): the original loads pg as a dword into ebx; gfx_set_show_page gets movzx bl (unsigned char parameter), pagestack_push ebx (int), pf_video_copy_page a char-typed value pushed unextended (else: mov eax,ebx; xor al,1); in the if branch q = pg ^ 1 is formed by a 16-bit xor si,1 and used unextended both as the pf_video_copy_page argument and as the g_cursor_save_under index (mov eax,esi; shl eax,10). An index used without movsx/movzx after a 16-bit op is what 10.0a does for a value whose upper half it knows (copy of the dword pg): the candidates are q as a 16-bit view of a copy of pg (e.g. union or q = pg; ((short *)&q)[0] ^= 1), not tested for lack of budget. */
/* NEAR MISS 416/420 under the module's -oa (40 lines), 420/420 without (18 lines; module 0x29c80). 2026-11-10 (module round, task B4): same problem as gfx_page_show_with_item (q = pg ^ 1 kept in esi, the memmove destination formed in eax from a copy); not worked separately. Q1: no clobber. Q2: q is not live after the memmove in the original either, so the copy is not a longer range. Q3/Q4: n/a. Tried: none this round (shares gfx_page_show_with_item's 3 experiments). */
/* NEAR MISS 1 byte: everything matches except the memmove destination: the original copies q (pg ^ 1, in esi) to eax before the shift, this version shifts esi in place. Needed: sprite pointer through a local, q an int variable (gives the 16-bit xor si,1 and the push esi). Tried: q unsigned, char-pointer address form */
/* 2026-11-10: with my = g_mouse; mx = g_mouse_col; cursor_hide_at(my, mx) (names then swapped; this file) the mouse slots match and only the 1-byte memmove destination is left (shift in place vs mov eax,esi copy; classify SHAPE 8/18 because of the address shift). q types, pg types, no q (CSE of pg ^ 1), &x[q][0] and *(x + q) forms do not change it */
/* [2026-11-09: declaration order from an automatic sweep, 25 diff lines with -3s -ox -oe -ot -w0] */
/* gfx_page_copy_region_with_item @ 0002a724: copy region (x, y, w, h) of page pg to the other page with the mouse cursor showing item spr (shape c) */
#include "world.h"
#include "records.h"
void *memmove(void *, const void *, unsigned);
extern void gfx_set_show_page(unsigned char), pagestack_push(int), pf_video_copy_rect(int, int, int, int, int, int, int), pagestack_pop(void);
extern void *res_get(int, int);
extern short g_cursor_busy;
extern unsigned char g_cursor_item_image[], g_cursor_save_under[][0x400]; extern unsigned char g_mouse[2];
extern short g_cursor[2];
void gfx_page_copy_region_with_item(int pg, short spr, unsigned char c, int x, int y, int w, int h)
{
    void *img; int mx; int my; int q;
    if (CURSV.enabled && 1 <= MOUSEV.on) {
        g_cursor_busy = 1;
        if (CURSV.held_item != spr) {
            CURSV.held_item = spr;
            CURSV.sprite = spr;
            if (spr != -1) {
                CURSV.sprite = *(short *)(((char *)g_item_types) + spr * 0x41 + 0x2d);
                img = res_get(CURSV.sprite, 1);
                memmove(g_cursor_item_image, img, 0x20a);
            }
        }
        CURSV.held_identified = c;
        mx = MOUSEV.x;
        my = MOUSEV.y;
        MOUSEV.on = 0;
        MOUSEV.page = pg;
        cursor_show();
        gfx_set_show_page(pg);
        pagestack_push(pg);
        q = pg ^ 1;
        pf_video_copy_rect(q, x, y, x, y, w, h);
        MOUSEV.page = 1 ^ pg;
        memmove(g_cursor_save_under[q], g_cursor_save_under[pg], 0x400);
        cursor_hide_at(mx, my);
        pagestack_pop();
        MOUSEV.page = pg;
        MOUSEV.on = 1;
        g_cursor_busy = 0;
    } else {
        gfx_set_show_page(pg);
        pagestack_push(pg);
        pf_video_copy_rect(1 ^ pg, x, y, x, y, w, h);
        MOUSEV.page = 1 ^ pg;
        pagestack_pop();
    }
}

/* ---- from build/var/mod/parts/p2a8c8.c */
extern void cursor_hide_at(int x, int y); /* module prototype */
extern void cursor_show(void); /* module prototype */
/* gfx_page_copy_region @ 0002a8c8: copy region (x, y, w, h) of page pg to the other page, keeping the mouse cursor intact when it overlaps */
#include "records.h"
extern short g_cursor[2];
extern unsigned char g_mouse[2];
void *memmove(void *, const void *, unsigned);
extern void pf_video_copy_rect(int, int, int, int, int, int, int);
extern short g_cursor_busy; extern unsigned char g_cursor_save_under[][0x400];
void gfx_page_copy_region(int pg, int x, int y, int w, int h)
{
    int cx, cy, old;
    if (CURSV.enabled && MOUSEV.on >= 1) {
        cx = MOUSEV.x;
        g_cursor_busy = 1;
        if (cx + 0x20 < x || cx > x + w || (cy = MOUSEV.y) + 0x10 < y || cy > y + h) {
            pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h);
        } else {
            old = MOUSEV.page;
            MOUSEV.on--;
            MOUSEV.page = pg;
            cursor_show();
            pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h);
            memmove(g_cursor_save_under[pg ^ 1], g_cursor_save_under[pg], 0x400);
            cursor_hide_at(cx, cy);
            MOUSEV.on++;
            MOUSEV.page = old;
        }
        g_cursor_busy = 0;
    } else {
        pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h);
    }
}

/* ---- from build/var/mod/parts/p2a9f8.c */
extern int mouse_get_clamped(short *px, short *py, short *pb); /* module prototype */
/* gfx_page_show_back @ 0002a9f8: show the back page; with the mouse cursor active, copy the cursor save area to the new page */
#include "records.h"
#define pf_video_copy_page ((void (*)(unsigned char))pf_video_copy_page)
#define pagestack_push ((void (*)(unsigned char))pagestack_push)
extern short g_cursor[2];
extern unsigned char g_mouse[2];
void *memmove(void *, const void *, unsigned);
extern void cursor_hide(void), pagestack_pop(void);
extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][0x400];
void gfx_page_show_back(void)
{
    int old;
    if (CURSV.enabled && MOUSEV.on >= 1) {
        g_cursor_busy = 1;
        old = MOUSEV.page;
        pagestack_push(g_gfx_show_page);
        pf_video_copy_page(g_gfx_show_page ^ 1);
        MOUSEV.page = g_gfx_show_page ^ 1;
        memmove(g_cursor_save_under[MOUSEV.page], g_cursor_save_under[old], 0x400);
        cursor_hide();
        pagestack_pop();
        g_cursor_busy = 0;
        MOUSEV.on++;
        MOUSEV.page = old;
    } else {
        pagestack_push(g_gfx_show_page);
        pf_video_copy_page(g_gfx_show_page ^ 1);
        pagestack_pop();
    }
}

extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern void cursor_hide(void), pagestack_pop(void);
extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][0x400];

extern void gfx_put_block(unsigned char *, int, int, int, int); 
/* cursor_hide: hide the mouse cursor (restore the saved background) when the last show is undone */
void cursor_hide(void)
{
    if (!CURSV.enabled) return;
    if (--MOUSEV.on) return;
    pagestack_push(MOUSEV.page);
    gfx_put_block(g_cursor_save_under[MOUSEV.page], MOUSEV.x, MOUSEV.y, 0x20, 0x10);
    pagestack_pop();
}

extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern void cursor_hide(void), pagestack_pop(void);
extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][0x400];

/* cursor_hide_at: the same at an explicit position */
void cursor_hide_at(int x, int y)
{
    if (!CURSV.enabled) return;
    if (--MOUSEV.on) return;
    pagestack_push(MOUSEV.page);
    gfx_put_block(g_cursor_save_under[MOUSEV.page], x, y, 0x20, 0x10);
    pagestack_pop();
}

extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern void cursor_hide(void), pagestack_pop(void);
extern short g_cursor_busy; extern unsigned char g_gfx_show_page, g_cursor_save_under[][0x400];

extern void gfx_draw_image_clipped(int, int, int, unsigned char *); extern short g_view_zone_active; extern unsigned char g_cursor_shapes[], g_cursor_item_image[];
 extern void gfx_get_block(void *, int, int, int, int); extern int view_target_at_cursor(int, int);
extern short g_cursor_shapes_enabled;
/* cursor_show @ 0002a288: show the mouse cursor (the first show saves the background and draws the cursor in the shape for
   the spot under it). Defined here, after cursor_hide_at, although its entry is at 0x2a288: mouse_toggle_capture ends in a call of it,
   which 10.0a turns into a jump (call + ret), and the optimiser's StraightenCode hauls the code at the jump target up behind
   that jump as far as the first unconditional transfer (the `jmp` of the r == 2 case). The rest of the body stays here,
   at 0x2ab6c, where the source defines the function (round 49). */
void cursor_show(void)
{
    int r;
    if (!CURSV.enabled) return;
    if (!MOUSEV.on) {
        pagestack_push(MOUSEV.page);
        mouse_get_clamped(&MOUSEV.x, &MOUSEV.y, &MOUSEV.buttons);
        gfx_get_block(g_cursor_save_under[MOUSEV.page], MOUSEV.x, MOUSEV.y, 0x20, 0x10);
        r = view_target_at_cursor(MOUSEV.x, MOUSEV.y);
        if (g_cursor_shapes_enabled) {
            if (r == 2) gfx_draw_image_clipped(1, MOUSEV.x, MOUSEV.y, g_cursor_shapes);
            else if (r == 1) gfx_draw_image_clipped(2, MOUSEV.x, MOUSEV.y, g_cursor_shapes);
            else if (CURSV.sprite != -1) {
                gfx_draw_image_clipped(0, MOUSEV.x, MOUSEV.y, g_cursor_shapes);
                gfx_draw_image_clipped(0, MOUSEV.x, MOUSEV.y, g_cursor_item_image);
            } else if (g_view_zone_active >= 3) gfx_draw_image_clipped(g_view_zone_active, MOUSEV.x, MOUSEV.y, g_cursor_shapes);
            else gfx_draw_image_clipped(0, MOUSEV.x, MOUSEV.y, g_cursor_shapes);
        }
        pagestack_pop();
    }
    MOUSEV.on++;
}

#undef pf_video_copy_page
#undef pagestack_push
/* ---- from build/var/mod/parts/p2ac0c.c */
/* mouse_begin_view_click @ 0002ac0c: set a flag word */
extern short g_view_zone_active;
void mouse_begin_view_click(void) { g_view_zone_active = 1; }

/* ---- from build/var/mod/parts/p2ac38.c */
/* mouse_click_move @ 0002ac38: click at (x, y) on the movement panel (big compass) or on the map's scroll arrows: set the move direction, scroll the map */
struct R { short x0, y0, x1, y1, dx, dy; };
extern struct R g_move_panel_zones[7], g_view_click_zones[8];
extern short g_view_zone_active, g_move_panel_active, g_move_intent_a, g_move_intent_b;
extern void move_set_limit(int, int);
void mouse_click_move(int x, int y)
{
    int i;
    if (!g_view_zone_active && x >= 0x124 && x <= 0x187 && y >= 0x7e && y <= 0xc3) {
        g_move_panel_active = 1;
        for (i = 0; i < 7; i++) {
            if (x >= g_move_panel_zones[i].x0 && x <= g_move_panel_zones[i].x1 && y >= g_move_panel_zones[i].y0 && y <= g_move_panel_zones[i].y1) {
                g_move_intent_a = g_move_panel_zones[i].dx;
                g_move_intent_b = g_move_panel_zones[i].dy;
                return;
            }
        }
    } else if (g_view_zone_active && x >= 4 && x < 0x104 && y >= 0x11 && y < 0x120) {
        g_view_zone_active = 1;
        for (i = 0; i < 8; i++) {
            if (x >= g_view_click_zones[i].x0 && x <= g_view_click_zones[i].x1 && y >= g_view_click_zones[i].y0 && y <= g_view_click_zones[i].y1) {
                g_move_intent_a = g_view_click_zones[i].dx;
                g_move_intent_b = g_view_click_zones[i].dy;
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

/* ---- from build/var/mod/parts/p2ae30.c */
extern void mouse_click_move(int x, int y); /* module prototype */
/* mouse_poll_move_input @ 0002ae30: poll the mouse: buttons into g_mouse_buttons; in capture mode read the motion counters (x clamped to +-160, right button drags it), otherwise act on the left button */
#include "records.h"
#define mouse_read_status ((short *(*)(void))mouse_read_status)
extern short g_cursor[2];
extern unsigned char g_mouse[2];
extern void sys_poll_quit(void), move_reset_limits(void); 
extern short g_mouse_pointer_mode, g_move_panel_active, g_view_zone_active;
extern int g_move_forward, g_move_turn, g_move_strafe, g_mouse_turn_accum;
short mickeys(void);
#pragma aux mickeys = 0xb8 0x0b 0x00 0x00 0x00 0xcd 0x33 value [dx] modify [eax];
short mickeys_y(void);
#pragma aux mickeys_y = value [cx];
void mouse_poll_move_input(void)
{
    if (CURSV.enabled) {
        sys_poll_quit();
        if (CURSV.enabled) MOUSEV.buttons = *mouse_read_status();
        if (!g_mouse_pointer_mode) {
            g_move_forward = mickeys();
            g_move_turn = mickeys_y();
            g_move_strafe = 0;
            if (MOUSEV.buttons & 2) {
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
        if (MOUSEV.buttons) {
            if (MOUSEV.buttons & 1) mouse_click_move(MOUSEV.x, MOUSEV.y);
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

/* ---- module data _DATA 000585fc-0005a7f8 (docs/data/dataown.CODE2.csv: certain (ref; some shared)), generated by tools/data2c.py */
short g_cursor[2] = { 0 };
short g_held_item = 0;   /* type from another module's declaration */
unsigned char g_held_item_flag = 0;   /* type from another module's declaration */
unsigned char g_cursor_item_image[522] = { 0 };
unsigned char g_cursor_shapes[5652] = { 0 };
unsigned char g_cursor_save_rects[2] = { 0 };
unsigned char g_cursor_save_rects_1[2] = { 0 };   /* a field at an unaligned address, named by other modules only: bytes */
unsigned char g_cursor_save_rects_2[2] = { 0 };   /* a field at an unaligned address, named by other modules only: bytes */
unsigned char g_cursor_save_rects_3[2] = { 0 };   /* a field at an unaligned address, named by other modules only: bytes */
unsigned char g_cursor_save_rects_4[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
unsigned char g_mouse[2] = { 0 };
unsigned char g_mouse_col[2] = { 0 };   /* a field at an unaligned address, named by other modules only: bytes */
unsigned char g_mouse_buttons[2] = { 0 };   /* a field at an unaligned address, named by other modules only: bytes */
unsigned char g_cursor_shown_count[2] = { 0, 0 };   /* no name in the sources */
unsigned char g_cursor_page = 0;   /* type from another module's declaration */
unsigned char g_cursor_save_under[2][0x400] = { 0 };
unsigned char g_click_queue[122] = { 0 };   /* only other modules name it: bytes */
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
struct R g_move_panel_zones[7] = {
    0x124, 0x95, 0x144, 0xab, 3, -1,
    0x135, 0x7e, 0x155, 0x94, 1, -1,
    0x135, 0xac, 0x155, 0xc2, 1, 1,
    0x145, 0x95, 0x165, 0xab, 0, -1,
    0x156, 0x7e, 0x175, 0x94, 2, -1,
    0x156, 0xac, 0x175, 0xc2, 2, 1,
    0x166, 0x95, 0x185, 0xab, 0, 1
};
struct R g_view_click_zones[8] = {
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
unsigned char g_level_save_inhibit = 0;   /* type from another module's declaration */
struct SREGS g_dos_sregs = { 0 };
unsigned char g_pad_0005a7aa[2] = { 1, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
union REGS g_dos_regs_in = { 0 };
union REGS g_dos_regs_out = { 0 };
int g_game_clock = 0;
int g_clock_running = 0;
unsigned char g_clock_state_depth = 0;
unsigned char g_pad_0005a7ed[3] = { 0, 0xca, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int g_mouse_saved_row = 0;
int g_mouse_saved_col = 0;
/* ---- end of module data _DATA */
