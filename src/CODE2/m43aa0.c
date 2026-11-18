#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
short g_mouse_status_row;
short g_mouse_status_col;
short g_mouse_unused;   /* no code references it */
short g_mouse_status_buttons;
short g_mouse_swift;
short g_mouse_button_count;
short g_mouse_present;
struct RMI g_dpmi_rm_regs;
/* BSS end */
/* Module: pf_rm_int33, mouse_query_swift, mouse_reset, mouse_set_pos, mouse_read_status, mouse_set_range_x, mouse_set_range_y, mouse_wait_release, mouse_wait_click_or_key */
/* ---- from build/var/mod/parts/p43aa0.c */
/* pf_rm_int33 @ 00043aa0: issue real-mode int 33h through DPMI 0300h with the call structure at rmregs */
extern int pf_dosmem_free(int);
#include <i86.h>
#include <string.h>
#include <stdlib.h>
void pf_rm_int33(void *rmregs)
{
    union REGS r; struct SREGS s;
    memset(&s, 0, sizeof s);
    r.x.eax = 0x300;
    r.x.ebx = 0x33;
    r.x.ecx = 0;
    { void __far *fp = rmregs; r.x.edi = FP_OFF(fp); s.es = FP_SEG(fp); }   /* the far pointer object is what makes this file's _BSS paragraph-aligned (docs/BSS.md) */
    int386x(0x31, &r, &r, &s);
}

/* ---- from build/var/mod/parts/p43af4.c */
/* mouse_query_swift @ 00043af4: real-mode INT 15h AX=53C1h (APM) through the DPMI call block; true when AX comes back 1 */
void *memset(void *, int, unsigned); extern void pf_rm_int33(void *); extern unsigned g_mouse_rm_seg;
struct RMI { int edi, esi, ebp, res, ebx, edx, ecx, eax; short flags, es, ds, fs, gs, ip, cs, sp, ss; };
extern struct RMI g_dpmi_rm_regs;
int mouse_query_swift(void)
{
    memset(&g_dpmi_rm_regs, 0, 0x32);
    g_dpmi_rm_regs.eax = 0x53c1;
    g_dpmi_rm_regs.edx = 0;
    g_dpmi_rm_regs.es = g_mouse_rm_seg >> 16;
    pf_rm_int33(&g_dpmi_rm_regs);
    return g_dpmi_rm_regs.eax == 1;
}

/* ---- from build/var/mod/parts/p43b44.c */
/* mouse_reset .. mouse_read_status: mouse driver reset and status (int 33h), twins of CODE.1 FUN_0001cf98 and
   FUN_0001d0b4. The moves between the driver's registers and the locals are byte-coded in the pragmas (32-bit
   displacement forms); "modify [esp]" gives the ebp frame; the locals the inline code writes are volatile. */
extern short g_mouse_present, g_mouse_button_count, g_mouse_swift, g_mouse_status_buttons, g_mouse_status_col, g_mouse_status_row;
extern unsigned char *g_mouse_rm_buf; extern unsigned short g_mouse_rm_sel;
extern int g_snd_music_ready, g_snd_sfx_ready;
extern struct CFG { char pad[8]; short f8; char pad2[0xa]; short f14; } *g_cfg;
extern void *pf_dosmem_alloc(int, int *, unsigned short *); extern void pf_dos_print(char *);
extern int mouse_query_swift(void), mouse_present(void);
extern void snd_sfx_shutdown(void), snd_music_shutdown(void), ail_shutdown(int), irq_restore(void);
void ms_reset(void);
#pragma aux ms_reset = "mov eax, 0" "int 33h" 0x89 0x85 0xfc 0xff 0xff 0xff 0x89 0x9d 0xf8 0xff 0xff 0xff modify [eax ebx esp];

