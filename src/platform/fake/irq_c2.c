/* @modular CODE2 */
/* backend fake: replaces src/platform/dos/irq.c */
/* The fake platform backend of CODE.2, time and keyboard (pf_time.h, pf_input.h; docs/REFACTOR.md 4.2, 5.6 and 6.4
   step 3.1): what src/platform/dos/irq.c (m40700) provides, for the relinked program of the integration tests.  Not
   part of the game's build: tools/refactor/relink.py compiles it (with the program's compiler, names translated to the
   original ones) for the tests whose manifest line says `backend=fake`.
   No interrupt is hooked.  pf_ticks is the virtual clock of tests/fake/script/script.c: every read advances it by one
   (its low 16 bits are never 0: rng_seed_from_ticks would then seed from the BIOS tick) and calls the game's per-tick hook
   clock_tick_hook as the timer handler does (not re-entered: the hook reads the clock itself; not while the test harness
   runs a command, fk_frozen).  Keys come from the script; a key is held for one main-loop iteration.  The main loop
   calls the Space latch pf_key_take_space exactly once per iteration: that is where iterations are counted and where the
   harness runs the script's `call` events (fk_quiet_point, tests/fake/script/prog_c2.c: a quiet point between two
   frames).  Defines every public symbol of m40700. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <io.h>
#include "pf_time.h"
#include "pf_input.h"
#include "script.h"
extern void sys_poll_quit(void), clock_tick_hook(void);
#include "fixes.h"
#if FIX_B1123
extern int input_drain_hold(int);
#endif
extern int fk_mouse_release_held(void);

unsigned char g_kbd_held_keys[12];
volatile unsigned char g_kbd_port61, g_kbd_key, g_kbd_space_flag, g_kbd_held_count;
unsigned char g_kbd_last_move_key, g_kbd_shift, g_irq_installed;
void (__interrupt __far *g_irq_old_kbd)(), (__interrupt __far *g_irq_old_div)(), (__interrupt __far *g_irq_old_timer)();
volatile int g_ticks;
int g_kbd_code_table[89];

static int in_hook;
int fk_auto_keys;                           /* auto keys answered in one command (the harness resets it) */
long fk_calls[8];                           /* calls of the fake entry points, for the progress lines of FAKE.LOG */
void fk_count(int k)
{
    if (!(++fk_calls[k] % 20000)) fk_log("calls: clock %ld b40 %ld ad8 %ld aec %ld mouse %ld abc %ld; frames %lu", fk_calls[0], fk_calls[1], fk_calls[2], fk_calls[3], fk_calls[4], fk_calls[5], fk_frames);
}
int pf_ticks(void)
{
    fk_count(0);
    if (!fk_frozen) {
        if (!(++fk_clock & 0xffff)) ++fk_clock;
#if FIX_B1123
        /* FIX_B1123: the virtual clock's tick runs the hook here, as before; a clock read inside it does not drain */
        if (!in_hook) { int held = input_drain_hold(1); in_hook = 1; clock_tick_hook(); in_hook = 0; input_drain_hold(held); }
#else
        if (!in_hook) { in_hook = 1; clock_tick_hook(); in_hook = 0; }
#endif
    }
    g_ticks = (int)fk_clock;
    return (int)fk_clock;
}
void __interrupt __far pf_irq_timer_handler(void) { }
void pf_ticks_set(int v) { fk_clock = (unsigned long)v; }
void pf_key_held_remove(int key) { key = key; }
void pf_key_held_add(int key) { key = key; }
int pf_key_is_down(int key) { key = key; return 0; }
void pf_key_empty_stub(void) { }
void __interrupt __far pf_irq_keyboard_handler(void) { }
static int key_now(void) { return fk_next() == FK_KEY ? fk_arg(0) : 0; }
int pf_shift_state(int mask) { fk_count(5); return fk_next() == FK_KEY ? fk_arg(1) & mask : 0; }

int pf_key_take_space(void)                      /* Space latch: once per main-loop iteration (the quiet point) */
{
    fk_frame();
    if (fk_next() == FK_KEY) fk_pop();       /* the key was held during this iteration */
    fk_quiet_point();
    if (fk_next() == FK_END) fk_fail(1, "script exhausted in the main loop");
    return 0;
}
int pf_key_pending(void) { fk_count(2); sys_poll_quit(); return key_now() != 0; }
static int key_wait(void)                      /* wait for a key */
{
    int c;
    for (;;) {
        fk_count(3); sys_poll_quit();
        fk_mouse_release_held();            /* lane 5.V: a click still down is let go (mouse_c2.c) */
        if ((c = key_now()) != 0) { fk_pop(); return c; }
        if (fk_in_cmd && fk_auto_row >= 0) {
            if (++fk_auto_keys > 200) fk_fail(5, "200 auto keys in one command: the game asks again and again");
            fk_log("auto key %d clock %lu", fk_auto_key, fk_clock); return fk_auto_key;
        }
        if (fk_next() == FK_END) fk_fail(3, "key wanted, script exhausted");
        fk_stall(); pf_ticks();
    }
}
void pf_key_clear_held(void) { }
void pf_key_restore_last(void) { }
extern short *pf_mouse_read_status(void);
/* the key peek is also where mouse events arrive between the game's own polls: loops of the game that wait on the
   click ring and the keyboard only (the inventory, inventory_loop) get the script's clicks as the driver's interrupt
   would deliver them (src/platform/fake/mouse_c2.c) */
static int key_peek(void) { fk_count(1); sys_poll_quit(); pf_mouse_read_status(); return key_now(); }
/* The key events of the fake keyboard (include/pf_input.h, lane 4.V2): the platform's event source of the modular
   game (src/engine/input/inputsvc.c eng_next_event; the DOS backend's src/platform/common/keyev.c is taken out by
   src/platform/fake/keyev.c): a peek is the key peek above (the script's key, which stays), a wait the key wait. */
int pf_input_poll(struct pf_event *ev, int how)
{
    ev->code = how == PF_INPUT_WAIT ? key_wait() : key_peek();
    ev->type = ev->code ? PF_EVENT_KEY : PF_EVENT_NONE;
    return ev->type;
}
/* The key readers of the DOS interface, for the configurations whose game still calls them (tags phase2 and phase3;
   make test CONFIG=reference / phase3) and for the callers not yet on the events: the same events. */
int pf_key_wait(void) { struct pf_event ev; pf_input_poll(&ev, PF_INPUT_WAIT); return ev.code; }
int pf_key_peek(void) { struct pf_event ev; pf_input_poll(&ev, PF_INPUT_PEEK); return ev.code; }
void __interrupt __far pf_irq_divide_handler(void) { }
void pf_irq_install(void) { g_irq_installed = 1; fk_clock = 1; fk_log("irq fake: install (nothing hooked)"); }
void pf_irq_uninstall(void) { g_irq_installed = 0; }
int pf_irq_installed(void) { return g_irq_installed; }
