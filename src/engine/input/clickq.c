/* @modular CODE2 */
/* The push of the mouse click ring (docs/REFACTOR.md 4.6, the engine's click queue), called by the mouse callback's
   logic half and the tick hook.  Moved here from src/game/world/interact.c by lane 4.M1 (engine code in a game file,
   docs/refactor/reclass.csv; ui_click_flush and ui_click_dispatch, which hands the clicks to the game's screens, stay
   there); compiled with that module's options (m307e8, link/modular/CODE2/order.txt).  It reads the game's g_ui_screen
   (a data reference, docs/REFACTOR.md 6.4 step 3.12). */
#include "codes.h"
#include "c2eng.h"
#define ring_next(index) (((index) + 1) % CLICK_RING_SIZE)
/* Queues a click (x, y, flags) while the 3D view, the inventory or the automap is on screen; dropped when the ring
   is full. */
void ui_click_push(int x, int y, int flags)
{
    if (g_ui_screen == UI_SCREEN_VIEW || g_ui_screen == UI_SCREEN_INVENTORY || g_ui_screen == UI_SCREEN_AUTOMAP) {
        if (ring_next(g_click_queue.head) != g_click_queue.tail) {
            g_click_queue.q[g_click_queue.head].x = x;
            g_click_queue.q[g_click_queue.head].y = y;
            g_click_queue.q[g_click_queue.head].flags = flags;
            g_click_queue.head = ring_next(g_click_queue.head);
        }
    }
}
