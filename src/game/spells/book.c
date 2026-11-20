/* @modular CODE2 */
#include "c2state.h"
#include "bssalign.h"
extern struct LSP *g_spellbook_rows[6];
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

/* After a level change: rebuilds the mage slot table row for the new class level (class_level, 1-based) of party
   member `member`, then clamps the memorised count (low nibble) of every known spell so the sum per spell level
   does not exceed the slots, and clamps the "left" count (high nibble) to the memorised count and to the slots.
   Spells marked SPELL_NOT_KNOWN are skipped.  The spell cells of member m start at party + 0x6a + m * MEMBER_SIZE
   (the macro below indexes them as member * MEMBER_SIZE + spell_level * 10 + spell). */
#include "chars.h"
#define g_member0_mage_spells ((struct spell_cell *)((char *)&g->party + 106)) /* STANDIN: view of the mage spell cells at member 0 (party + 0x6a), exists only to reproduce the original code generation */
extern unsigned char g_mage_slots[], g_spell_slots[]; extern int g_mage_spells_per_level[]; 
void spellbook_fit_mage_slots(int member, int class_level)
{
    int left_sum; int spell; int memorised_sum; int spell_level;
    class_level--;
    spellbook_slots_for_level(1, member, class_level, g_mage_slots);
    for (spell_level = 0; spell_level < 8; spell_level++) {
        memorised_sum = 0;
        left_sum = 0;
        for (spell = 0; spell < g_mage_spells_per_level[spell_level]; spell++) {
            if (g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised == SPELL_NOT_KNOWN) continue;
            if (memorised_sum + g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised > g_spell_slots[spell_level]) g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised = g_spell_slots[spell_level] - memorised_sum;
            memorised_sum += g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised;
            if (g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left > g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised) g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left = g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised;
            if (left_sum + g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left > g_spell_slots[spell_level]) g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left = g_spell_slots[spell_level] - left_sum;
            left_sum += g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left;
        }
    }
}

#define g_member0_class0 (*(signed char *)((char *)&g->party + 21)) /* STANDIN: view of the first class slot of member 0, exists only to reproduce the original code generation */
#define PARTY_CLASS0_BASE ((signed char *)&g_member0_class0)

/* Priest twin of spellbook_fit_mage_slots: rebuilds the slot row for the new class level (paladin or cleric
   table by the member's first class), sets the always-available cells (cell [0][7] and [0][8] of the
   priest book: the paladin knows [0][7] and, from level 4 on, [0][8]; others know [0][8]) and then clamps
   the memorised and left counts as the mage version does.
   NOTE (original behaviour): the loop bound is the mage spell count per level (g_mage_spells_per_level),
   not the priest one. */
