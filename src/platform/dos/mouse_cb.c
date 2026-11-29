/* @modular CODE1 CODE2 */
/* mouse_cb.c - C reference implementation of the mouse driver callback pf_mouse_callback_stub (CODE.1
   src/platform/dos/mouse_cb.asm, a16060; CODE.2 the mouse part of src/engine/gfx/x86/misc.asm, a373e7) and its two
   local helpers (save / restore of the VGA state).  Compiled and linked only in the IMPL=c configuration (cref line
   of link/modular/<PROG>/order.txt; docs/refactor/phase3-rules.md section 8; step 4.C1); the assembler stays the DOS
   default.  Certified by the test mcb (both programs) with the expected files captured from the assembler
   (docs/refactor/cref.csv).
   C: the re-entry guard, the save of the 0x55 bytes of the video module's state to the bottom of the private stack
   and of the sequencer / graphics controller registers (index, map mask, mode, read map: the same port accesses in
   the same order), the call of the game's handler with the driver's registers, the restore.
   Machine code by nature, written as inline sequences (#pragma aux): the entry and exit of a far callback that the
   extender enters with the driver's registers (flags, the general and the segment registers saved, cld, DS from
   __GETDS, ES = DS; at the end their restore and the far return) and the switch to the private stack and back (SS
   and ESP; CODE.1 with interrupts off from the switch to the far return, as its assembler: the handler runs with
   IF = 0 there).  C cannot express either: a C function returns near, keeps neither flags nor segment registers, and
   its frame lies on the stack it is entered on.  So the function is declared to change every general register and
   gs (no prologue: the entry sequence is its first instruction), its compiled code uses only edi (the address
   operand of the sequences) up to the call, and the driver's eax, ebx, ecx, edx and esi reach the handler call
   unchanged through empty sequences (value [eax] ...) and the register parameters of dispatch.  Not kept: the
   assembler's copy of eax in the first dword of the private stack during the switch (the state save overwrites it).
   The module's data (busy flag, saved registers, the private stack) stays in the assembler object (s_* labels).
   No host equivalent: on a host the platform delivers mouse events by calling the handler. */
#include <conio.h>
/* @modular CODE1 */
#include "c1xref.h"
#define SAVED_MAP_MASK s_mouse_cb_saved_map_mask
#define SAVED_READ_MAP s_mouse_cb_saved_read_map
/* @modular CODE2 */
#include "c2xref.h"
#define SAVED_MAP_MASK s_mouse_cb_saved_seq_mask
#define SAVED_READ_MAP s_mouse_cb_saved_gc_readmap
/* @modular CODE1 CODE2 */

/* entry of the far callback: pushfd, pushad, push ds / es / fs / gs, cld; then __GETDS loads DS, and ES = DS */
void cb_enter(void);
#pragma aux cb_enter = 0x9c 0x60 0x1e 0x06 0x0f 0xa0 0x0f 0xa8 0xfc modify exact [];
void cb_es_ds(void);
#pragma aux cb_es_ds = 0x1e 0x07 modify exact [];
extern void __GETDS(void);
#pragma aux __GETDS "*" modify exact [];

/* the driver's registers as the entry left them (no code) */
unsigned long cb_eax(void);
#pragma aux cb_eax = "" value [eax] modify exact [];
unsigned long cb_ebx(void);
#pragma aux cb_ebx = "" value [ebx] modify exact [];
unsigned long cb_ecx(void);
#pragma aux cb_ecx = "" value [ecx] modify exact [];
unsigned long cb_edx(void);
#pragma aux cb_edx = "" value [edx] modify exact [];
unsigned long cb_esi(void);
#pragma aux cb_esi = "" value [esi] modify exact [];

