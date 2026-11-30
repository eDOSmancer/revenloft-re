/* @modular CODE2 */
#include "c2state.h"
/* The marching order of the party (docs/REFACTOR.md 6.5, lane 4.U4): the state part of party_swap_members
   (src/game/ui/inventory.c), which keeps the selection of the two members, the panel modes, the open container
   windows and the drawing.  Made in phase 4: no original, no row in the symbol database. */
#include <string.h>
#include "codes.h"
#include "records.h"
#include "world.h"
#include "c2level.h"
#include "c2svc.h"
#include "c2world.h"
#include "c2scrn.h"

/* Members `a` and `b` change places: their records (0x248 bytes each) are exchanged through a buffer of the engine
   allocator, and the owner of every missile in flight and every floor item is exchanged with them, so that thrown
   objects stay attributed to the member who threw them. */
void party_members_swap(int a, int b)
{
    struct party_member *scratch;
    int k;
    scratch = eng_mem_alloc(MEMBER_SIZE);
    memmove(scratch, &g->party[a], MEMBER_SIZE);
    memmove(&g->party[a], &g->party[b], MEMBER_SIZE);
    memmove(&g->party[b], scratch, MEMBER_SIZE);
    eng_mem_free(scratch);
    for (k = 0; k < gvr->missile_count; k++) {
        if (gw->missiles[k].owner == a) gw->missiles[k].owner = b;
        else if (gw->missiles[k].owner == b) gw->missiles[k].owner = a;
    }
    for (k = 0; k < gd->level_header.n_floor_items; k++) {
        if (g->floor_items[k].owner == a) g->floor_items[k].owner = b;
        else if (g->floor_items[k].owner == b) g->floor_items[k].owner = a;
    }
}
