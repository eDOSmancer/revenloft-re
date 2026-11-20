/* @modular CODE2 */
#include "c2state.h"
#include "bssalign.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2world.h"
#include "codes.h"
#include "spells.h"
#include "chars.h"
#include "chars.h"
extern signed char g_str_hit_adj[];
#include "chars.h"
#include "dice.h"
#include "world.h"
#define g_member0_effects (*(int *)((char *)&g->party + 306)) /* STANDIN: view, g_party + 0x132 */
#include "world.h"
#include "chars.h"
#include "dice.h"
#include "world.h"
#define PARTY_BYTES ((char *)&g->party)
#define g_member0_temp_hp (*(int *)((char *)&g->party + 275)) /* STANDIN: view, g_party + 0x113 */
#undef PARTY_BYTES
#include "chars.h"
#include "dice.h"
#include "chars.h"
#include "dice.h"
extern signed char g_class_hit_die[], g_con_hp_bonus[];
extern signed char g_class_hit_die[], g_con_hp_bonus[];
#define PARTY_BYTES ((char *)&g->party)
extern char g_text_buf[];
extern unsigned short g_xp_table_head[][20], g_xp_table[][20];
#undef PARTY_BYTES
#include <stdlib.h>
#include "records.h"
extern char *g_monster_types;
extern unsigned char g_monster_target_by_dir[];
#include "chars.h"
extern signed char g_class_hit_die[], g_con_hp_bonus[];
#define PARTY_BYTES ((char *)&g->party)
extern char g_text_buf[], *g_fmt_gains_level; extern unsigned short g_xp_table[][20];
#undef PARTY_BYTES
#include "world.h"
#include "world.h"
#include "world.h"
#include "dice.h"
#pragma intrinsic(abs)
union fixed16 { int v; struct { unsigned short frac; short whole; } part; };
struct monster_ai { unsigned char f8, f9, fa; unsigned char fb0 : 1, absent : 1, fb2 : 6; };
#pragma pack(1)
struct monster_view { union fixed16 row, col; struct monster_ai ai; unsigned short cell, type; short timer, hp; unsigned short b0 : 1, b1 : 2, b3 : 3, b6 : 3, rest : 7; };
#pragma pack()
#include "world.h"
extern char *g_monster_types;
#include <stdio.h>
#include "world.h"
#define MONSTERS_AS_HP ((struct monster_hp_view *)(*(struct monster_view (*)[])&g->monsters))
#define PARTY_BYTES ((char *)&g->party)
#define STRENGTH_BASE ((unsigned char *)&g_member0_str)
#define STR_PCT_BASE ((unsigned char *)&g_member0_str_pct)
#define TEMP_HP_BASE ((int *)&g_member0_temp_hp)
#define EFFECTS_BASE ((int *)&g_member0_effects)
struct monster_hp_view { char pad_00[0xe]; unsigned short type; short timer, hp; char pad_14[2]; };
  extern char *g_monster_types, g_text_buf[];
extern unsigned char g_item_charges[]; extern signed char g_str_dmg_adj[];
/* @fragment CODE2:m1c704:6 */

#undef MONSTERS_AS_HP
#undef PARTY_BYTES
#undef STRENGTH_BASE
#undef STR_PCT_BASE
#undef TEMP_HP_BASE
#undef EFFECTS_BASE

/* Data of these modules: message formats, charge counts and the rule tables (hit points, THAC0, strength, saving throws). */
char *g_fmt_loses_level = "%s loses a level.";
char *g_fmt_monster_misses = "%s swings and misses.";
char *g_fmt_gains_level = "%s gains a level.";
char *g_fmt_member_misses = "%s swings at %s and misses.";
/* charges left per charged item type (index = item type byte +0x31) */
unsigned char g_item_charges[14] = { 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc };
/* hit point bonus per level by constitution score; indexed class group (class code / 3) * 19 + constitution */
signed char g_con_hp_bonus[39] = {
    0xc, -3, -2, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    2, 3, 4, 5, -3, -2, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 2, 2, 2, 2
};
/* hit die per class code (fighter, paladin, ranger: d10; cleric: d8; mage: d4; thief: d6) */
signed char g_class_hit_die[6] = { 10, 10, 10, 8, 4, 6 };
/* THAC0 tables: two bytes per class code (levels per step, points per step), see advance_thac0 */
unsigned char g_thac0_table = 1;
unsigned char g_thac0_table_div0 = 1;
unsigned char g_thac0_table_rest[9] = { 1, 1, 1, 1, 2, 3, 1, 3, 1 };   /* no name in the sources */
/* to-hit adjustment by strength score (AD&D 2e table 1) */
signed char g_str_hit_adj[25] = { 2, -5, -3, -3, -2, -2, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 3, 3, 4, 4, 5, 6 };
/* damage adjustment by strength score (AD&D 2e table 1) */
signed char g_str_dmg_adj[51] = {
    7, -4, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 2, 7, 8, 9, 10, 0xb, 0xc, 0xe, -3, -2, -2, -1, -1, -1,
    0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 5, 6, 6,
    6, 7, 7
};
/* which party member (0 left front, 1 right front, 4..7: random choices, 5 = front pair) a monster attacks by relative direction */
unsigned char g_monster_target_by_dir[10] = { 5, 0, 5, 0, 5, 1, 5, 1 };
/* saving throws vs death/paralysis/poison: per class code a row of 23 entries (4 bytes) by level, see combat_saving_throw */
int g_save_death_table = 0x10;
unsigned char g_save_death_table_rest[548] = { 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
/* saving throws vs spells, same layout */
int g_save_spell_table = 0x13;
unsigned char g_save_spell_table_rest[548] = { 0x11, 0, 0, 0, 0x11, 0, 0, 0, 0x10, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 0x13, 0, 0, 0, 0x11, 0, 0, 0, 0x11, 0, 0, 0, 0x10, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 0x13, 0, 0, 0, 0x11, 0, 0, 0, 0x11, 0, 0, 0, 0x10, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0 };   /* no name in the sources */
