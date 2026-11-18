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
#define MONSTER_RECORD_SIZE 0x16       /* bytes per monster record */
#define REST_MINUTES_MAX    0x1e0      /* a rest lasts at most 8 hours */
#define PRIEST_RELEARN_MINUTES 720     /* minutes a priest needs to relearn prayers */
/* Spell books, resting, the options screen, the save / load screens and the game menu.
   Entry points: game_menu, rest_party, options_screen, save_screen_save / save_screen_load, save_quick_save /
   save_quick_load, save_write / save_read, spellbook_screen_mage / spellbook_screen_priest, ui_msg_box_wait,
   ui_confirm_dialogue. */

/* After a level change: rebuilds the mage slot table row for the new class level (class_level, 1-based) of party
   member `member`, then clamps the memorised count (low nibble) of every known spell so the sum per spell level
   does not exceed the slots, and clamps the "left" count (high nibble) to the memorised count and to the slots.
   Spells marked 0xf (not known) are skipped.
   NOTE (code generation): the clamp is written as `sum + cell > slots` and `class_level--;` is a statement of its
   own, as in the priest twin below; the declaration order fixes the frame slots. */
#include "chars.h"
#define g_member0_mage_spells ((struct spell_cell *)((char *)&g_party + 106)) /* STANDIN: view of the mage spell cells at member 0 (party + 0x6a), exists only to reproduce the original code generation */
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
            if (g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised == 0xf) continue;
            if (memorised_sum + g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised > g_spell_slots[spell_level]) g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised = g_spell_slots[spell_level] - memorised_sum;
            memorised_sum += g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised;
            if (g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left > g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised) g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left = g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised;
            if (left_sum + g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left > g_spell_slots[spell_level]) g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left = g_spell_slots[spell_level] - left_sum;
            left_sum += g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].left;
        }
    }
}

#define g_member0_class0 (*(signed char *)((char *)&g_party + 21)) /* STANDIN: view of the first class slot of member 0, exists only to reproduce the original code generation */
#define PARTY_CLASS0_BASE ((signed char *)&g_member0_class0)

/* Priest twin of spellbook_fit_mage_slots: rebuilds the slot row for the new class level (paladin or cleric
   table by the member's first class), sets the always-available cells (cell [0][7] and [0][8] of the
   priest book: the paladin knows [0][7] and, from level 4 on, [0][8]; others know [0][8]) and then clamps
   the memorised and left counts as the mage version does.
   NOTE (original behaviour): the loop bound is the mage spell count per level (g_mage_spells_per_level),
   not the priest one.
   NOTE (code generation): the clamp is written as `sum + cell > slots`; the declaration order is from an
   automatic sweep. */
#define g_member0_priest_spells ((struct spell_cell *)((char *)&g_party + 186)) /* STANDIN: view of the priest spell cells at member 0 (party + 0xba), exists only to reproduce the original code generation */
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
            g_member0_priest_spells[member * MEMBER_SIZE + 8].memorised = 0xf;
            g_member0_priest_spells[member * MEMBER_SIZE + 8].left = 0xf;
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
            if (g_member0_priest_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised == 0xf) continue;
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
#define PARTY_MEMBERS ((struct party_member *)&g_party)
/* Resets the priest spell book of party member `member` for class level `class_level` (1-based): enables the
   cell [0][8] (Turn Undead), and for each spell level either makes the spells available (cells marked 0xf = not
   known become 0/0) when the cleric table has slots at that level, or marks them unknown (0xf) when it has none. */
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
                if (PARTY_MEMBERS[member].priest_spell[spell_level][spell].memorised == 0xf) {
                    PARTY_MEMBERS[member].priest_spell[spell_level][spell].memorised = 0;
                    PARTY_MEMBERS[member].priest_spell[spell_level][spell].left = 0;
                }
            }
        } else {
            for (spell = 0; spell < g_priest_spells_per_level[spell_level]; spell++) {
                if (PARTY_MEMBERS[member].priest_spell[spell_level][spell].memorised != 0xf) {
                    PARTY_MEMBERS[member].priest_spell[spell_level][spell].memorised = 0xf;
                    PARTY_MEMBERS[member].priest_spell[spell_level][spell].left = 0xf;
                }
            }
        }
    }
}

#undef PARTY_MEMBERS
#undef NB
#pragma pack()
#define PRIEST_CELLS ((struct spell_cell *)g_member0_priest_spells)
/* Initialises the priest spell book of a paladin member `who` for paladin level `paladin_level` (1-based): enables
   Lay on Hands (cell [0][7]) and from level 4 on Turn Undead (cell [0][8]); for each spell level the cells
   become available (0/0) when the paladin table has slots there, or unknown (0xf) when it has none. */
 extern unsigned char g_paladin_slots[]; extern int g_priest_spells_per_level[];
void spellbook_init_paladin(int who, int paladin_level)
{
    int spell_level, spell;
    paladin_level--;
    PRIEST_CELLS[who * MEMBER_SIZE + 7].memorised = 1;
    PRIEST_CELLS[who * MEMBER_SIZE + 7].left = 1;
    if (paladin_level >= 3) {
        PRIEST_CELLS[who * MEMBER_SIZE + 8].memorised = 1;
        PRIEST_CELLS[who * MEMBER_SIZE + 8].left = 1;
    }
    for (spell_level = 0; spell_level < 8; spell_level++) {
        if (g_paladin_slots[paladin_level * 8 + spell_level]) {
            for (spell = 0; spell < g_priest_spells_per_level[spell_level]; spell++)
                if (PRIEST_CELLS[who * MEMBER_SIZE + spell_level * 10 + spell].memorised == 0xf) {
                    PRIEST_CELLS[who * MEMBER_SIZE + spell_level * 10 + spell].memorised = 0;
                    PRIEST_CELLS[who * MEMBER_SIZE + spell_level * 10 + spell].left = 0;
                }
        } else {
            for (spell = 0; spell < g_priest_spells_per_level[spell_level]; spell++)
                if (PRIEST_CELLS[who * MEMBER_SIZE + spell_level * 10 + spell].memorised != 0xf) {
                    PRIEST_CELLS[who * MEMBER_SIZE + spell_level * 10 + spell].memorised = 0xf;
                    PRIEST_CELLS[who * MEMBER_SIZE + spell_level * 10 + spell].left = 0xf;
                }
        }
    }
}

#undef PRIEST_CELLS
/* Shows a stone-framed message box with two centred lines and waits until the mouse button or a key is pressed
   and released; the page then shows the game screen again (with the held item). */
extern void text_draw_centred(int, int, int, char *, int), gfx_page_show(int), gfx_page_show_with_item(int, short, unsigned char);
extern int mouse_poll_buttons(void), pf_key_peek(void); extern int g_draw_page; extern short g_held_item; extern unsigned char g_held_item_flag;
void ui_msg_box_wait(char *line1, char *line2)
{
    gfx_set_draw_page(g_draw_page);
    ui_draw_stone_frame(g_draw_page, 0x50, 0x50, 0xf0, 0xa0);
    text_draw_centred(0xc4, 0x50, 0xa0, line1, 1);
    text_draw_centred(0xce, 0x50, 0xa0, line2, 1);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    while (mouse_poll_buttons());
    while (!mouse_poll_buttons() && !pf_key_peek());
    while (mouse_poll_buttons() || pf_key_peek());
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
}

#include "world.h"
/* 16.16 map position: i = cell index, f = fraction inside the cell */
union FX { int v; struct { unsigned short f; short i; } s; };
struct CELL { unsigned short wall : 6, seen : 1, door : 1, rest : 8; };
#define MAPC ((struct CELL *)&g_level_map)
extern int g_party_x, g_party_y;
extern unsigned short g_level_map;
extern void move_step_vector(int *, int *, int, int);
extern unsigned short level_door_open_state(int);


/* Is the party in an enclosed space?  Casts a ray from the party position for each of 360 directions (steps of
   0x5000 in 16.16 map units) and follows it cell by cell until it meets a wall or a closed door; returns 0 as
   soon as a ray finds a hostile monster (move_point_in_hostile) before that, else 1.  Used to decide whether
   resting is safe. */
int rest_area_enclosed(void)
{
    int angle, cell, step;
    union FX pos_x, pos_y;
    int dx, dy;

    step = 0x5000;
    for (angle = 0; angle < 360; angle++) {
        pos_x.v = g_party_x;
        pos_y.v = g_party_y;
        move_step_vector(&dx, &dy, step, angle);
        for (;;) {
            pos_x.v += dx;
            pos_y.v += dy;
            cell = pos_y.s.i * B00075618_b1.width + pos_x.s.i;
            if (MAPC[cell].wall) {
                if (!MAPC[cell].door) break;
                if (level_door_open_state(cell) == 0x8000) break;
            }
            if (move_point_in_hostile(pos_y.v, pos_x.v, -1)) return 0;
        }
    }
    return 1;
}

/* May the party NOT rest here?  Returns 1 when resting is refused, 0 when allowed.  Refused: on level 0x1d east of
   column 0x41; or when a living hostile monster stands in a cell that is in view, or within 14 cells of the
   party in both axes on a cell that has been seen.  Always allowed in the room at columns 4-7, rows 7-0xb of
   level 0xb.  Sets g_rest_enclosed (and allows resting) when the party is in an enclosed space
   (rest_area_enclosed).
   NOTE (code generation): the party cell is the high word of the 16.16 party position and the distances are
   written abs(monster - party). */
#include "world.h"
int abs(int);
#pragma intrinsic(abs)

#define g_map_cell_seen_byte (*(unsigned short *)((char *)&g_level_map + 1)) /* STANDIN: view of the second byte of the map word (bit 2 = seen), exists only to reproduce the original code generation */
#define g_monster_flags (*(int *)((char *)&g_monsters + 11)) /* STANDIN: view of the monster flag byte of monster 0 (read as an int), exists only to reproduce the original code generation */
#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view of the type field of monster 0, exists only to reproduce the original code generation */
#define g_monster0_cell (*(unsigned short *)((char *)&g_monsters + 12)) /* STANDIN: view of the cell field of monster 0, exists only to reproduce the original code generation */
extern struct monster_rec g_monsters[];
#define g_monster0_row (*(short *)((char *)&g_monsters + 2)) /* STANDIN: view of the row field of monster 0, exists only to reproduce the original code generation */
#define g_monster0_col (*(short *)((char *)&g_monsters + 6)) /* STANDIN: view of the column field of monster 0, exists only to reproduce the original code generation */
extern int g_rest_enclosed, g_level; extern int g_party_x, g_party_y;  extern unsigned short g_level_map; 
#define MONSTER_FLAGS(i) (*(int *)((char *)&g_monster_flags + (i) * MONSTER_RECORD_SIZE))
#define MONSTER_TYPE(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * MONSTER_RECORD_SIZE))
#define MONSTER_CELL(i) (*(unsigned short *)((char *)&g_monster0_cell + (i) * MONSTER_RECORD_SIZE))
#define MONSTER_ROW(i) (*(short *)((char *)&g_monster0_row + (i) * MONSTER_RECORD_SIZE))
#define MONSTER_COL(i) (*(short *)((char *)&g_monster0_col + (i) * MONSTER_RECORD_SIZE))
int rest_blocked(void)
{
    int monster;
    g_rest_enclosed = 0;
    if (g_level == 0x1d && ((short *)&g_party_x)[1] > 0x41) return 1;
    if (g_level == 0xb && ((short *)&g_party_x)[1] >= 4 && ((short *)&g_party_x)[1] <= 7 && ((short *)&g_party_y)[1] >= 7 && ((short *)&g_party_y)[1] <= 0xb) return 0;
    if (rest_area_enclosed()) {
        g_rest_enclosed = 1;
        return 0;
    }
    for (monster = 0; monster < B00075618_b1.n_monsters; monster++) {
        if (MONSTER_FLAGS(monster) & 2) continue;
        if (!mon_type_is_hostile(MONSTER_TYPE(monster))) continue;
        if (*(int *)((char *)&g_level_map + MONSTER_CELL(monster) * 2) & 0x40) return 1;
        if (abs(MONSTER_ROW(monster) - ((short *)&g_party_y)[1]) < 0xf && abs(MONSTER_COL(monster) - ((short *)&g_party_x)[1]) < 0xf && (*(int *)((char *)&g_map_cell_seen_byte + MONSTER_CELL(monster) * 2) & 4)) return 1;
    }
    return 0;
}

#undef MONSTER_FLAGS
#undef MONSTER_TYPE
#undef MONSTER_CELL
#undef MONSTER_ROW
#undef MONSTER_COL
/* monster record seen as positions (16.16) and flags */
struct monster_rec { union FX y, x; unsigned lo : 24, fb0 : 1, dead : 1, fb2 : 2, st : 2, fb6 : 2;
    unsigned short cell, type; short timer, hp; unsigned short w14; };
