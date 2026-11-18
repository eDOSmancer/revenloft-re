/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
volatile unsigned char B000389d0_eu[24];
/* BSS end */
/* Module: pf_ticks, irq_timer_handler, pf_ticks_set, kbd_held_remove, kbd_held_add, pf_key_is_down, irq_keyboard_handler, kbd_empty_stub, pf_shift_state, kbd_take_space, pf_key_pending, pf_key_get, kbd_clear_held, kbd_restore_last_key, pf_key_peek, irq_divide_handler, irq_install, irq_restore, irq_installed */
#include "vmode.h"
#define DAT_000323d7 (VID_000323d4.w)
/* ---- from build/var/mod/parts/p17f50.c */
/* pf_ticks */
extern volatile int DAT_00032934;
unsigned pf_ticks(void) { return DAT_00032934; }

/* ---- from build/var/mod/parts/p17f5c.c */
/* irq_timer_handler @ 00017f5c: timer interrupt (IRQ0) handler: count the tick, run the per-tick routine and chain to the old handler */

extern void (__interrupt __far *DAT_0003292a)();
extern void app_tick_hook(void);
void __interrupt __far irq_timer_handler(void)
{
    DAT_00032934++;
    app_tick_hook();
    (*DAT_0003292a)();
}

/* ---- from build/var/mod/parts/p17f8c.c */
/* pf_ticks_set: set the timer tick counter with interrupts off */
extern void _disable(void), _enable(void);
void pf_ticks_set(int v) { _disable(); DAT_00032934 = v; _enable(); }

/* ---- from build/var/mod/parts/p17fa8.c */
/* kbd_held_remove */
void *memmove(void *, const void *, unsigned); extern volatile unsigned char DAT_00032930, DAT_0003291a, DAT_00032919, B000389d0_eu[], B000389cf_eu[];
void kbd_held_remove(int k) { int i; for (i = 0; i < DAT_00032930; i++) if (B000389d0_eu[i] == k) { memmove((void *)&B000389d0_eu[i], (void *)&B000389d0_eu[i + 1], DAT_00032930 - i - 1); DAT_00032930--; break; } if (!DAT_00032930) DAT_0003291a = 0; else DAT_0003291a = B000389cf_eu[DAT_00032930]; DAT_00032919 = DAT_0003291a; }

/* ---- from build/var/mod/parts/p1802c.c */
/* kbd_held_add */
extern void kbd_held_remove(int); extern volatile unsigned char DAT_00032930, DAT_0003291a, DAT_00032919, B000389d0_eu[];
void kbd_held_add(int k) { int i; for (i = 0; i < DAT_00032930; i++) if (B000389d0_eu[i] == k) { kbd_held_remove(k); break; } B000389d0_eu[DAT_00032930] = k; DAT_00032930++; DAT_0003291a = k; DAT_00032919 = DAT_0003291a; }

/* ---- from build/var/mod/parts/p1808c.c */

/* pf_key_is_down @ 0001808c: 1 when key code c is in the queued key list */
int pf_key_is_down(int c) { int i; for (i = 0; i < DAT_00032930; i++) if (B000389d0_eu[i] == c) return 1; return 0; }

