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
/* covers: pf_ticks pf_ticks_set pf_irq_install pf_irq_uninstall pf_irq_installed pf_key_is_down pf_shift_state pf_key_take_space pf_key_peek pf_irq_timer_handler pf_irq_keyboard_handler pf_key_held_remove pf_key_held_add pf_irq_divide_handler */

extern int pf_ticks(void); extern void pf_ticks_set(int);                 /* ticks, set ticks */
extern void pf_irq_install(void), pf_irq_uninstall(void); extern int pf_irq_installed(void);   /* install, restore, installed? */
extern void pf_key_held_add(int), pf_key_held_remove(int);
extern int pf_key_is_down(int), pf_shift_state(int), pf_key_take_space(void), pf_key_peek(void);
extern void __interrupt __far pf_irq_timer_handler(void);
extern void __interrupt __far pf_irq_keyboard_handler(void);
extern void __interrupt __far pf_irq_divide_handler(void);
extern void (__interrupt __far *g_irq_old_timer)(), (__interrupt __far *g_irq_old_kbd)(), (__interrupt __far *g_irq_old_div)();
extern volatile unsigned char g_kbd_key, g_kbd_held_count; extern unsigned char g_kbd_last_move_key, g_kbd_shift, g_kbd_held_keys[12];

/* fakes: everything m40700 imports from the rest of the game */
#include "state.h"
#ifdef TEST_CODE2   /* members of g_world_data in CODE.2 (lane 4.G3) */
T_STATEDEF4 short g_move_intent_a, g_move_intent_b;           /* movement axis and sense, written by the keyboard handler */
#else
short g_move_intent_a, g_move_intent_b;           /* movement axis and sense, written by the keyboard handler */
#endif
volatile short g_pause_requested;                /* pause request */
unsigned char g_sys_flags;                 /* quit request bits */
static volatile int hook_calls;  void clock_tick_hook(void) { hook_calls++; }     /* the game's per-tick routine */
#ifdef TEST_MODULAR
extern void clock_set_tick_hook(void (*)(void));   /* step 3.3: the hook is registered with the engine clock (as game_init does) */
#include "pf_host.h"                                /* step 3.13: the engine's services registered with the platform (as sys_register_hooks does) */
extern void clock_on_tick(void), kbd_on_key(int), input_drain(void);
#endif
#include "fixes.h"
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): the handlers record into the input ring and the drain applies clock_on_tick / kbd_on_key, as
   sys_register_hooks sets it up with the switch; the test reads the tick count as the program does, after a drain */
extern void input_rec_tick(void), input_rec_key(int);
extern void input_set_appliers(void (*)(void), void (*)(int), void (*)(int, int, int, int, short *));
static int ticks_drained(void) { input_drain(); return pf_ticks(); }
#define pf_ticks ticks_drained
/* and sets it as the program does (clock_ticks_set, src/engine/core/engclock.c): the ticks recorded before are drained,
   then overwritten - else a real IRQ0 recorded between the install and the masking below is applied after the set
   (seen once under load in the gates: "set ticks" 1001; lane 6.F) */
static void ticks_set_drained(int t) { input_drain(); pf_ticks_set(t); }
#define pf_ticks_set ticks_set_drained
#endif
static int idle_calls;           void sys_poll_quit(void) { idle_calls++; }     /* idle poll of the key readers */
static int video_mode = -1, video_calls, mouse_resets;                         /* the divide handler's shutdown calls */
void gfx_set_mode(int m) { video_mode = m; video_calls++; }  int pf_mouse_reset(void) { mouse_resets++; return 0; }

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
static void key(int sc)                     /* scan code into port 60h, then the handler through the vector, then a key read */
{
    vec = _dos_getvect(9);
    inject(sc); (*vec)();
    (void)pf_shift_state(0);                /* the requests the handler makes (axis, sense, pause, quit bits, Space latch) are
                                               applied, from step 3.2b, when the main side reads the keys (docs/REFACTOR.md 6.4
                                               3.2b): this test looks at them as the program does, after a key read */
}
int main(int argc, char **argv)
{
    void (__interrupt __far *old8)(), (__interrupt __far *old9)(), (__interrupt __far *old0)();
    long t0, b0, n, r18; int k, mask, v, last, seq[40], ns = 0, mode;

    mode = argc > 1 ? argv[1][0] : 0;
#ifdef TEST_MODULAR
#if FIX_B1123
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_tick = input_rec_tick; h.on_key = input_rec_key; h.poll = sys_poll_quit; h.sync = input_drain;
      h.set_mode = gfx_set_mode; pf_set_host_ops(&h); input_set_appliers(clock_on_tick, kbd_on_key, 0); }
