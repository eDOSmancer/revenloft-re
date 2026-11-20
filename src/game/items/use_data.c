/* @modular CODE2 */
#include "bssalign.h"
#include "c2amap.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2party.h"
#include "c2pf.h"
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
#define party_rec ((struct party_member *)&g_party)
#undef party_rec
#include "chars.h"
extern unsigned char g_palette[];
#include "snd.h"
extern unsigned char g_palette[], g_text_buf[], g_status_tint_5[]; extern int g_draw_page;
extern int g_draw_page; extern unsigned char g_text_buf[], g_held_item_flag; extern short g_held_item;
#include "chars.h"
#include "world.h"
extern void hud_msg_post(char *), snd_sfx_queue(void *, int, int, int), thrown_item_throw(int, int, int, int), container_set_slot_identified(int, int, int); extern unsigned char container_slot_identified(int, int);
extern char *g_snd_base_world;
#pragma pack(1)
#pragma pack()
#pragma pack()
#include "world.h"
extern unsigned char party_slot_identified(int, int), container_slot_identified(int, int); extern void thrown_item_throw(int, int, int, int), container_set_slot_identified(int, int, int), hud_msg_post(char *);
#include "records.h"
#define party_rec ((struct party_member *)&g_party)
 extern int g_draw_page;   extern unsigned short g_view_draw_count[]; extern struct draw_entry g_view_draw_list[][400]; extern struct monster g_monsters[];
#undef party_rec
#include "world.h"
#include "world.h"
#include "world.h"
#include "world.h"
#include <string.h>
#include <stdio.h>
#define g_text_buf ((char *)g_text_buf)
 extern char *g_spell_msg_casts, *g_spell_msg_fails, *g_spell_msg_aborted; extern unsigned char g_portrait_dirty[];
extern unsigned char party_slot_identified(int, int); extern void party_set_slot_identified(int, int, int), hud_msg_post(char *); extern int spell_cast(char *, int);
#undef g_text_buf
#include "chars.h"
extern unsigned char party_slot_identified(int, int); extern void party_set_slot_identified(int, int, int);
extern unsigned char g_portrait_dirty[];
#include "chars.h"
#define g_text_buf ((char *)g_text_buf)
extern void hud_msg_post(char *), snd_sfx_queue(void *, int, int, int);
extern char *g_fmt_no_healing_needed, *g_fmt_feels_better, *g_snd_base_world; extern unsigned char g_portrait_dirty[];
#undef g_text_buf
#include <stdio.h>
#include "records.h"
#include "world.h"
#include "dice.h"
#define g_text_buf ((char *)g_text_buf)
#define party_rec ((struct party_member *)&g_party)
#define g_snd_base_world (*(int *)&g_snd_base_world)
#define snd_sfx_queue ((void (*)(int, int, int, int))snd_sfx_queue)
extern void missile_launch(int, int, int, int, int), hud_msg_post(char *);
extern unsigned char g_portrait_dirty[];
extern struct monster g_monsters[];
/* @fragment CODE2:m33df0:2 */

#undef g_text_buf
#undef party_rec
#undef g_snd_base_world
#undef snd_sfx_queue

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
