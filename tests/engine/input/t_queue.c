/* TWIN TEST, unit, modular-only (docs/REFACTOR.md 6.4 step 3.2b; lane 4.S16): the input event queue of
   src/engine/input/queue.c - what the logic halves of the keyboard and mouse handlers post (input_post_quit,
   input_post_space, CODE.1 input_post_esc, CODE.2 input_post_pause / input_post_move) and what input_drain applies to
   the globals the game reads (g_sys_flags quit / Esc bits, g_kbd_space_flag, CODE.2 g_pause_requested and the
   movement intent g_move_intent_a / _b).  Also the interrupt bracket of input_drain (the inline input_irq_off /
   input_irq_restore): the interrupt flag after the drain is the one before it, with interrupts enabled and disabled
   at the call; the requests are taken once (a second drain applies nothing); a second request of a kind replaces the
   first (one slot per kind); the bits of g_sys_flags the queue does not own stay as they are.  The handlers
   themselves (posting at interrupt time) are certified by irq / irqint / kbdev / kbdev2 / onmse2 / swift2.
   Output: one line per case with the globals after the drain; goldens from the phase 3 build (CONFIG=phase3). */
/* branch-review: input_drain CODE1 (4.V2)
 *   source: src/engine/input/queue.c at phase3; case ids of tests/expected/code1/queue.txt
 *   if#1    f & Q_QUIT: taken quit (sys_flags=01) all_kept_bits (87) if_1 if_3; not taken none space hotkey if_0 if_2
 *   if#2    f & Q_KEY (Esc bit): taken hotkey (sys_flags=02) all_kept_bits (0x84 | 1 | 2 = 87); not taken none quit space
 *   if#3    f & Q_SPACE: taken space (space=1) all_kept_bits; not taken none quit hotkey
 *   device: pushfd / pop eax / cli (input_irq_off) - read q_flags - q_flags = 0 - push eax / popfd (input_irq_restore):
 *           kept: the bracket becomes a call pair pf_irq_save / pf_irq_restore of src/platform/dos, same order;
 *           shown by if_0 .. if_3 (the interrupt flag after the drain is the one before it, enabled and disabled)
 *           and quit_again (the slot is cleared inside the bracket: a second drain applies nothing); q_flags stays
 *           volatile (the keyboard handler sets its bits)
 *   mutate-branches: 3 of 3 killed (CONFIG=modular)
 */
/* branch-review: input_drain CODE2 (4.V2)
 *   source: src/engine/input/queue.c at phase3; case ids of tests/expected/code2/queue.txt
 *   if#1    f & Q_QUIT: taken quit (sys_flags=01) all_kept_bits (85) if_1 if_3; not taken none space hotkey if_0 if_2
 *   if#2    f & Q_KEY (pause): taken hotkey (pause=1) all_kept_bits; not taken none quit space
 *   if#3    m (movement intent): taken move_48 move_47 move_49 move_4b move_4d move_50 move_replaced
 *           move_other_key_kept; not taken none move_19 move_4c (move=85,85 unchanged)
 *   cond#1  (m - 1) & 1 ? 1 : -1: 1 move_49 move_4d move_50 move_replaced; -1 move_48 move_47 move_4b
 *           move_other_key_kept
 *   if#4    f & Q_SPACE: taken space (space=1) all_kept_bits; not taken none quit hotkey
 *   device: pushfd / pop eax / cli (input_irq_off) - read q_flags, q_move - q_flags = 0, q_move = 0 - push eax /
 *           popfd (input_irq_restore): kept: the bracket becomes a call pair pf_irq_save / pf_irq_restore of
 *           src/platform/dos, same order; shown by if_0 .. if_3 (interrupt flag restored, enabled and disabled) and
 *           quit_again (taken once); q_flags / q_move stay volatile (the keyboard handler writes them)
 *   mutate-branches: 5 of 5 killed (CONFIG=modular)
 */
/* covers: input_drain input_post_quit input_post_space input_post_esc input_post_pause input_post_move input_irq_off input_irq_restore */
#include <stdio.h>
#include <conio.h>
#include "keys.h"
#include "t.h"
unsigned t_flags(void);
#pragma aux t_flags = 0x9c 0x58 value [eax];
extern void input_drain(void), input_post_quit(void), input_post_space(void);
unsigned char g_sys_flags;
#ifdef TEST_CODE1
unsigned char g_kbd_space_flag;
extern void input_post_esc(void);
#define post_key input_post_esc
#else
volatile unsigned char g_kbd_space_flag;
#include "state.h"
T_STATEDEF4 short g_move_intent_a, g_move_intent_b; /* members of g_world_data in the modular configuration (lane 4.G3) */
short g_pause_requested;
extern void input_post_pause(void), input_post_move(int);
#define post_key input_post_pause
#endif

static void clear(void)
{
    g_sys_flags = 0; g_kbd_space_flag = 0;
#ifndef TEST_CODE1
    g_move_intent_a = g_move_intent_b = 0x55; g_pause_requested = 0;
#endif
}
static void show(const char *id)
{
#ifdef TEST_CODE1
    t_line("%s: sys_flags=%02x space=%d", id, g_sys_flags, g_kbd_space_flag);
#else
    t_line("%s: sys_flags=%02x space=%d pause=%d move=%d,%d", id, g_sys_flags, g_kbd_space_flag, g_pause_requested, g_move_intent_a, g_move_intent_b);
#endif
}
int main(void)
{
    unsigned before, after; int i;
    _enable();
    clear(); input_drain(); show("none");
    clear(); input_post_quit(); input_drain(); show("quit");
    input_drain(); show("quit_again");
    clear(); input_post_space(); input_drain(); show("space");
    clear(); post_key(); input_drain(); show("hotkey");
    clear(); g_sys_flags = 0x84; input_post_quit(); input_post_quit(); post_key(); input_post_space(); input_drain(); show("all_kept_bits");
#ifndef TEST_CODE1
    { static const int keys[] = { SCAN_UP, SCAN_HOME, SCAN_PAGE_UP, SCAN_LEFT, SCAN_RIGHT, SCAN_DOWN, SCAN_P, 0x4c, 0 };
      for (i = 0; keys[i]; i++) { char id[24]; clear(); input_post_move(keys[i]); input_drain(); sprintf(id, "move_%02x", keys[i]); show(id); } }
    clear(); input_post_move(SCAN_UP); input_post_move(SCAN_DOWN); input_drain(); show("move_replaced");
    clear(); input_post_move(SCAN_LEFT); input_post_move(SCAN_P); input_drain(); show("move_other_key_kept");
#endif
    /* the interrupt flag (bit 9) across the drain: enabled and disabled at the call, with and without requests */
    for (i = 0; i < 4; i++) {
        clear(); if (i & 1) input_post_quit();
        if (i & 2) _disable(); else _enable();
        before = t_flags(); input_drain(); after = t_flags(); _enable();
        t_line("if_%d: posted=%d if_before=%d if_after=%d sys_flags=%02x", i, i & 1, (before >> 9) & 1, (after >> 9) & 1, g_sys_flags);
    }
    return t_done();
}
