/* Unit test (docs/REFACTOR.md 6.4, step 3.2a): the logic half of CODE.1's mouse event handler, mouse_on_event
   (src/engine/input/mouse.c), called directly with screen coordinates: row = DX, col = CX / 2 (what the C entry
   pf_mouse_event_callback passes on).  MODULAR-ONLY: made in phase 3.  Inputs, fakes and printed lines are those of
   t_mhand1.c, so the expected output is the reference's mhand1 output (tests/expected/code1/mhand1.txt) line for line.
   What t_mhand1.c says of pf_mouse_event_callback:  It only
   moves the cursor: when the cursor is shown (g_cursor_draw_depth >= 1) and no page flip runs (g_cursor_busy == 0) and the
   position changed, it stores the new position, redraws the cursor through the module's own cursor_hide /
   cursor_show and puts the clip rectangle back.  Callees outside m150c0 are counting stubs (drawing), the absolute
   device query pf_mouse_is_swift a fake.  Not a twin of CODE.2's FUN_00029d18 (t_mhand2.c). */
#include <stdio.h>
#include "t.h"
/* covers: mouse_on_event */
extern void mouse_on_event(int ev, int shape, int row, int col, short *pos);
extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;
extern int g_cursor_busy;
struct MCUR { short shape, y, x, on; char img[522]; };
extern struct MCUR g_cursor;
static int absolute;
int pf_mouse_is_swift(void) { return absolute; }

static void ev(const char *name, int e, int shape, int cx, int dx, short *pos)
{
    t_stub_reset();
    mouse_on_event(e, shape, dx, cx >> 1, pos);
    printf("%s: cursor shape=%d y=%d x=%d | drawn at %d,%d shape %d shown=%d stubs:", name, g_cursor.shape, g_cursor.y, g_cursor.x,
           g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons, g_cursor_draw_depth);
    t_stub_report(); t_line("");
}

int main(void)
{
    static short dev[2] = { -0x1fc0, 0x1f80 };
    t_stub_counting = 1;
    g_cursor_draw_depth = 0; ev("cursor hidden", 1, 1, 200, 100, dev);
    t_check("hidden: position not taken", g_cursor.x, 0);
    g_cursor.on = 1; g_cursor_draw_depth = 1; g_cursor_busy = 1; ev("page flip running", 1, 1, 200, 100, dev); g_cursor_busy = 0;
    ev("move", 1, 2, 200, 100, dev);
    t_check("x = DX", g_cursor.x, 100); t_check("y = CX / 2", g_cursor.y, 100);
    t_check("cursor drawn at the new position", g_cursor_drawn_x == 100 && g_cursor_drawn_y == 100, 1);
    t_check("shown count back to 1", g_cursor_draw_depth, 1);
    ev("same position, other buttons", 1, 3, 200, 100, dev); t_check("shape updated", g_cursor.shape, 3);
    absolute = 1; ev("absolute device", 1, 0, 0, 0, dev); absolute = 0;
    return t_done();
}
