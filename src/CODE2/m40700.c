/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char g_kbd_held_keys[12];
/* BSS end */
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
#define SCAN_Q            0x10
#define SCAN_CTRL         0x1d
#define SCAN_LSHIFT       0x2a
#define SCAN_RSHIFT       0x36
#define SCAN_ALT          0x38
#define SCAN_SPACE        0x39
#define SCAN_F9           0x43
#define SCAN_P            0x19
#define SCAN_KEYPAD_FIRST 0x47          /* Home .. Del of the keypad: 0x47 .. 0x51 */
#define SCAN_KEYPAD_LAST  0x51
#define SCAN_HOME         0x47
#define SCAN_UP           0x48
#define SCAN_PGUP         0x49
#define SCAN_LEFT         0x4b
#define SCAN_RIGHT        0x4d
#define SCAN_DOWN         0x50
#define SHIFT_LEFT        1
#define SHIFT_RIGHT       2
#define SHIFT_ALT         4
#define SHIFT_CTRL        8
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

/* Timer interrupt (IRQ0) handler: counts the tick, runs the per-tick game routine (clock_tick_hook) and chains to
   the previous handler. */
void __interrupt __far irq_timer_handler(void)
{
    g_ticks++;
    clock_tick_hook();
    (*g_irq_old_timer)();
}

/* Sets the tick count with interrupts disabled (the library's _enable emits "sti; cld"). */
#include <i86.h>

void pf_ticks_set(int ticks) { _disable(); g_ticks = ticks; _enable(); }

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
    case SCAN_PGUP: g_move_intent_a = 1; g_move_intent_b = 1; break;
    case SCAN_LEFT: g_move_intent_a = 2; g_move_intent_b = -1; break;
    case SCAN_RIGHT: g_move_intent_a = 2; g_move_intent_b = 1; break;
    case SCAN_DOWN: g_move_intent_a = 0; g_move_intent_b = 1; break;
    }
    g_kbd_key = key;
    g_kbd_last_move_key = g_kbd_key;
}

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
        if (scan == SCAN_LSHIFT) g_kbd_shift &= ~SHIFT_LEFT;
        else if (scan == SCAN_RSHIFT) g_kbd_shift &= ~SHIFT_RIGHT;
        else if (scan == SCAN_ALT) g_kbd_shift &= ~SHIFT_ALT;
        else if (scan == SCAN_CTRL) g_kbd_shift &= ~SHIFT_CTRL;
        else if (scan >= SCAN_KEYPAD_FIRST && scan <= SCAN_KEYPAD_LAST) kbd_held_remove(scan);
        else g_kbd_key = g_kbd_last_move_key;
    } else {
        if (scan == SCAN_LSHIFT) g_kbd_shift |= SHIFT_LEFT;
        else if (scan == SCAN_RSHIFT) g_kbd_shift |= SHIFT_RIGHT;
        else if (scan == SCAN_ALT) g_kbd_shift |= SHIFT_ALT;
        else if (scan == SCAN_CTRL) g_kbd_shift |= SHIFT_CTRL;
        else {
            if (scan >= SCAN_KEYPAD_FIRST && scan <= SCAN_KEYPAD_LAST) {
                kbd_held_add(scan);
                g_kbd_last_move_key = scan;
            }
            g_kbd_key = scan;
        }
    }
    if (g_kbd_key == SCAN_Q && (g_kbd_shift & SHIFT_ALT)) {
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

/* Returns the shift-state bits selected by mask (1 left shift, 2 right shift, 4 alt, 8 ctrl). */

int pf_shift_state(int mask) { return g_kbd_shift & mask; }

/* Returns the Space-key flag (Space acts like a mouse click) and clears it. */

int kbd_take_space(void) { int flag = g_kbd_space_flag; g_kbd_space_flag = 0; return flag; }

/* STANDIN: the macro views g_kbd_key as a plain unsigned char (the declaration is volatile) in this and the next
   functions, to reproduce the original code generation. */
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
/* Polls the system (quit request) and returns nonzero if a key is waiting. */

int pf_key_pending(void) { sys_poll_quit(); return g_kbd_key != 0; }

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

#undef g_kbd_key
#define g_kbd_held_count (*(unsigned char *)&g_kbd_held_count)
/* Forgets all held keys and the last move key (STANDIN: macro view of the volatile count as above). */

void kbd_clear_held(void) { g_kbd_held_count = 0; g_kbd_last_move_key = 0; }

#undef g_kbd_held_count
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
/* Makes the last move key the current key again and clears the Space flag. */
extern unsigned char g_kbd_last_move_key; extern volatile unsigned char g_kbd_space_flag;
void kbd_restore_last_key(void) { g_kbd_key = g_kbd_last_move_key; g_kbd_space_flag = 0; }

#undef g_kbd_key
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
/* Polls the system and returns the code (see pf_key_get) of the current key without consuming it; the table entry
   0 is returned when no key is down. */


extern int g_kbd_code_table[];
int pf_key_peek(void) { sys_poll_quit(); return g_kbd_code_table[g_kbd_key]; }

#undef g_kbd_key
/* Divide-error handler: restores text mode, resets the mouse driver, puts the keyboard and timer vectors back and
   chains to the previous divide handler. */
#include <dos.h>

extern void mouse_reset(void);
void __interrupt __far irq_divide_handler(void)
{
    gfx_set_mode(0xff);
    mouse_reset();
    _dos_setvect(VECTOR_KEYBOARD, g_irq_old_kbd);
    _dos_setvect(VECTOR_TIMER, g_irq_old_timer);
    (*g_irq_old_div)();
}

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

#include <dos.h>
#include <direct.h>
#include <ctype.h>
extern unsigned char g_irq_installed; extern char g_cwd_saved[];
/* Returns nonzero while the interrupt handlers are installed. */
int irq_installed(void) { return g_irq_installed; }

volatile unsigned char g_kbd_port61 = 0;
unsigned char g_kbd_last_move_key = 0;
volatile unsigned char g_kbd_key = 0;
unsigned char g_kbd_shift = 0;
volatile unsigned char g_kbd_space_flag = 0;
unsigned char g_irq_installed = 0;
void (__interrupt __far *g_irq_old_kbd)() = 0;
void (__interrupt __far *g_irq_old_div)() = 0;
void (__interrupt __far *g_irq_old_timer)() = 0;
volatile unsigned char g_kbd_held_count = 0;
unsigned char g_kbd_pad[3] = { 0xa, 0x74, 0x79 };   /* STANDIN: filler bytes before the next object (compiler buffer contents in the original; they exist only to reproduce the data image) */
volatile int g_ticks = 0;
int g_kbd_code_table[89] = {
    0, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 8, 9,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49, 0x4f, 0x50, 0x5b, 0x5d, 0xd, 0x11d, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0x3b, 0x27, 0x60, 0x12a, 0x5c, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0x2c, 0x2e, 0x2f, 0x136, 0x2a, 0x138, 0x20, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e, 0x13f,
    0x140, 0x141, 0x142, 0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14a, 0x14b, 0x14c, 0x14d, 0x14e, 0x14f,
    0x150, 0x151, 0x152, 0x153, 0, 0x154, 0, 0x157, 0x158
};
