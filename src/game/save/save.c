/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#if FIX_B1122
extern void rng_draw_seed(unsigned); extern int rng_draw_next(void);   /* FIX_B1122: the drawing generator (src/core/rng.c) */
#endif
#include "c2lib.h"
extern char g_fcb_wildcard[48];
extern P32T(void) g_ui_saved_strips[10];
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
#include "c2story.h"
#include "c2svc.h"
#include "c2save.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2text.h"
#include "c2view.h"
#include "c2world.h"
#include "c2res.h"
#include "keys.h"
#include "spells.h"
#define SAVE_NAME_SIZE      0x32       /* bytes of a save slot name; first block of SAVE.DAT */
#define SAVE_NAME_MAX_CHARS 0x31       /* longest name the editor accepts */
#define CONTAINER_TYPE_COUNT 0x3e      /* container types saved in SAVE.DAT */
#include "chars.h"
#include "records.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "resfiles.h"
extern short g_detect_undead_count, g_detect_enemies_count;
extern unsigned char g_level_save_inhibit;
extern P32T(char) g_quick_restore_failed; extern P32T(char) g_dos_dir_error; extern P32T(char) g_restore_no_space;
extern int mouse_poll_buttons(void);
extern void gfx_page_show(int), gfx_page_show_back(void);
/* SAVE.DAT through struct save_image (phase 3 step 3.5): the file format is res/save_fmt.c; here the game state is
   copied into the image (save_write; save_read first, so that what a short read leaves is the game's present value,
   as when the original read into the objects themselves) and back (save_read, block by block). */
