/* TWIN TEST (on CODE.1: a16060, FUN_00016104).
   Interrupt-level test (docs/REFACTOR.md, section 5.8): the mouse driver callback of CODE.2, the stub
   pf_mouse_callback_stub of the unmodified object build/CODE2/cc/A373E7.OBJ, entered through tests/fix/fire_mcb.asm with
   chosen register values.  The C handler it calls (pf_mouse_event_callback of m29c80) is the fake below, which records what
   arrives; everything else the object imports is a generated stub (none may be called).
   Checked: the argument mapping, the private stack, the re-entry guard, that the 0x55 bytes of video-module state
   are saved before and put back after the handler, and that every register comes back unchanged.
   Added for the C reference (step 4.C1, reference first): the VGA registers the stub saves and restores around the
   handler (sequencer index and map mask, graphics controller index, mode and read map: set before the event, changed
   by the handler, read back after), the interrupt flag the handler runs with (CODE.1 clears it for the private stack,
   CODE.2 does not), and the flags after the return (the stub restores them). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include "t.h"
/* covers: pf_mouse_callback_stub */

extern void fire_mouse(int ax, int bx, int cx, int dx, int si);
extern int reg_after[7];
unsigned char g_vga_state[0x55];           /* fake: the video module's state record (clip rectangle, page ...) */

static int calls, got[5], nested_calls; static char *in_handler_sp, *main_sp; static int state_seen_ok;
static unsigned long handler_flags;
unsigned long get_flags(void);
#pragma aux get_flags = 0x9c 0x58 value [eax];

void pf_mouse_event_callback(int ev, int btn, int cx, int dx, int si)        /* fake of the game's mouse event handler */
{
    char local; int k, ok = 1;
    calls++; got[0] = ev; got[1] = btn; got[2] = cx; got[3] = dx; got[4] = si; in_handler_sp = &local;
    for (k = 0; k < 0x55; k++) if (g_vga_state[k] != (unsigned char)(k * 3 + 1)) ok = 0;
    state_seen_ok = ok;
    memset(g_vga_state, 0xee, sizeof g_vga_state);               /* what drawing the cursor would do to the state */
    if (calls == 1) {
        handler_flags = get_flags();
        outp(0x3c4, 2); outp(0x3c5, 0x0f); outp(0x3ce, 5); outp(0x3cf, 0x00); outp(0x3ce, 4); outp(0x3cf, 3);  /* the cursor drawing's */
        fire_mouse(1, 0, 5, 5, 0); nested_calls = calls - 1;                  /* an event during the handler */
    }
}

int main(void)
{
    char here; int k, ok; long d;
    unsigned long fl0, fl1; int seq_index, gc_index, map_mask, gc_mode, read_map;
    t_stub_counting = 1; main_sp = &here;
    for (k = 0; k < 0x55; k++) g_vga_state[k] = (unsigned char)(k * 3 + 1);
    outp(0x3c4, 2); outp(0x3c5, 0x03); outp(0x3ce, 5); outp(0x3cf, 0x10); outp(0x3ce, 4); outp(0x3cf, 2);   /* the program's */
    outp(0x3ce, 6); outp(0x3c4, 4);
    fl0 = get_flags();
    fire_mouse(0x12340002, 0x00050001, 0x00070140, 0x000900c8, 0xabcd1234);
    fl1 = get_flags();
    seq_index = inp(0x3c4); gc_index = inp(0x3ce);
    outp(0x3c4, 2); map_mask = inp(0x3c5); outp(0x3ce, 5); gc_mode = inp(0x3cf); outp(0x3ce, 4); read_map = inp(0x3cf);
    outp(0x3ce, 4); outp(0x3cf, 0);                                          /* text mode's read map */
    t_check("handler calls", calls, 1);
    t_check("argument 1 = EAX (event mask)", got[0], 0x12340002);
    t_check("argument 2 = EBX (buttons)", got[1], 0x00050001);
    t_check("argument 3 = ECX", got[2], 0x00070140);
    t_check("argument 4 = EDX", got[3], 0x000900c8);
    t_check("argument 5 = (SI & 0xffff) << 4", got[4], 0x12340);
    d = in_handler_sp - main_sp; if (d < 0) d = -d;
    t_check("handler ran outside the 16 KB program stack", d > 0x4000L, 1);
    t_check("event during the handler ignored (guard)", nested_calls, 0);
    t_check("handler saw the state as it was", state_seen_ok, 1);
    ok = 1; for (k = 0; k < 0x55; k++) if (g_vga_state[k] != (unsigned char)(k * 3 + 1)) ok = 0;
    t_check("video state put back after the handler", ok, 1);
    t_check("EAX preserved", reg_after[0], 0x12340002); t_check("EBX preserved", reg_after[1], 0x00050001);
    t_check("ECX preserved", reg_after[2], 0x00070140); t_check("EDX preserved", reg_after[3], 0x000900c8);
    t_check("ESI preserved", reg_after[4], (long)0xabcd1234); t_check("EDI preserved", reg_after[5], 0x11223344);
    t_check("EBP preserved", reg_after[6], 0x55667788);
    fire_mouse(8, 2, 100, 50, 0);
    t_check("second event: handler calls", calls, 2); t_check("second event: buttons", got[1], 2);
    for (k = 0, ok = 0; k < t_stub_count; k++) ok += t_stub_hits[k];
    t_check("calls into other stubs", ok, 0);
    t_check("sequencer index put back", seq_index, 4); t_check("map mask put back", map_mask, 3);
    t_check("graphics controller index put back", gc_index, 6); t_check("graphics mode put back", gc_mode, 0x10);
    t_check("read map put back", read_map, 2);
    t_line("handler ran with IF=%lu (DF=%lu)", (handler_flags >> 9) & 1, (handler_flags >> 10) & 1);
    t_check("flags after the return (IF, DF)", (int)((fl1 ^ fl0) & 0x600), 0);
    return t_done();
}
