/* Prototype interrupt-level test (docs/REFACTOR.md, section 5.8): the timer / keyboard / divide handlers of CODE.2,
   module m40700, as the unmodified object of the byte-exact build.  The driver calls the module's own install
   routine, fires the handlers by software, by the real timer and through the keyboard controller, and looks at
   what they write and call.  Linked: this file, tests/proto/adj_irq.asm, build/CODE2/cc/M40700.OBJ; no stubs -
   the six symbols the module imports from the game are the fakes below.
   TWIN TEST: the names are CODE.2's; `testexe.py CODE.1 ... m40700 --twin` runs the same source against CODE.1's
   m17f50 (names translated through docs/refactor/twins.csv).  Where the two modules behave differently the expected
   value is written V(CODE.1, CODE.2) - those lines are the list of differences between the twins.
   usage (tools/refactor/testexe.py --args=...):
     (none)  the deterministic parts: install, timer handler fired by software, keyboard handler with injected scan
             codes, restore
     int     the same, and the handlers fired with the instructions int 8 / int 9
     hw      the same, and the timer handler fired by the real timer (rates against the real-time clock: 12 s)
     auto    only log the keys the handler sees for 4 seconds (keys typed from outside with DOSBox-X AUTOTYPE) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>
#include <conio.h>
#include <i86.h>

extern int FUN_00040700(void); extern void FUN_00040738(int);                 /* ticks, set ticks */
extern void FUN_00040bb4(void), FUN_00040c38(void); extern int FUN_00040c94(void);   /* install, restore, installed? */
extern int FUN_000408bc(int), FUN_00040abc(int), FUN_00040ac8(void), FUN_00040b40(void);
extern void __interrupt __far LAB_00040708(void);
extern void __interrupt __far LAB_000408f8(void);
extern void __interrupt __far LAB_00040b54(void);
extern void (__interrupt __far *DAT_0005f582)(), (__interrupt __far *DAT_0005f576)(), (__interrupt __far *DAT_0005f57c)();
extern volatile unsigned char DAT_0005f572, DAT_0005f588; extern unsigned char DAT_0005f571, DAT_0005f573, B0007b6c4_dQ[12];

/* fakes: everything m40700 imports from the rest of the game */
short B000758fc_kL, B000758fe_j6;           /* movement axis and sense, written by the keyboard handler */
volatile short B0006457c_bO;                /* pause request */
unsigned char DAT_0005f0b1;                 /* quit request bits */
static volatile int hook_calls;  void FUN_00029c80(void) { hook_calls++; }     /* the game's per-tick routine */
static int idle_calls;           void FUN_0003f868(void) { idle_calls++; }     /* idle poll of the key readers */
void FUN_000390f4(int m) { m = m; }  int FUN_00043b44(void) { return 0; }      /* divide handler's shutdown calls (not fired) */

static volatile int chain_calls;             /* stands in for the old timer handler while the handler is fired by software: */
static void __interrupt __far fake_old8(void) { chain_calls++; }   /* the extender's own handler aborts ("error in interrupt chain") when it is called outside a real interrupt */

void soft_int8(void); void soft_int9(void);
#pragma aux soft_int8 = 0xcd 0x08;         /* int 8, int 9 */
#pragma aux soft_int9 = 0xcd 0x09;
#ifdef TEST_CODE1                           /* expected value where the twins differ: V(CODE.1, CODE.2) */
#define V(c1, c2) (c1)
#else
#define V(c1, c2) (c2)
#endif

static int fails;
static void check(const char *what, long got, long want)
{
    if (got != want) fails++;
    printf("%-34s %ld%s\n", what, got, got == want ? "" : "   <-- expected, see next line"); if (got != want) printf("%-34s %ld\n", "  expected", want);
    fflush(stdout);
}
static void range(const char *what, long got, long lo, long hi)
{
    if (got < lo || got > hi) fails++;
    printf("%-34s %ld  (allowed %ld..%ld)%s\n", what, got, lo, hi, got < lo || got > hi ? "  <-- OUT OF RANGE" : ""); fflush(stdout);
}
static int same(void (__interrupt __far *a)(), void (__interrupt __far *b)()) { return FP_OFF(a) == FP_OFF(b) && FP_SEG(a) == FP_SEG(b); }
static int rtc_reg(int r) { int v; _disable(); outp(0x70, r); v = inp(0x71); _enable(); return v; }
static int rtc_sec(void)                    /* seconds (BCD): not during an update, and read twice the same */
{
    int a, b;
    do { while (rtc_reg(0x0a) & 0x80) ; a = rtc_reg(0); b = rtc_reg(0); } while (a != b);
    return a;
}
static long bios(void) { return *(volatile long *)0x46c; }

