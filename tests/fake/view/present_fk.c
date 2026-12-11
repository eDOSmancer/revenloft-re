/* Helpers of the test of the frames between the world steps (FIX_B1130; tests/integ/present1.txt, tests/fixes.txt fx1130w;
   lane 6.G: docs/fixes.md B1130), linked into that relinked program only (native builds: the switch's code exists there).
   From one saved state and with the game's generator pinned, the same steps of the main loop (its calls from the frame
   mark to the clock's end of the step, src/app/code2/main.c, with a fixed walk / turn / strafe input per step) are made
   along paths that differ only in what is drawn between the steps:
     M = 100  no presenter: the main loop's frame shown and flipped (a platform without frames between the steps)
     M = 0    a presenter that shows no frame (the step's frame drawn, not shown)
     M = 1, 3 a presenter that shows M frames per interval, at the fractions 1/M .. M/M (the last: the step's pose)
     M = 5    five frames at the fractions 0, 1/7, 1, 0.99998, 1/2 (the interpolation's ends and odd points; the last
              frame of an interval half-way, not at the step's pose: what the rules read after the step is checked after
              a frame from another camera)
   After each path: the CRCs of the world - the map (its view bits 6 / 10), the level header, monsters, fixtures,
   missiles and their count, floor items, the party records and its pose, the quest flags - and of what the rules read of
   the renderer - the per-column records, the cast's camera, the crossed cells, the draw list of the page on screen with
   its count (the camera's CRC is compared but not printed: it holds an address) - the results of the rules' click
   readers on a grid (view_target_at_cursor: what the cursor points at;
   view_pick_wall_point / interact_wall_hit_far: the wall a click hits, as interact_click calls them) and the game
   generator's next value.  The first path's CRCs are kept; every other path must give the same (property 1 and 2 of the
   lane: the world and the rules' view do not depend on the frames drawn between the steps, none included).  Besides,
   inside the presentation (world_clock_end) no clock read and no input poll may happen (the fake backend's call counters),
   the frames drawn must be M per step, and each frame must have been drawn from the camera the interpolation gives
   (the sub-cell fractions the scene computes from the camera's position, read back after the frame), with at least one
   frame per moving path whose camera is not the step's pose.  fk_pr_end ends the program: exit code 0x4d when every check
   held, 0x70 otherwise (manifest option verdict).  Every function returns 0. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "script.h"
#include "fixes.h"
struct view_pose { int x, y, facing; };
extern int (*g_view_presenter)(unsigned from_tick, unsigned to_tick, unsigned *frac);   /* the engine's copy of the platform's hook */
extern int world_clock_begin(void);
extern void world_clock_end(void), world_present_pose(struct view_pose *out, unsigned frac);
extern void clock_frame_mark(void), party_motion_update(void), door_anim_step(void), hud_draw_party_panels(int);
extern void world_step_unrendered(void), gfx_page_show(int);
#if FIX_B1125
extern void world_step_frame(void);
#else
extern void world_step_and_render(void);
#endif
extern int view_target_at_cursor(int x, int y);
extern void view_pick_wall_point(int, int, int, int *, int *, int *, int *, int *);
extern void interact_wall_hit_far(int, int, int, int *, int *, int *, int *, int *);
extern unsigned g_frame_mark_tick;
extern int g_draw_page, g_turn_accum, g_move_forward, g_move_turn, g_move_strafe, g_view_subcell_row, g_view_subcell_col;
extern int g_party_cell_saved, g_party_prev_col, g_party_prev_row, g_party_last_col, g_party_last_row, g_view_spin, g_sintab_tile_count;
extern int g_party_x, g_party_y, g_party_facing;
extern unsigned short g_level_map[128 * 128];
extern unsigned char g_level_header[0x2a4], g_monsters[2200], g_fixtures[9900], g_missiles[3300], g_floor_items[6600];
extern unsigned char g_party[0x920], g_quest_flags[32], g_view_columns[7168], g_view_cast_cells[2048], g_view_draw_list[17600];
extern unsigned char g_view_param_a[52];    /* the camera (struct view_camera, 52 bytes from its first member) */
extern int g_missile_count;
extern unsigned short g_view_draw_count[2];
extern long fk_calls[8];                    /* the fake backend's call counters: [0] clock reads, [4] mouse polls */
extern struct view_pose *g_view_camera;
extern int g_clock_held;

