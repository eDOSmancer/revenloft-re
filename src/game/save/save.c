/* @modular CODE2 */
#include "farproc.h"
extern void clock_ticks_set(int);     /* the engine clock: src/engine/core/engclock.c */
extern char g_fcb_wildcard[48];
extern void *g_ui_saved_strips[10];
extern char g_save_path[160];
extern char g_copy_dir_mask[160];
extern char g_copy_src_path[160];
extern char g_copy_dst_path[160];
extern char g_save_name_edit[80];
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
#define SAVE_NAME_SIZE      0x32       /* bytes of a save slot name; first block of SAVE.DAT */
#define SAVE_NAME_MAX_CHARS 0x31       /* longest name the editor accepts */
#define CONTAINER_TYPE_COUNT 0x3e      /* container types saved in SAVE.DAT */
#include "chars.h"
extern unsigned char g_mage_slots[], g_spell_slots[]; extern int g_mage_spells_per_level[]; 
extern unsigned char g_paladin_slots[], g_cleric_slots[], g_spell_slots[]; extern int g_mage_spells_per_level[]; 
#define PARTY_MEMBERS ((struct party_member *)&g_party)
#pragma pack(1)
#pragma pack()
 extern unsigned char g_cleric_slots[]; extern int g_priest_spells_per_level[8];
#undef PARTY_MEMBERS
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
#define PARTY_MEMBERS ((struct party_member *)&g_party)
#pragma pack(1)
#pragma pack()
#undef PARTY_MEMBERS
#pragma pack()
   extern unsigned char g_portrait_dirty;
#include <stdio.h>
#include <string.h>
#include "records.h"
#define PARTY_MEMBERS ((struct party_member *)&g_party)
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty)
int rng_next(void);
extern int pf_key_get(void);
extern void hud_msg_post(char *);
extern void res_string_get(char *, int);
extern char g_text_buf[];
extern int g_time_of_day, g_spellpanel_member;
extern unsigned char g_spellpanel_open;
#undef PARTY_MEMBERS
#undef g_portrait_dirty
#include "chars.h"
extern void *memset(void *, int, unsigned);
extern void text_draw_centred(int, int, int, char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_clipped(int, int, char *, int, int), res_string_get(char *, int), gfx_remap_sprite(int, unsigned char *, unsigned char *);
extern void gfx_page_show_with_item(int, short, unsigned char); extern char *str_int_to_dec(int);
#pragma aux gfx_remap_sprite modify [eax ebx ecx edx esi edi];
extern int g_priest_spells_per_level[1][8], g_draw_page; extern char *g_res_base_hud; /* STANDIN: one char * declaration for the whole module (options_drag_palette needs a pointer-typed memory node); the int uses cast it; exists only to reproduce the original code generation */
extern unsigned char g_palette[], g_cursor_shapes[];
extern char g_text_buf[], *g_spell_level_fmt, *g_spell_max_fmt, *g_done; extern short g_held_item;
void *memset(void *, int, unsigned);
extern void gfx_remap_sprite(int, unsigned char *, unsigned char *);
extern unsigned char g_palette[], g_cursor_shapes[];
#define g_priest_spells_per_level ((int (*)[8])g_priest_spells_per_level) /* STANDIN: retypes the spell counts as a 2-D array; exists only to reproduce the original code generation */
#undef g_priest_spells_per_level
extern void gfx_page_show(int), gfx_set_palette(void *);
extern unsigned char g_spellbook_palette_bright, g_palette[]; extern int g_draw_page;
#define gfx_page_show_with_item ((void (*)(int, int, int))gfx_page_show_with_item) /* STANDIN: retypes gfx_page_show_with_item; exists only to reproduce the original code generation */
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette) /* STANDIN: retypes gfx_set_palette; exists only to reproduce the original code generation */
extern unsigned char g_spellbook_palette_bright, g_palette[], g_held_item_flag; extern short g_held_item; extern int g_draw_page;
#undef gfx_page_show_with_item
#undef gfx_set_palette
extern void *mem_alloc(int); extern void mem_free(void *);
 extern short g_mouse, g_mouse_col;
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];
#include "chars.h"
extern void *mem_alloc(int); extern void mem_free(void *);
 extern short g_mouse, g_mouse_col;
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];
extern unsigned char g_paladin_slots[], g_cleric_slots[], g_spell_slots[]; extern char *g_res_base_hud;
extern void *mem_alloc(int); extern void mem_free(void *);
 extern short g_mouse, g_mouse_col;
