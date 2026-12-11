/* Unit test (docs/REFACTOR.md, section 5.8 "direct callback tests"): the C mouse event handler of CODE.2 behind the
   driver callback stub, pf_mouse_event_callback of m29c80 (unmodified object), called as the stub calls it (event mask, buttons,
   CX, DX, joystick record).  Its callees outside m29c80 are fakes that record what arrives (click queue push
   ui_click_push, held-key list pf_key_held_remove / pf_key_held_add, clock pf_ticks, device type pf_mouse_is_swift, the
   movement limits reset move_reset_limits) or
   counting stubs (the cursor drawing).  The state it reads is set by name (m2c0c0's mode flags, m307e8's screen mode,
   m390d0's clip record are data stubs).  Per case: the pushes, the key operations, the stubs hit and the state after.
   Not a twin: CODE.1's handler FUN_000150c0 only moves the cursor (t_mhand1.c). */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
#ifdef TEST_MODULAR
#include "pf_host.h"   /* step 3.13: the engine's services registered with the platform (as sys_register_hooks does) */
extern void mouse_on_event(int, int, int, int, short *);
#endif
#include "fixes.h"
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): the handlers record into the input ring; the drain applies the logic functions (as
   sys_register_hooks sets it up with the switch) */
extern void input_rec_tick(void), input_rec_key(int), mouse_on_driver(int, int, int, int, short *), mouse_on_click(int, int, int, int, short *);
extern void input_set_appliers(void (*)(void), void (*)(int), void (*)(int, int, int, int, short *));
extern void input_drain(void);
#endif
/* covers: pf_mouse_event_callback */
#pragma aux pf_mouse_event_callback modify exact [eax gs];
extern void pf_mouse_event_callback(int ev, int btn, int x, int y, short *p);
extern short g_move_panel_active, g_view_zone_active, g_mouse_pointer_mode, g_cursor_busy, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons, g_menu_request;
extern unsigned char g_ui_screen, g_click_defer_pending, g_opt_double_click_speed, g_mouse[];
extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col;
extern struct clip_rect g_last_clip_row;
#define MOUSEV (*(struct mouse_state *)g_mouse)

static char log_[400]; static int clock_, swift;
static void add(const char *f, int a, int b, int c) { sprintf(log_ + strlen(log_), f, a, b, c); }
void ui_click_push(int a, int b, int c) { add(" push(%d,%d,%d)", a, b, c); }
void pf_key_held_remove(int k) { add(" up(%x)", k, 0, 0); }
void pf_key_held_add(int k) { add(" down(%x)", k, 0, 0); }
int pf_ticks(void) { return clock_; }
int pf_mouse_is_swift(void) { return swift; }
void move_reset_limits(void) { add(" reset_limits", 0, 0, 0); }   /* the end of a held click (step 3.12: a game hook; logged, not a stub) */

static void ev(const char *name, int e, int btn, int cx, int dx, short *p)
{
    log_[0] = 0; t_stub_reset();
    pf_mouse_event_callback(e, btn, cx, dx, p);
#if FIX_B1123
    input_drain();                  /* the button part, recorded by the callback, applied as the main side's next poll does */
#endif
    printf("%s:%s stubs:", name, log_); t_stub_report();
    t_line(" | a6be=%d a6bc=%d a79c=%d a790=%u a794=%d a798=%d a6b4=%d a6b6=%d a6b8=%d a6c2=%d clip=%d,%d,%d,%d", g_move_panel_active, g_view_zone_active, g_click_defer_pending, g_click_defer_deadline,
           g_click_defer_row, g_click_defer_col, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons, g_menu_request, g_last_clip_row.x, g_last_clip_row.y, g_last_clip_row.w, g_last_clip_row.h);
}

extern void pointer_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    static short joy[6] = { 0, 0, 0, -2000, 2000, -2000 }, sw[6] = { -0x1fc0, 0x1f80, 0, 0, 0, 0 };
#ifdef TEST_MODULAR
#if FIX_B1123
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_mouse = mouse_on_driver; pf_set_host_ops(&h); input_set_appliers(0, 0, mouse_on_click); }
#else
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_mouse = mouse_on_event; pf_set_host_ops(&h); }
#endif
#endif
#ifdef TEST_MODULAR
    pointer_register();   /* step 3.9z: the game registers its hooks with the engine at start-up (the reference has them built in) */
#endif
    t_stub_counting = 1;
    g_mouse_pointer_mode = 1; g_opt_double_click_speed = 9; g_ui_screen = 0; g_last_clip_row.x = 1; g_last_clip_row.y = 2; g_last_clip_row.w = 3; g_last_clip_row.h = 4;
    g_move_panel_active = g_view_zone_active = 7;
    ev("release", 4, 0, 200, 100, joy);
    t_check("release clears the drag state", g_move_panel_active | g_view_zone_active, 0);
    ev("left press", 2, 1, 200, 100, joy);
    t_prop("left press queues (row, column, buttons)", strstr(log_, "push(100,100,1)") != 0);
    g_mouse_pointer_mode = 0; ev("press, capture mode", 2, 1, 200, 100, joy); t_prop("no push in capture mode", !strstr(log_, "push")); g_mouse_pointer_mode = 1;
    clock_ = 50; ev("right press below the view", 8, 2, 300, 0x120, joy);
    t_check("double click armed", g_click_defer_pending, 1); t_check("deadline = clock + DAT_0005c025", g_click_defer_deadline, 59);
    clock_ = 55; ev("second right press in time", 8, 2, 300, 0x120, joy);
    t_prop("double click queued with code 8", strstr(log_, "push(288,150,8)") != 0);
    clock_ = 60; ev("right press, re-arm", 8, 2, 300, 0x120, joy); clock_ = 80; ev("second right press too late", 8, 2, 300, 0x120, joy);
    ev("right press above the view row", 8, 2, 300, 0x100, joy);
    g_ui_screen = 1; ev("right press, other screen mode", 8, 2, 300, 0x120, joy); g_ui_screen = 0;
    ev("joystick y", 0x1000, 0, 200, 100, joy);
    ev("joystick x", 0x2000, 0, 200, 100, joy);
    ev("joystick z", 0x4000, 0, 200, 100, joy);
    MOUSEV.on = 1; MOUSEV.x = 5; MOUSEV.y = 5; g_cursor_busy = 0;
    ev("move with the cursor shown", 1, 0, 64, 32, joy);
    t_check("cursor position row", g_mouse_cb_row, 32); t_check("cursor position column", g_mouse_cb_col, 32);
    g_cursor_busy = 1; ev("move, cursor locked", 1, 0, 80, 40, joy); g_cursor_busy = 0;
    MOUSEV.x = 0; ev("row 0 opens the game menu", 1, 0, 64, 0, joy); t_check("menu request", g_menu_request, 1);
    swift = 1; ev("3D device: position from the record", 2, 1, 0, 0, sw); swift = 0;
    return t_done();
}
