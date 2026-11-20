/* @modular CODE2 */
#include "c2state.h"
#include "bssalign.h"
#include "c2amap.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2res.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2world.h"
#include "codes.h"
#include "spells.h"
#include "world.h"
#include "chars.h"
#include "world.h"
#include "chars.h"
#include "world.h"
#include "records.h"
#define party_rec ((struct party_member *)&g->party)
#undef party_rec
#include "chars.h"
#include "snd.h"
 extern int g_draw_page;
extern int g_draw_page; extern unsigned char g_held_item_flag; extern short g_held_item;
#include "chars.h"
#include "world.h"
extern void thrown_item_throw(int, int, int, int), container_set_slot_identified(int, int, int); extern unsigned char container_slot_identified(int, int);
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue) /* STANDIN: cast view, the module passes the sound as a void * */
extern char *g_snd_base_world;
#pragma pack(1)
#pragma pack()
#pragma pack()
#include "world.h"
extern unsigned char party_slot_identified(int, int), container_slot_identified(int, int); extern void thrown_item_throw(int, int, int, int), container_set_slot_identified(int, int, int);
#include "records.h"
#define party_rec ((struct party_member *)&g->party)
 extern int g_draw_page; extern struct draw_entry g_view_draw_list[2][400];
#undef party_rec
#include "world.h"
#include "world.h"
#include "world.h"
#include "world.h"
#include <string.h>
#include <stdio.h>
#define g_text_buf ((char *)g_text_buf)
 extern char *g_spell_msg_casts, *g_spell_msg_fails, *g_spell_msg_aborted; 
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty) /* STANDIN: view, the four portrait-redraw flags (g_portrait_dirty_1.._3 follow) as an array */
extern unsigned char party_slot_identified(int, int); extern void party_set_slot_identified(int, int, int); 
#undef g_text_buf
#include "chars.h"
extern unsigned char party_slot_identified(int, int); extern void party_set_slot_identified(int, int, int);
#include "chars.h"
#define g_text_buf ((char *)g_text_buf)
extern char *g_fmt_no_healing_needed, *g_fmt_feels_better, *g_snd_base_world; 
#undef g_text_buf
#include <stdio.h>
#include "records.h"
#include "world.h"
#include "dice.h"
#define g_text_buf ((char *)g_text_buf)
#define party_rec ((struct party_member *)&g->party)
#define g_snd_base_world (*(int *)&g_snd_base_world)
#undef snd_sfx_queue
#define snd_sfx_queue ((void (*)(int, int, int, int))snd_sfx_queue)
extern void missile_launch(int, int, int, int, int);
/* @fragment CODE2:m33df0:2 */

#undef g_text_buf
#undef party_rec
#undef g_snd_base_world
#undef snd_sfx_queue
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue) /* STANDIN: cast view, the module passes the sound as a void * */

/* string and format data of this module (_DATA 0005d8c0-0005d8e0) */
char *g_msg_no_quiver = "YOU DO NOT HAVE A QUIVER EQUIPPED";
char *g_msg_no_arrows = "YOU DO NOT HAVE ANY ARROWS IN YOUR QUIVER";
char *g_msg_no_stones = "YOU HAVE NO STONES IN YOUR POUCH";
char *g_msg_need_sling_stone = "YOU MUST HOLD A SLING STONE OR SLING POUCH IN THE OTHER HAND.";
char *g_fmt_no_healing_needed = "%s does not need healing.";
char *g_fmt_feels_better = "%s feels better.";
char *g_fmt_no_ointment_needed = "%s does not need keoghtom's ointment";
unsigned char g_pad_5d8dc[4] = { 0, 0, 0, 0 };   /* filler bytes no code names */
/* ---- end of module data _DATA */
