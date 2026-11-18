/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
short g_mouse_status_row;
short g_mouse_status_col;
short g_pad_00038a62;   /* no code references it */
short g_mouse_status_buttons;
short g_mouse_swift;
short g_mouse_button_count;
short g_mouse_present;
struct RMI g_dpmi_rm_regs;
/* BSS end */
/* Module: pf_rm_int33, mouse_query_swift, mouse_reset, mouse_set_pos, mouse_read_status, mouse_set_range_x, mouse_set_range_y, mouse_wait_release, mouse_wait_click_or_key */
#include <stdlib.h>
/* ---- from build/var/mod/parts/p1cef0.c */
/* pf_rm_int33 @ 0001cef0 (twin of CODE.2 pf_rm_int33): issue real-mode int 33h through DPMI 0300h with the call structure at rmregs */
#include <i86.h>
#include <string.h>
void pf_rm_int33(void *rmregs)
{
    union REGS r; struct SREGS s;
    memset(&s, 0, sizeof s);
    r.x.eax = 0x300;
    r.x.ebx = 0x33;
    r.x.ecx = 0;
    r.x.edi = (unsigned)rmregs;
    s.es = FP_SEG((void __far *)rmregs);
    int386x(0x31, &r, &r, &s);
}

/* ---- from build/var/mod/parts/p1cf44.c */
/* mouse_query_swift */
void *memset(void *, int, unsigned); extern void pf_rm_int33(void *);
unsigned char *g_mouse_rm_buf = 0; unsigned g_mouse_rm_seg = 0; unsigned short g_mouse_rm_sel = 0;
struct RMI { int edi, esi, ebp, res, ebx, edx, ecx, eax; short flags, es, ds, fs, gs, ip, cs, sp, ss; };
extern struct RMI g_dpmi_rm_regs;
int mouse_query_swift(void) { memset(&g_dpmi_rm_regs, 0, 0x32); g_dpmi_rm_regs.eax = 0x53c1; g_dpmi_rm_regs.es = g_mouse_rm_seg >> 16; g_dpmi_rm_regs.edx = 0; pf_rm_int33(&g_dpmi_rm_regs); return g_dpmi_rm_regs.eax == 1; }

/* ---- from build/var/mod/parts/p1cf98.c */
/* mouse_reset .. mouse_wait_click_or_key @ 0001cf98: mouse driver interface (int 33h). Each call is inline machine code
   (#pragma aux); the moves between the driver's registers and the C parameters/locals are coded as bytes,
   because the original has the 32-bit displacement forms, which the pragma assembler does not produce. */
extern short g_mouse_present, g_mouse_button_count, g_mouse_swift, g_mouse_status_buttons, g_mouse_status_col, g_mouse_status_row;
extern int g_snd_music_ready, g_snd_sfx_ready;
extern struct SNDCFG { char pad[8]; short f8; char pad2[0xa]; short f14; } *g_cfg;
extern void *pf_dosmem_alloc(int, int *, unsigned short *); extern void pf_dosmem_free(int), pf_dos_print(char *);
extern int mouse_query_swift(void); extern void snd_sfx_shutdown(void), snd_music_shutdown(void), ail_shutdown(int), irq_restore(void);
extern int mouse_present(void); extern void sys_idle(void), kbd_clear_held(void), kbd_restore_last_key(void), pf_key_get(void); extern int pf_key_pending(void);
void ms_reset(void);
#pragma aux ms_reset = "mov eax, 0" "int 33h" 0x89 0x85 0xf8 0xff 0xff 0xff 0x89 0x9d 0xf4 0xff 0xff 0xff modify [eax ebx];
void ms_setpos(void);
#pragma aux ms_setpos = 0x8b 0x95 0x08 0x00 0x00 0x00 0x8b 0x8d 0x0c 0x00 0x00 0x00 "shl ecx, 1" "mov eax, 4" "int 33h" modify [eax ecx edx];
void ms_status(void);
#pragma aux ms_status = "mov eax, 3" "int 33h" 0x66 0x89 0x9d 0xf0 0xff 0xff 0xff 0x66 0x89 0x95 0xf8 0xff 0xff 0xff 0x66 0x89 0x8d 0xf4 0xff 0xff 0xff modify [eax ebx ecx edx];
void ms_xrange(void);
#pragma aux ms_xrange = 0x8b 0x8d 0x08 0x00 0x00 0x00 0x8b 0x95 0x0c 0x00 0x00 0x00 "mov eax, 7" "int 33h" modify [eax ecx edx];
void ms_yrange(void);
#pragma aux ms_yrange = 0x8b 0x8d 0x08 0x00 0x00 0x00 0x8b 0x95 0x0c 0x00 0x00 0x00 "mov eax, 8" "int 33h" modify [eax ecx edx];

