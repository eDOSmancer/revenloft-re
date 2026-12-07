/* TWIN TEST: the wait for a click or a key, mouse_wait_click_or_key (src/engine/core/wait.c; in the reference a function of
   the mouse module m43aa0 / CODE.1 m1cef0), with the buttons held and released (lane 4.V4: mlib2 runs it only without a
   mouse and with a key already pending, over DOSBox-X's driver, whose buttons are always up).
   The status read is the mouse module's own pf_mouse_read_status, which issues int 33h function 3 in protected mode (the
   inline pragma ms_status); the driver installs a protected-mode handler of the vector for the run that answers function
   3 from a script (the buttons word in bx, 0 after the script's end; cx = dx = 0) and counts any other function.  The
   previous handler is restored before the end.  The presence flag (pf_mouse_present), the idle hook (sys_idle) and the key
   helpers (pf_key_pending scripted, then 1; pf_key_wait; pf_key_clear_held; pf_key_restore_last) are counting fakes.
   Per case: the status reads, idles and helper calls, and the buttons word the module kept. */
/* branch-review: mouse_wait_click_or_key CODE1 (4.V4)
 *   source: src/engine/core/wait.c at phase3; case ids of tests/expected/code1/mwait.txt
 *   if#1    pf_mouse_present(): taken wait.0 wait.1 wait.2; not taken nomouse (pf_key_wait, no status read)
 *   loop#1  do .. while (*status) (the release): body again wait.0 (1, 1, 0: three reads) wait.2 (2, 0); exit at the first read wait.1
 *   loop#2  while (!pf_key_pending() && !*pf_mouse_read_status()): body wait.0 (two idles); the key operand ends it wait.1; the button operand ends it wait.0 wait.2
 *   if#2    pf_key_pending(): taken wait.1 (pf_key_clear_held, pf_key_restore_last); not taken wait.0 wait.2
 *   loop#3  do sys_idle(); while (*pf_mouse_read_status()) (the click waited out): repeated wait.0 (1, then 0) wait.2 (4, 4, then 0); exit wait.0 wait.2
 *   loop#4  the `while` of loop#3's single-statement do (the text count sees it as a loop of its own; the same branch): repeated wait.0 wait.2; exit wait.0 wait.2
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
/* branch-review: mouse_wait_click_or_key CODE2 (4.V4)
 *   source: src/engine/core/wait.c at phase3; case ids of tests/expected/code2/mwait.txt
 *   if#1    pf_mouse_present(): taken wait.0 wait.1 wait.2; not taken nomouse (pf_key_wait, no status read)
 *   loop#1  do .. while (*buttons) (the release): body again wait.0 (1, 1, 0: three reads) wait.2 (2, 0); exit at the first read wait.1
 *   loop#2  while (!pf_key_pending() && !*pf_mouse_read_status()): body wait.0 (two idles); the key operand ends it wait.1; the button operand ends it wait.0 wait.2
 *   if#2    pf_key_pending(): taken wait.1 (pf_key_clear_held, pf_key_restore_last); not taken wait.0 wait.2
 *   loop#3  do sys_idle(); while (*pf_mouse_read_status()) (the click waited out): repeated wait.0 (1, then 0) wait.2 (4, 4, then 0); exit wait.0 wait.2
 *   loop#4  the `while` of loop#3's single-statement do (the text count sees it as a loop of its own; the same branch): repeated wait.0 wait.2; exit wait.0 wait.2
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <string.h>
#include <dos.h>
#include <i86.h>
#include "t.h"

/* covers: mouse_wait_click_or_key */
extern void mouse_wait_click_or_key(void);
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)
/* lane 5.J: the seven words of the mouse driver record are one object, struct mouse_record g_mouse_driver
   (include/c1state.h / c2state.h, defined in src/platform/dos/mouse_data.c, whose object this test links) */
struct mouse_record { short present, button_count, swift, buttons, unused, col, row; };
extern struct mouse_record g_mouse_driver;
#define g_mouse_status_buttons g_mouse_driver.buttons
#else
extern short g_mouse_status_buttons;
#endif
static int present, idle, k_pend, k_get, k_clear, k_restore, kp_n, kp_v[8];
int pf_mouse_present(void) { return present; }
void sys_idle(void) { idle++; }
int pf_key_pending(void) { k_pend++; return k_pend <= kp_n ? kp_v[k_pend - 1] : 1; }
int pf_key_wait(void) { k_get++; return 0; }
void pf_key_clear_held(void) { k_clear++; }
void pf_key_restore_last(void) { k_restore++; }

static int st_n, st_i, st_v[12], st_other;
static void __interrupt __far fake_int33(union INTPACK r)
{
    if ((r.x.eax & 0xffff) == 3) { r.x.ebx = st_i < st_n ? st_v[st_i] : 0; st_i++; r.x.ecx = 0; r.x.edx = 0; }
    else st_other++;
}

int main(void)
{
    static const int ST[3][12] = { { 1, 1, 0, 0, 0, 1, 1, 0 }, { 0, 0 }, { 2, 0, 4, 4, 4, 0 } }, NST[3] = { 8, 2, 6 },
                     KP[3][8] = { { 0, 0, 0, 0 }, { 0, 1, 1 }, { 0, 0 } }, NKP[3] = { 4, 3, 2 };
    void (__interrupt __far *old33)();
    int c, q;
    t_stub_counting = 1;
    old33 = _dos_getvect(0x33);
    _dos_setvect(0x33, fake_int33);
    present = 0; idle = 0; st_n = 0; st_i = 0; kp_n = 0;
    mouse_wait_click_or_key();
    t_line("nomouse status reads=%d idle=%d key-pending=%d key-wait=%d b1c=%d b2c=%d other=%d", st_i, idle, k_pend, k_get, k_clear, k_restore, st_other);
    present = 1;
    for (c = 0; c < 3; c++) {
        st_n = NST[c]; st_i = 0; st_other = 0; for (q = 0; q < 12; q++) st_v[q] = ST[c][q];
        kp_n = NKP[c]; for (q = 0; q < 8; q++) kp_v[q] = KP[c][q];
        idle = 0; k_pend = k_get = k_clear = k_restore = 0; g_mouse_status_buttons = 0x55;
        mouse_wait_click_or_key();
        t_line("wait.%d status reads=%d of %d idle=%d key-pending=%d key-wait=%d b1c=%d b2c=%d other=%d buttons=%d", c, st_i, st_n, idle, k_pend, k_get, k_clear, k_restore, st_other, g_mouse_status_buttons);
    }
    _dos_setvect(0x33, old33);
    present = 0;
    t_line("stubs hit total=%d", t_stub_report());
    return t_done();
}
