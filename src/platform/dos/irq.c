/* @modular CODE1 */
/* step 3.13: the shells deliver the tick and the key byte, the key readers poll and sync through the platform's host
   table (include/pf_host.h; the engine registers clock_on_tick, kbd_on_key, sys_poll_quit, input_drain) */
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
   Main entry points: pf_irq_install, pf_irq_uninstall, pf_ticks, pf_key_pending, pf_key_wait, pf_key_peek.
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
/* step 3.13: the shells deliver the tick and the key byte, the key readers poll and sync through the platform's host
   table (include/pf_host.h; the engine registers clock_on_tick, kbd_on_key, sys_poll_quit, input_drain) */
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
   installation and removal, and the key access functions built on the key state they maintain.  The keyboard
   handler keeps the current key (g_kbd_key, a scan code), the shift state bits, the list of held keypad keys and the
   hot keys (Alt+Q quit request, P pause request, Space as a click).  Entry points: pf_irq_install / pf_irq_uninstall,
   pf_ticks, pf_key_pending / pf_key_wait / pf_key_peek, pf_shift_state. */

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
    (*g_irq_old_timer)();
}
/* @fragment CODE2:m40700:4 */

/* Timer interrupt (IRQ0) handler, the hardware shell (step 3.2a): the tick itself (count, the registered tick hook:
   the game's clock_tick_hook) is the engine clock's clock_on_tick (src/engine/core/engtick.c), delivered through the
   host table (pf_host_tick, step 3.13); the shell chains to the previous handler on every tick. */
