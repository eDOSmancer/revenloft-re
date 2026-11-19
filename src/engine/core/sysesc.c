/* @modular CODE1 */
/* The application's Esc action (docs/REFACTOR.md 6.4, steps 3.12 and 3.9z): sys_poll_quit (src/engine/core/sys.c)
   calls g_sys_esc_hook(10) for an Esc request, where CODE.1 called chargen_finish_and_exit(10) by name (which does not
   return).  The pointer is the engine's; the application registers its action at start-up (sys_set_esc_hook, from
   main through chargen_register_esc, src/game/chargen/esc_hook.c), before chargen_init installs the keyboard handler.
   Unregistered, an Esc request is ignored: the hook gives the quit prompt free again (sys_poll_quit marked it busy
   before the call) and the poll goes on.  Made in phase 3: no original. */
extern unsigned char g_sys_quit_prompt_busy;
static void sys_esc_ignored(int code) { (void)code; g_sys_quit_prompt_busy = 0; }
void (*g_sys_esc_hook)(int code) = sys_esc_ignored;

/* Registers the application's Esc action. */
void sys_set_esc_hook(void (*hook)(int code)) { g_sys_esc_hook = hook; }
