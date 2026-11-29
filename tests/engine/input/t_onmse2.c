/* Unit test (docs/REFACTOR.md 6.4, step 3.2a): the logic half of CODE.2's mouse event handler, mouse_on_event
   (src/engine/input/mouse.c), called directly with screen coordinates: row = DX, col = CX / 2 (what the C entry
   pf_mouse_event_callback passes on).  MODULAR-ONLY: the function was made in phase 3.  Inputs, fakes and printed lines are
   those of t_mhand2.c, the test of pf_mouse_event_callback, so the expected output is the reference's mhand2 output
   (tests/expected/code2/mhand2.txt) line for line.  Its callees outside m29c80 are fakes that record what arrives (click queue push
   ui_click_push, held-key list pf_key_held_remove / pf_key_held_add, clock pf_ticks, device type pf_mouse_is_swift, the
   movement limits reset move_reset_limits) or
   counting stubs (the cursor drawing).  The state it reads is set by name (m2c0c0's mode flags, m307e8's screen mode,
   m390d0's clip record are data stubs).  Per case: the pushes, the key operations, the stubs hit and the state after.
   Not a twin: CODE.1's handler FUN_000150c0 only moves the cursor (t_mhand1.c). */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* covers: mouse_on_event */
extern void mouse_on_event(int ev, int btn, int row, int col, short *p);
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
int view_target_at_cursor(int row, int col) { add(" target_at(%d,%d)", row, col, 0); return 0; }   /* pointer.c's other hook (not reached: the cursor is a stub); a fake, so that its object (src/game/monster/kinds.c since lane 4.M1) and the game state it reads stay out of the test */

static void ev(const char *name, int e, int btn, int cx, int dx, short *p)
{
    log_[0] = 0; t_stub_reset();
    mouse_on_event(e, btn, dx, cx >> 1, p);
    printf("%s:%s stubs:", name, log_); t_stub_report();
    t_line(" | a6be=%d a6bc=%d a79c=%d a790=%u a794=%d a798=%d a6b4=%d a6b6=%d a6b8=%d a6c2=%d clip=%d,%d,%d,%d", g_move_panel_active, g_view_zone_active, g_click_defer_pending, g_click_defer_deadline,
           g_click_defer_row, g_click_defer_col, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons, g_menu_request, g_last_clip_row.x, g_last_clip_row.y, g_last_clip_row.w, g_last_clip_row.h);
}

extern void pointer_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    static short joy[6] = { 0, 0, 0, -2000, 2000, -2000 }, sw[6] = { -0x1fc0, 0x1f80, 0, 0, 0, 0 };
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