extern int party_wears_ring(int, int); extern unsigned char g_mage_slots[], g_spell_slots_l3;
extern void pf_file_delete(char *); extern int pf_file_create(char *); extern void pf_file_close(int); extern int pf_file_open_rw(char *);
extern void ui_msgbox(char *, int); extern void pf_file_write(void *, unsigned, int);
extern char *g_game_opt_name, *g_options_save_failed; extern unsigned char g_opt_double_click_speed;
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void pf_file_close(int), gfx_set_palette(void *), snd_sfx_set_enabled(unsigned char), snd_music_set_enabled(int);
extern char *g_game_opt_name; extern unsigned char g_opt_double_click_speed, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_palette[]; extern int g_palette_set; extern char *g_cfg;
extern void text_draw_at(int, int, char *, int);
extern int g_draw_page; extern unsigned char g_opt_double_click_speed, g_opt_floors, g_opt_ceiling, g_opt_sky, g_opt_sprite_dither, g_opt_distancing, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_opt_step_movement;
extern char *g_option_labels[]; extern char *g_res_base_hud;
#include "world.h"
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette) /* STANDIN: retypes gfx_set_palette; exists only to reproduce the original code generation */
#define gfx_draw_res ((void (*)(int, int, int, char *, int))gfx_draw_res) /* STANDIN: retypes gfx_draw_res; exists only to reproduce the original code generation */
int rng_next(void);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];
extern int mouse_poll_buttons(void); extern void pf_video_blit(int, int, int, void *), gfx_page_copy_region(int, int, int, int, int);
extern short g_mouse_col; extern unsigned char g_opt_double_click_speed;
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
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
extern void res_sprite_free(void *);
extern short g_mouse, g_mouse_col, g_mouse_buttons;
extern int g_draw_page; extern void *g_ui_saved_strips[10];
/* SAVE.DAT through struct save_image (phase 3 step 3.5): the file format is res/save_fmt.c; here the game state is
   copied into the image (save_write; save_read first, so that what a short read leaves is the game's present value,
   as when the original read into the objects themselves) and back (save_read, block by block). */
#include "save_fmt.h"
extern char g_quest_flags[], g_missiles[], g_npc_member_templates[];
extern int g_level, g_party_x, g_party_y, g_time_of_day, g_spellpanel_member;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, g_held_item;
extern unsigned char g_held_item_flag, g_item_charges[], g_open_container[];
extern struct container_type g_container_types[];
static void save_image_collect(struct save_image *img)
{
    int t, i, n;
    memcpy(img->name, g_save_path, SAVE_NAME_BYTES);
    memcpy(img->quest_flags, g_quest_flags, SAVE_QUEST_BYTES);
    img->level = g_level; img->party_x = g_party_x; img->party_y = g_party_y; img->facing = g_party_facing;
    img->detect_undead = g_detect_undead_count; img->detect_enemies = g_detect_enemies_count;
    img->see_illusions = g_see_illusions_count; img->detect_magic = g_detect_magic_count;
    img->time_of_day = g_time_of_day; img->held_item = g_held_item; img->held_flag = g_held_item_flag;
    memcpy(img->party, &g_party, sizeof img->party);
    img->missile_count = g_missile_count;
    memcpy(img->missiles, g_missiles, sizeof img->missiles);      /* the whole table: a read over it starts from it */
    img->spellpanel_member[0] = (&g_spellpanel_member)[0]; img->spellpanel_member[1] = (&g_spellpanel_member)[1];    /* NOTE: the member of the second panel is the object after the first one */
    img->game_clock = g_game_clock;
    for (t = n = 0; t < SAVE_CONTAINER_TYPES; t++) {
        img->container_capacity[t] = g_container_types[t].capacity;
        for (i = 0; i < g_container_types[t].capacity; i++) img->container_slots[n + i] = g_container_types[t].slots ? g_container_types[t].slots[i] : 0;
        n += g_container_types[t].capacity;
        img->container_mask[t] = g_container_types[t].id_mask;
        img->container_listed[t] = g_container_types[t].slots != 0;
    }
    img->ambient_level = g_ambient_level; img->light_boost = g_light_boost;
    memcpy(img->item_charges, g_item_charges, SAVE_CHARGES_BYTES);    /* NOTE (original behaviour): 15 bytes of the 14-byte table: the 15th is the first byte of the object after it */
    memcpy(img->npc_templates, g_npc_member_templates, sizeof img->npc_templates);
    memcpy(img->open_container, g_open_container, SAVE_OPEN_BYTES);
    img->charges_buffer = img->template_buffer = 0;
}
/* @fragment CODE2:m13a78:9 */