#else
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_tick = clock_on_tick; h.on_key = kbd_on_key; h.poll = sys_poll_quit; h.sync = input_drain;
      h.set_mode = gfx_set_mode; pf_set_host_ops(&h); }
#endif
#endif
    if (mode == 'a') {                       /* keys from outside (AUTOTYPE): log every change of the key byte */
        pf_irq_install(); t0 = bios(); last = 0;
#if FIX_B1123
        while (bios() - t0 < 73 && ns < 40) { input_drain(); v = g_kbd_key; if (v != last) { if (v) seq[ns++] = v; last = v; } if (v) { _disable(); g_kbd_key = 0; _enable(); last = 0; } }
#else
        while (bios() - t0 < 73 && ns < 40) { v = g_kbd_key; if (v != last) { if (v) seq[ns++] = v; last = v; } if (v) { _disable(); g_kbd_key = 0; _enable(); last = 0; } }
#endif
        pf_irq_uninstall();
        printf("keys seen by the handler: %d :", ns); for (k = 0; k < ns; k++) printf(" %02x", seq[k]); printf("\n%s\n", ns ? "PASSED" : "FAILED");
        return ns == 0;
    }
#ifdef TEST_MODULAR
    clock_set_tick_hook(clock_tick_hook);
#endif
    old8 = _dos_getvect(8); old9 = _dos_getvect(9); old0 = _dos_getvect(0);

    printf("-- install\n");
    pf_irq_install();
    t_check("installed flag", pf_irq_installed(), 1);
    t_check("vector 8 = timer handler", same(_dos_getvect(8), pf_irq_timer_handler), 1);
    t_check("vector 9 = keyboard handler", same(_dos_getvect(9), pf_irq_keyboard_handler), 1);
    t_check("vector 0 = divide handler", same(_dos_getvect(0), pf_irq_divide_handler), 1);
    t_check("old vector 8 saved", same(g_irq_old_timer, old8), 1);
    t_check("old vector 9 saved", same(g_irq_old_kbd, old9), 1);
    t_check("old vector 0 saved", same(g_irq_old_div, old0), 1);
    pf_irq_install(); t_check("second install is a no-op", same(g_irq_old_timer, old8), 1);

    printf("-- timer handler fired by software, IRQ0 and IRQ1 masked at the PIC\n");
    mask = inp(0x21); outp(0x21, mask | 3);
    g_irq_old_timer = fake_old8;                /* the saved old vector is the module's own variable */
    pf_ticks_set(1000); t_check("set ticks", pf_ticks(), 1000);
    hook_calls = chain_calls = 0; t0 = pf_ticks(); b0 = bios();
    vec = _dos_getvect(8);
    for (k = 0; k < 100; k++) (*vec)();      /* pushfd + far call through the vector, as an interrupt arrives */
    t_check("ticks after 100 calls via vector", pf_ticks() - t0, 100);
    t_check("game hook calls", hook_calls, 100);     /* CODE.1 calls its (empty) hook FUN_0001dde0 just the same */
    t_check("chained calls to the old handler", chain_calls, 100);
    t_check("BIOS ticks (IRQ0 masked)", bios() - b0, 0);
    if (mode == 'i') {                       /* the INT instruction */
        hook_calls = chain_calls = 0; t0 = pf_ticks();
        for (k = 0; k < 50; k++) soft_int8();
        t_check("ticks after 50 x int 8", pf_ticks() - t0, 50);
        t_check("game hook calls", hook_calls, 50);
        t_check("chained calls to the old handler", chain_calls, 50);
    }
    g_irq_old_timer = old8;

    if (mode == 'h') {
    printf("-- timer handler fired by the hardware\n");
    outp(0x21, (inp(0x21) & ~1) | 2);        /* IRQ0 on, IRQ1 still masked */
    hook_calls = 0; b0 = bios(); t0 = pf_ticks(); n = hw_ticks_in_seconds(pf_ticks, 5); r18 = n;
    t_measure("ticks in 5 RTC seconds (18.2 Hz)", n, 68, 114);
#if FIX_B1123
    input_drain();                           /* the ticks recorded since the last read counted before the hook calls are */
#endif
    t_measure("hook calls = ticks", hook_calls - (pf_ticks() - t0), 0, 0);
    t_measure("BIOS ticks = handler ticks", (bios() - b0) - hook_calls, -1, 1);
    t_measure("PIT reloads per 40 ticks (mode 3: 2)", hw_wraps_per_ticks(pf_ticks, 40), 78, 82);
    hw_pit_divisor(11932);     /* divisor 11932: 100 Hz */
    n = hw_ticks_in_seconds(pf_ticks, 5);
    t_measure("ticks in 5 RTC seconds (100 Hz)", n, 375, 625);
    t_measure("rate ratio x 100 (65536 / 11932 = 549)", n * 100 / (r18 ? r18 : 1), 440, 660);
    t_measure("PIT reloads per 200 ticks", hw_wraps_per_ticks(pf_ticks, 200), 394, 406);
    hw_pit_divisor(0);           /* back to 65536 */
    outp(0x21, inp(0x21) | 3);
    }

    printf("-- keyboard handler: scan code through the controller (command D2h), handler via the vector\n");
    inject(0x1e); t_check("port 60h after injecting 1e", inp(0x60), 0x1e);
    inject(0x9e); t_check("port 60h after injecting 9e", inp(0x60), 0x9e);
    g_kbd_key = 0;
    key(0x1e); t_check("key 1e: current key", g_kbd_key, 0x1e);
    idle_calls = 0; t_check("peek key translates (table)", pf_key_peek(), 'A'); t_check("peek called the idle poll", idle_calls, 1);
    key(0x9e); t_check("release 9e: key byte = last keypad key", g_kbd_key, 0);
    key(0x48); t_check("keypad up: axis", g_move_intent_a, V(0, 3)); t_check("keypad up: sense", g_move_intent_b, V(0, -1));    /* CODE.1 has no movement intent */
    t_check("held list has 48", pf_key_is_down(0x48), 1); t_check("held count", g_kbd_held_count, 1);
    key(0x4d); t_check("keypad right: axis", g_move_intent_a, V(0, 2)); t_check("keypad right: sense", g_move_intent_b, V(0, 1)); t_check("held count", g_kbd_held_count, 2);
    key(0xcd); t_check("release right: held count", g_kbd_held_count, 1); t_check("current key falls back to 48", g_kbd_key, 0x48);
    key(0xc8); t_check("release up: held count", g_kbd_held_count, 0); t_check("current key", g_kbd_key, 0);
    key(0x38); t_check("Alt down: shift bits", pf_shift_state(0xf), 4);
    key(0x10); t_check("Alt+Q: quit request bit", g_sys_flags & 1, 1); t_check("Alt+Q: key swallowed", g_kbd_key, 0);
    key(0xb8); t_check("Alt up: shift bits", pf_shift_state(0xf), 0);
    key(0x2a); key(0x1d); t_check("LShift+Ctrl: shift bits", pf_shift_state(0xf), 9); key(0xaa); key(0x9d);
    key(0x19); t_check("P: pause request", g_pause_requested, V(0, 1)); t_check("P: key stays", g_kbd_key, 0x19);
    key(0x39); t_check("Space: latch", pf_key_take_space(), 1); t_check("Space: latch cleared by read", pf_key_take_space(), 0);
    key(0x43); t_check("F9: swallowed", g_kbd_key, 0);
    g_sys_flags = 0; key(0x01); t_check("Esc: quit request bits", g_sys_flags, V(2, 0)); t_check("Esc: key stays", g_kbd_key, 1);
    key(0x52); t_check("keypad Ins (52): held count", g_kbd_held_count, 0); key(0xd2);
    for (k = 0; k < 13; k++) key(0x47 + (k % 11)); t_check("held count after 11 keypad keys + 2 repeats", g_kbd_held_count, 11); for (k = 0; k < 11; k++) key(0xc7 + k);
    t_check("held count after releases", g_kbd_held_count, 0);