extern struct monster_rec g_monsters[];
extern unsigned short g_level_map;
extern int g_party_x, g_party_y;


/* While resting: looks (for each of the three monster types listed in the level header) for a living monster of
   that type on a cell that has not been seen and more than 10 cells from the party in both axes, and moves it to
   a free spot next to the party (tried in the order row+1, row-1, column-1, column+1, each only when the monster
   can stand there); the monster is then set to state 1 (awake) and 1 is returned.  If no spot is free the
   monster stays where it was.  Returns 0 when no monster arrived.
   NOTE (original behaviour): the two column attempts load the party row (g_party_y) as the monster column
   before adding the step, not the party column. */
int rest_wandering_monster(void)
{
    int type_slot, monster, type, found, old_row, old_col;

    for (type_slot = 0; type_slot < 3; type_slot++) {
        type = B00075618_b1.unk_292[type_slot];
        for (monster = 0; monster < B00075618_b1.n_monsters; monster++) {
            if (g_monsters[monster].dead) continue;
            if (MAPC[g_monsters[monster].cell].seen) continue;
            if (g_monsters[monster].type != type) continue;
            found = 0;
            if (abs(g_monsters[monster].x.s.i - ((short *)&g_party_x)[1]) > 10 &&
                abs(g_monsters[monster].y.s.i - ((short *)&g_party_y)[1]) > 10) {
                old_row = g_monsters[monster].y.v;
                old_col = g_monsters[monster].x.v;
                g_monsters[monster].x.v = g_party_x;
                g_monsters[monster].y.v = g_party_y;
                g_monsters[monster].y.s.i++;
                if (!move_can_stand_at(g_monsters[monster].y.v, g_monsters[monster].x.v, monster)) {
                    g_monsters[monster].y.v = g_party_y;
                    g_monsters[monster].y.s.i--;
                    if (!move_can_stand_at(g_monsters[monster].y.v, g_monsters[monster].x.v, monster)) {
                        g_monsters[monster].x.v = g_party_y;
                        g_monsters[monster].x.s.i--;
                        if (!move_can_stand_at(g_monsters[monster].y.v, g_monsters[monster].x.v, monster)) {
                            g_monsters[monster].x.v = g_party_y;
                            g_monsters[monster].x.s.i++;
                            if (!move_can_stand_at(g_monsters[monster].y.v, g_monsters[monster].x.v, monster)) {
                                g_monsters[monster].x.v = old_col;
                                g_monsters[monster].y.v = old_row;
                            } else found = 1;
                        } else found = 1;
                    } else found = 1;
                } else found = 1;
            }
            if (found) {
                g_monsters[monster].st = 1;
                return 1;
            }
        }
    }
    return 0;
}

#define NB T8_NB
#define PARTY_MEMBERS ((struct party_member *)&g_party)
/* Called when a member dies of poison or disease during a rest: removes from the pending counters the spells
   that the member would still have recovered.  For a mage member every missing memorised use (memorised - left)
   is subtracted from *mage_pending, for a priest member one is subtracted from *priest_pending per missing
   cell. */
#pragma pack(1)
#pragma pack()


void rest_count_unlearned(int member, int *priest_pending, int *mage_pending)
{
    int priest_slot, mage_slot, spell_level, spell; struct party_member *cell_owner;
    priest_slot = spell_caster_slot(0, member);
    mage_slot = spell_caster_slot(1, member);
    cell_owner = &PARTY_MEMBERS[member];
    for (spell_level = 0; spell_level < 8; spell_level++) {
        for (spell = 0; spell < 10; spell++) {
            if (mage_slot != 0 && cell_owner->mage_spell[spell_level][spell].memorised != 0xf && cell_owner->mage_spell[spell_level][spell].memorised != cell_owner->mage_spell[spell_level][spell].left && cell_owner->mage_spell[spell_level][spell].left < cell_owner->mage_spell[spell_level][spell].memorised) *mage_pending -= cell_owner->mage_spell[spell_level][spell].memorised - cell_owner->mage_spell[spell_level][spell].left;
            if (priest_slot != 0 && cell_owner->priest_spell[spell_level][spell].memorised != 0xf && cell_owner->priest_spell[spell_level][spell].memorised != cell_owner->priest_spell[spell_level][spell].left && cell_owner->priest_spell[spell_level][spell].left < cell_owner->priest_spell[spell_level][spell].memorised) (*priest_pending)--;
        }
    }
}

#undef PARTY_MEMBERS
#undef NB
#pragma pack()
/* ---- from src/CODE2/f144d0.c */
#define PRIEST_CELLS ((struct spell_cell *)g_member0_priest_spells)
/* During a rest: priest `caster` uses the prepared healing spell in cell (spell_level_row, index) of its priest
   book, spell number spell_id, on every living party member who is hurt, one cast at a time, until the cell has
   no casts left or the member is healed (spell_apply_cure).  *hurt_count is decremented for each member brought
   to full hit points.  For spells other than 0x57 (Lay on Hands) a timer *timer_slot is armed once to the rest minute
   `minute` + 0xf0 (the minute at which the priest's spells count as relearned); returns 1 when it was armed.
   Returns 0 at once for a cell marked not known (0xf) or with no casts left. */
extern void spell_apply_cure(int, int, int);
#define g_member0_flags (g_party[0].status)
   extern unsigned char g_portrait_dirty;
int rest_cast_cure(int caster, int spell_level_row, int index, int spell_id, int *timer_slot, int *hurt_count, int minute)
{
    int armed, target, cell_index, caster_offset;
    caster_offset = caster * MEMBER_SIZE;
    cell_index = index + (spell_level_row * 10 + caster_offset);
    if (PRIEST_CELLS[cell_index].memorised == 0xf) return 0;
    {
        if (!PRIEST_CELLS[cell_index].left) return 0;
        armed = 0;
        for (target = 0; target < 4; target++) {
            if (!(*(unsigned short *)((char *)&g_member0_flags + target * MEMBER_SIZE) & (MEMBER_GONE | MEMBER_DEAD)) && g_party[target].hp != g_party[target].hp_max) {
                while (PRIEST_CELLS[cell_index].left && g_party[target].hp < g_party[target].hp_max) {
                    spell_apply_cure(spell_id, target, caster);
                    (&g_portrait_dirty)[target] = 1;
                    hud_draw_party_panels(1);
                    PRIEST_CELLS[cell_index].left--;
                    if (spell_id != 0x57 && *timer_slot == 0) {
                        armed = 1;
                        *timer_slot = minute + 0xf0;
                    }
                }
                if (g_party[target].hp == g_party[target].hp_max) (*hurt_count)--;
            }
        }
    }
    return armed;
}