#define g_member0_priest_spells ((struct spell_cell *)((char *)&g->party + 186)) /* STANDIN: view of the priest spell cells at member 0 (party + 0xba), exists only to reproduce the original code generation */
extern unsigned char g_paladin_slots[], g_cleric_slots[], g_spell_slots[]; extern int g_mage_spells_per_level[]; 
void spellbook_fit_priest_slots(int member, int class_level)
{
    int left_sum; int spell; int memorised_sum; int spell_level;
    class_level--;
    if (PARTY_CLASS0_BASE[member * MEMBER_SIZE] == CLASS_PALADIN) spellbook_slots_for_level(0, member, class_level, g_paladin_slots);
    else spellbook_slots_for_level(0, member, class_level, g_cleric_slots);
    if (PARTY_CLASS0_BASE[member * MEMBER_SIZE] == CLASS_PALADIN) {
        g_member0_priest_spells[member * MEMBER_SIZE + 7].memorised = 1;
        g_member0_priest_spells[member * MEMBER_SIZE + 7].left = 1;
        if (class_level < 3) {
            g_member0_priest_spells[member * MEMBER_SIZE + 8].memorised = SPELL_NOT_KNOWN;
            g_member0_priest_spells[member * MEMBER_SIZE + 8].left = SPELL_NOT_KNOWN;
        } else {
                g_member0_priest_spells[member * MEMBER_SIZE + 8].memorised = 1;
            g_member0_priest_spells[member * MEMBER_SIZE + 8].left = 1;
        }
    } else {
        g_member0_priest_spells[member * MEMBER_SIZE + 8].memorised = 1;
        g_member0_priest_spells[member * MEMBER_SIZE + 8].left = 1;
    }
    for (spell_level = 0; spell_level < 8; spell_level++) {
        memorised_sum = 0;
        left_sum = 0;
        for (spell = 0; spell < g_mage_spells_per_level[spell_level]; spell++) {
            if (g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised == SPELL_NOT_KNOWN) continue;
            if (memorised_sum + g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised > g_spell_slots[spell_level]) g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised = g_spell_slots[spell_level] - memorised_sum;
            memorised_sum += g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised;
            if (g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left > g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised) g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left = g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised;
            if (left_sum + g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left > g_spell_slots[spell_level]) g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left = g_spell_slots[spell_level] - left_sum;
            left_sum += g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left;
        }
    }
}

#undef PARTY_CLASS0_BASE
#define NB T2_NB
#define PARTY_MEMBERS ((struct party_member *)&g->party)
/* Resets the priest spell book of party member `member` for class level `class_level` (1-based): enables the
   cell [0][8] (presumably Turn Undead; it is refreshed daily by rest_party), and for each spell level either makes the
   spells available (cells marked SPELL_NOT_KNOWN become 0/0) when the cleric table has slots at that level, or
   marks them unknown when it has none.  `class_level` is 1-based. */
#pragma pack(1)
#pragma pack()
 extern unsigned char g_cleric_slots[]; extern int g_priest_spells_per_level[8];
void spellbook_init_cleric(int member, int class_level)
{
    int spell_level, spell;
    class_level--;
    PARTY_MEMBERS[member].priest_spell[0][8].memorised = 1;
    PARTY_MEMBERS[member].priest_spell[0][8].left = 1;
    for (spell_level = 0; spell_level < 8; spell_level++) {
        if (g_cleric_slots[class_level * 8 + spell_level]) {
            for (spell = 0; spell < g_priest_spells_per_level[spell_level]; spell++) {
                if (PARTY_MEMBERS[member].priest_spell[spell_level][spell].memorised == SPELL_NOT_KNOWN) {
                    PARTY_MEMBERS[member].priest_spell[spell_level][spell].memorised = 0;
                    PARTY_MEMBERS[member].priest_spell[spell_level][spell].left = 0;
                }
            }
        } else {
            for (spell = 0; spell < g_priest_spells_per_level[spell_level]; spell++) {
                if (PARTY_MEMBERS[member].priest_spell[spell_level][spell].memorised != SPELL_NOT_KNOWN) {
                    PARTY_MEMBERS[member].priest_spell[spell_level][spell].memorised = SPELL_NOT_KNOWN;
                    PARTY_MEMBERS[member].priest_spell[spell_level][spell].left = SPELL_NOT_KNOWN;
                }
            }
        }
    }
}

#undef PARTY_MEMBERS
#undef NB
#pragma pack()
#define PRIEST_CELLS ((struct spell_cell *)g_member0_priest_spells)
/* Initialises the priest spell book of paladin member `member` for paladin level `paladin_level` (1-based): enables
   Lay on Hands (cell [0][7], spell number PRIEST_SPELL(1, 7)) and from level 4 on cell [0][8]; for each spell level
   the cells become available (0/0) when the paladin table has slots there, or unknown when it has none. */
 extern unsigned char g_paladin_slots[]; extern int g_priest_spells_per_level[];
