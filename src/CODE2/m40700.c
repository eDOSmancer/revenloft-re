/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char g_kbd_held_keys[12];
/* BSS end */
/* Module: pf_ticks, irq_timer_handler, pf_ticks_set, kbd_held_remove, kbd_held_add, pf_key_is_down, kbd_empty_stub,
   irq_keyboard_handler, pf_shift_state, kbd_take_space, pf_key_pending, pf_key_get, kbd_clear_held, kbd_restore_last_key,
   pf_key_peek, irq_divide_handler, irq_install, irq_restore, irq_installed */
/* ---- from build/var/mod/parts/p40700.c */
/* pf_ticks @ 00040700: getter */
extern volatile int g_ticks;
int pf_ticks(void) { return g_ticks; }

/* ---- from build/var/mod/parts/p40708.c */
/* irq_timer_handler @ 00040708: timer interrupt (IRQ0) handler: count the tick, run the per-tick routine and chain to the old handler */
extern volatile int g_ticks;
extern void (__interrupt __far *g_irq_old_timer)();
extern void clock_tick_hook(void);
void __interrupt __far irq_timer_handler(void)
{
    g_ticks++;
    clock_tick_hook();
    (*g_irq_old_timer)();
}

/* ---- from build/var/mod/parts/p40738.c */
/* pf_ticks_set @ 00040738: set g_ticks with interrupts disabled (_enable emits sti; cld) */
#include <i86.h>
extern volatile int g_ticks;
void pf_ticks_set(int v) { _disable(); g_ticks = v; _enable(); }

/* ---- from build/var/mod/parts/p40748.c */
/* kbd_held_remove, kbd_held_add: remove / add a key in the pressed-key list (the key count and the current key are volatile: the keyboard interrupt updates them); kbd_held_add also turns cursor keys into a move direction */
void *memmove(void *, const void *, unsigned);
extern volatile unsigned char g_kbd_held_count;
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
    if (g_kbd_held_count == 0) g_kbd_key = 0;
    else g_kbd_key = g_lzss_sprite_mode[g_kbd_held_count];
    g_kbd_last_move_key = g_kbd_key;
}

extern volatile unsigned char g_kbd_held_count;
extern volatile unsigned char g_kbd_key; extern unsigned char g_kbd_last_move_key, g_kbd_held_keys[12], g_lzss_sprite_mode[];

extern short g_move_intent_a, g_move_intent_b;
/* kbd_held_add @ 000407f0: add a key to the pressed-key list and turn cursor keys into a move direction (fc) and sense (fe) */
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
    case 0x48: g_move_intent_a = 3; g_move_intent_b = -1; break;
    case 0x47: g_move_intent_a = 1; g_move_intent_b = -1; break;
    case 0x49: g_move_intent_a = 1; g_move_intent_b = 1; break;
    case 0x4b: g_move_intent_a = 2; g_move_intent_b = -1; break;
    case 0x4d: g_move_intent_a = 2; g_move_intent_b = 1; break;
    case 0x50: g_move_intent_a = 0; g_move_intent_b = 1; break;
    }
    g_kbd_key = key;
    g_kbd_last_move_key = g_kbd_key;
}

/* ---- from build/var/mod/parts/p408bc.c */
#define g_kbd_held_count (*(unsigned char *)&g_kbd_held_count)
/* pf_key_is_down @ 000408bc, kbd_empty_stub @ 000408f4 (round 15: the original's `pop ebx; nop; ret` is pf_key_is_down's exit
   falling through the 4-byte procedure alignment into the empty function kbd_empty_stub, whose `ret` it shares: 10.0a's
   peephole drops a jump to an identical return sequence that follows; kbd_empty_stub is referenced nowhere in the program) */
extern unsigned char g_kbd_held_keys[];
int pf_key_is_down(int v)
{
    int i;
    for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == v) return 1;
    return 0;
}

extern unsigned char g_kbd_held_keys[12];


void kbd_empty_stub(void)
{
}