/* mov [edi], ss / mov [edi], esp: the caller's stack */
void cb_save_ss(unsigned short *at);
#pragma aux cb_save_ss = 0x8c 0x17 parm [edi] modify exact [];
void cb_save_esp(unsigned long *at);
#pragma aux cb_save_esp = 0x89 0x27 parm [edi] modify exact [];
/* the private stack: (CODE.1: cli,) push ds, pop ss, mov esp, edi */
/* @modular CODE1 */
void cb_private_stack(unsigned char *top);
#pragma aux cb_private_stack = 0xfa 0x1e 0x17 0x89 0xfc parm [edi] modify exact [];
/* @modular CODE2 */
void cb_private_stack(unsigned char *top);
#pragma aux cb_private_stack = 0x1e 0x17 0x89 0xfc parm [edi] modify exact [];
/* @modular CODE1 CODE2 */
/* back to the caller's stack: mov esp, [edi] / mov ss, [edi] */
void cb_load_esp(unsigned long *at);
#pragma aux cb_load_esp = 0x8b 0x27 parm [edi] modify exact [];
void cb_load_ss(unsigned short *at);
#pragma aux cb_load_ss = 0x8e 0x17 parm [edi] modify exact [];
/* exit of the far callback: pop gs / fs / es / ds, popad, popfd, retf */
void cb_leave(void);
#pragma aux cb_leave = 0x0f 0xa9 0x0f 0xa1 0x07 0x1f 0x61 0x9d 0xcb modify exact [];

/* L_00016060 / L_000377f0: the state block and the chip registers the cursor drawing may change */
static void save_vga(void)
{
    int k;
    for (k = 0x54; k >= 0; k--) s_mouse_cb_stack[k] = (&g_vga_state)[k];
    s_mouse_cb_saved_seq_index = (unsigned char)inp(0x3c4);
    outp(0x3c4, 2);
    SAVED_MAP_MASK = (unsigned char)inp(0x3c5);
    s_mouse_cb_saved_gc_index = (unsigned char)inp(0x3ce);
    outp(0x3ce, 5);
    s_mouse_cb_saved_gc_mode = (unsigned char)inp(0x3cf);
    outp(0x3ce, 4);
    SAVED_READ_MAP = (unsigned char)inp(0x3cf);
}

/* L_000160b4 / L_00037844: the state block back, then map mask and sequencer index, mode, read map and the graphics
   controller index */
static void restore_vga(void)
{
    int k;
    for (k = 0x54; k >= 0; k--) (&g_vga_state)[k] = s_mouse_cb_stack[k];
    outpw(0x3c4, (unsigned short)((unsigned)SAVED_MAP_MASK << 8 | 2));
    outp(0x3c4, s_mouse_cb_saved_seq_index);
    outpw(0x3ce, (unsigned short)((unsigned)s_mouse_cb_saved_gc_mode << 8 | 5));
    outpw(0x3ce, (unsigned short)((unsigned)SAVED_READ_MAP << 8 | 4));
    outp(0x3ce, s_mouse_cb_saved_gc_index);
}

/* on the private stack: the handler gets the event mask, the buttons, the driver's cx and dx and the linear address
   of the real-mode segment in si */
static void dispatch(unsigned long ev, unsigned long btn, unsigned long cx, unsigned long dx, unsigned long si);
#pragma aux dispatch parm [eax] [ebx] [ecx] [edx] [esi];
static void dispatch(unsigned long ev, unsigned long btn, unsigned long cx, unsigned long dx, unsigned long si)
{
    save_vga();
    pf_mouse_event_callback((int)ev, (int)btn, (int)cx, (int)dx, (short *)((si & 0xffffUL) << 4));
    restore_vga();
}

/* the callback: its entry and exit sequences keep every register, so the compiled code need not */
void pf_mouse_callback_stub(void);
#pragma aux pf_mouse_callback_stub modify exact [eax ebx ecx edx esi edi gs];
void pf_mouse_callback_stub(void)
{
    cb_enter();
    __GETDS();
    cb_es_ds();
    if (s_mouse_cb_busy == 0) {
        s_mouse_cb_busy = 1;
        cb_save_ss(&s_mouse_cb_saved_ss);
        cb_save_esp(&s_mouse_cb_saved_esp);
        cb_private_stack(s_mouse_cb_stack_top);
        dispatch(cb_eax(), cb_ebx(), cb_ecx(), cb_edx(), cb_esi());
        cb_load_esp(&s_mouse_cb_saved_esp);
        cb_load_ss(&s_mouse_cb_saved_ss);
        s_mouse_cb_busy = 0;
    }
    cb_leave();
}
