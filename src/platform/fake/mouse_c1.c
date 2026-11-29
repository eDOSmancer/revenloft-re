/* @modular CODE1 */
/* backend fake: replaces src/platform/dos/mouse.c */
/* The fake platform backend of CODE.1, mouse (pf_input.h; docs/REFACTOR.md 4.2, 5.6 and 6.4 step 3.1): what
   src/platform/dos/mouse.c (m1cef0, int 33h) provides, for the relinked program of the integration tests
   (`backend=fake`, tools/refactor/relink.py).
   A mouse with two buttons is reported present.  Clicks come from the script (tests/fake/script/script.c): the status poll
   pf_mouse_read_status reports "no button" for 8 polls, delivering the position through the game's own mouse callback (the
   stub pf_mouse_callback_stub entered by tests/fake/script/fire.asm as the driver would; repeated until the game's position
   variables g_cursor_drawn_x / g_cursor_drawn_y hold it), then "left button" for one poll.  Script coordinates are the
   game's (x = the driver's DX, y = CX / 2).  Defines every public symbol of m1cef0. */
#include "pf_input.h"
#include "script.h"
extern void fk_fire(int ax, int bx, int cx, int dx);
extern short g_cursor_drawn_x, g_cursor_drawn_y;    /* m150c0: the position the callback stored */

unsigned char *g_mouse_rm_buf = 0; unsigned g_mouse_rm_seg = 0; unsigned short g_mouse_rm_sel = 0;
short g_mouse_present[3] = { 1, 2, 0 };       /* reset result: present, buttons, special device */
short g_mouse_status_buttons[4];                      /* status: buttons, -, y, x */
short g_mouse_button_count, g_mouse_swift, g_pad_00038a62, g_mouse_status_col, g_mouse_status_row;
unsigned char g_dpmi_rm_regs[0x32];

static int phase;
void pf_rm_int33(void *rmregs) { rmregs = rmregs; }
int pf_mouse_query_swift(void) { return 0; }
short *pf_mouse_reset(void) { return g_mouse_present; }
void pf_mouse_set_pos(int x, int y) { g_mouse_status_buttons[3] = (short)x; g_mouse_status_buttons[2] = (short)y; }
short *pf_mouse_read_status(void)
{
    int x, y;
    g_mouse_status_buttons[0] = 0;
    if (fk_next() != FK_CLICK) { fk_stall(); return g_mouse_status_buttons; }
    x = fk_arg(0); y = fk_arg(1);
    if (phase < 8) {
        if (g_cursor_drawn_x != x || g_cursor_drawn_y != y) fk_fire(1, 0, 2 * y, x);
        g_mouse_status_buttons[2] = (short)y; g_mouse_status_buttons[3] = (short)x; phase++;
        if (phase == 8 && (g_cursor_drawn_x != x || g_cursor_drawn_y != y)) { phase = 7; fk_stall(); }   /* cursor not shown yet */
    } else {
        g_mouse_status_buttons[0] = 1; phase = 0; fk_pop();
    }
    return g_mouse_status_buttons;
}
void pf_mouse_set_range_x(int lo, int hi) { lo = lo; hi = hi; }
void pf_mouse_set_range_y(int lo, int hi) { lo = lo; hi = hi; }
void mouse_wait_release(void) { }
void mouse_wait_click_or_key(void) { }