static void kbc_wait(void) { long k; for (k = 0; k < 200000L && (inp(0x64) & 2); k++) ; }
static void inject(int sc)                  /* 8042 command D2h: put a byte into the keyboard output buffer */
{
    long k;
    kbc_wait(); outp(0x64, 0xd2); kbc_wait(); outp(0x60, sc);
    for (k = 0; k < 200000L && !(inp(0x64) & 1); k++) ;
}
static void (__interrupt __far *vec)();     /* a global, called as the game's own handlers call the old vector */
static void key(int sc)                     /* scan code into port 60h, then the handler through the vector */
{
    vec = _dos_getvect(9);
    inject(sc); (*vec)();
}
static int rtc_elapsed(int s0)              /* seconds since s0; the emulator's RTC flickers by one around a change */
{
    int v = rtc_sec(), d = ((v >> 4) * 10 + (v & 15)) - ((s0 >> 4) * 10 + (s0 & 15));
    if (d < 0) d += 60;
    return d > 30 ? 0 : d;
}
static long ticks_in_seconds(int n)         /* handler ticks counted over n seconds of the real-time clock */
{
    int s0 = rtc_sec(); long t0;
    while (rtc_elapsed(s0) < 1) ;
    t0 = FUN_00040700();
    while (rtc_elapsed(s0) < 1 + n) ;
    return FUN_00040700() - t0;
}
static unsigned pit(void) { unsigned lo; _disable(); outp(0x43, 0); lo = inp(0x40); lo |= inp(0x40) << 8; _enable(); return lo; }
static long wraps_per_ticks(int n)          /* reloads of PIT counter 0 while the handler counts n ticks */
{
    long t0 = FUN_00040700(), w = 0; unsigned p0, p;
    while (FUN_00040700() == t0) ;
    t0 = FUN_00040700(); p0 = pit();
    while (FUN_00040700() - t0 < n) { p = pit(); if (p > p0) w++; p0 = p; }
    return w;
}

