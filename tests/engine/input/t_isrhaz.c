/* Unit test, modular-only (docs/REFACTOR.md 5.8 "What stays untestable: preemption", 6.7 "Status: 6.D"; docs/fixes.md
   FIX_B1123): the multi-step accesses of the hazard table of 5.8 with the handler fired between the two halves of the
   main side's access - at a call the access makes in between (the only place a test can put it; no test makes an
   interrupt land at a chosen instruction).  "Firing the handler" is calling what the platform's interrupt shell calls,
   through the host table: pf_host_tick (the timer), pf_host_key (the keyboard byte), pf_host_mouse (the driver's
   event) - the logic halves at once in the default build (clock_on_tick, kbd_on_key, mouse_on_event, as
   sys_register_hooks registers them); with FIX_B1123 the input ring's recorders, the logic applied by the drain
   (input_drain) at the main side's next poll.  The fakes: the raw tick count pf_ticks returns g_ticks (as the DOS
   backend) and fires the events the case scripts at its n-th call; the poll hook is what sys_poll_quit does for input
   (input_drain); the screen handler of the click dispatch (automap_click) logs its click and fires the events scripted
   for it.  The same source is a test of the manifest (isrhk: today's behaviour, pinned as characterisation) and of
   tests/fixes.txt (fx_1123k: the switch on, expected values written by hand).  TWIN TEST: the current key between a
   read (pf_key_pending / pf_key_peek) and the take (pf_key_wait reads and clears it).  The mouse hazards (CODE.2):
   t_isrhm.c. */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "keys.h"
#include "pf_host.h"
#include "t.h"
/* covers: pf_key_pending pf_key_peek pf_key_wait input_drain */
extern void clock_on_tick(void), kbd_on_key(int), input_drain(void), clock_set_tick_hook(void (*)(void));
extern int pf_key_pending(void), pf_key_peek(void), pf_key_wait(void), pf_key_is_down(int);
extern volatile unsigned char g_kbd_key, g_kbd_held_count; extern unsigned char g_kbd_last_move_key, g_kbd_held_keys[];
#if FIX_B1123
extern void input_rec_tick(void), input_rec_key(int);
extern void input_set_appliers(void (*)(void), void (*)(int), void (*)(int, int, int, int, short *));
#endif

/* ---- the platform side: the tick count, the scripted firing */
volatile int g_ticks;
struct fire { char at; int n; char kind; int a, b, c, d; };   /* at: 't' n-th pf_ticks call, 'c' n-th automap_click; kind T / K / M */
static const struct fire *script; static int nscript, nticks_calls, nclicks; static char lg[300];
static void add(const char *s) { if (strlen(lg) + strlen(s) < sizeof lg - 1) strcat(lg, s); }
static void fire_at(char at, int n)
{
    int k; char b[60];
    for (k = 0; k < nscript; k++) {
        const struct fire *f = &script[k];
        if (f->at != at || f->n != n) continue;
        if (f->kind == 'T') { add(" [tick]"); pf_host_tick(); }
        else if (f->kind == 'K') { sprintf(b, " [key %02x]", f->a); add(b); pf_host_key(f->a); }
    }
}
int pf_ticks(void) { fire_at('t', ++nticks_calls); return g_ticks; }
void pf_ticks_set(int t) { g_ticks = t; }
void sys_poll_quit(void) { input_drain(); }           /* what the real one does for input (src/engine/core/sys.c) */

static void start(const struct fire *s, int n)
{
    input_drain();
    script = s; nscript = n; nticks_calls = 0; nclicks = 0; lg[0] = 0;
    g_kbd_key = 0; g_kbd_held_count = 0; g_kbd_last_move_key = 0;
}
#define START(s) start(s, sizeof s / sizeof s[0])

static void register_host(void)       /* as sys_register_hooks (src/engine/core/hostreg.c) */
{
    struct pf_host_ops h; memset(&h, 0, sizeof h);
#if FIX_B1123
    h.on_tick = input_rec_tick; h.on_key = input_rec_key;
    input_set_appliers(clock_on_tick, kbd_on_key, 0);
#else
    h.on_tick = clock_on_tick; h.on_key = kbd_on_key;
#endif
    h.poll = sys_poll_quit; h.sync = input_drain;
    pf_set_host_ops(&h);
}

/* ---- the current key: read (pending / peek), the handler, then the take (wait) */
static const struct fire key_b[] = { { 't', 99, 'K', 0 } };          /* nothing at the clock; the keys are fired below */
static void key_cases(void)
{
    int c1, c2, c3;
    printf("-- the current key between the read and the take (pf_key_wait reads and clears it)\n");
    START(key_b);
    pf_host_key(0x1e); c1 = pf_key_pending(); pf_host_key(0x30); c2 = pf_key_wait(); c3 = pf_key_peek();
    t_line("key.pending: A pressed, pending=%d, B pressed, wait=%03x, then peek=%03x key=%02x", c1, c2, c3, g_kbd_key);
    START(key_b);
    pf_host_key(0x1e); c1 = pf_key_peek(); pf_host_key(0x30); c2 = pf_key_wait(); c3 = pf_key_peek();
    t_line("key.peek: A pressed, peek=%03x, B pressed, wait=%03x, then peek=%03x key=%02x", c1, c2, c3, g_kbd_key);
    START(key_b);
    pf_host_key(0x1e); c1 = pf_key_peek(); pf_host_key(0x9e); pf_host_key(0x1f); c2 = pf_key_wait(); c3 = pf_key_peek();
    t_line("key.release: A pressed, peek=%03x, A released and S pressed, wait=%03x, then peek=%03x key=%02x", c1, c2, c3, g_kbd_key);
    START(key_b);
    pf_host_key(0x1e); pf_host_key(0x9e); c1 = pf_key_peek();
    t_line("key.before_read: A pressed and released before the read, peek=%03x key=%02x (lost in both: the release came first)", c1, g_kbd_key);
}

int main(void)
{
    register_host();
    t_line("switch FIX_B1123 = %d", FIX_B1123);
    key_cases();
    return t_done();
}
