/* Test-side definitions of the two large level arrays for t_lev1.c: defining them here (instead of the generated data stubs)
   keeps the stub data block below 64 KB (the generated stub object wraps public offsets beyond that). */
#include "state.h"
T_STATEDEF unsigned short g_level_map[128 * 128];
unsigned char g_automap_cells[16384];
