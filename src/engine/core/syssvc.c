/* @modular CODE1 CODE2 */
/* The engine's memory, time and printer services for the game (docs/REFACTOR.md 6.4, step 3.14): the game calls
   these instead of the platform's checked heap (pf_mem_alloc / pf_mem_free, src/platform/dos/mem.c: it evicts resources
   through the reclaim hook of step 3.8 when memory is short), the BIOS boot tick count (the seed source of two
   rng_seed sites) and the printer status (the automap printout).
   Each function is a pass-through: it hands the platform function the caller's arguments unchanged and returns its
   result.  link/modular/callmap.txt lists every pair; gate b (tools/refactor/lediff.py --callmap) verifies from the
   linked code that each function here is exactly `jmp P` or `push` x k, `call P`, `add esp, 4k`, `ret` and counts a
   call of it as a call of P, so a game function whose only change is the call target stays equivalent.  Declared
   for the callers in include/c1svc.h / c2svc.h (or locally, with the type the game file gave the platform function);
   the prototypes here are the stack's view - every argument one dword, the result in EAX - so that the compiler
   re-pushes the argument words as they are; for that reason the file includes no header.  Compiled with -3s -ox -s.
   The raw tick count needs none: the engine clock's clock_ticks (engclock.c) is already one (`jmp pf_ticks`). */
extern void *pf_mem_alloc(int size);
extern void pf_mem_free(void *block);

void *eng_mem_alloc(int size) { return pf_mem_alloc(size); }
void eng_mem_free(void *block) { pf_mem_free(block); }
/* @modular CODE2 */
extern int pf_boot_ticks(void), pf_printer_ready(void);

int clock_boot_ticks(void) { return pf_boot_ticks(); }
int eng_printer_ready(void) { return pf_printer_ready(); }
/* @modular CODE2 */
/* lane 4.V3: the printer's stream for the automap printout (the game wrote to the C library's DOS stream stdprn
   itself); include/eng_prn.h */
#include <stdio.h>
extern FILE *pf_printer_stream(void);

FILE *eng_printer_stream(void) { return pf_printer_stream(); }
