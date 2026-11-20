/* @modular CODE1 CODE2 */
/* The engine's input service for the game (docs/REFACTOR.md 6.4, step 3.14; 4.1 rule 2: input reaches the game as
   engine input).  The game calls these instead of the platform's key and mouse readers (src/platform/dos/irq.c,
   mouse.c, services.c; the fakes of src/platform/fake in the integration runs).
   Each function is a pass-through: it hands the platform function the caller's arguments unchanged and returns its
   result.  link/modular/callmap.txt lists every pair; gate b (tools/refactor/lediff.py --callmap) verifies from the
   linked code that each function here is exactly `jmp P` or `push` x k, `call P`, `add esp, 4k`, `ret` and counts a
   call of it as a call of P, so a game function whose only change is the call target stays equivalent.  Declared
   for the callers in include/c1svc.h / c2svc.h (or locally, with the type the game file gave the platform function);
   the prototypes here are the stack's view - every argument one dword, the result in EAX - so that the compiler
   re-pushes the argument words as they are; for that reason the file includes no header.  Compiled with -3s -ox -s.
   Phase 4: the key reads and peeks become engine input events (docs/REFACTOR.md 4.4 eng_next_event). */
extern int pf_key_peek(void), pf_key_get(void);

int eng_key_peek(void) { return pf_key_peek(); }      /* the code of the key waiting, 0 if none; it stays waiting */
int eng_key_get(void) { return pf_key_get(); }        /* waits for a key and takes it */
/* @modular CODE2 */
extern void *mouse_read_status(void);
extern void pf_mouse_get_motion(void *drow, void *dcol);

void *eng_mouse_read_status(void) { return mouse_read_status(); }   /* the driver's button / position record */
void eng_mouse_get_motion(void *drow, void *dcol) { pf_mouse_get_motion(drow, dcol); }   /* motion since the last read */