#undef g_kbd_held_count
/* ---- from build/var/mod/parts/p408f8.c */
extern void kbd_held_remove(int key); /* module prototype */
extern void kbd_held_add(int key); /* module prototype */
/* irq_keyboard_handler @ 000408f8: keyboard interrupt (IRQ1) handler: read the scan code, acknowledge it on port 0x61, track shift/ctrl/alt state, keypad keys, the last key, and the Alt+Q / F9 / P / Space hot keys */
#include <conio.h>
#include <i86.h>
extern volatile unsigned char g_kbd_port61; extern volatile unsigned char g_kbd_key; extern unsigned char g_kbd_last_move_key, g_kbd_shift, g_sys_flags; extern volatile unsigned char g_kbd_space_flag;
extern volatile short g_pause_requested;

void __interrupt __far irq_keyboard_handler(void)
{
    int k;
    k = inp(0x60);
    g_kbd_port61 = inp(0x61);
    if (g_kbd_port61 == 0x80) {
        g_kbd_port61 = inp(0x61);
        g_kbd_port61 |= 0x80;
    }
    outp(0x61, g_kbd_port61 | 0x80);
    outp(0x61, g_kbd_port61);
    _disable();
    if (k > 0x80) {
        k &= 0x7f;
        if (k == 0x2a) g_kbd_shift &= ~1;
        else if (k == 0x36) g_kbd_shift &= ~2;
        else if (k == 0x38) g_kbd_shift &= ~4;
        else if (k == 0x1d) g_kbd_shift &= ~8;
        else if (k >= 0x47 && k <= 0x51) kbd_held_remove(k);
        else g_kbd_key = g_kbd_last_move_key;
    } else {
        if (k == 0x2a) g_kbd_shift |= 1;
        else if (k == 0x36) g_kbd_shift |= 2;
        else if (k == 0x38) g_kbd_shift |= 4;
        else if (k == 0x1d) g_kbd_shift |= 8;
        else {
            if (k >= 0x47 && k <= 0x51) {
                kbd_held_add(k);
                g_kbd_last_move_key = k;
            }
            g_kbd_key = k;
        }
    }
    if (g_kbd_key == 0x10 && (g_kbd_shift & 4)) {
        g_sys_flags |= 1;
        g_kbd_key = 0;
    } else if (g_kbd_key == 0x43) {
        g_kbd_key = 0;
        outp(0x20, 0x20);
        _enable();
        return;
    } else if (g_kbd_key == 0x19) {
        g_pause_requested = 1;
        outp(0x20, 0x20);
        _enable();
        return;
    } else if (g_kbd_key == 0x39) g_kbd_space_flag = 1;
    outp(0x20, 0x20);
    _enable();
}

/* ---- from build/var/mod/parts/p40abc.c */
/* pf_shift_state @ 00040abc: test bits of the shift-state byte */
extern unsigned char g_kbd_shift;
int pf_shift_state(int m) { return g_kbd_shift & m; }

/* ---- from build/var/mod/parts/p40ac8.c */
/* kbd_take_space @ 00040ac8: read and clear the pending mouse click */
extern volatile unsigned char g_kbd_space_flag;
int kbd_take_space(void) { int r = g_kbd_space_flag; g_kbd_space_flag = 0; return r; }

/* ---- from build/var/mod/parts/p40ad8.c */
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
/* pf_key_pending @ 00040ad8: poll input and report whether a key is waiting */
extern void sys_poll_quit(void); 
int pf_key_pending(void) { sys_poll_quit(); return g_kbd_key != 0; }

#undef g_kbd_key
/* ---- from build/var/mod/parts/p40aec.c */
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
/* pf_key_get @ 00040aec: wait for a key and return its code from the table that follows the key byte (one base symbol, so the load stays before the clear) */
extern void sys_poll_quit(void);
 
int pf_key_get(void)
{
    int v;
    while (g_kbd_key == 0) sys_poll_quit();
    v = ((int *)((char *)&g_kbd_key + 0x1e))[g_kbd_key];
    g_kbd_key = 0;
    return v;
}

#undef g_kbd_key
/* ---- from build/var/mod/parts/p40b1c.c */
#define g_kbd_held_count (*(unsigned char *)&g_kbd_held_count)
/* kbd_clear_held @ 00040b1c: clear the keyboard buffer */
extern unsigned char g_kbd_last_move_key;
void kbd_clear_held(void) { g_kbd_held_count = 0; g_kbd_last_move_key = 0; }

#undef g_kbd_held_count
/* ---- from build/var/mod/parts/p40b2c.c */
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
/* kbd_restore_last_key @ 00040b2c: copy the last key into the key byte and clear the click */
extern unsigned char g_kbd_last_move_key; extern volatile unsigned char g_kbd_space_flag;
void kbd_restore_last_key(void) { g_kbd_key = g_kbd_last_move_key; g_kbd_space_flag = 0; }