/* mouse_reset: reset the mouse driver; without a mouse print the message and quit */
short *mouse_reset(void)
{
    volatile int ax, bx;
    ax = bx = 0;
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
        struct CFG *cfg;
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

/* ---- from build/var/mod/parts/p43c90.c */
extern int mouse_present(void); extern short g_mouse_status_buttons, g_mouse_status_col, g_mouse_status_row;
void mouse_setpos(int x, int y);
#pragma aux mouse_setpos = 0xb8 0x04 0x00 0x00 0x00 0x31 0xdb 0x01 0xc9 0xcd 0x33 parm [edx] [ecx] modify [eax ebx];
/* mouse_set_pos @ 00043c90: put the mouse cursor at (x, y) (when a mouse is present) */
void mouse_set_pos(int x, int y) { if (mouse_present()) mouse_setpos(x, y); }

/* ---- from build/var/mod/parts/p43cb0.c */
/* mouse_read_status @ 00043cb0: read buttons and position into g_mouse_status_buttons (buttons), g_mouse_status_col (x / 2),
   g_mouse_status_row (y); see f43b44.c for the pragma conventions. The short casts are what keep it from being
   expanded inline into mouse_wait_release/mouse_wait_click_or_key (21 expression nodes, over the -oe threshold of 20) */
extern short g_mouse_status_buttons, g_mouse_status_col, g_mouse_status_row; extern int mouse_present(void);
void ms_status(void);
#pragma aux ms_status = "mov eax, 3" "int 33h" 0x66 0x89 0x9d 0xf4 0xff 0xff 0xff 0x66 0x89 0x95 0xf8 0xff 0xff 0xff 0x66 0x89 0x8d 0xfc 0xff 0xff 0xff modify [eax ebx ecx edx esp];
short *mouse_read_status(void)
{
    volatile int cx, dy, bx;
    bx = dy = cx = 0;
    if (mouse_present()) {
        ms_status();
        g_mouse_status_buttons = (short)bx;
        g_mouse_status_row = (short)dy;
        g_mouse_status_col = (short)((short)cx >> 1);
    }
    return &g_mouse_status_buttons;
}

/* ---- from build/var/mod/parts/p43d18.c */
/* Module: mouse_set_range_x, mouse_set_range_y, mouse_wait_release, mouse_wait_click_or_key */
/* ---- from build/var/mod/parts/p43d18.c */
extern int mouse_present(void);
void mouse_xrange(int lo, int hi);
#pragma aux mouse_xrange = 0xb8 0x07 0x00 0x00 0x00 0x31 0xdb 0xcd 0x33 parm [ecx] [edx] modify [eax ebx];
void mouse_yrange(int lo, int hi);
#pragma aux mouse_yrange = 0xb8 0x08 0x00 0x00 0x00 0x31 0xdb 0xcd 0x33 parm [ecx] [edx] modify [eax ebx];
/* mouse_set_range_x @ 00043d18: limit the mouse x range to lo..hi (when a mouse is present) */
void mouse_set_range_x(int lo, int hi) { if (mouse_present()) mouse_xrange(lo, hi); }

/* ---- from build/var/mod/parts/p43d38.c */
/* ---- from build/var/mod/parts/p43d38.c */
/* mouse_set_range_y @ 00043d38: limit the mouse y range */
void mouse_set_range_y(int lo, int hi) { if (mouse_present()) mouse_yrange(lo, hi); }

/* ---- from build/var/mod/parts/p43d58.c */
/* ---- from build/var/mod/parts/p43d58.c */
/* mouse_wait_release @ 00043d58: wait until the mouse buttons are released */
extern int mouse_present(void); extern short *mouse_read_status(void); extern void sys_idle(void);
void mouse_wait_release(void)
{
    short *p;
    if (mouse_present()) {
        do {
            p = mouse_read_status();
            sys_idle();
        } while (*p);
    }
}

/* ---- from build/var/mod/parts/p43d78.c */
/* ---- from build/var/mod/parts/p43d78.c */
/* mouse_wait_click_or_key @ 00043d78: wait for a mouse click or a key (just a key without a mouse) */
extern int mouse_present(void), pf_key_pending(void), pf_key_get(void); extern short *mouse_read_status(void); extern void sys_idle(void), kbd_clear_held(void), kbd_restore_last_key(void);
void mouse_wait_click_or_key(void)
{
    short *p;
    if (mouse_present()) {
        do {
            p = mouse_read_status();
            sys_idle();
        } while (*p);
        while (!pf_key_pending() && !*mouse_read_status()) sys_idle();
        if (pf_key_pending()) {
            kbd_clear_held();
            kbd_restore_last_key();
        } else {
            do sys_idle(); while (*mouse_read_status());
        }
    } else pf_key_get();
}

/* ---- module data _DATA 0005fd10-0005fd20 (docs/data/dataown.CODE2.csv: certain), generated by tools/data2c.py */
unsigned char *g_mouse_rm_buf = 0;
unsigned g_mouse_rm_seg = 0;
unsigned short g_mouse_rm_sel = 0;
unsigned char g_mouse_pad_fd1a[6] = { 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
/* ---- end of module data _DATA */
