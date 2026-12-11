/* Unit test, CODE.2 (lane 6.E, stage E2: docs/REFACTOR.md 6.7, docs/fixes.md B1124): the main loop game_main_loop
   (src/app/code2/main.c) with the frame entry points of src/game/world/frame.c (the real ones: world_step_and_render,
   world_step_unrendered and, with FIX_B1124, the fixed clock world_clock_begin / world_clock_end) on a virtual clock
   that moves only by what the driver's fakes cost:
     a drawn frame costs D ticks (view_render_finish, the last part of a frame): the drawing rate - D < 2 a machine faster
       than the original's frame rate (one frame per 2 ticks), D = 2 one that keeps it exactly, D > 2 a slower one;
     a world step, and a step without a frame, cost nothing;
     the main loop's wait (clock_wait_ticks as src/engine/core/sys.c has it: the deadline from the frame mark, or from now
       without one; the mark cleared) moves the clock to its deadline when that lies ahead;
     rate.scene: every 5th iteration the click dispatch plays 3 redraws of 1 tick each that step the world, as a spell's
       effect does (with FIX_B1125, whose redraws no longer step, the same through the main loop's frame world_step_frame);
     rate.pause: once (iteration 6) a story event that blocks for 40 ticks (a dialogue, a menu).
   Everything else the loop calls is a fake or a generated stub without effect (no key, no click).  The loop runs until
   the clock reaches 120 ticks (the Space latch at the end of an iteration leaves it).  Per case one line: the clock, the
   world steps (every world_step, the scene's included), the frames shown, the steps without a frame (view_cast called
   by world_step_unrendered), the most in a row, the draw page, the frame mark of the first 20 iterations with F (frame
   shown) or u (step without one); for D <= 2 (no scene, no pause) a line before it with the CRC of the calls (the frame
   parts with the clock, the page shown, the waits' deadlines).
   tests/manifest.txt wclock1, the default build (the original): every iteration one step and one frame - 120 ticks give
     120 / max(D, 2) iterations (+ 1 when the last ends exactly at 120: the loop stops at the first latch at or past 120).
   tests/fixes.txt fx1124c (FIX_B1124; expected values written by hand from the rule of docs/fixes.md, B1124, in
     tests/expected-fix/code2/fx1124c.txt): for D <= 2 the default build's lines (a machine that keeps the rate: the same
     calls, waits and marks); for D = 3 .. 10 one step per 2 ticks - a step starting a whole step (2 ticks) or more behind
     runs without a frame, at most 4 in a row, so 120 ticks give 60 steps less the lag of the frame in flight when the
     loop stops (at most 4 steps: 59, 59, 58, 57, 56); for D = 12 the lag passes 10 ticks after a frame and is dropped
     (30 steps: the world slows), for D = 20 every iteration (6 steps, as the original: a machine too slow even for the
     catch-up behaves as the original); the scene's redraw steps count (the loop waits for them: 60 steps where the
     default build makes 74); the pause's 40 ticks are not caught up (40 steps at D = 2 as the default build, 38 at D = 4).
   covers: world_clock_begin world_clock_end */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include "fixes.h"
#include "engevent.h"
#include "t.h"
extern void game_main_loop(void), world_step_and_render(void);
#if FIX_B1125
extern void world_step_frame(void);
#endif
#if FIX_B1124
extern unsigned g_world_steps;
#endif
extern int g_draw_page;
extern unsigned g_pending_story_event;

#define BASE 1000u                         /* the clock at the start of a case (a frame mark of 0 is "no mark") */
#define LIMIT (BASE + 120u)
static unsigned vt, mark;                   /* the virtual clock (ticks); this iteration's frame mark */
static int cost, scene, pause_at, iterations, steps, frames, unrendered, in_row, max_row, shown;
static unsigned long crc;
static char marks[200];
static jmp_buf jb;

