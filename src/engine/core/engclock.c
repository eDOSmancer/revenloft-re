/* @modular CODE1 CODE2 */
/* The engine clock (docs/REFACTOR.md 6.4, step 3.3; 4.1 rule 1: the timer backend delivers ticks, the engine owns the
   clock).  One module for time as the rest of the program sees it:
     raw ticks     clock_ticks / clock_ticks_set (here): the 18.2 Hz counter, read and set through the platform's
                   pf_ticks / pf_ticks_set (the DOS backend keeps the counter g_ticks in its interrupt module; the
                   save file stores and restores it).  Since step 3.3 pf_ticks / pf_ticks_set are called only here.
     tick entry    clock_on_tick, clock_set_tick_hook (engtick.c): the platform's timer shell calls clock_on_tick per
                   tick; it counts the tick and runs the hook the application registered (CODE.2 clock_tick_hook,
                   CODE.1 its empty app_tick_hook, both before the timer interrupt is installed)
     game clock    CODE.2: clock_game_ticks, clock_set, clock_state_push / clock_state_pop and the game's tick hook
                   clock_tick_hook (src/engine/core/clock.c, src/game/clock/clock.c); CODE.1 has none
     frame mark    clock_frame_mark (src/engine/core/sys.c)
     wait          clock_wait_ticks (src/engine/core/sys.c): a busy wait on clock_ticks, ended early by input
   The functions of other files keep their fragments (the exact configuration still builds those files); engclock.c
   and engtick.c hold what step 3.3 made. */
extern void pf_ticks_set(int);
/* @modular CODE1 */
extern unsigned pf_ticks(void);
/* @modular CODE2 */
#include "c2pf.h"
/* @modular CODE1 CODE2 */
#include "fixes.h"
#if FIX_B1130 && !defined(__WATCOMC__)
/* FIX_B1130 (docs/fixes.md; native builds only): while a presentation frame is drawn between two world steps
   (src/engine/view/scene.c view_present_begin / view_present_end) the clock is held: clock_ticks returns the count it
   last read, without reading the platform's counter or draining the input ring - the frame's resource use stamps
   (res_get) see the time of the step, and the frame reads no clock (in lock step and on the tests' virtual clock a read
   is a tick: the world would see the frames).  0 always but inside such a frame. */
int g_clock_held;
static unsigned clock_last;
#endif
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): the timer handler only records the tick (src/engine/input/queue.c); the count and the tick
   hook move when the ring is drained.  A read of the clock drains first, so every loop that waits on the clock drains
   on every pass; a backend whose read delivers a tick (the SDL program in lock step) has it applied before the value
   is returned, as the handler ran before the read there.  Inside the drain (the tick hook, the mouse logic) the clock
   is read as it stands. */
extern volatile int g_ticks;            /* the raw tick count the platform keeps and clock_on_tick counts (engtick.c) */
extern void input_drain(void);
extern int input_draining(void), input_pending(void);

/* The raw tick count (18.2 Hz). */
unsigned clock_ticks(void)
{
    unsigned t;
#if FIX_B1130 && !defined(__WATCOMC__)
    if (g_clock_held) return clock_last;                /* FIX_B1130: a presentation frame is drawn (scene.c) */
#endif
    if (input_draining()) return pf_ticks();
    input_drain();
    t = pf_ticks();
    if (input_pending()) { input_drain(); t = (unsigned)g_ticks; }
#if FIX_B1130 && !defined(__WATCOMC__)
    clock_last = t;
#endif
    return t;
}

/* Set the raw tick count (the save file restores it); the ticks recorded before are counted first, then overwritten. */
void clock_ticks_set(int ticks)
{
    input_drain();
    pf_ticks_set(ticks);
}
#else

/* The raw tick count (18.2 Hz). */
unsigned clock_ticks(void)
{
#if FIX_B1130 && !defined(__WATCOMC__)
    if (g_clock_held) return clock_last;                /* FIX_B1130: a presentation frame is drawn (scene.c) */
    return clock_last = pf_ticks();
#else
    return pf_ticks();
#endif
}

/* Set the raw tick count (the save file restores it). */
void clock_ticks_set(int ticks)
{
    pf_ticks_set(ticks);
}
#endif