#if FIX_B1123
    if (mode == 'i') { inject(0x1f); soft_int9(); input_drain(); t_check("int 9 instruction: current key", g_kbd_key, 0x1f); }
#else
    if (mode == 'i') { inject(0x1f); soft_int9(); t_check("int 9 instruction: current key", g_kbd_key, 0x1f); }
#endif

    printf("-- every byte from port 60h (task 1.13: all branches of the handler): 01..ff in order, then E0-prefixed keys\n");
    printf("   code: current key, last keypad key, shift bits, held count, axis, sense, pause, quit bits, space latch\n");
    g_sys_flags = 0; g_pause_requested = 0; g_move_intent_a = g_move_intent_b = 0;
    for (k = 1; k < 256; k++) {
        key(k);
        t_line("kb %02x: %02x %02x %x %d %d %d %d %x %d", k, g_kbd_key, g_kbd_last_move_key, pf_shift_state(0xff), g_kbd_held_count, g_move_intent_a, g_move_intent_b, g_pause_requested, g_sys_flags, pf_key_take_space());
    }
    { static const unsigned char e0[] = { 0xe0, 0x48, 0xe0, 0xc8, 0xe0, 0x1d, 0xe0, 0x9d, 0xe0, 0x38, 0xe0, 0xb8, 0xe0, 0x2a, 0xe0, 0x47, 0xe0, 0xc7, 0xe0, 0xaa };
      for (k = 0; k < (int)sizeof e0; k++) { key(e0[k]); t_line("kb e0 seq %02x: %02x %02x %x %d", e0[k], g_kbd_key, g_kbd_last_move_key, pf_shift_state(0xff), g_kbd_held_count); } }
    printf("-- held-key list overflow: 14 distinct keys added through FUN_000407f0 (the mouse callback's path; the list has 12 bytes)\n");
    { unsigned char save[20]; memcpy(save, g_kbd_held_keys, sizeof save); g_kbd_held_count = 0;
      for (k = 0; k < 14; k++) pf_key_held_add(0x60 + k);
      t_line("count after 14 adds %d", g_kbd_held_count); t_hex("list and the 8 bytes behind it", g_kbd_held_keys, 20);
      t_check("FUN_000408bc finds the 13th key (beyond the list)", pf_key_is_down(0x6c), 1);
      for (k = 13; k >= 0; k--) pf_key_held_remove(0x60 + k);
      t_line("count after removing them %d, current key %02x", g_kbd_held_count, g_kbd_key);
      memcpy(g_kbd_held_keys, save, sizeof save); g_kbd_held_count = 0; g_kbd_key = 0; }

    printf("-- divide-error handler fired through vector 0 (the saved old vector 0 is a counting stand-in)\n");
    g_irq_old_div = fake_old0; video_calls = mouse_resets = chain0_calls = 0;
    vec = _dos_getvect(0); (*vec)();
    t_check("video module called (text mode)", video_calls, 1); t_check("  with mode", video_mode, 0xff);
    t_check("mouse reset calls", mouse_resets, 1);
    t_check("vector 9 back to the old one", same(_dos_getvect(9), old9), 1);
    t_check("vector 8 back to the old one", same(_dos_getvect(8), old8), 1);
    t_check("vector 0 still the divide handler", same(_dos_getvect(0), pf_irq_divide_handler), 1);
    t_check("chained to the old divide handler", chain0_calls, 1);
    t_check("installed flag unchanged", pf_irq_installed(), 1);
    g_irq_old_div = old0;

    printf("-- restore\n");
    pf_irq_uninstall();
    t_check("installed flag", pf_irq_installed(), 0);
    t_check("vector 8 restored", same(_dos_getvect(8), old8), 1);
    t_check("vector 9 restored", same(_dos_getvect(9), old9), 1);
    t_check("vector 0 restored", same(_dos_getvect(0), old0), 1);
    hw_kbc_drain();
    outp(0x21, mask);
    return t_done();
}