/* ---- from build/var/mod/parts/p180bc.c */
#include <conio.h>
extern volatile unsigned char DAT_00032918; extern unsigned char DAT_0003291b, DAT_0003291c, DAT_00032b01;
extern void _disable(void), _enable(void), kbd_held_remove(int), kbd_held_add(int);
/* irq_keyboard_handler @ 000180bc: keyboard interrupt handler: read the scan code, acknowledge the keyboard, track the shift/alt/ctrl state and the cursor keys, set the quit (Alt-Q), Esc and space flags */
void __interrupt __far irq_keyboard_handler(void)
{
    int k;
    k = inp(0x60);
    DAT_00032918 = inp(0x61);
    if (DAT_00032918 == 0x80) {
        DAT_00032918 = inp(0x61);
        DAT_00032918 |= 0x80;
    }
    outp(0x61, DAT_00032918 | 0x80);
    outp(0x61, DAT_00032918);
    _disable();
    if (k > 0x80) {
        k &= 0x7f;
        if (k == 0x2a) DAT_0003291b &= ~1;
        else if (k == 0x36) DAT_0003291b &= ~2;
        else if (k == 0x38) DAT_0003291b &= ~4;
        else if (k == 0x1d) DAT_0003291b &= ~8;
        else if (k >= 0x47 && k <= 0x51) kbd_held_remove(k);
        else DAT_0003291a = DAT_00032919;
    } else {
        if (k == 0x2a) DAT_0003291b |= 1;
        else if (k == 0x36) DAT_0003291b |= 2;
        else if (k == 0x38) DAT_0003291b |= 4;
        else if (k == 0x1d) DAT_0003291b |= 8;
        else {
            if (k >= 0x47 && k <= 0x51) {
                kbd_held_add(k);
                DAT_00032919 = k;
            }
            DAT_0003291a = k;
        }
    }
    if (DAT_0003291a == 0x10 && (DAT_0003291b & 4)) {
        DAT_00032b01 |= 1;
        DAT_0003291a = 0;
    } else if (DAT_0003291a == 0x43) DAT_0003291a = 0;
    else if (DAT_0003291a == 1) DAT_00032b01 |= 2;
    else if (DAT_0003291a == 0x39) DAT_0003291c = 1;
    outp(0x20, 0x20);
    _enable();
}

/* ---- from build/var/mod/parts/p18270.c */
/* kbd_empty_stub @ 00018270: empty */
void kbd_empty_stub(void)
{
}

/* ---- from build/var/mod/parts/p18278.c */
extern unsigned char DAT_0003291b, DAT_0003291c; extern char B0003892f_eu[];  extern char *DAT_00032b08;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* pf_shift_state @ 00018278 */
int pf_shift_state(int m) { return DAT_0003291b & m; }

/* ---- from build/var/mod/parts/p1828c.c */
extern unsigned char DAT_0003291b, DAT_0003291c; extern char B0003892f_eu[];  extern char *DAT_00032b08;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* kbd_take_space @ 0001828c: fetch and clear the pending key flag */
int kbd_take_space(void) { int v; v = DAT_0003291c; DAT_0003291c = 0; return v; }

/* ---- from build/var/mod/parts/p182a4.c */
/* pf_key_pending */
extern void sys_poll_quit(void);
int pf_key_pending(void) { sys_poll_quit(); return DAT_0003291a != 0; }

/* ---- from build/var/mod/parts/p182c0.c */
/* pf_key_get */
extern void sys_poll_quit(void); extern int DAT_00032938[];
int pf_key_get(void) { int r; while (!DAT_0003291a) sys_poll_quit(); r = DAT_00032938[DAT_0003291a]; DAT_0003291a = 0; return r; }

