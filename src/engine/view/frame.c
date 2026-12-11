/* @modular CODE2 */
#include "c2state.h"
#include "records.h"
#include "codes.h"
#include "c2clock.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "pf_video.h"
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
extern unsigned char g_opt_step_movement;
#include <stdlib.h>
extern int g_msg_expire_tick; 
extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_draw_page;  
 extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page; 
 extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page; 
#include "chars.h"
extern void gfx_page_show_back(void);
extern void gfx_draw_res(int, int, int, int, int), snd_play_voice(int), gfx_page_show(int), ui_click_flush(void), snd_sfx_stop(void), pf_mem_free(void *);
extern int g_draw_page, g_speech_voice; extern short g_move_panel_active, g_view_zone_active;
#include "chars.h"
#include "records.h"
#include "chars.h"
#include <string.h>
 extern P32T(char) g_msg_poison; extern P32T(char) g_msg_disease; extern int g_msg_expire_tick;
#include "world.h"
#include "world.h"
#include "world.h"

void hud_draw_view_frame(void);
extern void gfx_page_show(int); extern int g_draw_page;
#include "world.h"
#include "world.h"
void level_animate_wall_textures(void);
void view_render_scene(void), view_render_finish(void);
/* @fragment CODE2:m2c0c0:20 */

#include "world.h"


  extern unsigned char g_opt_floors, g_opt_ceiling, g_opt_sky; extern P32T(void) g_view_side_image;
/* world_step_and_render: src/game/world/frame.c (lane 4.M1) */
/* @modular CODE2 */
#include "viewscn.h"   /* lane 4.G4: the game's objects through the scene description */
#include "fixes.h"
/* The first part of the 3D view: casts rays, then walls, sky or ceiling, floor, side overlays and decorations (the
   wall textures animated by the game before, step 3.12). */
void view_render_scene(void)
{
    int c, b;
    gfx_set_draw_page(g_draw_page);
    g_view_page_base = pf_video_page_base(g_draw_page);
    view_cast();
#if FIX_B1130 && !defined(__WATCOMC__)
    /* FIX_B1130 (docs/fixes.md): the camera's pose (the party's but in a presentation frame) */
    g_view_subcell_row = (CAMERA_OR(y, *g_view_scene.party_y) & 0xffff) >> 8;
    g_view_subcell_col = (CAMERA_OR(x, *g_view_scene.party_x) & 0xffff) >> 8;
    if ((g_opt_floors || g_opt_ceiling) && g_sky_last_facing != CAMERA_OR(facing, gvr->party_facing)) {
        g_sky_last_facing = CAMERA_OR(facing, gvr->party_facing);
        view_build_plane_table();
    }
#else
    g_view_subcell_row = (*g_view_scene.party_y & 0xffff) >> 8;     /* the top 8 bits of the fractions (16.16) */
    g_view_subcell_col = (*g_view_scene.party_x & 0xffff) >> 8;
    if ((g_opt_floors || g_opt_ceiling) && g_sky_last_facing != gvr->party_facing) {
        g_sky_last_facing = gvr->party_facing;
        view_build_plane_table();
    }
#endif
    if (gw->ray_max_depth != 0x800) {
        b = gv->scale_table[gw->ray_max_depth / 8];
        g_plane_row_count = 0x80 - b / 2 + b / 8;
    } else {
        g_plane_row_count = 0x80;
        b = 0;
    }
    c = g_view_scene.level->sky_set;
    if (c != 0xff) {
        if (g_view_scene.level->ceiling_tex == 0x2c) pf_video_fill_rect(4, 0x20, 0x80, 0x100, g_sky_fill_by_light[g_ambient_level]);
        else if (g_opt_sky) view_draw_sky(c);
        else view_fill_ceiling(g_view_scene.level->ceiling_tex);
    } else if (g_opt_ceiling) {
        if (g_plane_row_count > 0) {
            P32_SET(g_view_side_image, res_get(g_view_scene.level->scenery_right + *g_view_scene.res_base_textures, 4));
            g_plane_direction = 1;
            g_plane_row_step = 0x50;
            g_plane_start_offset = 0x148;
            view_draw_textured_plane();
        }
    } else {
        view_fill_ceiling(g_view_scene.level->ceiling_tex);
    }
    if (g_opt_floors) {
        g_plane_row_count = 0x100 - (b + g_plane_row_count);
        if (g_plane_row_count > 0) {
            P32_SET(g_view_side_image, res_get(g_view_scene.level->scenery_left + *g_view_scene.res_base_textures, 4));
            g_plane_direction = -1;
            g_plane_row_step = -0x50;
            g_plane_start_offset = 0x50f8;
            view_draw_textured_plane();
        }
    } else {
        view_fill_floor(g_view_scene.level->floor_tex);
    }
    decal_draw_all();
}
/* The last part, after the sprite pass (view_draw_sprites) and the game's view frame (hud_draw_view_frame): the compass
   and the quit poll. */
void view_render_finish(void)
{
    view_draw_compass();
    sys_poll_quit();
}
