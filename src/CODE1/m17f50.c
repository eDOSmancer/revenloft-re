/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
volatile unsigned char g_kbd_held_keys[24];
/* BSS end */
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
#define SC_ESC 1
#define SC_Q 0x10
#define SC_CTRL 0x1d
#define SC_LSHIFT 0x2a
#define SC_RSHIFT 0x36
#define SC_ALT 0x38
#define SC_SPACE 0x39
#define SC_F9 0x43 /* ignored: never becomes a pending key */
#define SC_PAD_FIRST 0x47 /* cursor pad: home .. page down */
#define SC_PAD_LAST 0x51
/* bits of g_kbd_shift */
#define KBD_SHIFT_LEFT 1
#define KBD_SHIFT_RIGHT 2
#define KBD_SHIFT_ALT 4
#define KBD_SHIFT_CTRL 8
/* bits of g_sys_flags set here */
#define SYS_FLAG_QUIT 1 /* Alt-Q */
#define SYS_FLAG_ESC 2 /* Esc pressed */

/* Returns the timer tick counter (18.2 ticks per second, incremented by irq_timer_handler). */
unsigned pf_ticks(void) { return g_ticks; }

/* Timer interrupt (IRQ 0) handler: counts the tick, runs the application tick hook and chains to the
   previous handler. */
void __interrupt __far irq_timer_handler(void)
{
    g_ticks++;
    app_tick_hook();
    (*g_irq_old_timer)();
}

/* Sets the timer tick counter to `ticks` with interrupts disabled. */
extern void _disable(void), _enable(void);
void pf_ticks_set(int ticks) { _disable(); g_ticks = ticks; _enable(); }

/* Removes the scan code `key` from the list of held keys (closing the gap), then makes the most recently
   pressed remaining key the pending key and the last cursor-pad key (0 if none is held). */
void *memmove(void *, const void *, unsigned); extern volatile unsigned char g_kbd_held_count, g_kbd_key, g_kbd_last_move_key, g_kbd_held_keys[], g_lzss_sprite_mode[];
void kbd_held_remove(int key) { int i; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { memmove((void *)&g_kbd_held_keys[i], (void *)&g_kbd_held_keys[i + 1], g_kbd_held_count - i - 1); g_kbd_held_count--; break; } if (!g_kbd_held_count) g_kbd_key = 0; else g_kbd_key = g_lzss_sprite_mode[g_kbd_held_count]; g_kbd_last_move_key = g_kbd_key; }

/* Adds the scan code `key` as the most recently pressed held key (moving it to the end if it is
   already in the list) and makes it the pending key and the last cursor-pad key. */
extern void kbd_held_remove(int); extern volatile unsigned char g_kbd_held_count, g_kbd_key, g_kbd_last_move_key, g_kbd_held_keys[];
void kbd_held_add(int key) { int i; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { kbd_held_remove(key); break; } g_kbd_held_keys[g_kbd_held_count] = key; g_kbd_held_count++; g_kbd_key = key; g_kbd_last_move_key = g_kbd_key; }

/* Returns 1 if the scan code `key` is in the list of held keys, else 0. */
int pf_key_is_down(int key) { int i; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) return 1; return 0; }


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
        if (scan == SC_LSHIFT) g_kbd_shift &= ~KBD_SHIFT_LEFT;
        else if (scan == SC_RSHIFT) g_kbd_shift &= ~KBD_SHIFT_RIGHT;
        else if (scan == SC_ALT) g_kbd_shift &= ~KBD_SHIFT_ALT;
        else if (scan == SC_CTRL) g_kbd_shift &= ~KBD_SHIFT_CTRL;
        else if (scan >= SC_PAD_FIRST && scan <= SC_PAD_LAST) kbd_held_remove(scan);
        else g_kbd_key = g_kbd_last_move_key;
    } else {
        if (scan == SC_LSHIFT) g_kbd_shift |= KBD_SHIFT_LEFT;
        else if (scan == SC_RSHIFT) g_kbd_shift |= KBD_SHIFT_RIGHT;
        else if (scan == SC_ALT) g_kbd_shift |= KBD_SHIFT_ALT;
        else if (scan == SC_CTRL) g_kbd_shift |= KBD_SHIFT_CTRL;
        else {
            if (scan >= SC_PAD_FIRST && scan <= SC_PAD_LAST) {
                kbd_held_add(scan);
                g_kbd_last_move_key = scan;
            }
            g_kbd_key = scan;
        }
    }
    if (g_kbd_key == SC_Q && (g_kbd_shift & KBD_SHIFT_ALT)) {
        g_sys_flags |= SYS_FLAG_QUIT;
        g_kbd_key = 0;
    } else if (g_kbd_key == SC_F9) g_kbd_key = 0;
    else if (g_kbd_key == SC_ESC) g_sys_flags |= SYS_FLAG_ESC;
    else if (g_kbd_key == SC_SPACE) g_kbd_space_flag = 1;
    outp(0x20, 0x20);
    _enable();
}

/* Empty function (no caller needs it). */
void kbd_empty_stub(void)
{
}

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Returns the bits of `mask` (KBD_SHIFT_* values 1 left shift, 2 right shift, 4 alt, 8 ctrl) that are
   currently set in the shift state. */
int pf_shift_state(int mask) { return g_kbd_shift & mask; }

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Returns the "space bar pressed" flag and clears it. */
int kbd_take_space(void) { int flag; flag = g_kbd_space_flag; g_kbd_space_flag = 0; return flag; }

