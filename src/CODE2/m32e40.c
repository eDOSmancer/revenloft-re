#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char g_spell_list_tail[6095];
char g_spell_list[33];
/* BSS end */
#include "codes.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2party.h"
#include "c2spbook.h"
#include "c2world.h"
/* Party spell panel, class levels, giving items to members and thrown items.
   The spell panel (one per pair of members, drawn at the bottom of the screen) lists the spells a member has
   memorised, six lines at a time with level tabs, and casts the one that is clicked.
   Thrown items are floor items that fly: thrown_item_launch creates one, thrown_item_step moves it.
   Entry points: spellpanel_draw, spellpanel_build_list, spellpanel_toggle, spellpanel_click, member_give_item,
   thrown_item_throw, thrown_item_step, missile_step, party_class_level, hud_draw_caster_icon. */

/* Spell panel list layout: 2 panels of up to 90 lines of 0x22 bytes (see struct spellpanel_line). */
#define SPELLPANEL_LINES      90
#define SPELLPANEL_LINE_SIZE  0x22
#define SPELLPANEL_SIZE       0xbf4
#define SPELLPANEL_VISIBLE    6             /* lines shown at a time; also the scroll step */
#define SPELLPANEL_ROW        0x136         /* screen row of the panel picture */
#define SPELLPANEL_COL_LEFT   2             /* screen column of the panel of members 0 and 1 */
#define SPELLPANEL_COL_RIGHT  0xd5          /* ... and of members 2 and 3 */
#define SPELLPANEL_BUSY_TICKS 0x40          /* game ticks the panel stays greyed out after a cast */
#define SPELLS_PER_LEVEL      10
#define PRIEST_SPELL_BASE     0x50          /* spell number of the first priest spell (mage spells are 0 .. 0x4f) */
#define SPELL_NAME_STRING        0x42       /* string id of the name of spell number 0 (a mage spell) */
#define SPELL_NAME_STRING_PRIEST 0x92       /* string id of the name of the first priest spell */
#define ANGLE_FULL            0x168         /* degrees in a circle; directions are degrees */
#define ANGLE_HALF            0xb4
#define ANGLE_SECTOR          0x2d          /* 8 facings of the sprites, 45 degrees each */
#define ANGLE_HALF_SECTOR     0x16
#define FLOOR_ITEM_MAX        300           /* capacity of the floor item list */
#define ITEM_FIERY_OIL        0x41          /* OIL OF FIERY BURNING: explodes where it lands */
#define ITEM_RETURNING_AXE    0x57          /* AXE OF HURLING: flies back to the thrower */
#define ITEM_RETURNING_DAGGER 0x59          /* DAGGER OF THROWING: flies back to the thrower */

#include "chars.h"
/* Level of party member `member` in class `class_id` (one of the member's three class slots); 1 when the member
   does not have the class. */
int party_class_level(int class_id, int member)
{
    if (CH_CLASS_S(member) == class_id) return CH_LVLIDX(member);
    if (g_party[member].cls[1] == class_id) return g_party[member].level[1];
    if (g_party[member].cls[2] == class_id) return g_party[member].level[2];
    return 1;
}

#include "world.h"
/* Missile record seen through its fields: 16.16 row and column, direction in degrees, map cell, state bits. */
struct missile_view { int row, col, dir; short cell; short pad; int pad2; unsigned short unk_bit0 : 1, state : 2, rest : 13; };
extern void move_step_vector(int *, int *, int, int), missile_hit_party(struct missile_view *, int), missile_play_sound(struct missile_view *); extern short move_can_stand_at(int, int, int); extern int missile_hit_monsters(struct missile_view *, int);

/* Move missile `missile` one step (0xc000 = 0.75 cell) along its direction and update its map cell. When the new
   position cannot be stood on (wall, obstacle) the missile ends: with `hits_party` set it first hurts the party,
   then it hits the monsters there (state 1 = used up when it hit nothing or `hits_party`), and its impact sound
   plays. */