#undef PRIEST_CELLS
/* The rest command.  Refuses when rest_blocked (monsters near).  Otherwise simulates resting in steps of 10 minutes
   (each minute advances the game clock by 0x438 ticks and the time of day by 0x445) for up to 8 hours (480
   minutes), until nothing is left to recover or Escape is pressed:
     - counts what needs recovering: hurt members, mage spells to memorise (mage_pending, one use per 10-minute
       step per member) and priest members who need to pray (priest_pending, 12 hours after the first use);
     - when someone is hurt and a priest or paladin with a healing spell is present, asks whether the casters
       should heal (heal_wanted) and uses their spells (rest_cast_cure);
     - poisoned members lose 1 hit point and diseased members 3 per step, each with a one-time confirmation
       prompt; a member who would die is removed from the pending counts (rest_count_unlearned);
     - members recover 3 hit points per 24 hours of rest; paladins regain Lay on Hands each hour;
     - outdoors (level with sky) a random encounter can be triggered (rest_wandering_monster) which ends the rest;
     - messages announce each spell relearned; at the end the time rested is reported.
   NOTE (code generation): the declaration order of the locals, the dead stores to `scratch` and the
   STANDIN spellings below only steer the compiler's frame-slot and register allocation; they generate
   no code of their own and exist only to reproduce the original code generation. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#define PARTY_MEMBERS ((struct party_member *)&g_party)
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty)
int rand(void);
extern int pf_key_get(void);
extern void hud_msg_post(char *);
extern void res_string_get(char *, int);
extern char g_text_buf[];
extern int g_time_of_day, g_spellpanel_member;
extern unsigned char g_spellpanel_open;
void rest_party(void)
{
    int spell_number;
    int told_poison;
    int spell_level;
    int hurt_count;
    int mage_pending;
    int priest_pending;
    int priest_ready_minute[4];
    int minute;
    int told_disease;
    int any_pending;
    int member_index;
    int heal_wanted;
    int step;
    int mage_levels_ready;
    int mage_last_minute[4];
    int time_up;
    struct party_member *member; /* STANDIN: declaration order spell_number told_poison spell_level hurt_count mage_pending priest_pending priest_ready_minute minute told_disease any_pending member_index heal_wanted step mage_levels_ready mage_last_minute time_up member (frame-slot sort input: the memory scalars relabelled onto the handout ranks, code unchanged) */
    int scratch; /* STANDIN: dead stores below create the function'spell_number constant names in this order (ConstToTemp walks Names[N_CONSTANT]; the per-loop CONST_TEMP ids, the rough-sort tie order of the constant temps and through it the frame-slot shell sort follow it); no code */
    scratch = 0x1e0; scratch = 0x800; scratch = 0xa; scratch = -1; scratch = 0x42; scratch = 0; scratch = 0x6e; scratch = 0x50; scratch = 0x920; scratch = 0x438; scratch = MEMBER_SIZE; scratch = 0x1000; scratch = 0xff; scratch = 0x92; scratch = 0x5a0; scratch = 0x8000; scratch = 0xc000; scratch = 0xf; scratch = 0x78; scratch = -241; scratch = 0xef; scratch = 0x64; scratch = 0x11; scratch = 0x1b; scratch = 2; scratch = -256; /* STANDIN: constant-name creation order (see scratch) */
    time_up = 0;
    if (rest_blocked()) {
        strcpy(g_text_buf, g_rest_too_many_monsters);
        hud_msg_post(g_text_buf);
        hud_msg_draw();
        return;
    }
    priest_pending = mage_pending = hurt_count = 0;
    memset(priest_ready_minute, 0, sizeof(priest_ready_minute));
    for (member_index = 0; member_index < 4; member_index++) {
        if (PARTY_MEMBERS[member_index].status & MEMBER_PARALYSED) {
            g_portrait_dirty[member_index] = 1;
            ((unsigned char *)&PARTY_MEMBERS[member_index].status)[1] &= 0xef; /* STANDIN: byte view (constant temp EF of size 1 instead of FFFFEFFF of size 2) */
        }
    }
    told_poison = told_disease = 0; /* STANDIN: told_disease'spell_number store first ([esp+0x30] before [esp+0x34]) */
    for (member_index = 0; member_index < 4; member_index -= -1) { /* STANDIN: SUB -1 instead of member_index++ (constant temp -1 in loop 1 and its chain) */
        member = &PARTY_MEMBERS[member_index];
        if (!(member->status & (MEMBER_GONE | MEMBER_DEAD)) && member->hp != member->hp_max) hurt_count++;
        if (member->hp == member->hp_max && (member->status & (MEMBER_POISONED | MEMBER_DISEASED))) hurt_count++;
        if (!(member->status & (MEMBER_GONE | MEMBER_DEAD))) {
            for (spell_level = 0; spell_level < 8; spell_level++) {
                for (step = 0; step < 10; step++) {
                    if (member->caster & CASTER_MAGE) {
                        if (member->mage_spell[spell_level][step].memorised != 0xf && member->mage_spell[spell_level][step].memorised != member->mage_spell[spell_level][step].left) {
                            if (member->mage_spell[spell_level][step].left > member->mage_spell[spell_level][step].memorised) member->mage_spell[spell_level][step].left = member->mage_spell[spell_level][step].memorised;
                            else mage_pending += member->mage_spell[spell_level][step].memorised - member->mage_spell[spell_level][step].left;
                        }
                    }
                    if (member->caster & (CASTER_PRIEST | CASTER_PALADIN)) {
                        if (member->priest_spell[spell_level][step].memorised != 0xf && member->priest_spell[spell_level][step].memorised != member->priest_spell[spell_level][step].left) {
                            if (member->priest_spell[spell_level][step].left > member->priest_spell[spell_level][step].memorised) member->priest_spell[spell_level][step].left = member->priest_spell[spell_level][step].memorised;
                            else priest_ready_minute[member_index] = PRIEST_RELEARN_MINUTES;
                        }
                    }
                }
            }
        }
        if (priest_ready_minute[member_index]) priest_pending++;
    }
    g_portrait_dirty[0] = 1;
    g_portrait_dirty[1] = 1;
    g_portrait_dirty[2] = 1;
    g_portrait_dirty[3] = 1;
    any_pending = priest_pending | mage_pending;
    minute = 0;
    mage_last_minute[0] = 0;
    mage_last_minute[1] = 0;
    mage_last_minute[2] = 0;
    mage_last_minute[3] = 0;
    if (hurt_count) {
        for (member_index = 0; member_index < 4; member_index++) {
            if (!(PARTY_MEMBERS[member_index].status & (MEMBER_GONE | MEMBER_DEAD))) {
                if (spell_caster_slot(0, member_index) >= 0) {
                    if ((PARTY_MEMBERS[member_index].priest_spell[0][1].memorised != 0xf && PARTY_MEMBERS[member_index].priest_spell[0][1].memorised)
                        || (PARTY_MEMBERS[member_index].priest_spell[3][0].memorised != 0xf && PARTY_MEMBERS[member_index].priest_spell[0][1].memorised)
                        || (PARTY_MEMBERS[member_index].priest_spell[4][0].memorised != 0xf && PARTY_MEMBERS[member_index].priest_spell[0][1].memorised)
                        || (PARTY_MEMBERS[member_index].priest_spell[5][0].memorised != 0xf && PARTY_MEMBERS[member_index].priest_spell[0][1].memorised)) {
                        heal_wanted = ui_confirm_dialogue(g_rest_heal_prompt);
                        break;
                    }
                } else if (member_has_class(member_index, CLASS_PALADIN)) {
                    heal_wanted = ui_confirm_dialogue(g_rest_heal_prompt);
                    break;
                }
            }
        }
    }
    do {
        if (!hurt_count && !mage_pending && !priest_pending) break;
        for (step = 0; step < 10; step++) {
            minute++;
            g_game_clock += 0x438;
            g_time_of_day += 0x445;
            sky_hourly_update();
            if (!(g_time_of_day & 0xffff0000)) {
                for (member_index = 0; member_index < 4; member_index++) {
                    if (!(PARTY_MEMBERS[member_index].status & (MEMBER_GONE | MEMBER_DEAD))) {
                        if (PARTY_MEMBERS[member_index].cls[0] == CLASS_PALADIN) {
                            PARTY_MEMBERS[member_index].priest_spell[0][7].memorised = 1;
                            PARTY_MEMBERS[member_index].priest_spell[0][7].left = 1;
                        }
                        if (spell_caster_slot(0, member_index) >= 0) {
                            PARTY_MEMBERS[member_index].priest_spell[0][8].memorised = 1;
                            PARTY_MEMBERS[member_index].priest_spell[0][8].left = 1;
                        }
                    }
                }
            }
        }
        if (minute >= REST_MINUTES_MAX) time_up = 1;
        party_expire_effects();
        if (B00075618_b1.sky_set != 0xff && (int)((unsigned)(rand() * 100) / 0x8000) > 0x5f && rest_wandering_monster()) { /* STANDIN: divide instead of >> 15 (constant 0x8000 in the do loop) */
            clock_set(g_game_clock);
            return;
        }
        for (member_index = 0; member_index < 4; member_index++) {
            if (PARTY_MEMBERS[member_index].status < MEMBER_DEAD) {
                if (PARTY_MEMBERS[member_index].status & MEMBER_POISONED) {
                    if (PARTY_MEMBERS[member_index].hp == 1) {
                        --hurt_count; /* STANDIN: pre-decrement: changes the constant temps (-1); gives the pass-1 ties t269<t288 / t286<t413 unforced */
                        rest_count_unlearned(member_index, &priest_pending, &mage_pending);
                    }
                    combat_damage_member(member_index, 1);
                    g_portrait_dirty[member_index] = 1;
                    if (told_poison == 0) {
                        told_poison = 1;
                        if (!ui_confirm_dialogue(g_rest_poisoned_prompt)) {
                            clock_set(g_game_clock);
                            return;
                        }
                    }
                }
                if (PARTY_MEMBERS[member_index].status & MEMBER_DISEASED) {
                    if (PARTY_MEMBERS[member_index].hp <= 3) {
                        hurt_count--;
                        rest_count_unlearned(member_index, &priest_pending, &mage_pending);
                    }
                    combat_damage_member(member_index, 3);
                    g_portrait_dirty[member_index] = 1;
                    if (told_disease == 0) {
                        told_disease = 1;
                        if (!ui_confirm_dialogue(g_rest_diseased_prompt)) {
                            clock_set(g_game_clock);
                            return;
                        }
                    }
                }
            }
        }
        if (heal_wanted) {
            for (member_index = 0; member_index < 4; member_index++) {
                if (!(PARTY_MEMBERS[member_index].status & (MEMBER_GONE | MEMBER_DEAD))) {
                    if (spell_caster_slot(0, member_index) >= 0) {
                        priest_pending += rest_cast_cure(member_index, 0, 1, 0x51, &priest_ready_minute[member_index], &hurt_count, minute);
                        priest_pending += rest_cast_cure(member_index, 3, 0, 0x6e, &priest_ready_minute[member_index], &hurt_count, minute);
                        priest_pending += rest_cast_cure(member_index, 4, 0, 0x78, &priest_ready_minute[member_index], &hurt_count, minute);
                    }
                    if (member_has_class(member_index, CLASS_PALADIN)) rest_cast_cure(member_index, 0, 7, 0x57, 0, &hurt_count, minute);
                }
            }
        }
        if (minute % 60 == 0) {
            for (member_index = 0; member_index < 4; member_index++) {
                if (!(PARTY_MEMBERS[member_index].status & MEMBER_GONE) && PARTY_MEMBERS[member_index].cls[0] == CLASS_PALADIN) {
                    PARTY_MEMBERS[member_index].priest_spell[0][7].memorised = 1;
                    PARTY_MEMBERS[member_index].priest_spell[0][7].left = 1;
                }
            }
        }
        if (hurt_count && minute % 1440 == 0) {
            for (member_index = 0; member_index < 4; member_index++) {
                member = &PARTY_MEMBERS[member_index];
                if (!(member->status & (MEMBER_GONE | MEMBER_DEAD)) && member->hp != member->hp_max) {
                    member->hp += 3;
                    if (member->hp >= member->hp_max) {
                        member->hp = member->hp_max;
                        hurt_count--;
                    }
                    g_portrait_dirty[member_index] = 1;
                }
            }
        }
        hud_draw_party_panels(1);
        if (time_up) {
            if (priest_pending) {
                for (member_index = 0; member_index < 4; member_index++) {
                    member = &PARTY_MEMBERS[member_index];
                    if (!(member->status & (MEMBER_GONE | MEMBER_DEAD)) && (member->caster & (CASTER_PRIEST | CASTER_PALADIN)) && priest_ready_minute[member_index] && minute > priest_ready_minute[member_index]) {
                        priest_pending--;
                        priest_ready_minute[member_index] = 0;
                        for (spell_level = 0; spell_level < 8; spell_level++) {
                            for (step = 0; step < 10; step++) {
                                if (member->priest_spell[spell_level][step].memorised != 0xf && member->priest_spell[spell_level][step].left != member->priest_spell[spell_level][step].memorised) {
                                    member->priest_spell[spell_level][step].left = member->priest_spell[spell_level][step].memorised;
                                    sprintf(g_text_buf, g_rest_learned_fmt, PARTY_MEMBERS[member_index].name); /* STANDIN: name through its own hoisted slot ([esp+0x70]), priest_ready_minute/mage_last_minute slots and ESI/EBP of the priest-learn loop */
                                    res_string_get(g_text_buf + strlen(g_text_buf), spell_level * 10 + 0x92 + step);
                                    hud_msg_post(g_text_buf);
                                    hud_msg_draw();
                                }
                            }
                        }
                    }
                }
            }
            if (mage_pending) {
                for (member_index = 0; member_index < 4; member_index++) {
                    member = &PARTY_MEMBERS[member_index];
                    if (!(member->status & (MEMBER_GONE | MEMBER_DEAD)) && (member->caster & CASTER_MAGE)) {
                        mage_levels_ready = (minute - mage_last_minute[member_index]) / 10;
                        for (spell_level = 0; spell_level < mage_levels_ready && spell_level < 8; spell_level++) {
                            for (step = 0; step < 10; step++) {
                                if (member->mage_spell[spell_level][step].memorised != 0xf && member->mage_spell[spell_level][step].left != member->mage_spell[spell_level][step].memorised) {
                                    member->mage_spell[spell_level][step].left++;
                                    spell_number = spell_level * 10 + 0x42 + step; /* STANDIN: named spell number: add 0x42 in place in ESI before the call, mage_last_minute[member_index] store before the call, loop-1 mage nibble dl/dh */
                                    mage_last_minute[member_index] = minute;
                                    sprintf(g_text_buf, g_rest_learned_fmt, PARTY_MEMBERS[member_index].name);
                                    res_string_get(g_text_buf + strlen(g_text_buf), spell_number);
                                    hud_msg_post(g_text_buf);
                                    hud_msg_draw();
                                    mage_pending--;
                                    break;
                                }
                            }
                            if (step != 10) break;
                        }
                    }
                }
            }
        }
    } while (pf_key_peek() != 0x1b);
    if (pf_key_peek()) pf_key_get();
    if (any_pending) {
        if (g_spellpanel_open) {
            g_spellpanel_open = 2;
            spellpanel_build_list(g_spellpanel_member, (unsigned char)PARTY_MEMBERS[g_spellpanel_member].spell_level_shown);
        }
        if (g_spellpanel_open_1) {
            g_spellpanel_open_1 = 2;
            spellpanel_build_list(g_spellpanel_member_1, (unsigned char)PARTY_MEMBERS[g_spellpanel_member_1].spell_level_shown);
        }
    }
    if (minute / 60) sprintf(g_text_buf, g_rest_hours_fmt, minute / 60, minute % 60);
    else sprintf(g_text_buf, g_rest_minutes_fmt, minute % 60);
    hud_msg_post(g_text_buf);
    hud_msg_draw();
    clock_set(g_game_clock);
}

#undef PARTY_MEMBERS
#undef g_portrait_dirty

/* Which class slot (0-2) of party member `member` casts spells of the given kind (mode 0 priest, mode 1 mage), or
   -1.  A member who cannot act (MEMBER_CANNOT_ACT bits) casts nothing.  A paladin counts as a priest caster
   from level 9 on (class slot 0). */
#include "chars.h"