int main(int argc, char **argv)
{
    void (__interrupt __far *old8)(), (__interrupt __far *old9)(), (__interrupt __far *old0)();
    long t0, b0, n, r18; int k, mask, v, last, seq[40], ns = 0, mode;

    mode = argc > 1 ? argv[1][0] : 0;
    if (mode == 'a') {                       /* keys from outside (AUTOTYPE): log every change of the key byte */
        FUN_00040bb4(); t0 = bios(); last = 0;
        while (bios() - t0 < 73 && ns < 40) { v = DAT_0005f572; if (v != last) { if (v) seq[ns++] = v; last = v; } if (v) { _disable(); DAT_0005f572 = 0; _enable(); last = 0; } }
        FUN_00040c38();
        printf("keys seen by the handler: %d :", ns); for (k = 0; k < ns; k++) printf(" %02x", seq[k]); printf("\n%s\n", ns ? "PASSED" : "FAILED");
        return ns == 0;
    }
    old8 = _dos_getvect(8); old9 = _dos_getvect(9); old0 = _dos_getvect(0);

    printf("-- install\n");
    FUN_00040bb4();
    check("installed flag", FUN_00040c94(), 1);
    check("vector 8 = timer handler", same(_dos_getvect(8), LAB_00040708), 1);
    check("vector 9 = keyboard handler", same(_dos_getvect(9), LAB_000408f8), 1);
    check("vector 0 = divide handler", same(_dos_getvect(0), LAB_00040b54), 1);
    check("old vector 8 saved", same(DAT_0005f582, old8), 1);
    check("old vector 9 saved", same(DAT_0005f576, old9), 1);
    check("old vector 0 saved", same(DAT_0005f57c, old0), 1);
    FUN_00040bb4(); check("second install is a no-op", same(DAT_0005f582, old8), 1);

    printf("-- timer handler fired by software, IRQ0 and IRQ1 masked at the PIC\n");
    mask = inp(0x21); outp(0x21, mask | 3);
    DAT_0005f582 = fake_old8;                /* the saved old vector is the module's own variable */
    FUN_00040738(1000); check("set ticks", FUN_00040700(), 1000);
    hook_calls = chain_calls = 0; t0 = FUN_00040700(); b0 = bios();
    vec = _dos_getvect(8);
    for (k = 0; k < 100; k++) (*vec)();      /* pushfd + far call through the vector, as an interrupt arrives */
    check("ticks after 100 calls via vector", FUN_00040700() - t0, 100);
    check("game hook calls", hook_calls, 100);     /* CODE.1 calls its (empty) hook FUN_0001dde0 just the same */
    check("chained calls to the old handler", chain_calls, 100);
    check("BIOS ticks (IRQ0 masked)", bios() - b0, 0);
    if (mode == 'i') {                       /* the INT instruction */
        hook_calls = chain_calls = 0; t0 = FUN_00040700();
        for (k = 0; k < 50; k++) soft_int8();
        check("ticks after 50 x int 8", FUN_00040700() - t0, 50);
        check("game hook calls", hook_calls, 50);
        check("chained calls to the old handler", chain_calls, 50);
    }
    DAT_0005f582 = old8;

    if (mode == 'h') {
    printf("-- timer handler fired by the hardware\n");
    outp(0x21, (inp(0x21) & ~1) | 2);        /* IRQ0 on, IRQ1 still masked */
    hook_calls = 0; b0 = bios(); t0 = FUN_00040700(); n = ticks_in_seconds(5); r18 = n;
    range("ticks in 5 RTC seconds (18.2 Hz)", n, 68, 114);
    range("hook calls = ticks", hook_calls - (FUN_00040700() - t0), 0, 0);
    range("BIOS ticks = handler ticks", (bios() - b0) - hook_calls, -1, 1);
    range("PIT reloads per 40 ticks (mode 3: 2)", wraps_per_ticks(40), 78, 82);
    _disable(); outp(0x43, 0x36); outp(0x40, 0x9c); outp(0x40, 0x2e); _enable();     /* divisor 11932: 100 Hz */
    n = ticks_in_seconds(5);
    range("ticks in 5 RTC seconds (100 Hz)", n, 375, 625);
    range("rate ratio x 100 (65536 / 11932 = 549)", n * 100 / (r18 ? r18 : 1), 440, 660);
    range("PIT reloads per 200 ticks", wraps_per_ticks(200), 394, 406);
    _disable(); outp(0x43, 0x36); outp(0x40, 0); outp(0x40, 0); _enable();           /* back to 65536 */
    outp(0x21, inp(0x21) | 3);
    }

    printf("-- keyboard handler: scan code through the controller (command D2h), handler via the vector\n");
    inject(0x1e); check("port 60h after injecting 1e", inp(0x60), 0x1e);
    inject(0x9e); check("port 60h after injecting 9e", inp(0x60), 0x9e);
    DAT_0005f572 = 0;
    key(0x1e); check("key 1e: current key", DAT_0005f572, 0x1e);
    idle_calls = 0; check("peek key translates (table)", FUN_00040b40(), 'A'); check("peek called the idle poll", idle_calls, 1);
    key(0x9e); check("release 9e: key byte = last keypad key", DAT_0005f572, 0);
    key(0x48); check("keypad up: axis", B000758fc_kL, V(0, 3)); check("keypad up: sense", B000758fe_j6, V(0, -1));    /* CODE.1 has no movement intent */
    check("held list has 48", FUN_000408bc(0x48), 1); check("held count", DAT_0005f588, 1);
    key(0x4d); check("keypad right: axis", B000758fc_kL, V(0, 2)); check("keypad right: sense", B000758fe_j6, V(0, 1)); check("held count", DAT_0005f588, 2);
    key(0xcd); check("release right: held count", DAT_0005f588, 1); check("current key falls back to 48", DAT_0005f572, 0x48);
    key(0xc8); check("release up: held count", DAT_0005f588, 0); check("current key", DAT_0005f572, 0);
    key(0x38); check("Alt down: shift bits", FUN_00040abc(0xf), 4);
    key(0x10); check("Alt+Q: quit request bit", DAT_0005f0b1 & 1, 1); check("Alt+Q: key swallowed", DAT_0005f572, 0);
    key(0xb8); check("Alt up: shift bits", FUN_00040abc(0xf), 0);
    key(0x2a); key(0x1d); check("LShift+Ctrl: shift bits", FUN_00040abc(0xf), 9); key(0xaa); key(0x9d);
    key(0x19); check("P: pause request", B0006457c_bO, V(0, 1)); check("P: key stays", DAT_0005f572, 0x19);
    key(0x39); check("Space: latch", FUN_00040ac8(), 1); check("Space: latch cleared by read", FUN_00040ac8(), 0);
    key(0x43); check("F9: swallowed", DAT_0005f572, 0);
    DAT_0005f0b1 = 0; key(0x01); check("Esc: quit request bits", DAT_0005f0b1, V(2, 0)); check("Esc: key stays", DAT_0005f572, 1);
    key(0x52); check("keypad Ins (52): held count", DAT_0005f588, 0); key(0xd2);
    for (k = 0; k < 13; k++) key(0x47 + (k % 11)); check("held count after 11 keypad keys + 2 repeats", DAT_0005f588, 11); for (k = 0; k < 11; k++) key(0xc7 + k);
    check("held count after releases", DAT_0005f588, 0);
    if (mode == 'i') { inject(0x1f); soft_int9(); check("int 9 instruction: current key", DAT_0005f572, 0x1f); }

    printf("-- restore\n");
    FUN_00040c38();
    check("installed flag", FUN_00040c94(), 0);
    check("vector 8 restored", same(_dos_getvect(8), old8), 1);
    check("vector 9 restored", same(_dos_getvect(9), old9), 1);
    check("vector 0 restored", same(_dos_getvect(0), old0), 1);
    while (inp(0x64) & 1) inp(0x60);
    outp(0x21, mask);
    printf("%s\n", fails ? "FAILED" : "PASSED");
    return fails != 0;
}