void spellbook_init_paladin(int member, int paladin_level)
{
    int spell_level, spell;
    paladin_level--;
    PRIEST_CELLS[member * MEMBER_SIZE + 7].memorised = 1;
    PRIEST_CELLS[member * MEMBER_SIZE + 7].left = 1;
    if (paladin_level >= 3) {
        PRIEST_CELLS[member * MEMBER_SIZE + 8].memorised = 1;
        PRIEST_CELLS[member * MEMBER_SIZE + 8].left = 1;
    }
    for (spell_level = 0; spell_level < 8; spell_level++) {
        if (g_paladin_slots[paladin_level * 8 + spell_level]) {
            for (spell = 0; spell < g_priest_spells_per_level[spell_level]; spell++)
                if (PRIEST_CELLS[member * MEMBER_SIZE + spell_level * 10 + spell].memorised == SPELL_NOT_KNOWN) {
                    PRIEST_CELLS[member * MEMBER_SIZE + spell_level * 10 + spell].memorised = 0;
                    PRIEST_CELLS[member * MEMBER_SIZE + spell_level * 10 + spell].left = 0;
                }
        } else {
            for (spell = 0; spell < g_priest_spells_per_level[spell_level]; spell++)
                if (PRIEST_CELLS[member * MEMBER_SIZE + spell_level * 10 + spell].memorised != SPELL_NOT_KNOWN) {
                    PRIEST_CELLS[member * MEMBER_SIZE + spell_level * 10 + spell].memorised = SPELL_NOT_KNOWN;
                    PRIEST_CELLS[member * MEMBER_SIZE + spell_level * 10 + spell].left = SPELL_NOT_KNOWN;
                }
        }
    }
}
/* @modular CODE2 */
#undef PRIEST_CELLS
extern void text_draw_centred(int, int, int, char *, int), gfx_page_show(int), gfx_page_show_with_item(int, short, unsigned char);
extern int mouse_poll_buttons(void), eng_key_peek(void); extern int g_draw_page; extern short g_held_item; extern unsigned char g_held_item_flag;
#include "world.h"
#include "world.h"
int abs(int);
#pragma intrinsic(abs)
#define NB T8_NB
#define PARTY_MEMBERS ((struct party_member *)&g->party)
#pragma pack(1)
#pragma pack()
#undef PARTY_MEMBERS
#undef NB
#pragma pack()
#define PRIEST_CELLS ((struct spell_cell *)g_member0_priest_spells)
   extern unsigned char g_portrait_dirty;
#undef PRIEST_CELLS
#include <stdio.h>
#include <string.h>
#include "records.h"
#define PARTY_MEMBERS ((struct party_member *)&g->party)
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty)
extern void res_string_get(char *, int);
extern char g_text_buf[];
/* @fragment CODE2:m13a78:5 */

#undef PARTY_MEMBERS
#undef g_portrait_dirty

/* Which class slot (0-2) of party member `member` casts spells of the given kind (kind 0 priest, kind 1 mage), or
   -1 when none.  A member who cannot act (MEMBER_CANNOT_ACT bits set in the status word) casts nothing.  A
   paladin counts as a priest caster from level 9 on (AD&D: paladins gain priest spells at level 9); that
   is only checked for class slot 0, whose class level is the short at +0x20. */
#include "chars.h"

#define CB(i, o) (*(signed char *)(CHAR_REC(i) + (o)))
#define CW(i, o) (*(short *)(CHAR_REC(i) + (o)))
int spell_caster_slot(int kind, int member)
{
    if ((*(unsigned short *)(CHAR_REC(member) + 0x10) & MEMBER_CANNOT_ACT) == 0) {
        if (kind == 0) {
            if (CB(member, 0x15) == CLASS_CLERIC) return 0;
            if (CB(member, 0x16) == CLASS_CLERIC) return 1;
            if (CB(member, 0x17) == CLASS_CLERIC) return 2;
            if (CB(member, 0x15) == CLASS_PALADIN && CW(member, 0x20) >= 9) return 0;
        } else {
            if (CB(member, 0x15) == CLASS_MAGE) return 0;
            if (CB(member, 0x16) == CLASS_MAGE) return 1;
            if (CB(member, 0x17) == CLASS_MAGE) return 2;
        }
    }
    return -1;
}