#undef g_kbd_key
/* ---- from build/var/mod/parts/p40b40.c */
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
/* pf_key_peek @ 00040b40 */
extern void sys_poll_quit(void);

extern int g_kbd_code_table[];
int pf_key_peek(void) { sys_poll_quit(); return g_kbd_code_table[g_kbd_key]; }

#undef g_kbd_key
/* ---- from build/var/mod/parts/p40b54.c */
/* irq_divide_handler @ 00040b54: divide error handler: shut down, put the keyboard and timer vectors back and chain to the old handler */
#include <dos.h>
extern void (__interrupt __far *g_irq_old_kbd)(), (__interrupt __far *g_irq_old_timer)(), (__interrupt __far *g_irq_old_div)();
extern void gfx_set_mode(int), mouse_reset(void);
void __interrupt __far irq_divide_handler(void)
{
    gfx_set_mode(0xff);
    mouse_reset();
    _dos_setvect(9, g_irq_old_kbd);
    _dos_setvect(8, g_irq_old_timer);
    (*g_irq_old_div)();
}

/* ---- from build/var/mod/parts/p40bb4.c */
extern void __interrupt __far irq_timer_handler(void); /* module prototype */
extern void __interrupt __far irq_keyboard_handler(void); /* module prototype */
extern void __interrupt __far irq_divide_handler(void); /* module prototype */
/* irq_install @ 00040bb4: install the keyboard, timer and divide interrupt handlers (old vectors saved) */
#include <dos.h>
extern unsigned char g_irq_installed;
extern void (__interrupt __far *g_irq_old_kbd)(), (__interrupt __far *g_irq_old_timer)(), (__interrupt __far *g_irq_old_div)();
/* extern void __interrupt __far; (declared above) */
/* extern void __interrupt __far; (declared above) */
/* extern void __interrupt __far; (declared above) */
void irq_install(void)
{
    if (!g_irq_installed) {
        g_irq_old_kbd = _dos_getvect(9);
        _dos_setvect(9, irq_keyboard_handler);
        g_irq_old_timer = _dos_getvect(8);
        _dos_setvect(8, irq_timer_handler);
        g_irq_old_div = _dos_getvect(0);
        _dos_setvect(0, irq_divide_handler);
        g_irq_installed = 1;
    }
}

/* ---- from build/var/mod/parts/p40c38.c */
/* irq_restore @ 00040c38: restore the keyboard, timer and divide interrupt vectors */
#include <dos.h>
extern unsigned char g_irq_installed;
extern void (__interrupt __far *g_irq_old_kbd)(), (__interrupt __far *g_irq_old_timer)(), (__interrupt __far *g_irq_old_div)();
void irq_restore(void)
{
    if (g_irq_installed) {
        _dos_setvect(9, g_irq_old_kbd);
        _dos_setvect(8, g_irq_old_timer);
        _dos_setvect(0, g_irq_old_div);
        g_irq_installed = 0;
    }
}

/* ---- from build/var/mod/parts/p40c94.c */
#include <dos.h>
#include <direct.h>
#include <ctype.h>
extern unsigned char g_irq_installed; extern char g_cwd_saved[];
/* irq_installed @ 00040c94 */
int irq_installed(void) { return g_irq_installed; }

/* ---- module data _DATA 0005f570-0005f6f4 (docs/data/dataown.CODE2.csv: inferred), generated by tools/data2c.py */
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
unsigned char g_kbd_pad[3] = { 0xa, 0x74, 0x79 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
volatile int g_ticks = 0;
int g_kbd_code_table[89] = {
    0, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 8, 9,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49, 0x4f, 0x50, 0x5b, 0x5d, 0xd, 0x11d, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0x3b, 0x27, 0x60, 0x12a, 0x5c, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0x2c, 0x2e, 0x2f, 0x136, 0x2a, 0x138, 0x20, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e, 0x13f,
    0x140, 0x141, 0x142, 0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14a, 0x14b, 0x14c, 0x14d, 0x14e, 0x14f,
    0x150, 0x151, 0x152, 0x153, 0, 0x154, 0, 0x157, 0x158
};
/* ---- end of module data _DATA */