#include "save_fmt.h"
#if FIX_B1131 && !defined(__WATCOMC__)
extern void (*pad_fav_io)(int load);    /* src/game/items/use.c (0 in a test that does not link it: the runner's data stub) */
#endif
static void save_image_collect(struct save_image *img)
{
    int t, i, n;
    memcpy(img->name, g_save_path, SAVE_NAME_BYTES);
    memcpy(img->quest_flags, g->quest_flags, SAVE_QUEST_BYTES);
    img->level = g_level; img->party_x = gw->party_x; img->party_y = gw->party_y; img->facing = gvr->party_facing;
    img->detect_undead = g_detect_undead_count; img->detect_enemies = g_detect_enemies_count;
    img->see_illusions = g_see_illusions_count; img->detect_magic = g_detect_magic_count;
    img->time_of_day = gvr->time_of_day; img->held_item = pnt->cursor.held_item; img->held_flag = pnt->cursor.held_identified;
    memcpy(img->party, &g->party, sizeof img->party);
    img->missile_count = gvr->missile_count;
    memcpy(img->missiles, gw->missiles, sizeof img->missiles);      /* the whole table: a read over it starts from it */
    img->spellpanel_member[0] = pnl->spellpanel_member[0]; img->spellpanel_member[1] = pnl->spellpanel_member[1];
    img->game_clock = g_game_clock;
    for (t = n = 0; t < SAVE_CONTAINER_TYPES; t++) {
        img->container_capacity[t] = g_container_types[t].capacity;
        for (i = 0; i < g_container_types[t].capacity; i++) img->container_slots[n + i] = P32_GET(g_container_types[t].slots) ? P32_GET(g_container_types[t].slots)[i] : 0;
        n += g_container_types[t].capacity;
        img->container_mask[t] = g_container_types[t].id_mask;
        img->container_listed[t] = P32_GET(g_container_types[t].slots) != 0;
    }
    img->ambient_level = g_ambient_level; img->light_boost = g_light_boost;
    memcpy(img->item_charges, cmbt->item_charges, SAVE_CHARGES_BYTES);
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
int save_write(int slot)
{
    int file;
    strcpy(g_save_path, g_dir_work);
    strcat(g_save_path, "\\");
    strcat(g_save_path, "SAVE.DAT");
    file = save_fmt_create(g_save_path);
    if (file == -1) return 1;
    if (slot == -1) strcpy(g_save_path, "TEMP");
    else strcpy(g_save_path, g_save_slot_names + slot * SAVE_NAME_SIZE);
    save_image_collect(&save_fmt_image);
    if (save_fmt_write(file, &save_fmt_image, SAVE_NAME, SAVE_TICKS) == 0) {
        save_fmt_image.ticks = clock_ticks();
        save_image_collect(&save_fmt_image);    /* again: the tick advances the game clock (the clock hook), which the
                                                   original wrote after the tick */
        if (save_fmt_write(file, &save_fmt_image, SAVE_TICKS, SAVE_END) == 0) {
            save_fmt_close(file);
#if FIX_B1131 && !defined(__WATCOMC__)
            if (pad_fav_io) pad_fav_io(0);   /* FIX_B1131 (lane 6.K): the pad's favourites beside SAVE.DAT (src/game/items/use.c) */
#endif
            return 0;
        }
    }
    save_fmt_close(file);
    return 1;
}

/* Recomputes g_view_spin after a game is loaded: 1 when the party stands on a cell object of kind 6 whose flag
   word has bit 2 set and whose byte at +6 is non-zero (the meaning of this object kind is not established; it
   sets the view spin flag), else 0. */
void save_update_fixture_flag(void)
{
    unsigned char *object = level_find_cell_object(gw->party_x >> 16, gw->party_y >> 16);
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
   the original (view_set_facing, clock_ticks_set, cursor_set_held_item, clock_set, eng_mem_alloc of the template buffer).
   The last three blocks count only when complete; the item charges are read through g_save_path, the templates and
   the open container through the allocated block, as the original did.
   Returns 1 when the file cannot be opened, else 0. */
int save_read(void)
{
    struct save_image *img = &save_fmt_image; int file, member, t, n, i; void *buffer;
    pnl->spellpanel_open[0] = 0;
    pnl->spellpanel_open[1] = 0;
    strcpy(g_save_path, g_dir_work);
    strcat(g_save_path, "\\");
    strcat(g_save_path, "SAVE.DAT");
    file = save_fmt_open(g_save_path);
    if (file == -1) return 1;
    save_image_collect(img);
    save_fmt_read(file, img, SAVE_NAME, SAVE_DETECT_UNDEAD);
    memcpy(g->quest_flags, img->quest_flags, SAVE_QUEST_BYTES);
    gw->party_x = img->party_x;
    gw->party_y = img->party_y;
    view_set_facing(img->facing);
    if (g_opt_step_movement) {
        *(unsigned short *)&gw->party_x = 0x8000;
        *(unsigned short *)&gw->party_y = 0x8000;
    }
    save_fmt_read(file, img, SAVE_DETECT_UNDEAD, SAVE_TIME_OF_DAY);
    g_detect_undead_count = img->detect_undead;
    g_detect_enemies_count = img->detect_enemies;
    g_see_illusions_count = img->see_illusions;
    g_detect_magic_count = img->detect_magic;
    clock_ticks_set(img->ticks);
    save_fmt_read(file, img, SAVE_TIME_OF_DAY, SAVE_PARTY);
    gvr->time_of_day = img->time_of_day;
    cursor_set_held_item(img->held_item, img->held_flag);
    save_fmt_read(file, img, SAVE_PARTY, SAVE_SPELLPANEL);
    memcpy(g->party, img->party, sizeof img->party);
    n = img->missile_count < 0 ? 0 : img->missile_count > SAVE_MISSILES_MAX ? SAVE_MISSILES_MAX : img->missile_count;
    memcpy(gw->missiles, img->missiles, n * OBJECT_RECORD_SIZE);
    for (member = 0; member < PARTY_SIZE; member++) {
        if (g->party[member].status & MEMBER_GONE) continue;
        if (g->party[member].cls[0] == CLASS_PALADIN) g->party[member].caster |= CASTER_PALADIN;
        if (g->party[member].cls[0] == CLASS_MAGE || g->party[member].cls[1] == CLASS_MAGE || g->party[member].cls[2] == CLASS_MAGE) g->party[member].caster |= CASTER_MAGE;
        if (g->party[member].cls[0] == CLASS_CLERIC || g->party[member].cls[1] == CLASS_CLERIC || g->party[member].cls[2] == CLASS_CLERIC) g->party[member].caster |= CASTER_PRIEST;
    }
    save_fmt_read(file, img, SAVE_SPELLPANEL, SAVE_CONTAINERS);
    pnl->spellpanel_member[0] = img->spellpanel_member[0];
    pnl->spellpanel_member[1] = img->spellpanel_member[1];
    clock_set(img->game_clock);
    img->charges_buffer = (unsigned char *)g_save_path;
    save_fmt_read(file, img, SAVE_CONTAINERS, SAVE_TEMPLATES);
    for (t = n = 0; t < CONTAINER_TYPE_COUNT; t++) {
        if (img->container_listed[t]) for (i = 0; i < g_container_types[t].capacity; i++) P32_GET(g_container_types[t].slots)[i] = img->container_slots[n + i];
        n += g_container_types[t].capacity;
        g_container_types[t].id_mask = img->container_mask[t];
    }
    if (img->got_charges == SAVE_CHARGES_BYTES) memmove(cmbt->item_charges, img->item_charges, SAVE_CHARGES_BYTES);
    buffer = eng_mem_alloc(MEMBER_SIZE);
    img->template_buffer = buffer;
    save_fmt_read(file, img, SAVE_TEMPLATES, SAVE_END);
    for (t = 0; t < SAVE_TEMPLATE_COUNT; t++) if (img->got_template[t] == MEMBER_SIZE) memmove(g_npc_member_templates + MEMBER_SIZE * t, &img->npc_templates[t], MEMBER_SIZE);
    if (img->got_open == SAVE_OPEN_BYTES) memmove(g_open_container, img->open_container, SAVE_OPEN_BYTES);
    eng_mem_free(buffer);
    save_fmt_close(file);
#if FIX_B1131 && !defined(__WATCOMC__)
    if (pad_fav_io) pad_fav_io(1);      /* FIX_B1131 (lane 6.K): the loaded game's favourites (none: its slot has no file) */
#endif
    pnl->portrait_dirty[0] = 1;
    pnl->portrait_dirty[1] = 1;
    pnl->portrait_dirty[2] = 1;
    pnl->portrait_dirty[3] = 1;
    shade_set_ambient(img->ambient_level);
    shade_set_boost(img->light_boost);
    pnl->member_sheet_mode[0] = 0;
    pnl->member_sheet_mode[1] = 0;
    pnl->member_sheet_mode[2] = 0;
    pnl->member_sheet_mode[3] = 0;
    g_level = -1;
    level_enter(img->level);
    g_pending_story_event = 9999;
    gvr->missile_count = img->missile_count;
    save_update_fixture_flag();
    return 0;
}


/* Reads the name of each of the ten save slots (the first SAVE_NAME_SIZE bytes of SAVEnn\SAVE.DAT with nn = 01..10,
   or "EMPTY" when the file does not exist) into g_save_slot_names (entry nn; entry 0 is the quick save name), grabs
   the screen strip under each name (g_ui_saved_strips) and draws the ten slot buttons (every second frame of the
   button picture resource button_res) with the names. */
void save_list_slots(int button_res)
{
    int save_number, slot;
    slot = 0;
    do {
        save_number = slot + 1;
        g_save_dir_template[4] = save_number / 10 + '0';
        g_save_dir_template[5] = save_number % 10 + '0';
        if (save_fmt_read_name(g_save_dir_template, (unsigned char *)g_save_slot_names + (slot + 1) * SAVE_NAME_SIZE) == -1)
            strcpy(g_save_slot_names + (slot + 1) * SAVE_NAME_SIZE, P32_GET(g_save_slot_empty));
        P32_SET(g_ui_saved_strips[slot], gfx_grab_sprite(slot * 0x25 + 0x1d, 0x64, 0xf, 0xd8, 0xff));
        gfx_draw_res(slot * 2, slot * 0x25 + 0x15, 0x14, button_res, 0);
        text_draw_at(slot * 0x25 + 0x1d, 0x64, g_save_slot_names + (slot + 1) * SAVE_NAME_SIZE, 1);
        slot++;
    } while (slot < 10);
}

#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131, lane 6.O (docs/gamepad.md 9; include/engpad.h): the save and load screens on the game pad - the ten slot
   buttons (the click in the button, the frame round button and name), B the right button (the screens' way out); the
   slot's name typed on the letter grid (save_edit_slot_name's keys), below or above the slot. */
#include "engpad.h"
#include "padui.h"
static int pads_button_res;             /* lane 6.S: the slot buttons' picture of the screen shown (save_list_slots') */
/* lane 6.S: the frame is what is seen of the slot - its button's picture and its name (save_list_slots: the name at row
   + 8, column 0x64); the click in the button as before */
static int pads_slot_targets(int *out, int max)
{
    int n, *e, r, c, h, w, r1, c1, tw;
    for (n = 0; n < 10 && n < max; n++) {
        e = out + EPAD_TINTS * n;
        e[0] = n; e[1] = n * 0x25 + 0x15; e[2] = 0x14; e[3] = 0x1a; e[4] = 0x128; e[5] = n * 0x25 + 0x15 + 0xc; e[6] = 0x38; e[7] = 0;
        if (!pads_button_res || !pad_res_extent(pads_button_res, 0, n * 2, &r, &c, &h, &w)) continue;
        e[1] += r; e[2] += c; r1 = e[1] + h; c1 = e[2] + w;
        tw = text_width(g_save_slot_names + (n + 1) * SAVE_NAME_SIZE, 1);
        if (tw > 0) {
            if (n * 0x25 + 0x1d + text_font_height(1) > r1) r1 = n * 0x25 + 0x1d + text_font_height(1);
            if (0x64 + tw > c1) c1 = 0x64 + tw;
            if (n * 0x25 + 0x1d < e[1]) e[1] = n * 0x25 + 0x1d;
        }
        e[3] = r1 - e[1]; e[4] = c1 - e[2];
    }
    return n;
}
static const struct epad_screen pads_slots = { .kind = EPAD_CLICKS, .back = EPAD_BACK_RIGHT, .grid_row = -1, .targets = pads_slot_targets };
static void pads_text_push(int slot)
{
    struct epad_screen t = { .kind = EPAD_TEXT, .grid_row = slot * 0x25 + 0x15 < 0xc8 ? 0x120 : 0x18 };
    EPAD_PUSH(&t);
}
#endif
/* Frees the ten saved screen strips of the slot list. */
void save_free_slot_images(void) { int k; for (k = 0; k < 10; k++) res_sprite_free(P32_GET(g_ui_saved_strips[k])); }

/* Redraws the background of the save / load screens: a field of random stone tiles with a random stone border and
   corner pieces (the same look as the options screen), the ten slot buttons with their names (save_list_slots with
   button picture resource button_res) and shows the page.  As in options_draw_background, the loop variable named
   y runs over the 400 pixel width and x over the 320 pixel height. */
void save_draw_slot_screen(int button_res)
{
    int x, y;
    gfx_set_draw_page(g_draw_page);
#if FIX_B1122
    /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator */
    for (y = 0; y < 400; y += 0x10)
        for (x = 0; x < 0x140; x += 8)
            gfx_draw_res((unsigned)rng_draw_next() * 4 >> 15, y, x, gd->res_base_hud + 0x35, 0);
    for (x = 8; x < 0x138; x += 8) {
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 9, 0, x, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 5, 0x180, x, gd->res_base_hud + 0x35, 0);
    }
    for (y = 0x10; y < 0x180; y += 0x10) {
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 0xc, y, 0, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 0xe, y, 0x138, gd->res_base_hud + 0x35, 0);
#else
    for (y = 0; y < 400; y += 0x10)
        for (x = 0; x < 0x140; x += 8)
            gfx_draw_res((unsigned)rng_next() * 4 >> 15, y, x, gd->res_base_hud + 0x35, 0);
    for (x = 8; x < 0x138; x += 8) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 9, 0, x, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 5, 0x180, x, gd->res_base_hud + 0x35, 0);
    }
    for (y = 0x10; y < 0x180; y += 0x10) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xc, y, 0, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xe, y, 0x138, gd->res_base_hud + 0x35, 0);
