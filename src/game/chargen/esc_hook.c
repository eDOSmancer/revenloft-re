/* @modular CODE1 */
/* What the engine's quit poll (sys_poll_quit, src/engine/core/sys.c) does with an Esc request in CODE.1 (docs/REFACTOR.md
   6.4 step 3.12): it calls g_sys_esc_hook(10) where it called chargen_finish_and_exit(10) by name before - character
   creation is left with exit code 10.  Registered by this definition (a static initialiser: the poll runs from the
   first key on, the unit tests run it without start-up code).  STANDIN: in the code segment, as the hooks of step
   3.8, so that the data layout does not move.  Made in phase 3: no original. */
extern void chargen_finish_and_exit(int code);
void (* __based(__segname("_CODE")) g_sys_esc_hook)(int code) = chargen_finish_and_exit;