#undef CB
#undef CW
/* Draws the spell memorisation list for the spell users of kind `kind` (0 priest, 1 mage) of the party: the
   party member buttons at the left (member `selected` highlighted, button 4 = "done"), then for each of the six
   spell levels its number, the points available (level_points) and every known spell of the member's book
   `cells` with its memorised count and [-] [+] buttons; the picture resource picture_res is the background
   and palette_res the palette, which is faded in.  name_base is the string resource number of the first spell
   name.  The visible columns are remembered in g_spellbook_rows (spell index and memorised count per column) for
   spellbook_adjust_count.  Ends by showing the page and fading the palette in. */
struct LBOX { int x, y; };
struct LSP { signed char id, cnt; };
extern int sprintf(char *, const char *, ...);
extern void *memset(void *, int, unsigned);
extern void text_set_colour(unsigned char *), pal_fade_out(unsigned char *, int, int, int, int, int), pal_fade_in(unsigned char *, int, int, int, int, int);
extern void pal_load(unsigned char *, int, char *, char *, int);
extern void text_draw_centred(int, int, int, char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_clipped(int, int, char *, int, int), res_string_get(char *, int), gfx_sprite_remap(int, unsigned char *, unsigned char *);
extern void gfx_page_show_with_item(int, short, unsigned char); extern char *str_int_to_dec(int);
#pragma aux gfx_sprite_remap modify [eax ebx ecx edx esi edi];
extern struct LSP *g_spellbook_rows[6];
extern struct LBOX g_spellbook_list_pos[];
extern int g_priest_spells_per_level[1][8], g_draw_page; extern char *g_res_base_hud; /* STANDIN: one char * declaration for the whole module (options_drag_palette needs a pointer-typed memory node); the int uses cast it; exists only to reproduce the original code generation */
extern unsigned char g_palette[], g_cursor_shapes[];
extern char g_text_buf[], *g_spell_level_fmt, *g_spell_max_fmt, *g_done; extern short g_held_item;
void spellbook_draw_list(int kind, int selected, int picture_res, int palette_res, struct spell_cell *cells, unsigned char *level_points, int name_base)
{
    unsigned char black[3] = { 0, 0, 0 };
    int cell_base;
    int h0; /* STANDIN: helper whose only role is to perturb the compiler's temporary ordering; its stores are deleted as dead code; exists only to reproduce the original code generation */
    int list_x;
    int spell;
    int column;
    int level;
    int k;
    int list_y;

    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    g_ui_colour_map[0x1b] = 0xf1;
    g_ui_colour_map[0] = 0xf0;
    text_set_colour(g_ui_colour_map);
    gfx_draw_resource_picture(0, 0, picture_res, 0);
    gfx_draw_resource_picture(0xc8, 0, picture_res + 1, 0);
    for (k = 0; k < 5; k++) {
        if (k == 4 || spell_caster_slot(kind, k) >= 0) {
            gfx_draw_res(k == selected, 0, k * 0x42 + 5, (int)g_res_base_hud + 0x4a + kind, 0);
            if (k == 4) text_draw_centred((k != selected) + 1, k * 0x42 + 6, 0x30, g_done, 1);
            else text_draw_centred((k != selected) + 1, k * 0x42 + 6, 0x30, CHAR_REC(k), 1);
        }
    }
    for (level = 0; level < 6; level++) {
        memset(g_spellbook_rows[level], -1, 0x14);
        cell_base = level * 10;
        list_x = g_spellbook_list_pos[level].x;
        list_y = g_spellbook_list_pos[level].y;
        h0 = list_x; h0 = level; /* STANDIN: two dead stores into the helper; exist only to reproduce the original code generation */
        sprintf(g_text_buf, g_spell_level_fmt, level + 1);
        text_draw_centred(list_x + 2, list_y, 0x64, g_text_buf, 1);
        sprintf(g_text_buf, g_spell_max_fmt, *(unsigned char *)((int)level_points + level)); /* STANDIN: the int-class sum for level_points[level] steers the temporary ordering; exists only to reproduce the original code generation */
        text_draw_centred(list_x + 0xe, list_y, 0x64, g_text_buf, 1);
        list_x += 0x2d;
        for (spell = column = 0; spell < g_priest_spells_per_level[kind][level]; spell++) {
            h0 = level; h0 = list_y; /* STANDIN: two dead stores into the helper inside the inner loop; exist only to reproduce the original code generation */
            if (cells[cell_base + spell].memorised == SPELL_NOT_KNOWN) continue;
            text_draw_at(list_x + column * 0xc, list_y + 2, "[-] [+]", 1);
            text_draw_at(list_x + column * 0xc, list_y + 0x19, str_int_to_dec(cells[cell_base + spell].memorised), 1);
            res_string_get(g_text_buf, name_base + level * 10 + spell);
            text_draw_clipped(list_x + column * 0xc, list_y + 0x20, g_text_buf, 1, 0x44);
            g_spellbook_rows[level][column].id = spell;
            g_spellbook_rows[level][column].cnt = cells[cell_base + spell].memorised;
            column++;
        }
        list_x = h0; list_y = spell; list_y = level; /* STANDIN: dead stores (list_x and list_y are reloaded at the loop top) that steer the temporary ordering; exists only to reproduce the original code generation */
    }
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    pal_load(g_palette, 0, (char *)palette_res, "COLORS.", 0x100);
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
    gfx_sprite_remap(0, g_ui_colour_map, g_cursor_shapes);
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
    pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
}
#define text_set_colour ((void (*)(int))text_set_colour) /* STANDIN: retypes text_set_colour for the calls below; exists only to reproduce the original code generation */
#define pal_fade_out ((void (*)(unsigned char *, int, int, int, int, int))pal_fade_out) /* STANDIN: retypes pal_fade_out; exists only to reproduce the original code generation */
/* Leaves the spell screens: fades the palette out and clears it, then undoes the colour remapping of
   spellbook_draw_list for the cursor shapes (the special entries 0xf0-0xff and 0xed-0xef are mapped back to the
   normal UI colours), makes the colour map the identity again and resets the text colour. */
void *memset(void *, int, unsigned);
extern void gfx_sprite_remap(int, unsigned char *, unsigned char *);
extern unsigned char g_palette[], g_cursor_shapes[];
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
    gfx_sprite_remap(0, g_ui_colour_map, g_cursor_shapes);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    text_set_colour(0);
}