static void logc(int c, unsigned v) { crc = t_crc_long(t_crc_long(crc, c), (long)v); }
unsigned g_frame_mark_tick;
unsigned clock_ticks(void) { return vt; }
int clock_game_ticks(void) { return (int)vt; }
void clock_frame_mark(void) { g_frame_mark_tick = clock_ticks(); mark = vt; shown = 0; }
int clock_wait_ticks(unsigned ticks, int flags)
{
    unsigned deadline = g_frame_mark_tick ? g_frame_mark_tick + ticks : ticks + clock_ticks();
    (void)flags;
    logc('W', deadline);
    if (vt < deadline) vt = deadline;
    g_frame_mark_tick = 0;
    return 0;
}
int eng_next_event(struct eng_event *ev, int how) { (void)how; ev->type = ENG_EVENT_NONE; ev->code = 0; return 0; }
/* the frame's parts, as src/game/world/frame.c calls them */
void level_animate_wall_textures(void) { logc('a', vt); }
void view_render_scene(void) { logc('s', vt); }
void view_cast(void) { logc('c', vt); unrendered++; }
void level_apply_view_cells(void) { logc('v', vt); }
void world_step(void)
{
    logc('w', vt); steps++;
#if FIX_B1124
    g_world_steps++;                        /* as the game's world_step counts (src/game/monster/monster.c) */
#endif
}
void view_draw_sprites(void) { logc('p', vt); }
void hud_draw_view_frame(void) { logc('h', vt); }
void view_render_finish(void) { logc('f', vt); vt += (unsigned)cost; }
void gfx_page_show(int p) { logc('S', (unsigned)p); frames++; shown = 1; }
/* the scene: 3 redraws of 1 tick that step the world */
void ui_click_dispatch(void)
{
    int k, c = cost;
    if (!scene || iterations % 5 != 4) return;
    cost = 1;
    for (k = 0; k < 3; k++) {
#if FIX_B1125
        world_step_frame();
#else
        world_step_and_render();
#endif
    }
    cost = c;
}
void story_event_dispatch(void) { logc('E', vt); vt += 40; g_pending_story_event = 0; }
int pf_key_take_space(void)
{
    char b[12];
    if (iterations < 20 && strlen(marks) + 6 < sizeof marks) { sprintf(b, " %c%u", shown ? 'F' : 'u', mark - BASE); strcat(marks, b); }
    in_row = shown ? 0 : in_row + 1;
    if (in_row > max_row) max_row = in_row;
    iterations++;
    if (pause_at && iterations == pause_at) g_pending_story_event = 1;     /* dispatched in the next iteration */
    if (vt >= LIMIT) longjmp(jb, 1);
    return 0;
}

static void run(const char *id, int d, int sc, int pa)
{
    cost = d; scene = sc; pause_at = pa; vt = BASE; mark = 0;
    iterations = steps = frames = unrendered = in_row = max_row = shown = 0; crc = 0; marks[0] = 0;
    g_draw_page = 0; g_frame_mark_tick = 0; g_pending_story_event = 0;
    if (!setjmp(jb)) game_main_loop();
    if (d <= 2 && !sc && !pa) t_line("%s D=%d: calls %08lx", id, d, crc);   /* the claim of equality: the same calls */
    t_line("%s D=%d: clock +%u steps %d frames %d unrendered %d in-a-row %d page %d marks%s", id, d, vt - BASE, steps,
           frames, unrendered, max_row, g_draw_page, marks);
}

int main(void)
{
    static const int rates[] = { 0, 1, 2, 3, 4, 5, 8, 10, 12, 20 };
    int k;
    t_stub_counting = 1;
    for (k = 0; k < (int)(sizeof rates / sizeof rates[0]); k++) run("rate", rates[k], 0, 0);
    run("rate.scene", 2, 1, 0);
    run("rate.scene", 4, 1, 0);
    run("rate.pause", 2, 0, 6);
    run("rate.pause", 4, 0, 6);
    return t_done();
}
