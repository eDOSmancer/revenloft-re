/* @modular CODE1 CODE2 */
/* The mouse driver's side of the mouse (docs/REFACTOR.md 4.3 pf_mouse_*, 4.6 platform/dos/mouse): the words of the
   record that pf_mouse_reset returns (read through sys_init's copy of its address, g_mouse_state) and the C entry of
   the int 33h callback, which turns the driver position into screen coordinates and hands the event to the host
   table.  Moved here by lane 4.M1 from src/engine/core/sys.c and src/engine/input/mouse.c (platform code in engine
   files, docs/refactor/reclass.csv); compiled with their options (link/modular/CODE<n>/order.txt). */
/* @modular CODE1 */
#include "c1pf.h"
#include "c1pfdos.h"
#include "pf_host.h"
/* Returns nonzero if a mouse driver was found (first word of the mouse state record g_mouse_state). */
int pf_mouse_present(void) { return *P32_GET(g_mouse_state); }
/* @modular CODE2 */
#include "c2pf.h"
#include "c2pfdos.h"
#include "pf_host.h"

/* Returns nonzero if a mouse driver was found (first word of the mouse state record g_mouse_state). */
int pf_mouse_present(void) { return *P32_GET(g_mouse_state); }
/* @modular CODE1 CODE2 */

/* True when the mouse driver answered the "swift" probe (third word of the mouse state). */
int pf_mouse_is_swift(void) { return P32_GET(g_mouse_state)[2] == 1; }

/* Returns the number of mouse buttons (second word of the mouse state), 0 without a mouse. */
int pf_mouse_button_count(void) { if (*P32_GET(g_mouse_state)) return P32_GET(g_mouse_state)[1]; return 0; }
/* @modular CODE1 */
/* C entry of the INT 33h callback (step 3.2a: the driver half): called by the assembler stub pf_mouse_callback_stub
   (private stack, VGA state saved) with the event mask, the button state, y (the driver's horizontal coordinate,
   0..0x27e) and x (the driver's vertical coordinate) and the position words of the SWIFT device; passes the event on
   to mouse_on_event with the position in screen coordinates (row = x, col = y / 2), through the platform's host table
   (pf_host_mouse, step 3.13: this is the platform's half; docs/refactor/reclass.csv). */
void pf_mouse_event_callback(int event, int buttons, int y, int x, short *swift_pos)
{
    pf_host_mouse(event, buttons, x, y >> 1, swift_pos);
}
/* @modular CODE2 */
#pragma aux pf_mouse_event_callback modify exact [eax gs];
void pf_mouse_event_callback(int event_mask, int buttons, int driver_x, int driver_y, short *swift)
{
    pf_host_mouse(event_mask, buttons, driver_y, driver_x >> 1, swift);
}
