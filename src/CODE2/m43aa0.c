/* @fragment CODE2:m43aa0:1 */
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
#include "c2ail.h"
#include "c2eng.h"
#include "c2pf.h"
#include "c2snd.h"
/* Mouse driver interface (int 33h, through DPMI real-mode calls and inline assembler): reset and detection, cursor
   position, coordinate ranges, button status, and the two "wait for the mouse" loops.  The status results are kept
   in g_mouse_status_*.  Entry points: mouse_reset, mouse_read_status, mouse_set_pos, mouse_wait_click_or_key. */
#define DPMI_RM_REGS_SIZE 0x32      /* sizeof(struct RMI) */

#include <i86.h>
#include <string.h>
#include <stdlib.h>
/* Issues real-mode interrupt 33h through DPMI function 0300h with the register block at rm_regs (a struct RMI that
   holds the real-mode registers to load and receives the registers on return).
   STANDIN: the far pointer object is what makes this file's _BSS paragraph-aligned (docs/BSS.md). */
void pf_rm_int33(void *rm_regs)
{
    union REGS regs; struct SREGS sregs;
    memset(&sregs, 0, sizeof sregs);
    regs.x.eax = 0x300;
    regs.x.ebx = 0x33;
    regs.x.ecx = 0;
    { void __far *fp = rm_regs; regs.x.edi = FP_OFF(fp); sregs.es = FP_SEG(fp); }
    int386x(0x31, &regs, &regs, &sregs);
}

/* Asks the mouse driver for its "swift" extension (int 33h function 53C1h with es:dx pointing at the DOS buffer
   g_mouse_rm_buf, whose real-mode segment is the high word of g_mouse_rm_seg): returns true when the driver answers
   with ax = 1.  The driver then stores a value in the first byte of that buffer (see mouse_reset). */
void *memset(void *, int, unsigned); extern void pf_rm_int33(void *); extern unsigned g_mouse_rm_seg;
struct RMI { int edi, esi, ebp, res, ebx, edx, ecx, eax; short flags, es, ds, fs, gs, ip, cs, sp, ss; };
extern struct RMI g_dpmi_rm_regs;
int mouse_query_swift(void)
{
    memset(&g_dpmi_rm_regs, 0, DPMI_RM_REGS_SIZE);
    g_dpmi_rm_regs.eax = 0x53c1;
    g_dpmi_rm_regs.edx = 0;
    g_dpmi_rm_regs.es = g_mouse_rm_seg >> 16;
    pf_rm_int33(&g_dpmi_rm_regs);
    return g_dpmi_rm_regs.eax == 1;
}

/* mouse_reset and mouse_read_status: mouse driver reset and status (int 33h); twins of the CODE.1 routines.
   STANDIN: the moves between the driver's registers and the locals are byte-coded in the pragmas (32-bit
   displacement forms); "modify [esp]" gives the ebp frame; the locals the inline code writes are volatile. */

extern unsigned char *g_mouse_rm_buf; extern unsigned short g_mouse_rm_sel;

extern struct cfg_block { char unk_00[8]; short unk_08; char unk_0a[0xa]; short unk_14; } *g_cfg;
extern void *pf_dosmem_alloc(int, int *, unsigned short *); extern void pf_dos_print(char *);


void ms_reset(void);
#pragma aux ms_reset = "mov eax, 0" "int 33h" 0x89 0x85 0xfc 0xff 0xff 0xff 0x89 0x9d 0xf8 0xff 0xff 0xff modify [eax ebx esp];

/* Resets the mouse driver (int 33h function 0: ax = installed flag, bx = number of buttons) and records both in
   g_mouse_present / g_mouse_button_count.  With a mouse, allocates a 0x40-byte DOS buffer and probes the "swift"
   extension with it (g_mouse_swift = first byte of the buffer when the probe succeeds; the buffer is freed again
   otherwise).  Without a mouse prints "No Mouse Installed" and quits the program: sound and music are shut down
   (unless the configuration word at +8 is 0x71), the interrupt handlers restored, exit code 1.
   Returns the address of g_mouse_present. */
short *mouse_reset(void)
{
    volatile int installed, button_count;
    installed = button_count = 0;
    ms_reset();
    g_mouse_present = installed;
    g_mouse_button_count = button_count;
    g_mouse_swift = 0;
    if (g_mouse_present) {
        if ((g_mouse_rm_buf = pf_dosmem_alloc(0x40, (int *)&g_mouse_rm_seg, &g_mouse_rm_sel)) != 0) {
            if (mouse_query_swift()) g_mouse_swift = *g_mouse_rm_buf;
            if (!g_mouse_swift) pf_dosmem_free(g_mouse_rm_sel);
        }
    } else {
        struct cfg_block *config;
        pf_dos_print("No Mouse Installed.  Ravenloft requires a mouse to run.\r\n");
        config = g_cfg;
        installed = g_snd_music_ready | g_snd_sfx_ready;
        if (config->unk_08 != 0x71) {
            if (config->unk_14) snd_sfx_shutdown();
            snd_music_shutdown();
            if (installed) ail_shutdown(0);
        }
        irq_restore();
        exit(1);
    }
    return &g_mouse_present;
}

