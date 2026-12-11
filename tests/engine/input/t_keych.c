/* The key chain end to end, fired by the hardware (docs/REFACTOR.md 5.8 "hardware-fired"; lane 5.B): the real
   keyboard handler is installed (pf_irq_install), IRQ1 is unmasked at the PIC, and each scan code is put into the
   keyboard controller's output buffer with command D2h (tests/hw.c): the controller raises IRQ1 and the handler runs as
   for a key typed on the machine - pf_irq_keyboard_handler reads port 60h, kbd_on_key (src/engine/input/hwevent.c)
   sets g_kbd_key, the held list, the last move key and the shift bits.  The driver then reads the keys as the game
   does, through eng_next_event (src/engine/input/events.c) -> pf_input_poll (src/platform/common/keyev.c) ->
   pf_key_peek / pf_key_wait (src/platform/dos/irq.c) -> g_kbd_code_table, and logs what the event says for PEEK and
   WAIT: letters, digits, Backspace, Enter, a cursor key (keypad and the grey one with its E0 prefix), a shifted key, a
   key seen by repeated peeks while it is held (and its typematic repeat), keys released before they are taken (the
   key is lost: a release makes the last move key the current key), a WAIT that blocks until the key arrives (the key
   is typed from the poll hook the wait loop runs), and every index 0..88 of g_kbd_code_table: the scan code pressed,
   the event's code against the table's value, then released.
   The reference (tag phase2) and the build of tag phase3 have no eng_next_event (made in phase 4): there the driver's
   next_event is the same event made from the readers the platform's poll calls (pf_key_wait for WAIT, pf_key_peek for
   PEEK; type = key when the code is not 0), as docs/refactor/phase4-rules.md 2b says; the expected file is the
   reference's.  Not probed: a press code 0x59..0x80 (0x80 counts as a press), which pf_key_peek / pf_key_wait look up
   past the 89 entries of the table (B1064: what lies behind the table is the link's layout).
   TWIN TEST: the names are CODE.2's (docs/refactor/twins.csv translates them for CODE.1); the programs differ in their
   hot key (CODE.1 Esc: the Esc bit of g_sys_flags; CODE.2 P: the pause request) and in the movement intent (CODE.2). */
#include <stdio.h>
#include <string.h>
#include <dos.h>
#include <conio.h>
#include <i86.h>
#include "t.h"
#include "hw.h"                             /* tests/hw.c: PIC, keyboard controller */
/* covers: eng_next_event pf_input_poll pf_key_peek pf_key_wait kbd_on_key pf_irq_keyboard_handler pf_key_held_add pf_key_held_remove */

extern void pf_irq_install(void), pf_irq_uninstall(void);
extern int pf_key_peek(void), pf_key_wait(void), pf_shift_state(int), pf_key_take_space(void);
extern void pf_key_clear_held(void);
extern volatile unsigned char g_kbd_key, g_kbd_held_count; extern unsigned char g_kbd_last_move_key, g_kbd_shift;
extern int g_kbd_code_table[89];

/* fakes: what the handler module imports from the rest of the game (as tests/platform/dos/t_irq.c) */
#include "state.h"
#ifdef TEST_CODE2   /* members of g_world_data in CODE.2 (lane 4.G3) */
T_STATEDEF4 short g_move_intent_a, g_move_intent_b;           /* movement axis and sense, written by the keyboard handler */
#else
short g_move_intent_a, g_move_intent_b;
#endif
volatile short g_pause_requested;                /* pause request */
unsigned char g_sys_flags;                       /* quit request bits */
void clock_tick_hook(void) { }
static int polls, poll_key = -1, poll_at;        /* the poll hook of the key readers: counts; types poll_key at poll poll_at */
static int deliver(int sc);
void sys_poll_quit(void) { if (++polls == poll_at && poll_key >= 0) { deliver(poll_key); poll_key = -1; } }
void gfx_set_mode(int m) { (void)m; }  int pf_mouse_reset(void) { return 0; }
#ifdef TEST_MODULAR
extern void clock_set_tick_hook(void (*)(void));
#include "pf_host.h"                                /* the engine's services registered with the platform (as sys_register_hooks does) */
extern void clock_on_tick(void), kbd_on_key(int), input_drain(void);
#include "fixes.h"
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): the handlers record into the input ring; the drain applies the logic functions (as
   sys_register_hooks sets it up with the switch) */