/* Writes the game state to SAVE.DAT in the work directory (replacing the file).  slot is the save slot whose name
   is stored first (-1 = the name TEMP; slot 0 is the quick save, slots 1-10 the save screen): the first
   SAVE_NAME_SIZE bytes of g_save_path after the name was copied there (NOTE (original behaviour): behind the name's
   terminator they are what the path buffer held before).  The state goes into the image (save_image_collect) and
   from there into the file (save_fmt_write; the blocks: res/save_fmt.c, docs/REFACTOR.md A.1); the raw tick count
   is taken between the effect counters and the time of day, where the original took it, and the blocks behind it
   are taken from the state after it.  Returns 1 when the file
   cannot be created or a write comes up short (nothing after it is written), else 0. */
#include <string.h>
#pragma pack(1)
/* local G: struct container_type */
#pragma pack()
extern char g_dir_work[], g_quest_flags[], g_save_slot_names[], g_missiles[], g_npc_member_templates[];
extern int g_level, g_party_x, g_party_y, g_time_of_day;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, g_held_item; extern unsigned char g_held_item_flag, g_item_charges[], g_open_container[]; extern struct container_type g_container_types[];
extern int pf_file_create(char *), pf_file_open_rw(char *); extern void pf_file_delete(char *), pf_file_close(int); extern unsigned clock_ticks(void);
int save_write(int slot)
{
    int file;
    strcpy(g_save_path, g_dir_work);
    strcat(g_save_path, "\\");
    strcat(g_save_path, "SAVE.DAT");
    pf_file_delete(g_save_path);
    pf_file_close(pf_file_create(g_save_path));
    file = pf_file_open_rw(g_save_path);
    if (file == -1) return 1;
    if (slot == -1) strcpy(g_save_path, "TEMP");
    else strcpy(g_save_path, g_save_slot_names + slot * SAVE_NAME_SIZE);
    save_image_collect(&save_fmt_image);
    if (save_fmt_write(file, &save_fmt_image, SAVE_NAME, SAVE_TICKS) == 0) {
        save_fmt_image.ticks = clock_ticks();
        save_image_collect(&save_fmt_image);    /* again: the tick advances the game clock (the clock hook), which the
                                                   original wrote after the tick */
        if (save_fmt_write(file, &save_fmt_image, SAVE_TICKS, SAVE_END) == 0) {
            pf_file_close(file);
            return 0;
        }
    }
    pf_file_close(file);
    return 1;
}

#pragma pack()
/* Recomputes g_view_spin after a game is loaded: 1 when the party stands on a cell object of kind 6 whose flag
   word has bit 2 set and whose byte at +6 is non-zero (the meaning of this object kind is not established; it
   sets the view spin flag), else 0. */
extern unsigned char *level_find_cell_object(int, int);
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view of the party column (high half of the x position), exists only to reproduce the original code generation */
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view of the party row (high half of the y position), exists only to reproduce the original code generation */

void save_update_fixture_flag(void)
{
    unsigned char *object = level_find_cell_object(g_party_col, g_party_row);
    g_view_spin = 0;
    if (object && object[0] == 6 && (*(int *)(object + 1) & 4) && object[6]) g_view_spin = 1;
}

/* Loads the game from SAVE.DAT of the work directory (the inverse of save_write, skipping the slot name): quest flags, level number, party position and facing (step-movement mode centres the party in its
   cell), spell effect counters, clock and tick count, the held item, the party members (class bits for
   paladin / mage / priest casters are recomputed), the missile records, the spell panel members, the game
   clock, the container contents, ambient light and boost, item charges, NPC templates and the open
   container (the item charges are read through g_save_path as scratch buffer).  Then marks all portraits for redraw, clears the member sheet modes, re-enters the level
   (g_level is set to -1 just before) and resets the pending story event.
   The blocks are read into the image over the game's present values (save_image_collect: a short read leaves them, as
   when the original read into the objects) and copied back group by group, each before the call that followed it in
   the original (view_set_facing, clock_ticks_set, cursor_set_held_item, clock_set, mem_alloc of the template buffer).
   The last three blocks count only when complete; the item charges are read through g_save_path, the templates and
   the open container through the allocated block, as the original did.
   Returns 1 when the file cannot be opened, else 0. */
#include "records.h"
#define PARTY_MEMBERS ((struct party_member *)&g_party)
extern unsigned char g_spellpanel_open, g_portrait_dirty, g_portrait_dirty_1;
extern char g_dir_work[], g_quest_flags[], g_missiles[], g_npc_member_templates[];
extern unsigned char g_item_charges[], g_open_container[]; extern int g_spellpanel_member;
extern int g_party_x, g_party_y, g_time_of_day, g_member_sheet_mode, g_level, g_pending_story_event;
extern short g_detect_magic_count;
extern int pf_file_open_read(char *); extern long pf_file_seek(long, int, int);