#define NT 12
static const struct { const char *name; void *p; unsigned n; } tb[NT] = {
    { "map", g_level_map, sizeof g_level_map }, { "header", g_level_header, 0x2a4 }, { "monsters", g_monsters, 2200 },
    { "fixtures", g_fixtures, 9900 }, { "missiles", g_missiles, 3300 }, { "items", g_floor_items, 6600 },
    { "nmissiles", &g_missile_count, 4 }, { "party", g_party, 0x920 }, { "flags", g_quest_flags, 32 },
    { "columns", g_view_columns, 7168 }, { "cells", g_view_cast_cells, 2048 }, { "camera", g_view_param_a, 52 },
};
static int *const ints[] = { &g_party_x, &g_party_y, &g_party_facing, &g_turn_accum, &g_party_cell_saved, &g_party_prev_col,
    &g_party_prev_row, &g_party_last_col, &g_party_last_row, &g_view_spin, &g_draw_page };
#define NI ((int)(sizeof ints / sizeof ints[0]))
#define SAVED_BYTES (32768L + 0x2a4 + 2200 + 9900 + 3300 + 6600 + 4 + 0x920 + 32 + 7168 + 2048 + 52)
static unsigned char saved[SAVED_BYTES], saved_list[17600]; static unsigned short saved_count[2]; static int saved_int[NI];
static unsigned long kept[NT + 4]; static int have_kept, failed;

static void restore(void)
{
    int k; unsigned char *s = saved;
    for (k = 0; k < NT; k++) { memcpy(tb[k].p, s, tb[k].n); s += tb[k].n; }
    for (k = 0; k < NI; k++) *ints[k] = saved_int[k];
    memcpy(g_view_draw_list, saved_list, sizeof saved_list); memcpy(g_view_draw_count, saved_count, sizeof saved_count);
}
int fk_pr_save(void)
{
    int k; unsigned char *s = saved;
    for (k = 0; k < NT; k++) { memcpy(s, tb[k].p, tb[k].n); s += tb[k].n; }
    for (k = 0; k < NI; k++) saved_int[k] = *ints[k];
    memcpy(saved_list, g_view_draw_list, sizeof saved_list); memcpy(saved_count, g_view_draw_count, sizeof saved_count);
    have_kept = 0;
    return 0;
}

/* the presenter (include/pf_video.h, as the engine holds it: g_view_presenter): M frames per interval */
static int pm, pk, frames, cam_checked, cam_wrong, cam_moved, open_frame;
static unsigned last_frac;
static const unsigned odd[5] = { 0, 0x2492, 0x10000, 0xffff, 0x8000 };   /* the last one mid-way: the rules read after it */
static void check_frame(void)               /* the frame just drawn: from the camera the interpolation gives? */
{
    struct view_pose e;
    world_present_pose(&e, last_frac);
    cam_checked++;
    if (g_view_subcell_col != (int)(((unsigned)e.x & 0xffff) >> 8) || g_view_subcell_row != (int)(((unsigned)e.y & 0xffff) >> 8)
        || g_view_camera || g_clock_held) cam_wrong++;
    if (e.x != g_party_x || e.y != g_party_y || e.facing != g_party_facing) cam_moved++;
    open_frame = 0;
}
static int presenter(unsigned from, unsigned to, unsigned *frac)
{
    (void)from; (void)to;
    if (open_frame) check_frame();
    if (!frac) { pk = 0; return 1; }
    if (pk >= pm) return 0;
    *frac = pm == 5 ? odd[pk] : (unsigned)(0x10000UL * (unsigned long)(pk + 1) / (unsigned long)pm);
    pk++; frames++; last_frac = *frac; open_frame = 1;
    return 1;
}

