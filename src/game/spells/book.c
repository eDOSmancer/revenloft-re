/* @modular CODE2 */
#include "c2state.h"
#include "c2lib.h"
#include "c2res.h"
extern unsigned char g_ui_colour_map[256];
/* @fragment CODE2:m13a78:2 */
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
#define SAVE_NAME_SIZE      0x32       /* bytes of a save slot name; first block of SAVE.DAT */
#define SAVE_NAME_MAX_CHARS 0x31       /* longest name the editor accepts */
#define CONTAINER_TYPE_COUNT 0x3e      /* container types saved in SAVE.DAT */
#define OPT_CLICK_SPEED     0          /* option rows of the options screen (slider 0..9) */
#define OPT_FLOORS          1
#define OPT_CEILING         2
#define OPT_SKY             3
#define OPT_SPRITE_DITHER   4
#define OPT_DISTANCING      5          /* slider 0..0x80 */
#define OPT_SOUND           6
#define OPT_MUSIC           7
#define OPT_PALETTE         8          /* slider 0..14 */
#define OPT_STEP_MOVEMENT   9
#define MENU_ROW_HEIGHT     0x28       /* height of a game menu entry */
#define MENU_REST           0          /* game menu entries */
#define MENU_PRAY           1
#define MENU_MEMORIZE       2
#define MENU_AUTOMAP        3
#define MENU_LOAD           4
#define MENU_SAVE           5
#define MENU_QUIT           6
#define MENU_OPTIONS        7
#define REST_MINUTES_MAX    0x1e0      /* a rest lasts at most 8 hours */
#define PRIEST_RELEARN_MINUTES 720     /* minutes a priest needs to relearn prayers */
/* Spell books, resting, the options screen, the save / load screens and the game menu (everything the left-edge
   game menu offers).  Screen coordinates are (x, y) with x in 0..399 and y in 0..319 (g_mouse is x, g_mouse_col is y).
   Entry points: game_menu, rest_party, options_screen, save_screen_save / save_screen_load, save_quick_save /
   save_quick_load, save_write / save_read, spellbook_screen_mage / spellbook_screen_priest, ui_msg_box_wait,
   ui_confirm_dialogue. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "chars.h"
#include "world.h"
/* the spells of spell level `level` in the book of kind `kind` (0 priest, 1 mage) */
#define SPELLS_OF_KIND(kind, level) ((kind) ? g_mage_spells_per_level[level] : g_priest_spells_per_level[level])

/* After a level change: rebuilds the mage slot table row for the new class level (class_level, 1-based) of party
   member `member`, then clamps the memorised count (low nibble) of every known spell so the sum per spell level
   does not exceed the slots, and clamps the "left" count (high nibble) to the memorised count and to the slots.
   Spells marked SPELL_NOT_KNOWN are skipped. */
void spellbook_fit_mage_slots(int member, int class_level)
{
    struct spell_cell *cell;
    int spell_level, spell, memorised_sum, left_sum;
    class_level--;
    spellbook_slots_for_level(1, member, class_level, g_mage_slots);
    for (spell_level = 0; spell_level < 8; spell_level++) {
        memorised_sum = 0;
        left_sum = 0;
        for (spell = 0; spell < g_mage_spells_per_level[spell_level]; spell++) {
            cell = &g->party[member].mage_spell[spell_level][spell];
            if (cell->memorised == SPELL_NOT_KNOWN) continue;
            if (memorised_sum + cell->memorised > g_spell_slots[spell_level]) cell->memorised = g_spell_slots[spell_level] - memorised_sum;
            memorised_sum += cell->memorised;
            if (cell->left > cell->memorised) cell->left = cell->memorised;
            if (left_sum + cell->left > g_spell_slots[spell_level]) cell->left = g_spell_slots[spell_level] - left_sum;
            left_sum += cell->left;
        }
    }
}

/* Priest twin of spellbook_fit_mage_slots: rebuilds the slot row for the new class level (paladin or cleric
   table by the member's first class), sets the always-available cells (cell [0][7] and [0][8] of the
   priest book: the paladin knows [0][7] and, from level 4 on, [0][8]; others know [0][8]) and then clamps
   the memorised and left counts as the mage version does.
   NOTE (original behaviour): the loop bound is the mage spell count per level (g_mage_spells_per_level),
   not the priest one. */
