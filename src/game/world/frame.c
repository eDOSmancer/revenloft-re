/* @modular CODE2 */
/* Step and render: the game's frame (docs/REFACTOR.md 6.4 steps 3.6 and 3.12).  Moved here from src/engine/view/frame.c
   by lane 4.M1 (game code in an engine file, docs/refactor/reclass.csv); compiled with that file's options (module
   m2c0c0, link/modular/CODE2/order.txt).  It keeps the original's name; a name of its own ("step and render", with
   the sites that need render without step switched) is left to the renames (lane 4.R1). */
void hud_draw_view_frame(void), level_animate_wall_textures(void), level_apply_view_cells(void), world_step(void);
void view_render_scene(void), view_draw_sprites(void), view_render_finish(void);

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
