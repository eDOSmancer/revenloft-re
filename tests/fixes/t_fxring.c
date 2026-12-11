/* Fix test (phase 6, docs/fixes.md FIX_B1123), CODE.1 / CODE.2 twins: the input ring of src/engine/input/queue.c alone.
   The recorders input_rec_tick / input_rec_key / input_rec_mouse are called as the platform's handlers call them (through
   the host table: on_tick, on_key, CODE.2's mouse_on_driver), input_drain applies the recorded events with the appliers
   set by input_set_appliers - here fakes that log what they get (T a tick, Kxx a key byte, M(mask,buttons,row,col) a
   mouse event, with the three SWIFT axis words for an axis event).  Cases: the order of the events and of the ticks
   between them; a tick into an empty ring; the moves without a button merged; wrap of the indices; overflow (63 pending,
   a key or mouse event then dropped and counted, a tick still counted on the newest entry); 65535 ticks on one entry;
   events recorded while the drain applies (the drain is not re-entered, it takes them in the same call); the hold of
   the fake backend; the requests the appliers post applied at the end of the same drain; the interrupt flag across a
   record and a drain.  Expected values written by hand (tests/expected-fix/). */
#include <stdio.h>
#include <string.h>
#include <conio.h>
#include "fixes.h"
#include "keys.h"
#include "t.h"
unsigned t_flags(void);
#pragma aux t_flags = 0x9c 0x58 value [eax];
extern void input_rec_tick(void), input_rec_key(int), input_rec_mouse(int, int, int, int, short *);
extern void input_drain(void), input_post_quit(void);
extern int input_draining(void), input_pending(void), input_drain_hold(int);
extern void input_set_appliers(void (*)(void), void (*)(int), void (*)(int, int, int, int, short *));
struct input_ring_view { volatile unsigned head, tail, dropped; };
extern struct input_ring_view g_input_ring;          /* its first three words: the indices and the drop count */
unsigned char g_sys_flags;                           /* what the queue's requests write (as t_queue.c) */
#ifdef TEST_CODE1
unsigned char g_kbd_space_flag;
#else
volatile unsigned char g_kbd_space_flag;
#include "state.h"
T_STATEDEF4 short g_move_intent_a, g_move_intent_b;
short g_pause_requested;
#endif

static char lg[600]; static long nticks, nkeys; static unsigned long crc; static int quiet, nested_key;
static void add(const char *s) { if (!quiet && strlen(lg) + strlen(s) < sizeof lg - 1) strcat(lg, s); }
static void a_tick(void) { nticks++; add(" T"); }
static void a_key(int k)
{
    char b[40];
    nkeys++; crc = t_crc_long(crc, k);
    sprintf(b, " K%02x", k); add(b);
    if (k == nested_key) {             /* inside the drain: a drain asked for returns at once; an event recorded now is taken
                                          by the same drain; a request posted is applied at its end */
        sprintf(b, "[draining=%d", input_draining()); add(b);
        input_drain(); input_rec_key(0x2c); input_post_quit();
        sprintf(b, " pending=%d]", input_pending()); add(b);
    }
}
static void a_mouse(int m, int bt, int r, int c, short *ax)
{
    char b[60];
    sprintf(b, " M(%x,%d,%d,%d", m, bt, r, c); add(b);
    if (m & 0x7000) { sprintf(b, ";%d,%d,%d", ax[0], ax[1], ax[2]); add(b); }
    add(")");
}
static void drain(const char *id)
{
    lg[0] = 0; input_drain();
    t_line("%s:%s | pending=%d dropped=%u", id, lg, input_pending(), g_input_ring.dropped);
}
static unsigned used(void) { return (g_input_ring.head + 64 - g_input_ring.tail) % 64; }