void missile_step(struct missile_view *missile, int hits_party)
{
    int d_row, d_col; short row_offset;
    move_step_vector(&d_col, &d_row, 0xc000, missile->dir);
    missile->row += d_row;
    row_offset = ((short *)missile)[1] * B00075618_b1.width;
    missile->col += d_col;
    missile->cell = row_offset + ((short *)missile)[3];
    if (move_can_stand_at(missile->row, missile->col, 0x190) == 0) {
        if (hits_party) missile_hit_party(missile, 1);
        missile->state = missile_hit_monsters(missile, 1) == 0;
        if (hits_party) missile->state = 1;
        missile_play_sound(missile);
    }
}

#include "chars.h"
extern void gfx_draw_res_remap(int, int, int, int, int, void *);
#define g_member0_flags (g_party[0].status)
 extern unsigned char g_status_tint_0_2[]; extern int g_res_base_hud, g_palette_set;
#define CASTER_BITS(member) (g_party[member].caster)
/* Draw the caster class icon of party member `member` on the status bar, recoloured with row `tint_row` of the
   status tint table (the highlight for the member whose spell panel is open, the status colour otherwise).
   Nothing for members who are gone and for members without spells. Icons: 0 mage, 1 priest, 2 mage and priest,
   3 paladin. */
void hud_draw_caster_icon(int member, int tint_row)
{
    int icon = -1, col;
    if (!(*(unsigned short *)((char *)&g_member0_flags + member * MEMBER_SIZE) & MEMBER_GONE)) {
        if (CASTER_BITS(member) == CASTER_PRIEST) icon = 1;
        if (CASTER_BITS(member) == CASTER_MAGE) icon = 0;
        if (CASTER_BITS(member) == (CASTER_PRIEST | CASTER_MAGE)) icon = 2;
        if (CASTER_BITS(member) == CASTER_PALADIN) icon = 3;
        if (icon != -1) {
            col = (member % 2) * 53 + (member / 2) * 211;
            gfx_draw_res_remap(icon, 0x113, col + 0x15, g_res_base_hud + 0x1f + g_palette_set, 0, g_status_tint_0_2 + (tint_row << 8));
        }
    }
}

#undef CASTER_BITS
extern void text_set_colour(unsigned char *), text_draw_at(int, int, char *, int);

extern int g_spellpanel_member[], g_spellpanel_count[], g_spellpanel_busy_until[], g_res_base_hud;
#define g_member0_spell_level ((unsigned char *)((char *)&g_party + 303)) /* STANDIN: view, g_party + 0x12f */
#define g_member0_spell_top ((unsigned char *)((char *)&g_party + 304)) /* STANDIN: view, g_party + 0x130 */
extern unsigned char g_status_tint_0_2[], g_status_tint_3[], g_spell_list_tail[6095], g_spellpanel_open[]; extern char g_spell_list[33];
/* Draw spell panel `panel` (0: members 0 and 1, left; 1: members 2 and 3, right): the caster icons of the two
   members of the pair (the panel's member highlighted), the panel picture with the level tab marker, and up to
   six spell names from the member's scroll position (mage spells in tint 3, all names greyed while the panel is
   busy after a cast). With `copy_to_screen` the panel region is copied to the shown page. Marks the panel drawn
   (open state 1). */
