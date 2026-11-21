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
#include "dice.h"
#include "world.h"
#include <stdlib.h>
#include "records.h"
#include <stdio.h>
/* @fragment CODE2:m1c704:6 */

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
