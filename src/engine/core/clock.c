/* @modular CODE2 */
#include "farproc.h"
extern unsigned char g_clock_state_stack[16];
/* @fragment CODE2:m29c80:2 */
#include "c2clock.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2pf.h"
#include "c2view.h"
#include "c2world.h"
/* Game clock, mouse driver interface and mouse cursor.  Entry points: clock_tick_hook (timer), the clock
   state stack, mouse_event_callback (called by the mouse driver), mouse_init_cursor, the cursor show/hide pair
   (cursor_show, cursor_hide, cursor_hide_at), the page flips that keep the cursor intact (gfx_page_show*,
   gfx_page_copy_region*) and mouse_poll_move_input (mouse movement as walking input).
   The cursor is a 32 x 16 pixel shape drawn directly into video memory; the pixels under it are saved per page
   (g_cursor_save_under) and put back when it is hidden.  Show and hide nest: g_mouse.on counts the shows. */
/* STANDIN: the cursor record and the mouse record are defined here as their first member's bytes followed by the
   members other modules name as scalars (g_held_item, g_mouse_col, g_mouse_buttons ...); this module reads them
   as records through the first symbol's address, which gives the same code as a record declaration. */
#define CURSOR_REC (*(struct cursor_state *)g_cursor)
#define MOUSE_REC (*(struct mouse_state *)g_mouse)
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "rescodes.h"
#define SWIFT_THRESHOLD 1000            /* axis deflection that counts as a key press */
#define MOVE_PANEL_ROW0 0x124           /* the movement panel (compass): rows 0x124..0x187, columns 0x7e..0xc3 */
#define MOVE_PANEL_ROW1 0x187
#define MOVE_PANEL_COL0 0x7e
#define MOVE_PANEL_COL1 0xc3
/* Timer interrupt hook, once per raw tick: runs a deferred click (see mouse_event_callback) once its deadline has
   passed, and counts the game clock while it is running. */
extern unsigned clock_ticks(void); extern void ui_click_push(int, int, int);
extern unsigned char g_click_defer_pending; extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_clock_running, g_game_clock;
void clock_tick_hook(void)
{
    if (g_click_defer_pending) {
        if (clock_ticks() > g_click_defer_deadline) {
            ui_click_push(g_click_defer_row, g_click_defer_col, 2);
            g_click_defer_pending = 0;
        }
    }
    if (g_clock_running) g_game_clock++;
}

/* The game clock in ticks (0x438 ticks per game hour); it only counts while the clock runs. */
int clock_game_ticks(void) { return g_game_clock; }

/* Push the clock's running flag onto a stack of 14 entries and set it to `running` (non-zero: the clock counts).
   Used to freeze the game clock during level changes and menus; ignored when the stack is full. */
void clock_state_push(int running)
{
    if (g_clock_state_depth < 14) {
        g_clock_state_stack[g_clock_state_depth] = g_clock_running;
        g_clock_state_depth++;
        g_clock_running = running;
    }
}

/* Restore the running flag saved by the last clock_state_push (nothing when the stack is empty). */
void clock_state_pop(void)
{
    if (g_clock_state_depth) g_clock_running = g_clock_state_stack[--g_clock_state_depth];
}
