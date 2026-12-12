/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#include "c2res.h"
/* @fragment CODE2:m32e40:2 */
#include "codes.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2party.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2snd.h"
#include "c2text.h"
#include "c2world.h"
/* Party spell panel, class levels, giving items to members and thrown items.
   The spell panel (one per pair of members, drawn at the bottom of the screen) lists the spells a member has
   memorised, six lines at a time with level tabs, and casts the one that is clicked.
   Thrown items are floor items that fly: thrown_item_launch creates one, thrown_item_step moves it.
   Entry points: spellpanel_draw, spellpanel_build_list, spellpanel_toggle, spellpanel_click, member_give_item,
   thrown_item_throw, thrown_item_step, missile_step, party_class_level, hud_draw_caster_icon. */

/* Spell panel list layout: 2 panels of up to 90 lines of 0x22 bytes (see struct spellpanel_line). */
#define SPELLPANEL_LINES      90
#define SPELLPANEL_VISIBLE    6             /* lines shown at a time; also the scroll step */
#define SPELLPANEL_ROW        0x136         /* screen row of the panel picture */
#define SPELLPANEL_COL_LEFT   2             /* screen column of the panel of members 0 and 1 */
#define SPELLPANEL_COL_RIGHT  0xd5          /* ... and of members 2 and 3 */
#define SPELLPANEL_BUSY_TICKS 0x40          /* game ticks the panel stays greyed out after a cast */
#include "spells.h"
#define ANGLE_HALF_SECTOR     0x16
#include <string.h>
#include <stdio.h>
#include "records.h"
#include "chars.h"
#include "world.h"
#if FIX_B1131 && !defined(__WATCOMC__)
int g_pad_last_caster, g_pad_last_spell;    /* FIX_B1131 (lane 6.L): the last cast of a memorised spell - its member and
                                               spell number + 1 (0: none); the pad's Cast repeats it (end of this file) */
#endif

/* Level of party member `member` in class `class_id` (one of the member's three class slots); 1 when the member
   does not have the class. */
int party_class_level(int class_id, int member)
{
    if (g->party[member].cls[0] == class_id) return g->party[member].level[0];
    if (g->party[member].cls[1] == class_id) return g->party[member].level[1];
    if (g->party[member].cls[2] == class_id) return g->party[member].level[2];
    return 1;
}

/* the direction of a missile or a flying thrown item (degrees) is the int at +0x08 of its record */
extern void move_step_vector(int *, int *, int, int);

/* Move missile `missile` one step (0xc000 = 0.75 cell) along its direction and update its map cell. When the new
   position cannot be stood on (wall, obstacle) the missile ends: with `hits_party` set it first hurts the party,
   then it hits the monsters there (state 1 = used up when it hit nothing or `hits_party`), and its impact sound
   plays. */
void missile_step(struct placed_object *missile, int hits_party)
{
    int d_row, d_col; short row_offset;
    move_step_vector(&d_col, &d_row, 0xc000, missile->dir);
    missile->row += d_row;
    row_offset = (short)((missile->row >> 16) * gd->level_header.width);
    missile->col += d_col;
    missile->cell = row_offset + (short)(missile->col >> 16);
    if (move_can_stand_at(missile->row, missile->col, 0x190) == 0) {
        if (hits_party) missile_hit_party(missile, 1);
        missile->state = missile_hit_monsters(missile, 1) == 0;
        if (hits_party) missile->state = 1;
        missile_play_sound(missile);
    }
}

/* Draw the caster class icon of party member `member` on the status bar, recoloured with row `tint_row` of the
   status tint table (the highlight for the member whose spell panel is open, the status colour otherwise).
   Nothing for members who are gone and for members without spells. Icons: 0 mage, 1 priest, 2 mage and priest,
   3 paladin. */
