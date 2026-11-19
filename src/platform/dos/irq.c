/* @modular CODE1 */
extern volatile unsigned char g_kbd_held_keys[24];
/* @fragment CODE1:m17f50:3 */
#include "c1app.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "c1res.h"
/* Timer and keyboard interrupts of the title / character creation program: the tick counter, the
   keyboard handler (shift state, the list of held cursor-pad keys, the last key, Alt-Q / Esc / space flags),
   the key queries of the platform layer and installation / removal of the interrupt vectors.
   Main entry points: irq_install, irq_restore, pf_ticks, pf_key_pending, pf_key_get, pf_key_peek.
   Keyboard state: g_kbd_key is the pending key (a scan code, 0 = none); g_kbd_held_keys[0..count-1] are
   the cursor-pad keys (scan codes 0x47..0x51) currently held, in the order they were pressed. */
#include "vmode.h"
#define g_vmode_rows (g_vmode.rows)
/* scan codes */
#include "keys.h"
/* bits of g_kbd_shift */
/* bits of g_sys_flags set here */

/* Returns the timer tick counter (18.2 ticks per second, incremented by irq_timer_handler). */
unsigned pf_ticks(void) { return g_ticks; }
/* @modular CODE2 */
extern unsigned char g_kbd_held_keys[12];
/* @fragment CODE2:m40700:3 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2pf.h"
#include "c2world.h"
/* Interrupt-level input and timing: the timer (IRQ0), keyboard (IRQ1) and divide-error handlers, their
   installation and removal, and the key access functions built on the key state they maintain.  The keyboard
   handler keeps the current key (g_kbd_key, a scan code), the shift state bits, the list of held keypad keys and the
   hot keys (Alt+Q quit request, P pause request, Space as a click).  Entry points: irq_install / irq_restore,
   pf_ticks, pf_key_pending / pf_key_get / pf_key_peek, pf_shift_state. */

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
int pf_ticks(void) { return g_ticks; }
/* @fragment CODE1:m17f50:4 */

/* Timer interrupt (IRQ 0) handler: counts the tick, runs the application tick hook and chains to the
   previous handler. */
void __interrupt __far irq_timer_handler(void)
{
    g_ticks++;
    app_tick_hook();
    (*g_irq_old_timer)();
}
/* @fragment CODE2:m40700:4 */

/* Timer interrupt (IRQ0) handler: counts the tick, runs the per-tick game routine (clock_tick_hook) and chains to
   the previous handler. */
void __interrupt __far irq_timer_handler(void)
{
    g_ticks++;
    clock_tick_hook();
    (*g_irq_old_timer)();
}
/* @fragment CODE1:m17f50:5 */

/* Sets the timer tick counter to `ticks` with interrupts disabled. */
extern void _disable(void), _enable(void);
void pf_ticks_set(int ticks) { _disable(); g_ticks = ticks; _enable(); }
/* @fragment CODE2:m40700:5 */

/* Sets the tick count with interrupts disabled (the library's _enable emits "sti; cld"). */
#include <i86.h>

void pf_ticks_set(int ticks) { _disable(); g_ticks = ticks; _enable(); }
/* @fragment CODE1:m17f50:6 */

/* Removes the scan code `key` from the list of held keys (closing the gap), then makes the most recently
   pressed remaining key the pending key and the last cursor-pad key (0 if none is held). */
void *memmove(void *, const void *, unsigned); extern volatile unsigned char g_kbd_held_count, g_kbd_key, g_kbd_last_move_key, g_kbd_held_keys[], g_lzss_sprite_mode[];
void kbd_held_remove(int key) { int i; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { memmove((void *)&g_kbd_held_keys[i], (void *)&g_kbd_held_keys[i + 1], g_kbd_held_count - i - 1); g_kbd_held_count--; break; } if (!g_kbd_held_count) g_kbd_key = 0; else g_kbd_key = g_lzss_sprite_mode[g_kbd_held_count]; g_kbd_last_move_key = g_kbd_key; }
/* @fragment CODE2:m40700:6 */

