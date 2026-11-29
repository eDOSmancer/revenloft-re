/* Unit test (docs/REFACTOR.md 6.4, step 3.2a): the logic halves of the timer and keyboard handlers, clock_on_tick and
   kbd_on_key (src/engine/core/engtick.c since step 3.3, src/engine/input/hwevent.c), called directly - no vector, no port, no interrupt.  MODULAR-ONLY: the two
   functions were made in phase 3.  The check list and the inputs are those of the handler test tests/platform/dos/t_irq.c
   (sections "timer handler fired by software" and "keyboard handler", the byte sweep 01..ff and the E0 sequences), and
   so are the expected values: every line of this test's expected output is a line of the reference's irq output for
   the same inputs (tests/expected/code1|code2/irq.txt), except that the timer lines say "calls" for "calls via vector".
   TWIN TEST: CODE.2's names, translated for CODE.1; V(CODE.1, CODE.2) where the programs differ.
   Linked: this file, tests/fix/adj_irq.asm (the byte ahead of the held-key list, see there), src/platform/dos/irq.c
   (the held-key list functions and the key state), src/engine/input/hwevent.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
/* covers: clock_on_tick kbd_on_key */

extern void clock_on_tick(void), kbd_on_key(int);
extern int pf_ticks(void); extern void pf_ticks_set(int);
extern int pf_key_is_down(int), pf_shift_state(int), pf_key_take_space(void), pf_key_peek(void);
extern volatile unsigned char g_kbd_key, g_kbd_held_count; extern unsigned char g_kbd_last_move_key;

/* fakes: what irq.c and hwevent.c import from the rest of the game (as in t_irq.c) */
#include "state.h"
#ifdef TEST_CODE2   /* members of g_world_data in CODE.2 (lane 4.G3) */
T_STATEDEF4 short g_move_intent_a, g_move_intent_b; /* members of g_world_data in the modular configuration (lane 4.G3) */
#else
short g_move_intent_a, g_move_intent_b; /* members of g_world_data in the modular configuration (lane 4.G3) */
#endif
volatile short g_pause_requested;
unsigned char g_sys_flags;
static volatile int hook_calls;  void clock_tick_hook(void) { hook_calls++; }
extern void clock_set_tick_hook(void (*)(void));   /* step 3.3: the engine clock runs the registered hook */
static int idle_calls;           void sys_poll_quit(void) { idle_calls++; }
void gfx_set_mode(int m) { m = m; }  int pf_mouse_reset(void) { return 0; }
#include <string.h>
#include "pf_host.h"                        /* step 3.13: the key readers' poll and sync registered with the platform (as
                                               sys_register_hooks does): the quit poll fake above and the queue's drain */
extern void input_drain(void);

static void key(int sc)                     /* the byte, then a key read: from step 3.2b kbd_on_key posts its requests (axis, sense,
                                               pause, quit bits, Space latch) and the main side's key readers apply them (as in t_irq.c) */
{
    kbd_on_key(sc);
    (void)pf_shift_state(0);
}
int main(void)
{
    int k, t0;
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.poll = sys_poll_quit; h.sync = input_drain; pf_set_host_ops(&h); }

    printf("-- clock_on_tick called directly\n");
    clock_set_tick_hook(clock_tick_hook);
    pf_ticks_set(1000); t_check("set ticks", pf_ticks(), 1000);
    hook_calls = 0; t0 = pf_ticks();
    for (k = 0; k < 100; k++) clock_on_tick();
    t_check("ticks after 100 calls", pf_ticks() - t0, 100);
    t_check("game hook calls", hook_calls, 100);     /* CODE.1: its (empty) hook app_tick_hook */

    printf("-- kbd_on_key called directly with the scan codes of t_irq.c\n");
    g_kbd_key = 0;
    key(0x1e); t_check("key 1e: current key", g_kbd_key, 0x1e);
    idle_calls = 0; t_check("peek key translates (table)", pf_key_peek(), 'A'); t_check("peek called the idle poll", idle_calls, 1);
    key(0x9e); t_check("release 9e: key byte = last keypad key", g_kbd_key, 0);
    key(0x48); t_check("keypad up: axis", g_move_intent_a, V(0, 3)); t_check("keypad up: sense", g_move_intent_b, V(0, -1));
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

    printf("-- every byte 01..ff in order, then E0-prefixed keys (the sweep of t_irq.c)\n");
    printf("   code: current key, last keypad key, shift bits, held count, axis, sense, pause, quit bits, space latch\n");
    g_sys_flags = 0; g_pause_requested = 0; g_move_intent_a = g_move_intent_b = 0;
    for (k = 1; k < 256; k++) {
        key(k);
        t_line("kb %02x: %02x %02x %x %d %d %d %d %x %d", k, g_kbd_key, g_kbd_last_move_key, pf_shift_state(0xff), g_kbd_held_count, g_move_intent_a, g_move_intent_b, g_pause_requested, g_sys_flags, pf_key_take_space());
    }
    { static const unsigned char e0[] = { 0xe0, 0x48, 0xe0, 0xc8, 0xe0, 0x1d, 0xe0, 0x9d, 0xe0, 0x38, 0xe0, 0xb8, 0xe0, 0x2a, 0xe0, 0x47, 0xe0, 0xc7, 0xe0, 0xaa };
      for (k = 0; k < (int)sizeof e0; k++) { key(e0[k]); t_line("kb e0 seq %02x: %02x %02x %x %d", e0[k], g_kbd_key, g_kbd_last_move_key, pf_shift_state(0xff), g_kbd_held_count); } }
    return t_done();
}