void spellpanel_draw(int panel, int copy_to_screen)
{
    int row, col, member, level_shown, first_shown, k;
    if (!panel) {
        row = SPELLPANEL_ROW;
        col = SPELLPANEL_COL_LEFT;
    } else {
        row = SPELLPANEL_ROW;
        col = SPELLPANEL_COL_RIGHT;
    }
    member = g_spellpanel_member[panel];
    level_shown = g_member0_spell_level[member * MEMBER_SIZE];
    first_shown = g_member0_spell_top[member * MEMBER_SIZE];
    hud_draw_caster_icon(member, 4);
    member ^= 1;
    hud_draw_caster_icon(member, party_status_icon(member));
    gfx_draw_resource_picture(row, col, g_res_base_hud + 0x15 + g_palette_set, 0);
    gfx_draw_res(level_shown, row + 3, level_shown * 16 + (col + 8), g_res_base_hud + 0x1a + g_palette_set, 0);
    row += 0x11;
    for (k = 0; k < SPELLPANEL_VISIBLE; k++) {
        if (first_shown + k == g_spellpanel_count[panel]) break;
        if (g_spellpanel_busy_until[panel]) text_set_colour(g_status_tint_0_2);
        else if (!g_spell_list_tail[(first_shown + k) * SPELLPANEL_LINE_SIZE + panel * SPELLPANEL_SIZE]) text_set_colour(g_status_tint_3);
        text_draw_at(row, col + 10, g_spell_list + panel * SPELLPANEL_SIZE + (first_shown + k) * SPELLPANEL_LINE_SIZE, 1);
        row += 0xb;
        text_set_colour(0);
    }
    if (copy_to_screen) gfx_page_copy_region(g_draw_page, 0x113, col, 0x78, 0x70);
    g_spellpanel_open[panel] = 1;
}

#define g_spell_list ((struct spell_line_view (*)[SPELLPANEL_LINES])g_spell_list)

extern void res_string_get(char *, int);
extern int g_spellpanel_count[];
#define g_member0_race ((unsigned char *)((char *)&g_party + 20)) /* STANDIN: view, g_party + 0x14 */

#define g_member0_mage_spells ((struct spell_cell *)((char *)&g_party + 106)) /* STANDIN: view, g_party + 0x6a */
#define g_member0_priest_spells ((struct spell_cell *)((char *)&g_party + 186)) /* STANDIN: view, g_party + 0xba */

#define g_member0_armour ((short *)((char *)&g_party + 96)) /* STANDIN: view, g_party + 0x60 */

/* One line of a spell panel list (same layout as struct spellpanel_line). */
struct spell_line_view { char name[0x1e]; unsigned char level, slot, member, kind; };

/* Build the spell list of panel member/2 from the spells member `member` has memorised at spell level `level`
   (0-based): first the mage spells, then the priest spells, one line per memorised copy that is still left, each
   with its name, level, slot, member and kind (0 mage, 1 priest). A member in body armour can only cast mage spells
   when an elf wears elven chain. */
void spellpanel_build_list(int member, int level)
{
    int k, race, copies, armour_item, mage_allowed, panel; /* STANDIN: declaration order and the temporaries race / armour_item, only to reproduce the original register and stack-slot allocation */
    panel = member / 2;
    g_spellpanel_count[panel] = 0;
    mage_allowed = 1;
    if (party_wears_body_armour(member)) {
        race = g_member0_race[member * MEMBER_SIZE]; /* STANDIN: race byte through a named temporary, to reproduce the original code generation */
        if (race != RACE_ELF || !item_is_elven_chain(armour_item = *(short *)((char *)g_member0_armour + member * MEMBER_SIZE))) mage_allowed = 0; /* STANDIN: the armour item through a named temporary, to reproduce the original code generation */
    }
    for (k = 0; k < SPELLS_PER_LEVEL; k++) {
        if (mage_allowed && (copies = g_member0_mage_spells[member * MEMBER_SIZE + level * SPELLS_PER_LEVEL + k].memorised) != 0xf) {
            for (copies = g_member0_mage_spells[member * MEMBER_SIZE + level * SPELLS_PER_LEVEL + k].left; copies; copies--) {
                res_string_get(g_spell_list[panel][g_spellpanel_count[panel]].name, level * SPELLS_PER_LEVEL + SPELL_NAME_STRING + k);
                g_spell_list[panel][g_spellpanel_count[panel]].kind = 0;
                g_spell_list[panel][g_spellpanel_count[panel]].level = level;
                g_spell_list[panel][g_spellpanel_count[panel]].slot = k;
                g_spell_list[panel][g_spellpanel_count[panel]].member = member;
                g_spellpanel_count[panel]++;
            }
        }
        if ((copies = g_member0_priest_spells[member * MEMBER_SIZE + level * SPELLS_PER_LEVEL + k].memorised) != 0xf) {
            for (copies = g_member0_priest_spells[member * MEMBER_SIZE + level * SPELLS_PER_LEVEL + k].left; copies; copies--) {
                res_string_get(g_spell_list[panel][g_spellpanel_count[panel]].name, level * SPELLS_PER_LEVEL + SPELL_NAME_STRING_PRIEST + k);
                g_spell_list[panel][g_spellpanel_count[panel]].kind = 1;
                g_spell_list[panel][g_spellpanel_count[panel]].level = level;
                g_spell_list[panel][g_spellpanel_count[panel]].slot = k;
                g_spell_list[panel][g_spellpanel_count[panel]].member = member;
                g_spellpanel_count[panel]++;
            }
        }
    }
}