void *memmove(void *, const void *, unsigned);
int save_read(void)
{
    struct save_image *img = &save_fmt_image; int file, member, t, n, i; void *buffer;
    g_spellpanel_open = 0;
    g_spellpanel_open_1 = 0;
    strcpy(g_save_path, g_dir_work);
    strcat(g_save_path, "\\");
    strcat(g_save_path, "SAVE.DAT");
    file = pf_file_open_read(g_save_path);
    if (file == -1) return 1;
    save_image_collect(img);
    save_fmt_read(file, img, SAVE_NAME, SAVE_DETECT_UNDEAD);
    memcpy(g_quest_flags, img->quest_flags, SAVE_QUEST_BYTES);
    g_party_x = img->party_x;
    g_party_y = img->party_y;
    view_set_facing(img->facing);
    if (g_opt_step_movement) {
        *(unsigned short *)&g_party_x = 0x8000;
        *(unsigned short *)&g_party_y = 0x8000;
    }
    save_fmt_read(file, img, SAVE_DETECT_UNDEAD, SAVE_TIME_OF_DAY);
    g_detect_undead_count = img->detect_undead;
    g_detect_enemies_count = img->detect_enemies;
    g_see_illusions_count = img->see_illusions;
    g_detect_magic_count = img->detect_magic;
    clock_ticks_set(img->ticks);
    save_fmt_read(file, img, SAVE_TIME_OF_DAY, SAVE_PARTY);
    g_time_of_day = img->time_of_day;
    cursor_set_held_item(img->held_item, img->held_flag);
    save_fmt_read(file, img, SAVE_PARTY, SAVE_SPELLPANEL);
    memcpy(PARTY_MEMBERS, img->party, sizeof img->party);
    n = img->missile_count < 0 ? 0 : img->missile_count > SAVE_MISSILES_MAX ? SAVE_MISSILES_MAX : img->missile_count;
    memcpy(g_missiles, img->missiles, n * OBJECT_RECORD_SIZE);
    for (member = 0; member < PARTY_SIZE; member++) {
        if (PARTY_MEMBERS[member].status & MEMBER_GONE) continue;
        if (PARTY_MEMBERS[member].cls[0] == CLASS_PALADIN) PARTY_MEMBERS[member].caster |= CASTER_PALADIN;
        if (PARTY_MEMBERS[member].cls[0] == CLASS_MAGE || PARTY_MEMBERS[member].cls[1] == CLASS_MAGE || PARTY_MEMBERS[member].cls[2] == CLASS_MAGE) PARTY_MEMBERS[member].caster |= CASTER_MAGE;
        if (PARTY_MEMBERS[member].cls[0] == CLASS_CLERIC || PARTY_MEMBERS[member].cls[1] == CLASS_CLERIC || PARTY_MEMBERS[member].cls[2] == CLASS_CLERIC) PARTY_MEMBERS[member].caster |= CASTER_PRIEST;
    }
    save_fmt_read(file, img, SAVE_SPELLPANEL, SAVE_CONTAINERS);
    (&g_spellpanel_member)[0] = img->spellpanel_member[0];
    (&g_spellpanel_member)[1] = img->spellpanel_member[1];
    clock_set(img->game_clock);
    img->charges_buffer = (unsigned char *)g_save_path;
    save_fmt_read(file, img, SAVE_CONTAINERS, SAVE_TEMPLATES);
    for (t = n = 0; t < CONTAINER_TYPE_COUNT; t++) {
        if (img->container_listed[t]) for (i = 0; i < g_container_types[t].capacity; i++) g_container_types[t].slots[i] = img->container_slots[n + i];
        n += g_container_types[t].capacity;
        g_container_types[t].id_mask = img->container_mask[t];
    }
    if (img->got_charges == SAVE_CHARGES_BYTES) memmove(g_item_charges, img->item_charges, SAVE_CHARGES_BYTES);
    buffer = mem_alloc(MEMBER_SIZE);
    img->template_buffer = buffer;
    save_fmt_read(file, img, SAVE_TEMPLATES, SAVE_END);
    for (t = 0; t < SAVE_TEMPLATE_COUNT; t++) if (img->got_template[t] == MEMBER_SIZE) memmove(g_npc_member_templates + MEMBER_SIZE * t, &img->npc_templates[t], MEMBER_SIZE);
    if (img->got_open == SAVE_OPEN_BYTES) memmove(g_open_container, img->open_container, SAVE_OPEN_BYTES);
    mem_free(buffer);
    pf_file_close(file);
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    shade_set_ambient(img->ambient_level);
    shade_set_boost(img->light_boost);
    g_member_sheet_mode = 0;
    g_member_sheet_mode_1 = 0;
    g_member_sheet_mode_2 = 0;
    g_member_sheet_mode_3 = 0;
    g_level = -1;
    level_enter(img->level);
    g_pending_story_event = 9999;
    g_missile_count = img->missile_count;
    save_update_fixture_flag();
    return 0;
}
#undef PARTY_MEMBERS


