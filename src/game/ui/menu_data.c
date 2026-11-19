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
#include "c2pf.h"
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
extern unsigned char g_mage_slots[], g_spell_slots[]; extern int g_mage_spells_per_level[]; 
extern unsigned char g_paladin_slots[], g_cleric_slots[], g_spell_slots[]; extern int g_mage_spells_per_level[]; 
#pragma pack(1)
#pragma pack()
 extern unsigned char g_cleric_slots[]; extern int g_priest_spells_per_level[8];
#pragma pack()
 extern unsigned char g_paladin_slots[]; extern int g_priest_spells_per_level[];
extern void text_draw_centred(int, int, int, char *, int), gfx_page_show(int), gfx_page_show_with_item(int, short, unsigned char);
extern int mouse_poll_buttons(void), pf_key_peek(void); extern int g_draw_page; extern short g_held_item; extern unsigned char g_held_item_flag;
#include "world.h"
extern int g_party_x, g_party_y;
extern unsigned short g_level_map;
#include "world.h"
int abs(int);
#pragma intrinsic(abs)
extern int g_rest_enclosed, g_level; extern int g_party_x, g_party_y;  extern unsigned short g_level_map; 
extern unsigned short g_level_map;
extern int g_party_x, g_party_y;
#pragma pack(1)
#pragma pack()
#pragma pack()
   extern unsigned char g_portrait_dirty;
#include <stdio.h>
#include <string.h>
#include "records.h"
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty)
extern void res_string_get(char *, int);
extern char g_text_buf[];
extern int g_time_of_day, g_spellpanel_member;
extern unsigned char g_spellpanel_open;
#undef g_portrait_dirty
#include "chars.h"
struct LBOX { int x, y; };
struct LSP { signed char id, cnt; };
extern void text_draw_centred(int, int, int, char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_clipped(int, int, char *, int, int), res_string_get(char *, int), gfx_remap_sprite(int, unsigned char *, unsigned char *);
extern void gfx_page_show_with_item(int, short, unsigned char); extern char *str_int_to_dec(int);
#pragma aux gfx_remap_sprite modify [eax ebx ecx edx esi edi];
extern struct LSP *g_spellbook_rows[6];
extern struct LBOX g_spellbook_list_pos[];
extern int g_priest_spells_per_level[1][8], g_draw_page; extern char *g_res_base_hud; /* STANDIN: one char * declaration for the whole module (options_drag_palette needs a pointer-typed memory node); the int uses cast it; exists only to reproduce the original code generation */
extern unsigned char g_palette[], g_cursor_shapes[];
extern char g_text_buf[], *g_spell_level_fmt, *g_spell_max_fmt, *g_done; extern short g_held_item;
extern void gfx_remap_sprite(int, unsigned char *, unsigned char *);
extern unsigned char g_palette[], g_cursor_shapes[];
struct LBOX2 { int x, y; }; /* STANDIN: second spelling of struct LBOX, exists only to reproduce the original code generation */
struct LSP2 { signed char id, cnt; }; /* STANDIN: second spelling of struct LSP (id = spell index in the book, cnt = memorised count), exists only to reproduce the original code generation */
#define g_spellbook_list_pos ((struct LBOX2 *)g_spellbook_list_pos) /* STANDIN: retypes the list positions; exists only to reproduce the original code generation */
#define g_spellbook_rows ((struct LSP2 **)g_spellbook_rows) /* STANDIN: retypes the column tables; exists only to reproduce the original code generation */
#define g_priest_spells_per_level ((int (*)[8])g_priest_spells_per_level) /* STANDIN: retypes the spell counts as a 2-D array; exists only to reproduce the original code generation */
#undef g_spellbook_list_pos
#undef g_spellbook_rows
#undef g_priest_spells_per_level
extern void gfx_page_show(int), gfx_set_palette(void *);
extern unsigned char g_spellbook_palette_bright, g_palette[]; extern int g_draw_page;
#define gfx_page_show_with_item ((void (*)(int, int, int))gfx_page_show_with_item) /* STANDIN: retypes gfx_page_show_with_item; exists only to reproduce the original code generation */
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette) /* STANDIN: retypes gfx_set_palette; exists only to reproduce the original code generation */
extern unsigned char g_spellbook_palette_bright, g_palette[], g_held_item_flag; extern short g_held_item; extern int g_draw_page;
#undef gfx_page_show_with_item
#undef gfx_set_palette
#define g_spellbook_rows ((void **)g_spellbook_rows) /* STANDIN: retypes the column tables; exists only to reproduce the original code generation */
extern void *mem_alloc(int); extern void mem_free(void *);
 extern short g_mouse, g_mouse_col;