void hud_draw_caster_icon(int member, int tint_row)
{
    int icon = -1, col;
    if (!(g->party[member].status & MEMBER_GONE)) {
        if (g->party[member].caster == CASTER_PRIEST) icon = 1;
        if (g->party[member].caster == CASTER_MAGE) icon = 0;
        if (g->party[member].caster == (CASTER_PRIEST | CASTER_MAGE)) icon = 2;
        if (g->party[member].caster == CASTER_PALADIN) icon = 3;
        if (icon != -1) {
            col = (member % 2) * 53 + (member / 2) * 211;
            gfx_draw_res_remap(icon, 0x113, col + 0x15, gd->res_base_hud + 0x1f + g_palette_set, 0, g_status_tint_0_2 + (tint_row << 8));
        }
    }
}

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
    member = pnl->spellpanel_member[panel];
    level_shown = (unsigned char)g->party[member].spell_level_shown;    /* the byte read unsigned */
    first_shown = g->party[member].spell_first_shown;
    hud_draw_caster_icon(member, 4);
    member ^= 1;
    hud_draw_caster_icon(member, party_status_icon(member));
    gfx_draw_resource_picture(row, col, gd->res_base_hud + 0x15 + g_palette_set, 0);
    gfx_draw_res(level_shown, row + 3, level_shown * 16 + (col + 8), gd->res_base_hud + 0x1a + g_palette_set, 0);
    row += 0x11;
    for (k = 0; k < SPELLPANEL_VISIBLE; k++) {
        if (first_shown + k == g_spellpanel_count[panel]) break;
        if (pnl->spellpanel_busy_until[panel]) text_set_colour(g_status_tint_0_2);
        else if (!spls->line[panel][first_shown + k].kind) text_set_colour(g_status_tint_3);
        text_draw_at(row, col + 10, spls->line[panel][first_shown + k].name, 1);
        row += 0xb;
        text_set_colour(0);
    }
    if (copy_to_screen) gfx_page_copy_region(g_draw_page, 0x113, col, 0x78, 0x70);
    pnl->spellpanel_open[panel] = 1;
}

/* Build the spell list of panel member/2 from the spells member `member` has memorised at spell level `level`
   (0-based): first the mage spells, then the priest spells, one line per memorised copy that is still left, each
   with its name, level, slot, member and kind (0 mage, 1 priest). A member in body armour can only cast mage spells
   when an elf wears elven chain. */
void spellpanel_build_list(int member, int level)
{
    struct party_member *m = &g->party[member];
    struct spellpanel_line *line;
    int panel, mage_allowed, k, copies;
    panel = member / 2;
    g_spellpanel_count[panel] = 0;
    mage_allowed = 1;
    if (party_wears_body_armour(member)) {
        if (m->race != RACE_ELF || !item_is_elven_chain(m->inv[SLOT_BODY])) mage_allowed = 0;
    }
    for (k = 0; k < SPELLS_PER_LEVEL; k++) {
        if (mage_allowed && m->mage_spell[level][k].memorised != SPELL_NOT_KNOWN) {
            for (copies = m->mage_spell[level][k].left; copies; copies--) {
                line = &spls->line[panel][g_spellpanel_count[panel]];
                res_string_get(line->name, level * SPELLS_PER_LEVEL + STR_SPELL_NAMES_MAGE + k);
                line->kind = 0;
                line->level = level;
                line->slot = k;
                line->member = member;
                g_spellpanel_count[panel]++;
            }
        }
        if (m->priest_spell[level][k].memorised != SPELL_NOT_KNOWN) {
            for (copies = m->priest_spell[level][k].left; copies; copies--) {
                line = &spls->line[panel][g_spellpanel_count[panel]];
                res_string_get(line->name, level * SPELLS_PER_LEVEL + STR_SPELL_NAMES_PRIEST + k);
                line->kind = 1;
                line->level = level;
                line->slot = k;
                line->member = member;
                g_spellpanel_count[panel]++;
            }
        }
    }
}

/* Open or close the spell panel of party member `member`: closing when the panel already shows this member (the
   portraits are redrawn), otherwise opening it with the spell list of the level the member last viewed. Only for
   living members who can cast spells. */