#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define gfx_grab_sprite ((int (*)(int, int, int, int, int))gfx_grab_sprite) /* STANDIN: retypes gfx_grab_sprite; exists only to reproduce the original code generation */
#define pf_file_read ((void (*)(char *, int, int))pf_file_read) /* STANDIN: retypes pf_file_read; exists only to reproduce the original code generation */
/* Reads the name of each of the ten save slots (the first SAVE_NAME_SIZE bytes of SAVEnn\SAVE.DAT with nn = 01..10,
   or "EMPTY" when the file does not exist) into g_save_slot_names (entry nn; entry 0 is the quick save name), grabs
   the screen strip under each name (g_ui_saved_strips) and draws the ten slot buttons (every second frame of the
   button picture resource button_res) with the names. */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int pf_file_open_read(char *); extern void pf_file_close(int), gfx_draw_res(int, int, int, int, int), text_draw_at(int, int, char *, int);
extern char g_save_slot_names[], g_save_dir_template[];
void save_list_slots(int button_res)
{
    int save_number, slot, file;
    slot = 0;
    do {
        save_number = slot + 1;
        g_save_dir_template[4] = save_number / 10 + '0';
        g_save_dir_template[5] = save_number % 10 + '0';
        file = pf_file_open_read(g_save_dir_template);
        if (file == -1) {
            strcpy(g_save_slot_names + (slot + 1) * SAVE_NAME_SIZE, g_save_slot_empty);
        } else {
            pf_file_read(g_save_slot_names + (slot + 1) * SAVE_NAME_SIZE, SAVE_NAME_SIZE, file);
            pf_file_close(file);
        }
        g_ui_saved_strips[slot] = gfx_grab_sprite(slot * 0x25 + 0x1d, 0x64, 0xf, 0xd8, 0xff);
        gfx_draw_res(slot * 2, slot * 0x25 + 0x15, 0x14, button_res, 0);
        text_draw_at(slot * 0x25 + 0x1d, 0x64, g_save_slot_names + (slot + 1) * SAVE_NAME_SIZE, 1);
        slot++;
    } while (slot < 10);
}

#undef g_ui_saved_strips
#undef gfx_grab_sprite
#undef pf_file_read
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define res_sprite_free ((void (*)(int))res_sprite_free) /* STANDIN: retypes res_sprite_free; exists only to reproduce the original code generation */
/* Frees the ten saved screen strips of the slot list. */
 
void save_free_slot_images(void) { int k; for (k = 0; k < 10; k++) res_sprite_free(g_ui_saved_strips[k]); }

#undef g_ui_saved_strips
#undef res_sprite_free
#define gfx_grab_sprite ((void *(*)(int, int, int, int, int))gfx_grab_sprite) /* STANDIN: retypes gfx_grab_sprite; exists only to reproduce the original code generation */
/* Redraws the background of the save / load screens: a field of random stone tiles with a random stone border and
   corner pieces (the same look as the options screen), the ten slot buttons with their names (save_list_slots with
   button picture resource button_res) and shows the page.  As in options_draw_background, the loop variable named
   y runs over the 400 pixel width and x over the 320 pixel height. */
int rng_next(void);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);

extern int g_draw_page; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10]; extern char *g_res_base_hud;

void save_draw_slot_screen(int button_res)
{
    int x, y;
    gfx_set_draw_page(g_draw_page);
    for (y = 0; y < 400; y += 0x10)
        for (x = 0; x < 0x140; x += 8)
            gfx_draw_res((unsigned)rng_next() * 4 >> 15, y, x, (int)g_res_base_hud + 0x35, 0);
    for (x = 8; x < 0x138; x += 8) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 9, 0, x, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 5, 0x180, x, (int)g_res_base_hud + 0x35, 0);
    }
    for (y = 0x10; y < 0x180; y += 0x10) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xc, y, 0, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xe, y, 0x138, (int)g_res_base_hud + 0x35, 0);
    }
    gfx_draw_res(8, 0, 0, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0, 0x138, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0x180, 0, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0x180, 0x138, (int)g_res_base_hud + 0x35, 0);
    save_list_slots(button_res);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
}

