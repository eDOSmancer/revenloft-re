/* @host */
/* glue.c - the machine's two hooks inside each program (lane 5.F; the direct backend, lane 5.K, compiles it with
   PF_NATIVE: the hooks of the tick counter, the key polls and the mouse polls without the mouse driver's callback).  tools/port/sdlprog.py compiles this file once per
   program with the program's own names (the names of the symbol database translated to the program's original ones,
   as every game file of the host build) and links it into that program's object set:
   - pf_mouse_callback_stub: the far callback the program hands the mouse driver (int 33h function 0Ch; the DOS
     backend's machine-code stub, src/platform/dos/mouse_cb.c): the driver's registers (machine.c) given to the host
     build's form of that stub, pf_mouse_callback_host (src/platform/host/mousecb.c: re-entry guard, VGA state saved);
   - pfsdl_ticks: every call of the tick counter pf_ticks in the program (but the DOS backend's own, irq.c) is renamed
     to it at link time, so that the machine sees each read (machine.c pfm_tick_read: lock step delivers one timer
     interrupt per read, real time lets a waiting loop give the CPU away) and the script can set the count (`tick N`). */
#include "fixes.h"
extern int pf_ticks(void);
extern void pf_ticks_set(int ticks);
#if FIX_B1123
extern void pf_host_sync(void);
#endif
extern void pf_mouse_callback_host(int ax, int bx, int cx, int dx, int si);
extern int pfm_tick_read(void), pfm_take_tick_set(int *ticks);
extern int pfm_cb_ax, pfm_cb_bx, pfm_cb_cx, pfm_cb_dx, pfm_cb_si;

#ifndef PF_NATIVE                           /* lane 5.K: the direct backend has no mouse driver to call back */
void pf_mouse_callback_stub(void)
{
    pf_mouse_callback_host(pfm_cb_ax, pfm_cb_bx, pfm_cb_cx, pfm_cb_dx, pfm_cb_si);
}
#endif

/* the scripted tests (script.c): where the program's cursor is drawn - CODE.1's g_cursor_drawn_x / _y, as the fake
   mouse of CODE.1 waits for it (src/platform/fake/mouse_c1.c); weak: CODE.2 has no such names (the query answers yes) */
extern short g_cursor_drawn_x __attribute__((weak)), g_cursor_drawn_y __attribute__((weak));
extern int (*pfm_cursor_at)(int x, int y);
static int cursor_at(int x, int y) { return !&g_cursor_drawn_x || (g_cursor_drawn_x == x && g_cursor_drawn_y == y); }

int pfsdl_ticks(void)
{
    int set;
    pfm_cursor_at = cursor_at;
    if (pfm_take_tick_set(&set)) pf_ticks_set(set);
    if (pfm_tick_read()) pf_ticks_set(pf_ticks() + 1);
#if FIX_B1123
    pf_host_sync();     /* FIX_B1123 (docs/fixes.md): the tick this read delivered was only recorded; applied before the read */
#endif
    return pf_ticks();
}

/* the key polls and the main loop's Space latch (lock step: where the script delivers keys, as the fake keyboard does;
   every call of these in the program but the backend's own and the key state machine's - src/engine/input/keyread.c,
   keyev.c, lane 5.M - is renamed to the pfsdl_ form) */
struct pf_event;
extern int pf_input_poll(struct pf_event *ev, int how), pf_key_pending(void), pf_key_peek(void), pf_key_wait(void), pf_key_take_space(void);
extern void pfm_key_point(void), pfm_key_taken(int code), pfm_frame_point(void), pfm_peek_point(void), pfm_wait_point(void);
int pfsdl_input_poll(struct pf_event *ev, int how)
{
    int r;
    if (how == 1) pfm_wait_point();                     /* lane 5.V: PF_INPUT_WAIT (script.c: a click still down is let go) */
    pfm_key_point();
    if (how == 0) pfm_peek_point();                     /* PF_INPUT_PEEK */
    r = pf_input_poll(ev, how);
    if (how == 1 && r) pfm_key_taken(*((int *)ev + 1));   /* PF_INPUT_WAIT: struct pf_event { type, code } */
    return r;
}
int pfsdl_key_pending(void) { pfm_cursor_at = cursor_at; pfm_key_point(); return pf_key_pending(); }
int pfsdl_key_peek(void) { pfm_key_point(); pfm_peek_point(); return pf_key_peek(); }
int pfsdl_key_wait(void) { int c; pfm_wait_point(); pfm_key_point(); c = pf_key_wait(); pfm_key_taken(c); return c; }
int pfsdl_key_take_space(void) { pfm_frame_point(); return pf_key_take_space(); }
/* the program's mouse status polls (lane 5.G): where the script delivers clicks, as the fake mouse does (it counts the
   program's calls of pf_mouse_read_status; the int 33h calls inside the DOS backend are not polls of the program) */
extern short *pf_mouse_read_status(void);
extern void pfm_poll_point(void);
short *pfsdl_mouse_read_status(void) { pfm_poll_point(); return pf_mouse_read_status(); }
/* lane 5.P: the mouse reset of CODE.2 in lock step.  The fake mouse of CODE.2 (src/platform/fake/mouse_c2.c), whose
   runs the lock-step tests compare with, re-seeds the generator with 1 at the first reset of a run (the start-up seed
   before it, rng_seed_from_ticks, reads the BIOS tick); the program does the same here, or every roll after sys_init
   differs (save1's LEV022.DAT: the walker's hit points).  Real time: the reset alone. */
extern short *pf_mouse_reset(void);
extern void rng_seed(unsigned seed);
extern int pfm_mode(void), pfm_program(void);
extern unsigned long pfm_program_starts(void);
short *pfsdl_mouse_reset(void)
{
    static unsigned long seeded;                 /* the run (pfm_program_starts) of the last re-seed */
    if (pfm_mode() == 1 && pfm_program() == 2 && seeded != pfm_program_starts()) { seeded = pfm_program_starts(); rng_seed(1); }   /* PFM_LOCKSTEP */
    return pf_mouse_reset();
}
