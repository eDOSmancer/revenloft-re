/* Generated fakes for tests/unit/t_chgen2.c (logging stand-ins for what m10010 calls in drawing, sound and cursor modules). */
void flogv(const char *name, const char *kinds, ...);
void flogs(const char *name, int a, int b, const char *s, int d);   /* name(a,b,"s",d) */   /* tests/unit/fchgen.c */
void cursor_copy_rect(int a1, int a2, int a3, int a4, int a5) { flogv("cursor_copy_rect", "iiiii", a1, a2, a3, a4, a5); }
void cursor_flip_page(int a1) { flogv("cursor_flip_page", "i", a1); }
void cursor_flip_page_copy(int a1) { flogv("cursor_flip_page_copy", "i", a1); }
void cursor_flip_page_copy_rect(int a1, int a2, int a3, int a4, int a5) { flogv("cursor_flip_page_copy_rect", "iiiii", a1, a2, a3, a4, a5); }
void cursor_hide(void) { flogv("cursor_hide", "", 0); }
void cursor_init(void) { flogv("cursor_init", "", 0); }
void cursor_show(void) { flogv("cursor_show", "", 0); }
void cursor_shutdown(void) { flogv("cursor_shutdown", "", 0); }
void cursor_sync_pages(void) { flogv("cursor_sync_pages", "", 0); }
void gfx_draw_image(int a1, int a2, int a3, int a4) { flogv("gfx_draw_image", "iiip", a1, a2, a3, a4); }
int gfx_draw_image_clipped(int a1, int a2, int a3, int a4) { flogv("gfx_draw_image_clipped", "iiip", a1, a2, a3, a4); return 0; }
void gfx_draw_image_remap(int a1, int a2, int a3, int a4, int a5) { flogv("gfx_draw_image_remap", "iiipp", a1, a2, a3, a4, a5); }
void gfx_draw_res(int a1, int a2, int a3, int a4, int a5) { flogv("gfx_draw_res", "iiiii", a1, a2, a3, a4, a5); }
int gfx_draw_res_clip(int a1, int a2, int a3, int a4, int a5) { flogv("gfx_draw_res_clip", "iiiii", a1, a2, a3, a4, a5); return 0; }
void gfx_draw_res_remap(int a1, int a2, int a3, int a4, int a5, int a6) { flogv("gfx_draw_res_remap", "iiiiip", a1, a2, a3, a4, a5, a6); }
void gfx_draw_resource_picture(int a1, int a2, int a3, int a4) { flogv("gfx_draw_resource_picture", "iiii", a1, a2, a3, a4); }
void gfx_draw_sprite_scaled(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8) { flogv("gfx_draw_sprite_scaled", "iiiiipii", a1, a2, a3, a4, a5, a6, a7, a8); }
void gfx_get_block(int a1, int a2, int a3, int a4, int a5) { flogv("gfx_get_block", "piiii", a1, a2, a3, a4, a5); }
void gfx_put_block(int a1, int a2, int a3, int a4, int a5) { flogv("gfx_put_block", "piiii", a1, a2, a3, a4, a5); }
void gfx_set_draw_page(int a1) { flogv("gfx_set_draw_page", "i", a1); }
void gfx_set_mode(int a1) { flogv("gfx_set_mode", "i", a1); }
void gfx_set_palette(int a1) { flogv("gfx_set_palette", "p", a1); }
void gfx_set_show_page(int a1) { flogv("gfx_set_show_page", "i", a1); }
void pal_fade_in(int a1, int a2, int a3, int a4, int a5, int a6) { flogv("pal_fade_in", "piiiii", a1, a2, a3, a4, a5, a6); }
void pf_video_copy_page(int a1) { flogv("pf_video_copy_page", "i", a1); }
void pf_video_copy_rect(int a1, int a2, int a3, int a4, int a5, int a6, int a7) { flogv("pf_video_copy_rect", "iiiiiii", a1, a2, a3, a4, a5, a6, a7); }
void pf_video_fill_rect(int a1, int a2, int a3, int a4, int a5) { flogv("pf_video_fill_rect", "iiiii", a1, a2, a3, a4, a5); }
void res_load(int a1, int a2) { flogv("res_load", "ii", a1, a2); }
void res_release(int a1, int a2) { flogv("res_release", "ii", a1, a2); }
void res_sprite_free(int a1) { flogv("res_sprite_free", "p", a1); }
void snd_music_fade_out(int a1) { flogv("snd_music_fade_out", "i", a1); }
void snd_music_play_fade(int a1, int a2, int a3) { flogv("snd_music_play_fade", "iii", a1, a2, a3); }
void snd_music_set_res_type(int a1) { flogv("snd_music_set_res_type", "i", a1); }
void snd_music_wait_fade(void) { flogv("snd_music_wait_fade", "", 0); }
void snd_sfx_play(int a1) { flogv("snd_sfx_play", "i", a1); }
void snd_sfx_set_res_type(int a1) { flogv("snd_sfx_set_res_type", "i", a1); }
void clock_frame_mark(void) { flogv("sys_frame_mark", "", 0); }
void sys_quit_enable(void) { flogv("sys_quit_enable", "", 0); }
void sys_shutdown_devices(void) { flogv("sys_shutdown_devices", "", 0); }
int clock_wait_ticks(int a1, int a2) { flogv("sys_wait_ticks", "ii", a1, a2); return 0; }
void text_draw_at(int a1, int a2, char *a3, int a4) { flogs("text_draw_at", a1, a2, a3, a4); }
void text_draw_right(int a1, int a2, char *a3, int a4) { flogs("text_draw_right", a1, a2, a3, a4); }
void text_set_colour(int a1) { flogv("text_set_colour", "p", a1); }
void text_set_pos(int a1, int a2) { flogv("text_set_pos", "ii", a1, a2); }
void pf_video_draw_line(int a1, int a2, int a3, int a4, int a5) { flogv("pf_video_draw_line", "iiiii", a1, a2, a3, a4, a5); }
/* lane 4.V3: the engine's line along the first coordinate (src/engine/gfx/draw.c; the test gfx checks it) as the platform line
   it draws; the code of the reference calls pf_video_draw_line itself */
void gfx_hline(int a1, int a2, int a3, unsigned char a4) { if (a3) pf_video_draw_line(a1, a2, a1 + a3 - 1, a2, a4); }
void pf_video_sprite_mirror(int a1, int a2) { flogv("gfx_mirror_sprite", "ip", a1, a2); }
