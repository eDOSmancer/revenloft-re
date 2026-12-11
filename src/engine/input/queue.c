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
   the two flag bits are ORed).  The slots are two bytes, a bit per request and the movement intent as one code
   (ordinary uninitialised data of this file since step 3.9z; in 3.2b they were a stand-in in the code segment, to
   keep the data layout).  Only the keyboard handler sets bits (with interrupts off); a movement code is one byte
   store.
   input_drain takes the pending requests with interrupts disabled (the previous interrupt flag is restored) and
   applies them in the main context.
   Where the drain runs (the readers are listed in the Status paragraph of 3.2b in docs/REFACTOR.md 6.4): every
   main-side function that reads or writes the key state ends with a drain, so a request is applied before the main
   side can act on the key the same handler call left (as if the interrupt had come at that point); and the readers of
   the requests drain immediately before they read (sys_poll_quit, pf_key_take_space, the main loop before its pause and
   movement tests). */
#include "keys.h"
#include "pf_input.h"                   /* pf_irq_save / pf_irq_restore: the interrupt flag (src/platform/dos/intflag.c;
                                           until lane 4.V2 inline pragmas here, input_irq_off / input_irq_restore) */
#include "fixes.h"
#define Q_QUIT  1                       /* bits of q_flags: the pending requests */
#define Q_SPACE 2
#define Q_KEY   4                       /* the program's hot key: CODE.1 Esc, CODE.2 P */
extern unsigned char g_sys_flags;
static volatile unsigned char q_flags;          /* the pending requests (bits Q_*) */
/* @modular CODE1 */
extern unsigned char g_kbd_space_flag;

/* Esc (CODE.1's hot key): request the Esc bit of g_sys_flags. */
void input_post_esc(void) { q_flags |= Q_KEY; }

/* Applies the pending requests (see above). */
#if FIX_B1123
static void apply_requests(void)     /* FIX_B1123: the second half of input_drain (the ring's events first, below) */
#else
void input_drain(void)
#endif
{
    unsigned fl;
    int f;
    fl = pf_irq_save();
    f = q_flags;
    q_flags = 0;
    pf_irq_restore(fl);
    if (f & Q_QUIT) g_sys_flags |= SYS_FLAG_QUIT;
    if (f & Q_KEY) g_sys_flags |= SYS_FLAG_ESC;
    if (f & Q_SPACE) g_kbd_space_flag = 1;
}
/* @modular CODE2 */
#include "c2state.h"
#include "c2eng.h"
extern volatile unsigned char g_kbd_space_flag;
static volatile unsigned char q_move;           /* the pending movement intent: 0 none, else 1 + kind * 2 + (sense > 0) */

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
#if FIX_B1123
static void apply_requests(void)     /* FIX_B1123: the second half of input_drain (the ring's events first, below) */
#else
void input_drain(void)
#endif
{
    unsigned fl;
    int f, m;
    fl = pf_irq_save();
    f = q_flags; m = q_move;
    q_flags = 0; q_move = 0;
    pf_irq_restore(fl);
    if (f & Q_QUIT) g_sys_flags |= SYS_FLAG_QUIT;
    if (f & Q_KEY) g_pause_requested = 1;
    if (m) { gd->move_intent_a = (m - 1) >> 1; gd->move_intent_b = (m - 1) & 1 ? 1 : -1; }
    if (f & Q_SPACE) g_kbd_space_flag = 1;
}
/* @modular CODE1 CODE2 */

/* Alt+Q: request the quit prompt (the quit-request bit of g_sys_flags). */
void input_post_quit(void) { q_flags |= Q_QUIT; }

