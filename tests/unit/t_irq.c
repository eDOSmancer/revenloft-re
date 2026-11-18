/* Interrupt-level test (docs/REFACTOR.md, section 5.8): the timer / keyboard / divide handlers of CODE.2,
   module m40700, as the unmodified object of the byte-exact build.  The driver calls the module's own install
   routine, fires the handlers by software, by the real timer and through the keyboard controller, and looks at
   what they write and call.  Linked: this file, tests/fix/adj_irq.asm, build/CODE2/cc/M40700.OBJ; no stubs -
   the six symbols the module imports from the game are the fakes below.
   TWIN TEST: the names are CODE.2's; the manifest runs the same source against CODE.1's m17f50 (names translated through docs/refactor/twins.csv).  Where the two modules behave differently the expected
   value is written V(CODE.1, CODE.2) - those lines are the list of differences between the twins.
   modes (manifest option args=...):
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
#include "t.h"
#include "hw.h"                             /* tests/hw.c: PIC, keyboard controller, RTC, PIT */
/* covers: FUN_00040700 FUN_00040738 FUN_00040bb4 FUN_00040c38 FUN_00040c94 FUN_000408bc FUN_00040abc FUN_00040ac8 FUN_00040b40 LAB_00040708 LAB_000408f8 FUN_00040748 FUN_000407f0 LAB_00040b54 */

extern int FUN_00040700(void); extern void FUN_00040738(int);                 /* ticks, set ticks */
extern void FUN_00040bb4(void), FUN_00040c38(void); extern int FUN_00040c94(void);   /* install, restore, installed? */
extern void FUN_000407f0(int), FUN_00040748(int);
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
static int video_mode = -1, video_calls, mouse_resets;                         /* the divide handler's shutdown calls */
void FUN_000390f4(int m) { video_mode = m; video_calls++; }  int FUN_00043b44(void) { mouse_resets++; return 0; }

static volatile int chain_calls, chain0_calls;
static void __interrupt __far fake_old0(void) { chain0_calls++; }   /* stands in for the old divide-error handler */             /* stands in for the old timer handler while the handler is fired by software: */
static void __interrupt __far fake_old8(void) { chain_calls++; }   /* the extender's own handler aborts ("error in interrupt chain") when it is called outside a real interrupt */