#undef text_set_colour
#undef pal_fade_out
/* Handles a click at (click_x, click_y) on the spell list of kind `kind` (0 priest, 1 mage): when it hits the [-]
   or [+] of a visible spell, raises or lowers that spell's memorised count by one, within the points of its
   spell level (level_points) and never below 0, redraws the spell's column strip (picture_res is the
   background picture of the spell screen; its left or right half is copied back under the strip) and stores the new count in the member's book (cells).  name_base is the string
   resource number of the first spell name. */
struct LBOX2 { int x, y; }; /* STANDIN: second spelling of struct LBOX, exists only to reproduce the original code generation */
struct LSP2 { signed char id, cnt; }; /* STANDIN: second spelling of struct LSP (id = spell index in the book, cnt = memorised count), exists only to reproduce the original code generation */
#define g_spellbook_list_pos ((struct LBOX2 *)g_spellbook_list_pos) /* STANDIN: retypes the list positions; exists only to reproduce the original code generation */
#define g_spellbook_rows ((struct LSP2 **)g_spellbook_rows) /* STANDIN: retypes the column tables; exists only to reproduce the original code generation */
#define g_priest_spells_per_level ((int (*)[8])g_priest_spells_per_level) /* STANDIN: retypes the spell counts as a 2-D array; exists only to reproduce the original code generation */
extern void gfx_set_clip(int, int, int, int), gfx_draw_picture_part_clip(int, int, int, int, int); extern int res_get(int, int);
void spellbook_adjust_count(int kind, int click_x, int click_y, int picture_res, struct spell_cell *cells, unsigned char *level_points, int name_base)
{
    int column; int visible_column; int used_points; int cell_base; int level; int delta;

    for (level = 0; level < 6; level++) {
        cell_base = level * 10;
        if (click_x <= g_spellbook_list_pos[level].x + 0x2d || click_x >= g_spellbook_list_pos[level].x + 0xa5) continue;
        delta = 0;
        if (click_y >= g_spellbook_list_pos[level].y + 2 && click_y <= g_spellbook_list_pos[level].y + 9) delta = -1;
        if (click_y >= g_spellbook_list_pos[level].y + 0xd && click_y <= g_spellbook_list_pos[level].y + 0x15) delta = 1;
        if (delta == 0) continue;
        visible_column = click_x - (g_spellbook_list_pos[level].x + 0x2d);
        visible_column /= 12;
        if (g_spellbook_rows[level][visible_column].id == -1) continue;
        used_points = 0;
        for (column = 0; column < g_priest_spells_per_level[kind][level]; column++)
            if (g_spellbook_rows[level][column].id != -1) used_points += g_spellbook_rows[level][column].cnt;
        if (used_points + delta > level_points[level]) continue;
        if (delta == -1 && g_spellbook_rows[level][visible_column].cnt == 0) return;
        g_spellbook_rows[level][visible_column].cnt += delta;
        click_x = g_spellbook_list_pos[level].x + 0x2d + visible_column * 12;
        click_y = g_spellbook_list_pos[level].y;
        gfx_set_draw_page(g_draw_page);
        gfx_set_clip(click_x, click_y + 1, click_x + 0xc, click_y + 0x62);
        if (level < 3) gfx_draw_picture_part_clip(click_x, 0, click_x, 0xc, res_get(picture_res, 0));
        else gfx_draw_picture_part_clip(click_x, 0, click_x - 0xc8, 0xc, res_get(picture_res + 1, 0));
        gfx_set_clip(0, 0, 0x18f, 0x13f);
        text_draw_at(click_x, click_y + 2, "[-] [+]", 1);
        text_draw_at(click_x, click_y + 0x19, str_int_to_dec(g_spellbook_rows[level][visible_column].cnt), 1);
        res_string_get(g_text_buf, name_base + cell_base + g_spellbook_rows[level][visible_column].id);
        text_draw_clipped(click_x, click_y + 0x20, g_text_buf, 1, 0x44);
        cells[cell_base + g_spellbook_rows[level][visible_column].id].memorised = g_spellbook_rows[level][visible_column].cnt;
        gfx_page_copy_region(g_draw_page, click_x, click_y, 0xc, 0x64);
        return;
    }
}
/* @modular CODE2 */
#undef g_spellbook_list_pos
#undef g_spellbook_rows
#undef g_priest_spells_per_level
#define pal_load ((void (*)(void *, int, int, char *, int))pal_load) /* STANDIN: retypes pal_load; exists only to reproduce the original code generation */
extern void gfx_page_show(int), gfx_set_palette(void *);
extern unsigned char g_spellbook_palette_bright, g_palette[]; extern int g_draw_page;
void spellbook_palette_peek(int picture_res, int palette_res);
#undef pal_load
#define gfx_page_show_with_item ((void (*)(int, int, int))gfx_page_show_with_item) /* STANDIN: retypes gfx_page_show_with_item; exists only to reproduce the original code generation */
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette) /* STANDIN: retypes gfx_set_palette; exists only to reproduce the original code generation */
#define pal_blend_toward ((void (*)(unsigned char *, int, int, int, int, unsigned char *))pal_blend_toward) /* STANDIN: retypes pal_blend_toward; exists only to reproduce the original code generation */
#define pal_load ((void (*)(unsigned char *, int, int, char *, int))pal_load) /* STANDIN: retypes pal_load; exists only to reproduce the original code generation */
extern unsigned char g_spellbook_palette_bright, g_palette[], g_held_item_flag; extern short g_held_item; extern int g_draw_page;
void spellbook_palette_dim(int palette_res);
/* @fragment CODE2:m13a78:7 */