void spellbook_fit_priest_slots(int member, int class_level)
{
    struct party_member *m = &g->party[member];
    struct spell_cell *cell;
    int spell_level, spell, memorised_sum, left_sum;
    class_level--;
    if (m->cls[0] == CLASS_PALADIN) spellbook_slots_for_level(0, member, class_level, g_paladin_slots);
    else spellbook_slots_for_level(0, member, class_level, g_cleric_slots);
    if (m->cls[0] == CLASS_PALADIN) {
        m->priest_spell[0][7].memorised = 1;
        m->priest_spell[0][7].left = 1;
        if (class_level < 3) {
            m->priest_spell[0][8].memorised = SPELL_NOT_KNOWN;
            m->priest_spell[0][8].left = SPELL_NOT_KNOWN;
        } else {
            m->priest_spell[0][8].memorised = 1;
            m->priest_spell[0][8].left = 1;
        }
    } else {
        m->priest_spell[0][8].memorised = 1;
        m->priest_spell[0][8].left = 1;
    }
    for (spell_level = 0; spell_level < 8; spell_level++) {
        memorised_sum = 0;
        left_sum = 0;
        for (spell = 0; spell < g_mage_spells_per_level[spell_level]; spell++) {
            cell = &m->priest_spell[spell_level][spell];
            if (cell->memorised == SPELL_NOT_KNOWN) continue;
            if (memorised_sum + cell->memorised > g_spell_slots[spell_level]) cell->memorised = g_spell_slots[spell_level] - memorised_sum;
            memorised_sum += cell->memorised;
            if (cell->left > cell->memorised) cell->left = cell->memorised;
            if (left_sum + cell->left > g_spell_slots[spell_level]) cell->left = g_spell_slots[spell_level] - left_sum;
            left_sum += cell->left;
        }
    }
}

/* Resets the priest spell book of party member `member` for class level `class_level` (1-based): enables the
   cell [0][8] (presumably Turn Undead; it is refreshed daily by rest_party), and for each spell level either makes the
   spells available (cells marked SPELL_NOT_KNOWN become 0/0) when the cleric table has slots at that level, or
   marks them unknown when it has none.  `class_level` is 1-based. */
void spellbook_init_cleric(int member, int class_level)
{
    int spell_level, spell;
    class_level--;
    g->party[member].priest_spell[0][8].memorised = 1;
    g->party[member].priest_spell[0][8].left = 1;
    for (spell_level = 0; spell_level < 8; spell_level++) {
        if (g_cleric_slots[class_level * 8 + spell_level]) {
            for (spell = 0; spell < g_priest_spells_per_level[spell_level]; spell++) {
                if (g->party[member].priest_spell[spell_level][spell].memorised == SPELL_NOT_KNOWN) {
                    g->party[member].priest_spell[spell_level][spell].memorised = 0;
                    g->party[member].priest_spell[spell_level][spell].left = 0;
                }
            }
        } else {
            for (spell = 0; spell < g_priest_spells_per_level[spell_level]; spell++) {
                if (g->party[member].priest_spell[spell_level][spell].memorised != SPELL_NOT_KNOWN) {
                    g->party[member].priest_spell[spell_level][spell].memorised = SPELL_NOT_KNOWN;
                    g->party[member].priest_spell[spell_level][spell].left = SPELL_NOT_KNOWN;
                }
            }
        }
    }
}

/* Initialises the priest spell book of paladin member `member` for paladin level `paladin_level` (1-based): enables
   Lay on Hands (cell [0][7], spell number PRIEST_SPELL(1, 7)) and from level 4 on cell [0][8]; for each spell level
   the cells become available (0/0) when the paladin table has slots there, or unknown when it has none. */
