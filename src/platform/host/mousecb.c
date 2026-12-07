/* @modular CODE1 CODE2 */
/* mousecb.c - the mouse driver's callback in the host build (docs/REFACTOR.md 6.6, "Status: 5.C"): what the DOS
   backend's stub pf_mouse_callback_stub (src/platform/dos/mouse_cb.c, C reference of the assembler) does once the
   extender has entered it, without the machine code that C cannot express (far entry and return, the segment
   registers, the private stack): the re-entry guard, the save of the 85 bytes of the video module's state and of the
   VGA registers the cursor drawing may change (sequencer index and map mask, graphics controller index, mode and read
   map, in the stub's order), the call of the game's handler with the driver's registers (event mask, buttons, CX and
   DX, the linear address of the real-mode segment in SI), the restore.  Not a module of the DOS programs (no line of
   link/modular/<PROG>/order.txt); the host build links it in place of mouse_cb.c (tools/port/hostprog.py) and the host
   stand-in of the fake driver's far call (tools/port/host/fire.c) calls it. */
#include <conio.h>
/* the video module's state: the raster op byte g_vga_state and the 84 bytes behind it (src/platform/video/vga_modex.c;
   lane 5.M: declared as the 85-byte block the guard saves - read through the first byte's address, UBSan's object-size
   check found 84 bytes read behind a one-byte object) */
extern unsigned char g_vga_state[0x55];
extern void pf_mouse_event_callback(int event, int buttons, int cx, int dx, short *extra);
void pf_mouse_callback_host(int ax, int bx, int cx, int dx, int si)
{
    static int busy; unsigned char state[0x55], seq_index, map_mask, gc_index, gc_mode, read_map; int k;
    if (busy) return;
    busy = 1;
    for (k = 0x54; k >= 0; k--) state[k] = g_vga_state[k];
    seq_index = (unsigned char)inp(0x3c4); outp(0x3c4, 2); map_mask = (unsigned char)inp(0x3c5);
    gc_index = (unsigned char)inp(0x3ce); outp(0x3ce, 5); gc_mode = (unsigned char)inp(0x3cf);
    outp(0x3ce, 4); read_map = (unsigned char)inp(0x3cf);
    pf_mouse_event_callback(ax, bx, cx, dx, (short *)(((unsigned long)si & 0xffffUL) << 4));
    for (k = 0x54; k >= 0; k--) g_vga_state[k] = state[k];
    outpw(0x3c4, (unsigned)map_mask << 8 | 2); outp(0x3c4, seq_index);
    outpw(0x3ce, (unsigned)gc_mode << 8 | 5); outpw(0x3ce, (unsigned)read_map << 8 | 4); outp(0x3ce, gc_index);
    busy = 0;
}