/* mouse_reset: reset the mouse driver; without a mouse print the message and quit */
short *mouse_reset(void)
{
    volatile int ax, bx; struct SNDCFG *cfg;
    ms_reset();
    g_mouse_present = ax;
    g_mouse_button_count = bx;
    g_mouse_swift = 0;
    if (g_mouse_present) {
        if ((g_mouse_rm_buf = pf_dosmem_alloc(0x40, (int *)&g_mouse_rm_seg, &g_mouse_rm_sel)) != 0) {
            if (mouse_query_swift()) g_mouse_swift = *g_mouse_rm_buf;
            if (!g_mouse_swift) pf_dosmem_free(g_mouse_rm_sel);
        }
    } else {
        pf_dos_print("No Mouse Installed.  Ravenloft requires a mouse to run.\r\n");
        cfg = g_cfg;
        ax = g_snd_music_ready | g_snd_sfx_ready;
        if (cfg->f8 != 0x71) {
            if (cfg->f14) snd_sfx_shutdown();
            snd_music_shutdown();
            if (ax) ail_shutdown(0);
        }
        irq_restore();
        exit(1);
    }
    return &g_mouse_present;
}

/* ---- from build/var/mod/parts/p1d08c.c */
/* mouse_set_pos: move the mouse pointer to (x, y); y is in half lines for the driver */
void mouse_set_pos(int x, int y)
{
    if (mouse_present()) ms_setpos();
}

/* ---- from build/var/mod/parts/p1d0b4.c */
/* mouse_read_status: read buttons and position into g_mouse_status_buttons (buttons), g_mouse_status_col (x / 2), g_mouse_status_row (y) */
short *mouse_read_status(void)
{
    volatile int dy, cx, bx;
    if (mouse_present()) {
        ms_status();
        g_mouse_status_buttons = bx;
        g_mouse_status_row = dy;
        g_mouse_status_col = (short)cx >> 1;
    }
    return &g_mouse_status_buttons;
}

/* ---- from build/var/mod/parts/p1d10c.c */
/* mouse_set_range_x / mouse_set_range_y: horizontal and vertical range of the pointer */
void mouse_set_range_x(int lo, int hi)
{
    if (mouse_present()) ms_xrange();
}

/* ---- from build/var/mod/parts/p1d130.c */
void mouse_set_range_y(int lo, int hi)
{
    if (mouse_present()) ms_yrange();
}

/* ---- from build/var/mod/parts/p1d154.c */
/* mouse_wait_release: wait until all mouse buttons are released */
void mouse_wait_release(void)
{
    short *m;
    if (mouse_present()) do { m = mouse_read_status(); sys_idle(); } while (*m);
}

/* ---- from build/var/mod/parts/p1d17c.c */
/* mouse_wait_click_or_key: wait for a click or a key (released buttons first); without a mouse wait for a key */
void mouse_wait_click_or_key(void)
{
    short *m;
    if (mouse_present()) {
        do { m = mouse_read_status(); sys_idle(); } while (*m);
        while (!pf_key_pending() && !*mouse_read_status()) sys_idle();
        if (pf_key_pending()) { kbd_clear_held(); kbd_restore_last_key(); }
        else do sys_idle(); while (*mouse_read_status());
    } else pf_key_get();
}

