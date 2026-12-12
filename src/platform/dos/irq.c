/* @modular CODE1 */
/* step 3.13: the shells deliver the tick and the key byte through the platform's host table (include/pf_host.h; the
   engine registers clock_on_tick, kbd_on_key, sys_poll_quit, input_drain).  Lane 5.M: the key readers, which poll and
   sync through it, are the engine's (src/engine/input/keyread.c; the key state src/engine/input/keystate_data.c) - here
   the interrupt shells, the vectors and the tick count stay */
extern void pf_host_tick(void), pf_host_key(int), pf_host_poll(void), pf_host_sync(void), pf_host_set_mode(int);
/* @fragment CODE1:m17f50:3 */
#include "c1app.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "c1pfdos.h"
#include "c1res.h"
#include <string.h>
/* Timer and keyboard interrupts of the title / character creation program: the tick counter, the
   keyboard handler (shift state, the list of held cursor-pad keys, the last key, Alt-Q / Esc / space flags),
   the key queries of the platform layer and installation / removal of the interrupt vectors.
   Main entry points: pf_irq_install, pf_irq_uninstall, pf_ticks (the key readers: src/engine/input/keyread.c).
   Keyboard state: g_kbd_key is the pending key (a scan code, 0 = none); g_kbd_held_keys[0..count-1] are
   the cursor-pad keys (scan codes 0x47..0x51) currently held, in the order they were pressed. */
#include "vmode.h"
#define g_vmode_rows (g_vmode.rows)
/* scan codes */
#include "keys.h"
/* bits of g_kbd_shift */
/* bits of g_sys_flags set here */

/* Returns the timer tick counter (18.2 ticks per second, incremented by pf_irq_timer_handler). */
unsigned pf_ticks(void) { return g_ticks; }
/* @modular CODE2 */
/* step 3.13: the shells deliver the tick and the key byte through the platform's host table (include/pf_host.h; the
   engine registers clock_on_tick, kbd_on_key, sys_poll_quit, input_drain).  Lane 5.M: the key readers, which poll and
   sync through it, are the engine's (src/engine/input/keyread.c; the key state src/engine/input/keystate_data.c) - here
   the interrupt shells, the vectors and the tick count stay */
extern void pf_host_tick(void), pf_host_key(int), pf_host_poll(void), pf_host_sync(void), pf_host_set_mode(int);
/* @fragment CODE2:m40700:3 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2pf.h"
#include "c2pfdos.h"
#include "c2world.h"
#include "c2res.h"
#include <string.h>
/* Interrupt-level input and timing: the timer (IRQ0), keyboard (IRQ1) and divide-error handlers, their
   installation and removal (the key access functions built on the key state: src/engine/input/keyread.c).  The keyboard
   handler keeps the current key (g_kbd_key, a scan code), the shift state bits, the list of held keypad keys and the
   hot keys (Alt+Q quit request, P pause request, Space as a click).  Entry points: pf_irq_install / pf_irq_uninstall,
   pf_ticks. */

/* scan codes and shift-state bits */
#include "keys.h"
/* hardware */
#define PORT_KBD_DATA     0x60
#define PORT_KBD_CONTROL  0x61          /* bit 7 set then cleared acknowledges the key to the keyboard */
#define PORT_PIC_COMMAND  0x20
#define PIC_EOI           0x20
#define VECTOR_DIVIDE     0
#define VECTOR_TIMER      8
#define VECTOR_KEYBOARD   9

/* Returns the tick count (18.2 Hz). */
unsigned pf_ticks(void) { return g_ticks; }
/* @fragment CODE1:m17f50:4 */

/* Timer interrupt (IRQ 0) handler, the hardware shell (step 3.2a): the tick itself (count, the registered tick hook)
   is the engine clock's clock_on_tick (src/engine/core/engtick.c), delivered through the host table (pf_host_tick,
   step 3.13); the shell chains to the previous handler on every tick. */
void __interrupt __far pf_irq_timer_handler(void)
{
    pf_host_tick();
    (*P32_GET(g_irq_old_timer))();
}
/* @fragment CODE2:m40700:4 */

