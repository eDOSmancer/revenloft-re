/* @modular CODE1 */
/* backend fake: replaces src/platform/dos/irq.c */
/* The fake platform backend of CODE.1, time and keyboard (pf_time.h, pf_input.h; docs/REFACTOR.md 4.2, 5.6 and 6.4
   step 3.1): what src/platform/dos/irq.c (m17f50) provides, for the relinked program of the integration tests
   (`backend=fake`, tools/refactor/relink.py).
   No interrupt is hooked.  The tick counter is the virtual clock of tests/fake/script/script.c: every read advances it by
   one, so every busy-wait ends after a fixed number of reads; `tick N` in the script sets it (the roll screen seeds
   srand with it).  Keys come from the script, strictly in order with the clicks.  The game's Esc / quit check
   sys_poll_quit (m184d0) is called where the real key readers call it.  Defines every public symbol of m17f50. */
#include <stdlib.h>
#include "pf_time.h"
#include "pf_input.h"
#include "script.h"
extern void sys_poll_quit(void);

unsigned char g_kbd_held_keys[24];
unsigned char g_kbd_port61, g_kbd_last_move_key, g_kbd_key, g_kbd_shift, g_kbd_space_flag, g_irq_installed;
unsigned char g_irq_old_kbd[6], g_irq_old_div[6], g_irq_old_timer[6];
unsigned char g_kbd_held_count, g_pad_00032931[3];
volatile int g_ticks;
unsigned short g_kbd_code_table[89];

unsigned pf_ticks(void) { g_ticks = (int)++fk_clock; return (unsigned)fk_clock; }
void __interrupt __far pf_irq_timer_handler(void) { }
void pf_ticks_set(int v) { fk_clock = (unsigned long)v; }
void pf_key_held_remove(int k) { k = k; }
void pf_key_held_add(int k) { k = k; }
int pf_key_is_down(int k) { k = k; return 0; }
void __interrupt __far pf_irq_keyboard_handler(void) { }
void pf_key_empty_stub(void) { }
int pf_shift_state(int m) { return g_kbd_shift & m; }
int pf_key_take_space(void) { int v = g_kbd_space_flag; g_kbd_space_flag = 0; return v; }
static int pending(void) { return fk_next() == FK_KEY; }
int pf_key_pending(void) { sys_poll_quit(); if (!pending()) fk_stall(); return pending(); }
/* The key events of the fake keyboard (include/pf_input.h, lane 4.V2): the platform's event source of the modular
   game (src/engine/input/inputsvc.c eng_next_event; the DOS backend's src/platform/dos/keyev.c is taken out by
   src/platform/fake/keyev.c).  A peek runs the quit check and reports the script's key (it stays); a wait runs the
   quit check until the script's next event is a key and takes it, advancing the virtual clock while it waits. */
int pf_input_poll(struct pf_event *ev, int how)
{
    int c = 0;
    if (how == PF_INPUT_WAIT) {
        for (;;) {
            sys_poll_quit();
            if (pending()) { c = fk_arg(0); fk_pop(); break; }
            if (fk_next() == FK_END) fk_fail(3, "key wanted, script exhausted");
            fk_stall(); ++fk_clock;
        }
    } else {
        sys_poll_quit();
        if (pending()) c = fk_arg(0); else fk_stall();
    }
    ev->code = c;
    ev->type = c ? PF_EVENT_KEY : PF_EVENT_NONE;
    return ev->type;
}
/* The key readers of the DOS interface, for the configurations whose game still calls them (tags phase2 and phase3;
   make test CONFIG=reference / phase3): the same events.  The modular game of phase 4 asks pf_input_poll only. */
int pf_key_wait(void) { struct pf_event ev; pf_input_poll(&ev, PF_INPUT_WAIT); return ev.code; }
void pf_key_clear_held(void) { }
void pf_key_restore_last(void) { g_kbd_key = 0; }
int pf_key_peek(void) { struct pf_event ev; pf_input_poll(&ev, PF_INPUT_PEEK); return ev.code; }
void __interrupt __far pf_irq_divide_handler(void) { }
void pf_irq_install(void) { g_irq_installed = 1; fk_cmd_ok = 1; fk_log("irq fake: install (nothing hooked)"); }
void pf_irq_uninstall(void) { g_irq_installed = 0; }
int pf_irq_installed(void) { return g_irq_installed; }