void soft_int8(void); void soft_int9(void);
#pragma aux soft_int8 = 0xcd 0x08;         /* int 8, int 9 */
#pragma aux soft_int9 = 0xcd 0x09;
static int same(void (__interrupt __far *a)(), void (__interrupt __far *b)()) { return FP_OFF(a) == FP_OFF(b) && FP_SEG(a) == FP_SEG(b); }
static long bios(void) { return hw_bios_ticks(); }
#define inject hw_inject
static void (__interrupt __far *vec)();     /* a global, called as the game's own handlers call the old vector */
static void key(int sc)                     /* scan code into port 60h, then the handler through the vector */
{
    vec = _dos_getvect(9);
    inject(sc); (*vec)();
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
    t_check("installed flag", FUN_00040c94(), 1);
    t_check("vector 8 = timer handler", same(_dos_getvect(8), LAB_00040708), 1);
    t_check("vector 9 = keyboard handler", same(_dos_getvect(9), LAB_000408f8), 1);
    t_check("vector 0 = divide handler", same(_dos_getvect(0), LAB_00040b54), 1);
    t_check("old vector 8 saved", same(DAT_0005f582, old8), 1);
    t_check("old vector 9 saved", same(DAT_0005f576, old9), 1);
    t_check("old vector 0 saved", same(DAT_0005f57c, old0), 1);
    FUN_00040bb4(); t_check("second install is a no-op", same(DAT_0005f582, old8), 1);

    printf("-- timer handler fired by software, IRQ0 and IRQ1 masked at the PIC\n");
    mask = inp(0x21); outp(0x21, mask | 3);
    DAT_0005f582 = fake_old8;                /* the saved old vector is the module's own variable */
    FUN_00040738(1000); t_check("set ticks", FUN_00040700(), 1000);
    hook_calls = chain_calls = 0; t0 = FUN_00040700(); b0 = bios();
    vec = _dos_getvect(8);
    for (k = 0; k < 100; k++) (*vec)();      /* pushfd + far call through the vector, as an interrupt arrives */
    t_check("ticks after 100 calls via vector", FUN_00040700() - t0, 100);
    t_check("game hook calls", hook_calls, 100);     /* CODE.1 calls its (empty) hook FUN_0001dde0 just the same */
    t_check("chained calls to the old handler", chain_calls, 100);
    t_check("BIOS ticks (IRQ0 masked)", bios() - b0, 0);
    if (mode == 'i') {                       /* the INT instruction */
        hook_calls = chain_calls = 0; t0 = FUN_00040700();
        for (k = 0; k < 50; k++) soft_int8();
        t_check("ticks after 50 x int 8", FUN_00040700() - t0, 50);
        t_check("game hook calls", hook_calls, 50);
        t_check("chained calls to the old handler", chain_calls, 50);
    }
    DAT_0005f582 = old8;

    if (mode == 'h') {
    printf("-- timer handler fired by the hardware\n");
    outp(0x21, (inp(0x21) & ~1) | 2);        /* IRQ0 on, IRQ1 still masked */
    hook_calls = 0; b0 = bios(); t0 = FUN_00040700(); n = hw_ticks_in_seconds(FUN_00040700, 5); r18 = n;
    t_measure("ticks in 5 RTC seconds (18.2 Hz)", n, 68, 114);
    t_measure("hook calls = ticks", hook_calls - (FUN_00040700() - t0), 0, 0);
    t_measure("BIOS ticks = handler ticks", (bios() - b0) - hook_calls, -1, 1);
    t_measure("PIT reloads per 40 ticks (mode 3: 2)", hw_wraps_per_ticks(FUN_00040700, 40), 78, 82);
    hw_pit_divisor(11932);     /* divisor 11932: 100 Hz */
    n = hw_ticks_in_seconds(FUN_00040700, 5);
    t_measure("ticks in 5 RTC seconds (100 Hz)", n, 375, 625);
    t_measure("rate ratio x 100 (65536 / 11932 = 549)", n * 100 / (r18 ? r18 : 1), 440, 660);
    t_measure("PIT reloads per 200 ticks", hw_wraps_per_ticks(FUN_00040700, 200), 394, 406);
    hw_pit_divisor(0);           /* back to 65536 */
    outp(0x21, inp(0x21) | 3);
    }

    printf("-- keyboard handler: scan code through the controller (command D2h), handler via the vector\n");
    inject(0x1e); t_check("port 60h after injecting 1e", inp(0x60), 0x1e);
    inject(0x9e); t_check("port 60h after injecting 9e", inp(0x60), 0x9e);
    DAT_0005f572 = 0;
    key(0x1e); t_check("key 1e: current key", DAT_0005f572, 0x1e);
    idle_calls = 0; t_check("peek key translates (table)", FUN_00040b40(), 'A'); t_check("peek called the idle poll", idle_calls, 1);
    key(0x9e); t_check("release 9e: key byte = last keypad key", DAT_0005f572, 0);
    key(0x48); t_check("keypad up: axis", B000758fc_kL, V(0, 3)); t_check("keypad up: sense", B000758fe_j6, V(0, -1));    /* CODE.1 has no movement intent */
    t_check("held list has 48", FUN_000408bc(0x48), 1); t_check("held count", DAT_0005f588, 1);
    key(0x4d); t_check("keypad right: axis", B000758fc_kL, V(0, 2)); t_check("keypad right: sense", B000758fe_j6, V(0, 1)); t_check("held count", DAT_0005f588, 2);
    key(0xcd); t_check("release right: held count", DAT_0005f588, 1); t_check("current key falls back to 48", DAT_0005f572, 0x48);
    key(0xc8); t_check("release up: held count", DAT_0005f588, 0); t_check("current key", DAT_0005f572, 0);
    key(0x38); t_check("Alt down: shift bits", FUN_00040abc(0xf), 4);
    key(0x10); t_check("Alt+Q: quit request bit", DAT_0005f0b1 & 1, 1); t_check("Alt+Q: key swallowed", DAT_0005f572, 0);
    key(0xb8); t_check("Alt up: shift bits", FUN_00040abc(0xf), 0);
    key(0x2a); key(0x1d); t_check("LShift+Ctrl: shift bits", FUN_00040abc(0xf), 9); key(0xaa); key(0x9d);
    key(0x19); t_check("P: pause request", B0006457c_bO, V(0, 1)); t_check("P: key stays", DAT_0005f572, 0x19);
    key(0x39); t_check("Space: latch", FUN_00040ac8(), 1); t_check("Space: latch cleared by read", FUN_00040ac8(), 0);
    key(0x43); t_check("F9: swallowed", DAT_0005f572, 0);
    DAT_0005f0b1 = 0; key(0x01); t_check("Esc: quit request bits", DAT_0005f0b1, V(2, 0)); t_check("Esc: key stays", DAT_0005f572, 1);
    key(0x52); t_check("keypad Ins (52): held count", DAT_0005f588, 0); key(0xd2);
    for (k = 0; k < 13; k++) key(0x47 + (k % 11)); t_check("held count after 11 keypad keys + 2 repeats", DAT_0005f588, 11); for (k = 0; k < 11; k++) key(0xc7 + k);
    t_check("held count after releases", DAT_0005f588, 0);
    if (mode == 'i') { inject(0x1f); soft_int9(); t_check("int 9 instruction: current key", DAT_0005f572, 0x1f); }

    printf("-- every byte from port 60h (task 1.13: all branches of the handler): 01..ff in order, then E0-prefixed keys\n");
    printf("   code: current key, last keypad key, shift bits, held count, axis, sense, pause, quit bits, space latch\n");
    DAT_0005f0b1 = 0; B0006457c_bO = 0; B000758fc_kL = B000758fe_j6 = 0;
    for (k = 1; k < 256; k++) {
        key(k);
        t_line("kb %02x: %02x %02x %x %d %d %d %d %x %d", k, DAT_0005f572, DAT_0005f571, FUN_00040abc(0xff), DAT_0005f588, B000758fc_kL, B000758fe_j6, B0006457c_bO, DAT_0005f0b1, FUN_00040ac8());
    }
    { static const unsigned char e0[] = { 0xe0, 0x48, 0xe0, 0xc8, 0xe0, 0x1d, 0xe0, 0x9d, 0xe0, 0x38, 0xe0, 0xb8, 0xe0, 0x2a, 0xe0, 0x47, 0xe0, 0xc7, 0xe0, 0xaa };
      for (k = 0; k < (int)sizeof e0; k++) { key(e0[k]); t_line("kb e0 seq %02x: %02x %02x %x %d", e0[k], DAT_0005f572, DAT_0005f571, FUN_00040abc(0xff), DAT_0005f588); } }
    printf("-- held-key list overflow: 14 distinct keys added through FUN_000407f0 (the mouse callback's path; the list has 12 bytes)\n");
    { unsigned char save[20]; memcpy(save, B0007b6c4_dQ, sizeof save); DAT_0005f588 = 0;
      for (k = 0; k < 14; k++) FUN_000407f0(0x60 + k);
      t_line("count after 14 adds %d", DAT_0005f588); t_hex("list and the 8 bytes behind it", B0007b6c4_dQ, 20);
      t_check("FUN_000408bc finds the 13th key (beyond the list)", FUN_000408bc(0x6c), 1);
      for (k = 13; k >= 0; k--) FUN_00040748(0x60 + k);
      t_line("count after removing them %d, current key %02x", DAT_0005f588, DAT_0005f572);
      memcpy(B0007b6c4_dQ, save, sizeof save); DAT_0005f588 = 0; DAT_0005f572 = 0; }

    printf("-- divide-error handler fired through vector 0 (the saved old vector 0 is a counting stand-in)\n");
    DAT_0005f57c = fake_old0; video_calls = mouse_resets = chain0_calls = 0;
    vec = _dos_getvect(0); (*vec)();
    t_check("video module called (text mode)", video_calls, 1); t_check("  with mode", video_mode, 0xff);
    t_check("mouse reset calls", mouse_resets, 1);
    t_check("vector 9 back to the old one", same(_dos_getvect(9), old9), 1);
    t_check("vector 8 back to the old one", same(_dos_getvect(8), old8), 1);
    t_check("vector 0 still the divide handler", same(_dos_getvect(0), LAB_00040b54), 1);
    t_check("chained to the old divide handler", chain0_calls, 1);
    t_check("installed flag unchanged", FUN_00040c94(), 1);
    DAT_0005f57c = old0;

    printf("-- restore\n");
    FUN_00040c38();
    t_check("installed flag", FUN_00040c94(), 0);
    t_check("vector 8 restored", same(_dos_getvect(8), old8), 1);
    t_check("vector 9 restored", same(_dos_getvect(9), old9), 1);
    t_check("vector 0 restored", same(_dos_getvect(0), old0), 1);
    hw_kbc_drain();
    outp(0x21, mask);
    return t_done();
}