#undef gfx_grab_sprite
/* Deletes all files of the current directory: builds the wildcard request "???????????" on drive 0 (= current) and
   hands it to pf_file_delete_fcb.  STANDIN: the request is built here, not in the platform, because its literal
   belongs to this object's constants (moving it shifts the data layout of the program). */
#include <string.h>
#include "pf_file.h"

void save_delete_dir_files(void)
{
    g_fcb_wildcard[0] = 0;
    strncpy(g_fcb_wildcard + 1, "???????????", 11);
    pf_file_delete_fcb(g_fcb_wildcard);
}

/* Copies every file of directory src into directory dst (the work directory <-> a save slot directory): each
   file is read completely into memory, the destination file is replaced and written.  Returns 1 when a file
   cannot be read or written, 0 when done or when the source directory is empty. */
#include <string.h>
#include <dos.h>
#define pf_file_read ((void (*)(void *, int, int))pf_file_read) /* STANDIN: retypes pf_file_read; exists only to reproduce the original code generation */
#define pf_file_write ((int (*)(void *, int, int))pf_file_write) /* STANDIN: retypes pf_file_write; exists only to reproduce the original code generation */

extern int pf_file_size(char *), pf_file_open_read(char *), pf_file_create(char *), pf_file_open_rw(char *);
extern void *mem_alloc(int); extern void pf_file_close(int), pf_file_delete(char *), mem_free(void *);
int save_copy_dir(char *src, char *dst)
{
    struct pf_find found; int size, file; void *buffer;
    strcpy(g_copy_dir_mask, src);
    strcat(g_copy_dir_mask, "\\*.*");
    if (!pf_find_open(g_copy_dir_mask, &found)) return 0;
    do {
        strcpy(g_copy_src_path, src);
        strcat(g_copy_src_path, "\\");
        strcat(g_copy_src_path, found.name);
        size = pf_file_size(g_copy_src_path);
        file = pf_file_open_read(g_copy_src_path);
        if (file == -1) return 1;
        buffer = mem_alloc(size);
        pf_file_read(buffer, size, file);
        pf_file_close(file);
        strcpy(g_copy_dst_path, dst);
        strcat(g_copy_dst_path, "\\");
        strcat(g_copy_dst_path, found.name);
        pf_file_delete(g_copy_dst_path);
        pf_file_close(pf_file_create(g_copy_dst_path));
        file = pf_file_open_rw(g_copy_dst_path);
        if (file == -1) {
            mem_free(buffer);
            return 1;
        }
        if (pf_file_write(buffer, size, file) != size) {
            mem_free(buffer);
            pf_file_close(file);
            return 1;
        }
        pf_file_close(file);
        mem_free(buffer);
    } while (pf_find_more(&found));
    return 0;
}

#undef pf_file_read
#undef pf_file_write
/* Line editor for the name of save slot `slot` (0-9), shown in the slot's name strip with a '|' cursor: starts from
   `text`; the first typed key (anything but Backspace, Enter, Escape) first clears the old name; letters, digits,
   spaces and punctuation append while the name is shorter than SAVE_NAME_MAX_CHARS and narrower than 210 pixels;
   Backspace deletes the last character.  Enter copies the edited name back into text and returns 1; Escape
   returns 0 and leaves text unchanged. */
#include <string.h>
#include <ctype.h>
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define pf_video_blit ((void (*)(int, int, int, int))pf_video_blit) /* STANDIN: retypes pf_video_blit; exists only to reproduce the original code generation */
#define pf_key_get ((int (*)(void))pf_key_get) /* STANDIN: retypes pf_key_get; exists only to reproduce the original code generation */
extern char g_save_name_edit[80]; extern int g_draw_page;
extern void text_draw_at(int, int, char *, int);
extern int text_width(char *, int);
int save_edit_slot_name(char *text, int slot)
{
    int key, strip_x, first_key, redraw;
    gfx_set_draw_page(g_draw_page);
    strcpy(g_save_name_edit, text);
    strip_x = slot * 0x25 + 0x1d;
    first_key = 1;
    redraw = first_key;
    key = 0;
    while (key != KEY_ENTER) {
        if (redraw) {
            pf_video_blit(0, strip_x, 0x64, g_ui_saved_strips[slot]);
            text_draw_at(strip_x, 0x64, g_save_name_edit, 1);
            text_draw_char(0x7c, 1);
            gfx_page_copy_region(g_draw_page, strip_x, 0x64, 0xa, 0xd8);
            redraw = 0;
        }
        key = pf_key_get();
        if (key == KEY_ESCAPE) return 0;
        if (key != KEY_ENTER) {
            if (key == KEY_BACKSPACE) {
                if (strlen(g_save_name_edit) > 0) {
                    redraw = 1;
                    g_save_name_edit[strlen(g_save_name_edit) - 1] = 0;
                }
            } else if (strlen(g_save_name_edit) < SAVE_NAME_MAX_CHARS && text_width(g_save_name_edit, 1) < 0xd2) {
                if (first_key) memset(g_save_name_edit, 0, 0x50);
                if (isalnum(key) || isspace(key) || ispunct(key)) {
                    redraw = 1;
                    g_save_name_edit[strlen(g_save_name_edit)] = key;
                }
            }
            first_key = 0;
        }
    }
    strcpy(text, g_save_name_edit);
    return 1;
}