/* Removes key from the list of held keypad keys (g_kbd_held_keys, g_kbd_held_count) and makes the most recently
   held key (or none) the current key.  The key count and current key are volatile: the keyboard interrupt updates
   them. */
void *memmove(void *, const void *, unsigned);

extern volatile unsigned char g_kbd_key; extern unsigned char g_kbd_last_move_key, g_kbd_held_keys[12], g_lzss_sprite_mode[];
void kbd_held_remove(int key)
{
    int k;
    for (k = 0; k < g_kbd_held_count; k++) {
        if (g_kbd_held_keys[k] == key) {
            memmove(&g_kbd_held_keys[k], &g_kbd_held_keys[k + 1], g_kbd_held_count - k - 1);
            g_kbd_held_count--;
            break;
        }
    }
    /* STANDIN: g_lzss_sprite_mode is an alias of the byte just before g_kbd_held_keys, so [count] reads
       g_kbd_held_keys[count - 1], the newest remaining held key */
    if (g_kbd_held_count == 0) g_kbd_key = 0;
    else g_kbd_key = g_lzss_sprite_mode[g_kbd_held_count];
    g_kbd_last_move_key = g_kbd_key;
}
/* @fragment CODE1:m17f50:7 */

/* Adds the scan code `key` as the most recently pressed held key (moving it to the end if it is
   already in the list) and makes it the pending key and the last cursor-pad key. */
extern void kbd_held_remove(int); extern volatile unsigned char g_kbd_held_count, g_kbd_key, g_kbd_last_move_key, g_kbd_held_keys[];
void kbd_held_add(int key) { int i; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { kbd_held_remove(key); break; } g_kbd_held_keys[g_kbd_held_count] = key; g_kbd_held_count++; g_kbd_key = key; g_kbd_last_move_key = g_kbd_key; }
/* @fragment CODE2:m40700:7 */


extern volatile unsigned char g_kbd_key; extern unsigned char g_kbd_last_move_key, g_kbd_held_keys[12], g_lzss_sprite_mode[];


/* Adds key to the list of held keys (moving it to the end if it is already there), makes it the current key and
   remembers it as the last move key.  The cursor / keypad keys also set the movement intent for the main loop:
   g_move_intent_a is the kind of move (3 on Up, 0 on Down, 2 on Left and Right, 1 on Home and PgUp) and
   g_move_intent_b its sense (-1 / 1). */
void kbd_held_add(int key)
{
    int k;
    for (k = 0; k < g_kbd_held_count; k++) {
        if (g_kbd_held_keys[k] == key) {
            kbd_held_remove(key);
            break;
        }
    }
    g_kbd_held_keys[g_kbd_held_count] = key;
    g_kbd_held_count++;
    switch (key) {
    case SCAN_UP: g_move_intent_a = 3; g_move_intent_b = -1; break;
    case SCAN_HOME: g_move_intent_a = 1; g_move_intent_b = -1; break;
    case SCAN_PAGE_UP: g_move_intent_a = 1; g_move_intent_b = 1; break;
    case SCAN_LEFT: g_move_intent_a = 2; g_move_intent_b = -1; break;
    case SCAN_RIGHT: g_move_intent_a = 2; g_move_intent_b = 1; break;
    case SCAN_DOWN: g_move_intent_a = 0; g_move_intent_b = 1; break;
    }
    g_kbd_key = key;
    g_kbd_last_move_key = g_kbd_key;
}
/* @fragment CODE1:m17f50:8 */

/* Returns 1 if the scan code `key` is in the list of held keys, else 0. */
int pf_key_is_down(int key) { int i; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) return 1; return 0; }
/* @fragment CODE2:m40700:8 */

/* STANDIN: the macro views g_kbd_held_count / g_kbd_key as a plain unsigned char in these functions (the declaration is
   volatile) to reproduce the original code generation. */
#define g_kbd_held_count (*(unsigned char *)&g_kbd_held_count)
/* Returns 1 if the scan code key is in the held-key list, else 0.
   Note: kbd_empty_stub, which follows, is referenced nowhere in the program; the exit of pf_key_is_down falls
   through the 4-byte alignment into it and shares its return instruction (the compiler drops a jump to an identical
   return sequence that follows). */
