/* Fix test (phase 6, lane 6.G; docs/fixes.md FIX_B1130), CODE.2: the camera of the frames between two world steps.
   view_pose_lerp (src/engine/view/scene.c): the pose frac / 0x10000 of the way from a to b - the position in 16.16, the
   facing in whole degrees the short way round, rounded to the nearest degree (a half degree away from a), wrapped into
   0 .. 359; frac 0 is a, 0x10000 is b, more than 0x10000 counts as 0x10000.  The game's record of the steps' poses
   (src/game/world/frame.c): world_pose_before at the start of a step (world_clock_begin), world_present_step at its end
   (world_clock_end; here with presenting 0: the pose is kept, nothing drawn) and world_present_pose(frac), the pose a
   frame at frac shows - from the last step's pose to this one's when the party walked or turned (at most one cell along
   each axis, at most 90 degrees), else a cut (the new pose at every frac): the first step, a teleport or a level_enter
   (g_view_pose_cuts), another level, the party moved between two steps (a load, a click, a story scene), a longer move, a
   turn of more than 90 degrees; a blocked walk keeps the pose (nothing slides).  Native builds only (manifest option
   native): the DOS builds compile the original text with the switch on.  Expected values written by hand
   (tests/expected-fix/code2/fx1130p.txt) from those rules.
   covers: view_pose_lerp world_pose_is_motion world_pose_before world_present_step world_present_pose */
#include <stdio.h>
#include "fixes.h"
#include "t.h"
#include "state.h"
T_STATEDEF4 int g_party_x, g_party_y; T_STATEDEF4 int g_party_facing;
extern int g_level;
extern unsigned g_view_pose_cuts;
struct view_pose { int x, y, facing; };
extern void view_pose_lerp(struct view_pose *out, const struct view_pose *a, const struct view_pose *b, unsigned frac);
extern int world_pose_is_motion(const struct view_pose *a, const struct view_pose *b);
extern void world_pose_before(void), world_present_step(int presenting, unsigned from, unsigned to);
extern void world_present_pose(struct view_pose *out, unsigned frac);

static void lerp(const char *what, int ax, int ay, int af, int bx, int by, int bf, unsigned frac)
{
    struct view_pose a, b, o;
    a.x = ax; a.y = ay; a.facing = af; b.x = bx; b.y = by; b.facing = bf;
    view_pose_lerp(&o, &a, &b, frac);
    t_line("lerp %-12s frac %05x: x %06x y %06x facing %d", what, frac, (unsigned)o.x, (unsigned)o.y, o.facing);
}
static void motion(const char *what, int dx, int dy, int af, int bf)
{
    struct view_pose a, b;
    a.x = 0x100000; a.y = 0x100000; a.facing = af; b.x = a.x + dx; b.y = a.y + dy; b.facing = bf;
    t_line("motion %-14s %d", what, world_pose_is_motion(&a, &b));
}
static void put(int x, int y, int f) { g_party_x = x; g_party_y = y; g_party_facing = f; }
/* one step: the party at (x, y, f) before the walk, at (x2, y2, f2) after it; then the poses at frac 0, 1/4, 1/2, 1 */
static void step(const char *what, int x, int y, int f, int x2, int y2, int f2)
{
    struct view_pose p[4]; static const unsigned fr[4] = { 0, 0x4000, 0x8000, 0x10000 }; int k;
    put(x, y, f);
    world_pose_before();
    put(x2, y2, f2);
    world_present_step(0, 0, 0);
    for (k = 0; k < 4; k++) world_present_pose(&p[k], fr[k]);
    t_line("step %-14s %06x %06x %3d | %06x %06x %3d | %06x %06x %3d | %06x %06x %3d", what,
           (unsigned)p[0].x, (unsigned)p[0].y, p[0].facing, (unsigned)p[1].x, (unsigned)p[1].y, p[1].facing,
           (unsigned)p[2].x, (unsigned)p[2].y, p[2].facing, (unsigned)p[3].x, (unsigned)p[3].y, p[3].facing);
}

