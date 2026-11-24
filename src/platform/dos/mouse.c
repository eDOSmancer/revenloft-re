/* @modular CODE1 */
/* @fragment CODE1:m1cef0:4 */
#include "c1ail.h"
#include "c1eng.h"
#include "c1pf.h"
#include "pf_dos.h"
#include "c1snd.h"
/* Mouse driver interface (INT 33h) of the title / character creation program: reset and detection
   (including the SWIFT / Cyberman extension), pointer position and range, button status, and waiting for
   a click. Main entry points: mouse_reset, mouse_read_status, mouse_wait_click_or_key.
   Conventions: the pointer is addressed as (row, col) with the driver's vertical coordinate as the row
   (0..399) and the horizontal driver coordinate (0..639) divided by 2 as the column (0..319). */
#include <stdlib.h>
#include <i86.h>
/* @modular CODE2 */
#include "farproc.h"
/* @fragment CODE2:m43aa0:5 */
#include "c2ail.h"
#include "c2eng.h"
#include "c2pf.h"
#include "pf_dos.h"
#include "c2snd.h"
/* Mouse driver interface (int 33h, through DPMI real-mode calls and inline assembler): reset and detection, cursor
   position, coordinate ranges, button status, and the two "wait for the mouse" loops.  The status results are kept
   in g_mouse_status_*.  Entry points: mouse_reset, mouse_read_status, mouse_set_pos, mouse_wait_click_or_key. */
#define DPMI_RM_REGS_SIZE 0x32      /* sizeof(struct dpmi_rm_regs) */

#include <i86.h>
/* @fragment CODE1:m1cef0:5 CODE2:m43aa0:6 */
#include <string.h>
/* @fragment CODE1:m1cef0:6 */
/* Calls the real-mode interrupt 33h (mouse driver) through DPMI 0300h, with the real-mode register
   block `rm_regs` (struct dpmi_rm_regs, see g_dpmi_rm_regs) as input and output. */
void pf_rm_int33(void *rm_regs)
{
    union REGS regs; struct SREGS sregs;
    memset(&sregs, 0, sizeof sregs);
    regs.x.eax = 0x300;
    regs.x.ebx = 0x33;
    regs.x.ecx = 0;
    regs.x.edi = FP_OFF((void __far *)rm_regs);
    sregs.es = FP_SEG((void __far *)rm_regs);
    int386x(0x31, &regs, &regs, &sregs);
}
/* @fragment CODE2:m43aa0:7 */
#include <stdlib.h>
/* Issues real-mode interrupt 33h through DPMI function 0300h with the register block at rm_regs (a struct dpmi_rm_regs that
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
/* @modular CODE1 */
/* @fragment CODE1:m1cef0:8 */
/* @fragment CODE2:m43aa0:8 */

/* Asks the mouse driver for its "swift" extension (int 33h function 53C1h with es:dx pointing at the DOS buffer
   g_mouse_rm_buf, whose real-mode segment is the high word of g_mouse_rm_seg): returns true when the driver answers
   with ax = 1.  The driver then stores a value in the first byte of that buffer (see mouse_reset). */
/* @fragment CODE1:m1cef0:9 CODE2:m43aa0:9 */
extern struct dpmi_rm_regs g_dpmi_rm_regs;
/* @fragment CODE1:m1cef0:10 */
int mouse_query_swift(void) { memset(&g_dpmi_rm_regs, 0, 0x32); g_dpmi_rm_regs.eax = 0x53c1; g_dpmi_rm_regs.es = g_mouse_rm_seg >> 16; g_dpmi_rm_regs.edx = 0; pf_rm_int33(&g_dpmi_rm_regs); return g_dpmi_rm_regs.eax == 1; }
/* @fragment CODE2:m43aa0:10 */
int mouse_query_swift(void)
{
    memset(&g_dpmi_rm_regs, 0, DPMI_RM_REGS_SIZE);
    g_dpmi_rm_regs.eax = 0x53c1;
    g_dpmi_rm_regs.edx = 0;
    g_dpmi_rm_regs.es = g_mouse_rm_seg >> 16;
    pf_rm_int33(&g_dpmi_rm_regs);
    return g_dpmi_rm_regs.eax == 1;
}
/* @modular CODE1 CODE2 */
/* step 3.13: the no-mouse exit of mouse_reset shuts the sound down through the platform's host table
   (include/pf_host.h; the engine registers snd_sfx_shutdown, snd_music_shutdown) */