extern void input_rec_tick(void), input_rec_key(int), mouse_on_driver(int, int, int, int, short *), mouse_on_click(int, int, int, int, short *);
extern void input_set_appliers(void (*)(void), void (*)(int), void (*)(int, int, int, int, short *));
#endif
#endif

/* the event as the game reads it */
#if !defined(TEST_MODULAR) || defined(TEST_PHASE3)     /* reference and tag phase3: the readers the platform's poll calls */
struct t_event { int type, code; };
static int next_event(struct t_event *ev, int wait) { ev->code = wait ? pf_key_wait() : pf_key_peek(); ev->type = ev->code != 0; return ev->type; }
#else                                                    /* phase 4: the engine's event (lane 4.V2) */
#include "engevent.h"
#define t_event eng_event
static int next_event(struct t_event *ev, int wait) { return eng_next_event(ev, wait ? ENG_EVENT_WAIT : ENG_EVENT_PEEK); }
#endif

static int lost;                            /* bytes the handler did not take within the bound */
static int deliver(int sc)                  /* one byte through the controller; IRQ1 runs the handler when interrupts are on */
{
    long k;
    _disable();
    hw_kbc_wait(); outp(0x64, 0xd2); hw_kbc_wait(); outp(0x60, sc);
    for (k = 0; k < 200000L && !(inp(0x64) & 1); k++) ;     /* the byte is in the output buffer */
    _enable();                                               /* IRQ1 */
    for (k = 0; k < 200000L && (inp(0x64) & 1); k++) ;      /* the handler has read port 60h */
    if (k == 200000L) { lost++; hw_kbc_drain(); return 0; }
    return 1;
}
static void state(char *s)                  /* the key state and the requests the reads applied */
{
#ifdef TEST_CODE2
    sprintf(s, "key=%02x last=%02x shift=%x held=%d sys=%02x pause=%d intent=%d,%d", g_kbd_key, g_kbd_last_move_key, g_kbd_shift, g_kbd_held_count, g_sys_flags, g_pause_requested, g_move_intent_a, g_move_intent_b);
#else
    sprintf(s, "key=%02x last=%02x shift=%x held=%d sys=%02x", g_kbd_key, g_kbd_last_move_key, g_kbd_shift, g_kbd_held_count, g_sys_flags);
#endif
}
static void ev(const char *what, int wait)  /* one event, logged with the state after it */
{
    struct t_event e; int t, p = polls; char s[120];
    t = next_event(&e, wait);
    state(s);
    t_line("%-34s %s -> type %d code %03x (returned %d) polls %d | %s", what, wait ? "WAIT" : "PEEK", e.type, e.code, t, polls - p, s);
}
static void press(int sc, const char *what)  /* the byte, then the requests the handler made applied as a key read applies
                                               them (from step 3.2b the handler posts them; pf_shift_state reads no key) */
{ char s[120]; deliver(sc); (void)pf_shift_state(0); state(s); t_line("%-34s %02x   | %s", what, sc, s); }
static void reset(void)                     /* between the cases: no current key, no held key, no request */
{
    pf_key_clear_held(); _disable(); g_kbd_key = 0; g_kbd_shift = 0; _enable();
    g_sys_flags = 0; g_pause_requested = 0; g_move_intent_a = g_move_intent_b = 0; (void)pf_key_take_space();
}
static void typed(int sc, const char *what) /* press, PEEK, WAIT, release, PEEK */
{
    press(sc, what); ev("  the key is current", 0); ev("  taken", 1); press(sc | 0x80, "  released"); ev("  after the release", 0);
}

int main(void)
{
    int mask, k, c, t, sh, held, nok = 0; struct t_event e; char s[120];
#ifdef TEST_MODULAR
#if FIX_B1123
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_tick = input_rec_tick; h.on_key = input_rec_key; h.poll = sys_poll_quit; h.sync = input_drain;
      h.set_mode = gfx_set_mode; pf_set_host_ops(&h); input_set_appliers(clock_on_tick, kbd_on_key, 0); }
