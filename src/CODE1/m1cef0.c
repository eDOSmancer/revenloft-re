/* @fragment CODE1:m1cef0:1 */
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
#include "c1ail.h"
#include "c1eng.h"
#include "c1pf.h"
#include "c1snd.h"
/* Mouse driver interface (INT 33h) of the title / character creation program: reset and detection
   (including the SWIFT / Cyberman extension), pointer position and range, button status, and waiting for
   a click. Main entry points: mouse_reset, mouse_read_status, mouse_wait_click_or_key.
   Conventions: the pointer is addressed as (row, col) with the driver's vertical coordinate as the row
   (0..399) and the horizontal driver coordinate (0..639) divided by 2 as the column (0..319). */
#include <stdlib.h>
#include <i86.h>
#include <string.h>
/* Calls the real-mode interrupt 33h (mouse driver) through DPMI 0300h, with the real-mode register
   block `rm_regs` (struct RMI, see g_dpmi_rm_regs) as input and output. */
void pf_rm_int33(void *rm_regs)
{
    union REGS regs; struct SREGS sregs;
    memset(&sregs, 0, sizeof sregs);
    regs.x.eax = 0x300;
    regs.x.ebx = 0x33;
    regs.x.ecx = 0;
    regs.x.edi = (unsigned)rm_regs;
    sregs.es = FP_SEG((void __far *)rm_regs);
    int386x(0x31, &regs, &regs, &sregs);
}

/* Asks the driver for the SWIFT (Cyberman-type 3D mouse) extension: real-mode call with AX = 53C1h and
   the real-mode buffer g_mouse_rm_seg:0 in ES:DX. Returns non-zero if the driver answers with AX = 1.
   The answer data is left in the buffer g_mouse_rm_buf. */
void *memset(void *, int, unsigned); extern void pf_rm_int33(void *);
unsigned char *g_mouse_rm_buf = 0; unsigned g_mouse_rm_seg = 0; unsigned short g_mouse_rm_sel = 0;
struct RMI { int edi, esi, ebp, reserved, ebx, edx, ecx, eax; short flags, es, ds, fs, gs, ip, cs, sp, ss; };
extern struct RMI g_dpmi_rm_regs;
int mouse_query_swift(void) { memset(&g_dpmi_rm_regs, 0, 0x32); g_dpmi_rm_regs.eax = 0x53c1; g_dpmi_rm_regs.es = g_mouse_rm_seg >> 16; g_dpmi_rm_regs.edx = 0; pf_rm_int33(&g_dpmi_rm_regs); return g_dpmi_rm_regs.eax == 1; }

/* STANDIN: the driver calls below are inline machine code (#pragma aux); the moves between the driver's
   registers and the C parameters / locals are coded as raw bytes (ebp-relative with 32-bit displacements,
   a form the pragma assembler does not produce). The locals ax, bx, cx, dy of the callers are therefore
   the slots those bytes write: they must keep their declaration order. */

/* Sound configuration block (SOUND.CFG, see g_cfg); only these two device words are used here. */
extern struct snd_config { char unk_00[8]; short unk_08; char unk_0a[0xa]; short unk_14; } *g_cfg;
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

/* Resets the mouse driver (INT 33h fn 0) and records presence (g_mouse_present) and button count. With a
   mouse, allocates a 0x40-byte DOS buffer and tests for the SWIFT extension (g_mouse_swift = first byte
   of the answer; the buffer is freed again when there is none). Without a mouse: prints "No Mouse
   Installed.  Ravenloft requires a mouse to run.", shuts down sound and the interrupt handlers (unless
   the device word at config +8 is 0x71, apparently "no sound device") and exits with code 1.
   Returns the address of the mouse record (g_mouse_present). */
short *mouse_reset(void)
{
    volatile int ax, bx; struct snd_config *cfg;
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
        if (cfg->unk_08 != 0x71) {
            if (cfg->unk_14) snd_sfx_shutdown();
            snd_music_shutdown();
            if (ax) ail_shutdown(0);
        }
        irq_restore();
        exit(1);
    }
    return &g_mouse_present;
}

/* Moves the pointer to (row, col) when a mouse is present (INT 33h fn 4: DX = row, CX = col * 2).
   The arguments are read by the inline code from the stack frame. */
void mouse_set_pos(int row, int col)
{
    if (mouse_present()) ms_setpos();
}

/* Reads the mouse status (INT 33h fn 3) when a mouse is present: button bits into g_mouse_status_buttons,
   the driver's vertical position into g_mouse_status_row and the horizontal one divided by 2 into
   g_mouse_status_col. Returns the address of the record (its first word is the button bits, so the result
   is non-zero while a button is held). bx, cx, dy stand for the driver output registers. */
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

/* Limits the horizontal range of the pointer to lo..hi (driver units, INT 33h fn 7) when a mouse is present. */
void mouse_set_range_x(int lo, int hi)
{
    if (mouse_present()) ms_xrange();
}

/* Limits the vertical range of the pointer to lo..hi (driver units, INT 33h fn 8) when a mouse is present. */
void mouse_set_range_y(int lo, int hi)
{
    if (mouse_present()) ms_yrange();
}

/* Waits until all mouse buttons are released, running the idle hook meanwhile. */
void mouse_wait_release(void)
{
    short *status;
    if (mouse_present()) do { status = mouse_read_status(); sys_idle(); } while (*status);
}

/* Waits for a click or a key press: first waits until all buttons are released, then until a button goes
   down or a key is pending; a key press is consumed into the "last key" state, a click is waited out
   until the button is released again. Without a mouse it just waits for a key. */
void mouse_wait_click_or_key(void)
{
    short *status;
    if (mouse_present()) {
        do { status = mouse_read_status(); sys_idle(); } while (*status);
        while (!pf_key_pending() && !*mouse_read_status()) sys_idle();
        if (pf_key_pending()) { kbd_clear_held(); kbd_restore_last_key(); }
        else do sys_idle(); while (*mouse_read_status());
    } else pf_key_get();
}