#undef g_spellbook_rows
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];
#include "chars.h"
#define g_spellbook_rows ((void **)g_spellbook_rows) /* STANDIN: retypes the column tables; exists only to reproduce the original code generation */
extern void *mem_alloc(int); extern void mem_free(void *);
 extern short g_mouse, g_mouse_col;
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];
extern unsigned char g_paladin_slots[], g_cleric_slots[], g_spell_slots[]; extern char *g_res_base_hud;
extern void *mem_alloc(int); extern void mem_free(void *);
 extern short g_mouse, g_mouse_col;
extern int party_wears_ring(int, int); extern unsigned char g_mage_slots[], g_spell_slots_l3;
#undef g_spellbook_rows
extern void pf_file_delete(char *); extern int pf_file_create(char *); extern void pf_file_close(int); extern int pf_file_open_rw(char *);
extern char *g_game_opt_name, *g_options_save_failed; extern unsigned char g_opt_double_click_speed;
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void pf_file_close(int), gfx_set_palette(void *), snd_sfx_set_enabled(unsigned char), snd_music_set_enabled(int);
extern char *g_game_opt_name; extern unsigned char g_opt_double_click_speed, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_palette[]; extern int g_palette_set; extern char *g_cfg;
extern void text_draw_at(int, int, char *, int);
extern int g_draw_page; extern unsigned char g_opt_double_click_speed, g_opt_floors, g_opt_ceiling, g_opt_sky, g_opt_sprite_dither, g_opt_distancing, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_opt_step_movement;
extern char *g_option_labels[]; extern char *g_res_base_hud;
#include "world.h"
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette) /* STANDIN: retypes gfx_set_palette; exists only to reproduce the original code generation */
#define gfx_draw_res ((void (*)(int, int, int, char *, int))gfx_draw_res) /* STANDIN: retypes gfx_draw_res; exists only to reproduce the original code generation */
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];
extern int mouse_poll_buttons(void); extern void pf_video_blit(int, int, int, void *), gfx_page_copy_region(int, int, int, int, int);
extern short g_mouse_col; extern unsigned char g_opt_double_click_speed;
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];
extern unsigned char g_opt_palette_intensity, g_palette[]; extern int g_palette_set; extern char *g_cfg;
#undef gfx_set_palette
#undef gfx_draw_res
#include "world.h"
#define pf_video_blit ((void (*)(int, int, int, int))pf_video_blit) /* STANDIN: retypes pf_video_blit; exists only to reproduce the original code generation */
extern int mouse_poll_buttons(void); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_page_copy_region(int, int, int, int, int);
extern short g_mouse_col; extern unsigned char g_opt_distancing, g_view_fog_limit; extern int g_draw_page; extern char *g_res_base_hud;
#undef pf_video_blit
#include "world.h"
extern void interact_toggle_step_mode(void), gfx_page_show(int), gfx_page_show_back(void);
extern short g_mouse, g_mouse_col, g_mouse_buttons;
extern int g_draw_page; extern void *g_ui_saved_strips[10];
#include <string.h>
#define g_spellpanel_member ((int *)&g_spellpanel_member) /* STANDIN: views the spell panel members as an int array; exists only to reproduce the original code generation */
#pragma pack(1)
#pragma pack()
extern char g_dir_work[], g_quest_flags[], g_save_slot_names[], g_missiles[], g_npc_member_templates[];
extern int g_level, g_party_x, g_party_y, g_time_of_day;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, g_held_item; extern unsigned char g_held_item_flag, g_item_charges[], g_open_container[]; extern struct container_type g_container_types[];
extern int pf_file_create(char *), pf_file_open_rw(char *); extern void pf_file_delete(char *), pf_file_close(int); extern unsigned pf_ticks(void);
#undef g_spellpanel_member
#pragma pack()
#include "records.h"
extern unsigned char g_spellpanel_open, g_portrait_dirty, g_portrait_dirty_1;
extern char g_dir_work[], g_quest_flags[], g_missiles[], g_npc_member_templates[];
extern unsigned char g_item_charges[], g_open_container[]; extern int g_spellpanel_member;
extern int g_party_x, g_party_y, g_time_of_day, g_member_sheet_mode, g_level, g_pending_story_event;
extern short g_detect_magic_count;
extern int pf_file_open_read(char *); extern long pf_file_seek(long, int, int);
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define pf_file_read ((void (*)(char *, int, int))pf_file_read) /* STANDIN: retypes pf_file_read; exists only to reproduce the original code generation */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int pf_file_open_read(char *); extern void pf_file_close(int), gfx_draw_res(int, int, int, int, int), text_draw_at(int, int, char *, int);
extern char g_save_slot_names[], g_save_dir_template[];
#undef g_ui_saved_strips
#undef pf_file_read
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#undef g_ui_saved_strips
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern int g_draw_page; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10]; extern char *g_res_base_hud;
#include <string.h>
#include <string.h>
#include <dos.h>
#define pf_file_read ((void (*)(void *, int, int))pf_file_read) /* STANDIN: retypes pf_file_read; exists only to reproduce the original code generation */
extern int pf_file_size(char *), pf_file_open_read(char *), pf_file_create(char *), pf_file_open_rw(char *);
extern void *mem_alloc(int); extern void pf_file_close(int), pf_file_delete(char *), mem_free(void *);
#undef pf_file_read
#include <string.h>
#include <ctype.h>
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define pf_video_blit ((void (*)(int, int, int, int))pf_video_blit) /* STANDIN: retypes pf_video_blit; exists only to reproduce the original code generation */
extern char g_save_name_edit[80]; extern int g_draw_page;
extern void text_draw_at(int, int, char *, int);
#undef g_ui_saved_strips
#undef pf_video_blit
extern unsigned char g_level_save_inhibit; extern int g_level; extern char g_save_dir_template[], g_dir_work[];
#include <direct.h>
#include <string.h>
extern unsigned char g_spellpanel_open, g_spellpanel_open_1; extern int pf_file_open_read(char *); extern char g_save_path[160], g_save_dir_template[], g_dir_work[], *g_quick_restore_failed, *g_dos_dir_error, *g_restore_no_space;
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
extern int g_draw_page; extern short g_mouse, g_mouse_col, g_mouse_buttons; extern char g_save_slot_names[], g_save_dir_template[], g_dir_work[], *g_dos_dir_error; extern char *g_res_base_hud;
#undef g_ui_saved_strips
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
extern int g_draw_page; extern short g_mouse, g_mouse_col, g_mouse_buttons; extern char g_save_dir_template[], g_dir_work[], *g_dos_dir_error, *g_restore_no_space; extern char *g_res_base_hud;
#undef g_ui_saved_strips
#define gfx_set_draw_page ((void (*)(int))gfx_set_draw_page) /* STANDIN: retypes gfx_set_draw_page; exists only to reproduce the original code generation */
extern void text_draw_centred(int, int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
 extern char *g_res_base_hud;
extern short g_mouse, g_mouse_col;
#undef gfx_set_draw_page
extern void gfx_page_show_back(void); extern void ui_draw_stone_frame(int, int, int, int, int);
extern void gfx_draw_text_wrapped(int, int, int, int, int, int, int); extern void gfx_page_show(int);
extern void text_draw_centred(int, int, int, char *, int);
extern short g_mouse, g_mouse_col, g_menu_request, g_pause_requested; extern unsigned char g_level_save_inhibit, g_ui_screen, g_frame_recapture;
extern char *g_menu_entries[], *g_restore_failed, *g_save_no_space, *g_quit_prompt;  extern char *g_res_base_hud;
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
int g_priest_spells_per_level[1][8] = { 7, 6, 5, 4, 4, 2 };
int g_mage_spells_per_level[8] = { 7, 6, 10, 4, 2, 6 };
unsigned char g_spellbook_palette_bright = 0;
char g_save_slot_names[551] = "QUICKSAVE";
int g_rest_enclosed = 0;
char g_save_dir_template[16] = "SAVE??\\SAVE.DAT";