void spellbook_init_paladin(int member, int paladin_level)
{
    struct spell_cell *cell;
    int spell_level, spell;
    paladin_level--;
    g->party[member].priest_spell[0][7].memorised = 1;
    g->party[member].priest_spell[0][7].left = 1;
    if (paladin_level >= 3) {
        g->party[member].priest_spell[0][8].memorised = 1;
        g->party[member].priest_spell[0][8].left = 1;
    }
    for (spell_level = 0; spell_level < 8; spell_level++) {
        if (g_paladin_slots[paladin_level * 8 + spell_level]) {
            for (spell = 0; spell < g_priest_spells_per_level[spell_level]; spell++) {
                cell = &g->party[member].priest_spell[spell_level][spell];
                if (cell->memorised == SPELL_NOT_KNOWN) {
                    cell->memorised = 0;
                    cell->left = 0;
                }
            }
        } else {
            for (spell = 0; spell < g_priest_spells_per_level[spell_level]; spell++) {
                cell = &g->party[member].priest_spell[spell_level][spell];
                if (cell->memorised != SPELL_NOT_KNOWN) {
                    cell->memorised = SPELL_NOT_KNOWN;
                    cell->left = SPELL_NOT_KNOWN;
                }
            }
        }
    }
}
/* @modular CODE2 */
/* @fragment CODE2:m13a78:5 */

/* Which class slot (0-2) of party member `member` casts spells of the given kind (kind 0 priest, kind 1 mage), or
   -1 when none.  A member who cannot act (MEMBER_CANNOT_ACT bits set in the status word) casts nothing.  A
   paladin counts as a priest caster from level 9 on (AD&D: paladins gain priest spells at level 9); that
   is only checked for class slot 0. */
int spell_caster_slot(int kind, int member)
{
    struct party_member *m = &g->party[member];
    if ((m->status & MEMBER_CANNOT_ACT) == 0) {
        if (kind == 0) {
            if (m->cls[0] == CLASS_CLERIC) return 0;
            if (m->cls[1] == CLASS_CLERIC) return 1;
            if (m->cls[2] == CLASS_CLERIC) return 2;
            if (m->cls[0] == CLASS_PALADIN && m->level[0] >= 9) return 0;
        } else {
            if (m->cls[0] == CLASS_MAGE) return 0;
            if (m->cls[1] == CLASS_MAGE) return 1;
            if (m->cls[2] == CLASS_MAGE) return 2;
        }
    }
    return -1;
}

/* Draws the spell memorisation list for the spell users of kind `kind` (0 priest, 1 mage) of the party: the
   party member buttons at the left (member `selected` highlighted, button 4 = "done"), then for each of the six
   spell levels its number, the points available (level_points) and every known spell of the member's book
   `cells` with its memorised count and [-] [+] buttons; the picture resource picture_res is the background
   and palette_res the palette, which is faded in.  name_base is the string resource number of the first spell
   name.  The visible columns are remembered in g_spellbook_rows (spell index and memorised count per column) for
   spellbook_adjust_count.  Ends by showing the page and fading the palette in. */