/* Timer interrupt (IRQ0) handler, the hardware shell (step 3.2a): the tick itself (count, the registered tick hook:
   the game's clock_tick_hook) is the engine clock's clock_on_tick (src/engine/core/engtick.c), delivered through the
   host table (pf_host_tick, step 3.13); the shell chains to the previous handler on every tick. */
void __interrupt __far pf_irq_timer_handler(void)
{
    pf_host_tick();
    (*P32_GET(g_irq_old_timer))();
}
/* @fragment CODE1:m17f50:5 */

/* Sets the timer tick counter to `ticks` with interrupts disabled.  CODE.1 calls the library's _disable / _enable
   functions (cli / sti in the C library object, as the original does): declared here, not through <i86.h>, whose
   pragmas would put cli / sti inline - kept so in phase 4 (the cli / sti bracket of pf_ticks_set and the keyboard
   handler, docs/refactor/phase4-rules.md section 5). */
extern void _disable(void), _enable(void);
void pf_ticks_set(int ticks) { _disable(); g_ticks = ticks; _enable(); }
/* @fragment CODE2:m40700:5 */

/* Sets the tick count with interrupts disabled (the library's _enable emits "sti; cld"). */
#include <i86.h>

void pf_ticks_set(int ticks) { _disable(); g_ticks = ticks; _enable(); }
/* @fragment CODE1:m17f50:9 */


#include <conio.h>
/* Keyboard interrupt (IRQ 1) handler, the hardware shell (step 3.2a): reads the scan code from port 0x60 and
   acknowledges the keyboard controller (port 0x61 strobe), then, with interrupts disabled, hands the byte through the
   host table (pf_host_key, step 3.13) to kbd_on_key (src/engine/input/hwevent.c: shift state, held cursor-pad keys, pending key, Alt-Q / Esc / space
   flags, F9 dropped). Ends with the end-of-interrupt to the PIC (port 0x20). */
void __interrupt __far pf_irq_keyboard_handler(void)
{
    int scan;
    scan = inp(0x60);
    g_kbd_port61 = inp(0x61);
    if (g_kbd_port61 == 0x80) {
        g_kbd_port61 = inp(0x61);
        g_kbd_port61 |= 0x80;
    }
    outp(0x61, g_kbd_port61 | 0x80);
    outp(0x61, g_kbd_port61);
    _disable();
    pf_host_key(scan);
    outp(0x20, 0x20);
    _enable();
}

/* Empty function (no caller needs it). */
void pf_key_empty_stub(void)
{
}
/* @fragment CODE2:m40700:10 */
/* Keyboard interrupt (IRQ1) handler, the hardware shell (step 3.2a).  Reads the scan code from port 60h and
   acknowledges it on port 61h, then, with interrupts disabled, hands it through the host table (pf_host_key, step
   3.13) to kbd_on_key (src/engine/input/hwevent.c:
   shift state, held keypad keys, current key, the hot keys Alt+Q, F9, P, Space).  Ends with the end-of-interrupt. */
#include <conio.h>

void __interrupt __far pf_irq_keyboard_handler(void)
{
    int scan;
    scan = inp(PORT_KBD_DATA);
    g_kbd_port61 = inp(PORT_KBD_CONTROL);
    if (g_kbd_port61 == 0x80) {
        g_kbd_port61 = inp(PORT_KBD_CONTROL);
        g_kbd_port61 |= 0x80;
    }
    outp(PORT_KBD_CONTROL, g_kbd_port61 | 0x80);
    outp(PORT_KBD_CONTROL, g_kbd_port61);
    _disable();
    pf_host_key(scan);
    outp(PORT_PIC_COMMAND, PIC_EOI);
    _enable();
}
/* @fragment CODE1:m17f50:18 */

/* Divide error (INT 0) handler: restores the text mode, resets the mouse, puts the keyboard and timer
   vectors back and chains to the previous divide handler. */
#include <dos.h>
/* @fragment CODE2:m40700:19 */

/* Divide-error handler: restores text mode, resets the mouse driver, puts the keyboard and timer vectors back and
   chains to the previous divide handler. */
#include <dos.h>
/* @fragment CODE1:m17f50:19 CODE2:m40700:20 */

