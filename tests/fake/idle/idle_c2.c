/* Idle hook for the relinked CODE.2 program (docs/REFACTOR.md, sections 5.6 and 9), an extra fake file of the integration tests that need it (ring1).
   sys_poll_quit calls the game's idle hook (g_sys_idle_hook, set by sys_set_idle_hook); every loop of the game that polls nothing else but the quit key and waits
   on the click ring filled by the mouse driver's interrupt (the automap screen: ui_click_dispatch) reaches the mouse fake through it, so the script's clicks are
   delivered there as the driver's callback would deliver them while the loop spins.  The hook also advances the virtual clock by one tick per poll (the `wait`
   events between clicks end) and counts polls without script progress (fk_stall: a stuck script ends the run).
   The script installs it with the commands
       set g_sys_idle_hook 4 fk_idle_fn/4        (the 4 bytes at fk_idle_fn are the hook's address)
       set g_sys_idle_hook 4 0                   (removes it)
   A click event is held for 8 polls: leave `wait` events between clicks. */
#include "script.h"
extern short *pf_mouse_read_status(void); extern int pf_ticks(void);
static void idle_hook(void) { pf_mouse_read_status(); pf_ticks(); fk_stall(); }
void (*fk_idle_fn)(void) = idle_hook;