void spellbook_draw_list(int kind, int selected, int picture_res, int palette_res, struct spell_cell *cells, unsigned char *level_points, int name_base)
{
    unsigned char black[3] = { 0, 0, 0 };
    int k, level, spell, column, list_x, list_y;

    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    g_ui_colour_map[0x1b] = 0xf1;
    g_ui_colour_map[0] = 0xf0;
    text_set_colour(g_ui_colour_map);
    gfx_draw_resource_picture(0, 0, picture_res, 0);
    gfx_draw_resource_picture(0xc8, 0, picture_res + 1, 0);
    for (k = 0; k < 5; k++) {
        if (k == 4 || spell_caster_slot(kind, k) >= 0) {
            gfx_draw_res(k == selected, 0, k * 0x42 + 5, gd->res_base_hud + 0x4a + kind, 0);
            if (k == 4) text_draw_centred((k != selected) + 1, k * 0x42 + 6, 0x30, P32_GET(g_done), 1);
            else text_draw_centred((k != selected) + 1, k * 0x42 + 6, 0x30, g->party[k].name, 1);
        }
    }
    for (level = 0; level < 6; level++) {
        memset(P32_GET(g_spellbook_rows[level]), -1, SPELLS_PER_LEVEL * sizeof(struct LSP));
        list_x = g_spellbook_list_pos[level].x;
        list_y = g_spellbook_list_pos[level].y;
        sprintf(g_text_buf, P32_GET(g_spell_level_fmt), level + 1);
        text_draw_centred(list_x + 2, list_y, 0x64, g_text_buf, 1);
        sprintf(g_text_buf, P32_GET(g_spell_max_fmt), level_points[level]);
        text_draw_centred(list_x + 0xe, list_y, 0x64, g_text_buf, 1);
        list_x += 0x2d;
        column = 0;
        for (spell = 0; spell < SPELLS_OF_KIND(kind, level); spell++) {
            if (cells[level * SPELLS_PER_LEVEL + spell].memorised == SPELL_NOT_KNOWN) continue;
            text_draw_at(list_x + column * 0xc, list_y + 2, "[-] [+]", 1);
            text_draw_at(list_x + column * 0xc, list_y + 0x19, str_int_to_dec(cells[level * SPELLS_PER_LEVEL + spell].memorised), 1);
            res_string_get(g_text_buf, name_base + level * SPELLS_PER_LEVEL + spell);
            text_draw_clipped(list_x + column * 0xc, list_y + 0x20, g_text_buf, 1, 0x44);
            P32_GET(g_spellbook_rows[level])[column].id = spell;
            P32_GET(g_spellbook_rows[level])[column].cnt = cells[level * SPELLS_PER_LEVEL + spell].memorised;
            column++;
        }
    }
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    pal_load(g_palette, 0, palette_res, "COLORS.", 0x100);
    pal_blend_toward(g_palette, 0, 0xec, 6, 3, black);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    g_ui_colour_map[8] = 0xf0;
    g_ui_colour_map[0x1b] = 0xf1;
    g_ui_colour_map[0x16] = 0xf2;
    g_ui_colour_map[0x1a] = 0xf3;
    g_ui_colour_map[0x12] = 0xf4;
    g_ui_colour_map[9] = 0xf5;
    g_ui_colour_map[0x10] = 0xf6;
    g_ui_colour_map[0xb] = 0xf7;
    g_ui_colour_map[0xa] = 0xf8;
    g_ui_colour_map[0x5c] = 0xf9;
    g_ui_colour_map[0x58] = 0xfa;
    g_ui_colour_map[0x55] = 0xfb;
    g_ui_colour_map[0x53] = 0xfc;
    g_ui_colour_map[0x57] = 0xfd;
    g_ui_colour_map[0x54] = 0xfe;
    g_ui_colour_map[0x56] = 0xff;
    g_ui_colour_map[0x59] = 0xed;
    g_ui_colour_map[0xd] = 0xee;
    g_ui_colour_map[0xc] = 0xef;
    gfx_image_remap(0, g_ui_colour_map, pnt->shapes);
    gfx_page_show_with_item(g_draw_page, pnt->cursor.held_item, pnt->cursor.held_identified);
    g_draw_page ^= 1;
    pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
}

/* Leaves the spell screens: fades the palette out and clears it, then undoes the colour remapping of
   spellbook_draw_list for the cursor shapes (the special entries 0xf0-0xff and 0xed-0xef are mapped back to the
   normal UI colours), makes the colour map the identity again and resets the text colour. */
void spellbook_leave_palette(void)
{
    int k;
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    memset(g_palette, 0, 0x300);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    g_ui_colour_map[0xf0] = 8;
    g_ui_colour_map[0xf1] = 0x1b;
    g_ui_colour_map[0xf2] = 0x16;
    g_ui_colour_map[0xf3] = 0x1a;
    g_ui_colour_map[0xf4] = 0x12;
    g_ui_colour_map[0xf5] = 9;
    g_ui_colour_map[0xf6] = 0x10;
    g_ui_colour_map[0xf7] = 0xb;
    g_ui_colour_map[0xf8] = 10;
    g_ui_colour_map[0xf9] = 0x5c;
    g_ui_colour_map[0xfa] = 0x58;
    g_ui_colour_map[0xfb] = 0x55;
    g_ui_colour_map[0xfc] = 0x53;
    g_ui_colour_map[0xfd] = 0x57;
    g_ui_colour_map[0xfe] = 0x54;
    g_ui_colour_map[0xff] = 0x56;
    g_ui_colour_map[0xed] = 0x59;
    g_ui_colour_map[0xee] = 0xd;
    g_ui_colour_map[0xef] = 0xc;
    gfx_image_remap(0, g_ui_colour_map, pnt->shapes);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    text_set_colour(0);
}

