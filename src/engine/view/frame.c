/* @modular CODE2 */
#include "farproc.h"
#include "records.h"
extern int g_view_scale_table[256];
extern char g_msg_text[2048];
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
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
extern unsigned char g_opt_step_movement; extern int g_party_facing;
#include <stdlib.h>
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int g_msg_expire_tick; extern unsigned char g_msg_pending; extern char g_msg_text[2048];
extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void text_draw_at(int, int, void *, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern unsigned char g_msg_pending; extern int g_draw_page, g_msgline_saved_rect; extern char g_msg_text[2048];
 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;
 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;
#include "chars.h"
extern void *mem_alloc(int); extern void gfx_page_show_back(void), gfx_set_draw_page(unsigned char), dialogue_expand_alternatives(unsigned char *, char *, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, char *, int); extern void gfx_draw_res(int, int, int, int, int), snd_play_voice(int), gfx_page_show(int), sys_wait_ticks(unsigned, int), ui_click_flush(void), snd_sfx_stop(void), mem_free(void *);
extern int g_draw_page, g_res_base_portraits, g_speech_voice, g_snd_base_dialogue; extern unsigned char g_text_buf[];  extern short g_move_panel_active, g_view_zone_active;
#include "chars.h"
#include "records.h"
#include "chars.h"
#include <string.h>
#define g_text_buf ((char *)g_text_buf)
 extern char g_msg_text[2048], *g_msg_poison, *g_msg_disease; extern int g_msg_expire_tick; extern unsigned char g_msg_pending;
#undef g_text_buf
#include "world.h"
#include "world.h"
#include "world.h"
extern void gfx_draw_image(int, int, int, int); extern int res_get(int, int);
void hud_draw_view_frame(void);
extern void gfx_page_show(int); extern int g_draw_page;
#include "world.h"
#define res_get ((unsigned char *(*)(int, int))res_get)
#undef res_get
#include "world.h"
void level_animate_wall_textures(void);
void view_render_scene(void), view_render_finish(void);
void level_apply_view_cells(void);
/* @fragment CODE2:m2c0c0:20 */

#include "world.h"
#define res_get ((void *(*)(int, int))res_get)


extern int g_view_scale_table[256];
  extern unsigned short g_party_y, g_party_x; extern unsigned char g_opt_floors, g_opt_ceiling, g_opt_sky, g_sky_fill_by_light[];  extern void *g_view_side_image;
/* Step and render (step 3.6 of docs/REFACTOR.md 6.4): draws one 3D frame and runs the world step at the point of the
   frame where the original ran it, between the scene (rays, walls, sky / ceiling, floor, decals) and the sprite pass.
   Before the step the game applies the cells the cast crossed to its map (bits 6 and 10, step 3.7): the original's
   cast wrote them itself, and nothing between the cast and this point reads or writes them.
   The game's redraw entry point: its 14 callers are unchanged; the renderer itself is view_render_scene,
   view_draw_sprites and view_render_finish, which only draw.  Step 3.12: the game's parts of the frame are called here,
   by the game, instead of by the renderer: the wall texture animation first (the original ran it at the start of the
   scene, after setting the draw page and the page base, which it neither reads nor writes) and the HUD's view frame
   between the sprite pass and the compass (where the original drew it).  The name is the original's; it is game code
   in an engine file (docs/refactor/reclass.csv) until the fragment markers go (phase 4) and it can move to game/world
   under a name of its own. */
void view_render_frame(void)
{
    level_animate_wall_textures();
    view_render_scene();
    level_apply_view_cells();
    world_step();
    view_draw_sprites();
    hud_draw_view_frame();
    view_render_finish();
}
/* @modular CODE2 */
/* The first part of the 3D view: casts rays, then walls, sky or ceiling, floor, side overlays and decorations (the
   wall textures animated by the game before, step 3.12). */
void view_render_scene(void)
{
    int c, b;
    gfx_set_draw_page(g_draw_page);
    g_view_page_base = (g_draw_page << 15) + 0xa0000;
    view_cast();
    g_view_subcell_row = g_party_y / 256;
    g_view_subcell_col = g_party_x / 256;
    if ((g_opt_floors || g_opt_ceiling) && g_sky_last_facing != g_party_facing) {
        g_sky_last_facing = g_party_facing;
        view_build_plane_table();
    }
    if (g_ray_max_depth != 0x800) {
        b = g_view_scale_table[g_ray_max_depth / 8];
        g_plane_row_count = 0x80 - b / 2 + b / 8;
    } else {
        g_plane_row_count = 0x80;
        b = 0;
    }
    c = g_level_header.sky_set;
    if (c != 0xff) {
        if (g_level_header.ceiling_tex == 0x2c) pf_video_fill_rect(4, 0x20, 0x80, 0x100, g_sky_fill_by_light[g_ambient_level]);
        else if (g_opt_sky) view_draw_sky(c);
        else view_fill_ceiling(g_level_header.ceiling_tex);
    } else if (g_opt_ceiling) {
        if (g_plane_row_count > 0) {
            g_view_side_image = res_get(g_level_header.scenery_right + g_res_base_textures, 4);
            g_plane_direction = 1;
            g_plane_row_step = 0x50;
            g_plane_start_offset = 0x148;
            view_draw_textured_plane();
        }
    } else {
        view_fill_ceiling(g_level_header.ceiling_tex);
    }
    if (g_opt_floors) {
        g_plane_row_count = 0x100 - (b + g_plane_row_count);
        if (g_plane_row_count > 0) {
            g_view_side_image = res_get(g_level_header.scenery_left + g_res_base_textures, 4);
            g_plane_direction = -1;
            g_plane_row_step = -0x50;
            g_plane_start_offset = 0x50f8;
            view_draw_textured_plane();
        }
    } else {
        view_fill_floor(g_level_header.floor_tex);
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
