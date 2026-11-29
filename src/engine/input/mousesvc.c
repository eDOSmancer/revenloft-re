/* @modular CODE2 */
/* The engine's mouse service for the game of CODE.2 (docs/REFACTOR.md 6.4, step 3.14): the driver's status record
   (src/platform/dos/mouse.c) and the motion counters (services.c) for the mouse look of mouse_poll_move_input.
   Each function is a pass-through: it hands the platform function the caller's arguments unchanged and returns its
   result.  link/modular/callmap.txt lists every pair; gate b (tools/refactor/lediff.py --callmap) verifies from the
   linked code that each function here is exactly `jmp P` or `push` x k, `call P`, `add esp, 4k`, `ret` and counts a
   call of it as a call of P, so a game function whose only change is the call target stays equivalent.  Declared
   for the callers in include/c1svc.h / c2svc.h (or locally, with the type the game file gave the platform function);
   the prototypes here are the stack's view - every argument one dword, the result in EAX - so that the compiler
   re-pushes the argument words as they are; for that reason the file includes no header.  Compiled with -3s -ox -s.
   (Split from inputsvc.c: see there.) */
extern void *pf_mouse_read_status(void);
extern void pf_mouse_get_motion(void *drow, void *dcol);

void *eng_mouse_read_status(void) { return pf_mouse_read_status(); }   /* the driver's button / position record */
void eng_mouse_get_motion(void *drow, void *dcol) { pf_mouse_get_motion(drow, dcol); }   /* motion since the last read */
