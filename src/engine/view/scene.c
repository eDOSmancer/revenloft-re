/* @modular CODE2 */
/* The scene description of the 3D view (include/viewscn.h; lane 4.G4): the engine's copy of the pointers into the
   game's objects that the renderer reads.  The game registers it at start-up (view_set_scene, from scene_ops_register
   in game_init), before any view is drawn.  Made in phase 4: no original. */
#include "viewscn.h"
#include "fixes.h"

struct view_scene g_view_scene;

/* Registers the game's scene description (copied). */
#if FIX_B1130 && !defined(__WATCOMC__)
#include "pf_video.h"
int (*g_view_presenter)(unsigned from_tick, unsigned to_tick, unsigned *frac);
/* FIX_B1130: with the scene, the platform's presenter (include/pf_video.h; 0 without one) for the game's main loop */
void view_set_scene(const struct view_scene *scene) { g_view_scene = *scene; g_view_presenter = pf_video_present_next; }
#else
void view_set_scene(const struct view_scene *scene) { g_view_scene = *scene; }
#endif

#if FIX_B1130 && !defined(__WATCOMC__)
/* FIX_B1130 (lane 6.G; docs/fixes.md "B1130"; native builds only): the camera of a presentation frame and what such a
   frame must leave as it found it (include/viewscn.h).  Made in phase 6: no original. */
#include <string.h>
#include "c2state.h"
#include "c2xref.h"
#include "c2view.h"
extern int g_draw_page, g_clock_held;

struct view_pose *g_view_camera;

void view_pose_lerp(struct view_pose *out, const struct view_pose *a, const struct view_pose *b, unsigned frac)
{
    long long f = frac > 0x10000u ? 0x10000 : (long long)frac;
    int d = (b->facing - a->facing) % 360, t;
    if (d < 0) d += 360;                        /* 0 .. 359: the turn towards b where the facing grows */
    if (d > 180) d -= 360;                      /* the short way round: -179 .. 180 */
    out->x = (int)(a->x + (((long long)b->x - a->x) * f) / 0x10000);
    out->y = (int)(a->y + (((long long)b->y - a->y) * f) / 0x10000);
    t = (int)(((long long)d * f + (d < 0 ? -0x8000 : 0x8000)) / 0x10000);   /* whole degrees, rounded to the nearest */
    t = (a->facing + t) % 360;
    out->facing = t < 0 ? t + 360 : t;
}

/* what the renderer leaves for the rules (c2view.h SHOWN_* and CAST_COLUMN, the camera that view_pick_wall_point and
   interact_wall_hit_far read) and what the next cast of a step starts from (its scratch, its cache of the last pose,
   the crossed cells that level_apply_view_cells applies) */
static struct {
    struct view_column columns[256];
    struct view_camera camera;
    int ray_max_depth, ray_aux_x, ray_aux_y;
    unsigned char scratch[60], pad[4], cells[2048];
    unsigned long s[13];
    struct draw_entry list[400];
    unsigned short count;
    struct view_pose *camera_before;
} keep;
static unsigned long *const cast_vars[13] = { &s_wall_pass, &s_hit_see_through, &s_cast_unused_a, &s_cast_cell_index,
    &s_door_edge_lo, &s_door_edge_hi, &s_door_cache_cell, &s_cast_unused_b, &s_run_shade_val, &s_cast_last_x,
    &s_cast_last_y, &s_cast_last_facing, &s_map_cell_count };

void view_present_begin(struct view_pose *pose)
{
    int k;
    memcpy(keep.columns, gv->columns, sizeof keep.columns);
    keep.camera = g_camera;
    keep.ray_max_depth = gw->ray_max_depth; keep.ray_aux_x = gw->ray_aux_x; keep.ray_aux_y = gw->ray_aux_y;
    memcpy(keep.scratch, g_view_scratch_c6f4, sizeof keep.scratch);
    memcpy(keep.pad, g_pad_0005bf34, sizeof keep.pad);
    memcpy(keep.cells, g_view_cast_cells, sizeof keep.cells);
    for (k = 0; k < 13; k++) keep.s[k] = *cast_vars[k];
    memcpy(keep.list, SHOWN_DRAW_LIST, sizeof keep.list);
    keep.count = SHOWN_DRAW_COUNT;
    keep.camera_before = g_view_camera;
    g_view_camera = pose;
    g_clock_held = 1;
}

void view_present_end(void)
{
    int k;
    g_clock_held = 0;
    g_view_camera = keep.camera_before;
    memcpy(gv->columns, keep.columns, sizeof keep.columns);
    g_camera = keep.camera;
    gw->ray_max_depth = keep.ray_max_depth; gw->ray_aux_x = keep.ray_aux_x; gw->ray_aux_y = keep.ray_aux_y;
    memcpy(g_view_scratch_c6f4, keep.scratch, sizeof keep.scratch);
    memcpy(g_pad_0005bf34, keep.pad, sizeof keep.pad);
    memcpy(g_view_cast_cells, keep.cells, sizeof keep.cells);
    for (k = 0; k < 13; k++) *cast_vars[k] = keep.s[k];
    memcpy(SHOWN_DRAW_LIST, keep.list, sizeof keep.list);   /* the page now on screen is the frame's: its list the step's */
    SHOWN_DRAW_COUNT = keep.count;
}
#endif
