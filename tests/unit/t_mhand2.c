/* Unit test (docs/REFACTOR.md, section 5.8 "direct callback tests"): the C mouse event handler of CODE.2 behind the
   driver callback stub, FUN_00029d18 of m29c80 (unmodified object), called as the stub calls it (event mask, buttons,
   CX, DX, joystick record).  Its callees outside m29c80 are fakes that record what arrives (click queue push
   FUN_00032ce0, held-key list FUN_00040748 / FUN_000407f0, clock FUN_00040700, device type FUN_0003e34c) or
   counting stubs (the cursor drawing).  The state it reads is set by name (m2c0c0's mode flags, m307e8's screen mode,
   m390d0's clip record are data stubs).  Per case: the pushes, the key operations, the stubs hit and the state after.
   Not a twin: CODE.1's handler FUN_000150c0 only moves the cursor (t_mhand1.c). */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* covers: FUN_00029d18 */
#pragma aux FUN_00029d18 modify exact [eax gs];
extern void FUN_00029d18(int ev, int btn, int x, int y, short *p);
extern short DAT_0005a6be, DAT_0005a6bc, DAT_0005cf48, DAT_0005a6ba, DAT_0005a6b4, DAT_0005a6b6, DAT_0005a6b8, DAT_0005a6c2;
extern unsigned char DAT_0005d680, DAT_0005a79c, DAT_0005c025, DAT_00059e31[];
extern unsigned DAT_0005a790; extern int DAT_0005a794, DAT_0005a798;
extern struct CLIPR DAT_0005ef69;
#define MOUSEV (*(struct MOUSE *)DAT_00059e31)

static char log_[400]; static int clock_, swift;
static void add(const char *f, int a, int b, int c) { sprintf(log_ + strlen(log_), f, a, b, c); }
void FUN_00032ce0(int a, int b, int c) { add(" push(%d,%d,%d)", a, b, c); }
void FUN_00040748(int k) { add(" up(%x)", k, 0, 0); }
void FUN_000407f0(int k) { add(" down(%x)", k, 0, 0); }
int FUN_00040700(void) { return clock_; }
int FUN_0003e34c(void) { return swift; }

static void ev(const char *name, int e, int btn, int cx, int dx, short *p)
{
    log_[0] = 0; t_stub_reset();
    FUN_00029d18(e, btn, cx, dx, p);
    printf("%s:%s stubs:", name, log_); t_stub_report();
    t_line(" | a6be=%d a6bc=%d a79c=%d a790=%u a794=%d a798=%d a6b4=%d a6b6=%d a6b8=%d a6c2=%d clip=%d,%d,%d,%d", DAT_0005a6be, DAT_0005a6bc, DAT_0005a79c, DAT_0005a790,
           DAT_0005a794, DAT_0005a798, DAT_0005a6b4, DAT_0005a6b6, DAT_0005a6b8, DAT_0005a6c2, DAT_0005ef69.x, DAT_0005ef69.y, DAT_0005ef69.w, DAT_0005ef69.h);
}

int main(void)
{
    static short joy[6] = { 0, 0, 0, -2000, 2000, -2000 }, sw[6] = { -0x1fc0, 0x1f80, 0, 0, 0, 0 };
    t_stub_counting = 1;
    DAT_0005cf48 = 1; DAT_0005c025 = 9; DAT_0005d680 = 0; DAT_0005ef69.x = 1; DAT_0005ef69.y = 2; DAT_0005ef69.w = 3; DAT_0005ef69.h = 4;
    DAT_0005a6be = DAT_0005a6bc = 7;
    ev("release", 4, 0, 200, 100, joy);
    t_check("release clears the drag state", DAT_0005a6be | DAT_0005a6bc, 0);
    ev("left press", 2, 1, 200, 100, joy);
    t_prop("left press queues (row, column, buttons)", strstr(log_, "push(100,100,1)") != 0);
    DAT_0005cf48 = 0; ev("press, capture mode", 2, 1, 200, 100, joy); t_prop("no push in capture mode", !strstr(log_, "push")); DAT_0005cf48 = 1;
    clock_ = 50; ev("right press below the view", 8, 2, 300, 0x120, joy);
    t_check("double click armed", DAT_0005a79c, 1); t_check("deadline = clock + DAT_0005c025", DAT_0005a790, 59);
    clock_ = 55; ev("second right press in time", 8, 2, 300, 0x120, joy);
    t_prop("double click queued with code 8", strstr(log_, "push(288,150,8)") != 0);
    clock_ = 60; ev("right press, re-arm", 8, 2, 300, 0x120, joy); clock_ = 80; ev("second right press too late", 8, 2, 300, 0x120, joy);
    ev("right press above the view row", 8, 2, 300, 0x100, joy);
    DAT_0005d680 = 1; ev("right press, other screen mode", 8, 2, 300, 0x120, joy); DAT_0005d680 = 0;
    ev("joystick y", 0x1000, 0, 200, 100, joy);
    ev("joystick x", 0x2000, 0, 200, 100, joy);
    ev("joystick z", 0x4000, 0, 200, 100, joy);
    MOUSEV.on = 1; MOUSEV.x = 5; MOUSEV.y = 5; DAT_0005a6ba = 0;
    ev("move with the cursor shown", 1, 0, 64, 32, joy);
    t_check("cursor position row", DAT_0005a6b4, 32); t_check("cursor position column", DAT_0005a6b6, 32);
    DAT_0005a6ba = 1; ev("move, cursor locked", 1, 0, 80, 40, joy); DAT_0005a6ba = 0;
    MOUSEV.x = 0; ev("row 0 opens the game menu", 1, 0, 64, 0, joy); t_check("menu request", DAT_0005a6c2, 1);
    swift = 1; ev("3D device: position from the record", 2, 1, 0, 0, sw); swift = 0;
    return t_done();
}