void spellpanel_toggle(int member)
{
    int panel = member / 2;
    if (g->party[member].status < MEMBER_DEAD && g->party[member].caster) {
        if (pnl->spellpanel_open[panel] && member == pnl->spellpanel_member[panel]) {
            pnl->portrait_dirty[panel * 2] = 1;
            pnl->spellpanel_open[panel] = 0;
            pnl->portrait_dirty[panel * 2 + 1] = 1;
            return;
        }
        pnl->spellpanel_member[panel] = member;
        pnl->spellpanel_busy_until[panel] = 0;
        spellpanel_build_list(member, (unsigned char)g->party[member].spell_level_shown);
        pnl->spellpanel_open[panel] = 2;
    }
}

/* Handle a mouse click (row, col) in spell panel `panel`. A click in the strip along the left edge of the panel
   scrolls the list up (row up to 0x15f) or down by six lines; a click on a level tab changes the spell level
   shown; a click on a spell line casts that spell (spell_cast) for its member: on success (1) the memorised copy is
   used up and "<name> CASTS <spell>" is posted, on failure (0) the copy is used up and "THE INCANTATION FAILS" is
   posted, on -2 the list is rebuilt and the cast message posted without using up a copy, otherwise "THE SPELL IS
   ABORTED". After a cast the panel is greyed for a short time and redrawn. Nothing for dead members or while the
   panel is busy.
   NOTE (original behaviour, B500): the line is not bounded from below; a click above the first line outside the
   level tabs reads the line before the list and writes through its member / level / slot. */