#define CB(i, o) (*(signed char *)(CHAR_REC(i) + (o)))
#define CW(i, o) (*(short *)(CHAR_REC(i) + (o)))
int spell_caster_slot(int mode, int member)
{
    if ((*(unsigned short *)(CHAR_REC(member) + 0x10) & MEMBER_CANNOT_ACT) == 0) {
        if (mode == 0) {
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
/* ---- spellbook_draw_list (round 71 lane FB): the cell x is x + j * 0xc (an induction of j, as spellbook_adjust_count writes it), declarations at function level in the order m, x, n, j, lev, k, ty; stand-ins marked below. Frame slots follow the unstable ShellSort of the slot-sort input (docs: lane report r71fb) */
/* spellbook_draw_list @ 0001518c: draw the six-level spell list of member ch (portrait buttons of the party at the left, sel highlighted; per level the free points and every known spell with its count) and fade in palette pal */
struct LBOX { int x, y; };
struct LSP { signed char id, cnt; };
extern int sprintf(char *, const char *, ...);
extern void *memset(void *, int, unsigned);
extern void text_set_colour(unsigned char *), pal_fade_out(unsigned char *, int, int, int, int, int), pal_fade_in(unsigned char *, int, int, int, int, int);
extern void pal_load(unsigned char *, int, char *, char *, int);
extern void text_draw_centred(int, int, int, char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_clipped(int, int, char *, int, int), res_string_get(char *, int), gfx_remap_sprite(int, unsigned char *, unsigned char *);
extern void gfx_page_show_with_item(int, short, unsigned char); extern char *str_int_to_dec(int);
#pragma aux gfx_remap_sprite modify [eax ebx ecx edx esi edi];
extern struct LSP *g_spellbook_rows[6];
extern struct LBOX g_spellbook_list_pos[];
extern int g_priest_spells_per_level[1][8], g_draw_page; extern char *g_res_base_hud; /* STANDIN: one char * declaration module-wide (options_drag_palette needs a pointer-typed -oa node; an int node changes its code); the int uses cast it */
extern unsigned char g_palette[], g_cursor_shapes[];
extern char g_text_buf[], *g_spell_level_fmt, *g_spell_max_fmt, *g_done; extern short g_held_item;
void spellbook_draw_list(int ch, int sel, int y, int pal, struct spell_cell *sk, unsigned char *mx, int nm)
{
    unsigned char c[3] = { 0, 0, 0 };
    int m;
    int h0; /* STANDIN: helper that exists only in the first RoughSortTemps input (savings 860, id between m and x): permutes the equal-savings ties there (n / j*2, ty + 2 / + 0x19 / + 0x20, the 61 group) and with them the slot-sort input; its stores are deleted by AxeDeadCode: no pass-1 node, no slot, no code */
    int x;
    int n;
    int j;
    int lev;
    int k;
    int ty;

    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    g_ui_colour_map[0x1b] = 0xf1;
    g_ui_colour_map[0] = 0xf0;
    text_set_colour(g_ui_colour_map);
    gfx_draw_resource_picture(0, 0, y, 0);
    gfx_draw_resource_picture(0xc8, 0, y + 1, 0);
    for (k = 0; k < 5; k++) {
        if (k == 4 || spell_caster_slot(ch, k) >= 0) {
            gfx_draw_res(k == sel, 0, k * 0x42 + 5, (int)g_res_base_hud + 0x4a + ch, 0);
            if (k == 4) text_draw_centred((k != sel) + 1, k * 0x42 + 6, 0x30, g_done, 1);
            else text_draw_centred((k != sel) + 1, k * 0x42 + 6, 0x30, CHAR_REC(k), 1);
        }
    }
    for (lev = 0; lev < 6; lev++) {
        memset(g_spellbook_rows[lev], -1, 0x14);
        m = lev * 10;
        x = g_spellbook_list_pos[lev].x;
        ty = g_spellbook_list_pos[lev].y;
        h0 = x; h0 = lev; /* STANDIN: two depth-1 stores of the helper (+20 each for h0, x, lev in the first rough sort only) */
        sprintf(g_text_buf, g_spell_level_fmt, lev + 1);
        text_draw_centred(x + 2, ty, 0x64, g_text_buf, 1);
        sprintf(g_text_buf, g_spell_max_fmt, *(unsigned char *)((int)mx + lev)); /* STANDIN: int-class sum for mx[lev]: IncAndInit keeps the initialisation temp of the mx + lev accumulator as a 4-byte entry ahead of the SetOnCondition byte temps (12 entries between m and the first of them, list length 131) */
        text_draw_centred(x + 0xe, ty, 0x64, g_text_buf, 1);
        x += 0x2d;
        for (n = j = 0; n < g_priest_spells_per_level[ch][lev]; n++) {
            h0 = lev; h0 = ty; /* STANDIN: two depth-2 stores of the helper (+400 each for h0, lev, ty in the first rough sort only) */
            if (sk[m + n].memorised == 0xf) continue;
            text_draw_at(x + j * 0xc, ty + 2, "[-] [+]", 1);
            text_draw_at(x + j * 0xc, ty + 0x19, str_int_to_dec(sk[m + n].memorised), 1);
            res_string_get(g_text_buf, nm + lev * 10 + n);
            text_draw_clipped(x + j * 0xc, ty + 0x20, g_text_buf, 1, 0x44);
            g_spellbook_rows[lev][j].id = n;
            g_spellbook_rows[lev][j].cnt = sk[m + n].memorised;
            j++;
        }
        x = h0; ty = n; ty = lev; /* STANDIN: dead stores (x and ty are reloaded at the loop top): the read keeps h0 through InsDead, +20 each for x, ty, n, lev in the first rough sort only; deleted by AxeDeadCode */
    }
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    pal_load(g_palette, 0, (char *)pal, "COLORS.", 0x100);
    pal_blend_toward(g_palette, 0, 0xec, 6, 3, c);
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
    gfx_remap_sprite(0, g_ui_colour_map, g_cursor_shapes);
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
    pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
}
/* ---- from src/CODE2/f15578.c */
#define text_set_colour ((void (*)(int))text_set_colour)
#define pal_fade_out ((void (*)(unsigned char *, int, int, int, int, int))pal_fade_out)
/* spellbook_leave_palette @ 00015578: reset the palette and install the identity colour map with the UI colours (gfx_remap_sprite declared with the parameter types of the module's other declaration: with a different prototype the merge aliased it and the #pragma aux, whose name is not macro-expanded, no longer applied to this call) */
void *memset(void *, int, unsigned);
extern void gfx_remap_sprite(int, unsigned char *, unsigned char *);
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
    gfx_remap_sprite(0, g_ui_colour_map, g_cursor_shapes);
    for (k = 0; k < 256; k++) g_ui_colour_map[k] = k;
    text_set_colour(0);
}

#undef text_set_colour
#undef pal_fade_out
/* ---- r62ab f15698 */
/* spellbook_adjust_count @ 00015698: click on a spell row of the six-level list of member who: raise / lower the memorised count of the spell under (x, y) within the level's points, redraw its cell and store the count in base */
struct LBOX2 { int x, y; };
struct LSP2 { signed char id, cnt; };
#define g_spellbook_list_pos ((struct LBOX2 *)g_spellbook_list_pos)
#define g_spellbook_rows ((struct LSP2 **)g_spellbook_rows)
#define g_priest_spells_per_level ((int (*)[8])g_priest_spells_per_level)
extern void gfx_set_clip(int, int, int, int), gfx_draw_picture_part_clip(int, int, int, int, int); extern int res_get(int, int);
void spellbook_adjust_count(int who, int x, int y, int font, struct spell_cell *base, unsigned char *pts, int names)
{
    int j; int row; int n; int m; int lev; int d;

    for (lev = 0; lev < 6; lev++) {
        m = lev * 10;
        if (x <= g_spellbook_list_pos[lev].x + 0x2d || x >= g_spellbook_list_pos[lev].x + 0xa5) continue;
        d = 0;
        if (y >= g_spellbook_list_pos[lev].y + 2 && y <= g_spellbook_list_pos[lev].y + 9) d = -1;
        if (y >= g_spellbook_list_pos[lev].y + 0xd && y <= g_spellbook_list_pos[lev].y + 0x15) d = 1;
        if (d == 0) continue;
        row = x - (g_spellbook_list_pos[lev].x + 0x2d);
        row /= 12;
        if (g_spellbook_rows[lev][row].id == -1) continue;
        n = 0;
        for (j = 0; j < g_priest_spells_per_level[who][lev]; j++)
            if (g_spellbook_rows[lev][j].id != -1) n += g_spellbook_rows[lev][j].cnt;
        if (n + d > pts[lev]) continue;
        if (d == -1 && g_spellbook_rows[lev][row].cnt == 0) return;
        g_spellbook_rows[lev][row].cnt += d;
        x = g_spellbook_list_pos[lev].x + 0x2d + row * 12;
        y = g_spellbook_list_pos[lev].y;
        gfx_set_draw_page(g_draw_page);
        gfx_set_clip(x, y + 1, x + 0xc, y + 0x62);
        if (lev < 3) gfx_draw_picture_part_clip(x, 0, x, 0xc, res_get(font, 0));
        else gfx_draw_picture_part_clip(x, 0, x - 0xc8, 0xc, res_get(font + 1, 0));
        gfx_set_clip(0, 0, 0x18f, 0x13f);
        text_draw_at(x, y + 2, "[-] [+]", 1);
        text_draw_at(x, y + 0x19, str_int_to_dec(g_spellbook_rows[lev][row].cnt), 1);
        res_string_get(g_text_buf, names + m + g_spellbook_rows[lev][row].id);
        text_draw_clipped(x, y + 0x20, g_text_buf, 1, 0x44);
        base[m + g_spellbook_rows[lev][row].id].memorised = g_spellbook_rows[lev][row].cnt;
        gfx_page_copy_region(g_draw_page, x, y, 0xc, 0x64);
        return;
    }
}


#undef g_spellbook_list_pos
#undef g_spellbook_rows
#undef g_priest_spells_per_level

/* ---- from src/CODE2/f15984.c */
#define pal_load ((void (*)(void *, int, int, char *, int))pal_load)
/* spellbook_palette_peek @ 00015984 */
extern void gfx_page_show(int), gfx_set_palette(void *);
extern unsigned char g_spellbook_palette_bright, g_palette[]; extern int g_draw_page;
void spellbook_palette_peek(int a, int b)
{
    if (g_spellbook_palette_bright == 0) {
        g_spellbook_palette_bright = 1;
        pal_load(g_palette, 0, b, "COLORS", 0x100);
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(0, 0, a, 0);
        gfx_draw_resource_picture(0xc8, 0, a + 1, 0);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        gfx_set_palette(g_palette);
    }
}

#undef pal_load
/* ---- from src/CODE2/f15a14.c */
#define gfx_page_show_with_item ((void (*)(int, int, int))gfx_page_show_with_item)
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette)
#define pal_blend_toward ((void (*)(unsigned char *, int, int, int, int, unsigned char *))pal_blend_toward)
#define pal_load ((void (*)(unsigned char *, int, int, char *, int))pal_load)
/* spellbook_palette_dim @ 00015a14: on the first call after a level load, load the level palette (COLORS block of file f), darken entries 0..235 by 6/8 and show it, then redraw the status panel and flip pages */
extern unsigned char g_spellbook_palette_bright, g_palette[], g_held_item_flag; extern short g_held_item; extern int g_draw_page;

void spellbook_palette_dim(int f)
{
    unsigned char c[3] = { 0, 0, 0 };
    if (g_spellbook_palette_bright) {
        g_spellbook_palette_bright = 0;
        pal_load(g_palette, 0, f, "COLORS", 0x100);
        pal_blend_toward(g_palette, 0, 0xec, 6, 3, c);
        gfx_set_palette(g_palette);
        gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
        g_draw_page ^= 1;
    }
}

#undef gfx_page_show_with_item
#undef gfx_set_palette
#undef pal_blend_toward
#undef pal_load
/* ---- from src/CODE2/f15aa4.c */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
#define g_spellbook_rows ((void **)g_spellbook_rows)
#define spellbook_draw_list ((void (*)(int, int, int, int, int, int, int))spellbook_draw_list)
#define spellbook_adjust_count ((void (*)(int, int, int, int, int, int, int))spellbook_adjust_count)
/* spellbook_menu @ 00015aa4: run the six-entry list menu of member m until a valid entry is clicked; returns the entry (4 = cancel) */
extern void *mem_alloc(int); extern void mem_free(void *);

 extern short g_mouse, g_mouse_col;
int spellbook_menu(int m, int cur, int a, int b, int c, int d, int e)
{
    int k, sel, y, r, x;
    for (k = 0; k < 6; k++) g_spellbook_rows[k] = mem_alloc(0x14);
    spellbook_draw_list(m, cur, a, b, c, d, e);
    for (;;) {
        if (!mouse_poll_buttons()) {
            if (g_mouse_col == 0x13f || g_mouse == 0x18f) spellbook_palette_peek(a, b);
            else spellbook_palette_dim(b);
            continue;
        }
        spellbook_palette_dim(b);
        if (g_mouse < 0xf) {
            y = g_mouse_col - 5;
            sel = y / 0x42;
            r = y % 0x42;
            if (r >= 0 && r < 0x30 && sel != cur) {
                if (sel == 4) break;
                if (spell_caster_slot(m, sel) >= 0) break;
            }
        }
        x = g_mouse;
        spellbook_adjust_count(m, x, g_mouse_col, a, c, d, e);
        while (mouse_poll_buttons()) ;
    }
    spellbook_leave_palette();
    for (k = 0; k < 6; k++) mem_free(g_spellbook_rows[k]);
    return sel;
}

#undef g_spellbook_rows
#undef spellbook_draw_list
#undef spellbook_adjust_count
/* ---- from src/CODE2/f15bdc.c */
/* spellbook_slots_for_level @ 00015bdc: build the spell-slot table for a character */
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];
void spellbook_slots_for_level(int mode, int i, int row, unsigned char *tbl)
{
    int k;
    memset(g_spell_slots, 0, 8);
    memmove(g_spell_slots, tbl + row * 8, 8);
    if (mode == 0) {
        if (g_party[i].cls[0] != CLASS_PALADIN) {
            for (k = 0; k < 8; k++) {
                if (g_cleric_slots[row * 8 + k]) g_spell_slots[k] += g_priest_bonus_by_wis[g_party[i].ability[ABIL_WIS][AB_CUR] * 8 + k];
            }
        }
    } else if (g_mage_max_level_by_int[g_party[i].ability[ABIL_INT][AB_CUR]] != 0) {
        for (k = g_mage_max_level_by_int[g_party[i].ability[ABIL_INT][AB_CUR]]; k < 8; k++) g_spell_slots[k] = 0;
    }
}

/* ---- from src/CODE2/wip/f15c84.c */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
/* Round 18: spellbook_screen_mage (13 lines): the original keeps r in esi (live across a call) and ok in edi, whose 1 is reused for the constant 1 arguments; ok = 1 at the loop top: 12 lines. */
/* NEAR MISS module 00015aa4..00015dcf (-oa): spellbook_menu and spellbook_slots_for_level MATCH here; spellbook_screen_mage exits through spellbook_screen_priest's epilogue. Left in both spell screens: the original evaluates spellbook_slots_for_level's row argument (with the spell_caster_slot call inline in the index, which fixes the first-loop r register) before the table ternary, and pushes the two table addresses inside the branches; here the ternary is evaluated first into eax. Tried: row as a statement, if/else with two calls, - ok for - 1. Promote the whole file (dropping f15aa4.c/f15bdc.c) once both match. 2026-11-08: spellbook_screen_priest as an if/else of two spellbook_slots_for_level calls (row expression in both) gives the right size (26 lines left: the original calls spell_caster_slot and loads the row before the class test, here after) */
#include "chars.h"
#define g_spellbook_rows ((void **)g_spellbook_rows)
/* spellbook_menu @ 00015aa4: run the six-entry list menu of member m until a valid entry is clicked; returns the entry (4 = cancel) */
extern void *mem_alloc(int); extern void mem_free(void *);

 extern short g_mouse, g_mouse_col;

/* spellbook_slots_for_level @ 00015bdc: build the spell-slot table for a character */
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];