/* the rules' click readers on a grid */
static unsigned long clicks(void)
{
    unsigned long c = 0; int x, y, r, ws, out[5]; int *col;
    for (y = 0; y < 200; y += 10) for (x = 0; x < 320; x += 10) { r = view_target_at_cursor(x, y); c = fk_crc(c, (unsigned char *)&r, 4); }
    for (y = 0; y < 256; y += 4) {
        col = (int *)(g_view_columns + y * 28);
        ws = col[0] / 8;
        if (ws < 0x2d) continue;
        for (x = 0x10; x < 0xb0; x += 0x20) {
            memset(out, 0, sizeof out);
            if (ws >= g_sintab_tile_count) interact_wall_hit_far(ws, x, y, &out[0], &out[1], &out[2], &out[3], &out[4]);
            else view_pick_wall_point(ws, x, y, &out[0], &out[1], &out[2], &out[3], &out[4]);
            c = fk_crc(c, (unsigned char *)out, sizeof out);
        }
    }
    return c;
}

/* the steps: per step the input of the main loop's movement (forward < 0 walks ahead, > 0 back; turn 20 a degree) */
static const struct { int fwd, turn, strafe; } in[6] = { { -0x80, 0, 0 }, { 0, 300, 0 }, { -0x80, -300, 0 }, { 0, 0, 0x80 }, { 0x60, 0, 0 }, { 0, 600, 0 } };
int fk_pr_path(int m)
{
    int i, k, draw, clock_in = 0, mouse_in = 0; long c0, c4; unsigned long c[NT + 4]; char line[400]; int n = 0;
    int (*was)(unsigned, unsigned, unsigned *) = g_view_presenter;
    restore();                              /* the script pins the generator before (srand) */
    pm = m; frames = cam_checked = cam_wrong = cam_moved = 0; open_frame = 0;
    g_view_presenter = m == 100 ? 0 : presenter;
    for (i = 0; i < 6; i++) {
        g_move_forward = in[i].fwd; g_move_turn = in[i].turn; g_move_strafe = in[i].strafe;
        clock_frame_mark();
        draw = world_clock_begin();
        party_motion_update();
        door_anim_step();
        if (draw) {
#if FIX_B1125
            world_step_frame();
#else
            world_step_and_render();
#endif
            if (draw != 2) { gfx_page_show(g_draw_page); g_draw_page ^= 1; }
            hud_draw_party_panels(1);
        } else world_step_unrendered();
        c0 = fk_calls[0]; c4 = fk_calls[4];
        world_clock_end();
        clock_in += (int)(fk_calls[0] - c0); mouse_in += (int)(fk_calls[4] - c4);
        g_frame_mark_tick = 0;
    }
    if (open_frame) check_frame();
    g_view_presenter = was;
    for (k = 0; k < NT; k++) c[k] = fk_crc(0, tb[k].p, tb[k].n);
    c[NT] = fk_crc(0, g_view_draw_list + (g_draw_page ^ 1) * 8800, 8800); c[NT + 1] = g_view_draw_count[g_draw_page ^ 1];
    c[NT + 2] = clicks(); c[NT + 3] = (unsigned long)rand();
    n += sprintf(line + n, "  path %3d:", m);
    for (k = 0; k < NT + 4; k++) if (k != NT - 1) n += sprintf(line + n, " %08lx", c[k]);   /* the camera compared, not printed: */
                                            /* it holds an address (the column base: another one in every run of the host build) */
    fk_out("%s", line);
    k = 1;
    if (!have_kept) { memcpy(kept, c, sizeof kept); have_kept = 1; }
    else k = !memcmp(kept, c, sizeof kept);
    i = clock_in == 0 && mouse_in == 0 && frames == (m == 100 ? 0 : m * 6) && cam_checked == frames && cam_wrong == 0
        && (m < 2 || m == 100 || cam_moved > 0);
    fk_out("  path %3d: %s as the first path; frames %d (camera checked %d, wrong %d, not the step's pose %d); clock reads %d, input polls %d in the presentation%s",
           m, k ? "the same world and rules' view" : "OTHER STATE", frames, cam_checked, cam_wrong, cam_moved, clock_in, mouse_in, i && k ? "" : "  UNEXPECTED");
    if (!i || !k) failed = 1;
    restore();
    return 0;
}
int fk_pr_end(void) { fk_out("  %s", failed ? "a check failed" : "every check held"); exit(failed ? 0x70 : 0x4d); return 0; }