#else
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_tick = clock_on_tick; h.on_key = kbd_on_key; h.poll = sys_poll_quit; h.sync = input_drain;
      h.set_mode = gfx_set_mode; pf_set_host_ops(&h); }
#endif
    clock_set_tick_hook(clock_tick_hook);
#endif
    hw_kbc_drain();
    pf_irq_install();
    mask = inp(0x21); outp(0x21, (mask | 1) & ~2);          /* IRQ1 on (the timer masked: no tick in the logs) */
    reset();

    printf("-- nothing typed\n");
    ev("no key", 0);
    printf("-- typed: letters, digits, Backspace, Enter (press, PEEK, WAIT, release, PEEK)\n");
    typed(0x13, "R"); typed(0x1e, "A"); typed(0x2f, "V"); typed(0x02, "1"); typed(0x0a, "9"); typed(0x0e, "Backspace"); typed(0x1c, "Enter");
    printf("-- a shifted key\n");
    press(0x2a, "left Shift down"); ev("  shift bits", 0); t_line("  pf_shift_state(15) %x", pf_shift_state(15));
    typed(0x1e, "Shift+A"); press(0xaa, "left Shift up"); t_line("  pf_shift_state(15) %x", pf_shift_state(15));
    reset();
    printf("-- a cursor key held: repeated PEEKs, the typematic repeat, WAIT, release\n");
    press(0x48, "keypad 8 (up) down"); ev("  peek 1", 0); ev("  peek 2", 0); ev("  peek 3", 0);
    press(0x48, "  typematic repeat"); ev("  peek", 0); ev("  taken", 1); ev("  still held, taken", 0);
    press(0xc8, "  released"); ev("  after the release", 0);
    reset();
    press(0xe0, "grey Up: E0 prefix"); press(0x48, "  48"); ev("  peek 1", 0); ev("  peek 2", 0);
    press(0xe0, "  repeat: E0"); press(0x48, "  48"); ev("  peek", 0); ev("  taken", 1);
    press(0xe0, "  release: E0"); ev("  peek", 0); press(0xc8, "  c8"); ev("  after the release", 0);
    reset();
    printf("-- keys released before they are taken\n");
    press(0x30, "B down"); ev("  peek", 0); press(0xb0, "B up"); ev("  B lost", 0);
    press(0x4b, "keypad 4 (left) down"); ev("  taken", 1); press(0x30, "B down while left is held"); ev("  peek", 0);
    press(0xb0, "B up"); ev("  B lost, left current again", 0); ev("  taken", 1); press(0xcb, "left up"); ev("  after the release", 0);
    reset();
    printf("-- WAIT with no key: the key (S) is typed at the third poll of the wait loop\n");
    polls = 0; poll_key = 0x1f; poll_at = 3; ev("S arrives while waiting", 1); poll_at = 0; press(0x9f, "S up"); ev("  after the release", 0);
    reset();

    printf("-- every index of g_kbd_code_table: the scan code pressed, PEEK (and WAIT when there is a key), released\n");
    for (k = 0; k < 89; k++) {
        deliver(k);
        t = next_event(&e, 0); c = e.code;
        if (t) { struct t_event w; next_event(&w, 1); sprintf(s, "WAIT type %d code %03x", w.type, w.code); }
        else strcpy(s, "no WAIT");
        sh = g_kbd_shift; held = g_kbd_held_count;          /* while the key is down */
        if (k) deliver(k | 0x80);                           /* (0x80 is not a release: B1064) */
        nok += c == g_kbd_code_table[k] || !t;
        t_line("index %02x table %03x: PEEK type %d code %03x %s, %s | down: shift %x held %d; sys %02x pause %d intent %d,%d space %d", k, g_kbd_code_table[k], t, c,
               !t ? "(no key)" : c == g_kbd_code_table[k] ? "= table" : "!= table", s, sh, held, g_sys_flags, g_pause_requested, g_move_intent_a, g_move_intent_b, pf_key_take_space());
        reset();
    }
    t_check("indices whose key event has the table's code (or none)", nok, 89);

    t_check("bytes the handler did not take (IRQ1)", lost, 0);
    outp(0x21, mask);
    pf_irq_uninstall();
    hw_kbc_drain();
    return t_done();
}
