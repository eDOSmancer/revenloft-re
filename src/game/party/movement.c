/* @modular CODE2 */
#include "bssalign.h"
#include "records.h"
extern struct party_member g_party[4];
extern char g_msg_text[2048];
/* @fragment CODE2:m2c0c0:2 */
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
#define g_member0_flags (*(unsigned char (*)[568])((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */

/* The game's core module: quest flags, the message line, dice, story events and party remarks, the in-game
   clock with poison / disease / healing ticks, the 3D view frame and party panels, movement limits, the main
   game loop (game_main_loop), game start-up (game_init, main) and shut-down (game_exit). */
extern unsigned char g_opt_step_movement; extern int g_party_facing;
/* Sets the facing angle in degrees; in step movement mode snaps it to one of the four compass directions. */
void view_set_facing(int degrees)
{
    if (g_opt_step_movement) g_party_facing = (((degrees / 45 + 1) % 8) / 2) * 90;
    else g_party_facing = degrees;
}
/* @modular CODE2 */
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
extern int g_res_base_hud;
#include "chars.h"
#define M000718e0_iO ((char *)&g_party)
void *memset(void *, int, unsigned);
extern void *mem_alloc(int); extern void gfx_page_show_back(void), gfx_set_draw_page(unsigned char), dialogue_expand_alternatives(unsigned char *, char *, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, char *, int); extern void gfx_draw_res(int, int, int, int, int), snd_play_voice(int), gfx_page_show(int), sys_wait_ticks(unsigned, int), ui_click_flush(void), snd_sfx_stop(void), mem_free(void *);
extern int g_draw_page, g_res_base_portraits, g_speech_voice, g_snd_base_dialogue; extern unsigned char g_text_buf[];  extern short g_move_panel_active, g_view_zone_active;
#undef M000718e0_iO
#include "chars.h"
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
#undef M000718e0_iO
#include "chars.h"
extern unsigned clock_game_ticks(void);
  extern unsigned char g_portrait_dirty[];
extern unsigned clock_game_ticks(void);
extern unsigned g_spellpanel_busy_until, g_spellpanel_busy_until_1; extern unsigned char g_spellpanel_open, g_spellpanel_open_1;
#include <string.h>
#define g_text_buf ((char *)g_text_buf)
#define M000718e0_iO ((struct CHR *)&g_party)
struct CHR { char name[0x10]; unsigned short st; char p12[0x122]; unsigned char slow : 1, b1 : 7; char rest[0x113]; };
 extern char g_msg_text[2048], *g_msg_poison, *g_msg_disease; extern int g_msg_expire_tick; extern unsigned char g_msg_pending;
#undef g_text_buf
#undef M000718e0_iO
extern int g_effect_tick_phase, g_clock_hour_mark, g_clock_effect_mark, g_game_clock; extern unsigned g_time_of_day;   extern unsigned char g_portrait_dirty[];  
#include "world.h"
#include "world.h"
#include "world.h"
extern void gfx_draw_image(int, int, int, int); extern int res_get(int, int);
extern int g_frame_strip_left, g_frame_strip_right, g_view_frame_piece_row[12], g_view_frame_piece_col[12], g_palette_set; extern int g_res_base_hud;
extern void gfx_page_show(int); extern int g_draw_page;
#include "world.h"
#define M000718e0_iO ((char *)&g_party)
#define clock_game_ticks ((int (*)(void))clock_game_ticks)
#define res_get ((unsigned char *(*)(int, int))res_get)
 extern short g_detect_magic_count; extern int g_res_base_hud, g_hand_glyph_mask[]; extern unsigned char g_status_tint_0_2[], g_active_hand;
#undef M000718e0_iO
#undef clock_game_ticks
#undef res_get
#include "world.h"
extern unsigned g_time_of_day; extern unsigned g_level;
#include "world.h"
#define res_get ((void *(*)(int, int))res_get)
#undef res_get
#include "chars.h"
#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open)
#define M000718e0_iO ((unsigned char *)&g_party)
#define res_get ((int *(*)(int, int))res_get)
extern int g_draw_page; extern unsigned char g_portrait_dirty[], g_spellpanel_open_1, g_status_tint_0_2[];
extern int g_res_base_hud, g_spellpanel_member[];
#define RW(o) (*(unsigned short *)(M000718e0_iO + (o) + k * MEMBER_SIZE))
#define RS(o) (*(short *)(M000718e0_iO + (o) + k * MEMBER_SIZE))
#define RI(o) (*(int *)(M000718e0_iO + (o) + k * MEMBER_SIZE))
#define RB(o) (M000718e0_iO[(o) + k * MEMBER_SIZE])
/* @fragment CODE2:m2c0c0:23 */

#undef g_spellpanel_open
#undef M000718e0_iO
#undef res_get
#undef RW
#undef RS
#undef RI
#undef RB
extern short g_move_vel[];
/* Clamps the velocity of movement axis i to plus or minus its limit. */
void move_clamp_axis(int i)
{
    if (g_move_vel[i] > (&g_move_limit)[i]) g_move_vel[i] = (&g_move_limit)[i];
    else if (g_move_vel[i] < -(&g_move_limit)[i]) g_move_vel[i] = -(&g_move_limit)[i];
}


/* Stores the speed limit of movement axis i. */
void move_set_limit(int i, int v) { (&g_move_limit)[i] = v; }

#define g_move_vel ((char *)g_move_vel)
void *memset(void *, int, unsigned); 
/* Clears the 12-byte movement velocity block. */
void move_clear_velocity(void) { memset(g_move_vel, 0, 0xc); }

#undef g_move_vel
#define clock_game_ticks ((int (*)(void))clock_game_ticks)
/* Module 0002f820..0002fb80: move_reset_limits, script_run_timed_triggers (switch; its jump table sits between the two), view_set_palette_set (early return jumps to script_run_timed_triggers's ret; the tail call to view_redraw_screen falls through), view_redraw_screen. The palette-colour calls of view_redraw_screen go through the helper macros Q1/Q2: their argument p is the stack temporary the original stores and reloads */
extern void res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_res_base_hud;
extern unsigned char g_portrait_dirty[], g_portrait_dirty_1, g_spellpanel_open, g_palette[], g_ui_screen;


/* Q1/Q2 were static helpers that the compiler expanded in line; 10.0a emits every referenced static out of line, so they are macros */
#define Q1(a, p) gfx_draw_resource_picture((a), 0, (p) + g_palette_set * 3, 0) /* STANDIN: p ahead of the product: p is evaluated first and spilled to the one stack slot, as the expanded parameter was */
#define Q2(p) res_release((p) + g_palette_set * 3, 0) /* STANDIN: p ahead of the product (as Q1) */
/* Resets the six movement axis speed limits to their defaults and clears nothing else. */
void move_reset_limits(void)
{
    g_move_limit = 0xa0; g_move_limit_1 = 0x50; g_move_limit_2 = 0xa0;
    g_move_limit_3 = 0xa0; g_move_limit_4 = 0x50; g_move_limit_5 = 0x50;
}
