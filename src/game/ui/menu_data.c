/* @fragment CODE2:m13a78:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
char g_fcb_wildcard[48];
struct LSP *g_spellbook_rows[6];
void *g_ui_saved_strips[10];
unsigned char g_ui_colour_map[256];
char g_save_path[160];
char g_copy_dir_mask[160];
char g_copy_src_path[160];
char g_copy_dst_path[160];
char g_save_name_edit[80];
/* BSS end */
/* @modular CODE2 */
#include "codes.h"
#include "c2amap.h"
#include "c2clock.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2inv.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2save.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2text.h"
#include "c2view.h"
#include "c2world.h"
#include "keys.h"
#include "spells.h"
#include "chars.h"
/* @fragment CODE2:m13a78:11 */

/* Initialised data of the module: message and prompt strings, option labels, the game menu entries, the spell slot
   tables and the buffers used by the spell screens.  The slot tables (g_mage_slots, g_cleric_slots,
   g_paladin_slots) have 20 rows (class level 1..20) of 8 bytes (spells per spell level 1..8); g_priest_bonus_by_wis
   has one row of 8 per wisdom score. */
char *g_rest_learned_fmt = "%s LEARNED ";
char *g_rest_hours_fmt = "RESTED %d HOURS %d MINUTES";
char *g_rest_minutes_fmt = "RESTED %d MINUTES";
char *g_spell_level_fmt = "LEVEL %d";
char *g_spell_max_fmt = "(%d MAX)";
char *g_rest_too_many_monsters = "You cannot rest here...too many monsters about";
char *g_dos_dir_error = "Problem with dos directory functions.";
char *g_quick_save_failed = "Could not quick save";
char *g_quick_save_no_space = "Game not quick saved ... check to make sure you have enough disk space.";
char *g_quick_restore_failed = "Could not quick restore";
char *g_restore_no_space = "Could not restore...not enough disk space.";
char *g_restore_failed = "Could not restore game.";
char *g_save_no_space = "Game not saved ... check to make sure you have enough disk space.";
char *g_quit_prompt = "do you wish to quit?";
char *g_rest_heal_prompt = "Do you want spell casters to heal the party?";
char *g_rest_poisoned_prompt = "party members are poisoned...continue resting?";
char *g_rest_diseased_prompt = "party members are diseased...continue resting?";
char *g_options_save_failed = "cannot save game options";
char *g_done = "done";
char *g_min = "MIN";
char *g_max = "MAX";
char *g_save_slot_empty = "EMPTY";
char *g_menu_entries[8] = { "rest", "pray", "memorize", "automap", "load", "save", "quit", "options" };
char *g_option_labels[10] = {
    "Double Click Speed", "Floors", "Ceiling", "Sky", "Sprite Dithering", "Distancing", "Sound", "Music", "Palette Intensity", "Step Movement"
};
char *g_game_opt_name = "GAME.OPT";
unsigned char g_pad_0005613c[3] = { 0, 0, 0 };   /* unnamed data */
unsigned char g_mage_max_level_by_int[20] = { 0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9 };
unsigned char g_mage_max_spells_by_int[13] = { 9, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7 };   /* only other modules name it: bytes */
unsigned char g_priest_bonus_by_wis[168] = {
    9, 9, 0xb, 0xb, 0xe, 0x12, 0x12, 0x12, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
    2, 0, 0, 0, 0, 0, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0,
    2, 2, 0, 0, 0, 0, 0, 0, 2, 2, 1, 0, 0, 0, 0, 0,
    2, 2, 1, 1, 0, 0, 0, 0, 3, 2, 1, 2, 0, 0, 0, 0,
    3, 3, 1, 3
};
unsigned char g_spell_slots[2] = { 0 };
unsigned char g_spell_slots_l3 = 0;
unsigned char g_spell_slots_tail[5] = { 0, 0, 0, 0, 0 };   /* unnamed data */
unsigned char g_mage_slots[160] = {
    1, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
    2, 1, 0, 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 0,
    4, 2, 1, 0, 0, 0, 0, 0, 4, 2, 2, 0, 0, 0, 0, 0,
    4, 3, 2, 1, 0, 0, 0, 0, 4, 3, 3, 2, 0, 0, 0, 0,
    4, 3, 3, 2, 1, 0, 0, 0, 4, 4, 3, 2, 2, 0, 0, 0,
    4, 4, 4, 3, 3, 0, 0, 0, 4, 4, 4, 4, 4, 1, 0, 0,
    5, 5, 5, 4, 4, 2, 0, 0, 5, 5, 5, 4, 4, 2, 1, 0,
    5, 5, 5, 5, 5, 2, 1, 0, 5, 5, 5, 5, 5, 3, 2, 1,
    5, 5, 5, 5, 5, 3, 3, 2, 5, 5, 5, 5, 5, 3, 3, 2,
    5, 5, 5, 5, 5, 3, 3, 3, 5, 5, 5, 5, 5, 4, 3, 3
};
unsigned char g_cleric_slots[160] = {
    1, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
    2, 1, 0, 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 0,
    3, 3, 1, 0, 0, 0, 0, 0, 3, 3, 2, 0, 0, 0, 0, 0,
    3, 3, 2, 1, 0, 0, 0, 0, 3, 3, 3, 2, 0, 0, 0, 0,
    4, 4, 3, 2, 1, 0, 0, 0, 4, 4, 3, 3, 2, 0, 0, 0,
    5, 4, 4, 3, 2, 1, 0, 0, 6, 5, 5, 3, 2, 2, 0, 0,
    6, 6, 6, 4, 2, 2, 0, 0, 6, 6, 6, 5, 3, 2, 1, 0,
    6, 6, 6, 6, 4, 2, 1, 0, 7, 7, 7, 6, 4, 3, 1, 0,
    7, 7, 7, 7, 5, 3, 2, 0, 8, 8, 8, 8, 6, 4, 2, 0,
    9, 9, 8, 8, 6, 4, 2, 0, 9, 9, 9, 8, 7, 5, 2
};
unsigned char g_paladin_slots[160] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
    2, 1, 0, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0,
    2, 2, 1, 0, 0, 0, 0, 0, 3, 2, 1, 0, 0, 0, 0, 0,
    3, 2, 1, 1, 0, 0, 0, 0, 3, 3, 2, 1, 0, 0, 0, 0,
    3, 3, 3, 1, 0, 0, 0, 0, 3, 3, 3, 2, 0, 0, 0, 0,
    3, 3, 3, 3, 0, 0, 0, 0, 3, 3, 3, 3
};
struct LBOX g_spellbook_list_pos[6] = { 0xf, 8, 0xf, 0x6e, 0xf, 0xd4, 0xe1, 8, 0xe1, 0x6e, 0xe1, 0xd4 };
int g_priest_spells_per_level[8] = { 7, 6, 5, 4, 4, 2 };
int g_mage_spells_per_level[8] = { 7, 6, 10, 4, 2, 6 };
unsigned char g_spellbook_palette_bright = 0;
char g_save_slot_names[551] = "QUICKSAVE";
int g_rest_enclosed = 0;
char g_save_dir_template[16] = "SAVE??\\SAVE.DAT";