#undef gfx_page_show_with_item
#undef gfx_set_palette
#undef pal_blend_toward
#undef pal_load
#define g_spellbook_rows ((void **)g_spellbook_rows) /* STANDIN: retypes the column tables; exists only to reproduce the original code generation */
#define spellbook_draw_list ((void (*)(int, int, int, int, int, int, int))spellbook_draw_list) /* STANDIN: retypes spellbook_draw_list (pointer arguments passed as int); exists only to reproduce the original code generation */
#define spellbook_adjust_count ((void (*)(int, int, int, int, int, int, int))spellbook_adjust_count) /* STANDIN: retypes spellbook_adjust_count (pointer arguments passed as int); exists only to reproduce the original code generation */
/* Runs the spell memorisation list for spell users of kind `kind` (0 priest, 1 mage), starting with member
   `selected`, until another member's button (or button 4, "done") is clicked; returns that button number.
   Clicks on [-] [+] adjust the memorised counts (spellbook_adjust_count).  While no button is pressed, the mouse at
   the right or bottom edge of the screen brightens the palette (spellbook_palette_peek) and is otherwise dimmed
   (spellbook_palette_dim).  Allocates the six column tables of g_spellbook_rows and frees them on exit.  The
   other parameters are those of spellbook_draw_list (cells and level_points are passed as addresses). */
