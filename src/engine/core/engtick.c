/* @modular CODE1 CODE2 */
/* The engine clock, tick entry (docs/REFACTOR.md 6.4, step 3.3; the module is described in engclock.c): the timer
   shell of the platform (pf_irq_timer_handler, src/platform/dos/irq.c) calls clock_on_tick once per tick, in interrupt
   context on the DOS backend; it counts the tick and runs the tick hook the application registered.  CODE.2 registers
   clock_tick_hook (deferred click, game clock) in game_init, CODE.1 its empty app_tick_hook in main, each before
   sys_init installs the timer interrupt: every tick the handler delivers finds the hook registered, as every tick
   found the hook called by name before the step.  (A separate object from engclock.c: the code that only reads the
   clock does not bring this data along.) */
extern volatile int g_ticks;

/* initialised, so that it is placed with the initialised data (_DATA) and not behind the uninitialised data of the
   interrupt module */
static void (*registered_tick_hook)(void) = 0;

/* Register the routine clock_on_tick runs after counting each tick (0: none).  The DOS backend calls clock_on_tick
   from the timer interrupt: register before the interrupt is installed. */
void clock_set_tick_hook(void (*hook)(void))
{
    registered_tick_hook = hook;
}

/* One timer tick: count it and run the registered tick hook. */
void clock_on_tick(void)
{
    g_ticks++;
    if (registered_tick_hook) registered_tick_hook();
}
