/* @modular CODE1 CODE2 */
/* The logic halves of the timer and keyboard interrupt handlers (docs/REFACTOR.md 6.4, step 3.2a).  The engine's
   entry points for the events the platform delivers are clock_on_tick, kbd_on_key (here) and mouse_on_event
   (src/engine/input/mouse.c); they take no hardware input.  On the DOS backend they still run in interrupt context
   (keyboard: interrupts disabled; mouse: on the callback's private stack, video state saved around the call), so
   the review checklist docs/refactor/isr_shared.csv applies to what they touch; a fake backend calls them directly.
   The shells in src/platform/dos/irq.c keep what needs the machine (chaining to the old timer
   handler; port 60h, the acknowledge on port 61h, interrupts off, the end-of-interrupt) and call these with the
   event.  They write the tick counter (step 3.3 moves it) and the key state the polling functions of irq.c read
   (held list, current key, last move key, shift bits); since step 3.2b the requests the game reads (quit and Esc
   bits, pause, movement intent, Space latch) are posted to the input event queue (src/engine/input/queue.c) and
   applied by its drain on the main side.
   The code is the code of the handlers before the split; the programs differ in the tick hook and in one hot key
   (kbd_hot_key below). */
#include "keys.h"
extern void kbd_held_add(int), kbd_held_remove(int);
extern void input_post_quit(void), input_post_space(void);   /* the input event queue: src/engine/input/queue.c */
/* @modular CODE1 */
extern volatile int g_ticks;
extern volatile unsigned char g_kbd_key, g_kbd_last_move_key;
extern unsigned char g_kbd_shift;
extern void app_tick_hook(void), input_post_esc(void);
#define kbd_post_move(key) ((void)0)    /* CODE.1 has no movement intent */

/* One timer tick: count it and run the application tick hook (empty in CODE.1). */
void clock_on_tick(void)
{
    g_ticks++;
    app_tick_hook();
}

/* The program's own hot key: Esc requests the Esc bit of g_sys_flags (the key stays readable). */
static void kbd_hot_key(int key)
{
    if (key == SCAN_ESC) input_post_esc();
}
/* @modular CODE2 */
extern volatile int g_ticks;
extern volatile unsigned char g_kbd_key; extern unsigned char g_kbd_last_move_key, g_kbd_shift;
extern void clock_tick_hook(void), input_post_pause(void), input_post_move(int);
#define kbd_post_move(key) input_post_move(key)    /* the movement intent of a cursor-pad key */

/* One timer tick: count it and run the game's per-tick routine (clock_tick_hook). */
void clock_on_tick(void)
{
    g_ticks++;
    clock_tick_hook();
}

/* The program's own hot key: P requests the pause screen (the key stays readable). */
static void kbd_hot_key(int key)
{
    if (key == SCAN_P) input_post_pause();
}
/* @modular CODE1 CODE2 */

/* One byte from the keyboard.  A release code (bit 7 set; 0x80 itself counts as a press) clears a shift-state bit
   (left / right shift, alt, ctrl), removes a keypad key (0x47..0x51) from the held list, or makes the last move key
   the current key again; a press sets the shift bit, or becomes the current key (keypad keys are also added to the
   held list and become the last move key; in CODE.2 they also request their movement intent).  Hot keys on the
   current key: Alt+Q requests the quit bit and drops the key, F9 is dropped, Space requests the Space latch, and the
   program's own key (kbd_hot_key).  The requests go to the input event queue. */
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
                kbd_post_move(scan);
                g_kbd_last_move_key = scan;
            }
            g_kbd_key = scan;
        }
    }
    if (g_kbd_key == SCAN_Q && (g_kbd_shift & KBD_SHIFT_ALT)) {
        input_post_quit();
        g_kbd_key = 0;
    } else if (g_kbd_key == SCAN_F9) g_kbd_key = 0;
    else if (g_kbd_key == SCAN_SPACE) input_post_space();
    else kbd_hot_key(g_kbd_key);
}
