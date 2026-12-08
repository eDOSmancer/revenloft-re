/* @modular CODE2 */
/* backend fake: replaces src/platform/dos/mouse.c */
/* The fake platform backend of CODE.2, mouse (pf_input.h; docs/REFACTOR.md 4.2, 5.6 and 6.4 step 3.1): what
   src/platform/dos/mouse.c (m43aa0, int 33h) provides, for the relinked program of the integration tests
   (`backend=fake`, tools/refactor/relink.py).
   A two-button mouse is reported present.  Clicks come from the script: the press and the release are delivered
   through the game's own mouse callback (the stub pf_mouse_callback_stub entered by tests/fake/script/fire.asm as the driver would:
   it queues the click and moves the cursor), the status poll pf_mouse_read_status reports the button for 8 polls after the
   press.  Script coordinates are the game's (row, column).  The reset is the first call after the start-up seed
   (rng_seed_from_ticks(0) reads the BIOS tick): it re-seeds the generator with a constant.  Defines every public symbol. */
#include <stdlib.h>
#include "pf_input.h"
#include "script.h"
extern void fk_fire(int ax, int bx, int cx, int dx);

int g_mouse_rm_buf, g_mouse_rm_seg; short g_mouse_rm_sel;
unsigned char g_dpmi_rm_regs[0x32];
short g_mouse_present[3] = { 1, 2, 0 };       /* reset result: present, buttons, special device */
short g_mouse_status_buttons[4];                      /* status: buttons, -, column, row */
short g_mouse_button_count, g_mouse_swift, g_mouse_status_col, g_mouse_status_row;

static int phase, seeded, idle, aphase, autos; static unsigned long idle_frame;
void pf_rm_int33(void *rmregs) { rmregs = rmregs; }
int pf_mouse_query_swift(void) { return 0; }
short *pf_mouse_reset(void) { if (!seeded) { seeded = 1; srand(1); } return g_mouse_present; }
void pf_mouse_set_pos(int row, int col) { g_mouse_status_buttons[3] = (short)row; g_mouse_status_buttons[2] = (short)col; }
short *pf_mouse_read_status(void)
{
    int row, col, right, k;
    fk_count(4);
    if (fk_next() != FK_CLICK) {
        /* a wait for a click the script does not give (2000 polls without a main-loop iteration: inside a game
           function the script called, or a message the game shows) gets the `auto` click, else the run ends */
        if (fk_frames != idle_frame) { idle_frame = fk_frames; idle = 0; autos = 0; }
        if (idle == 1000 && !fk_in_cmd) {     /* the game waits in a loop of its own: script commands may run here */
            fk_cmd_ok = 1; k = fk_next(); fk_cmd_ok = 0;
            if (k == FK_CLICK) { idle = 0; return pf_mouse_read_status(); }
        }
        if (fk_auto_row >= 0 && (++idle >= 2000 || aphase)) {
            if (aphase == 0 && ++autos > 50) fk_fail(6, "50 auto clicks without a main-loop iteration");
            if (aphase == 0) { fk_log("auto click %d %d clock %lu", fk_auto_row, fk_auto_col, fk_clock); fk_fire(2, 1, 2 * fk_auto_col, fk_auto_row); g_mouse_status_buttons[2] = (short)fk_auto_col; g_mouse_status_buttons[3] = (short)fk_auto_row; }
            g_mouse_status_buttons[0] = 1;
            if (++aphase >= 8) { fk_fire(4, 0, 2 * fk_auto_col, fk_auto_row); g_mouse_status_buttons[0] = 0; aphase = 0; idle = 0; }
            return g_mouse_status_buttons;
        }
        if (idle > 2000) fk_stall();          /* polled without a main-loop iteration: a wait for a click */
        phase = 0; g_mouse_status_buttons[0] = 0; return g_mouse_status_buttons;
    }
    idle = 0;
    row = fk_arg(0); col = fk_arg(1); right = (row & FK_RIGHT) != 0; row &= ~FK_RIGHT;
    if (phase == 0) { fk_fire(right ? 8 : 2, right ? 2 : 1, 2 * col, row); g_mouse_status_buttons[2] = (short)col; g_mouse_status_buttons[3] = (short)row; }
    g_mouse_status_buttons[0] = right ? 2 : 1;
    if (++phase >= 8) { fk_fire(right ? 16 : 4, 0, 2 * col, row); g_mouse_status_buttons[0] = 0; phase = 0; fk_pop(); }
    return g_mouse_status_buttons;
}
/* lane 5.V: the button let go while the program waits for a key (irq_c2.c key_wait).  A click whose press the game has
   taken is otherwise ended only by the status polls; a loop that reads keys only (the save screen's name editor, entered
   with the slot's click still down) never polls, and the script's keys behind the click were never reached.  The real
   driver reports the release by its interrupt whenever the button comes up: here it comes up when the program waits
   for a key, through the game's callback as at the 8th poll.  Returns 1 when a held click was ended. */
int fk_mouse_release_held(void)
{
    int row, col, right;
    if (phase == 0 || fk_next() != FK_CLICK) return 0;
    row = fk_arg(0); col = fk_arg(1); right = (row & FK_RIGHT) != 0; row &= ~FK_RIGHT;
    fk_fire(right ? 16 : 4, 0, 2 * col, row); g_mouse_status_buttons[0] = 0; phase = 0; fk_pop();
    return 1;
}
void pf_mouse_set_range_x(int lo, int hi) { lo = lo; hi = hi; }
void pf_mouse_set_range_y(int lo, int hi) { lo = lo; hi = hi; }
void mouse_wait_release(void) { }
void mouse_wait_click_or_key(void) { }
