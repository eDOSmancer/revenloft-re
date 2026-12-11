/* @modular CODE2 */
/* A screen wipe (engine/gfx): the transition of the game-over sequence.  Moved here from src/game/combat/combat.c by
   lane 4.M1 (engine code in a game file, docs/REFACTOR.md 6.4 "Phase 3 exit"); compiled with that module's options
   (m1c704, link/modular/CODE2/order.txt). */
#include "c2gfx.h"
#include "c2lib.h"
#include "fixes.h"
#if FIX_B1122
extern void rng_draw_seed(unsigned); extern int rng_draw_next(void);   /* FIX_B1122: the drawing generator (src/core/rng.c) */
#endif
#include "c2svc.h"
#include "c2pf.h"
extern int g_draw_page;

/* Screen transition used by the death sequence: 400 strips (9-byte records: x position, random delay, done flag) each
   wiped from the left edge to x = 320 in steps of 4 pixels, copying from the other video page after a random delay of up to
   5 steps; returns when every strip has reached the right edge. */
#define WIPE_STRIP_COUNT 400
void gfx_wipe_random_rows(void)
{
    char *strips, *strip; int k, finished;
    strips = pf_mem_alloc(3600);
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < WIPE_STRIP_COUNT; k++) {
        *(int *)(strips + k * 9) = 0;
#if FIX_B1122
        /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator */
        *(int *)(strips + k * 9 + 4) = ((unsigned)(rng_draw_next() * 15) >> 15) + 10;
#else
        *(int *)(strips + k * 9 + 4) = ((unsigned)(rng_next() * 15) >> 15) + 10;
#endif
        strips[k * 9 + 8] = 0;
    }
    finished = 0;
    do {
        k = 0; strip = strips;
        do {
            if (strip[8] == 0) {
                if (*(int *)(strip + 4) == 0) {
#if FIX_B1122
                    *(int *)(strip + 4) = (unsigned)(rng_draw_next() * 5) >> 15;
#else
                    *(int *)(strip + 4) = (unsigned)(rng_next() * 5) >> 15;
#endif
                    gfx_set_draw_page(g_draw_page);
                    gfx_rect_copy(g_draw_page ^ 1, k, *(int *)strip, k, *(int *)strip, 1, 4);
                    gfx_set_draw_page(g_draw_page ^ 1);
                    *(int *)strip += 4;
                    if (*(int *)strip >= 0x140) { finished++; strip[8] = 1; }
                } else (*(int *)(strip + 4))--;
            }
            k++; strip += 9;
        } while (k < WIPE_STRIP_COUNT);
    } while (finished != WIPE_STRIP_COUNT);
    pf_mem_free(strips);
}
