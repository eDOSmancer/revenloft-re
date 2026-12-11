/* Fix test (phase 6, lane 6.H; docs/fixes.md FIX_B1131), CODE.2: the game pad's sticks, the pure parts.
   The platform's shaping (include/pf_pad.h pf_pad_shape, pf_pad_from_raw): a raw axis -32768 .. 32767 to
   -1024 .. 1024 - 0 inside the dead zone, linear from its edge (1 just outside) to 1024 at the raw maximum, -32768
   saturating at -1024; the dead zone clamped to 0 .. 32766; the triggers never negative and also the buttons LT / RT
   from half way (512).  The game's stick mapping (src/game/ui/movepanel.c pad_move_map): the left stick's dominant axis
   (forward on a tie, the other axis taking over only when it leads by 128), forward = ly * fwd / 1024, strafe =
   lx * strafe / 1024, turn = rx * turn / 1024 (C division: toward 0), the sticks saturating at 1024; in step movement a
   stick acts at its edge only (the full speed with its sign) and again after it came back to the centre; and the main
   loop's merge (pad_move_input): the forward speed added to the mouse look's and kept within +-0xa0, the turn added, the
   sidestep set, a value the stick does not give leaving the global alone, step movement from g_opt_step_movement.
   Native builds only (manifest option native).  Expected values written by hand (tests/expected-fix/code2/fx1131p.txt).
   covers: pad_move_map pad_move_input */
#include <stdio.h>
#include "fixes.h"
#include "t.h"
#include "pf_pad.h"
extern int pad_move_map(int *st, int lx, int ly, int rx, int step, int fwd, int turn, int strafe, int delay, int repeat, int *out);
extern int pad_move_input(int lx, int ly, int rx, int fwd, int turn, int strafe, int delay, int repeat);
extern int g_move_forward, g_move_turn, g_move_strafe, g_pad_move_state[3];
extern unsigned char g_opt_step_movement;

static void shape(int raw, int dz) { t_line("shape raw %6d dz %5d -> %5d", raw, dz, pf_pad_shape(raw, dz)); }
static int st[3];
static void map(const char *what, int lx, int ly, int rx, int step)
{
    int out[3], on = pad_move_map(st, lx, ly, rx, step, 120, 160, 160, 0, 0, out);
    t_line("map %-14s %5d %5d %5d step %d: on %d fwd %4d turn %4d strafe %4d axis %d", what, lx, ly, rx, step, on, out[0], out[1], out[2], st[0]);
}
static void input(const char *what, int mf, int mt, int ms, int lx, int ly, int rx)
{
    g_move_forward = mf; g_move_turn = mt; g_move_strafe = ms;
    pad_move_input(lx, ly, rx, 120, 160, 160, 0, 0);
    t_line("input %-12s mouse %4d %4d %4d stick %5d %5d %5d: fwd %4d turn %4d strafe %4d", what, mf, mt, ms, lx, ly, rx, g_move_forward, g_move_turn, g_move_strafe);
}