extern void *eng_mem_alloc(int); extern void eng_mem_free(void *);

 extern short g_mouse, g_mouse_col;
int spellbook_menu(int kind, int selected, int picture_res, int palette_res, int cells, int level_points, int name_base)
{
    int k, clicked, button_y, button_row, click_x;
    for (k = 0; k < 6; k++) g_spellbook_rows[k] = eng_mem_alloc(0x14);
    spellbook_draw_list(kind, selected, picture_res, palette_res, cells, level_points, name_base);
    for (;;) {
        if (!mouse_poll_buttons()) {
            if (g_mouse_col == 0x13f || g_mouse == 0x18f) spellbook_palette_peek(picture_res, palette_res);
            else spellbook_palette_dim(palette_res);
            continue;
        }
        spellbook_palette_dim(palette_res);
        if (g_mouse < 0xf) {
            button_y = g_mouse_col - 5;
            clicked = button_y / 0x42;
            button_row = button_y % 0x42;
            if (button_row >= 0 && button_row < 0x30 && clicked != selected) {
                if (clicked == 4) break;
                if (spell_caster_slot(kind, clicked) >= 0) break;
            }
        }
        click_x = g_mouse;
        spellbook_adjust_count(kind, click_x, g_mouse_col, picture_res, cells, level_points, name_base);
        while (mouse_poll_buttons()) ;
    }
    spellbook_leave_palette();
    for (k = 0; k < 6; k++) eng_mem_free(g_spellbook_rows[k]);
    return clicked;
}

#undef g_spellbook_rows
#undef spellbook_draw_list
#undef spellbook_adjust_count
/* Builds in g_spell_slots the number of spells per spell level (8 entries) that member `member` may memorise:
   copies row table_row of slot_table (the row of the member's class level), adds the wisdom bonus slots for
   priests (mode 0; not for paladins; only at spell levels where the cleric table has slots), or, for mages (mode 1),
   clears the spell levels from the highest one the member's intelligence allows upwards. */
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];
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

