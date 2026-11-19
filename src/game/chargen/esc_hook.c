/* @modular CODE1 */
/* What the engine's quit poll (sys_poll_quit, src/engine/core/sys.c) does with an Esc request in CODE.1 (docs/REFACTOR.md
   6.4 step 3.12): it calls g_sys_esc_hook(10) where it called chargen_finish_and_exit(10) by name before - character
   creation is left with exit code 10.  The pointer is the engine's (src/engine/core/sysesc.c); main registers this
   action before chargen_init (chargen_register_esc; step 3.9z - in 3.12 the pointer was defined here, a stand-in in
   the code segment).  Made in phase 3: no original. */
extern void chargen_finish_and_exit(int code);
extern void sys_set_esc_hook(void (*)(int));
void chargen_register_esc(void) { sys_set_esc_hook(chargen_finish_and_exit); }
