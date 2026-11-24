/* @fragment CODE2:m186c4:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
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
char *g_effect_possessive_fmt = "%s's ";
char *g_effect_wears_off = " wears off.";
char *g_missile_unload_error = "error unloading spell.";
char *g_cast_where_prompt = "where do you wish to cast the spell?";
char *g_cast_no_monsters = "no visible creatures upon which to cast this spell.";
char *g_cast_pick_monster = "upon which creature is the spell to be cast? (esc aborts)";
char *g_member_resurrected = "%s is resurrected.";
char *g_member_not_resurrectable = "%s cannot be resurrected.";
char *g_no_resurrect_elf = "you cannot resurrect an elf.";
char *g_cast_pick_member = "cast spell on which character?";
char *g_member_still_alive = "%s is still alive.";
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