#include "chars.h"
#define g_spellbook_rows ((void **)g_spellbook_rows) /* STANDIN: retypes the column tables; exists only to reproduce the original code generation */
extern void *eng_mem_alloc(int); extern void eng_mem_free(void *);

 extern short g_mouse, g_mouse_col;

void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];

/* The priest spell memorisation screen: runs spellbook_menu for the first member who can cast priest spells
   (class_row first holds that member's caster slot, then the row of the slot table = class level - 1), then for
   whichever member's button is clicked next, until "done" (4).  The slot table is the paladin one for a paladin
   and the cleric one otherwise; the book is the priest spell book (+0xba of the member record).  Returns 1 if the
   screen was shown, 0 if no member casts priest spells. */
extern unsigned char g_paladin_slots[], g_cleric_slots[], g_spell_slots[]; extern char *g_res_base_hud;
#define CB(i, o) (*(signed char *)(CHAR_REC(i) + (o)))
#define CW(i, o) (*(short *)(CHAR_REC(i) + (o)))
int spellbook_screen_priest(void)
{
    int member, class_row, shown = 0;
    for (member = 0; 4 > member; member = member + 1) { class_row = spell_caster_slot(0, member); if (class_row >= 0) break; } /* STANDIN: operands spelled `4 > member` and `member = member + 1`, exists only to reproduce the original code generation */
    if (0 <= class_row) { /* STANDIN: operands spelled `0 <= class_row`, exists only to reproduce the original code generation */
        while (member != 4) {
            shown = 1;
            class_row = *(short *)(CHAR_REC(member) + 0x20 + spell_caster_slot(0, member) * 2) - 1;
            if (CB(member, 0x15) == CLASS_PALADIN) spellbook_slots_for_level(0, member, class_row, g_paladin_slots);
            else spellbook_slots_for_level(0, member, class_row, g_cleric_slots);
            member = spellbook_menu(0, member, (int)g_res_base_hud + 0x30, 0xa, (int)(CHAR_REC(member) + 0xba), (int)g_spell_slots, STR_SPELL_NAMES_PRIEST);
        }
    }
    return shown;
}

extern void *eng_mem_alloc(int); extern void eng_mem_free(void *);

 extern short g_mouse, g_mouse_col;

extern int party_wears_ring(int, int); extern unsigned char g_mage_slots[], g_spell_slots_l3;
/* The mage spell memorisation screen, like spellbook_screen_priest but for mage casters (slot table g_mage_slots,
   mage spell book at +0x6a of the member record).  A member wearing the ring ITEM_RING_SPELL_SLOTS gets the level 3
   slots doubled (g_spell_slots_l3).  Returns 1 if the screen was shown, 0 if no member casts mage spells. */
int spellbook_screen_mage(void)
{
    int member, class_row, shown = 0;
    for (member = 0; member < 4; member += 1) { class_row = spell_caster_slot(1, member); if (0 <= class_row) break; } /* STANDIN: `member += 1` and operands spelled `0 <= class_row`, exists only to reproduce the original code generation */
    if (class_row >= 0) {
        while (4 != member) { /* STANDIN: operands spelled `4 != member`, exists only to reproduce the original code generation */
            shown = 1;
            class_row = *(short *)(CHAR_REC(member) + 0x20 + spell_caster_slot(1, member) * 2) - 1;
            spellbook_slots_for_level(1, member, class_row, g_mage_slots);
            if (party_wears_ring(member, ITEM_RING_SPELL_SLOTS)) g_spell_slots_l3 <<= 1;
            member = spellbook_menu(1, member, (int)g_res_base_hud + 0x32, 0xb, (int)(CHAR_REC(member) + 0x6a), (int)g_spell_slots, STR_SPELL_NAMES_MAGE);
        }
    }
    return shown;
}