/* Runs the quit check (sys_poll_quit) and returns non-zero if a key is pending. */
int pf_key_pending(void) { sys_poll_quit(); return g_kbd_key != 0; }

/* Waits (running the quit check) until a key is pending, consumes it and returns its key code from
   g_kbd_code_table (ASCII, or 0x100 + code for function and cursor keys). */
extern void sys_poll_quit(void); extern int g_kbd_code_table[];
int pf_key_get(void) { int code; while (!g_kbd_key) sys_poll_quit(); code = g_kbd_code_table[g_kbd_key]; g_kbd_key = 0; return code; }

struct SB { short size; unsigned short n; };
extern unsigned char g_kbd_space_flag; extern char g_find_record[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_blit_shaded(int, int, int, int, int);
extern int FUN_0001d280(int, int, char *);
/* Forgets all held keys (empties the list and the last cursor-pad key). */
void kbd_clear_held(void) { g_kbd_held_count = 0; g_kbd_last_move_key = 0; }

/* STANDIN: the tag SB is renamed by a macro here because struct SB is declared with other uses elsewhere in the file */
#define SB T13_SB
struct SB { short size; unsigned short n; };
extern unsigned char g_kbd_space_flag; extern char g_find_record[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_blit_shaded(int, int, int, int, int);
extern int FUN_0001d280(int, int, char *);
/* Makes the last cursor-pad key the pending key again and clears the space flag. */
void kbd_restore_last_key(void) { g_kbd_key = g_kbd_last_move_key; g_kbd_space_flag = 0; }

#undef SB
/* Runs the quit check and returns the key code of the pending key without consuming it (the code of
   key 0, none pending, is 0). */
extern void sys_poll_quit(void); extern int g_kbd_code_table[];
int pf_key_peek(void) { sys_poll_quit(); return g_kbd_code_table[g_kbd_key]; }

/* Divide error (INT 0) handler: restores the text mode, resets the mouse, puts the keyboard and timer
   vectors back and chains to the previous divide handler. */
#include <dos.h>

extern void mouse_reset(void);
void __interrupt __far irq_divide_handler(void)
{
    gfx_set_mode(0xff);
    mouse_reset();
    _dos_setvect(9, g_irq_old_kbd);
    _dos_setvect(8, g_irq_old_timer);
    (*g_irq_old_div)();
}

/* Installs the keyboard (INT 9), timer (INT 8) and divide error (INT 0) handlers once, remembering the
   previous vectors. */
#include <dos.h>
extern unsigned char g_irq_installed; extern void (__interrupt __far *g_irq_old_kbd)();


extern void __interrupt __far irq_keyboard_handler();
extern void __interrupt __far irq_timer_handler();
extern void __interrupt __far irq_divide_handler();
void irq_install(void) { if (!g_irq_installed) { g_irq_old_kbd = _dos_getvect(9); _dos_setvect(9, irq_keyboard_handler); g_irq_old_timer = _dos_getvect(8); _dos_setvect(8, irq_timer_handler); g_irq_old_div = _dos_getvect(0); _dos_setvect(0, irq_divide_handler); g_irq_installed = 1; } }

/* Puts the previous keyboard, timer and divide error vectors back (if they were installed). */
#include <dos.h>
extern unsigned char g_irq_installed; extern void (__interrupt __far *g_irq_old_kbd)();


void irq_restore(void) { if (g_irq_installed) { _dos_setvect(9, g_irq_old_kbd); _dos_setvect(8, g_irq_old_timer); _dos_setvect(0, g_irq_old_div); g_irq_installed = 0; } }

extern unsigned char g_irq_installed, g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
extern void FUN_0001da6c(int);
/* Returns non-zero if the interrupt handlers are installed. */
int irq_installed(void) { return g_irq_installed; }

/* Keyboard and timer state. */
volatile unsigned char g_kbd_port61 = 0;
volatile unsigned char g_kbd_last_move_key = 0;
volatile unsigned char g_kbd_key = 0;
unsigned char g_kbd_shift = 0;
unsigned char g_kbd_space_flag = 0;
unsigned char g_irq_installed = 0;
void (__interrupt __far *g_irq_old_kbd)() = 0;
void (__interrupt __far *g_irq_old_div)() = 0;
void (__interrupt __far *g_irq_old_timer)() = 0;
volatile unsigned char g_kbd_held_count = 0;
unsigned char g_pad_00032931[3] = { 0x55, 0x49, 0x20 };   /* STANDIN: three filler bytes before the next object (alignment padding in the original image; they hold leftover compiler buffer contents) */
volatile int g_ticks = 0;
/* Key code per scan code: ASCII for letters (upper case), digits and punctuation, 0x100 + scan code for
   function and cursor-pad keys, 0 for keys without a code. */
int g_kbd_code_table[89] = {
    0, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 8, 9,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49, 0x4f, 0x50, 0x5b, 0x5d, 0xd, 0x11d, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0x3b, 0x27, 0x60, 0x12a, 0x5c, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0x2c, 0x2e, 0x2f, 0x136, 0x2a, 0x138, 0x20, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e, 0x13f,
    0x140, 0x141, 0x142, 0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14a, 0x14b, 0x14c, 0x14d, 0x14e, 0x14f,
    0x150, 0x151, 0x152, 0x153, 0, 0x154, 0, 0x157, 0x158
};
