/* @fragment CODE2:m186c4:1 */
/* Uninitialised data of this module. */
int g_ui_saved_panel_right;
int g_ui_saved_panel_left;
/* BSS end */
#include "c2state.h"
/* @modular CODE2 */
#include "codes.h"
#include "keys.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spell.h"
#include "c2view.h"
#include "c2world.h"
#include "chars.h"
#include "spells.h"
/* @fragment CODE2:m186c4:5 */

/* Data of these modules: message formats, missile dice (count, sides, add, multiply by level), spell animations, turning table, spell item numbers. */
P32T(char) g_effect_possessive_fmt = P32_INIT("%s's ");
P32T(char) g_effect_wears_off = P32_INIT(" wears off.");
P32T(char) g_missile_unload_error = P32_INIT("error unloading spell.");
P32T(char) g_cast_where_prompt = P32_INIT("where do you wish to cast the spell?");
P32T(char) g_cast_no_monsters = P32_INIT("no visible creatures upon which to cast this spell.");
P32T(char) g_cast_pick_monster = P32_INIT("upon which creature is the spell to be cast? (esc aborts)");
P32T(char) g_member_resurrected = P32_INIT("%s is resurrected.");
P32T(char) g_member_not_resurrectable = P32_INIT("%s cannot be resurrected.");
P32T(char) g_no_resurrect_elf = P32_INIT("you cannot resurrect an elf.");
P32T(char) g_cast_pick_member = P32_INIT("cast spell on which character?");
P32T(char) g_member_still_alive = P32_INIT("%s is still alive.");
struct missile_dice g_missile_dice[MISSILE_TYPES] = { { 1, 6, 0, 1 }, { 1, 6, 0, 1 }, { 2, 4, 0, 0 }, { 1, 4, 1, 1 }, { 4, 6, 0, 0 }, { 1, 4, 0, 1 }, { 1, 4, 0, 1 }, { 1, 4, 0, 1 }, { 1, 2, 0, 0 } };
struct spell_fx_anim g_spell_fx_anims[6] = {
    0x42, 0x138, 4, 0xf, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 1, 5, 0, 0, 0, 0, 0,
    0x43, 0x138, 4, 0x11, 0, 1, 2, 3, 2, 4, 2, 3, 2, 4, 2, 3, 2, 4, 2, 1, 0, 0, 0, 0,
    0x44, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x45, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x46, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x47, 0x114, 4, 8, 0, 1, 2, 3, 4, 5, 6, 7
};
signed char g_turn_undead_table[24] = {
    0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x14, 0x13, 0x10, 0xd, 10, 7, 4, 0,
    0, -1, -1, -2, -2, -2, -2, -2
};
short g_spell_item_ids[9] = { 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86 };