#undef g_ui_saved_strips
#undef pf_video_blit
#undef pf_key_get
#define ui_msg_panel ((void (*)(char *))ui_msg_panel) /* STANDIN: retypes ui_msg_panel (callers pass pointers, the function takes an int); exists only to reproduce the original code generation */
/* Quick save (slot 0, directory SAVE00): saves the current level into the work directory, writes SAVE.DAT with
   save_write(0), then replaces the contents of SAVE00 by a copy of the work directory.  Posts a failure message
   when the directory or the copy fails, a "no space" panel when SAVE.DAT cannot be written.
   NOTE (original behaviour): on the two failure returns g_save_dir_template[6] keeps its terminating 0 (the
   template is not restored to SAVEnn\SAVE.DAT). */
extern void hud_msg_post(char *), sys_fatal(char *);
extern unsigned char g_level_save_inhibit; extern int g_level; extern char g_save_dir_template[], g_dir_work[];

void save_quick_save(void)
{
    g_level_save_inhibit = 0;
    level_save_work(g_level);
    g_level_save_inhibit = 1;
    if (save_write(0) == 0) {
        g_save_dir_template[4] = '0';
        g_save_dir_template[5] = '0';
        g_save_dir_template[6] = 0;
        pf_dir_make(g_save_dir_template);
        if (pf_dir_change(g_save_dir_template)) { hud_msg_post(g_quick_save_failed); return; }
        save_delete_dir_files();
        if (pf_dir_change("..")) sys_fatal(g_dos_dir_error);
        if (save_copy_dir(g_dir_work, g_save_dir_template) == 1) { hud_msg_post(g_quick_save_failed); return; }
        g_save_dir_template[6] = '\\';
    } else ui_msg_panel(g_quick_save_no_space);
}

#undef ui_msg_panel
/* Quick load: replaces the contents of the work directory by a copy of SAVE00 (reporting a failure message when
   SAVE00 or the work directory does not exist, and a fatal error when the copy runs out of space), then loads
   the game with save_read.
   NOTE (original behaviour): on the failure returns the template is left cut at SAVE00 (byte 6 stays 0). */
#include <direct.h>
#include <string.h>
extern unsigned char g_spellpanel_open, g_spellpanel_open_1; extern int pf_file_open_read(char *); extern char g_save_path[160], g_save_dir_template[], g_dir_work[], *g_quick_restore_failed, *g_dos_dir_error, *g_restore_no_space;
extern void hud_msg_post(char *), sys_fatal(char *); extern int save_read(void);
void save_quick_load(void)
{
    g_save_dir_template[4] = '0';
    g_save_dir_template[5] = '0';
    g_save_dir_template[6] = 0;
    if (pf_dir_change(g_save_dir_template)) {
        hud_msg_post(g_quick_restore_failed);
        return;
    }
    if (pf_dir_change("..")) sys_fatal(g_dos_dir_error);
    if (pf_dir_change(g_dir_work)) {
        hud_msg_post(g_quick_restore_failed);
        return;
    }
    save_delete_dir_files();
    if (pf_dir_change("..")) sys_fatal(g_dos_dir_error);
    if (save_copy_dir(g_save_dir_template, g_dir_work) == 1) sys_fatal(g_restore_no_space);
    g_save_dir_template[6] = '\\';
    save_read();
}



#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define res_sprite_free ((void (*)(int))res_sprite_free) /* STANDIN: retypes res_sprite_free; exists only to reproduce the original code generation */
/* The save-game screen: shows the ten slots; a click on a slot button edits its name (save_edit_slot_name) and, on
   Enter, writes the game (save_write for that slot), creates / empties the directory SAVEnn and copies the work
   directory into it.  Returns 0 on success (or when the name edit is cancelled), 1 on a write or directory
   error, 2 when the right mouse button is pressed.
   NOTE (original behaviour): the right-click exit returns without freeing the ten saved screen strips. */
extern void sys_fatal(char *);