#undef g_spell_list
#include "chars.h"

extern unsigned char g_spellpanel_open[], g_portrait_dirty[], g_portrait_dirty_1[]; extern int g_spellpanel_member[], g_spellpanel_busy_until[];
/* Open or close the spell panel of party member `member`: closing when the panel already shows this member (the
   portraits are redrawn), otherwise opening it with the spell list of the level the member last viewed. Only for
   living members who can cast spells. */
void spellpanel_toggle(int member)
{
    int panel = member / 2;
    if (*(unsigned short *)(CHAR_REC(member) + 0x10) < MEMBER_DEAD && *(unsigned char *)(CHAR_REC(member) + 0x131)) {
        if (g_spellpanel_open[panel] && member == g_spellpanel_member[panel]) {
            g_portrait_dirty[panel * 2] = 1;
            g_spellpanel_open[panel] = 0;
            g_portrait_dirty_1[panel * 2] = 1;
            return;
        }
        g_spellpanel_member[panel] = member;
        g_spellpanel_busy_until[panel] = 0;
        spellpanel_build_list(member, *(unsigned char *)(CHAR_REC(member) + 0x12f));
        g_spellpanel_open[panel] = 2;
    }
}

#include <string.h>
#include <stdio.h>
#include "records.h"
#define PARTY_MEMBERS ((struct party_member *)&g_party)
#define g_spell_list ((struct spellpanel_line (*)[SPELLPANEL_LINES])g_spell_list)

extern int g_spellpanel_member[], g_spellpanel_count[], g_spellpanel_busy_until[];
extern unsigned char g_spellpanel_open[];
extern char g_text_buf[];
extern int spell_cast(int, int), clock_game_ticks(void);
extern void res_string_get(char *, int), hud_msg_post(char *);

/* Handle a mouse click (row, col) in spell panel `panel`. A click in the strip along the left edge of the panel
   scrolls the list up (row up to 0x15f) or down by six lines; a click on a level tab changes the spell level
   shown; a click on a spell line casts that spell (spell_cast) for its member: on success (1) the memorised copy is
   used up and "<name> CASTS <spell>" is posted, on failure (0) the copy is used up and "THE INCANTATION FAILS" is
   posted, on -2 the list is rebuilt and the cast message posted without using up a copy, otherwise "THE SPELL IS
   ABORTED". After a cast the panel is greyed for a short time and redrawn. Nothing for dead members or while the
   panel is busy. */
