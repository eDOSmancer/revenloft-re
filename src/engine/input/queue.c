/* @modular CODE1 CODE2 */
/* The input event queue (docs/REFACTOR.md 6.4, step 3.2b; 4.1 rule 1).  The logic halves of the handlers
   (kbd_on_key / kbd_hot_key in src/engine/input/hwevent.c, mouse_on_event in src/engine/input/mouse.c) no longer write
   the game-visible requests at interrupt time; they post them here, and input_drain, called by the main side, applies
   them to the globals the game reads:
       quit request   g_sys_flags |= SYS_FLAG_QUIT       (Alt+Q; both programs)
       Esc request    g_sys_flags |= SYS_FLAG_ESC        (Esc; CODE.1)
       pause request  g_pause_requested = 1              (P; CODE.2)
       movement       g_move_intent_a / _b = kind, sense (a cursor-pad key added to the held list; CODE.2)
       space latch    g_kbd_space_flag = 1               (Space; both programs)
   The key state that the polling functions read (held list, current key, last move key, shift bits) and the mouse
   state (click ring, cursor) are still written by the logic halves.
   Every posted request is a plain store (or an OR into g_sys_flags), and no handler reads these globals, so the queue
   keeps one slot per kind: a second request of a kind that is still pending replaces it, which is what applying both
   in order would leave.  It cannot overflow, and the order between kinds does not matter (each writes its own global;
   the two flag bits are ORed).  The slots are two bytes, a bit per request and the movement intent as one code; they
   live in src/engine/input/qslots.asm (STANDIN: in the code segment, see there), so that the program's data, stack
   and heap stay where they were.  Only the keyboard handler sets bits (with interrupts off); a movement code is one
   byte store.
   input_drain takes the pending requests with interrupts disabled (the previous interrupt flag is restored) and
   applies them in the main context.
   Where the drain runs (the readers are listed in the Status paragraph of 3.2b in docs/REFACTOR.md 6.4): every
   main-side function that reads or writes the key state ends with a drain, so a request is applied before the main
   side can act on the key the same handler call left (as if the interrupt had come at that point); and the readers of
   the requests drain immediately before they read (sys_poll_quit, kbd_take_space, the main loop before its pause and
   movement tests). */
#include "keys.h"
unsigned input_irq_off(void);           /* pushfd; pop eax; cli: the previous flags, interrupts disabled */
#pragma aux input_irq_off = 0x9c 0x58 0xfa value [eax];
void input_irq_restore(unsigned);       /* push eax; popfd: the flags (interrupt flag) as they were */
#pragma aux input_irq_restore = 0x50 0x9d parm [eax];
#define Q_QUIT  1                       /* bits of q_flags: the pending requests */
#define Q_SPACE 2
#define Q_KEY   4                       /* the program's hot key: CODE.1 Esc, CODE.2 P */
extern unsigned char g_sys_flags;
extern volatile unsigned char input_q_flags;     /* the pending requests (bits Q_*): src/engine/input/qslots.asm */
#define q_flags input_q_flags
/* @modular CODE1 */
extern unsigned char g_kbd_space_flag;

/* Esc (CODE.1's hot key): request the Esc bit of g_sys_flags. */
void input_post_esc(void) { q_flags |= Q_KEY; }

/* Applies the pending requests (see above). */
void input_drain(void)
{
    unsigned fl;
    int f;
    fl = input_irq_off();
    f = q_flags;
    q_flags = 0;
    input_irq_restore(fl);
    if (f & Q_QUIT) g_sys_flags |= SYS_FLAG_QUIT;
    if (f & Q_KEY) g_sys_flags |= SYS_FLAG_ESC;
    if (f & Q_SPACE) g_kbd_space_flag = 1;
}
/* @modular CODE2 */
extern volatile unsigned char g_kbd_space_flag;
extern short g_move_intent_a, g_move_intent_b, g_pause_requested;
extern volatile unsigned char input_q_move;      /* 0: none; else 1 + kind * 2 + (sense > 0); qslots.asm */
#define q_move input_q_move

/* P (CODE.2's hot key): request the pause screen. */
void input_post_pause(void) { q_flags |= Q_KEY; }

/* A cursor-pad key went into the held list (a key press, or a SWIFT axis): request its movement intent, the kind of
   move (3 on Up, 0 on Down, 2 on Left and Right, 1 on Home and PgUp) and its sense (-1 / 1).  Other keys request
   nothing. */
void input_post_move(int key)
{
    switch (key) {
    case SCAN_UP: q_move = 1 + 3 * 2; break;
    case SCAN_HOME: q_move = 1 + 1 * 2; break;
    case SCAN_PAGE_UP: q_move = 1 + 1 * 2 + 1; break;
    case SCAN_LEFT: q_move = 1 + 2 * 2; break;
    case SCAN_RIGHT: q_move = 1 + 2 * 2 + 1; break;
    case SCAN_DOWN: q_move = 1 + 0 * 2 + 1; break;
    }
}

/* Applies the pending requests (see above). */
void input_drain(void)
{
    unsigned fl;
    int f, m;
    fl = input_irq_off();
    f = q_flags; m = q_move;
    q_flags = 0; q_move = 0;
    input_irq_restore(fl);
    if (f & Q_QUIT) g_sys_flags |= SYS_FLAG_QUIT;
    if (f & Q_KEY) g_pause_requested = 1;
    if (m) { g_move_intent_a = (m - 1) >> 1; g_move_intent_b = (m - 1) & 1 ? 1 : -1; }
    if (f & Q_SPACE) g_kbd_space_flag = 1;
}
/* @modular CODE1 CODE2 */

/* Alt+Q: request the quit prompt (the quit-request bit of g_sys_flags). */
void input_post_quit(void) { q_flags |= Q_QUIT; }

/* Space: set the Space latch (read and cleared by kbd_take_space; Space acts like a click). */
void input_post_space(void) { q_flags |= Q_SPACE; }