/* Handles a click at (click_x, click_y) on the spell list of kind `kind` (0 priest, 1 mage): when it hits the [-]
   or [+] of a visible spell, raises or lowers that spell's memorised count by one, within the points of its
   spell level (level_points) and never below 0, redraws the spell's column strip (picture_res is the
   background picture of the spell screen; its left or right half is copied back under the strip) and stores the new count in the member's book (cells).  name_base is the string
   resource number of the first spell name. */
void spellbook_adjust_count(int kind, int click_x, int click_y, int picture_res, struct spell_cell *cells, unsigned char *level_points, int name_base)
{
    struct LSP *row;
    int level, delta, visible_column, column, used_points, strip_x, strip_y;

    for (level = 0; level < 6; level++) {
        if (click_x <= g_spellbook_list_pos[level].x + 0x2d || click_x >= g_spellbook_list_pos[level].x + 0xa5) continue;
        delta = 0;
        if (click_y >= g_spellbook_list_pos[level].y + 2 && click_y <= g_spellbook_list_pos[level].y + 9) delta = -1;
        if (click_y >= g_spellbook_list_pos[level].y + 0xd && click_y <= g_spellbook_list_pos[level].y + 0x15) delta = 1;
        if (delta == 0) continue;
        visible_column = (click_x - (g_spellbook_list_pos[level].x + 0x2d)) / 12;
        row = &P32_GET(g_spellbook_rows[level])[visible_column];
        if (row->id == -1) continue;
        used_points = 0;
        for (column = 0; column < SPELLS_OF_KIND(kind, level); column++)
            if (P32_GET(g_spellbook_rows[level])[column].id != -1) used_points += P32_GET(g_spellbook_rows[level])[column].cnt;
        if (used_points + delta > level_points[level]) continue;
        if (delta == -1 && row->cnt == 0) return;
        row->cnt += delta;
        strip_x = g_spellbook_list_pos[level].x + 0x2d + visible_column * 12;
        strip_y = g_spellbook_list_pos[level].y;
        gfx_set_draw_page(g_draw_page);
        gfx_set_clip(strip_x, strip_y + 1, strip_x + 0xc, strip_y + 0x62);
        if (level < 3) gfx_draw_picture_part_clip(strip_x, 0, strip_x, 0xc, res_get(picture_res, 0));
        else gfx_draw_picture_part_clip(strip_x, 0, strip_x - 0xc8, 0xc, res_get(picture_res + 1, 0));
        gfx_set_clip(0, 0, 0x18f, 0x13f);
        text_draw_at(strip_x, strip_y + 2, "[-] [+]", 1);
        text_draw_at(strip_x, strip_y + 0x19, str_int_to_dec(row->cnt), 1);
        res_string_get(g_text_buf, name_base + level * SPELLS_PER_LEVEL + row->id);
        text_draw_clipped(strip_x, strip_y + 0x20, g_text_buf, 1, 0x44);
        cells[level * SPELLS_PER_LEVEL + row->id].memorised = row->cnt;
        gfx_page_copy_region(g_draw_page, strip_x, strip_y, 0xc, 0x64);
        return;
    }
}
/* @modular CODE2 */
/* @fragment CODE2:m13a78:7 */

#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131, lane 6.O (docs/gamepad.md 8, 9; include/engpad.h): the spell memorisation screen on the game pad - its targets
   are its own: the member buttons and "done" (the left column), the [-] and [+] of every spell shown; A clicks there, B
   clicks "done", Y marks or unmarks the highlighted spell a favourite (the spell number for the whole party, the file of
   lane 6.L: src/game/items/use.c pad_fav_spell_set) - a star after the spell's name. */