extern void pf_host_sfx_shutdown(void), pf_host_music_shutdown(void);
/* @fragment CODE1:m1cef0:11 */

/* STANDIN: the driver calls below are inline machine code (#pragma aux); the moves between the driver's
   registers and the C parameters / locals are coded as raw bytes (ebp-relative with 32-bit displacements,
   a form the pragma assembler does not produce). The locals ax, bx, cx, dy of the callers are therefore
   the slots those bytes write: they must keep their declaration order. */

/* Sound configuration block (SOUND.CFG, see g_cfg); only these two device words are used here. */
#include "records.h"
extern struct game_config *g_cfg;
extern void pf_dos_print(char *);
/* inline-pragma (machine code by nature; phase 5 replaces it per backend): int 33h fn 0, then mov [ebp-8], eax (installed flag -> ax);
   mov [ebp-0ch], ebx (button count -> bx) */
void ms_reset(void);
#pragma aux ms_reset = "mov eax, 0" "int 33h" 0x89 0x85 0xf8 0xff 0xff 0xff 0x89 0x9d 0xf4 0xff 0xff 0xff modify [eax ebx];
/* mov edx, [ebp+8] (row); mov ecx, [ebp+0ch] (col); col * 2; int 33h fn 4 */
void ms_setpos(void);
#pragma aux ms_setpos = 0x8b 0x95 0x08 0x00 0x00 0x00 0x8b 0x8d 0x0c 0x00 0x00 0x00 "shl ecx, 1" "mov eax, 4" "int 33h" modify [eax ecx edx];
/* int 33h fn 3, then mov [ebp-10h], bx (buttons -> bx); mov [ebp-8], dx (row -> dy); mov [ebp-0ch], cx (col * 2 -> cx) */
void ms_status(void);
#pragma aux ms_status = "mov eax, 3" "int 33h" 0x66 0x89 0x9d 0xf0 0xff 0xff 0xff 0x66 0x89 0x95 0xf8 0xff 0xff 0xff 0x66 0x89 0x8d 0xf4 0xff 0xff 0xff modify [eax ebx ecx edx];
/* mov ecx, [ebp+8] (lo); mov edx, [ebp+0ch] (hi); int 33h fn 7 (ms_yrange: fn 8) */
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
    volatile int ax, bx; struct game_config *cfg;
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
        if (cfg->device != 0x71) {
            if (cfg->sfx_present) pf_host_sfx_shutdown();
            pf_host_music_shutdown();
            if (ax) ail_shutdown(0);
        }
        irq_restore();
        exit(1);
    }
    return &g_mouse_present;
}
/* @fragment CODE2:m43aa0:11 */

/* mouse_reset and mouse_read_status: mouse driver reset and status (int 33h); twins of the CODE.1 routines.
   STANDIN: the moves between the driver's registers and the locals are byte-coded in the pragmas (32-bit
   displacement forms); "modify [esp]" gives the ebp frame; the locals the inline code writes are volatile. */

#include "records.h"
extern struct game_config *g_cfg;


/* inline-pragma (machine code by nature; phase 5 replaces it per backend): int 33h fn 0, then mov [ebp-4], eax (installed);
   mov [ebp-8], ebx (button_count) */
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
        struct game_config *config;
        pf_dos_print("No Mouse Installed.  Ravenloft requires a mouse to run.\r\n");
        config = g_cfg;
        installed = g_snd_music_ready | g_snd_sfx_ready;
        if (config->device != 0x71) {
            if (config->sfx_present) pf_host_sfx_shutdown();
            pf_host_music_shutdown();
            if (installed) ail_shutdown(0);
        }
        irq_restore();
        exit(1);
    }
    return &g_mouse_present;
}
/* @fragment CODE1:m1cef0:12 */

/* Moves the pointer to (row, col) when a mouse is present (INT 33h fn 4: DX = row, CX = col * 2).
   The arguments are read by the inline code from the stack frame. */
void mouse_set_pos(int row, int col)
{
    if (mouse_present()) ms_setpos();
}
/* @fragment CODE2:m43aa0:12 */

