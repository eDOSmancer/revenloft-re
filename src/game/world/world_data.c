/* @modular CODE2 */
/* The state object g_world_data (include/c2state.h; lane 4.G3): the BSS of the original module m307e8 behind the
   camera (0x75614 - 0x75900) - the level header, the resource and sound bases of INIT, the type counts and the
   movement intent, members in the original order.  The file is linked directly behind src/engine/view/camera.c,
   which is linked directly behind src/game/world/wstate.c (g_world; link/modular/CODE2/order.txt), so the three lie as the original's
   one module did: the original reads across them (B200; the party position views ahead of the level header).  One
   object per file (WCC386 orders a file's BSS itself); no far pointer or double object here (WCC386 would align the
   segment to a paragraph and open a gap behind the camera). */
#include "c2state.h"

struct world_data g_world_data;