/* spellbook_screen_priest near miss (180/176): the first loop result r is kept in ESI in the original (callee-saved) but in EDX here; declaration order and loop phrasing do not change it; otherwise identical */
/* spellbook_screen_priest @ 00015c84: priest spell memorisation screen for every priest in the party */
extern unsigned char g_paladin_slots[], g_cleric_slots[], g_spell_slots[]; extern char *g_res_base_hud;
#define CB(i, o) (*(signed char *)(CHAR_REC(i) + (o)))
#define CW(i, o) (*(short *)(CHAR_REC(i) + (o)))
int spellbook_screen_priest(void)
{
    int k, r, ok = 0;
    for (k = 0; 4 > k; k = k + 1) { r = spell_caster_slot(0, k); if (r >= 0) break; }
    if (0 <= r) {
        while (k != 4) {
            ok = 1;
            r = *(short *)(CHAR_REC(k) + 0x20 + spell_caster_slot(0, k) * 2) - 1;
            if (CB(k, 0x15) == 1) spellbook_slots_for_level(0, k, r, g_paladin_slots);
            else spellbook_slots_for_level(0, k, r, g_cleric_slots);
            k = spellbook_menu(0, k, (int)g_res_base_hud + 0x30, 0xa, (int)(CHAR_REC(k) + 0xba), (int)g_spell_slots, 0x92);
        }
    }
    return ok;
}

extern void *mem_alloc(int); extern void mem_free(void *);

 extern short g_mouse, g_mouse_col;

extern int party_wears_ring(int, int); extern unsigned char g_mage_slots[], g_spell_slots_l3;
/* Round 38: MATCH (with spellbook_screen_priest): the level-index read written CHAR_REC(k) + 0x20 + call * 2 (not CHAR_REC(k) + (0x20 + call * 2)): the base side then has as many tree nodes as the call side and the code generator evaluates k * MEMBER_SIZE first (into ESI, before the call), as the original; spellbook_screen_priest the same with ok = 1 first, which also gives both functions the shared epilogue. Round 32: ok = 1 first in the loop body: the code generator then takes the 1 of spell_caster_slot(1, k) and of the - 1 from ok's register (push edi / sub eax,edi as in the original), 48 -> 36 masked lines in module. Left: the original computes k * MEMBER_SIZE before the spell_caster_slot call and keeps it in ESI (r's register); here it is computed after the call in EDX. In the twin spellbook_screen_priest that product is a CSE shared with the class byte test; 7 index forms of the CW read (array, struct, operand orders): 36-48 */
/* spellbook_screen_mage @ 00015d34: mage spell memorisation screen for every mage in the party */
int spellbook_screen_mage(void)
{
    int k, r, ok = 0;
    for (k = 0; k < 4; k += 1) { r = spell_caster_slot(1, k); if (0 <= r) break; }
    if (r >= 0) {
        while (4 != k) {
            ok = 1;
            r = *(short *)(CHAR_REC(k) + 0x20 + spell_caster_slot(1, k) * 2) - 1;
            spellbook_slots_for_level(1, k, r, g_mage_slots);
            if (party_wears_ring(k, 0x48)) g_spell_slots_l3 <<= 1;
            k = spellbook_menu(1, k, (int)g_res_base_hud + 0x32, 0xb, (int)(CHAR_REC(k) + 0x6a), (int)g_spell_slots, 0x42);
        }
    }
    return ok;
}

#undef g_spellbook_rows
#undef CB
#undef CW
/* ---- from src/CODE2/f15dd0.c */
/* options_save @ 00015dd0: save GAME.OPT */
extern void pf_file_delete(char *); extern int pf_file_create(char *); extern void pf_file_close(int); extern int pf_file_open_rw(char *);
extern void ui_msgbox(char *, int); extern void pf_file_write(void *, unsigned, int);
extern char *g_game_opt_name, *g_options_save_failed; extern unsigned char g_opt_double_click_speed;
void options_save(void)
{
    int h;
    pf_file_delete(g_game_opt_name);
    pf_file_close(pf_file_create(g_game_opt_name));
    h = pf_file_open_rw(g_game_opt_name);
    if (h == -1) { ui_msgbox(g_options_save_failed, 0x36); return; }
    pf_file_write(&g_opt_double_click_speed, 0xe, h);
    pf_file_close(h);
}

/* ---- from src/CODE2/f15e38.c */
#define pal_load ((void (*)(void *, int, int, char *, int))pal_load)
/* options_load @ 00015e38: load GAME.OPT */
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void pf_file_close(int), gfx_set_palette(void *), snd_sfx_set_enabled(unsigned char), snd_music_set_enabled(int);
extern char *g_game_opt_name; extern unsigned char g_opt_double_click_speed, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_palette[]; extern int g_palette_set; extern char *g_cfg;
void options_load(void)
{
    int h = pf_file_open_read(g_game_opt_name);
    if (h != -1) {
        pf_file_read(&g_opt_double_click_speed, 0xe, h);
        pf_file_close(h);
        g_cfg[0x6c] = g_opt_palette_intensity;
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
        snd_sfx_set_enabled(g_opt_sound);
        snd_music_set_enabled(g_opt_music);
    }
}

#undef pal_load
/* ---- from src/CODE2/f15eec.c */
/* options_draw @ 00015eec: draw the ten option rows: label k at y = 23 + 30k and the current setting (sliders for 0, 5 and 8, check boxes for the rest) */
extern void text_draw_at(int, int, char *, int);
extern int g_draw_page; extern unsigned char g_opt_double_click_speed, g_opt_floors, g_opt_ceiling, g_opt_sky, g_opt_sprite_dither, g_opt_distancing, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_opt_step_movement;
extern char *g_option_labels[]; extern char *g_res_base_hud;
void options_draw(void)
{
    int k, ly, y;
    gfx_set_draw_page(g_draw_page);
    k = 0; ly = 0x17; y = 0xf;
    do {
        text_draw_at(ly, 0xf, g_option_labels[k], 1);
        switch (k) {
        case 0: gfx_draw_res(0, y, g_opt_double_click_speed * 10 + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 1: gfx_draw_res(g_opt_floors + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 2: gfx_draw_res(g_opt_ceiling + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 3: gfx_draw_res(g_opt_sky + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 4: gfx_draw_res(g_opt_sprite_dither + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 5: gfx_draw_res(0, y, g_opt_distancing + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 6: gfx_draw_res(g_opt_sound + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 7: gfx_draw_res(g_opt_music + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 8: gfx_draw_res(0, y, g_opt_palette_intensity * 10 + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case 9: gfx_draw_res(g_opt_step_movement + 2, y, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        }
        ly += 30; k++; y += 30;
    } while (k < 10);
}

/* ---- from src/CODE2/f16008.c */
 /* module prototype */
/* options_draw_background @ 00016008: draw the title/character-creation background: random star field, coloured frame lines, the three boxes, then load the ten portraits */
#include "world.h"
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette)
#define gfx_draw_res ((void (*)(int, int, int, char *, int))gfx_draw_res)
#define pal_load ((void (*)(unsigned char *, int, int, char *, int))pal_load)
int rand(void);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];
void options_draw_background(void)
{
    int x, y, k;
    gfx_set_draw_page(g_draw_page);
    for (y = 0; y < 400; y += 0x10)
        for (x = 0; x < 0x140; x += 8)
            gfx_draw_res((unsigned)rand() * 4 >> 15, y, x, g_res_base_hud + 0x35, 0);
    for (x = 8; x < 0x138; x += 8) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 9, 0, x, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 5, 0x180, x, g_res_base_hud + 0x35, 0);
    }
    for (y = 0x10; y < 0x180; y += 0x10) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xc, y, 0, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xe, y, 0x138, g_res_base_hud + 0x35, 0);
    }
    gfx_draw_res(8, 0, 0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0, 0x138, g_res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0x180, 0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0x180, 0x138, g_res_base_hud + 0x35, 0);
    gfx_draw_frame(0xf, 0x78, 0x18, 0x89, 0x3d);
    gfx_draw_frame(0xa5, 0x78, 0x18, 0xaf, 0x3d);
    gfx_draw_frame(0xff, 0x78, 0x18, 0xbb, 0x3d);
    text_draw_at(0x17, 0x7c, g_min, 1);
    text_draw_at(0xad, 0x7c, g_min, 1);
    text_draw_at(0x107, 0x7c, g_min, 1);
    text_draw_right(0x17, 0xfc, g_max, 1);
    text_draw_right(0xad, 0x122, g_max, 1);
    text_draw_right(0x107, 0x12d, g_max, 1);
    for (k = 0, x = 0xf; k < 10; k++, x += 0x1e)
        g_ui_saved_strips[k] = gfx_grab_sprite(x, 0x78, 0x19, 0xc8, 0xff);
    options_draw();
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
}

extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];

extern int mouse_poll_buttons(void); extern void pf_video_blit(int, int, int, void *), gfx_page_copy_region(int, int, int, int, int);
extern short g_mouse_col; extern unsigned char g_opt_double_click_speed;
/* options_drag_click_speed: drag the level slider while the button is held */
void options_drag_click_speed(void)
{
    int v;
    while (mouse_poll_buttons()) {
        v = (g_mouse_col - 0x90) / 10;
        if (v < 0) v = 0;
        if (v > 9) v = 9;
        if (v == g_opt_double_click_speed) continue;
        g_opt_double_click_speed = v;
        v *= 10;
        gfx_set_draw_page(g_draw_page);
        pf_video_blit(0, 0xf, 0x78, g_ui_saved_strips[0]);
        gfx_draw_res(1, 0xf, v + 0x78, g_res_base_hud + 0x40, 0);
        gfx_page_copy_region(g_draw_page, 0xf, 0x78, 0x19, 0xc8);
    }
}

extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];


extern unsigned char g_opt_palette_intensity, g_palette[]; extern int g_palette_set; extern char *g_cfg;
/* options_drag_palette: drag the brightness slider while the button is held, reloading the palette */
void options_drag_palette(void)
{
    int v;
    while (mouse_poll_buttons()) {
        v = (g_mouse_col - 0x90) / 10;
        if (v < 0) v = 0;
        if (v > 14) v = 14;
        if (v == g_opt_palette_intensity) continue;
        g_opt_palette_intensity = v;
        gfx_set_draw_page(g_draw_page);
        pf_video_blit(0, 0xff, 0x78, g_ui_saved_strips[8]);
        gfx_draw_res(1, 0xff, v * 10 + 0x78, g_res_base_hud + 0x40, 0);
        gfx_page_copy_region(g_draw_page, 0xff, 0x78, 0x19, 0xc8);
        g_cfg[0x6c] = g_opt_palette_intensity;
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
    }
}

#undef gfx_set_palette
#undef gfx_draw_res
#undef pal_load
/* ---- from src/CODE2/f16444.c */
/* ROUND 22: matches alone under the module set (-oa -j, flags.csv) and in module 0x13a78: `(0x80 - v) * g_opt_distancing` (the product into the register of 0x80 - v, as in the original); round 21 had lost it in module with the operands the other way. */
/* options_drag_distancing @ 00016444: drag the brightness slider (the final gamma value reuses the loop variable) */
#include "world.h"
#define pf_video_blit ((void (*)(int, int, int, int))pf_video_blit)
extern int mouse_poll_buttons(void); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_page_copy_region(int, int, int, int, int);
extern short g_mouse_col; extern unsigned char g_opt_distancing, g_view_fog_limit; extern int g_draw_page; extern char *g_res_base_hud;
void options_drag_distancing(void)
{
    int v;
    { int d; d = g_palette_set; } /* STANDIN: dead read of a scalar this function does not use - one zero-savings -oa memory node in the pass-1 conflict list; the handle below is element 5 of the 10-entry table (no node), not a variable of its own */
    while (mouse_poll_buttons()) {
        v = g_mouse_col - 0x90;
        if (v < 0) v = 0;
        if (v > 0x80) v = 0x80;
        if (v != g_opt_distancing) {
            g_opt_distancing = v;
            gfx_set_draw_page(g_draw_page);
            pf_video_blit(0, 0xa5, 0x78, g_ui_saved_strips[5]);
            gfx_draw_res(1, 0xa5, v + 0x78, (int)g_res_base_hud + 0x40, 0);
            gfx_page_copy_region(g_draw_page, 0xa5, 0x78, 0x19, 0xc8);
        }
    }
    v = B00075618_b1.fog_range;
    v = 0x80 - ((0x80 - v) * g_opt_distancing + 0x40) / 128;
    g_view_fog_limit = v;
}

#undef pf_video_blit
/* ---- from src/CODE2/f16548.c */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
/* options_screen @ 00016548: options screen loop: wait for a click, toggle or drag the option under the mouse, redraw; right button leaves */
#include "world.h"

extern void interact_toggle_step_mode(void), gfx_page_show(int), gfx_page_show_back(void);
extern void res_sprite_free(void *);
extern short g_mouse, g_mouse_col, g_mouse_buttons;

extern int g_draw_page; extern void *g_ui_saved_strips[10];
void options_screen(void)
{
    int x, y, i;
    options_draw_background();
    for (;;) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if (g_mouse_buttons & 2) break;
        x = g_mouse_col;
        y = g_mouse;
        if (x < 0x78) continue;
        y -= 0xf;
        if (y % 30 >= 25) continue;
        y /= 30;
        switch (y) {
        case 0: options_drag_click_speed(); break;
        case 1: if (x < 0xa8) g_opt_floors ^= 1; break;
        case 2: if (x < 0xa8) g_opt_ceiling ^= 1; break;
        case 3: if (x < 0xa8) g_opt_sky ^= 1; break;
        case 4: if (x < 0xa8) g_opt_sprite_dither ^= 1; break;
        case 5: options_drag_distancing(); break;
        case 6: if (x < 0xa8) { g_opt_sound ^= 1; snd_sfx_set_enabled(g_opt_sound); } break;
        case 7:
            if (x < 0xa8) {
                g_opt_music ^= 1;
                snd_music_set_enabled(g_opt_music);
                if (g_opt_music) snd_music_play_fade(B00075618_b1.music, 1, 0x9c4);
            }
            break;
        case 8: options_drag_palette(); break;
        case 9: if (x < 0xa8) interact_toggle_step_mode(); break;
        }
        options_draw();
        gfx_page_show(g_draw_page);
        gfx_page_show_back();
        g_draw_page ^= 1;
    }
    for (i = 0; i < 9; i++) res_sprite_free(g_ui_saved_strips[i]);
}

/* ---- from src/CODE2/f166e8.c */
/* save_write @ 000166e8: save the game into SAVE.DAT of the save directory under slot name slot (-1: TEMP); 1 on a write error */
#include <string.h>
#define g_spellpanel_member ((int *)&g_spellpanel_member)
#define M000718e0_iO ((char *)&g_party)
#define pf_file_write ((int (*)(void *, int, int))pf_file_write)
#pragma pack(1)
/* local G: struct container_type */
#pragma pack()
extern char g_dir_work[], g_quest_flags[], g_save_slot_names[], g_missiles[], g_npc_member_templates[];
extern int g_level, g_party_x, g_party_y, g_time_of_day;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, g_held_item; extern unsigned char g_held_item_flag, g_item_charges[], g_open_container[]; extern struct container_type g_container_types[];
extern int pf_file_create(char *), pf_file_open_rw(char *); extern void pf_file_delete(char *), pf_file_close(int); extern unsigned pf_ticks(void);
int save_write(int slot)
{
    int fh; int t;
    strcpy(g_save_path, g_dir_work);
    strcat(g_save_path, "\\");
    strcat(g_save_path, "SAVE.DAT");
    pf_file_delete(g_save_path);
    pf_file_close(pf_file_create(g_save_path));
    fh = pf_file_open_rw(g_save_path);
    if (fh == -1) return 1;
    if (slot == -1) strcpy(g_save_path, "TEMP");
    else strcpy(g_save_path, g_save_slot_names + slot * 0x32);
    if (pf_file_write(g_save_path, 0x32, fh) != 0x32) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_quest_flags, 0x20, fh) != 0x20) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_level, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_party_x, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_party_y, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_party_facing, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_detect_undead_count, 2, fh) != 2) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_detect_enemies_count, 2, fh) != 2) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_see_illusions_count, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_detect_magic_count, 2, fh) != 2) {
        pf_file_close(fh);
        return 1;
    }
    t = pf_ticks();
    if (pf_file_write(&t, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_time_of_day, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_held_item, 2, fh) != 2) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_held_item_flag, 1, fh) != 1) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(M000718e0_iO, 0x920, fh) != 0x920) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_missile_count, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_missiles, g_missile_count * 0x16, fh) != g_missile_count * 0x16) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_spellpanel_member, 8, fh) != 8) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_game_clock, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    for (t = 0; t < 0x3e; t++) {
        if (pf_file_write(g_container_types[t].slots, g_container_types[t].capacity * 2, fh) != g_container_types[t].capacity * 2) {
            pf_file_close(fh);
            return 1;
        }
        if (pf_file_write(&g_container_types[t].id_mask, 1, fh) != 1) {
            pf_file_close(fh);
            return 1;
        }
    }
    if (pf_file_write(&g_ambient_level, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(&g_light_boost, 4, fh) != 4) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_item_charges, 0xf, fh) != 0xf) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_npc_member_templates, 0x16d0, fh) != 0x16d0) {
        pf_file_close(fh);
        return 1;
    }
    if (pf_file_write(g_open_container, 0x10, fh) != 0x10) {
        pf_file_close(fh);
        return 1;
    }
    pf_file_close(fh);
    return 0;
}

