/* Unit test (docs/REFACTOR.md 6.4, step 3.2b): the SWIFT / Cyberman axes of CODE.2's mouse event handler on the real held-key
   list: pf_mouse_event_callback of m29c80 (src/engine/input/mouse.c) called as the driver stub calls it, with the axis events
   (mask bits 0x1000 y, 0x2000 x, 0x4000 z) and axis values in the device record, and the key functions of m40700
   (src/platform/dos/irq.c: pf_key_held_add / pf_key_held_remove, pf_key_is_down) linked, not faked as in t_mhand2.c.  A deflection
   beyond 1000 holds a cursor-pad key (y: 8 / 2, z: 9 / 7, x: 1 / 3), which requests the movement intent like a key press.
   Per case: the held list, the current and last key, and the intent the main loop sees after a key read (pf_key_is_down:
   step 3.2b applies the requests there).  The cursor is off (MOUSE.on = 0), the click queue push is a recording fake. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
#ifdef TEST_MODULAR
#include "pf_host.h"   /* step 3.13: the engine's services registered with the platform (as sys_register_hooks does) */
extern void mouse_on_event(int, int, int, int, short *), input_drain(void);
#endif
#include "fixes.h"
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): the handlers record into the input ring; the drain applies the logic functions (as
   sys_register_hooks sets it up with the switch) */
extern void input_rec_tick(void), input_rec_key(int), mouse_on_driver(int, int, int, int, short *), mouse_on_click(int, int, int, int, short *);
extern void input_set_appliers(void (*)(void), void (*)(int), void (*)(int, int, int, int, short *));
#endif
/* covers: pf_mouse_event_callback pf_key_held_add pf_key_held_remove pf_key_is_down */
#pragma aux pf_mouse_event_callback modify exact [eax gs];
extern void pf_mouse_event_callback(int ev, int btn, int x, int y, short *p);
extern int pf_key_is_down(int);
extern short g_move_intent_a, g_move_intent_b, g_mouse_pointer_mode;
extern unsigned char g_mouse[], g_ui_screen;
extern volatile unsigned char g_kbd_key, g_kbd_held_count; extern unsigned char g_kbd_last_move_key, g_kbd_held_keys[12];
#define MOUSEV (*(struct mouse_state *)g_mouse)

static char log_[200];
void ui_click_push(int a, int b, int c) { sprintf(log_ + strlen(log_), " push(%d,%d,%d)", a, b, c); }
int pf_mouse_is_swift(void) { return 1; }
void sys_poll_quit(void) { }

static void ev(const char *name, int e, short y, short x, short z)
{
    static short rec[6]; int k, down;
    rec[0] = 0; rec[1] = 0; rec[2] = 0; rec[3] = y; rec[4] = x; rec[5] = z; log_[0] = 0;
    pf_mouse_event_callback(e, 0, 0, 0, rec);
    down = pf_key_is_down(0x48);
    printf("%s (mask %x y %d x %d z %d):%s held", name, e, y, x, z, log_);
    for (k = 0; k < g_kbd_held_count && k < 12; k++) printf(" %02x", g_kbd_held_keys[k]);
    t_line(" | count=%d key=%02x last=%02x intent=%d,%d 8down=%d", g_kbd_held_count, g_kbd_key, g_kbd_last_move_key, g_move_intent_a, g_move_intent_b, down);
}

int main(void)
{
#ifdef TEST_MODULAR
#if FIX_B1123
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_mouse = mouse_on_driver; h.sync = input_drain; pf_set_host_ops(&h);
      input_set_appliers(0, 0, mouse_on_click); }
#else
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_mouse = mouse_on_event; h.sync = input_drain; pf_set_host_ops(&h); }
#endif
#endif
    t_stub_counting = 1;
    MOUSEV.on = 0; g_mouse_pointer_mode = 0; g_ui_screen = 1; g_kbd_held_count = 0; g_kbd_key = 0; g_kbd_last_move_key = 0;
    g_move_intent_a = -1; g_move_intent_b = 0;
    ev("y forward", 0x1000, -2000, 0, 0);
    ev("y forward again", 0x1000, -1500, 0, 0);
    ev("y centre", 0x1000, 0, 0, 0);
    ev("y back", 0x1000, 2000, 0, 0);
    ev("y just inside the dead zone", 0x1000, 1000, 0, 0);
    ev("y just outside", 0x1000, -1001, 0, 0);
    g_move_intent_a = -1;
    ev("z left (Home)", 0x4000, 0, 0, 2000);
    ev("z right (PgUp)", 0x4000, 0, 0, -2000);
    g_move_intent_a = -1;
    ev("x (End): no intent", 0x2000, 0, 2000, 0);
    ev("x (PgDn): no intent", 0x2000, 0, -2000, 0);
    ev("x centre", 0x2000, 0, 0, 0);
    g_move_intent_a = -1;
    ev("all three axes", 0x7000, -3000, 3000, 3000);
    ev("y and z centred, x held", 0x5000, 0, 3000, 0);
    ev("all centred", 0x7000, 0, 0, 0);
    ev("no axis bit", 0x0080, -3000, -3000, -3000);
    ev("buttons only", 0x0002, -3000, -3000, -3000);
    return t_done();
}