extern unsigned char g_kbd_held_keys[];
int pf_key_is_down(int key)
{
    int i;
    for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) return 1;
    return 0;
}
/* @fragment CODE1:m17f50:9 */


#include <conio.h>
extern volatile unsigned char g_kbd_port61; extern unsigned char g_kbd_shift, g_kbd_space_flag, g_sys_flags;
extern void _disable(void), _enable(void);
/* Keyboard interrupt (IRQ 1) handler: reads the scan code from port 0x60 and acknowledges the keyboard
   controller (port 0x61 strobe), tracks the shift / alt / ctrl state in g_kbd_shift, keeps the list of held
   cursor-pad keys, and sets the pending key g_kbd_key. A key release (scan code > 0x80) of an ordinary key
   makes the last cursor-pad key pending again. Alt-Q sets the quit flag, Esc the Esc flag and space the
   space flag; F9 is dropped. Ends with the end-of-interrupt to the PIC (port 0x20). */
void __interrupt __far irq_keyboard_handler(void)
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
    if (scan > 0x80) {
        scan &= 0x7f;
        if (scan == SCAN_LSHIFT) g_kbd_shift &= ~KBD_SHIFT_LEFT;
        else if (scan == SCAN_RSHIFT) g_kbd_shift &= ~KBD_SHIFT_RIGHT;
        else if (scan == SCAN_ALT) g_kbd_shift &= ~KBD_SHIFT_ALT;
        else if (scan == SCAN_CTRL) g_kbd_shift &= ~KBD_SHIFT_CTRL;
        else if (scan >= SCAN_KEYPAD_FIRST && scan <= SCAN_KEYPAD_LAST) kbd_held_remove(scan);
        else g_kbd_key = g_kbd_last_move_key;
    } else {
        if (scan == SCAN_LSHIFT) g_kbd_shift |= KBD_SHIFT_LEFT;
        else if (scan == SCAN_RSHIFT) g_kbd_shift |= KBD_SHIFT_RIGHT;
        else if (scan == SCAN_ALT) g_kbd_shift |= KBD_SHIFT_ALT;
        else if (scan == SCAN_CTRL) g_kbd_shift |= KBD_SHIFT_CTRL;
        else {
            if (scan >= SCAN_KEYPAD_FIRST && scan <= SCAN_KEYPAD_LAST) {
                kbd_held_add(scan);
                g_kbd_last_move_key = scan;
            }
            g_kbd_key = scan;
        }
    }
    if (g_kbd_key == SCAN_Q && (g_kbd_shift & KBD_SHIFT_ALT)) {
        g_sys_flags |= SYS_FLAG_QUIT;
        g_kbd_key = 0;
    } else if (g_kbd_key == SCAN_F9) g_kbd_key = 0;
    else if (g_kbd_key == SCAN_ESC) g_sys_flags |= SYS_FLAG_ESC;
    else if (g_kbd_key == SCAN_SPACE) g_kbd_space_flag = 1;
    outp(0x20, 0x20);
    _enable();
}

/* Empty function (no caller needs it). */
void kbd_empty_stub(void)
{
}
/* @fragment CODE2:m40700:9 */

extern unsigned char g_kbd_held_keys[12];


/* Empty function, never called. */
void kbd_empty_stub(void)
{
}

#undef g_kbd_held_count
/* Keyboard interrupt (IRQ1) handler.  Reads the scan code from port 60h and acknowledges it on port 61h; a break
   code (bit 7 set) clears a shift-state bit (left / right shift, alt, ctrl), removes a keypad key from the held list
   or restores the last move key as the current key; a make code sets the shift bit or becomes the current key
   (keypad keys 0x47..0x51 are also added to the held list).  Hot keys: Alt+Q sets the quit-request bit of
   g_sys_flags (and the key is dropped), F9 is swallowed (key cleared), P requests the pause screen
   (g_pause_requested), Space sets g_kbd_space_flag (acts like a mouse click).  Ends with the end-of-interrupt. */