/* @fragment CODE1:m17f50:20 */
void __interrupt __far pf_irq_divide_handler(void)
{
    pf_host_set_mode(0xff);
    pf_mouse_reset();
    _dos_setvect(9, P32_GET(g_irq_old_kbd));
    _dos_setvect(8, P32_GET(g_irq_old_timer));
    (*P32_GET(g_irq_old_div))();
}
/* @fragment CODE2:m40700:21 */
void __interrupt __far pf_irq_divide_handler(void)
{
    pf_host_set_mode(0xff);
    pf_mouse_reset();
    _dos_setvect(VECTOR_KEYBOARD, P32_GET(g_irq_old_kbd));
    _dos_setvect(VECTOR_TIMER, P32_GET(g_irq_old_timer));
    (*P32_GET(g_irq_old_div))();
}
/* @fragment CODE1:m17f50:21 */

/* Installs the keyboard (INT 9), timer (INT 8) and divide error (INT 0) handlers once, remembering the
   previous vectors. */
#include <dos.h>


void pf_irq_install(void) { if (!g_irq_installed) { P32_SET(g_irq_old_kbd, _dos_getvect(9)); _dos_setvect(9, pf_irq_keyboard_handler); P32_SET(g_irq_old_timer, _dos_getvect(8)); _dos_setvect(8, pf_irq_timer_handler); P32_SET(g_irq_old_div, _dos_getvect(0)); _dos_setvect(0, pf_irq_divide_handler); g_irq_installed = 1; } }
/* @fragment CODE2:m40700:22 */

/* Installs the keyboard, timer and divide-error interrupt handlers, saving the old vectors; does nothing if they
   are already installed. */
#include <dos.h>


void pf_irq_install(void)
{
    if (!g_irq_installed) {
        P32_SET(g_irq_old_kbd, _dos_getvect(VECTOR_KEYBOARD));
        _dos_setvect(VECTOR_KEYBOARD, pf_irq_keyboard_handler);
        P32_SET(g_irq_old_timer, _dos_getvect(VECTOR_TIMER));
        _dos_setvect(VECTOR_TIMER, pf_irq_timer_handler);
        P32_SET(g_irq_old_div, _dos_getvect(VECTOR_DIVIDE));
        _dos_setvect(VECTOR_DIVIDE, pf_irq_divide_handler);
        g_irq_installed = 1;
    }
}
/* @fragment CODE1:m17f50:22 */

/* Puts the previous keyboard, timer and divide error vectors back (if they were installed). */
#include <dos.h>


void pf_irq_uninstall(void) { if (g_irq_installed) { _dos_setvect(9, P32_GET(g_irq_old_kbd)); _dos_setvect(8, P32_GET(g_irq_old_timer)); _dos_setvect(0, P32_GET(g_irq_old_div)); g_irq_installed = 0; } }
/* @fragment CODE2:m40700:23 */

/* Restores the saved keyboard, timer and divide-error vectors (if installed). */
#include <dos.h>


void pf_irq_uninstall(void)
{
    if (g_irq_installed) {
        _dos_setvect(VECTOR_KEYBOARD, P32_GET(g_irq_old_kbd));
        _dos_setvect(VECTOR_TIMER, P32_GET(g_irq_old_timer));
        _dos_setvect(VECTOR_DIVIDE, P32_GET(g_irq_old_div));
        g_irq_installed = 0;
    }
}
/* @fragment CODE1:m17f50:23 */

/* Returns non-zero if the interrupt handlers are installed. */
int pf_irq_installed(void) { return g_irq_installed; }
/* @fragment CODE2:m40700:24 */

#include <dos.h>
#include <direct.h>
#include <ctype.h>
/* Returns nonzero while the interrupt handlers are installed. */
int pf_irq_installed(void) { return g_irq_installed; }

#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131 (docs/fixes.md "B1131"; lane 6.H): include/pf_pad.h's reader - the DOS backend has no game pad (compiled
   natively: the SDL machine build and the host build; the DOS programs have no such code) */
struct pf_pad;
int (*pf_pad_read)(struct pf_pad *pad) = 0;
struct pf_overlay_item;                 /* lane 6.J: include/pf_overlay.h - no overlay either */
void (*pf_overlay_set)(const struct pf_overlay_item *items, int n) = 0;
void (*pf_overlay_image)(int slot, int w, int h, int key, const unsigned char *pixels) = 0;   /* lane 6.K */
#endif