/* ---- from build/var/mod/parts/p182ec.c */
struct SB { short size; unsigned short n; };
extern unsigned char DAT_0003291c; extern char B00038904_eu[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_draw_line(int, int, int, int, int), pf_video_blit_shaded(int, int, int, int, int), sys_idle(void);
extern int FUN_0001d280(int, int, char *);
/* kbd_clear_held @ 000182ec */
void kbd_clear_held(void) { DAT_00032930 = 0; DAT_00032919 = 0; }

/* ---- from build/var/mod/parts/p18304.c */
#define SB T13_SB
struct SB { short size; unsigned short n; };
extern unsigned char DAT_0003291c; extern char B00038904_eu[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_draw_line(int, int, int, int, int), pf_video_blit_shaded(int, int, int, int, int), sys_idle(void);
extern int FUN_0001d280(int, int, char *);
/* kbd_restore_last_key @ 00018304 */
void kbd_restore_last_key(void) { DAT_0003291a = DAT_00032919; DAT_0003291c = 0; }

#undef SB
/* ---- from build/var/mod/parts/p1831c.c */
/* pf_key_peek */
extern void sys_poll_quit(void); extern int DAT_00032938[];
int pf_key_peek(void) { sys_poll_quit(); return DAT_00032938[DAT_0003291a]; }

/* ---- from build/var/mod/parts/p18338.c */
/* irq_divide_handler @ 00018338: divide error handler: shut down, put the keyboard and timer vectors back and chain to the old handler */
#include <dos.h>
extern void (__interrupt __far *DAT_0003291e)(), (__interrupt __far *DAT_0003292a)(), (__interrupt __far *DAT_00032924)();
extern void gfx_set_mode(int), mouse_reset(void);
void __interrupt __far irq_divide_handler(void)
{
    gfx_set_mode(0xff);
    mouse_reset();
    _dos_setvect(9, DAT_0003291e);
    _dos_setvect(8, DAT_0003292a);
    (*DAT_00032924)();
}

/* ---- from build/var/mod/parts/p18398.c */
/* irq_install */
#include <dos.h>
extern unsigned char DAT_0003291d; extern void (__interrupt __far *DAT_0003291e)();
extern void (__interrupt __far *DAT_0003292a)();
extern void (__interrupt __far *DAT_00032924)();
extern void __interrupt __far irq_keyboard_handler();
extern void __interrupt __far irq_timer_handler();
extern void __interrupt __far irq_divide_handler();
void irq_install(void) { if (!DAT_0003291d) { DAT_0003291e = _dos_getvect(9); _dos_setvect(9, irq_keyboard_handler); DAT_0003292a = _dos_getvect(8); _dos_setvect(8, irq_timer_handler); DAT_00032924 = _dos_getvect(0); _dos_setvect(0, irq_divide_handler); DAT_0003291d = 1; } }

/* ---- from build/var/mod/parts/p18424.c */
/* irq_restore */
#include <dos.h>
extern unsigned char DAT_0003291d; extern void (__interrupt __far *DAT_0003291e)();
extern void (__interrupt __far *DAT_0003292a)();
extern void (__interrupt __far *DAT_00032924)();
void irq_restore(void) { if (DAT_0003291d) { _dos_setvect(9, DAT_0003291e); _dos_setvect(8, DAT_0003292a); _dos_setvect(0, DAT_00032924); DAT_0003291d = 0; } }

/* ---- from build/var/mod/parts/p18484.c */
extern unsigned char DAT_0003291d, DAT_00032b01; extern int DAT_00032b1c, DAT_00032b18;
extern void pf_video_scroll_cols(int), sys_poll_quit(void), FUN_0001da6c(int);
/* irq_installed @ 00018484 */
int irq_installed(void) { return DAT_0003291d; }

/* ---- module data _DATA 00032918-00032a9c (docs/data/dataown.CODE1.csv: inferred), generated by tools/data2c.py */
volatile unsigned char DAT_00032918 = 0;
volatile unsigned char DAT_00032919 = 0;
volatile unsigned char DAT_0003291a = 0;
unsigned char DAT_0003291b = 0;
unsigned char DAT_0003291c = 0;
unsigned char DAT_0003291d = 0;
void (__interrupt __far *DAT_0003291e)() = 0;
void (__interrupt __far *DAT_00032924)() = 0;
void (__interrupt __far *DAT_0003292a)() = 0;
volatile unsigned char DAT_00032930 = 0;
unsigned char DAT_00032931[3] = { 0x55, 0x49, 0x20 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
volatile int DAT_00032934 = 0;
int DAT_00032938[89] = {
    0, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 8, 9,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49, 0x4f, 0x50, 0x5b, 0x5d, 0xd, 0x11d, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0x3b, 0x27, 0x60, 0x12a, 0x5c, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0x2c, 0x2e, 0x2f, 0x136, 0x2a, 0x138, 0x20, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e, 0x13f,
    0x140, 0x141, 0x142, 0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14a, 0x14b, 0x14c, 0x14d, 0x14e, 0x14f,
    0x150, 0x151, 0x152, 0x153, 0, 0x154, 0, 0x157, 0x158
};
/* ---- end of module data _DATA */
