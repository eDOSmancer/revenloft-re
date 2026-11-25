/* @modular CODE1 CODE2 */
/* The interrupt flag of the DOS backend (include/pf_input.h; phase 4, lane 4.V2): a main-side critical section
   against the interrupt handlers.  pf_irq_save returns the processor flags as they were and disables interrupts
   (pushfd; pop eax; cli), pf_irq_restore puts the flags back (push eax; popfd), so the interrupt flag after the pair
   is the one before it, whether interrupts were enabled or not.  Until lane 4.V2 the two were inline pragmas of the
   input queue (src/engine/input/queue.c, input_irq_off / input_irq_restore, step 3.2b); the engine now calls the
   platform for them.  An object of its own (as keyev.c): the unit tests that link the queue link it.  Made in
   phase 4: no original. */
#include "pf_input.h"
unsigned flags_save_cli(void);
#pragma aux flags_save_cli = 0x9c 0x58 0xfa value [eax];      /* pushfd; pop eax; cli */
void flags_load(unsigned);
#pragma aux flags_load = 0x50 0x9d parm [eax];                 /* push eax; popfd */

unsigned pf_irq_save(void) { return flags_save_cli(); }
void pf_irq_restore(unsigned flags) { flags_load(flags); }