/* Space: set the Space latch (read and cleared by pf_key_take_space; Space acts like a click). */
void input_post_space(void) { q_flags |= Q_SPACE; }
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md; register B1123; docs/REFACTOR.md 6.7 "Status: 6.D"): the interrupt-level events through one
   ring.  With the switch on the platform's handlers only record what happened - the timer tick, the keyboard byte, the
   button part of a mouse event - (input_rec_tick, input_rec_key, input_rec_mouse: the host table's on_tick / on_key and,
   from the mouse callback, CODE.2's mouse_on_driver; src/engine/core/hostreg.c), each with interrupts off; input_drain,
   on the main side, takes the recorded events in order and applies the logic functions the handlers ran before (the
   appliers sys_register_hooks sets: clock_on_tick, kbd_on_key, CODE.2's mouse_on_click), then the requests those post
   (apply_requests above).  So the key state, the held-key list, the click ring, the double-click state and the clocks
   are written by main code only, and only the ring is shared with the handlers.
   An entry is one event and the ticks that came after it (`ticks`): a tick adds to the newest entry not yet taken, so
   ticks take a slot of their own only when the ring is empty and keep their order with the other events.  A mouse
   event that is a move alone (mask 1) with no button down only ends a held click (mouse_on_click uses neither its
   position nor its time): when the newest entry is such a move as well, it replaces that entry's position instead of
   taking a slot, also across the ticks counted on it; a move with a button down changes nothing there and is not
   recorded.  Overflow: INPUT_RING_SIZE entries (64; one is kept free, 63 pending); a key or mouse event that finds the
   ring full is dropped and counted (dropped), a tick never needs a slot then (the newest entry takes it; past 65535 ticks
   on one entry they are dropped and counted too).  A dropped key release leaves its key held until it is pressed and
   released again or the list is cleared.
   input_drain copies the pending entries and moves the tail in one section with interrupts off (the main side's only
   update of the ring), applies them with interrupts on, and repeats until the ring is empty.  It is not re-entered:
   a drain asked for by a logic function it runs (clock_ticks inside the tick hook or the mouse logic, a key reader)
   returns at once (input_draining). */
#define INPUT_RING_SIZE 64
#define EV_TICK  1
#define EV_KEY   2
#define EV_MOUSE 3
struct input_event {
    unsigned char kind, key;            /* EV_*; the scan code of EV_KEY */
    unsigned short ticks;               /* the timer ticks after the event */
    unsigned short mask;                /* EV_MOUSE: the driver's event mask */
    short buttons, row, col;            /* EV_MOUSE: the button state, the screen position */
    short axes[3];                      /* EV_MOUSE with a SWIFT axis bit (0x7000): the device record's words 3..5 */
};
struct input_ring {
    volatile unsigned head, tail;       /* written by the handlers / by input_drain, with interrupts off */
    volatile unsigned dropped;          /* events lost to a full ring */
    unsigned char draining;             /* input_drain is running */
    struct input_event e[INPUT_RING_SIZE];
};
struct input_ring g_input_ring;
static void (*apply_tick)(void);
static void (*apply_key)(int scan);
static void (*apply_mouse)(int event_mask, int buttons, int row, int col, short *axes);
#define RING_NEXT(i) (((i) + 1) % INPUT_RING_SIZE)

/* The logic functions input_drain applies the events with (sys_register_hooks; 0: the kind is dropped when taken). */
void input_set_appliers(void (*tick)(void), void (*key)(int), void (*mouse)(int, int, int, int, short *))
{
    apply_tick = tick; apply_key = key; apply_mouse = mouse;
}

/* the newest entry not yet taken, or 0 (with interrupts off) */
static struct input_event *ring_newest(void)
{
    if (g_input_ring.head == g_input_ring.tail) return 0;
    return &g_input_ring.e[(g_input_ring.head + INPUT_RING_SIZE - 1) % INPUT_RING_SIZE];
}

/* a new entry of `kind`, or 0 when the ring is full (counted) (with interrupts off) */
static struct input_event *ring_add(int kind)
{
    struct input_event *e;
    if (RING_NEXT(g_input_ring.head) == g_input_ring.tail) { g_input_ring.dropped++; return 0; }
    e = &g_input_ring.e[g_input_ring.head];
    e->kind = (unsigned char)kind; e->key = 0; e->ticks = 0; e->mask = 0;
    e->buttons = e->row = e->col = 0; e->axes[0] = e->axes[1] = e->axes[2] = 0;
    g_input_ring.head = RING_NEXT(g_input_ring.head);
    return e;
}

/* The timer tick (the platform's timer handler). */
void input_rec_tick(void)
{
    unsigned fl;
    struct input_event *e;
    fl = pf_irq_save();
    e = ring_newest();
    if (!e) { e = ring_add(EV_TICK); e->ticks = 1; }
    else if (e->ticks != 0xffff) e->ticks++;
    else g_input_ring.dropped++;
    pf_irq_restore(fl);
}

/* A keyboard byte (the platform's keyboard handler). */
void input_rec_key(int scan)
{
    unsigned fl;
    struct input_event *e;
    fl = pf_irq_save();
    e = ring_add(EV_KEY);
    if (e) e->key = (unsigned char)scan;
    pf_irq_restore(fl);
}

/* The button part of a mouse event (CODE.2's mouse_on_driver, in the driver's callback): the event mask, the buttons,
   the screen position and, for a SWIFT axis event, the device record's words 3..5 (axes; 0 otherwise). */
void input_rec_mouse(int event_mask, int buttons, int row, int col, short *axes)
{
    unsigned fl;
    struct input_event *e;
    if (event_mask == 1 && (buttons & 3)) return;
    fl = pf_irq_save();
    e = ring_newest();
    if (event_mask != 1 || !e || e->kind != EV_MOUSE || e->mask != 1 || e->buttons != (short)buttons) e = ring_add(EV_MOUSE);
    if (e) {
        e->mask = (unsigned short)event_mask; e->buttons = (short)buttons; e->row = (short)row; e->col = (short)col;
        if (axes && (event_mask & 0x7000)) { e->axes[0] = axes[0]; e->axes[1] = axes[1]; e->axes[2] = axes[2]; }
    }
    pf_irq_restore(fl);
}

/* Non-zero while input_drain runs (a drain asked for meanwhile returns at once). */
int input_draining(void) { return g_input_ring.draining; }

/* Holds the drain (hold 1: a drain asked for returns at once, as inside the drain) or lets it go again (the value this
   returned); returns the state before.  For a backend that runs handler logic itself at a point of its own: the fake
   backend's virtual clock runs the tick hook at a read of the clock (src/platform/fake/irq_c2.c). */
int input_drain_hold(int hold)
{
    int was = g_input_ring.draining;
    g_input_ring.draining = (unsigned char)hold;
    return was;
}

/* Non-zero when events are recorded and not yet taken. */
int input_pending(void) { return g_input_ring.head != g_input_ring.tail; }

/* Applies the recorded events in order, then the requests they posted (see above). */
void input_drain(void)
{
    struct input_event got[INPUT_RING_SIZE];
    unsigned fl, n, k, t;
    if (!g_input_ring.draining) {
        g_input_ring.draining = 1;
        for (;;) {
            fl = pf_irq_save();
            n = 0;
            while (g_input_ring.tail != g_input_ring.head) {
                got[n++] = g_input_ring.e[g_input_ring.tail];
                g_input_ring.tail = RING_NEXT(g_input_ring.tail);
            }
            pf_irq_restore(fl);
            if (!n) break;
            for (k = 0; k < n; k++) {
                if (got[k].kind == EV_KEY && apply_key) apply_key(got[k].key);
                else if (got[k].kind == EV_MOUSE && apply_mouse) apply_mouse(got[k].mask, got[k].buttons, got[k].row, got[k].col, got[k].axes);
                if (apply_tick) for (t = 0; t < got[k].ticks; t++) apply_tick();
            }
        }
        g_input_ring.draining = 0;
    }
    apply_requests();
}
#endif