#undef g_spellpanel_member
#undef M000718e0_iO
#undef pf_file_write
#pragma pack()
/* ---- from src/CODE2/f16c68.c */
/* save_update_fixture_flag @ 00016c68 */
extern unsigned char *level_find_cell_object(int, int);
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */

void save_update_fixture_flag(void)
{
    unsigned char *p = level_find_cell_object(g_party_col, g_party_row);
    g_view_spin = 0;
    if (p && p[0] == 6 && (*(int *)(p + 1) & 4) && p[6]) g_view_spin = 1;
}

/* ---- save_read (round 50) */
/* Round 50: defined here, after save_update_fixture_flag, because the original's code for it lies here (0x16cad..0x17070): save_quick_load ends in a call of it (call + ret -> jmp) and StraightenCode pushes the head (entry up to the fh == -1 return) down behind that jump at 0x17938 (recipe 172; srcpos.csv). The body is spliced as save_update_fixture_flag's extent. Matches since round 54 (save_edit_slot_name matched; its 4 extra bytes had moved the head's jne into the body). Written like its twin save_write (the save); the frame (pos, sv, sw, no, lv, t, held, h2 at 0..0x1c) is the reverse declaration order. */
/* save_read @ 00017938: load the game from SAVE.DAT of the save directory (after the slot name); 1 if it cannot be opened */
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
extern unsigned char g_spellpanel_open, g_portrait_dirty, g_portrait_dirty_1;
extern char g_dir_work[], g_quest_flags[], g_missiles[], g_npc_member_templates[];
extern unsigned char g_item_charges[], g_open_container[]; extern int g_spellpanel_member;
extern int g_party_x, g_party_y, g_time_of_day, g_member_sheet_mode, g_level, g_pending_story_event;
extern short g_detect_magic_count;
extern int pf_file_open_read(char *); extern long pf_file_seek(long, int, int);

void *memmove(void *, const void *, unsigned);
int save_read(void)
{
    int t; int lv; int no; int sw; int sv; int pos; short held; unsigned char h2;
    int fh; int r; int i; void *p;
    g_spellpanel_open = 0;
    g_spellpanel_open_1 = 0;
    strcpy(g_save_path, g_dir_work);
    strcat(g_save_path, "\\");
    strcat(g_save_path, "SAVE.DAT");
    fh = pf_file_open_read(g_save_path);
    if (fh == -1) return 1;
    pf_file_seek(0x32, 0, fh);
    pf_file_read(g_quest_flags, 0x20, fh);
    pf_file_read(&lv, 4, fh);
    pf_file_read(&g_party_x, 4, fh);
    pf_file_read(&g_party_y, 4, fh);
    pf_file_read(&pos, 4, fh);
    view_set_facing(pos);
    if (g_opt_step_movement) {
        *(unsigned short *)&g_party_x = 0x8000;
        *(unsigned short *)&g_party_y = 0x8000;
    }
    pf_file_read(&g_detect_undead_count, 2, fh);
    pf_file_read(&g_detect_enemies_count, 2, fh);
    pf_file_read(&g_see_illusions_count, 4, fh);
    pf_file_read(&g_detect_magic_count, 2, fh);
    pf_file_read(&t, 4, fh);
    pf_ticks_set(t);
    pf_file_read(&g_time_of_day, 4, fh);
    pf_file_read(&held, 2, fh);
    pf_file_read(&h2, 1, fh);
    cursor_set_held_item(held, h2);
    pf_file_read(M000718e0_iO, 0x920, fh);
    pf_file_read(&no, 4, fh);
    pf_file_read(g_missiles, no * 0x16, fh);
    for (i = 0; i < 4; i++) {
        if (M000718e0_iO[i].status & MEMBER_GONE) continue;
        if (M000718e0_iO[i].cls[0] == CLASS_PALADIN) M000718e0_iO[i].caster |= CASTER_PALADIN;
        if (M000718e0_iO[i].cls[0] == CLASS_MAGE || M000718e0_iO[i].cls[1] == CLASS_MAGE || M000718e0_iO[i].cls[2] == CLASS_MAGE) M000718e0_iO[i].caster |= CASTER_MAGE;
        if (M000718e0_iO[i].cls[0] == CLASS_CLERIC || M000718e0_iO[i].cls[1] == CLASS_CLERIC || M000718e0_iO[i].cls[2] == CLASS_CLERIC) M000718e0_iO[i].caster |= CASTER_PRIEST;
    }
    pf_file_read(&g_spellpanel_member, 8, fh);
    pf_file_read(&t, 4, fh);
    clock_set(t);
    for (t = 0; t < 0x3e; t++) {
        pf_file_read(g_container_types[t].slots, g_container_types[t].capacity * 2, fh);
        pf_file_read(&g_container_types[t].id_mask, 1, fh);
    }
    pf_file_read(&sw, 4, fh);
    pf_file_read(&sv, 4, fh);
    if ((r = pf_file_read(g_save_path, 0xf, fh)) == 0xf) memmove(g_item_charges, g_save_path, r);
    p = mem_alloc(MEMBER_SIZE);
    for (t = 0; t < 10; t++) {
        if ((r = pf_file_read(p, MEMBER_SIZE, fh)) == MEMBER_SIZE) memmove(g_npc_member_templates + r * t, p, r);
    }
    if ((r = pf_file_read(p, 0x10, fh)) == 0x10) memmove(g_open_container, p, r);
    mem_free(p);
    pf_file_close(fh);
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    shade_set_ambient(sw);
    shade_set_boost(sv);
    g_member_sheet_mode = 0;
    g_member_sheet_mode_1 = 0;
    g_member_sheet_mode_2 = 0;
    g_member_sheet_mode_3 = 0;
    g_level = -1;
    level_enter(lv);
    g_pending_story_event = 9999;
    g_missile_count = no;
    save_update_fixture_flag();
    return 0;
}
#undef M000718e0_iO


/* ---- from src/CODE2/wip/f17070.c */
#define g_ui_saved_strips ((int *)g_ui_saved_strips)
#define gfx_grab_sprite ((int (*)(int, int, int, int, int))gfx_grab_sprite)
#define pf_file_read ((void (*)(char *, int, int))pf_file_read)
/* save_list_slots matches in module 0x13a78 (round 15): the button coordinates, x = k * 2, y = k * 0x25 + 0x15, y2 = k * 0x25 + 0x1d
   and the table slot g_ui_saved_strips[k], are written from the counter, not kept as variables: the loop optimiser makes them
   induction variables and puts their initial stores after the name pointer's (the original order k, ebp, x, y, off, y2);
   `int n, k, fd` gives their frame slots. Earlier note: do-while with k = 0 first put the counter store first. */
