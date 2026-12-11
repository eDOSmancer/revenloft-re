/* @modular CODE2 */
/* Step and render: the game's frame (docs/REFACTOR.md 6.4 steps 3.6 and 3.12).  Moved here from src/engine/view/frame.c
   by lane 4.M1 (game code in an engine file, docs/refactor/reclass.csv); compiled with that file's options (module
   m2c0c0, link/modular/CODE2/order.txt).  Named for what it does ("step and render") by lane 4.R1; the renderer
   proper is view_render_scene / view_draw_sprites / view_render_finish.  Switching the sites that need a render without
   the step is a change of code, not a rename (left). */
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
   between the sprite pass and the compass (where the original drew it).  Game code; moved to game/world by lane 4.M1
   (docs/refactor/reclass.csv), named by lane 4.R1. */
void world_step_and_render(void)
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