int main(void)
{
    struct pf_pad p; int raw[6] = { 0, 0, 0, 0, 0, 0 }; int out[3];
    t_check("fix.B1131 switch on", FIX_B1131, 1);
    shape(0, 8000); shape(8000, 8000); shape(-8000, 8000); shape(8001, 8000); shape(-8001, 8000);
    shape(20383, 8000); shape(32767, 8000); shape(-32767, 8000); shape(-32768, 8000);
    shape(16384, 0); shape(1, 0); shape(-1, 0); shape(100, -5); shape(32767, 40000); shape(32766, 40000);
    raw[PF_PAD_LX] = -32768; raw[PF_PAD_LY] = 4000; raw[PF_PAD_LTRIG] = -200; raw[PF_PAD_RTRIG] = 20383;
    pf_pad_from_raw(&p, raw, PF_PAD_A | PF_PAD_LT, 8000);
    t_line("raw present %d axes %d %d %d %d %d %d buttons %05x", p.present, p.axis[0], p.axis[1], p.axis[2], p.axis[3], p.axis[4], p.axis[5], p.buttons);
    raw[PF_PAD_RTRIG] = 20382; raw[PF_PAD_LTRIG] = 32767;
    pf_pad_from_raw(&p, raw, PF_PAD_RT, 8000);
    t_line("raw present %d axes %d %d %d %d %d %d buttons %05x", p.present, p.axis[0], p.axis[1], p.axis[2], p.axis[3], p.axis[4], p.axis[5], p.buttons);
    raw[PF_PAD_RTRIG] = 20384; raw[PF_PAD_LTRIG] = 0;
    pf_pad_from_raw(&p, raw, 0, 8000);
    t_line("raw present %d axes %d %d %d %d %d %d buttons %05x", p.present, p.axis[0], p.axis[1], p.axis[2], p.axis[3], p.axis[4], p.axis[5], p.buttons);
    map("centre", 0, 0, 0, 0);
    map("ahead", 0, -1024, 0, 0);
    map("half.ahead", 0, -512, 0, 0);
    map("back", 0, 1024, 0, 0);
    map("turn.half", 0, 0, 512, 0);
    map("turn.left", 0, 0, -1024, 0);
    map("both", 0, -1024, 1024, 0);
    map("centre", 0, 0, 0, 0);
    map("strafe.right", 1024, 0, 0, 0);
    map("strafe.left", -1024, 0, 0, 0);
    map("centre", 0, 0, 0, 0);
    map("diag.x", 700, -600, 0, 0);         /* from the centre: the larger axis (x) */
    map("centre", 0, 0, 0, 0);
    map("fwd.first", 0, -800, 0, 0);
    map("hyst.keep", 700, -600, 0, 0);      /* 700 > 600 but not by 128: forward stays */
    map("hyst.over", 800, -600, 0, 0);      /* 800 > 728: strafe */
    map("hyst.keep2", 650, -700, 0, 0);     /* 700 < 778: strafe stays */
    map("hyst.back", 500, -700, 0, 0);      /* 700 > 628: forward */
    map("centre", 0, 0, 0, 0);
    map("tie", 600, -600, 0, 0);            /* forward on a tie */
    map("centre", 0, 0, 0, 0);
    map("saturate", 0, -5000, 9000, 0);
    map("saturate.neg", -9000, 0, -9000, 0);
    map("centre", 0, 0, 0, 0);
    { int on = pad_move_map(st, 0, -1024, 1024, 0, 60, -160, 0, 0, 0, out);
      t_line("map scales 60 -160 0: on %d fwd %d turn %d strafe %d", on, out[0], out[1], out[2]); }
    map("centre", 0, 0, 0, 0);
    map("step.edge", 0, -300, 0, 1);
    map("step.held", 0, -1024, 0, 1);
    map("step.held2", 0, -50, 0, 1);
    map("step.centre", 0, 0, 0, 1);
    map("step.again", 0, 200, 0, 1);
    map("step.centre", 0, 0, 0, 1);
    map("step.turn", 0, 0, 10, 1);
    map("step.turnheld", 0, 0, 1024, 1);
    map("step.turnback", 0, 0, 0, 1);
    map("step.turnleft", 0, 0, -10, 1);
    map("step.strafe", -900, -100, 0, 1);    /* the left stick's edge (the right stick back in the centre) */
    map("step.both.held", -900, -100, -10, 1);   /* the left stick held, the right one's edge */
    map("step.centre", 0, 0, 0, 1);
    map("step.diag.hyst", 100, -900, 0, 1); /* forward at the edge */
    map("step.diag.over", 900, -100, 0, 1); /* the axis changes while held: no new step */
    map("step.centre", 0, 0, 0, 1);
    g_opt_step_movement = 0; g_pad_move_state[0] = g_pad_move_state[1] = g_pad_move_state[2] = 0;
    input("idle", -30, 12, 0, 0, 0, 0);
    input("add", -100, 40, 0, 0, -1024, 1024);
    input("clamp.back", 100, 0, 0, 0, 1024, 0);
    input("strafe", -50, 0, 0, 1024, 0, 0);
    input("turn.only", 0, 0, 0, 0, 0, -512);
    input("centre", 0, 0, 0, 0, 0, 0);
    g_opt_step_movement = 1;
    input("step.edge", 0, 0, 0, 0, -1024, 0);
    input("step.held", 0, 0, 0, 0, -1024, 0);
    input("step.turn", 0, 0, 0, 0, -1024, 600);
    g_opt_step_movement = 0;
    return t_done();
}