extern int g_draw_page; extern short g_mouse, g_mouse_col, g_mouse_buttons; extern char g_save_slot_names[], g_save_dir_template[], g_dir_work[], *g_dos_dir_error; extern char *g_res_base_hud;
int save_screen_save(void)
{
    int slot_x, mouse_y, button_x, result, slot_number, strip;
    result = 0;
    save_draw_slot_screen((int)g_res_base_hud + 0x41);
    while (1) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        slot_x = g_mouse;
        mouse_y = g_mouse_col;
        if (g_mouse_buttons & 2) return 2;
        if (slot_x < 0x15 || slot_x >= 0x17b || mouse_y < 0x14 || mouse_y >= 0x5c) continue;
        slot_x -= 0x15;
        if (slot_x % 0x25 > 0x19) continue;
        slot_x /= 0x25;
        gfx_set_draw_page(g_draw_page);
        button_x = slot_x * 0x25 + 0x15;
        gfx_draw_res(slot_x * 2 + 1, button_x, 0x14, (int)g_res_base_hud + 0x41, 0);
        gfx_page_copy_region(g_draw_page, button_x, 0x14, 0x19, 0x48);
        if (save_edit_slot_name(g_save_slot_names + (slot_x + 1) * SAVE_NAME_SIZE, slot_x)) {
            slot_number = slot_x + 1;
            if (save_write(slot_number) == 0) {
                g_save_dir_template[4] = slot_number / 10 + '0';
                g_save_dir_template[5] = slot_number % 10 + '0';
                g_save_dir_template[6] = 0;
                pf_dir_make(g_save_dir_template);
                if (pf_dir_change(g_save_dir_template) == 0) {
                    save_delete_dir_files();
                    if (pf_dir_change("..")) sys_fatal(g_dos_dir_error);
                    result = save_copy_dir(g_dir_work, g_save_dir_template);
                    g_save_dir_template[6] = '\\';
                } else {
                    result = 1;
                }
            } else {
                result = 1;
            }
        }
        break;
    }
    for (strip = 0; strip < 10; strip++) res_sprite_free(g_ui_saved_strips[strip]);
    return result;
}

#undef g_ui_saved_strips
#undef res_sprite_free
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define res_sprite_free ((void (*)(int))res_sprite_free) /* STANDIN: retypes res_sprite_free; exists only to reproduce the original code generation */
/* The load-game screen: shows the ten slots; a click on a slot button copies the slot's directory SAVEnn into the
   work directory (emptying it first; a fatal error when the copy runs out of space) and loads it with save_read.
   Returns save_read's result on success, 1 when the work directory is missing, 2 when the right mouse button is
   pressed.
   NOTE (original behaviour): the right-click exit returns without freeing the ten saved screen strips. */
extern void sys_fatal(char *);

extern int g_draw_page; extern short g_mouse, g_mouse_col, g_mouse_buttons; extern char g_save_dir_template[], g_dir_work[], *g_dos_dir_error, *g_restore_no_space; extern char *g_res_base_hud;
int save_screen_load(void)
{
    int slot_x, mouse_y, button_x, result, slot_number, strip;
    save_draw_slot_screen((int)g_res_base_hud + 0x64);
    while (1) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        slot_x = g_mouse;
        mouse_y = g_mouse_col;
        if (g_mouse_buttons & 2) return 2;
        if (slot_x < 0x15 || slot_x >= 0x17b || mouse_y < 0x14 || mouse_y >= 0x5c) continue;
        slot_x -= 0x15;
        if (slot_x % 0x25 > 0x19) continue;
        slot_x /= 0x25;
        gfx_set_draw_page(g_draw_page);
        button_x = slot_x * 0x25 + 0x15;
        gfx_draw_res(slot_x * 2 + 1, button_x, 0x14, (int)g_res_base_hud + 0x64, 0);
        slot_number = slot_x + 1;
        gfx_page_copy_region(g_draw_page, button_x, 0x14, 0x19, 0x48);
        g_save_dir_template[4] = slot_number / 10 + '0';
        g_save_dir_template[5] = slot_number % 10 + '0';
        g_save_dir_template[6] = 0;
        if (pf_dir_change(g_dir_work) != 0) break;
        save_delete_dir_files();
        if (pf_dir_change("..")) sys_fatal(g_dos_dir_error);
        result = save_copy_dir(g_save_dir_template, g_dir_work);
        g_save_dir_template[6] = '\\';
        if (result != 1) {
            result = save_read();
            for (strip = 0; strip < 10; strip++) res_sprite_free(g_ui_saved_strips[strip]);
            return result;
        }
        sys_fatal(g_restore_no_space);
    }
    result = 1;
    for (strip = 0; strip < 10; strip++) res_sprite_free(g_ui_saved_strips[strip]);
    return result;
}