/* save_list_slots @ 00017070: list the ten save-game slots: read each slot name (or EMPTY) and draw the buttons */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int pf_file_open_read(char *); extern void pf_file_close(int), gfx_draw_res(int, int, int, int, int), text_draw_at(int, int, char *, int);
extern char g_save_slot_names[], g_save_dir_template[];
void save_list_slots(int a)
{
    int n, k, fd;
    k = 0;
    do {
        n = k + 1;
        g_save_dir_template[4] = n / 10 + '0';
        g_save_dir_template[5] = n % 10 + '0';
        fd = pf_file_open_read(g_save_dir_template);
        if (fd == -1) {
            strcpy(g_save_slot_names + (k + 1) * 0x32, g_save_slot_empty);
        } else {
            pf_file_read(g_save_slot_names + (k + 1) * 0x32, 0x32, fd);
            pf_file_close(fd);
        }
        g_ui_saved_strips[k] = gfx_grab_sprite(k * 0x25 + 0x1d, 0x64, 0xf, 0xd8, 0xff);
        gfx_draw_res(k * 2, k * 0x25 + 0x15, 0x14, a, 0);
        text_draw_at(k * 0x25 + 0x1d, 0x64, g_save_slot_names + (k + 1) * 0x32, 1);
        k++;
    } while (k < 10);
}

#undef g_ui_saved_strips
#undef gfx_grab_sprite
#undef pf_file_read
/* ---- from src/CODE2/f1719c.c */
#define g_ui_saved_strips ((int *)g_ui_saved_strips)
#define res_sprite_free ((void (*)(int))res_sprite_free)
/* save_free_slot_images @ 0001719c: free the ten sprite handles */
 
void save_free_slot_images(void) { int k; for (k = 0; k < 10; k++) res_sprite_free(g_ui_saved_strips[k]); }

#undef g_ui_saved_strips
#undef res_sprite_free
/* ---- from src/CODE2/f171b8.c */
 /* module prototype */
 /* module prototype */
#define gfx_grab_sprite ((void *(*)(int, int, int, int, int))gfx_grab_sprite)
/* save_draw_slot_screen @ 000171b8: redraw the character-creation background (star field and frame) and the panel of party member m */
int rand(void);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);

extern int g_draw_page; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10]; extern char *g_res_base_hud;

void save_draw_slot_screen(int m)
{
    int x, y;
    gfx_set_draw_page(g_draw_page);
    for (y = 0; y < 400; y += 0x10)
        for (x = 0; x < 0x140; x += 8)
            gfx_draw_res((unsigned)rand() * 4 >> 15, y, x, (int)g_res_base_hud + 0x35, 0);
    for (x = 8; x < 0x138; x += 8) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 9, 0, x, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 5, 0x180, x, (int)g_res_base_hud + 0x35, 0);
    }
    for (y = 0x10; y < 0x180; y += 0x10) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xc, y, 0, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xe, y, 0x138, (int)g_res_base_hud + 0x35, 0);
    }
    gfx_draw_res(8, 0, 0, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0, 0x138, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0x180, 0, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0x180, 0x138, (int)g_res_base_hud + 0x35, 0);
    save_list_slots(m);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
}

#undef gfx_grab_sprite
/* ---- from src/CODE2/f17378.c */
/* save_delete_dir_files @ 00017378: delete all files of the current directory through an FCB ("???????????", DOS 13h) */
#include <string.h>

void fcb_delete(char *fcb);
#pragma aux fcb_delete = 0xb4 0x13 0xcd 0x21 parm [edx] modify [eax];
void save_delete_dir_files(void)
{
    g_fcb_wildcard[0] = 0;
    strncpy(g_fcb_wildcard + 1, "???????????", 11);
    fcb_delete(g_fcb_wildcard);
}

/* ---- from src/CODE2/f173a0.c */
/* save_copy_dir @ 000173a0: copy every file of directory src into directory dst (save-game slots); 1 on a read/write error, 0 when done or the directory is empty */
#include <string.h>
#include <dos.h>
#define pf_file_read ((void (*)(void *, int, int))pf_file_read)
#define pf_file_write ((int (*)(void *, int, int))pf_file_write)

extern int pf_file_size(char *), pf_file_open_read(char *), pf_file_create(char *), pf_file_open_rw(char *);
extern void *mem_alloc(int); extern void pf_file_close(int), pf_file_delete(char *), mem_free(void *);
int save_copy_dir(char *src, char *dst)
{
    struct find_t ff; int size, fh; void *buf;
    strcpy(g_copy_dir_mask, src);
    strcat(g_copy_dir_mask, "\\*.*");
    if (_dos_findfirst(g_copy_dir_mask, 0, &ff)) return 0;
    do {
        strcpy(g_copy_src_path, src);
        strcat(g_copy_src_path, "\\");
        strcat(g_copy_src_path, ff.name);
        size = pf_file_size(g_copy_src_path);
        fh = pf_file_open_read(g_copy_src_path);
        if (fh == -1) return 1;
        buf = mem_alloc(size);
        pf_file_read(buf, size, fh);
        pf_file_close(fh);
        strcpy(g_copy_dst_path, dst);
        strcat(g_copy_dst_path, "\\");
        strcat(g_copy_dst_path, ff.name);
        pf_file_delete(g_copy_dst_path);
        pf_file_close(pf_file_create(g_copy_dst_path));
        fh = pf_file_open_rw(g_copy_dst_path);
        if (fh == -1) {
            mem_free(buf);
            return 1;
        }
        if (pf_file_write(buf, size, fh) != size) {
            mem_free(buf);
            pf_file_close(fh);
            return 1;
        }
        pf_file_close(fh);
        mem_free(buf);
    } while (!_dos_findnext(&ff));
    return 0;
}

#undef pf_file_read
#undef pf_file_write
/* ---- from src/CODE2/wip/f175cc.c */
/* Round 54: MATCH in module context: the loop as `key = 0; while (key != 0xd) { ... }` (the do-while had the same code but one temp fewer in the slot sort input, which put key and the hoisted row*4 in each other's slots; sw.py: any single insert at 0-9 / 39-49). */
/* Round 50 (real 10.0a, 16 compiles + slot trace): the only difference is the frame slots of key (t9) and the hoisted row*4 (t17): sw.py on the trace gives the original order after removing any one of 15 later temps of the slot input (t40 .. t62, among them the loop constants 1 / 0x64 / 0xd / 2 and OFFSET g_save_name_edit) or inserting one at input 0..9 / 39..49 (a parity question). Code-neutral rewrites tried, all unchanged (7 lines): first = 1; redraw = 1 / redraw = first = 1 / y in two statements / 0x1d + row*0x25 / != 0 / continue for the Enter test / '\r' / block-scope key / first != 0 / an unused n / a block around the loop / (char)key / strlen into n at either site / the length test as two ifs / the call inside the condition / first set before strcpy / no int* or prototype cast views. This function's 4 extra bytes ([esp+4] for key) are also what keeps save_read's head off: its jne into the body crosses this function. */
/* Round 18: module 0x13a78 is -j (recipe 60): with -ox -oe -oa -ot -j in module context 12 -> 6 lines (key and the row*4 temp slots remain). */
/* Formerly NEAR MISS (flags -3s -ox -oe -ot -j -w0: the ctype tests read _IsTable with movsx, so plain char is signed in this module), 219 lines from one cause: key and the hoisted row*4 temp swap stack slots ([esp] / [esp+4]; 2 bytes longer). Declaration orders, an explicit offset variable or pointer, assignment forms tried */
/* save_edit_slot_name @ 000175cc: edit the text line of row row (save-game name): Esc returns 0, Enter copies the edited text back and returns 1; backspace deletes, printable keys append while the text fits (49 chars, 210 pixels); the first key replaces the old text */
#include <string.h>
#include <ctype.h>
#define g_ui_saved_strips ((int *)g_ui_saved_strips)
#define pf_video_blit ((void (*)(int, int, int, int))pf_video_blit)
#define pf_key_get ((int (*)(void))pf_key_get)
extern char g_save_name_edit[80]; extern int g_draw_page;
extern void text_draw_at(int, int, char *, int);
extern int text_width(char *, int);
int save_edit_slot_name(char *text, int row)
{
    int key, y, first, redraw;
    gfx_set_draw_page(g_draw_page);
    strcpy(g_save_name_edit, text);
    y = row * 0x25 + 0x1d;
    first = 1;
    redraw = first;
    key = 0;
    while (key != 0xd) {
        if (redraw) {
            pf_video_blit(0, y, 0x64, g_ui_saved_strips[row]);
            text_draw_at(y, 0x64, g_save_name_edit, 1);
            text_draw_char(0x7c, 1);
            gfx_page_copy_region(g_draw_page, y, 0x64, 0xa, 0xd8);
            redraw = 0;
        }
        key = pf_key_get();
        if (key == 0x1b) return 0;
        if (key != 0xd) {
            if (key == 8) {
                if (strlen(g_save_name_edit) > 0) {
                    redraw = 1;
                    g_save_name_edit[strlen(g_save_name_edit) - 1] = 0;
                }
            } else if (strlen(g_save_name_edit) < 0x31 && text_width(g_save_name_edit, 1) < 0xd2) {
                if (first) memset(g_save_name_edit, 0, 0x50);
                if (isalnum(key) || isspace(key) || ispunct(key)) {
                    redraw = 1;
                    g_save_name_edit[strlen(g_save_name_edit)] = key;
                }
            }
            first = 0;
        }
    }
    strcpy(text, g_save_name_edit);
    return 1;
}

#undef g_ui_saved_strips
#undef pf_video_blit
#undef pf_key_get
/* ---- from src/CODE2/f177a0.c */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
#define ui_msg_panel ((void (*)(char *))ui_msg_panel)
/* save_quick_save @ 000177a0: quick save into SAVE00\SAVE.DAT */
int mkdir(const char *); int chdir(const char *);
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
        mkdir(g_save_dir_template);
        if (chdir(g_save_dir_template)) { hud_msg_post(g_quick_save_failed); return; }
        save_delete_dir_files();
        if (chdir("..")) sys_fatal(g_dos_dir_error);
        if (save_copy_dir(g_dir_work, g_save_dir_template) == 1) { hud_msg_post(g_quick_save_failed); return; }
        g_save_dir_template[6] = '\\';
    } else ui_msg_panel(g_quick_save_no_space);
}

#undef ui_msg_panel
/* ---- from src/CODE2/m17874.c */
 /* module prototype */
 /* module prototype */
/* save_quick_load @ 00017874: prepare the save directory SAVE00: chdir into it (or report), back to the game directory, then copy the current game into it and continue with save_read (tail call, falls through). save_read is defined after save_update_fixture_flag (round 50) */
#include <direct.h>
#include <string.h>
extern unsigned char g_spellpanel_open, g_spellpanel_open_1; extern int pf_file_open_read(char *); extern char g_save_path[160], g_save_dir_template[], g_dir_work[], *g_quick_restore_failed, *g_dos_dir_error, *g_restore_no_space;
extern void hud_msg_post(char *), sys_fatal(char *); extern int save_read(void);
void save_quick_load(void)
{
    g_save_dir_template[4] = '0';
    g_save_dir_template[5] = '0';
    g_save_dir_template[6] = 0;
    if (chdir(g_save_dir_template)) {
        hud_msg_post(g_quick_restore_failed);
        return;
    }
    if (chdir("..")) sys_fatal(g_dos_dir_error);
    if (chdir(g_dir_work)) {
        hud_msg_post(g_quick_restore_failed);
        return;
    }
    save_delete_dir_files();
    if (chdir("..")) sys_fatal(g_dos_dir_error);
    if (save_copy_dir(g_save_dir_template, g_dir_work) == 1) sys_fatal(g_restore_no_space);
    g_save_dir_template[6] = '\\';
    save_read();
}



/* ---- from src/CODE2/f179e0.c */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
#define g_ui_saved_strips ((int *)g_ui_saved_strips)
#define res_sprite_free ((void (*)(int))res_sprite_free)
/* save_screen_save @ 000179e0: the save-game screen: pick a slot, confirm, create the directory and write the game; 2 = right-click cancel */
int mkdir(const char *); int chdir(const char *);
extern void sys_fatal(char *);

extern int g_draw_page; extern short g_mouse, g_mouse_col, g_mouse_buttons; extern char g_save_slot_names[], g_save_dir_template[], g_dir_work[], *g_dos_dir_error; extern char *g_res_base_hud;
int save_screen_save(void)
{
    int x, y, cx, r, n, k;
    r = 0;
    save_draw_slot_screen((int)g_res_base_hud + 0x41);
    while (1) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        x = g_mouse;
        y = g_mouse_col;
        if (g_mouse_buttons & 2) return 2;
        if (x < 0x15 || x >= 0x17b || y < 0x14 || y >= 0x5c) continue;
        x -= 0x15;
        if (x % 0x25 > 0x19) continue;
        x /= 0x25;
        gfx_set_draw_page(g_draw_page);
        cx = x * 0x25 + 0x15;
        gfx_draw_res(x * 2 + 1, cx, 0x14, (int)g_res_base_hud + 0x41, 0);
        gfx_page_copy_region(g_draw_page, cx, 0x14, 0x19, 0x48);
        if (save_edit_slot_name(g_save_slot_names + (x + 1) * 0x32, x)) {
            n = x + 1;
            if (save_write(n) == 0) {
                g_save_dir_template[4] = n / 10 + '0';
                g_save_dir_template[5] = n % 10 + '0';
                g_save_dir_template[6] = 0;
                mkdir(g_save_dir_template);
                if (chdir(g_save_dir_template) == 0) {
                    save_delete_dir_files();
                    if (chdir("..")) sys_fatal(g_dos_dir_error);
                    r = save_copy_dir(g_dir_work, g_save_dir_template);
                    g_save_dir_template[6] = '\\';
                } else {
                    r = 1;
                }
            } else {
                r = 1;
            }
        }
        break;
    }
    for (k = 0; k < 10; k++) res_sprite_free(g_ui_saved_strips[k]);
    return r;
}