#endif
    }
    gfx_draw_res(8, 0, 0, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0, 0x138, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0x180, 0, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0x180, 0x138, gd->res_base_hud + 0x35, 0);
    save_list_slots(button_res);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
}

/* Deletes all files of the current directory (res_dir_delete_files; the delete request is built in g_fcb_wildcard). */
void save_delete_dir_files(void)
{
    res_dir_delete_files(g_fcb_wildcard);
}

/* Copies every file of directory src into directory dst (the work directory <-> a save slot directory; the save-slot
   directory service res_slot_copy).  Returns 1 when a file cannot be read or written, 0 when done or when the source
   directory is empty. */
int save_copy_dir(char *src, char *dst)
{
    return res_slot_copy(src, dst);
}

/* Line editor for the name of save slot `slot` (0-9), shown in the slot's name strip with a '|' cursor: starts from
   `text`; the first typed key (anything but Backspace, Enter, Escape) first clears the old name; letters, digits,
   spaces and punctuation append while the name is shorter than SAVE_NAME_MAX_CHARS and narrower than 210 pixels;
   Backspace deletes the last character.  Enter copies the edited name back into text and returns 1; Escape
   returns 0 and leaves text unchanged. */
int save_edit_slot_name(char *text, int slot)
{
    int key, strip_x, first_key, redraw; struct eng_event ev;
    gfx_set_draw_page(g_draw_page);
    strcpy(g_save_name_edit, text);
    strip_x = slot * 0x25 + 0x1d;
    first_key = 1;
    redraw = first_key;
    key = 0;
#if FIX_B1131 && !defined(__WATCOMC__)
    pads_text_push(slot);               /* lane 6.O: the name on the letter grid */
#endif
    while (key != KEY_ENTER) {
        if (redraw) {
            gfx_image_blit(0, strip_x, 0x64, P32_GET(g_ui_saved_strips[slot]));
            text_draw_at(strip_x, 0x64, g_save_name_edit, 1);
            text_draw_char(0x7c, 1);
            gfx_page_copy_region(g_draw_page, strip_x, 0x64, 0xa, 0xd8);
            redraw = 0;
        }
        eng_next_event(&ev, ENG_EVENT_WAIT);
        key = ev.code;
#if FIX_B1131 && !defined(__WATCOMC__)
        if (key == KEY_ESCAPE) { EPAD_POP(); return 0; }
#else
        if (key == KEY_ESCAPE) return 0;
#endif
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
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    strcpy(text, g_save_name_edit);
    return 1;
}

/* Quick save (slot 0, directory SAVE00): saves the current level into the work directory, writes SAVE.DAT with
   save_write(0), then replaces the contents of SAVE00 by a copy of the work directory.  Posts a failure message
   when the directory or the copy fails, a "no space" panel when SAVE.DAT cannot be written.
   NOTE (original behaviour): on the two failure returns g_save_dir_template[6] keeps its terminating 0 (the
   template is not restored to SAVEnn\SAVE.DAT). */
void save_quick_save(void)
{
    int result;
    g_level_save_inhibit = 0;
    level_save_work(g_level);
    g_level_save_inhibit = 1;
    if (save_write(0) == 0) {
        g_save_dir_template[4] = '0';
        g_save_dir_template[5] = '0';
        g_save_dir_template[6] = 0;
        result = res_slot_prepare(g_save_dir_template, g_fcb_wildcard);
        if (result == RES_SLOT_MISSING) { hud_msg_post(P32_GET(g_quick_save_failed)); return; }
        if (result == RES_SLOT_NO_WAY_BACK) sys_fatal(P32_GET(g_dos_dir_error));
        if (save_copy_dir(g_dir_work, g_save_dir_template) == 1) { hud_msg_post(P32_GET(g_quick_save_failed)); return; }
        g_save_dir_template[6] = '\\';
    } else ui_msg_panel(P32_GET(g_quick_save_no_space));
}

/* Quick load: replaces the contents of the work directory by a copy of SAVE00 (reporting a failure message when
   SAVE00 or the work directory does not exist, and a fatal error when the copy runs out of space), then loads
   the game with save_read.
   NOTE (original behaviour): on the failure returns the template is left cut at SAVE00 (byte 6 stays 0). */
void save_quick_load(void)
{
    int result;
    g_save_dir_template[4] = '0';
    g_save_dir_template[5] = '0';
    g_save_dir_template[6] = 0;
    result = res_slot_check(g_save_dir_template);
    if (result == RES_SLOT_MISSING) {
        hud_msg_post(P32_GET(g_quick_restore_failed));
        return;
    }
    if (result == RES_SLOT_NO_WAY_BACK) sys_fatal(P32_GET(g_dos_dir_error));
    result = res_slot_clear(g_dir_work, g_fcb_wildcard);
    if (result == RES_SLOT_MISSING) {
        hud_msg_post(P32_GET(g_quick_restore_failed));
        return;
    }
    if (result == RES_SLOT_NO_WAY_BACK) sys_fatal(P32_GET(g_dos_dir_error));
    if (save_copy_dir(g_save_dir_template, g_dir_work) == 1) sys_fatal(P32_GET(g_restore_no_space));
    g_save_dir_template[6] = '\\';
    save_read();
}



/* The save-game screen: shows the ten slots; a click on a slot button edits its name (save_edit_slot_name) and, on
   Enter, writes the game (save_write for that slot), creates / empties the directory SAVEnn and copies the work
   directory into it.  Returns 0 on success (or when the name edit is cancelled), 1 on a write or directory
   error, 2 when the right mouse button is pressed.
   NOTE (original behaviour): the right-click exit returns without freeing the ten saved screen strips. */

int save_screen_save(void)
{
    int slot_x, mouse_y, button_x, result, slot_number, strip, slot_dir;
    result = 0;
    save_draw_slot_screen(gd->res_base_hud + 0x41);
#if FIX_B1131 && !defined(__WATCOMC__)
    pads_button_res = gd->res_base_hud + 0x41;     /* lane 6.S: the buttons' picture (the frames) */
    EPAD_PUSH(&pads_slots);             /* lane 6.O: the slots on the pad */
#endif
    while (1) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        slot_x = pnt->mouse.x;
        mouse_y = pnt->mouse.y;
#if FIX_B1131 && !defined(__WATCOMC__)
        if (pnt->mouse.buttons & 2) { EPAD_POP(); return 2; }
#else
        if (pnt->mouse.buttons & 2) return 2;
#endif
        if (slot_x < 0x15 || slot_x >= 0x17b || mouse_y < 0x14 || mouse_y >= 0x5c) continue;
        slot_x -= 0x15;
        if (slot_x % 0x25 > 0x19) continue;
        slot_x /= 0x25;
        gfx_set_draw_page(g_draw_page);
        button_x = slot_x * 0x25 + 0x15;
        gfx_draw_res(slot_x * 2 + 1, button_x, 0x14, gd->res_base_hud + 0x41, 0);
        gfx_page_copy_region(g_draw_page, button_x, 0x14, 0x19, 0x48);
        if (save_edit_slot_name(g_save_slot_names + (slot_x + 1) * SAVE_NAME_SIZE, slot_x)) {
            slot_number = slot_x + 1;
            if (save_write(slot_number) == 0) {
                g_save_dir_template[4] = slot_number / 10 + '0';
                g_save_dir_template[5] = slot_number % 10 + '0';
                g_save_dir_template[6] = 0;
                slot_dir = res_slot_prepare(g_save_dir_template, g_fcb_wildcard);
                if (slot_dir != RES_SLOT_MISSING) {
                    if (slot_dir == RES_SLOT_NO_WAY_BACK) sys_fatal(P32_GET(g_dos_dir_error));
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
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    for (strip = 0; strip < 10; strip++) res_sprite_free(P32_GET(g_ui_saved_strips[strip]));
    return result;
}

/* The load-game screen: shows the ten slots; a click on a slot button copies the slot's directory SAVEnn into the
   work directory (emptying it first; a fatal error when the copy runs out of space) and loads it with save_read.
   Returns save_read's result on success, 1 when the work directory is missing, 2 when the right mouse button is
   pressed.
   NOTE (original behaviour): the right-click exit returns without freeing the ten saved screen strips. */

int save_screen_load(void)
{
    int slot_x, mouse_y, button_x, result, slot_number, strip, slot_dir;
    save_draw_slot_screen(gd->res_base_hud + 0x64);
#if FIX_B1131 && !defined(__WATCOMC__)
    pads_button_res = gd->res_base_hud + 0x64;     /* lane 6.S: the buttons' picture (the frames) */
    EPAD_PUSH(&pads_slots);             /* lane 6.O: the slots on the pad */
#endif
    while (1) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        slot_x = pnt->mouse.x;
        mouse_y = pnt->mouse.y;
#if FIX_B1131 && !defined(__WATCOMC__)
        if (pnt->mouse.buttons & 2) { EPAD_POP(); return 2; }
#else
        if (pnt->mouse.buttons & 2) return 2;
#endif
        if (slot_x < 0x15 || slot_x >= 0x17b || mouse_y < 0x14 || mouse_y >= 0x5c) continue;
        slot_x -= 0x15;
        if (slot_x % 0x25 > 0x19) continue;
        slot_x /= 0x25;
        gfx_set_draw_page(g_draw_page);
        button_x = slot_x * 0x25 + 0x15;
        gfx_draw_res(slot_x * 2 + 1, button_x, 0x14, gd->res_base_hud + 0x64, 0);
        slot_number = slot_x + 1;
        gfx_page_copy_region(g_draw_page, button_x, 0x14, 0x19, 0x48);
        g_save_dir_template[4] = slot_number / 10 + '0';
        g_save_dir_template[5] = slot_number % 10 + '0';
        g_save_dir_template[6] = 0;
        slot_dir = res_slot_clear(g_dir_work, g_fcb_wildcard);
        if (slot_dir == RES_SLOT_MISSING) break;
        if (slot_dir == RES_SLOT_NO_WAY_BACK) sys_fatal(P32_GET(g_dos_dir_error));
        result = save_copy_dir(g_save_dir_template, g_dir_work);
        g_save_dir_template[6] = '\\';
        if (result != 1) {
#if FIX_B1131 && !defined(__WATCOMC__)
            EPAD_POP();
#endif
            result = save_read();
            for (strip = 0; strip < 10; strip++) res_sprite_free(P32_GET(g_ui_saved_strips[strip]));
            return result;
        }
        sys_fatal(P32_GET(g_restore_no_space));
    }
    result = 1;
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    for (strip = 0; strip < 10; strip++) res_sprite_free(P32_GET(g_ui_saved_strips[strip]));
    return result;
}
