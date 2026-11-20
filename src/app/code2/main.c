/* @modular CODE2 */
extern void clock_set_tick_hook(void (*)(void)), clock_tick_hook(void);   /* the engine clock: src/engine/core/engtick.c */
extern void cine_story_register(void), pointer_register(void), scene_ops_register(void);   /* step 3.9z: src/game/story/cine_story.c, src/game/ui/pointer.c, src/game/level/scene_ops.c */
extern void sys_register_hooks(void);   /* step 3.13: src/engine/core/hostreg.c */
#include "farproc.h"
#include "records.h"
extern int g_quest_flags[8];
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
extern int g_quest_flags[8];
extern unsigned g_pending_story_event;
extern int g_quest_flags[8];
#define g_quest_flags ((unsigned *)g_quest_flags)
#undef g_quest_flags
extern int g_quest_flags[8];
extern unsigned g_pending_story_event;
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int pf_ticks(void);
extern int g_msg_expire_tick; extern unsigned char g_msg_pending; extern char g_msg_text[2048];
extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void text_draw_at(int, int, void *, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern unsigned char g_msg_pending; extern int g_draw_page, g_msgline_saved_rect; extern char g_msg_text[2048];
void hud_msg_draw(void);
#define pf_ticks ((unsigned (*)(void))pf_ticks)
 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;
void hud_msg_expire(void);
 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;
void hud_msg_expire(void);
#undef pf_ticks
int rng_next(void);
extern void pf_file_seek(int, int, int), pf_file_read(void *, unsigned, int); extern int g_text_fd;
int rng_next(void);
extern void pagestack_push(int), gfx_draw_res_clip(int, int, int, int, int);
extern int g_res_base_hud;
#include "chars.h"
void *memset(void *, int, unsigned);
extern void *mem_alloc(int); extern void gfx_page_show_back(void), gfx_set_draw_page(unsigned char), dialogue_expand_alternatives(unsigned char *, char *, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, char *, int); extern void gfx_draw_res(int, int, int, int, int), snd_play_voice(int), gfx_page_show(int), sys_wait_ticks(unsigned, int), ui_click_flush(void), snd_sfx_stop(void), mem_free(void *);
extern int g_draw_page, g_res_base_portraits, g_speech_voice, g_snd_base_dialogue; extern unsigned char g_text_buf[];  extern short g_move_panel_active, g_view_zone_active;
#include "chars.h"
int rng_next(void);
#include "records.h"
extern int g_quest_flags[8];
extern int g_quest_flags[8];
extern unsigned g_pending_story_event;
void story_event_dispatch(void);
#include "chars.h"
extern unsigned clock_game_ticks(void);
  extern unsigned char g_portrait_dirty[];
void party_expire_hand_timers(void);
extern unsigned clock_game_ticks(void);
extern unsigned g_spellpanel_busy_until, g_spellpanel_busy_until_1; extern unsigned char g_spellpanel_open, g_spellpanel_open_1;
void hud_expire_spell_panels(void);
#include <string.h>
#define g_text_buf ((char *)g_text_buf)
#define pf_ticks ((int (*)(void))pf_ticks)
 extern char g_msg_text[2048], *g_msg_poison, *g_msg_disease; extern int g_msg_expire_tick; extern unsigned char g_msg_pending;
#undef g_text_buf
#undef pf_ticks
extern int g_effect_tick_phase, g_clock_hour_mark, g_clock_effect_mark, g_game_clock; extern unsigned g_time_of_day;   extern unsigned char g_portrait_dirty[];  
void clock_advance_time(void);
#include "world.h"
#include "world.h"
#include "world.h"
extern void gfx_draw_image(int, int, int, int); extern int res_get(int, int);
extern int g_frame_strip_left, g_frame_strip_right, g_view_frame_piece_row[12], g_view_frame_piece_col[12], g_palette_set; extern int g_res_base_hud;
void hud_draw_view_frame(void);
/* @fragment CODE2:m2c0c0:16 */

extern void gfx_page_show(int); extern int g_draw_page;
/* Shows the draw page and makes the other page the draw page (page flip). */
void gfx_present_page(void) { gfx_page_show(g_draw_page); g_draw_page ^= 1; }
/* @modular CODE2 */
#include "world.h"
#define clock_game_ticks ((int (*)(void))clock_game_ticks)
#define res_get ((unsigned char *(*)(int, int))res_get)
 extern short g_detect_magic_count; extern int g_res_base_hud, g_hand_glyph_mask[]; extern unsigned char g_status_tint_0_2[], g_active_hand;
#undef clock_game_ticks
#undef res_get
#include "world.h"
/* @fragment CODE2:m2c0c0:19 */

int rng_next(void);
extern void snd_sfx_queue(int, int, int, int);
extern unsigned g_time_of_day; extern unsigned g_level;
/* Chooses a random song variant for the current level (night variants between 21:00 and 4:00) and starts it. */
void snd_start_area_music(void)
{
    int h, night, m;
    h = g_time_of_day >> 16;
    if (h >= 21 || h <= 4) night = 1; else night = 0;
    m = -1;
    switch (g_level) {
    case 22: m = 0; break;
    case 9: case 23: case 24: case 25: case 26: case 31:
        if (night) m = (unsigned)rng_next() * 3 / 0x8000 + 4; else m = (unsigned)rng_next() * 3 / 0x8000 + 1; break;
    case 11:
        if (night) m = (unsigned)rng_next() * 4 / 0x8000 + 11; else m = (unsigned)rng_next() * 4 / 0x8000 + 7; break;
    case 1: m = 15; break;
    case 2: m = (unsigned)rng_next() * 2 / 0x8000 + 16; break;
    case 0: m = (unsigned)rng_next() * 2 / 0x8000 + 18; break;
    case 8:
        if (night) m = (unsigned)rng_next() * 2 / 0x8000 + 22; else m = (unsigned)rng_next() * 2 / 0x8000 + 20; break;
    case 3: m = (unsigned)rng_next() * 2 / 0x8000 + 24; break;
    case 4: m = (unsigned)rng_next() * 2 / 0x8000 + 26; break;
    case 12: case 13: case 14: m = (unsigned)rng_next() * 3 / 0x8000 + 28; break;
    case 28: case 29: m = (unsigned)rng_next() * 3 / 0x8000 + 32; break;
    case 6: m = (unsigned)rng_next() * 4 / 0x8000 + 34; break;
    case 5: m = (unsigned)rng_next() * 4 / 0x8000 + 38; break;
    case 16: case 17: m = (unsigned)rng_next() * 4 / 0x8000 + 42; break;
    }
    if (m != -1) snd_sfx_queue(m, 0xff, 1, 6);
}

int rng_next(void);
extern int mon_nearest_hostile_dist(void), snd_music_get_song(void); extern void snd_music_switch(int, int), snd_music_start(int), snd_music_set_volume(int), snd_music_set_tempo(int);
/* Every frame adjusts the ambient music mix and volume from a count of nearby things and occasionally restarts
   the area music. */
void snd_update_ambient(void)
{
    int n = mon_nearest_hostile_dist();
    if (n > 1) {
        if (snd_music_get_song() != 1) {
            if (snd_music_get_song() == 2) snd_music_switch(1, 0x9c4);
            else snd_music_start(1);
        }
        n--;
        snd_music_set_volume(100 - n);
        snd_music_set_tempo(107 - n / 2);
    } else {
        if (snd_music_get_song() != 2) {
            snd_music_start(2);
            snd_music_set_volume(100);
            snd_music_set_tempo(100);
        }
    }
    if ((int)((unsigned)(rng_next() * 1000) >> 15) > 0x3e6) snd_start_area_music();
}
/* @modular CODE2 */
#include "world.h"
#define res_get ((void *(*)(int, int))res_get)
void view_render_frame(void);
#undef res_get
#include "chars.h"
#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open)
#define res_get ((int *(*)(int, int))res_get)
extern int g_draw_page; extern unsigned char g_portrait_dirty[], g_spellpanel_open_1, g_status_tint_0_2[];
extern int g_res_base_hud, g_spellpanel_member[];
void hud_draw_party_panels(int flip);
#undef g_spellpanel_open
#undef res_get
extern short g_move_vel[];
void move_clamp_axis(int i);
#define g_move_vel ((char *)g_move_vel)
void *memset(void *, int, unsigned); 
#undef g_move_vel
#define clock_game_ticks ((int (*)(void))clock_game_ticks)
extern void res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_res_base_hud;
extern unsigned char g_portrait_dirty[], g_portrait_dirty_1, g_spellpanel_open, g_palette[], g_ui_screen;
#define Q1(a, p) gfx_draw_resource_picture((a), 0, (p) + g_palette_set * 3, 0) /* STANDIN: p ahead of the product: p is evaluated first and spilled to the one stack slot, as the expanded parameter was */
#define Q2(p) res_release((p) + g_palette_set * 3, 0) /* STANDIN: p ahead of the product (as Q1) */
/* @fragment CODE2:m2c0c0:24 */

extern void res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_res_base_hud;
extern unsigned char g_portrait_dirty[], g_portrait_dirty_1, g_spellpanel_open, g_palette[], g_ui_screen;



void view_redraw_screen(void);
/* Every 180 game ticks runs trigger script 0x31 and, on a cycle of five, scripts 0x30..0x2d in turn. */
void script_run_timed_triggers(void)
{
    if (clock_game_ticks() > g_timed_script_mark + 0xb4) {
        switch (g_timed_script_phase) {
        case 4:
            script_run_trigger(0x2d);
            g_timed_script_phase = -1;
        case 3:
            script_run_trigger(0x2e);
        case 2:
            script_run_trigger(0x2f);
        case 1:
            script_run_trigger(0x30);
        case 0:
            script_run_trigger(0x31);
        }
        g_timed_script_phase++;
        g_timed_script_mark = clock_game_ticks();
    }
}

extern void res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_res_base_hud;
extern unsigned char g_portrait_dirty[], g_portrait_dirty_1, g_spellpanel_open, g_palette[], g_ui_screen;

/* Marks the frame strips for recapture and, when the palette set changes, switches to it and redraws the main
   screen. */
void view_set_palette_set(int m)
{
    g_frame_recapture = 1;
    if (g_palette_set == m) return;
    g_palette_set = m;
    view_redraw_screen();
}

extern void res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_res_base_hud;
extern unsigned char g_portrait_dirty[], g_portrait_dirty_1, g_spellpanel_open, g_palette[], g_ui_screen;

/* Redraws the whole main screen: frame, side strips, party panels, 3D view, ambient sound, palette, overlay
   pictures and cursor, then flips pages. */
void view_redraw_screen(void)
{
    gfx_set_draw_page(g_draw_page);
    Q1(0, g_res_base_hud + 1);
    Q1(0xc8, g_res_base_hud + 2);
    Q2(g_res_base_hud + 1);
    Q2(g_res_base_hud + 2);
    if (g_frame_recapture) {
        if (g_frame_strip_left) {
            res_sprite_free(g_frame_strip_left);
            res_sprite_free(g_frame_strip_right);
            res_sprite_free(g_msgline_saved_rect);
        }
        g_frame_strip_left = gfx_grab_sprite(0, 0x20, 4, 0x100, 0xff);
        g_frame_strip_right = gfx_grab_sprite(0x104, 0x20, 4, 0x100, 0xff);
        g_msgline_saved_rect = gfx_grab_sprite(0x106, 0x20, 0xb, 0x100, 0xff);
    }
    g_portrait_dirty[0] = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    hud_draw_party_panels(0);
    g_compass_last_angle_page1 = -1;
    g_compass_last_angle = -1;
    view_render_frame();
    snd_update_ambient();
    if (g_frame_recapture) {
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
    }
    if (g_view_overlay_mode == 1) {
        gfx_draw_resource_picture(4, 0x20, g_res_base_hud + 0x7b, 0);
        hud_draw_view_frame();
    }
    if (g_view_overlay_mode == 2) {
        gfx_draw_resource_picture(4, 0x20, g_res_base_view_pics + 0x14, 9);
        hud_draw_view_frame();
    }
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
    ui_click_flush();
    g_ui_screen = 0;
    sys_poll_quit();
    kbd_restore_last_key();
    g_frame_recapture = 0;
}

#undef clock_game_ticks
#undef Q1
#undef Q2
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern void clock_state_push(int), pf_key_get(void), clock_state_pop(void); extern int clock_ticks(void), pf_key_peek(void);
extern unsigned char g_world_active, g_msg_pending; extern int g_msg_expire_tick; extern char g_msg_text[2048], *g_msg_game_paused; extern short g_pause_requested;
/* Pauses the game (world and clock frozen, message "Game is paused...Press 'P' to continue") until P is
   pressed again. */
extern void input_drain(void);
void game_pause(void)
{
    char *s;
    g_world_active = 0;
    clock_state_push(0);
    s = g_msg_game_paused;
    g_msg_expire_tick = clock_ticks() + 0x5a;
    strcpy(g_msg_text, s);
    g_msg_pending = 1;
    hud_msg_draw();
    while (pf_key_peek() == 0x50) ;
    while (pf_key_peek() != 0x50) ;
    pf_key_get();
    g_msg_expire_tick = clock_ticks() - 1;
    hud_msg_expire();
    clock_state_pop();
    g_world_active = 1;
    input_drain();      /* step 3.2b: a P pressed meanwhile is applied before the request is cleared, as before */
    g_pause_requested = 0;
}

#define g_text_buf ((char *)g_text_buf)
#define sys_wait_ticks ((int (*)(unsigned, int))sys_wait_ticks)
int abs(int);
#pragma intrinsic(abs)
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
void *memset(void *, int, unsigned); int sprintf(char *, const char *, ...);
extern int clock_ticks(void);


extern void gfx_page_show(int);


extern short g_pause_requested;
extern short g_move_vel[], g_move_accel[], g_move_decel[];
extern int g_move_forward, g_move_turn, g_move_strafe, g_msg_expire_tick, g_draw_page, g_view_spin, g_party_facing; extern unsigned g_pending_story_event;
extern unsigned g_time_of_day; extern char *g_fmt_time_of_day; extern char g_msg_text[2048];

/* The main loop: reads movement keys and mouse, updates velocities, moves, renders, flips pages, handles story
   events, menu, messages, clock.  Step 3.2b: the requests of the keyboard handler (pause, movement intent) are
   applied by input_drain right before the loop reads or overwrites them (the key reads apply them too). */
void game_main_loop(void)
{
    int i;

    input_drain();
    g_move_intent_a = -1;
    mouse_poll_move_input();
    g_move_limit = 0xa0;
    g_move_limit_1 = 0x50;
    g_move_limit_2 = 0xa0;
    g_move_limit_3 = 0xa0;
    g_move_limit_4 = 0x50;
    g_move_limit_5 = 0x50;
    input_drain();
    g_pause_requested = 0;
    clock_ticks();
    for (;;) {
        g_move_forward = 0;
        g_move_turn = 0;
        g_move_strafe = 0;
        mouse_poll_move_input();
        switch ((unsigned short)pf_key_peek()) {
        case 0x53:
            save_quick_save();
            break;
        case 0x149:
            if (pf_key_is_down(0x48)) { g_move_intent_a = 4; g_move_intent_b = 1; }
            else if (pf_key_is_down(0x50)) { g_move_intent_a = 5; g_move_intent_b = 1; }
            else { g_move_intent_a = 1; g_move_intent_b = 1; }
            break;
        case 0x147:
            if (pf_key_is_down(0x48)) { g_move_intent_a = 4; g_move_intent_b = -1; }
            else if (pf_key_is_down(0x50)) { g_move_intent_a = 5; g_move_intent_b = -1; }
            else { g_move_intent_a = 1; g_move_intent_b = -1; }
            break;
        case 0x148:
            if (pf_key_is_down(0x47)) { g_move_intent_a = 4; g_move_intent_b = -1; }
            else if (pf_key_is_down(0x49)) { g_move_intent_a = 4; g_move_intent_b = 1; }
            else { g_move_intent_a = 0; g_move_intent_b = -1; }
            break;
        case 0x150:
            if (pf_key_is_down(0x47)) { g_move_intent_a = 5; g_move_intent_b = -1; }
            else if (pf_key_is_down(0x49)) { g_move_intent_a = 5; g_move_intent_b = 1; }
            else { g_move_intent_a = 0; g_move_intent_b = 1; }
            break;
        case 0x14d:
        case 0x151:
            g_move_intent_a = 2; g_move_intent_b = 1;
            break;
        case 0x14b:
        case 0x14f:
            g_move_intent_a = 2; g_move_intent_b = -1;
            break;
        case 0x14c:
            memset(g_move_vel, 0, 12);
            g_move_intent_a = -1;
            break;
        case 0x52:
            if (pf_shift_state(3)) save_quick_load();
            break;
        case 0x54:
            sprintf(g_text_buf, g_fmt_time_of_day, g_time_of_day >> 16, ((g_time_of_day >> 16) + 1) % 24);
            g_msg_expire_tick = clock_ticks() + 0x5a;
            strcpy(g_msg_text, g_text_buf);
            g_msg_pending = 1;
            hud_msg_draw();
            break;
        }
        input_drain();
        if (g_pause_requested) game_pause();
        input_drain();
        i = 0;
        if (g_move_intent_a > -1) {
            if (g_move_intent_a == 4 && g_move_vel[4] == 0) g_move_vel[4] = abs(g_move_vel[0]) * g_move_intent_b;
            if (g_move_intent_a == 5 && g_move_vel[5] == 0) g_move_vel[5] = abs(g_move_vel[5]) * g_move_intent_b;
            g_move_vel[g_move_intent_a] += g_move_intent_b * g_move_accel[g_move_intent_a];
            move_clamp_axis(g_move_intent_a);
            if (g_move_intent_a == 4) {
                g_move_vel[0] = abs(g_move_vel[4]);
                g_move_vel[0] = -g_move_vel[0];
                g_move_vel[1] = g_move_vel[4];
                move_clamp_axis(0);
                i = 2;
                move_clamp_axis(1);
            }
            if (g_move_intent_a == 5) {
                g_move_vel[0] = abs(g_move_vel[5]);
                g_move_vel[1] = g_move_vel[5];
                move_clamp_axis(0);
                i = 2;
                move_clamp_axis(1);
            }
        }
        for (; i < 5; i++) {
            if (i != g_move_intent_a || g_move_intent_b * g_move_vel[i] < 0) {
                if (g_move_vel[i] > 0) {
                    g_move_vel[i] -= g_move_decel[i];
                    if (g_move_vel[i] < 0) g_move_vel[i] = 0;
                } else if (g_move_vel[i] < 0) {
                    g_move_vel[i] += g_move_decel[i];
                    if (g_move_vel[i] > 0) g_move_vel[i] = 0;
                }
            }
        }
        if (g_move_forward || g_move_turn || g_move_strafe) {
            g_move_turn = (short)((unsigned)(g_move_turn * 10) >> 3);
            g_move_forward = (short)((unsigned)(g_move_forward * 20) >> 3);
        } else {
            g_move_strafe = g_move_vel[2];
            g_move_turn = (short)((unsigned)(g_move_vel[1] * 20) >> 3);
            g_move_forward = (short)((unsigned)((g_move_vel[3] + g_move_vel[0]) * 20) >> 3);
        }
        input_drain();
        g_move_intent_a = -1;
        sys_frame_mark();
        party_expire_hand_timers();
        party_expire_effects();
        hud_expire_spell_panels();
        party_motion_update();
        door_anim_step();
        view_render_frame();
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        hud_draw_party_panels(1);
        snd_sfx_flush_queue();
        snd_update_ambient();
        sys_wait_ticks(2, 0);
        if (g_pending_story_event) story_event_dispatch();
        if (g_menu_request) game_menu();
        ui_click_dispatch();
        hud_msg_draw();
        hud_msg_expire();
        clock_advance_time();
        if (g_view_spin) {
            if (g_opt_step_movement) g_party_facing = (g_party_facing + 0x5a) % 360;
            else g_party_facing = (g_party_facing + 0xf) % 360;
        }
        script_run_timed_triggers();
        if (g_mouse_toggle_request || kbd_take_space()) {
            mouse_toggle_capture();
            g_mouse_toggle_request = 0;
        }
    }
}

#undef g_text_buf
#undef sys_wait_ticks
extern void pagestack_push(int); extern void gfx_set_draw_page(unsigned char); extern void pf_video_fill_rect(int, int, int, int, int); extern void pagestack_pop(void);
extern short g_gfx_rows;
/* Fills both display pages with colour 0. */
void gfx_clear_both_pages(void)
{
    pagestack_push(0);
    gfx_set_draw_page(0);
    pf_video_fill_rect(0, 0, g_gfx_rows, 0x140, 0);
    gfx_set_draw_page(1);
    pf_video_fill_rect(0, 0, g_gfx_rows, 0x140, 0);
    pagestack_pop();
}

#include "pf_file.h"
extern void exit(int), pf_dos_print(char *), pf_key_get(void);

/* At start-up checks the free disk space (pf_disk_free) and prints a warning (or exits when under 2 MB) through DOS. */
void sys_check_disk_space(void)
{
    unsigned free;
    if (pf_disk_free(&free) == 0) {
        if (free < 0x200000) {
            pf_dos_print(g_msg_disk_low_1);
            pf_dos_print(g_msg_disk_low_2);
            pf_dos_print(g_msg_disk_low_3);
            exit(1);
        }
        if (free < 0x306000) {
            pf_dos_print(g_msg_disk_warn_1);
            pf_dos_print(g_msg_disk_warn_2);
            pf_dos_print(g_msg_disk_warn_3);
            pf_dos_print(g_msg_disk_warn_4);
            pf_dos_print(g_msg_disk_warn_5);
            pf_dos_print(g_msg_disk_warn_6);
            pf_dos_print(g_msg_press_any_key);
            pf_key_get();
        }
    } else {
        pf_dos_print(g_msg_disk_unknown_1);
        pf_dos_print(g_msg_disk_unknown_2);
        pf_dos_print(g_msg_disk_unknown_3);
        pf_dos_print(g_msg_disk_unknown_4);
        pf_dos_print(g_msg_disk_unknown_5);
        pf_dos_print(g_msg_disk_unknown_6);
        pf_dos_print(g_msg_disk_unknown_7);
        pf_key_get();
    }
}

#define res_load ((void (*)(char *, int))res_load)
void *memset(void *, int, unsigned);
extern void sys_init(char *, int), gfx_set_palette(unsigned char *);
extern int pf_file_exists(char *, unsigned short), pf_file_open_read(char *); extern void res_load_game_data(void), sintab_load(void), front_intro_and_title(void), party_load_chars(void), pal_load(unsigned char *, int, int, char *, int);
extern void res_lock(char *, int);
extern char *g_cfg; extern int g_res_base_hud;
extern unsigned char g_palette[], g_cursor_page; extern int g_palette_set, g_draw_page, g_text_fd, g_clock_running; extern unsigned g_time_of_day;
/* Starts the game: opens resources, sets video mode, loads options, game data, party (or runs intro and
   title), palette, music and mouse, then enters the start level. */
void game_init(int arg)
{
    int r;
    sys_register_hooks();   /* step 3.13: the engine's services for the platform and res (src/engine/core/hostreg.c) */
    cine_story_register(); pointer_register(); scene_ops_register();   /* step 3.9z: the game's hooks into the engine */
    clock_set_tick_hook(clock_tick_hook);   /* before sys_init installs the timer interrupt: every tick runs the hook */
    sys_init("RES", 0xb);
    if (!g_cfg[0x72]) sys_check_disk_space();
    ui_set_msgbox_style("Ravenloft", 1, 0x3c);
    gfx_set_mode(3);
    memset(g_palette, 0, 0x300);
    gfx_set_palette(g_palette);
    gfx_clear_both_pages();
    options_load();
    snd_music_set_volume(0x5a);
    r = pf_file_exists("CHARS", 0);
    g_text_fd = pf_file_open_read("t");
    res_load_game_data();
    sintab_load();
    if (!r) front_intro_and_title();
    else {
        party_load_chars();
        gfx_clear_both_pages();
    }
    pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
    gfx_set_palette(g_palette);
    sys_quit_enable();
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    res_load((char *)g_res_base_hud + 0x2c, 0);
    res_lock((char *)g_res_base_hud + 0x2c, 0);
    g_time_of_day = 0xe0000;
    if (r) {
        mouse_init_cursor();
        g_cursor_page = g_draw_page ^ 1;
        cursor_show();
        level_enter(arg);
    }
    g_clock_running = 1;
}

#undef res_load
char *getenv(const char *); int atoi(const char *); void exit(int);
extern void mouse_refresh_cursor(void); extern void mem_free(void *); extern void sintab_free(void); extern void sys_shutdown_devices(void); extern void gfx_set_mode(int);

extern void *g_sintab_block_a, *g_sintab_block_b;


extern int g_quest_flags[8];
#include "world.h"
struct party_pos_view { unsigned short frac; short cell; };
/* STANDIN: the party cells 0x755d0 / 0x755d4 read as records through the level record (g_level_header - 0x48 / - 0x44): the module declares them as unsigned short scalars (view_render_frame needs their -oa memory nodes), main needs no node for them */
#define PARTY_X (*(struct party_pos_view *)((char *)&g_level_header - 0x48))
#define PARTY_Y (*(struct party_pos_view *)((char *)&g_level_header - 0x44))
extern int g_party_facing; extern unsigned g_pending_story_event;
/* Shuts down: hides cursor, frees tables, shuts down sound and input and calls exit(code), restoring text mode
   unless code is 10 or 12. */
void game_exit(int code)
{
    mouse_refresh_cursor();
    mem_free(g_sintab_block_a);
    mem_free(g_sintab_block_b);
    sintab_free();
    sys_shutdown_devices();
    if (code != 10 && code != 12) gfx_set_mode(0xff);
    exit(code);
}

extern void mouse_refresh_cursor(void); extern void mem_free(void *); extern void sintab_free(void); extern void sys_shutdown_devices(void); extern void gfx_set_mode(int);

extern void *g_sintab_block_a, *g_sintab_block_b;


extern int g_quest_flags[8];
extern int g_party_facing; extern unsigned g_pending_story_event;

/* Program entry (CODE.2).  Clears the view and ray-caster state and the first four quest flag words, puts the party
   at the centre of cell (start_x, start_y) facing start_facing in level start_level, and starts the game.  The
   defaults are level 0x16, cell (4, 4), facing 270 degrees; four environment variables of obscured names
   (ALSIU, KHSSDKJ, CANLW, SEPVON: level, x, y, facing) override them (a developer start-up hook).  Then game_init loads
   everything, the pending story event 9999 (0x270f) runs, and the main loop runs until the game exits. */
void main(void)
{
    int start_level, start_x, start_y, start_facing;
    start_level = 0x16;
    start_x = 4;
    start_y = 4;
    start_facing = 0x10e;
    if (getenv("ALSIU")) {
        start_level = atoi(getenv("ALSIU"));
        start_x = atoi(getenv("KHSSDKJ"));
        start_y = atoi(getenv("CANLW"));
        start_facing = atoi(getenv("SEPVON"));
    }
    g_view_param_a = 0;
    g_view_scale = 0;
    g_view_cos = 0;
    g_view_sin = 0;
    g_ray_origin_x = 0;
    g_ray_origin_y = 0;
    g_ray_column_base = 0;
    g_ray_step_a = 0;
    g_ray_step_c = 0;
    g_ray_x = 0;
    g_ray_y = 0;
    g_ray_step_b = 0;
    g_ray_aux_offset = 0;
    g_ray_aux_y = 0;
    g_ray_aux_x = 0;
    g_quest_flags[0] = 0;
    g_quest_flags[1] = 0;
    g_quest_flags[2] = 0;
    g_quest_flags[3] = 0;
    PARTY_X.frac = 0x8000;
    PARTY_Y.frac = 0x8000;
    PARTY_X.cell = start_x;
    PARTY_Y.cell = start_y;
    g_party_facing = start_facing;
    game_init(start_level);
    g_pending_story_event = 0x270f;
    game_main_loop();
    game_exit(-1);
}
