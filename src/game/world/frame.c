/* @modular CODE2 */
/* Step and render: the game's frame (docs/REFACTOR.md 6.4 steps 3.6 and 3.12).  Moved here from src/engine/view/frame.c
   by lane 4.M1 (game code in an engine file, docs/refactor/reclass.csv); compiled with that file's options (module
   m2c0c0, link/modular/CODE2/order.txt).  Named for what it does ("step and render") by lane 4.R1; the renderer
   proper is view_render_scene / view_draw_sprites / view_render_finish.  Switching the sites that need a render without
   the step is a change of code, not a rename (left). */
void hud_draw_view_frame(void), level_animate_wall_textures(void), level_apply_view_cells(void), world_step(void);
void view_render_scene(void), view_draw_sprites(void), view_render_finish(void);
#include "fixes.h"

/* Step and render (step 3.6 of docs/REFACTOR.md 6.4): draws one 3D frame and runs the world step at the point of the
   frame where the original ran it, between the scene (rays, walls, sky / ceiling, floor, decals) and the sprite pass.
   Before the step the game applies the cells the cast crossed to its map (bits 6 and 10, step 3.7): the original's
   cast wrote them itself, and nothing between the cast and this point reads or writes them.
   The game's redraw entry point: its 14 callers are unchanged; the renderer itself is view_render_scene,
   view_draw_sprites and view_render_finish, which only draw.  Step 3.12: the game's parts of the frame are called here,
   by the game, instead of by the renderer: the wall texture animation first (the original ran it at the start of the
   scene, after setting the draw page and the page base, which it neither reads nor writes) and the HUD's view frame
   between the sprite pass and the compass (where the original drew it).  Game code; moved to game/world by lane 4.M1
   (docs/refactor/reclass.csv), named by lane 4.R1. */
#if FIX_B1125
/* FIX_B1125 (docs/fixes.md): a redraw asked by the game's rules - this entry point's callers but the main loop - draws
   the frame without advancing the world (world_render_unstepped); the main loop's frame, step and render as before, is
   world_step_frame (the body below). */
void world_render_unstepped(void);
void world_step_and_render(void)
{
    world_render_unstepped();
}
void world_step_frame(void)
#else
void world_step_and_render(void)
#endif
{
    level_animate_wall_textures();
    view_render_scene();
    level_apply_view_cells();
    world_step();
    view_draw_sprites();
    hud_draw_view_frame();
    view_render_finish();
}

/* The two halves of world_step_and_render, callable on their own (lane 6.E, stage E1: docs/REFACTOR.md 6.7; the
   default build's callers are unchanged, world_step_and_render keeps the order above).  Made in phase 6: no original.
   world_step_unrendered: one world step without a frame - the wall textures animated, the visibility pass (the ray cast
   without drawing: it fills the per-column records and the crossed cells, view_cast) applied to the map (bits 6 "in
   view" and 10 "seen", level_apply_view_cells) and the world step, in the order of the frame; nothing is drawn and the
   draw lists (the sprite pass's output) are left as the last frame made them.  What the frame does besides before the
   step does not reach the world's tables: the draw page and its address, the sub-cell fractions and the floor and
   ceiling tables are the drawing's (the sky's reseed of the random generator is the one difference: B1122, docs/fixes.md).
   world_render_unstepped: the frame of world_step_and_render without its world step. */
void view_cast(void);
void world_step_unrendered(void)
{
    level_animate_wall_textures();
    view_cast();
    level_apply_view_cells();
    world_step();
}
void world_render_unstepped(void)
{
    level_animate_wall_textures();
    view_render_scene();
    level_apply_view_cells();
    view_draw_sprites();
    hud_draw_view_frame();
    view_render_finish();
}

#if FIX_B1124
/* FIX_B1124 (docs/fixes.md): the world steps on a fixed clock, one step per STEP_TICKS ticks of the 18.2 Hz clock (the
   original's rate on a machine that keeps it), whether a frame is drawn or not.  The main loop (game_main_loop) asks at
   the start of each iteration, right after its frame mark, whether this step gets a frame (world_clock_begin) and before
   its wait sets the frame mark so that the wait ends when the next step is due (world_clock_end).  The due time moves
   by STEP_TICKS with every world step made anywhere (g_world_steps, counted by world_step: a redraw of the rules that
   steps the world counts too).  A step whose iteration starts a whole step or more behind the clock runs without a
   frame (world_step_unrendered: the visibility pass keeps bits 6 / 10 and the column records current; the draw lists
   stay the shown frame's), but never more than MAX_UNDRAWN in a row; the clock behind (or ahead) by more than MAX_LAG
   ticks - a machine too slow even so, or the time spent in a menu, a dialogue, the pause, a scene - is not caught up:
   the due time is set to now (the world slows down as the original does).  No clock read of its own: "now" is the
   frame mark the loop has just taken. */
#define STEP_TICKS      2u
#define MAX_UNDRAWN     4
#define MAX_LAG         ((int)STEP_TICKS * (MAX_UNDRAWN + 1))
extern unsigned g_frame_mark_tick;          /* the engine's frame mark (src/engine/core/sys.c clock_frame_mark) */
unsigned g_world_steps;                     /* world steps made (world_step, src/game/monster/monster.c) */
static unsigned clk_due, clk_counted;       /* the tick the next step is due; g_world_steps counted into it */
static int clk_undrawn, clk_running;        /* steps in a row without a frame; started */

static void world_clock_count(void)
{
    clk_due += STEP_TICKS * (g_world_steps - clk_counted);
    clk_counted = g_world_steps;
}
/* Whether the step starting now (the frame mark just taken) gets a frame: 1 unless the clock is a whole step or more
   behind and fewer than MAX_UNDRAWN steps in a row went without one. */
int world_clock_begin(void)
{
    int lag, draw;
    world_clock_count();
    lag = (int)(g_frame_mark_tick - clk_due);
    if (!clk_running || lag > MAX_LAG || lag < -MAX_LAG) {
        clk_running = 1;
        clk_due = g_frame_mark_tick;
        lag = 0;
    }
    draw = lag < (int)STEP_TICKS || clk_undrawn >= MAX_UNDRAWN;
    clk_undrawn = draw ? 0 : clk_undrawn + 1;
    return draw;
}
/* Before the main loop's clock_wait_ticks(STEP_TICKS, 0): the frame mark set so that the wait ends when the next step is
   due (on a machine that keeps the rate it is the mark the loop took: the same wait). */
void world_clock_end(void)
{
    world_clock_count();
    g_frame_mark_tick = clk_due - STEP_TICKS;
}
#endif