#include "engpad.h"
#include "padui.h"
extern int pad_fav_spell_is(int spell); extern void pad_fav_spell_set(int spell, int on);
static int padb_kind;
static int padb_spell(int id)
{
    int level = (id - 100) / 20, column = (id - 100) % 20 / 2, spell;
    if (id < 100 || level >= 6 || !P32_GET(g_spellbook_rows[level])) return -1;
    spell = P32_GET(g_spellbook_rows[level])[column].id;
    if (spell < 0) return -1;
    return level * 10 + spell + (padb_kind == 0 ? 0x50 : 0);
}
static int padb_targets(int *out, int max)
{
    int n = 0, k, level, column, row, col, *e;
#define PADB_PUT(id, r, c, h, w, cr, cc) do { if (n < max) { e = out + EPAD_TINTS * n++; e[0] = id; e[1] = r; e[2] = c; e[3] = h; e[4] = w; e[5] = cr; e[6] = cc; e[7] = 0; } } while (0)
    for (k = 0; k < 5; k++)
        if (k == 4 || spell_caster_slot(padb_kind, k) >= 0) PADB_PUT(k, 0, k * 0x42 + 5, 0xf, 0x30, 7, k * 0x42 + 5 + 0x18);
    for (level = 0; level < 6; level++) {
        if (!P32_GET(g_spellbook_rows[level])) continue;
        for (column = 0; column < SPELLS_PER_LEVEL && P32_GET(g_spellbook_rows[level])[column].id != -1; column++) {
            row = g_spellbook_list_pos[level].x + 0x2d + column * 12; col = g_spellbook_list_pos[level].y;
            PADB_PUT(100 + level * 20 + column * 2, row, col + 2, 11, 9, row + 6, col + 5);   /* lane 6.S: the glyphs drawn, */
            PADB_PUT(100 + level * 20 + column * 2 + 1, row, col + 0xd, 11, 10, row + 6, col + 0x11);   /* their shadow too */
        }
    }
#undef PADB_PUT
    return n;
}
static int padb_extra(unsigned pressed, int id)
{
    int spell;
    if (!(pressed & EPAD_Y) || (spell = padb_spell(id & ~1)) < 0) return 0;
    pad_fav_spell_set(spell, !pad_fav_spell_is(spell));
    return 1;
}
static int padb_overlay(int *out, int max)
{
    int n = 0, level, column, spell;
    for (level = 0; level < 6; level++) {
        if (!P32_GET(g_spellbook_rows[level])) continue;
        for (column = 0; column < SPELLS_PER_LEVEL && P32_GET(g_spellbook_rows[level])[column].id != -1 && n < max; column++) {
            if ((spell = padb_spell(100 + level * 20 + column * 2)) < 0 || !pad_fav_spell_is(spell)) continue;
            out[0] = PADOVL_STAR; out[1] = 0; out[2] = PADOVL_HIGHLIGHT; out[3] = g_spellbook_list_pos[level].y + 0x64;
            out[4] = g_spellbook_list_pos[level].x + 0x2d + column * 12 + 1; out[5] = 6; out[6] = 10; out += PADOVL_INTS; n++;
        }
    }
    return n;
}
static const struct epad_screen padb_screen = { .kind = EPAD_CLICKS, .back = EPAD_BACK_TARGET, .back_id = 4, .start_id = 100, .grid_row = -1,
                                                .targets = padb_targets, .extra = padb_extra, .overlay = padb_overlay };
#endif
/* Runs the spell memorisation list for spell users of kind `kind` (0 priest, 1 mage), starting with member
   `selected`, until another member's button (or button 4, "done") is clicked; returns that button number.
   Clicks on [-] [+] adjust the memorised counts (spellbook_adjust_count).  While no button is pressed, the mouse at
   the right or bottom edge of the screen brightens the palette (spellbook_palette_peek) and is otherwise dimmed
   (spellbook_palette_dim).  Allocates the six column tables of g_spellbook_rows and frees them on exit.  The
   other parameters are those of spellbook_draw_list. */