extern int mouse_present(void); extern short g_mouse_status_buttons, g_mouse_status_col, g_mouse_status_row;
void mouse_setpos(int row, int col);
#pragma aux mouse_setpos = 0xb8 0x04 0x00 0x00 0x00 0x31 0xdb 0x01 0xc9 0xcd 0x33 parm [edx] [ecx] modify [eax ebx];
/* Puts the mouse cursor at screen row and column when a mouse is present (int 33h function 4; the column is doubled
   for the driver, whose horizontal range is twice the 320-pixel screen).  Note the argument order: row first. */
void mouse_set_pos(int row, int col) { if (mouse_present()) mouse_setpos(row, col); }

/* Reads the mouse state (int 33h function 3) when a mouse is present: g_mouse_status_buttons = button bits,
   g_mouse_status_col = driver x / 2 (screen column), g_mouse_status_row = y.  Returns the address of
   g_mouse_status_buttons (so callers can poll "*p" for any button down).
   STANDIN: the short casts keep this function from being expanded inline into mouse_wait_release and
   mouse_wait_click_or_key (21 expression nodes, over the inlining threshold of 20). */
extern short g_mouse_status_buttons, g_mouse_status_col, g_mouse_status_row; extern int mouse_present(void);
void ms_status(void);
#pragma aux ms_status = "mov eax, 3" "int 33h" 0x66 0x89 0x9d 0xf4 0xff 0xff 0xff 0x66 0x89 0x95 0xf8 0xff 0xff 0xff 0x66 0x89 0x8d 0xfc 0xff 0xff 0xff modify [eax ebx ecx edx esp];
short *mouse_read_status(void)
{
    volatile int mouse_x2, mouse_y, button_bits;
    button_bits = mouse_y = mouse_x2 = 0;
    if (mouse_present()) {
        ms_status();
        g_mouse_status_buttons = (short)button_bits;
        g_mouse_status_row = (short)mouse_y;
        g_mouse_status_col = (short)((short)mouse_x2 >> 1);
    }
    return &g_mouse_status_buttons;
}

void mouse_xrange(int lo, int hi);
#pragma aux mouse_xrange = 0xb8 0x07 0x00 0x00 0x00 0x31 0xdb 0xcd 0x33 parm [ecx] [edx] modify [eax ebx];
void mouse_yrange(int lo, int hi);
#pragma aux mouse_yrange = 0xb8 0x08 0x00 0x00 0x00 0x31 0xdb 0xcd 0x33 parm [ecx] [edx] modify [eax ebx];
/* Limits the horizontal mouse range to lo..hi (driver units) when a mouse is present (int 33h function 7). */
void mouse_set_range_x(int lo, int hi) { if (mouse_present()) mouse_xrange(lo, hi); }

/* Limits the vertical mouse range to lo..hi when a mouse is present (int 33h function 8). */
void mouse_set_range_y(int lo, int hi) { if (mouse_present()) mouse_yrange(lo, hi); }

/* Waits until all mouse buttons are up (polls the status, idling between polls); returns at once without a mouse. */
extern int mouse_present(void); extern short *mouse_read_status(void); extern void sys_idle(void);
void mouse_wait_release(void)
{
    short *buttons;
    if (mouse_present()) {
        do {
            buttons = mouse_read_status();
            sys_idle();
        } while (*buttons);
    }
}

/* Waits for a click or a key.  With a mouse: first waits until the buttons are released, then until a key is
   pending or a button goes down; a key is then accepted (held-key state cleared, last key restored for the reader),
   a click is consumed by waiting for the release.  Without a mouse: just waits for and reads a key. */
extern int mouse_present(void), pf_key_pending(void), pf_key_get(void); extern short *mouse_read_status(void); extern void sys_idle(void), kbd_clear_held(void), kbd_restore_last_key(void);
void mouse_wait_click_or_key(void)
{
    short *buttons;
    if (mouse_present()) {
        do {
            buttons = mouse_read_status();
            sys_idle();
        } while (*buttons);
        while (!pf_key_pending() && !*mouse_read_status()) sys_idle();
        if (pf_key_pending()) {
            kbd_clear_held();
            kbd_restore_last_key();
        } else {
            do sys_idle(); while (*mouse_read_status());
        }
    } else pf_key_get();
}

unsigned char *g_mouse_rm_buf = 0;
unsigned g_mouse_rm_seg = 0;
unsigned short g_mouse_rm_sel = 0;
unsigned char g_mouse_pad_fd1a[6] = { 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
