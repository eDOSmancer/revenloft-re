/* Input codes of both programs: the keyboard handler (m17f50 / m40700) and its callers.  Values only: no
   declarations, so any module can include it (docs/refactor/perfile, task 1.4). */
#ifndef _KEYS_H
#define _KEYS_H

/* character codes returned by pf_key_wait / pf_key_peek */
#define KEY_BACKSPACE            8
#define KEY_ENTER                0x0d
#define KEY_ESCAPE               0x1b

/* scan codes (set 1, make codes) seen by the keyboard interrupt handler */
#define SCAN_ESC                 1
#define SCAN_Q                   0x10   /* Alt-Q quits */
#define SCAN_P                   0x19
#define SCAN_CTRL                0x1d
#define SCAN_LSHIFT              0x2a
#define SCAN_RSHIFT              0x36
#define SCAN_ALT                 0x38
#define SCAN_SPACE               0x39
#define SCAN_F9                  0x43   /* ignored: never becomes a pending key */
#define SCAN_HOME                0x47   /* keypad 7 */
#define SCAN_UP                  0x48   /* keypad 8 */
#define SCAN_PAGE_UP             0x49   /* keypad 9 */
#define SCAN_LEFT                0x4b   /* keypad 4 */
#define SCAN_RIGHT               0x4d   /* keypad 6 */
#define SCAN_END                 0x4f   /* keypad 1 */
#define SCAN_DOWN                0x50   /* keypad 2 */
#define SCAN_PAGE_DOWN           0x51   /* keypad 3 */
#define SCAN_KEYPAD_FIRST        0x47   /* the cursor keypad block 0x47 .. 0x51 */
#define SCAN_KEYPAD_LAST         0x51

/* g_kbd_shift: shift keys held */
#define KBD_SHIFT_LEFT           1
#define KBD_SHIFT_RIGHT          2
#define KBD_SHIFT_ALT            4
#define KBD_SHIFT_CTRL           8

/* g_sys_flags */
#define SYS_FLAG_QUIT            1      /* quit requested (Alt-Q) */
#define SYS_FLAG_ESC             2      /* Esc pressed */
#define SYS_QUIT_DISABLED        0x80   /* the quit key is ignored */

/* clock_wait_ticks flags: what ends the wait */
#define WAIT_KEY                 1      /* flags of clock_wait_ticks */
#define WAIT_MOUSE               2
#define WAIT_RETURN              4      /* return at once (cleared before the loop: never effective) */

/* mouse button bits (click events, g_mouse.buttons) */
#define CLICK_LEFT               1
#define CLICK_RIGHT              2

#endif