#include <conio.h>
extern volatile unsigned char g_kbd_port61; extern volatile unsigned char g_kbd_key; extern unsigned char g_kbd_last_move_key, g_kbd_shift, g_sys_flags; extern volatile unsigned char g_kbd_space_flag;
extern volatile short g_pause_requested;

void __interrupt __far irq_keyboard_handler(void)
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
    if (scan > 0x80) {
        scan &= 0x7f;
        if (scan == SCAN_LSHIFT) g_kbd_shift &= ~KBD_SHIFT_LEFT;
        else if (scan == SCAN_RSHIFT) g_kbd_shift &= ~KBD_SHIFT_RIGHT;
        else if (scan == SCAN_ALT) g_kbd_shift &= ~KBD_SHIFT_ALT;
        else if (scan == SCAN_CTRL) g_kbd_shift &= ~KBD_SHIFT_CTRL;
        else if (scan >= SCAN_KEYPAD_FIRST && scan <= SCAN_KEYPAD_LAST) kbd_held_remove(scan);
        else g_kbd_key = g_kbd_last_move_key;
    } else {
        if (scan == SCAN_LSHIFT) g_kbd_shift |= KBD_SHIFT_LEFT;
        else if (scan == SCAN_RSHIFT) g_kbd_shift |= KBD_SHIFT_RIGHT;
        else if (scan == SCAN_ALT) g_kbd_shift |= KBD_SHIFT_ALT;
        else if (scan == SCAN_CTRL) g_kbd_shift |= KBD_SHIFT_CTRL;
        else {
            if (scan >= SCAN_KEYPAD_FIRST && scan <= SCAN_KEYPAD_LAST) {
                kbd_held_add(scan);
                g_kbd_last_move_key = scan;
            }
            g_kbd_key = scan;
        }
    }
    if (g_kbd_key == SCAN_Q && (g_kbd_shift & KBD_SHIFT_ALT)) {
        g_sys_flags |= 1;
        g_kbd_key = 0;
    } else if (g_kbd_key == SCAN_F9) {
        g_kbd_key = 0;
        outp(PORT_PIC_COMMAND, PIC_EOI);
        _enable();
        return;
    } else if (g_kbd_key == SCAN_P) {
        g_pause_requested = 1;
        outp(PORT_PIC_COMMAND, PIC_EOI);
        _enable();
        return;
    } else if (g_kbd_key == SCAN_SPACE) g_kbd_space_flag = 1;
    outp(PORT_PIC_COMMAND, PIC_EOI);
    _enable();
}
/* @fragment CODE1:m17f50:10 */

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Returns the bits of `mask` (KBD_SHIFT_* values 1 left shift, 2 right shift, 4 alt, 8 ctrl) that are
   currently set in the shift state. */
int pf_shift_state(int mask) { return g_kbd_shift & mask; }
/* @fragment CODE2:m40700:10 */

/* Returns the shift-state bits selected by mask (1 left shift, 2 right shift, 4 alt, 8 ctrl). */

int pf_shift_state(int mask) { return g_kbd_shift & mask; }
/* @fragment CODE1:m17f50:11 */

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Returns the "space bar pressed" flag and clears it. */
int kbd_take_space(void) { int flag; flag = g_kbd_space_flag; g_kbd_space_flag = 0; return flag; }
/* @fragment CODE2:m40700:11 */

/* Returns the Space-key flag (Space acts like a mouse click) and clears it. */

int kbd_take_space(void) { int flag = g_kbd_space_flag; g_kbd_space_flag = 0; return flag; }
/* @fragment CODE1:m17f50:12 */

/* Runs the quit check (sys_poll_quit) and returns non-zero if a key is pending. */
int pf_key_pending(void) { sys_poll_quit(); return g_kbd_key != 0; }
/* @fragment CODE2:m40700:12 */

/* STANDIN: the macro views g_kbd_key as a plain unsigned char (the declaration is volatile) in this and the next
   functions, to reproduce the original code generation. */
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
/* Polls the system (quit request) and returns nonzero if a key is waiting. */