/* inline-pragma: mov eax, 4; xor ebx, ebx; add ecx, ecx (col * 2); int 33h - row in edx, col in ecx */
void mouse_setpos(int row, int col);
#pragma aux mouse_setpos = 0xb8 0x04 0x00 0x00 0x00 0x31 0xdb 0x01 0xc9 0xcd 0x33 parm [edx] [ecx] modify [eax ebx];
/* Puts the mouse cursor at screen row and column when a mouse is present (int 33h function 4; the column is doubled
   for the driver, whose horizontal range is twice the 320-pixel screen).  Note the argument order: row first. */
void mouse_set_pos(int row, int col) { if (mouse_present()) mouse_setpos(row, col); }
/* @fragment CODE1:m1cef0:13 */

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
/* @fragment CODE2:m43aa0:13 */

/* Reads the mouse state (int 33h function 3) when a mouse is present: g_mouse_status_buttons = button bits,
   g_mouse_status_col = driver x / 2 (screen column), g_mouse_status_row = y.  Returns the address of
   g_mouse_status_buttons (so callers can poll "*p" for any button down).
   STANDIN: the short casts keep this function from being expanded inline into mouse_wait_release and
   mouse_wait_click_or_key (21 expression nodes, over the inlining threshold of 20).  Kept in phase 4 (lane 4.D): it is
   not only a code-generation tie - expanded inline into a caller, the frame slots ms_status writes ([ebp-0ch] .. [ebp-4])
   would no longer be these three locals, so the casts stay until phase 5 replaces the pragma. */
/* inline-pragma: int 33h fn 3, then mov [ebp-0ch], bx (button_bits); mov [ebp-8], dx (mouse_y); mov [ebp-4], cx (mouse_x2) */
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
/* @fragment CODE1:m1cef0:14 */

/* Limits the horizontal range of the pointer to lo..hi (driver units, INT 33h fn 7) when a mouse is present. */
void mouse_set_range_x(int lo, int hi)
{
    if (mouse_present()) ms_xrange();
}
/* @fragment CODE2:m43aa0:14 */

/* inline-pragma: mov eax, 7 (mouse_yrange: 8); xor ebx, ebx; int 33h - lo in ecx, hi in edx */
void mouse_xrange(int lo, int hi);
#pragma aux mouse_xrange = 0xb8 0x07 0x00 0x00 0x00 0x31 0xdb 0xcd 0x33 parm [ecx] [edx] modify [eax ebx];
void mouse_yrange(int lo, int hi);
#pragma aux mouse_yrange = 0xb8 0x08 0x00 0x00 0x00 0x31 0xdb 0xcd 0x33 parm [ecx] [edx] modify [eax ebx];
/* Limits the horizontal mouse range to lo..hi (driver units) when a mouse is present (int 33h function 7). */
void mouse_set_range_x(int lo, int hi) { if (mouse_present()) mouse_xrange(lo, hi); }
/* @fragment CODE1:m1cef0:15 */

/* Limits the vertical range of the pointer to lo..hi (driver units, INT 33h fn 8) when a mouse is present. */
void mouse_set_range_y(int lo, int hi)
{
    if (mouse_present()) ms_yrange();
}
/* @fragment CODE2:m43aa0:15 */

/* Limits the vertical mouse range to lo..hi when a mouse is present (int 33h function 8). */
void mouse_set_range_y(int lo, int hi) { if (mouse_present()) mouse_yrange(lo, hi); }
/* @fragment CODE1:m1cef0:16 */

/* Waits until all mouse buttons are released, running the idle hook meanwhile. */
void mouse_wait_release(void)
{
    short *status;
    if (mouse_present()) do { status = mouse_read_status(); sys_idle(); } while (*status);
}
/* @fragment CODE2:m43aa0:16 */

/* Waits until all mouse buttons are up (polls the status, idling between polls); returns at once without a mouse. */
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
/* @fragment CODE1:m1cef0:17 */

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
/* @fragment CODE2:m43aa0:17 */

/* Waits for a click or a key.  With a mouse: first waits until the buttons are released, then until a key is
   pending or a button goes down; a key is then accepted (held-key state cleared, last key restored for the reader),
   a click is consumed by waiting for the release.  Without a mouse: just waits for and reads a key. */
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
/* @fragment CODE1:m1cef0:18 */