void spellpanel_click(int panel, int row, int col)
{
    int spell_no, first_shown, col0, line, result; /* STANDIN: declaration order (one of 5 of 120 that give the original frame size: col stays in memory) */
    struct spellpanel_line *entry;
    if (!panel) col0 = SPELLPANEL_COL_LEFT;
    else col0 = SPELLPANEL_COL_RIGHT;
    { int c; c = col0; col0 = c; c = col0; col0 = c; } /* STANDIN: col0 copied out and back twice through a temporary, only to reproduce the original register allocation order */
    if (PARTY_MEMBERS[g_spellpanel_member[panel]].status >= MEMBER_DEAD) return;
    if (g_spellpanel_busy_until[panel]) return;
    first_shown = PARTY_MEMBERS[g_spellpanel_member[panel]].spell_first_shown;
    if (col0 <= col && col0 + 6 >= col) {
        if (row <= 0x15f) {
            if (first_shown > 0) {
                g_spellpanel_open[panel] = 2;
                PARTY_MEMBERS[g_spellpanel_member[panel]].spell_first_shown -= SPELLPANEL_VISIBLE;
            }
        } else if (first_shown + SPELLPANEL_VISIBLE < g_spellpanel_count[panel]) {
            g_spellpanel_open[panel] = 2;
            PARTY_MEMBERS[g_spellpanel_member[panel]].spell_first_shown += SPELLPANEL_VISIBLE;
        }
        return;
    }
    if (row >= SPELLPANEL_ROW && row <= 0x146) {
        { int c, t; t = (col - (col0 + 10)) / 16; c = t; t = c; col = t; } /* STANDIN: the tab index (new col) through a temporary, copied out and back, only to reproduce the original register allocation order */
        PARTY_MEMBERS[g_spellpanel_member[panel]].spell_first_shown = 0;
        PARTY_MEMBERS[g_spellpanel_member[panel]].spell_level_shown = col;
        spellpanel_build_list(g_spellpanel_member[panel], col);
        g_spellpanel_open[panel] = 2;
        return;
    }
    line = (row - 0x147) / 11;
    line += first_shown;
    if (line >= g_spellpanel_count[panel]) return;
    entry = (struct spellpanel_line *)(line * SPELLPANEL_LINE_SIZE); /* STANDIN: line * 0x22 formed first in the entry pointer's register; = &g_spell_list[panel][line] */
    entry = (struct spellpanel_line *)((char *)entry + (int)g_spell_list[panel]); /* STANDIN: row base added second, to reproduce the original code generation */
    spell_no = entry->level * SPELLS_PER_LEVEL; spell_no += entry->slot; spell_no += entry->kind * PRIEST_SPELL_BASE; /* STANDIN: three statements: level * 10 formed in the spell number's register */
    result = spell_cast(spell_no, g_spellpanel_member[panel]);
    if (result == 1) {
        if (entry->kind == 0) { int o, i, c; o = entry->member * MEMBER_SIZE + entry->level * SPELLS_PER_LEVEL; i = entry->slot; c = i; i = c; (&PARTY_MEMBERS[0].mage_spell[0][0])[o + i].left--; } /* STANDIN: mage[level][slot].left--; the index sum named and the slot copied out and back through a temporary, only to reproduce the original register allocation order */
        else { int o, i, c; o = entry->member * MEMBER_SIZE + entry->level * SPELLS_PER_LEVEL; c = o; o = c; c = o; o = c; c = o; o = c; i = entry->slot; c = i; i = c; c = i; i = c; (&PARTY_MEMBERS[0].priest_spell[0][0])[o + i].left--; } /* STANDIN: priest[level][slot].left--; sum and slot copied out and back several times through a temporary, only to reproduce the original register allocation order */
        spellpanel_build_list(entry->member, entry->level);
        sprintf(g_text_buf, g_spell_msg_casts, PARTY_MEMBERS[entry->member].name);
        res_string_get(g_text_buf + strlen(g_text_buf), spell_no + SPELL_NAME_STRING);
        hud_msg_post(g_text_buf);
    } else if (result == 0) {
        hud_msg_post(g_spell_msg_fails);
        if (entry->kind == 0) { int o, c; o = entry->member * MEMBER_SIZE + entry->level * SPELLS_PER_LEVEL; c = o; o = c; (&PARTY_MEMBERS[0].mage_spell[0][0])[o + entry->slot].left--; } /* STANDIN: mage[level][slot].left--; the index sum copied out and back through a temporary, only to reproduce the original register allocation order */
        else { int o, i, c; o = entry->member * MEMBER_SIZE + entry->level * SPELLS_PER_LEVEL; i = entry->slot; c = i; i = c; (&PARTY_MEMBERS[0].priest_spell[0][0])[o + i].left--; } /* STANDIN: priest[level][slot].left--; the slot copied out and back through a temporary, only to reproduce the original register allocation order */
        spellpanel_build_list(entry->member, entry->level);
    } else if (result == -2) {
        spellpanel_build_list(entry->member, entry->level);
        sprintf(g_text_buf, g_spell_msg_casts, PARTY_MEMBERS[entry->member].name);
        res_string_get(g_text_buf + strlen(g_text_buf), spell_no + SPELL_NAME_STRING);
        hud_msg_post(g_text_buf);
    } else {
        hud_msg_post(g_spell_msg_aborted);
    }
    g_spellpanel_busy_until[panel] = clock_game_ticks() + SPELLPANEL_BUSY_TICKS;
    g_spellpanel_open[panel] = 2;
}