int pf_key_pending(void) { sys_poll_quit(); return g_kbd_key != 0; }
/* @fragment CODE1:m17f50:13 */

/* Waits (running the quit check) until a key is pending, consumes it and returns its key code from
   g_kbd_code_table (ASCII, or 0x100 + code for function and cursor keys). */
extern void sys_poll_quit(void); extern int g_kbd_code_table[];
int pf_key_get(void) { int code; while (!g_kbd_key) sys_poll_quit(); code = g_kbd_code_table[g_kbd_key]; g_kbd_key = 0; return code; }
/* @fragment CODE2:m40700:13 */

#undef g_kbd_key
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
/* Waits for a key and returns its code from g_kbd_code_table (ASCII for letters, digits and punctuation, 0x100 plus
   the scan code for shift, ctrl and function keys), clearing the key.  STANDIN: the table is addressed as an offset
   from the key byte (one base symbol, so the load stays before the clear). */

 
int pf_key_get(void)
{
    int code;
    while (g_kbd_key == 0) sys_poll_quit();
    code = ((int *)((char *)&g_kbd_key + 0x1e))[g_kbd_key];
    g_kbd_key = 0;
    return code;
}
/* @fragment CODE1:m17f50:14 */

struct SB { short size; unsigned short n; };
extern unsigned char g_kbd_space_flag; extern char g_find_record[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_blit_shaded(int, int, int, int, int);
extern int FUN_0001d280(int, int, char *);
/* Forgets all held keys (empties the list and the last cursor-pad key). */
void kbd_clear_held(void) { g_kbd_held_count = 0; g_kbd_last_move_key = 0; }
/* @fragment CODE2:m40700:14 */

#undef g_kbd_key
#define g_kbd_held_count (*(unsigned char *)&g_kbd_held_count)
/* Forgets all held keys and the last move key (STANDIN: macro view of the volatile count as above). */

void kbd_clear_held(void) { g_kbd_held_count = 0; g_kbd_last_move_key = 0; }
/* @fragment CODE1:m17f50:15 */

/* STANDIN: the tag SB is renamed by a macro here because struct SB is declared with other uses elsewhere in the file */
#define SB T13_SB
struct SB { short size; unsigned short n; };
extern unsigned char g_kbd_space_flag; extern char g_find_record[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_blit_shaded(int, int, int, int, int);
extern int FUN_0001d280(int, int, char *);
/* Makes the last cursor-pad key the pending key again and clears the space flag. */
void kbd_restore_last_key(void) { g_kbd_key = g_kbd_last_move_key; g_kbd_space_flag = 0; }
/* @fragment CODE2:m40700:15 */

#undef g_kbd_held_count
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
/* Makes the last move key the current key again and clears the Space flag. */
extern unsigned char g_kbd_last_move_key; extern volatile unsigned char g_kbd_space_flag;
void kbd_restore_last_key(void) { g_kbd_key = g_kbd_last_move_key; g_kbd_space_flag = 0; }
/* @fragment CODE1:m17f50:16 */

#undef SB
/* Runs the quit check and returns the key code of the pending key without consuming it (the code of
   key 0, none pending, is 0). */
extern void sys_poll_quit(void); extern int g_kbd_code_table[];
/* @fragment CODE2:m40700:16 */

#undef g_kbd_key
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
/* Polls the system and returns the code (see pf_key_get) of the current key without consuming it; the table entry
   0 is returned when no key is down. */


extern int g_kbd_code_table[];
/* @fragment CODE1:m17f50:17 CODE2:m40700:17 */
int pf_key_peek(void) { sys_poll_quit(); return g_kbd_code_table[g_kbd_key]; }
/* @fragment CODE1:m17f50:18 */

/* Divide error (INT 0) handler: restores the text mode, resets the mouse, puts the keyboard and timer
   vectors back and chains to the previous divide handler. */
#include <dos.h>
/* @fragment CODE2:m40700:18 */

#undef g_kbd_key
/* Divide-error handler: restores text mode, resets the mouse driver, puts the keyboard and timer vectors back and
   chains to the previous divide handler. */
#include <dos.h>
/* @fragment CODE1:m17f50:19 CODE2:m40700:19 */

extern void mouse_reset(void);
/* @fragment CODE1:m17f50:20 */
void __interrupt __far irq_divide_handler(void)
{
    gfx_set_mode(0xff);
    mouse_reset();
    _dos_setvect(9, g_irq_old_kbd);
    _dos_setvect(8, g_irq_old_timer);
    (*g_irq_old_div)();
}
/* @fragment CODE2:m40700:20 */
void __interrupt __far irq_divide_handler(void)
{
    gfx_set_mode(0xff);
    mouse_reset();
    _dos_setvect(VECTOR_KEYBOARD, g_irq_old_kbd);
    _dos_setvect(VECTOR_TIMER, g_irq_old_timer);
    (*g_irq_old_div)();
}
/* @fragment CODE1:m17f50:21 */

/* Installs the keyboard (INT 9), timer (INT 8) and divide error (INT 0) handlers once, remembering the
   previous vectors. */
#include <dos.h>
extern unsigned char g_irq_installed; extern void (__interrupt __far *g_irq_old_kbd)();


extern void __interrupt __far irq_keyboard_handler();
extern void __interrupt __far irq_timer_handler();
extern void __interrupt __far irq_divide_handler();
void irq_install(void) { if (!g_irq_installed) { g_irq_old_kbd = _dos_getvect(9); _dos_setvect(9, irq_keyboard_handler); g_irq_old_timer = _dos_getvect(8); _dos_setvect(8, irq_timer_handler); g_irq_old_div = _dos_getvect(0); _dos_setvect(0, irq_divide_handler); g_irq_installed = 1; } }
/* @fragment CODE2:m40700:21 */

/* Installs the keyboard, timer and divide-error interrupt handlers, saving the old vectors; does nothing if they
   are already installed. */
#include <dos.h>


void irq_install(void)
{
    if (!g_irq_installed) {
        g_irq_old_kbd = _dos_getvect(VECTOR_KEYBOARD);
        _dos_setvect(VECTOR_KEYBOARD, irq_keyboard_handler);
        g_irq_old_timer = _dos_getvect(VECTOR_TIMER);
        _dos_setvect(VECTOR_TIMER, irq_timer_handler);
        g_irq_old_div = _dos_getvect(VECTOR_DIVIDE);
        _dos_setvect(VECTOR_DIVIDE, irq_divide_handler);
        g_irq_installed = 1;
    }
}
/* @fragment CODE1:m17f50:22 */

/* Puts the previous keyboard, timer and divide error vectors back (if they were installed). */
#include <dos.h>
extern unsigned char g_irq_installed; extern void (__interrupt __far *g_irq_old_kbd)();


void irq_restore(void) { if (g_irq_installed) { _dos_setvect(9, g_irq_old_kbd); _dos_setvect(8, g_irq_old_timer); _dos_setvect(0, g_irq_old_div); g_irq_installed = 0; } }
/* @fragment CODE2:m40700:22 */

/* Restores the saved keyboard, timer and divide-error vectors (if installed). */
#include <dos.h>


void irq_restore(void)
{
    if (g_irq_installed) {
        _dos_setvect(VECTOR_KEYBOARD, g_irq_old_kbd);
        _dos_setvect(VECTOR_TIMER, g_irq_old_timer);
        _dos_setvect(VECTOR_DIVIDE, g_irq_old_div);
        g_irq_installed = 0;
    }
}
/* @fragment CODE1:m17f50:23 */

extern unsigned char g_irq_installed, g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
extern void FUN_0001da6c(int);
/* Returns non-zero if the interrupt handlers are installed. */
int irq_installed(void) { return g_irq_installed; }
/* @fragment CODE2:m40700:23 */

#include <dos.h>
#include <direct.h>
#include <ctype.h>
extern unsigned char g_irq_installed; extern char g_cwd_saved[];
/* Returns nonzero while the interrupt handlers are installed. */
int irq_installed(void) { return g_irq_installed; }
