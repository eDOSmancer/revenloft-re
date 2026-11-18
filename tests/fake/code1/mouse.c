/* Fake of CODE.1 m1cef0 (mouse, int 33h) for the relinked program (docs/REFACTOR.md, section 5.6).
   A mouse with two buttons is reported present.  Clicks come from the script (tests/fake/script.c): the status poll
   FUN_0001d0b4 reports "no button" for 8 polls, delivering the position through the game's own mouse callback (the
   stub FUN_00016104 entered by tests/fake/fire.asm as the driver would; repeated until the game's position
   variables B000373e6_eu / B000373e8_eu hold it), then "left button" for one poll.  Script coordinates are the
   game's (x = the driver's DX, y = CX / 2).  Defines every public symbol of m1cef0. */
#include "script.h"
extern void fk_fire(int ax, int bx, int cx, int dx);
extern short B000373e6_eu, B000373e8_eu;    /* m150c0: the position the callback stored */

unsigned char *DAT_000330a4 = 0; unsigned DAT_000330a8 = 0; unsigned short DAT_000330ac = 0;
short B00038a5a_eu[3] = { 1, 2, 0 };       /* reset result: present, buttons, special device */
short B00038a60_eu[4];                      /* status: buttons, -, y, x */
short B00038a5c_eu, B00038a5e_eu, B00038a62_eu, B00038a64_eu, B00038a66_eu;
unsigned char B00038a28_eu[0x32];

static int phase;
void FUN_0001cef0(void *rmregs) { rmregs = rmregs; }
int FUN_0001cf44(void) { return 0; }
short *FUN_0001cf98(void) { return B00038a5a_eu; }
void FUN_0001d08c(int x, int y) { B00038a60_eu[3] = (short)x; B00038a60_eu[2] = (short)y; }
short *FUN_0001d0b4(void)
{
    int x, y;
    B00038a60_eu[0] = 0;
    if (fk_next() != FK_CLICK) { fk_stall(); return B00038a60_eu; }
    x = fk_arg(0); y = fk_arg(1);
    if (phase < 8) {
        if (B000373e6_eu != x || B000373e8_eu != y) fk_fire(1, 0, 2 * y, x);
        B00038a60_eu[2] = (short)y; B00038a60_eu[3] = (short)x; phase++;
        if (phase == 8 && (B000373e6_eu != x || B000373e8_eu != y)) { phase = 7; fk_stall(); }   /* cursor not shown yet */
    } else {
        B00038a60_eu[0] = 1; phase = 0; fk_pop();
    }
    return B00038a60_eu;
}
void FUN_0001d10c(int lo, int hi) { lo = lo; hi = hi; }
void FUN_0001d130(int lo, int hi) { lo = lo; hi = hi; }
void FUN_0001d154(void) { }
void FUN_0001d17c(void) { }