int main(void)
{
    static short sw[6] = { 0, 0, 0, -2000, 1500, 7 };
    int k; long n; unsigned before, after; unsigned long want;
    t_check("fix.B1123 switch on", FIX_B1123, 1);
    _enable();
    input_set_appliers(a_tick, a_key, a_mouse);
    drain("empty");

    printf("-- order: an entry is an event and the ticks after it\n");
    input_rec_key(0x1e); input_rec_tick(); input_rec_tick(); input_rec_key(0x9e); input_rec_mouse(2, 1, 100, 50, sw); input_rec_tick();
    t_check("entries for 3 events and 3 ticks", used(), 3);
    drain("order");
    input_rec_tick(); input_rec_tick(); t_check("ticks into an empty ring: one entry", used(), 1);
    input_rec_key(0x30); drain("ticks_first");

    printf("-- mouse: moves without a button merged, a move with a button not recorded, SWIFT axes with an axis bit only\n");
    input_rec_mouse(1, 0, 10, 10, sw); input_rec_tick(); input_rec_mouse(1, 0, 20, 21, sw); input_rec_mouse(1, 0, 30, 31, sw);
    t_check("three moves and a tick: one entry", used(), 1);
    drain("moves_merged");
    input_rec_mouse(1, 0, 10, 10, sw); input_rec_mouse(1, 4, 11, 11, sw); input_rec_mouse(1, 0, 12, 12, sw); input_rec_mouse(1, 1, 13, 13, sw);
    input_rec_mouse(4, 0, 14, 14, sw); input_rec_mouse(1, 0, 15, 15, sw);
    drain("moves_split");
    input_rec_mouse(0x1000, 0, 5, 6, sw + 3); input_rec_mouse(0x2000, 0, 5, 6, sw + 2); input_rec_mouse(8, 2, 300, 150, sw); input_rec_mouse(0x4008, 2, 7, 8, sw);
    drain("axes");

    printf("-- wrap: 40 rounds of 5 keys and a tick, drained after each round (the indices pass 64 three times)\n");
    nkeys = nticks = 0; crc = 0; quiet = 1;
    for (n = 0; n < 40; n++) { for (k = 0; k < 5; k++) input_rec_key(0x10 + (n * 5 + k) % 0x40); input_rec_tick(); input_drain(); }
    quiet = 0;
    for (n = 0, want = 0; n < 200; n++) want = t_crc_long(want, 0x10 + n % 0x40);
    t_line("wrap: keys=%ld ticks=%ld head=%u tail=%u", nkeys, nticks, g_input_ring.head, g_input_ring.tail);
    t_check("wrap: the 200 keys applied in the order recorded", crc == want, 1);

    printf("-- overflow: 64 entries, one kept free\n");
    nkeys = nticks = 0; crc = 0; quiet = 1;
    for (k = 0; k < 63; k++) input_rec_key(0x10 + k);
    t_check("63 pending", used(), 63);
    input_rec_key(0x7f); input_rec_mouse(2, 1, 1, 1, sw);
    t_check("a key and a click into the full ring: dropped", g_input_ring.dropped, 2);
    input_rec_tick(); input_rec_tick();
    t_check("two ticks into the full ring: counted on the newest entry", g_input_ring.dropped, 2);
    input_drain(); quiet = 0;
    for (k = 0, want = 0; k < 63; k++) want = t_crc_long(want, 0x10 + k);
    t_line("overflow: applied keys=%ld ticks=%ld dropped=%u pending=%d", nkeys, nticks, g_input_ring.dropped, input_pending());
    t_check("overflow: the 63 keys recorded first, in order", crc == want, 1);
    input_rec_key(0x31); drain("after_overflow");

    printf("-- 65535 ticks on one entry, the 65536th dropped\n");
    nticks = 0; quiet = 1;
    input_rec_key(0x32); for (n = 0; n < 65535L + 1; n++) input_rec_tick();
    input_drain(); quiet = 0;
    t_line("saturate: ticks applied %ld, dropped %u", nticks, g_input_ring.dropped);

    printf("-- events recorded while the drain applies\n");
    nested_key = 0x10; g_sys_flags = 0;
    input_rec_key(0x10); input_rec_key(0x11);
    drain("nested");
    t_line("nested: quit request applied at the end of the drain sys_flags=%02x draining=%d", g_sys_flags, input_draining());
    nested_key = 0;

    printf("-- the hold (the fake backend's tick hook): a drain asked for returns at once\n");
    input_rec_key(0x12);
    k = input_drain_hold(1); drain("held"); t_line("held: before=%d", k);
    k = input_drain_hold(0); drain("released"); t_line("released: before=%d", k);

    printf("-- appliers not set: the events are taken and dropped\n");
    input_set_appliers(0, 0, 0); input_rec_key(0x13); input_rec_tick(); input_rec_mouse(2, 1, 1, 1, sw);
    drain("no_appliers");
    input_set_appliers(a_tick, a_key, a_mouse);

    printf("-- the interrupt flag across a record and a drain\n");
    for (k = 0; k < 4; k++) {
        if (k & 1) _disable(); else _enable();
        before = t_flags();
        if (k & 2) input_drain(); else input_rec_key(0x14);
        after = t_flags(); _enable();
        t_line("if_%d: %s if_before=%d if_after=%d", k, k & 2 ? "drain" : "record", (before >> 9) & 1, (after >> 9) & 1);
    }
    drain("if_left");
    return t_done();
}