void __interrupt __far pf_irq_timer_handler(void)
{
    pf_host_tick();
    (*g_irq_old_timer)();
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
/* @fragment CODE1:m17f50:6 */

/* Removes the scan code `key` from the list of held keys (closing the gap), then makes the most recently
   pressed remaining key the pending key and the last cursor-pad key (0 if none is held). */
void pf_key_held_remove(int key) { int i; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { memmove((void *)&g_kbd_held_keys[i], (void *)&g_kbd_held_keys[i + 1], g_kbd_held_count - i - 1); g_kbd_held_count--; break; } if (!g_kbd_held_count) g_kbd_key = 0; else g_kbd_key = g_kbd_held_keys[g_kbd_held_count - 1] /* B098: the newest remaining held key (the original addresses it from the byte before the list) */; g_kbd_last_move_key = g_kbd_key; }
/* @fragment CODE2:m40700:6 */

/* Removes key from the list of held keypad keys (g_kbd_held_keys, g_kbd_held_count) and makes the most recently
   held key (or none) the current key.  The key count and current key are volatile: the keyboard interrupt updates
   them. */
void pf_key_held_remove(int key)
{
    int k;
    for (k = 0; k < g_kbd_held_count; k++) {
        if (g_kbd_held_keys[k] == key) {
            memmove(&g_kbd_held_keys[k], &g_kbd_held_keys[k + 1], g_kbd_held_count - k - 1);
            g_kbd_held_count--;
            break;
        }
    }
    if (g_kbd_held_count == 0) g_kbd_key = 0;
    else g_kbd_key = g_kbd_held_keys[g_kbd_held_count - 1];   /* B098: the newest remaining held key (the original addresses it from the byte before the list) */
    g_kbd_last_move_key = g_kbd_key;
}
/* @fragment CODE1:m17f50:7 */

/* Adds the scan code `key` as the most recently pressed held key (moving it to the end if it is
   already in the list) and makes it the pending key and the last cursor-pad key. */
void pf_key_held_add(int key) { int i; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { pf_key_held_remove(key); break; } g_kbd_held_keys[g_kbd_held_count] = key; g_kbd_held_count++; g_kbd_key = key; g_kbd_last_move_key = g_kbd_key; }
/* @fragment CODE2:m40700:7 */

/* Adds key to the list of held keys (moving it to the end if it is already there), makes it the current key and
   remembers it as the last move key.  (Until step 3.2b it also set the movement intent of the cursor keys; the
   callers now request it: input_post_move in src/engine/input/queue.c.) */
void pf_key_held_add(int key)
{
    int k;
    for (k = 0; k < g_kbd_held_count; k++) {
        if (g_kbd_held_keys[k] == key) {
            pf_key_held_remove(key);
            break;
        }
    }
    g_kbd_held_keys[g_kbd_held_count] = key;
    g_kbd_held_count++;
    g_kbd_key = key;
    g_kbd_last_move_key = g_kbd_key;
}
/* @fragment CODE1:m17f50:8 */

/* Returns 1 if the scan code `key` is in the list of held keys, else 0 (then applies the requests of the handler:
   input_drain, step 3.2b). */
int pf_key_is_down(int key) { int i, down = 0; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { down = 1; break; } pf_host_sync(); return down; }
/* @fragment CODE2:m40700:8 */

/* Returns 1 if the scan code key is in the held-key list, else 0, after which the handler's requests are applied.
   Note: pf_key_empty_stub, which follows, is referenced nowhere in the program; the exit of pf_key_is_down falls
   through the 4-byte alignment into it and shares its return instruction (the compiler drops a jump to an identical
   return sequence that follows). */
int pf_key_is_down(int key)
{
    int i, down = 0;
    for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { down = 1; break; }
    pf_host_sync();      /* step 3.2b: a key read applies the handler's requests (src/engine/input/queue.c) */
    return down;
}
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
/* @fragment CODE2:m40700:9 */



/* Empty function, never called. */
void pf_key_empty_stub(void)
{
}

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
/* @fragment CODE1:m17f50:10 */

/* Returns the bits of `mask` (KBD_SHIFT_* values 1 left shift, 2 right shift, 4 alt, 8 ctrl) that are
   currently set in the shift state (then applies the handler's requests: input_drain, step 3.2b). */
int pf_shift_state(int mask) { int bits = g_kbd_shift & mask; pf_host_sync(); return bits; }
/* @fragment CODE2:m40700:10 */

/* Returns the shift-state bits selected by mask (1 left shift, 2 right shift, 4 alt, 8 ctrl); then applies the
   handler's requests (input_drain, step 3.2b). */

int pf_shift_state(int mask) { int bits = g_kbd_shift & mask; pf_host_sync(); return bits; }
/* @fragment CODE1:m17f50:11 */

/* Returns the "space bar pressed" flag and clears it (the handler's requests applied first: input_drain, step 3.2b). */
int pf_key_take_space(void) { int flag; pf_host_sync(); flag = g_kbd_space_flag; g_kbd_space_flag = 0; return flag; }
/* @fragment CODE2:m40700:11 */

/* Returns the Space-key flag (Space acts like a mouse click) and clears it; the handler's requests are applied first
   (input_drain, step 3.2b). */

int pf_key_take_space(void) { int flag; pf_host_sync(); flag = g_kbd_space_flag; g_kbd_space_flag = 0; return flag; }
/* @fragment CODE1:m17f50:12 */

/* Runs the quit check (sys_poll_quit) and returns non-zero if a key is pending (then applies the handler's
   requests: input_drain, step 3.2b). */
int pf_key_pending(void) { int pending; pf_host_poll(); pending = g_kbd_key != 0; pf_host_sync(); return pending; }
/* @fragment CODE2:m40700:12 */

/* Polls the system (quit request) and returns nonzero if a key is waiting; then applies the handler's requests
   (input_drain, step 3.2b). */

int pf_key_pending(void) { int pending; pf_host_poll(); pending = g_kbd_key != 0; pf_host_sync(); return pending; }
/* @fragment CODE1:m17f50:13 */

/* Waits (running the quit check) until a key is pending, consumes it and returns its key code from
   g_kbd_code_table (ASCII, or 0x100 + code for function and cursor keys); then applies the handler's requests
   (input_drain, step 3.2b). */
int pf_key_wait(void) { int code; while (!g_kbd_key) pf_host_poll(); code = g_kbd_code_table[g_kbd_key]; g_kbd_key = 0; pf_host_sync(); return code; }
/* @fragment CODE2:m40700:13 */

/* Waits for a key and returns its code from g_kbd_code_table (ASCII for letters, digits and punctuation, 0x100 plus
   the scan code for shift, ctrl and function keys), clearing the key. */
int pf_key_wait(void)
{
    int code;
    while (g_kbd_key == 0) pf_host_poll();
    code = g_kbd_code_table[g_kbd_key];
    g_kbd_key = 0;
    pf_host_sync();      /* step 3.2b: a key read applies the handler's requests */
    return code;
}
/* @fragment CODE1:m17f50:14 */

/* Forgets all held keys (empties the list and the last cursor-pad key); then applies the handler's requests
   (input_drain, step 3.2b). */
void pf_key_clear_held(void) { g_kbd_held_count = 0; g_kbd_last_move_key = 0; pf_host_sync(); }
/* @fragment CODE2:m40700:14 */

/* Forgets all held keys and the last move key; then applies the
   handler's requests (input_drain, step 3.2b). */

void pf_key_clear_held(void) { g_kbd_held_count = 0; g_kbd_last_move_key = 0; pf_host_sync(); }
/* @fragment CODE1:m17f50:15 */

/* Makes the last cursor-pad key the pending key again and clears the space flag (the handler's requests are applied
   between the two: input_drain, step 3.2b). */
void pf_key_restore_last(void) { g_kbd_key = g_kbd_last_move_key; pf_host_sync(); g_kbd_space_flag = 0; }
/* @fragment CODE2:m40700:15 */

/* Makes the last move key the current key again and clears the Space flag (the handler's requests are applied between
   the two: input_drain, step 3.2b). */
void pf_key_restore_last(void) { g_kbd_key = g_kbd_last_move_key; pf_host_sync(); g_kbd_space_flag = 0; }
/* @fragment CODE1:m17f50:16 */

/* Runs the quit check and returns the key code of the pending key without consuming it (the code of
   key 0, none pending, is 0). */
/* @fragment CODE2:m40700:16 */

/* Polls the system and returns the code (see pf_key_wait) of the current key without consuming it; the table entry
   0 is returned when no key is down. */


/* @fragment CODE1:m17f50:17 CODE2:m40700:17 */
int pf_key_peek(void) { int code; pf_host_poll(); code = g_kbd_code_table[g_kbd_key]; pf_host_sync(); return code; }   /* then the handler's requests (step 3.2b) */
/* @fragment CODE1:m17f50:18 */

/* Divide error (INT 0) handler: restores the text mode, resets the mouse, puts the keyboard and timer
   vectors back and chains to the previous divide handler. */
#include <dos.h>
/* @fragment CODE2:m40700:18 */

/* Divide-error handler: restores text mode, resets the mouse driver, puts the keyboard and timer vectors back and
   chains to the previous divide handler. */
#include <dos.h>
/* @fragment CODE1:m17f50:19 CODE2:m40700:19 */

/* @fragment CODE1:m17f50:20 */
void __interrupt __far pf_irq_divide_handler(void)
{
    pf_host_set_mode(0xff);
    pf_mouse_reset();
    _dos_setvect(9, g_irq_old_kbd);
    _dos_setvect(8, g_irq_old_timer);
    (*g_irq_old_div)();
}
/* @fragment CODE2:m40700:20 */
void __interrupt __far pf_irq_divide_handler(void)
{
    pf_host_set_mode(0xff);
    pf_mouse_reset();
    _dos_setvect(VECTOR_KEYBOARD, g_irq_old_kbd);
    _dos_setvect(VECTOR_TIMER, g_irq_old_timer);
    (*g_irq_old_div)();
}
/* @fragment CODE1:m17f50:21 */

/* Installs the keyboard (INT 9), timer (INT 8) and divide error (INT 0) handlers once, remembering the
   previous vectors. */
#include <dos.h>


void pf_irq_install(void) { if (!g_irq_installed) { g_irq_old_kbd = _dos_getvect(9); _dos_setvect(9, pf_irq_keyboard_handler); g_irq_old_timer = _dos_getvect(8); _dos_setvect(8, pf_irq_timer_handler); g_irq_old_div = _dos_getvect(0); _dos_setvect(0, pf_irq_divide_handler); g_irq_installed = 1; } }
/* @fragment CODE2:m40700:21 */

/* Installs the keyboard, timer and divide-error interrupt handlers, saving the old vectors; does nothing if they
   are already installed. */
#include <dos.h>


void pf_irq_install(void)
{
    if (!g_irq_installed) {
        g_irq_old_kbd = _dos_getvect(VECTOR_KEYBOARD);
        _dos_setvect(VECTOR_KEYBOARD, pf_irq_keyboard_handler);
        g_irq_old_timer = _dos_getvect(VECTOR_TIMER);
        _dos_setvect(VECTOR_TIMER, pf_irq_timer_handler);
        g_irq_old_div = _dos_getvect(VECTOR_DIVIDE);
        _dos_setvect(VECTOR_DIVIDE, pf_irq_divide_handler);
        g_irq_installed = 1;
    }
}
/* @fragment CODE1:m17f50:22 */

/* Puts the previous keyboard, timer and divide error vectors back (if they were installed). */
#include <dos.h>


void pf_irq_uninstall(void) { if (g_irq_installed) { _dos_setvect(9, g_irq_old_kbd); _dos_setvect(8, g_irq_old_timer); _dos_setvect(0, g_irq_old_div); g_irq_installed = 0; } }
/* @fragment CODE2:m40700:22 */

/* Restores the saved keyboard, timer and divide-error vectors (if installed). */
#include <dos.h>


void pf_irq_uninstall(void)
{
    if (g_irq_installed) {
        _dos_setvect(VECTOR_KEYBOARD, g_irq_old_kbd);
        _dos_setvect(VECTOR_TIMER, g_irq_old_timer);
        _dos_setvect(VECTOR_DIVIDE, g_irq_old_div);
        g_irq_installed = 0;
    }
}
/* @fragment CODE1:m17f50:23 */

/* Returns non-zero if the interrupt handlers are installed. */
int pf_irq_installed(void) { return g_irq_installed; }
/* @fragment CODE2:m40700:23 */

#include <dos.h>
#include <direct.h>
#include <ctype.h>
/* Returns nonzero while the interrupt handlers are installed. */
int pf_irq_installed(void) { return g_irq_installed; }
