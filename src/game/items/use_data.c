/* @modular CODE2 */
#include "c2state.h"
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
#include "chars.h"
#include "snd.h"
 extern int g_draw_page;
extern int g_draw_page;
#include "chars.h"
#include "world.h"
extern void thrown_item_throw(int, int, int, int), container_set_slot_identified(int, int, int); extern unsigned char container_slot_identified(int, int);
#pragma pack(1)
#pragma pack()
#pragma pack()
#include "world.h"
extern unsigned char party_slot_identified(int, int), container_slot_identified(int, int); extern void thrown_item_throw(int, int, int, int), container_set_slot_identified(int, int, int);
#include "records.h"
 extern int g_draw_page;
#include "world.h"
#include "world.h"
#include "world.h"
#include "world.h"
#include <string.h>
#include <stdio.h>
 extern P32T(char) g_spell_msg_casts; extern P32T(char) g_spell_msg_fails; extern P32T(char) g_spell_msg_aborted; 
extern unsigned char party_slot_identified(int, int); extern void party_set_slot_identified(int, int, int); 
#include "chars.h"
extern unsigned char party_slot_identified(int, int); extern void party_set_slot_identified(int, int, int);
#include "chars.h"
#include <stdio.h>
#include "records.h"
#include "world.h"
#include "dice.h"
/* @fragment CODE2:m33df0:2 */


/* string and format data of this module (_DATA 0005d8c0-0005d8e0) */
P32T(char) g_msg_no_quiver = P32_INIT("YOU DO NOT HAVE A QUIVER EQUIPPED");
P32T(char) g_msg_no_arrows = P32_INIT("YOU DO NOT HAVE ANY ARROWS IN YOUR QUIVER");
P32T(char) g_msg_no_stones = P32_INIT("YOU HAVE NO STONES IN YOUR POUCH");
P32T(char) g_msg_need_sling_stone = P32_INIT("YOU MUST HOLD A SLING STONE OR SLING POUCH IN THE OTHER HAND.");
P32T(char) g_fmt_no_healing_needed = P32_INIT("%s does not need healing.");
P32T(char) g_fmt_feels_better = P32_INIT("%s feels better.");
P32T(char) g_fmt_no_ointment_needed = P32_INIT("%s does not need keoghtom's ointment");
/* ---- end of module data _DATA */