int main(void)
{
    t_check("fix.B1130 switch on", FIX_B1130, 1);
    lerp("pos", 0x10000, 0x20000, 90, 0x18000, 0x20000, 90, 0);
    lerp("pos", 0x10000, 0x20000, 90, 0x18000, 0x20000, 90, 0x8000);
    lerp("pos", 0x10000, 0x20000, 90, 0x18000, 0x20000, 90, 0x10000);
    lerp("pos.back", 0x30000, 0x8000, 0, 0x28000, 0x18000, 0, 0x8000);
    lerp("pos.back", 0x30000, 0x8000, 0, 0x28000, 0x18000, 0, 0x4000);
    lerp("pos.clamp", 0x30000, 0x8000, 0, 0x28000, 0x18000, 0, 0x20000);
    lerp("350>10", 0, 0, 350, 0, 0, 10, 0x4000);
    lerp("350>10", 0, 0, 350, 0, 0, 10, 0x8000);
    lerp("350>10", 0, 0, 350, 0, 0, 10, 0x10000);
    lerp("10>350", 0, 0, 10, 0, 0, 350, 0x4000);
    lerp("10>350", 0, 0, 10, 0, 0, 350, 0x8000);
    lerp("359>0", 0, 0, 359, 0, 0, 0, 0x7fff);
    lerp("359>0", 0, 0, 359, 0, 0, 0, 0x8000);
    lerp("0>359", 0, 0, 0, 0, 0, 359, 0x8000);
    lerp("0>359", 0, 0, 0, 0, 0, 359, 0x10000);
    lerp("300>30", 0, 0, 300, 0, 0, 30, 0x8000);
    lerp("300>30", 0, 0, 300, 0, 0, 30, 0x10000);
    lerp("90>75", 0, 0, 90, 0, 0, 75, 0x8000);
    lerp("0>180", 0, 0, 0, 0, 0, 180, 0x8000);
    motion("still", 0, 0, 90, 90);
    motion("cell", 0x10000, -0x10000, 90, 90);
    motion("cell+1", 0x10001, 0, 90, 90);
    motion("back.cell+1", 0, -0x10001, 90, 90);
    motion("turn90", 0, 0, 350, 80);
    motion("turn91", 0, 0, 350, 81);
    motion("turn180", 0, 0, 0, 180);
    g_level = 3; g_view_pose_cuts = 7;
    step("first", 0x58000, 0x68000, 90, 0x58000, 0x68000, 90);
    step("walk", 0x58000, 0x68000, 90, 0x5e000, 0x68000, 90);
    step("turn", 0x5e000, 0x68000, 90, 0x5e000, 0x68000, 75);
    step("walk.turn", 0x5e000, 0x68000, 75, 0x60000, 0x6a000, 60);
    step("blocked", 0x60000, 0x6a000, 60, 0x60000, 0x6a000, 60);
    step("cell.step", 0x60000, 0x6a000, 60, 0x70000, 0x6a000, 60);
    step("quarter.wrap", 0x70000, 0x6a000, 60, 0x70000, 0x6a000, 330);
    g_view_pose_cuts++;                     /* as party_teleport / level_enter count */
    step("teleport", 0x70000, 0x6a000, 330, 0x71000, 0x6a000, 330);
    step("after", 0x71000, 0x6a000, 330, 0x71800, 0x6a000, 330);
    g_level = 4;
    step("level", 0x71800, 0x6a000, 330, 0x71800, 0x6a000, 330);
    step("moved.between", 0x40000, 0x40000, 0, 0x40800, 0x40000, 0);
    step("far", 0x40800, 0x40000, 0, 0x52000, 0x40000, 0);
    step("half.turn", 0x52000, 0x40000, 0, 0x52000, 0x40000, 180);
    step("again", 0x52000, 0x40000, 180, 0x52000, 0x40800, 170);
    return t_done();
}
