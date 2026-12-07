/* @modular CODE1 CODE2 */
/* backend fake: replaces src/engine/input/keyev.c */
/* The fake platform backend's key events (include/pf_input.h, lane 4.V2): the fake keyboard answers pf_input_poll
   itself (src/platform/fake/irq_c1.c / irq_c2.c, with the script's keys), so this file only takes the engine's
   adapter over the key readers (src/engine/input/keyev.c) out of the relinked program.  The configurations of tags
   phase2 and phase3 have no keyev.c: tools/refactor/relink.py links no fake for a file their tree does not have. */
#include "pf_input.h"