#undef PARTY_MEMBERS
#undef g_spell_list
#include "chars.h"

extern int g_party_x, g_party_y;
#define INV_ITEM(member, slot) (*(short *)(CHAR_REC(member) + 0x40 + (slot) * 2))
#define HAND_ITEM(member, hand) (*(short *)(CHAR_REC(member) + 0x5c + (hand) * 2))
/* Put `item` into the first free hand (main hand, then off hand) or pack slot of party member `member`, marking
   it identified when `identified` is set; when nothing is free the item is dropped on the floor at the party's
   position. */
void member_give_item(int item, int identified, int member)
{
    int k, slot = -1;
    if (HAND_ITEM(member, 0) == -1) slot = SLOT_HAND0;
    else if (HAND_ITEM(member, 1) == -1) slot = SLOT_HAND1;
    else {
        for (k = 0; k < PACK_SLOTS; k++) if (INV_ITEM(member, k) == -1) { slot = k; break; }
    }
    if (slot != -1) {
        INV_ITEM(member, slot) = item;
        party_set_slot_identified(member, slot, identified);
    } else floor_item_drop(0x80, item, identified, g_party_x, g_party_y, 1, 0);
}

#undef INV_ITEM
#undef HAND_ITEM
#include "world.h"
#define CURRENT_STRENGTH ((unsigned char *)&g_member0_abilities)
#define missile_hit_monsters ((int (*)(struct thrown_view *, int))missile_hit_monsters)
#define missile_hit_party ((void (*)(struct thrown_view *, int))missile_hit_party)
/* Floor item record seen through its fields (a flying thrown item): 16.16 row and column, direction in degrees,
   map cell, item id, remaining range in steps, and the state bits: facing sprite (face), flying (busy), identified
   (side), thrower (owner), return state (st). */
struct thrown_view { int row, col, dir; short cell; unsigned short type; short pad; short timer; unsigned short lo : 3, face : 3, mid : 3, busy : 1, side : 1, owner : 3, st : 2; };
extern void move_step_vector(int *, int *, int, int), missile_launch(int, int, int, int, int);

/* Wall bits of a map cell. */
struct cell_wall_view { unsigned short wall : 6, rest : 10; };
extern struct cell_wall_view g_level_map[];
extern unsigned char g_portrait_dirty[];
/* Move the flying thrown item `item` one step. Each step uses up one unit of range (timer); when the new position
   cannot be stood on: (from a world step only) the item hurts the party unless it is a returning weapon; if it is
   flying it hits the monsters there (breaking the thrower's invisibility; the item stops); a wall stops it just in
   front of the wall; fiery oil explodes (missile 8); items 0x58 and 0x5a that hit something in state 1 are finished.
   A returning weapon (axe of hurling, dagger of throwing) whose outward flight ended turns
   around (direction + 180, new range from the item weight and the thrower's strength, flying again) and, when its
   return flight ends, is given back to the thrower (member_give_item). Returns 1 when the item is finished (it hit,
   exploded or was returned), otherwise 0. `from_world_step` is 0 for the first step made by thrown_item_launch. */
