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
void __interrupt __far irq_timer_handler(void) { }
void pf_ticks_set(int v) { fk_clock = (unsigned long)v; }
void kbd_held_remove(int k) { k = k; }
void kbd_held_add(int k) { k = k; }
int pf_key_is_down(int k) { k = k; return 0; }
void __interrupt __far irq_keyboard_handler(void) { }
void kbd_empty_stub(void) { }
int pf_shift_state(int m) { return g_kbd_shift & m; }
int kbd_take_space(void) { int v = g_kbd_space_flag; g_kbd_space_flag = 0; return v; }
static int pending(void) { return fk_next() == FK_KEY; }
int pf_key_pending(void) { sys_poll_quit(); if (!pending()) fk_stall(); return pending(); }
int pf_key_get(void)                      /* wait for a key, return its code */
{
    int c;
    for (;;) {
        sys_poll_quit();
        if (pending()) { c = fk_arg(0); fk_pop(); return c; }
        if (fk_next() == FK_END) fk_fail(3, "key wanted, script exhausted");
        fk_stall(); ++fk_clock;
    }
}
void kbd_clear_held(void) { }
void kbd_restore_last_key(void) { g_kbd_key = 0; }
int pf_key_peek(void) { sys_poll_quit(); if (pending()) return fk_arg(0); fk_stall(); return 0; }
void __interrupt __far irq_divide_handler(void) { }
void irq_install(void) { g_irq_installed = 1; fk_cmd_ok = 1; fk_log("irq fake: install (nothing hooked)"); }
void irq_restore(void) { g_irq_installed = 0; }
int irq_installed(void) { return g_irq_installed; }
