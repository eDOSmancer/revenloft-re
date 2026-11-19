/* @modular CODE1 CODE2 */
/* The logic halves of the timer and keyboard interrupt handlers (docs/REFACTOR.md 6.4, step 3.2a).  The engine's
   entry points for the events the platform delivers are clock_on_tick, kbd_on_key (here) and mouse_on_event
   (src/engine/input/mouse.c); they take no hardware input.  On the DOS backend they still run in interrupt context
   (keyboard: interrupts disabled; mouse: on the callback's private stack, video state saved around the call), so
   the review checklist docs/refactor/isr_shared.csv applies to what they touch; a fake backend calls them directly.
   The shells in src/platform/dos/irq.c keep what needs the machine (chaining to the old timer
   handler; port 60h, the acknowledge on port 61h, interrupts off, the end-of-interrupt) and call these with the
   event.  The state they write is today's: the tick counter and the key state of irq.c (steps 3.2b / 3.3 move it).
   The code is the code of the handlers before the split; the programs differ in the tick hook and in one hot key
   (kbd_hot_key below). */
#include "keys.h"
extern void kbd_held_add(int), kbd_held_remove(int);
/* @modular CODE1 */
extern volatile int g_ticks;
extern volatile unsigned char g_kbd_key, g_kbd_last_move_key;
extern unsigned char g_kbd_shift, g_kbd_space_flag, g_sys_flags;
extern void app_tick_hook(void);

/* One timer tick: count it and run the application tick hook (empty in CODE.1). */
void clock_on_tick(void)
{
    g_ticks++;
    app_tick_hook();
}

/* The program's own hot key: Esc sets the Esc bit of g_sys_flags (the key stays readable). */
static void kbd_hot_key(int key)
{
    if (key == SCAN_ESC) g_sys_flags |= SYS_FLAG_ESC;
}
/* @modular CODE2 */
extern volatile int g_ticks;
extern volatile unsigned char g_kbd_key; extern unsigned char g_kbd_last_move_key, g_kbd_shift, g_sys_flags;
extern volatile unsigned char g_kbd_space_flag;
extern volatile short g_pause_requested;
extern void clock_tick_hook(void);

/* One timer tick: count it and run the game's per-tick routine (clock_tick_hook). */
void clock_on_tick(void)
{
    g_ticks++;
    clock_tick_hook();
}

/* The program's own hot key: P requests the pause screen (the key stays readable). */
static void kbd_hot_key(int key)
{
    if (key == SCAN_P) g_pause_requested = 1;
}
/* @modular CODE1 CODE2 */

/* One byte from the keyboard.  A release code (bit 7 set; 0x80 itself counts as a press) clears a shift-state bit
   (left / right shift, alt, ctrl), removes a keypad key (0x47..0x51) from the held list, or makes the last move key
   the current key again; a press sets the shift bit, or becomes the current key (keypad keys are also added to the
   held list and become the last move key).  Hot keys on the current key: Alt+Q sets the quit-request bit and drops
   the key, F9 is dropped, Space sets the Space latch, and the program's own key (kbd_hot_key). */
void kbd_on_key(int scan)
{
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
    else if (g_kbd_key == SCAN_SPACE) g_kbd_space_flag = 1;
    else kbd_hot_key(g_kbd_key);
}