int spellbook_menu(int kind, int selected, int picture_res, int palette_res, struct spell_cell *cells, unsigned char *level_points, int name_base)
{
    int k, clicked, button_y, button_row;
    for (k = 0; k < 6; k++) P32_SET(g_spellbook_rows[k], eng_mem_alloc(SPELLS_PER_LEVEL * sizeof(struct LSP)));
    spellbook_draw_list(kind, selected, picture_res, palette_res, cells, level_points, name_base);
#if FIX_B1131 && !defined(__WATCOMC__)
    padb_kind = kind;
    EPAD_PUSH(&padb_screen);            /* lane 6.O: the spell list on the pad */
#endif
    for (;;) {
        if (!mouse_poll_buttons()) {
            if (pnt->mouse.y == 0x13f || pnt->mouse.x == 0x18f) spellbook_palette_peek(picture_res, palette_res);
            else spellbook_palette_dim(palette_res);
            continue;
        }
        spellbook_palette_dim(palette_res);
        if (pnt->mouse.x < 0xf) {
            button_y = pnt->mouse.y - 5;
            clicked = button_y / 0x42;
            button_row = button_y % 0x42;
            if (button_row >= 0 && button_row < 0x30 && clicked != selected) {
                if (clicked == 4) break;
                if (spell_caster_slot(kind, clicked) >= 0) break;
            }
        }
        spellbook_adjust_count(kind, pnt->mouse.x, pnt->mouse.y, picture_res, cells, level_points, name_base);
        while (mouse_poll_buttons()) ;
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    spellbook_leave_palette();
    for (k = 0; k < 6; k++) eng_mem_free(P32_GET(g_spellbook_rows[k]));
    return clicked;
}

/* Builds in g_spell_slots the number of spells per spell level (8 entries) that member `member` may memorise:
   copies row table_row of slot_table (the row of the member's class level), adds the wisdom bonus slots for
   priests (mode 0; not for paladins; only at spell levels where the cleric table has slots), or, for mages (mode 1),
   clears the spell levels from the highest one the member's intelligence allows upwards. */
void spellbook_slots_for_level(int mode, int member, int table_row, unsigned char *slot_table)
{
    int k;
    memset(g_spell_slots, 0, 8);
    memmove(g_spell_slots, slot_table + table_row * 8, 8);
    if (mode == 0) {
        if (g->party[member].cls[0] != CLASS_PALADIN) {
            for (k = 0; k < 8; k++) {
                if (g_cleric_slots[table_row * 8 + k]) g_spell_slots[k] += g_priest_bonus_by_wis[g->party[member].ability[ABIL_WIS][AB_CUR] * 8 + k];
            }
        }
    } else if (g_mage_max_level_by_int[g->party[member].ability[ABIL_INT][AB_CUR]] != 0) {
        for (k = g_mage_max_level_by_int[g->party[member].ability[ABIL_INT][AB_CUR]]; k < 8; k++) g_spell_slots[k] = 0;
    }
}

/* The priest spell memorisation screen: runs spellbook_menu for the first member who can cast priest spells, then
   for whichever member's button is clicked next, until "done" (4); the slot row is the member's class level - 1 in
   the caster slot, of the paladin table for a paladin and the cleric table otherwise; the book is the member's priest
   spell book.  Returns 1 if the screen was shown, 0 if no member casts priest spells. */
int spellbook_screen_priest(void)
{
    int member, class_row, shown = 0;
    for (member = 0; member < 4; member++) {
        class_row = spell_caster_slot(0, member);
        if (class_row >= 0) break;
    }
    if (class_row >= 0) {
        while (member != 4) {
            shown = 1;
            class_row = g->party[member].level[spell_caster_slot(0, member)] - 1;
            if (g->party[member].cls[0] == CLASS_PALADIN) spellbook_slots_for_level(0, member, class_row, g_paladin_slots);
            else spellbook_slots_for_level(0, member, class_row, g_cleric_slots);
            member = spellbook_menu(0, member, gd->res_base_hud + 0x30, 0xa, &g->party[member].priest_spell[0][0], g_spell_slots, STR_SPELL_NAMES_PRIEST);
        }
    }
    return shown;
}

/* The mage spell memorisation screen, like spellbook_screen_priest but for mage casters (slot table g_mage_slots,
   the member's mage spell book).  A member wearing the ring ITEM_RING_SPELL_SLOTS gets the level 3 slots doubled
   (g_spell_slots_l3).  Returns 1 if the screen was shown, 0 if no member casts mage spells. */
int spellbook_screen_mage(void)
{
    int member, class_row, shown = 0;
    for (member = 0; member < 4; member++) {
        class_row = spell_caster_slot(1, member);
        if (class_row >= 0) break;
    }
    if (class_row >= 0) {
        while (member != 4) {
            shown = 1;
            class_row = g->party[member].level[spell_caster_slot(1, member)] - 1;
            spellbook_slots_for_level(1, member, class_row, g_mage_slots);
            if (party_wears_ring(member, ITEM_RING_SPELL_SLOTS)) g_spell_slots_l3 <<= 1;
            member = spellbook_menu(1, member, gd->res_base_hud + 0x32, 0xb, &g->party[member].mage_spell[0][0], g_spell_slots, STR_SPELL_NAMES_MAGE);
        }
    }
    return shown;
}