int thrown_item_step(struct thrown_view *item, int from_world_step)
{
    int d_row, d_col, result, hit, facing;
    short row_offset;
    result = 0;
    if (item->timer) {
        move_step_vector(&d_col, &d_row, 0xc000, item->dir);
        item->row += d_row;
        row_offset = ((short *)item)[1] * B00075618_b1.width;
        item->col += d_col;
        item->cell = row_offset + ((short *)item)[3];
        if (move_can_stand_at(item->row, item->col, 0x190) == 0) {
            hit = 0;
            if (from_world_step && item->type != ITEM_RETURNING_DAGGER && item->type != ITEM_RETURNING_AXE) missile_hit_party(item, result);
            if (item->busy) {
                hit = missile_hit_monsters(item, 0) == 0;
                if (hit) {
                    party_break_invisibility(item->owner);
                    item->busy = 0;
                }
            }
            if (g_level_map[(unsigned short)item->cell].wall) {
                item->row -= d_row;
                row_offset = ((short *)item)[1] * B00075618_b1.width;
                item->col -= d_col;
                item->busy = 0;
                item->cell = row_offset + ((short *)item)[3];
            }
            if ((from_world_step || hit) && item->type == ITEM_FIERY_OIL) {
                result = 1;
                item->busy = 0;
                missile_launch(8, 0, -1, item->row, item->col);
            }
            if ((item->type == 0x58 || item->type == 0x5aU) && hit && item->st == 1) { /* STANDIN: the unsigned constant 0x5aU (another conversion than 0x58's) only reproduces the original reload of item->type; types 0x58 / 0x5a are the item ids next to the returning weapons, meaning not established */
                result = 1;
                item->st = 0;
            }
        }
        item->timer--;
    } else item->busy = 0;
    if ((item->type == ITEM_RETURNING_DAGGER || item->type == ITEM_RETURNING_AXE) && !item->busy) {
        if (item->st) {
            facing = (item->dir + ANGLE_HALF) % ANGLE_FULL;
            item->dir = facing;
            item->st = 0;
            facing += ANGLE_HALF_SECTOR;
            if (facing >= ANGLE_FULL) facing -= ANGLE_FULL;
            item->face = 8 - facing / ANGLE_SECTOR;
            item->timer = 0x1e - ((unsigned char *)g_item_types)[item->type * 0x41 + 0x30] / 10 * 10;
            item->timer /= 2;
            if (item->timer < 0) item->timer = 0;
            item->timer = (item->timer * CURRENT_STRENGTH[item->owner * MEMBER_SIZE] + 9) / 0x12;
            item->busy = 1;
        } else {
            member_give_item(item->type, item->side, item->owner);
            result = 1;
            g_portrait_dirty[item->owner] = 1;
        }
    }
    return result;
}

#undef CURRENT_STRENGTH
#undef missile_hit_monsters
#undef missile_hit_party
extern int thrown_item_step(struct thrown_view *item, int from_world_step); /* module prototype */

#include "world.h"
#define CURRENT_STRENGTH ((unsigned char *)&g_member0_abilities)
void *memmove(void *, const void *, unsigned);
extern int move_point_near_party(unsigned, unsigned); extern void snd_sfx_queue(int, int, int, int);
extern struct floor_item_view g_floor_items[];
#define g_floor_item1 ((char *)((char *)&g_floor_items + 22)) /* STANDIN: view, g_floor_items + 0x16 */
    extern int g_snd_base_world;
struct floor_item_state { unsigned short lo : 3, face : 3, mid : 3, flying : 1, identified : 1, owner : 3, state : 2; };
/* Floor item record as seen by the throwing code: 16.16 row and column, direction, map cell, item id, depth, range in
   steps, state bits. */
struct floor_item_view { int row, col, dir; short cell, item, z, range; struct floor_item_state state; };
extern struct floor_item_view g_floor_items[];
/* Throw `item` (identified flag `identified`) from the 16.16 position (row, col) in direction `angle` (degrees)
   by party member `thrower` (-1: nobody): appends a flying floor item to the list (dropping the oldest when the list
   is full), gives it a range (30 minus the item weight rounded down to tens, halved, scaled by the thrower's
   strength / 18; unlimited for arrows and bullets) and a sprite facing (reversed for some item kinds), then steps it
   while it is near the party until it stops; an item that ended at once is removed again. Queues the throw sound. */
