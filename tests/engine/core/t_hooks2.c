/* Unit test, CODE.2, modular-only (docs/REFACTOR.md 6.4 step 3.9z): the engine's hook tables into the game - the cut-
   scene player's story hooks (src/engine/cine/cinehook.c), the pointer's game hooks (src/engine/input/ptrhook.c) and
   the 3D view's scene hooks (src/engine/view/scenehk.c).  Unregistered, each table holds the engine's defaults (every
   scene may play, no effect and the music group unchanged, nothing on close / redraw; the pointer over nothing; no
   wall object in any cell, no fixture clickable); registered, the calls reach the registered functions with their
   arguments, and the table is the engine's copy (the caller's table may go away).  The hooks of the game itself are
   certified by the tests that run the engine functions with them registered (cine, mou3, mhand2, onmse2, clock1,
   vfix, decal) and by the integration runs (game_init registers them).  Hand-written expectations: properties. */
/* covers: cine_set_story_ops pointer_set_game_ops view_set_scene_ops */
#include <stdio.h>
#include <string.h>
#include "t.h"
struct cine_story_ops { int (*may_play)(int scene); void (*closed)(int scene); int (*effect)(int scene, int group); void (*redraw)(void); };
struct pointer_game_ops { int (*target_at)(int row, int col); void (*held_click_ended)(void); };
struct view_scene_ops { unsigned char *(*cell_object)(int col, int row); int (*fixture_has_box)(int type);
                        unsigned short (*door_state)(int cell); unsigned short (*object_facing)(int cell); };   /* the last two: step 3.13 (hooks4) */
extern struct cine_story_ops g_cine_story_ops; extern struct pointer_game_ops g_pointer_game_ops; extern struct view_scene_ops g_view_scene_ops;
extern void cine_set_story_ops(const struct cine_story_ops *), pointer_set_game_ops(const struct pointer_game_ops *), view_set_scene_ops(const struct view_scene_ops *);
static char lg[200]; static unsigned char rec[10];
static void L(const char *s) { strcat(lg, s); }
static int f_may(int s) { char b[20]; sprintf(b, " may(%d)", s); L(b); return s != 7; }
static void f_closed(int s) { char b[20]; sprintf(b, " closed(%d)", s); L(b); }
static int f_effect(int s, int g) { char b[24]; sprintf(b, " effect(%d,%d)", s, g); L(b); return -2; }
static void f_redraw(void) { L(" redraw"); }
static int f_target(int r, int c) { char b[24]; sprintf(b, " target(%d,%d)", r, c); L(b); return 2; }
static void f_held(void) { L(" held"); }
static unsigned char *f_cell(int c, int r) { char b[24]; sprintf(b, " cell(%d,%d)", c, r); L(b); return rec; }
static int f_box(int t) { char b[20]; sprintf(b, " box(%d)", t); L(b); return 1; }
int main(void)
{
    int s, n;
    /* unregistered: the engine's defaults */
    for (s = 0, n = 0; s < 16; s++) n += g_cine_story_ops.may_play(s) == 1;
    t_check("unregistered: every scene may play (of 16)", n, 16);
    t_check("unregistered: effect keeps the music group", g_cine_story_ops.effect(3, 9), 9);
    t_check("unregistered: effect keeps group -2", g_cine_story_ops.effect(7, -2), -2);
    g_cine_story_ops.closed(10); g_cine_story_ops.redraw();
    t_check("unregistered: closed / redraw return", 1, 1);
    t_check("unregistered: the pointer is over nothing", g_pointer_game_ops.target_at(100, 160), 0);
    g_pointer_game_ops.held_click_ended();
    t_check("unregistered: held click end returns", 1, 1);
    t_check("unregistered: no cell holds a wall object", g_view_scene_ops.cell_object(3, 4) == 0, 1);
    for (s = 0, n = 0; s < 0x100; s++) n += g_view_scene_ops.fixture_has_box(s);
    t_check("unregistered: no fixture type has a box (of 256)", n, 0);
    /* registered: from a table that is gone afterwards */
    { struct cine_story_ops c; struct pointer_game_ops p; struct view_scene_ops v;
      c.may_play = f_may; c.closed = f_closed; c.effect = f_effect; c.redraw = f_redraw; cine_set_story_ops(&c);
      p.target_at = f_target; p.held_click_ended = f_held; pointer_set_game_ops(&p);
      v.cell_object = f_cell; v.fixture_has_box = f_box; v.door_state = 0; v.object_facing = 0; view_set_scene_ops(&v);
      memset(&c, 0, sizeof c); memset(&p, 0, sizeof p); memset(&v, 0, sizeof v); }
    lg[0] = 0;
    t_check("registered: may_play(7)", g_cine_story_ops.may_play(7), 0);
    t_check("registered: may_play(3)", g_cine_story_ops.may_play(3), 1);
    t_check("registered: effect(2, 5)", g_cine_story_ops.effect(2, 5), -2);
    g_cine_story_ops.closed(11); g_cine_story_ops.redraw();
    t_check("registered: target_at(40, 80)", g_pointer_game_ops.target_at(40, 80), 2);
    g_pointer_game_ops.held_click_ended();
    t_check("registered: cell_object(5, 6) is the game's record", g_view_scene_ops.cell_object(5, 6) == rec, 1);
    t_check("registered: fixture_has_box(0x52)", g_view_scene_ops.fixture_has_box(0x52), 1);
    t_line("registered: calls%s", lg);
    t_check("registered: the order of the calls", strcmp(lg, " may(7) may(3) effect(2,5) closed(11) redraw target(40,80) held cell(5,6) box(82)"), 0);
    return t_done();
}