#undef g_ui_saved_strips
#undef res_sprite_free
/* ---- from src/CODE2/f17b94.c */
 /* module prototype */
 /* module prototype */
 /* module prototype */
 /* module prototype */
#define g_ui_saved_strips ((int *)g_ui_saved_strips)
#define res_sprite_free ((void (*)(int))res_sprite_free)
/* save_screen_load @ 00017b94: the load-game screen: pick a slot and restore it; 1 when the slot is missing, 2 = right-click cancel */
int chdir(const char *);
extern void sys_fatal(char *);

extern int g_draw_page; extern short g_mouse, g_mouse_col, g_mouse_buttons; extern char g_save_dir_template[], g_dir_work[], *g_dos_dir_error, *g_restore_no_space; extern char *g_res_base_hud;
int save_screen_load(void)
{
    int x, y, cx, r, n, k;
    save_draw_slot_screen((int)g_res_base_hud + 0x64);
    while (1) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        x = g_mouse;
        y = g_mouse_col;
        if (g_mouse_buttons & 2) return 2;
        if (x < 0x15 || x >= 0x17b || y < 0x14 || y >= 0x5c) continue;
        x -= 0x15;
        if (x % 0x25 > 0x19) continue;
        x /= 0x25;
        gfx_set_draw_page(g_draw_page);
        cx = x * 0x25 + 0x15;
        gfx_draw_res(x * 2 + 1, cx, 0x14, (int)g_res_base_hud + 0x64, 0);
        n = x + 1;
        gfx_page_copy_region(g_draw_page, cx, 0x14, 0x19, 0x48);
        g_save_dir_template[4] = n / 10 + '0';
        g_save_dir_template[5] = n % 10 + '0';
        g_save_dir_template[6] = 0;
        if (chdir(g_dir_work) != 0) break;
        save_delete_dir_files();
        if (chdir("..")) sys_fatal(g_dos_dir_error);
        r = save_copy_dir(g_save_dir_template, g_dir_work);
        g_save_dir_template[6] = '\\';
        if (r != 1) {
            r = save_read();
            for (k = 0; k < 10; k++) res_sprite_free(g_ui_saved_strips[k]);
            return r;
        }
        sys_fatal(g_restore_no_space);
    }
    r = 1;
    for (k = 0; k < 10; k++) res_sprite_free(g_ui_saved_strips[k]);
    return r;
}

#undef g_ui_saved_strips
#undef res_sprite_free
/* ---- from src/CODE2/f17d44.c */
#define gfx_set_draw_page ((void (*)(int))gfx_set_draw_page)
/* ui_confirm_dialogue @ 00017d44: yes/no dialog: draw a stone frame from random tiles, the message and the two buttons, then wait for a click on YES (0) or NO (1) */
int rand(void);
extern void text_draw_centred(int, int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);

 extern char *g_res_base_hud;
extern short g_mouse, g_mouse_col;
int ui_confirm_dialogue(char *msg)
{
    int x, y;
    gfx_set_draw_page(*(unsigned char *)&g_draw_page); /* STANDIN: byte views of the int page flag; the address taken keeps this function without a g_draw_page -oa node */
    for (x = 0xa0; x < 0xf0; x += 0x10)
        for (y = 0x20; y < 0x120; y += 8)
            gfx_draw_res((unsigned)rand() * 4 >> 15, x, y, (int)g_res_base_hud + 0x35, 0);
    for (y = 0x20; y < 0x118; y += 8) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 9, 0xa0, y, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 5, 0xe0, y, (int)g_res_base_hud + 0x35, 0);
    }
    for (x = 0xb0; x < 0xe0; x += 0x10) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xc, x, 0x20, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xe, x, 0x118, (int)g_res_base_hud + 0x35, 0);
    }
    gfx_draw_res(8, 0xa0, 0x20, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0xa0, 0x118, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0xe0, 0x20, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0xe0, 0x118, (int)g_res_base_hud + 0x35, 0);
    text_draw_centred(0xaa, 0x20, 0x100, msg, 1);
    gfx_draw_res(0, 0xc8, 0x60, (int)g_res_base_hud + 0x63, 0);
    gfx_draw_res(2, 0xc8, 0xb0, (int)g_res_base_hud + 0x63, 0);
    gfx_page_show(g_draw_page);
    *(unsigned char *)&g_draw_page ^= 1;
    gfx_page_show_back();
    gfx_set_draw_page(*(unsigned char *)&g_draw_page);
    for (;;) {
        while (mouse_poll_buttons());
        while (!mouse_poll_buttons());
        if (g_mouse < 0xc8 || g_mouse > 0xe0) continue;
        if (g_mouse_col >= 0x60 && g_mouse_col < 0x90) {
            gfx_draw_res(1, 0xc8, 0x60, (int)g_res_base_hud + 0x63, 0);
            gfx_page_show(g_draw_page);
            *(unsigned char *)&g_draw_page ^= 1;
            gfx_set_draw_page(*(unsigned char *)&g_draw_page);
            return 0;
        }
        if (g_mouse_col >= 0xb0 && g_mouse_col < 0xe0) {
            gfx_draw_res(3, 0xc8, 0xb0, (int)g_res_base_hud + 0x63, 0);
            gfx_page_show(g_draw_page);
            *(unsigned char *)&g_draw_page ^= 1;
            gfx_set_draw_page(*(unsigned char *)&g_draw_page);
            return 1;
        }
    }
}

#undef gfx_set_draw_page
/* ---- from src/CODE2/f1803c.c */
/* ui_msg_panel @ 0001803c */
extern void gfx_page_show_back(void); extern void ui_draw_stone_frame(int, int, int, int, int);
extern void gfx_draw_text_wrapped(int, int, int, int, int, int, int); extern void gfx_page_show(int);

void ui_msg_panel(int a)
{
    gfx_page_show_back();
    ui_draw_stone_frame(g_draw_page, 0xf, 0x40, 0x32, 0xc0);
    gfx_draw_text_wrapped(0, 0x14, 0x46, 0x12, 0xb4, a, 1);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
}

/* ---- from src/CODE2/wip/f180ac.c */
/* Round 64 lane AM: MATCH in module context (realcc): the row height 0x28 as the local w (divisor, argument, product), cur and old one variable in the click block, img declared last. */
/* game_menu @ 000180ac: the game menu at the left edge: eight entries, hover highlight, click runs the entry (spells, save, load, options, quit ...) until the mouse leaves the menu */
extern void gfx_draw_image(int, int, int, void *);
extern void text_draw_centred(int, int, int, char *, int);
extern void pal_fade_in(unsigned char *, int, int, int, int, int);


extern short g_mouse, g_mouse_col, g_menu_request, g_pause_requested; extern unsigned char g_level_save_inhibit, g_ui_screen, g_frame_recapture;
extern char *g_menu_entries[], *g_restore_failed, *g_save_no_space, *g_quit_prompt;  extern char *g_res_base_hud;
void game_menu(void)
{
    int k; int cur; int old; int pb; int redraw; int px; int save; int o; int w; void *img; /* STANDIN: img declared last (frame slot order img, redraw, save) */

    if (g_mouse >= 0x40) {
        g_menu_request = 0;
        return;
    }
    g_level_save_inhibit = 1;
    clock_state_push(0);
    gfx_page_show_back();
    save = g_ui_screen;
    g_ui_screen = 3;
    gfx_set_draw_page(g_draw_page);
    redraw = 1;
    img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
    while (g_mouse < 0x40) {
        if (redraw) {
            gfx_set_draw_page(g_draw_page);
            old = g_mouse_col / 0x28;
            for (k = 0; k < 8; k++) {
                gfx_draw_res(old == k, 0, k * 0x28, (int)g_res_base_hud + 0x49, 0);
                text_draw_centred(0x1b, k * 0x28, 0x28, g_menu_entries[k], 1);
            }
            redraw = 0;
            gfx_page_copy_region(g_draw_page, 0, 0, 0x40, 0x140);
        }
        while (!mouse_poll_buttons() && g_mouse < 0x40) {
            cur = g_mouse_col / 0x28;
            if (cur == old) continue;
            o = old;
            old = cur;
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(0, 0, o * 0x28, (int)g_res_base_hud + 0x49, 0);
            text_draw_centred(0x1b, o * 0x28, 0x28, g_menu_entries[o], 1);
            gfx_draw_res(1, 0, cur * 0x28, (int)g_res_base_hud + 0x49, 0);
            text_draw_centred(0x1b, cur * 0x28, 0x28, g_menu_entries[cur], 1);
            gfx_page_copy_region(g_draw_page, 0, o * 0x28, 0x40, 0x28);
            gfx_page_copy_region(g_draw_page, 0, cur * 0x28, 0x40, 0x28);
        }
        if (!mouse_poll_buttons()) continue;
        w = 0x28; /* STANDIN: the row height as a named local, reused as the divisor, an argument and the product */
        o = old;
        old = g_mouse_col / w;
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(0, 0, o * 0x28, (int)g_res_base_hud + 0x49, 0);
        text_draw_centred(0x1b, o * 0x28, w, g_menu_entries[o], 1);
        w *= old;
        gfx_draw_res(2, 0, w, (int)g_res_base_hud + 0x49, 0);
        text_draw_centred(0x1b, w, 0x28, g_menu_entries[old], 1);
        gfx_page_copy_region(g_draw_page, 0, o * 0x28, 0x40, 0x28);
        gfx_page_copy_region(g_draw_page, 0, w, 0x40, 0x28);
        switch (g_mouse_col / 0x28) {
        case 0:
            rest_party();
            while (mouse_poll_buttons()) ;
            break;
        case 1:
            g_spellbook_palette_bright = 0;
            px = g_held_item;
            pb = g_held_item_flag;
            cursor_set_held_item(-1, 0);
            if (spellbook_screen_priest()) {
                g_frame_recapture = 0;
                view_redraw_screen();
                gfx_set_draw_page(g_draw_page);
                res_sprite_free(img);
                img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
                pal_load(g_palette, 0, (char *)g_palette_set, "COLORS", 0x100);
                redraw = 1;
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            cursor_set_held_item(px, pb);
            break;
        case 2:
            g_spellbook_palette_bright = 0;
            px = g_held_item;
            pb = g_held_item_flag;
            cursor_set_held_item(-1, 0);
            if (spellbook_screen_mage()) {
                g_frame_recapture = 0;
                view_redraw_screen();
                gfx_set_draw_page(g_draw_page);
                res_sprite_free(img);
                img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
                pal_load(g_palette, 0, (char *)g_palette_set, "COLORS", 0x100);
                redraw = 1;
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            cursor_set_held_item(px, pb);
            break;
        case 3:
            redraw = 1;
            automap_screen(0);
            break;
        case 4:
            if (save_screen_load() == 1) ui_msg_panel((int)g_restore_failed);
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(img);
            img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case 5:
            g_level_save_inhibit = 0;
            level_save_work(g_level);
            g_level_save_inhibit = 1;
            if (save_screen_save() == 1) ui_msg_panel((int)g_save_no_space);
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(img);
            img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case 6:
            if (ui_confirm_dialogue(g_quit_prompt)) {
                game_exit(-1);
                break;
            }
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(img);
            img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case 7:
            options_screen();
            options_save();
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(img);
            img = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        }
    }
    gfx_set_draw_page(g_draw_page);
    gfx_draw_image(0, 0, 0, img);
    res_sprite_free(img);
    gfx_page_copy_region(g_draw_page, 0, 0, 0x40, 0x140);
    ui_click_flush();
    g_level_save_inhibit = 0;
    g_menu_request = 0;
    g_ui_screen = save;
    clock_state_pop();
    g_pause_requested = 0;
}

/* ---- module data _DATA 00056098-0005669c (docs/data/dataown.CODE2.csv: inferred), generated by tools/data2c.py */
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
unsigned char g_pad_0005613c[3] = { 0, 0, 0 };   /* no name in the sources */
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
unsigned char g_spell_slots_tail[5] = { 0, 0, 0, 0, 0 };   /* no name in the sources */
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
/* ---- end of module data _DATA */