void thrown_item_launch(int item, int identified, int angle, int thrower, int row, int col)
{
    struct floor_item_view *entry;
    if (B00075618_b1.n_floor_items == FLOOR_ITEM_MAX) {
        memmove(g_floor_items, g_floor_item1, 0x19b2);
        B00075618_b1.n_floor_items = 299;
    }
    entry = (struct floor_item_view *)(B00075618_b1.n_floor_items * 0x16 + (int)g_floor_items);
    entry->row = row;
    entry->col = col;
    entry->cell = (short)(((short *)&row)[1] * B00075618_b1.width) + ((short *)&col)[1];
    entry->z = 0;
    entry->dir = angle;
    entry->state.mid = 0;
    entry->state.identified = identified;
    entry->item = item;
    entry->state.owner = thrower;
    if (item == ITEM_RETURNING_DAGGER || item == ITEM_RETURNING_AXE) entry->state.state = 1;
    else entry->state.state = 0;
    entry->range = 0x1e - *(unsigned char *)(((char *)g_item_types) + item * 0x41 + 0x30) / 10 * 10;
    entry->range /= 2;
    if (entry->range < 0) entry->range = 0;
    if (thrower != -1) entry->range = (entry->range * CURRENT_STRENGTH[thrower * MEMBER_SIZE] + 9) / 0x12;
    if (*(unsigned char *)(((char *)g_item_types) + item * 0x41 + 0x2f) == ITEM_CLASS_ARROW || *(unsigned char *)(((char *)g_item_types) + item * 0x41 + 0x2f) == ITEM_CLASS_BULLET) entry->range = 0x7fff;
    B00075618_b1.n_floor_items++;
    angle += ANGLE_HALF_SECTOR;
    entry->state.flying = 1;
    if (angle >= ANGLE_FULL) angle -= ANGLE_FULL;
    entry->state.face = 8 - angle / ANGLE_SECTOR;
    if ((item >= 0x24 && item <= 0x25) || (item >= 0xf4 && item <= 0xf7) || item == 0x2a || (item >= 0x100 && item <= 0x101) || item == 0x65 || item == 0x69 || *(unsigned char *)(((char *)g_item_types) + item * 0x41 + 0x2f) == ITEM_CLASS_ARROW)
        entry->state.face = (entry->state.face + 4) & 7;
    do {
        if (!move_point_near_party(entry->row, entry->col)) break;
        if (thrown_item_step((struct thrown_view *)entry, 0) == 1) {
            B00075618_b1.n_floor_items--;
            break;
        }
    } while (entry->state.flying);
    snd_sfx_queue(g_snd_base_world + 1, 0xff, 1, 3);
}

#undef CURRENT_STRENGTH

extern int g_party_x, g_party_y;
/* Throw `item` (identified flag `identified`) by party member `thrower` from the party position towards screen
   column `screen_col` (0x80 = straight ahead; one degree per three columns). */
void thrown_item_throw(int item, int identified, int screen_col, int thrower)
{
    int angle = g_party_facing - (screen_col - 0x80) / 3;
    if (angle < 0) angle += ANGLE_FULL;
    if (angle >= ANGLE_FULL) angle -= ANGLE_FULL;
    thrown_item_launch(item, identified, angle, thrower, g_party_y, g_party_x);
}

/* Module data (spell panel state and messages). */
char *g_spell_msg_casts = "%s CASTS ";
char *g_spell_msg_fails = "THE INCANTATION FAILS";
char *g_spell_msg_aborted = "THE SPELL IS ABORTED";
int g_spellpanel_member[1] = { 0 };
int g_spellpanel_member_1 = 0;   /* type from another module's declaration */
int g_spellpanel_count[2] = { 0 };
int g_spellpanel_busy_until[1] = { 0 };
unsigned g_spellpanel_busy_until_1 = 0;   /* type from another module's declaration */
