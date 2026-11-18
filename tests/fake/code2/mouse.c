/* Fake of CODE.2 m43aa0 (mouse, int 33h) for the relinked program (docs/REFACTOR.md, section 5.6).
   A two-button mouse is reported present.  Clicks come from the script: the press and the release are delivered
   through the game's own mouse callback (the stub FUN_00037894 entered by tests/fake/fire.asm as the driver would:
   it queues the click and moves the cursor), the status poll FUN_00043cb0 reports the button for 8 polls after the
   press.  Script coordinates are the game's (row, column).  The reset is the first call after the start-up seed
   (FUN_000390d0(0) reads the BIOS tick): it re-seeds the generator with a constant.  Defines every public symbol. */
#include <stdlib.h>
#include "script.h"
extern void fk_fire(int ax, int bx, int cx, int dx);
extern void fk_count(int k);

int DAT_0005fd10, DAT_0005fd14; short DAT_0005fd18; unsigned char DAT_0005fd1a[6];
unsigned char B0007b770_gl[0x32];
short B0007b7a2_c0[3] = { 1, 2, 0 };       /* reset result: present, buttons, special device */
short B0007b7a8_b6[4];                      /* status: buttons, -, column, row */
short B0007b7a4_c2, B0007b7a6_c4, B0007b7aa_kn, B0007b7ac_kp, B0007b7ae_hb;

static int phase, seeded, idle, aphase, autos; static unsigned long idle_frame;
void FUN_00043aa0(void *rmregs) { rmregs = rmregs; }
int FUN_00043af4(void) { return 0; }
short *FUN_00043b44(void) { if (!seeded) { seeded = 1; srand(1); } return B0007b7a2_c0; }
void FUN_00043c90(int row, int col) { B0007b7a8_b6[3] = (short)row; B0007b7a8_b6[2] = (short)col; }
short *FUN_00043cb0(void)
{
    int row, col, right, k;
    fk_count(4);
    if (fk_next() != FK_CLICK) {
        /* a wait for a click the script does not give (2000 polls without a main-loop iteration: inside a game
           function the script called, or a message the game shows) gets the `auto` click, else the run ends */
        if (fk_frames != idle_frame) { idle_frame = fk_frames; idle = 0; autos = 0; }
        if (idle == 1000 && !fk_in_cmd) {     /* the game waits in a loop of its own: script commands may run here */
            fk_cmd_ok = 1; k = fk_next(); fk_cmd_ok = 0;
            if (k == FK_CLICK) { idle = 0; return FUN_00043cb0(); }
        }
        if (fk_auto_row >= 0 && (++idle >= 2000 || aphase)) {
            if (aphase == 0 && ++autos > 50) fk_fail(6, "50 auto clicks without a main-loop iteration");
            if (aphase == 0) { fk_log("auto click %d %d clock %lu", fk_auto_row, fk_auto_col, fk_clock); fk_fire(2, 1, 2 * fk_auto_col, fk_auto_row); B0007b7a8_b6[2] = (short)fk_auto_col; B0007b7a8_b6[3] = (short)fk_auto_row; }
            B0007b7a8_b6[0] = 1;
            if (++aphase >= 8) { fk_fire(4, 0, 2 * fk_auto_col, fk_auto_row); B0007b7a8_b6[0] = 0; aphase = 0; idle = 0; }
            return B0007b7a8_b6;
        }
        if (idle > 2000) fk_stall();          /* polled without a main-loop iteration: a wait for a click */
        phase = 0; B0007b7a8_b6[0] = 0; return B0007b7a8_b6;
    }
    idle = 0;
    row = fk_arg(0); col = fk_arg(1); right = (row & FK_RIGHT) != 0; row &= ~FK_RIGHT;
    if (phase == 0) { fk_fire(right ? 8 : 2, right ? 2 : 1, 2 * col, row); B0007b7a8_b6[2] = (short)col; B0007b7a8_b6[3] = (short)row; }
    B0007b7a8_b6[0] = right ? 2 : 1;
    if (++phase >= 8) { fk_fire(right ? 16 : 4, 0, 2 * col, row); B0007b7a8_b6[0] = 0; phase = 0; fk_pop(); }
    return B0007b7a8_b6;
}
void FUN_00043d18(int lo, int hi) { lo = lo; hi = hi; }
void FUN_00043d38(int lo, int hi) { lo = lo; hi = hi; }
void FUN_00043d58(void) { }
void FUN_00043d78(void) { }