void spellpanel_click(int panel, int row, int col)
{
    struct party_member *m;
    struct spellpanel_line *entry;
    int col0, first_shown, tab, line, spell_no, result;
    if (!panel) col0 = SPELLPANEL_COL_LEFT;
    else col0 = SPELLPANEL_COL_RIGHT;
    m = &g->party[pnl->spellpanel_member[panel]];
    if (m->status >= MEMBER_DEAD) return;
    if (pnl->spellpanel_busy_until[panel]) return;
    first_shown = m->spell_first_shown;
    if (col0 <= col && col0 + 6 >= col) {
        if (row <= 0x15f) {
            if (first_shown > 0) {
                pnl->spellpanel_open[panel] = 2;
                m->spell_first_shown -= SPELLPANEL_VISIBLE;
            }
        } else if (first_shown + SPELLPANEL_VISIBLE < g_spellpanel_count[panel]) {
            pnl->spellpanel_open[panel] = 2;
            m->spell_first_shown += SPELLPANEL_VISIBLE;
        }
        return;
    }
    if (row >= SPELLPANEL_ROW && row <= 0x146) {
        tab = (col - (col0 + 10)) / 16;
        m->spell_first_shown = 0;
        m->spell_level_shown = tab;
        spellpanel_build_list(pnl->spellpanel_member[panel], tab);
        pnl->spellpanel_open[panel] = 2;
        return;
    }
    line = (row - 0x147) / 11 + first_shown;
#if FIX_B500
    if (line < 0) return;               /* FIX_B500 (docs/fixes.md): above the first line */
#endif
    if (line >= g_spellpanel_count[panel]) return;
    entry = &spls->line[panel][line];
    spell_no = entry->level * SPELLS_PER_LEVEL + entry->slot + entry->kind * PRIEST_SPELL_BASE;
    result = spell_cast(spell_no, pnl->spellpanel_member[panel]);
    if (result == 1) {
        if (entry->kind == 0) g->party[entry->member].mage_spell[entry->level][entry->slot].left--;
        else g->party[entry->member].priest_spell[entry->level][entry->slot].left--;
        spellpanel_build_list(entry->member, entry->level);
        sprintf(g_text_buf, P32_GET(g_spell_msg_casts), g->party[entry->member].name);
        res_string_get(g_text_buf + strlen(g_text_buf), spell_no + STR_SPELL_NAMES_MAGE);
        hud_msg_post(g_text_buf);
    } else if (result == 0) {
        hud_msg_post(P32_GET(g_spell_msg_fails));
        if (entry->kind == 0) g->party[entry->member].mage_spell[entry->level][entry->slot].left--;
        else g->party[entry->member].priest_spell[entry->level][entry->slot].left--;
        spellpanel_build_list(entry->member, entry->level);
    } else if (result == -2) {
        spellpanel_build_list(entry->member, entry->level);
        sprintf(g_text_buf, P32_GET(g_spell_msg_casts), g->party[entry->member].name);
        res_string_get(g_text_buf + strlen(g_text_buf), spell_no + STR_SPELL_NAMES_MAGE);
        hud_msg_post(g_text_buf);
    } else {
        hud_msg_post(P32_GET(g_spell_msg_aborted));
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    if (result == 1 || result == 0 || result == -2) { g_pad_last_caster = entry->member; g_pad_last_spell = spell_no + 1; }   /* the pad's Cast */
#endif
    pnl->spellpanel_busy_until[panel] = clock_game_ticks() + SPELLPANEL_BUSY_TICKS;
    pnl->spellpanel_open[panel] = 2;
}

/* Put `item` into the first free hand (main hand, then off hand) or pack slot of party member `member`, marking
   it identified when `identified` is set; when nothing is free the item is dropped on the floor at the party's
   position. */
void member_give_item(int item, int identified, int member)
{
    int k, slot = -1;
    if (g->party[member].inv[SLOT_HAND0] == -1) slot = SLOT_HAND0;
    else if (g->party[member].inv[SLOT_HAND1] == -1) slot = SLOT_HAND1;
    else {
        for (k = 0; k < PACK_SLOTS; k++) if (g->party[member].inv[k] == -1) { slot = k; break; }
    }
    if (slot != -1) {
        g->party[member].inv[slot] = item;
        party_set_slot_identified(member, slot, identified);
    } else floor_item_drop(0x80, item, identified, gw->party_x, gw->party_y, 1, 0);
}

/* A flying thrown item is a floor item (struct placed_object): count is the range left in steps, flying the flying
   bit, identified the identified bit, owner the thrower, top the return state of a returning weapon. */

/* Move the flying thrown item `item` one step. Each step uses up one unit of range (timer); when the new position
   cannot be stood on: (from a world step only) the item hurts the party unless it is a returning weapon; if it is
   flying it hits the monsters there (breaking the thrower's invisibility; the item stops); a wall stops it just in
   front of the wall; fiery oil explodes (missile 8); items 0x58 and 0x5a that hit something in state 1 are finished.
   A returning weapon (axe of hurling, dagger of throwing) whose outward flight ended turns
   around (direction + 180, new range from the item weight and the thrower's strength, flying again) and, when its
   return flight ends, is given back to the thrower (member_give_item). Returns 1 when the item is finished (it hit,
   exploded or was returned), otherwise 0. `from_world_step` is 0 for the first step made by thrown_item_launch. */
int thrown_item_step(struct placed_object *item, int from_world_step)
{
    int d_row, d_col, result, hit, facing;
    short row_offset;
    result = 0;
    if (item->count) {
        move_step_vector(&d_col, &d_row, 0xc000, item->dir);
        item->row += d_row;
        row_offset = (short)((item->row >> 16) * gd->level_header.width);
        item->col += d_col;
        item->cell = row_offset + (short)(item->col >> 16);
        if (move_can_stand_at(item->row, item->col, 0x190) == 0) {
            hit = 0;
            if (from_world_step && item->type != ITEM_RETURNING_DAGGER && item->type != ITEM_RETURNING_AXE) missile_hit_party(item, result);
            if (item->flying) {
                hit = missile_hit_monsters(item, 0) == 0;
                if (hit) {
                    party_break_invisibility(item->owner);
                    item->flying = 0;
                }
            }
            if (((struct map_cell *)g->level_map)[item->cell].wall) {
                item->row -= d_row;
                row_offset = (short)((item->row >> 16) * gd->level_header.width);
                item->col -= d_col;
                item->flying = 0;
                item->cell = row_offset + (short)(item->col >> 16);
            }
            if ((from_world_step || hit) && item->type == ITEM_FIERY_OIL) {
                result = 1;
                item->flying = 0;
                missile_launch(8, 0, -1, item->row, item->col);
            }
            if ((item->type == 0x58 || item->type == 0x5a) && hit && item->top == 1) {   /* types 0x58 / 0x5a: the item ids next to the returning weapons, meaning not established */
                result = 1;
                item->top = 0;
            }
        }
        item->count--;
    } else item->flying = 0;
    if ((item->type == ITEM_RETURNING_DAGGER || item->type == ITEM_RETURNING_AXE) && !item->flying) {
        if (item->top) {
            facing = (item->dir + DEG_180) % DEG_360;
            item->dir = facing;
            item->top = 0;
            facing += ANGLE_HALF_SECTOR;
            if (facing >= DEG_360) facing -= DEG_360;
            item->face = 8 - facing / DEG_45;
            item->count = 0x1e - P32_GET(gw->item_types)[item->type].weight / 10 * 10;
            item->count /= 2;
            if (item->count < 0) item->count = 0;
            item->count = (item->count * g->party[item->owner].ability[ABIL_STR][AB_CUR] + 9) / 0x12;
            item->flying = 1;
        } else {
            member_give_item(item->type, item->identified, item->owner);
            result = 1;
            pnl->portrait_dirty[item->owner] = 1;
        }
    }
    return result;
}

/* Throw `item` (identified flag `identified`) from the 16.16 position (row, col) in direction `angle` (degrees)
   by party member `thrower` (-1: nobody): appends a flying floor item to the list (dropping the oldest when the list
   is full), gives it a range (30 minus the item weight rounded down to tens, halved, scaled by the thrower's
   strength / 18; unlimited for arrows and bullets) and a sprite facing (reversed for some item kinds), then steps it
   while it is near the party until it stops; an item that ended at once is removed again. Queues the throw sound. */
void thrown_item_launch(int item, int identified, int angle, int thrower, int row, int col)
{
    struct placed_object *entry;
    if (gd->level_header.n_floor_items == FLOOR_ITEM_MAX) {
        memmove(&g->floor_items[0], &g->floor_items[1], (FLOOR_ITEM_MAX - 1) * sizeof(struct placed_object));
        gd->level_header.n_floor_items = FLOOR_ITEM_MAX - 1;
    }
    entry = &g->floor_items[gd->level_header.n_floor_items];
    entry->row = row;
    entry->col = col;
    entry->cell = (short)((row >> 16) * gd->level_header.width) + (short)(col >> 16);
    entry->timer = 0;
    entry->dir = angle;
    entry->frame = 0;
    entry->identified = identified;
    entry->type = item;
    entry->owner = thrower;
    if (item == ITEM_RETURNING_DAGGER || item == ITEM_RETURNING_AXE) entry->top = 1;
    else entry->top = 0;
    entry->count = 0x1e - P32_GET(gw->item_types)[item].weight / 10 * 10;
    entry->count /= 2;
    if (entry->count < 0) entry->count = 0;
    if (thrower != -1) entry->count = (entry->count * g->party[thrower].ability[ABIL_STR][AB_CUR] + 9) / 0x12;
    if (P32_GET(gw->item_types)[item].cls == ITEM_CLASS_ARROW || P32_GET(gw->item_types)[item].cls == ITEM_CLASS_BULLET) entry->count = 0x7fff;
    gd->level_header.n_floor_items++;
    angle += ANGLE_HALF_SECTOR;
    entry->flying = 1;
    if (angle >= DEG_360) angle -= DEG_360;
    entry->face = 8 - angle / DEG_45;
    if ((item >= 0x24 && item <= 0x25) || (item >= 0xf4 && item <= 0xf7) || item == 0x2a || (item >= 0x100 && item <= 0x101) || item == 0x65 || item == 0x69 || P32_GET(gw->item_types)[item].cls == ITEM_CLASS_ARROW)
        entry->face = (entry->face + 4) & 7;
    do {
        if (!move_point_near_party(entry->row, entry->col)) break;
        if (thrown_item_step(entry, 0) == 1) {
            gd->level_header.n_floor_items--;
            break;
        }
    } while (entry->flying);
    snd_sfx_queue(gd->snd_base_world + 1, 0xff, 1, 3);
}

/* Throw `item` (identified flag `identified`) by party member `thrower` from the party position towards screen
   column `screen_col` (0x80 = straight ahead; one degree per three columns). */
void thrown_item_throw(int item, int identified, int screen_col, int thrower)
{
    int angle = gvr->party_facing - (screen_col - 0x80) / 3;
    if (angle < 0) angle += DEG_360;
    if (angle >= DEG_360) angle -= DEG_360;
    thrown_item_launch(item, identified, angle, thrower, gw->party_y, gw->party_x);
}

#if FIX_B1131 && !defined(__WATCOMC__)
/* ------------------------------------------------------------------------------------------------------------------
   FIX_B1131, lane 6.L (docs/gamepad.md 5.3, 8; docs/fixes.md "B1131", fourth slice): the spell panel's side of the game
   pad's Spells wheel and Cast.  A member's spells are the panel's: the spell cells of his book (struct party_member
   mage_spell / priest_spell [level][index]: memorised - SPELL_NOT_KNOWN when the spell is not in the book - and the copies
   left), the mage spells only when spellpanel_build_list allows them (no body armour, or an elf in elven chain).  He can
   cast when the panel would let him: a caster (CASTER_* bits), alive (status below MEMBER_DEAD: spellpanel_toggle's and
   spellpanel_click's test - a paralysed member casts, as with the mouse), and the panel of his pair not busy after a cast
   (spellpanel_busy_until: one panel for members 0 / 1, one for 2 / 3 - the design's "that pair's spell panel busy").  The
   cast is what the mouse does on the panel: the caster's icon (the panel opened on him), the spell's level tab, the
   strip that scrolls, the spell's line - spellpanel_toggle and spellpanel_click with those points -, so spell_cast, the
   copy spent, the messages and the busy time are the original's; then the panel as it was (closed again, or open on the
   member it showed, his level and first line). */
#include "padui.h"
#include "c2rules.h"                       /* spell_member_targetable */
extern int pad_fav_spell_is(int spell);
#define PAD_SPELLS      (2 * PRIEST_SPELL_BASE)     /* spell numbers: mage 0 .. 0x4f, priest 0x50 .. 0x9f */
static int pad_mage_allowed(int m)
{
    struct party_member *who = &g->party[m];
    return !party_wears_body_armour(m) || (who->race == RACE_ELF && item_is_elven_chain(who->inv[SLOT_BODY]));
}
/* the copies of `spell` member m has left to cast (0: not in his book, none left, or a mage spell his armour forbids) */
int pad_spell_left(int m, int spell)
{
    struct party_member *who; struct spell_cell *c; int kind, level;
    if (m < 0 || m >= PARTY_SIZE || spell < 0 || spell >= PAD_SPELLS) return 0;
    who = &g->party[m];
    if (who->status & MEMBER_GONE) return 0;
    kind = spell >= PRIEST_SPELL_BASE;
    level = (spell - kind * PRIEST_SPELL_BASE) / SPELLS_PER_LEVEL;
    c = kind ? &who->priest_spell[level][spell % SPELLS_PER_LEVEL] : &who->mage_spell[level][spell % SPELLS_PER_LEVEL];
    if (c->memorised == SPELL_NOT_KNOWN || (!kind && !pad_mage_allowed(m))) return 0;
    return c->left;
}
/* member m can cast now (the panel's tests above): 1 / 0 */
int pad_caster_ready(int m)
{
    return m >= 0 && m < PARTY_SIZE && g->party[m].caster && g->party[m].status < MEMBER_DEAD && !pnl->spellpanel_busy_until[m / 2];
}
int pad_spell_ready(int m, int spell) { return pad_caster_ready(m) && pad_spell_left(m, spell) > 0; }
/* The Spells wheel's segments (docs/gamepad.md 5): member m's spells with copies left, level by level and in a level in
   the panel's order (mage spell k, priest spell k), into spells[] with their copies in copies[]; when one of them is a
   favourite (pad_fav_spell_is: a spell number for the whole party, docs/gamepad.md 8) only the favourites, else all (the
   fallback).  A member who is no caster has none.  Returns their number (at most max). */
int pad_spell_build(int m, int *spells, int *copies, int max)
{
    int pass, level, k, kind, s, left, fav = 0, n = 0;
    if (m < 0 || m >= PARTY_SIZE || max <= 0 || (g->party[m].status & MEMBER_GONE) || !g->party[m].caster) return 0;
    for (pass = 0; pass < 2; pass++)        /* 0: is there a favourite; 1: the segments */
        for (level = 0; level < 8; level++)
            for (k = 0; k < SPELLS_PER_LEVEL; k++)
                for (kind = 0; kind < 2; kind++) {
                    s = kind * PRIEST_SPELL_BASE + level * SPELLS_PER_LEVEL + k;
                    if ((left = pad_spell_left(m, s)) <= 0) continue;
                    if (pass == 0) { if (pad_fav_spell_is(s)) fav = 1; continue; }
                    if ((fav && !pad_fav_spell_is(s)) || n >= max) continue;
                    spells[n] = s; copies[n] = left; n++;
                }
    return n;
}
/* the name of `spell` (the game's string, as the panel's line and the cast message have it) into out (0x1e bytes) */
void pad_spell_name(int spell, char *out)
{
    out[0] = 0;
    if (spell >= 0 && spell < PAD_SPELLS) res_string_get((unsigned char *)out, spell + STR_SPELL_NAMES_MAGE);
}
/* may member `target` receive `spell` (a spell cast on a member: spell_cast_on_member's test, spell_member_targetable,
   with what spell_cast passes it - the spell number, or for Slow Poison its effect 0x10) */
int pad_spell_member_ok(int spell, int target)
{
    if (target < 0 || target >= PARTY_SIZE) return 0;
    return spell_member_targetable(spell == SPELL_SLOW_POISON ? 0x10 : spell, target);
}
/* The pad's cast of `spell` by member m (docs/gamepad.md 5.3): the mouse's clicks on his pair's spell panel, then the
   panel as it was.  The target the spell asks for is the pad's (g_pad_pick_member / g_pad_pick_monster / g_pad_aim_ahead,
   set by the caller).  Returns 1 when the spell's line was clicked, 0 when he cannot cast it now. */
int pad_spell_cast(int m, int spell)
{
    int panel = m / 2, col0, kind, level, slot, i, open, shown_member, shown_level, first, cast;
    struct party_member *who;
    if (!pad_spell_ready(m, spell)) return 0;
    who = &g->party[m];
    col0 = panel ? SPELLPANEL_COL_RIGHT : SPELLPANEL_COL_LEFT;
    kind = spell >= PRIEST_SPELL_BASE;
    level = (spell - kind * PRIEST_SPELL_BASE) / SPELLS_PER_LEVEL;
    slot = spell % SPELLS_PER_LEVEL;
    open = pnl->spellpanel_open[panel]; shown_member = pnl->spellpanel_member[panel];
    shown_level = who->spell_level_shown; first = who->spell_first_shown;
    if (!open || shown_member != m) spellpanel_toggle(m);                                   /* the caster's icon */
    if ((unsigned char)who->spell_level_shown != level)
        spellpanel_click(panel, SPELLPANEL_ROW + 8, col0 + 10 + 16 * level + 8);           /* the level's tab */
    for (i = 0; i < g_spellpanel_count[panel]; i++)
        if (spls->line[panel][i].kind == kind && spls->line[panel][i].level == level && spls->line[panel][i].slot == slot) break;
    if ((cast = i < g_spellpanel_count[panel]) != 0) {
        while (i < who->spell_first_shown) spellpanel_click(panel, SPELLPANEL_ROW + 0x18, col0 + 3);   /* the strip: up */
        while (i >= who->spell_first_shown + SPELLPANEL_VISIBLE) spellpanel_click(panel, 0x170, col0 + 3);   /* down */
        spellpanel_click(panel, 0x147 + (i - who->spell_first_shown) * 11 + 5, col0 + 20);     /* the spell's line */
    }
    /* the panel as it was */
    who->spell_level_shown = (signed char)shown_level; who->spell_first_shown = (unsigned char)first;
    pnl->spellpanel_member[panel] = shown_member;
    if (!open) {
        pnl->spellpanel_open[panel] = 0;
        pnl->portrait_dirty[panel * 2] = 1; pnl->portrait_dirty[panel * 2 + 1] = 1;
    } else {
        spellpanel_build_list(shown_member, (unsigned char)g->party[shown_member].spell_level_shown);
        pnl->spellpanel_open[panel] = 2;
    }
    return cast;
}
#endif
