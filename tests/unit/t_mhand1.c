/* Unit test (docs/REFACTOR.md, section 5.8 "direct callback tests"): the C mouse event handler of CODE.1 behind the
   driver callback stub, FUN_000150c0 of m150c0 (unmodified object), called as the stub a16060 calls it.  It only
   moves the cursor: when the cursor is shown (B000373ec_eu >= 1) and no page flip runs (DAT_0003097c == 0) and the
   position changed, it stores the new position, redraws the cursor through the module's own FUN_00015780 /
   FUN_000157dc and puts the clip rectangle back.  Callees outside m150c0 are counting stubs (drawing), the absolute
   device query FUN_000184e0 a fake.  Not a twin of CODE.2's FUN_00029d18 (t_mhand2.c). */
#include <stdio.h>
#include "t.h"
/* covers: FUN_000150c0 FUN_00015780 FUN_000157dc */
extern void FUN_000150c0(int ev, int shape, int y, int x, short *pos);
extern short B000373ec_eu, B000373e6_eu, B000373e8_eu, B000373ea_eu;
extern int DAT_0003097c;
struct MCUR { short shape, y, x, on; char img[522]; };
extern struct MCUR B000371d4_eu;
static int absolute;
int FUN_000184e0(void) { return absolute; }

static void ev(const char *name, int e, int shape, int cx, int dx, short *pos)
{
    t_stub_reset();
    FUN_000150c0(e, shape, cx, dx, pos);
    printf("%s: cursor shape=%d y=%d x=%d | drawn at %d,%d shape %d shown=%d stubs:", name, B000371d4_eu.shape, B000371d4_eu.y, B000371d4_eu.x,
           B000373e6_eu, B000373e8_eu, B000373ea_eu, B000373ec_eu);
    t_stub_report(); t_line("");
}

int main(void)
{
    static short dev[2] = { -0x1fc0, 0x1f80 };
    t_stub_counting = 1;
    B000373ec_eu = 0; ev("cursor hidden", 1, 1, 200, 100, dev);
    t_check("hidden: position not taken", B000371d4_eu.x, 0);
    B000371d4_eu.on = 1; B000373ec_eu = 1; DAT_0003097c = 1; ev("page flip running", 1, 1, 200, 100, dev); DAT_0003097c = 0;
    ev("move", 1, 2, 200, 100, dev);
    t_check("x = DX", B000371d4_eu.x, 100); t_check("y = CX / 2", B000371d4_eu.y, 100);
    t_check("cursor drawn at the new position", B000373e6_eu == 100 && B000373e8_eu == 100, 1);
    t_check("shown count back to 1", B000373ec_eu, 1);
    ev("same position, other buttons", 1, 3, 200, 100, dev); t_check("shape updated", B000371d4_eu.shape, 3);
    absolute = 1; ev("absolute device", 1, 0, 0, 0, dev); absolute = 0;
    return t_done();
}
