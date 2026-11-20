/* @fragment CODE2:m43aa0:1 */
#include "farproc.h"
/* @fragment CODE1:m1cef0:1 CODE2:m43aa0:2 */
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
short g_mouse_status_row;
short g_mouse_status_col;
/* @fragment CODE1:m1cef0:2 */
short g_pad_00038a62;   /* no code references it */
/* @fragment CODE2:m43aa0:3 */
short g_mouse_unused;   /* no code references it */
/* @fragment CODE1:m1cef0:3 CODE2:m43aa0:4 */
short g_mouse_status_buttons;
short g_mouse_swift;
short g_mouse_button_count;
short g_mouse_present;
struct RMI g_dpmi_rm_regs;
/* BSS end */
/* @modular CODE1 */
#include "c1ail.h"
#include "c1eng.h"
#include "c1pf.h"
#include "c1snd.h"
#include <stdlib.h>
#include <i86.h>
#include <string.h>
void pf_rm_int33(void *rm_regs);
/* @fragment CODE1:m1cef0:7 */

/* Asks the driver for the SWIFT (Cyberman-type 3D mouse) extension: real-mode call with AX = 53C1h and
   the real-mode buffer g_mouse_rm_seg:0 in ES:DX. Returns non-zero if the driver answers with AX = 1.
   The answer data is left in the buffer g_mouse_rm_buf. */
void *memset(void *, int, unsigned); extern void pf_rm_int33(void *);
unsigned char *g_mouse_rm_buf = 0; unsigned g_mouse_rm_seg = 0; unsigned short g_mouse_rm_sel = 0;
/* @modular CODE2 */
#include "c2ail.h"
#include "c2eng.h"
#include "c2pf.h"
#include "c2snd.h"
#include <i86.h>
#include <string.h>
#include <stdlib.h>
void pf_rm_int33(void *rm_regs);
void *memset(void *, int, unsigned); extern void pf_rm_int33(void *); extern unsigned g_mouse_rm_seg;
#pragma pack(1)
struct RMI { int edi, esi, ebp, res, ebx, edx, ecx, eax; short flags, es, ds, fs, gs, ip, cs, sp, ss; };
#pragma pack()
extern struct RMI g_dpmi_rm_regs;
extern unsigned char *g_mouse_rm_buf; extern unsigned short g_mouse_rm_sel;
extern int mouse_present(void); extern short g_mouse_status_buttons, g_mouse_status_col, g_mouse_status_row;
extern short g_mouse_status_buttons, g_mouse_status_col, g_mouse_status_row; extern int mouse_present(void);
short *mouse_read_status(void);
extern int mouse_present(void); extern short *mouse_read_status(void); extern void sys_idle(void);
extern int mouse_present(void), pf_key_pending(void), pf_key_get(void); extern short *mouse_read_status(void); extern void sys_idle(void), kbd_clear_held(void), kbd_restore_last_key(void);
/* @fragment CODE2:m43aa0:18 */

unsigned char *g_mouse_rm_buf = 0;
unsigned g_mouse_rm_seg = 0;
unsigned short g_mouse_rm_sel = 0;
unsigned char g_mouse_pad_fd1a[6] = { 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
/* @modular CODE1 */
#pragma pack(1)
struct RMI { int edi, esi, ebp, reserved, ebx, edx, ecx, eax; short flags, es, ds, fs, gs, ip, cs, sp, ss; };
#pragma pack()
extern struct RMI g_dpmi_rm_regs;
