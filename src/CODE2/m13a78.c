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
#define MONSTER_DEAD        2          /* bit of the monster flag byte: the monster is dead */
#define CELL_IN_VIEW        0x40       /* map cell word, bit 6: the cell is in the current view */
#define CELL_SEEN_BYTE1     4         /* second byte of the map cell word, bit 2 (word bit 10): the cell has been seen */
#define SPELL_NOT_KNOWN     0xf        /* value of a spell cell (memorised / left): the spell is not in the book */
#define STR_SPELL_NAMES_MAGE   0x42    /* string resource number of the first mage spell name */
#define STR_SPELL_NAMES_PRIEST 0x92    /* string resource number of the first priest spell name */
#define ITEM_RING_SPELL_SLOTS  0x48    /* ring that doubles the level 3 mage slots */
#define MINUTES_PER_HOUR    60
#define MINUTES_PER_DAY     1440
#define CLOCK_TICKS_PER_MINUTE 0x438   /* game clock ticks that one minute of rest advances */
#define TIME_OF_DAY_PER_MINUTE 0x445   /* time-of-day units that one minute of rest advances */
#define KEY_ESCAPE          0x1b
#define KEY_ENTER           0xd
#define KEY_BACKSPACE       8
#define SAVE_NAME_SIZE      0x32       /* bytes of a save slot name; first block of SAVE.DAT */
#define SAVE_NAME_MAX_CHARS 0x31       /* longest name the editor accepts */
#define MISSILE_RECORD_SIZE 0x16       /* bytes per missile record */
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
            if (g_member0_mage_spells[member * MEMBER_SIZE + spell_level * 10 + spell].memorised == SPELL_NOT_KNOWN) continue;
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
   not the priest one. */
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
#define PARTY_MEMBERS ((struct party_member *)&g_party)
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
struct CELL { unsigned short wall : 6, in_view : 1, door : 1, rest : 8; };
#define MAPC ((struct CELL *)&g_level_map)
extern int g_party_x, g_party_y;
extern unsigned short g_level_map;
extern void move_step_vector(int *, int *, int, int);
extern unsigned short level_door_open_state(int);


/* Is the party in an enclosed space?  Casts a ray from the party position for each of the 360 directions (step
   length 0x5000 in 16.16 map units, direction by move_step_vector) and follows it until it meets a wall or a shut
   door (door state 0x8000); returns 0 as soon as a ray passes a point where a hostile monster stands
   (move_point_in_hostile), else 1.  Used by rest_blocked: a closed-off room is a safe place to rest. */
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

/* May the party NOT rest here?  Returns 1 when resting is refused, 0 when allowed.  Always refused on level 0x1d
   east of column 0x41; always allowed in the room at columns 4-7, rows 7-0xb of level 0xb; allowed (and
   g_rest_enclosed set) when the party is in an enclosed space (rest_area_enclosed).  Otherwise refused when a
   living hostile monster stands in a cell that is in view, or within 14 cells of the party in both axes on a cell
   that has been seen.  The party cell is the high word of the 16.16 party position. */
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
        if (MONSTER_FLAGS(monster) & MONSTER_DEAD) continue;
        if (!mon_type_is_hostile(MONSTER_TYPE(monster))) continue;
        if (*(int *)((char *)&g_level_map + MONSTER_CELL(monster) * 2) & CELL_IN_VIEW) return 1;
        if (abs(MONSTER_ROW(monster) - ((short *)&g_party_y)[1]) < 0xf && abs(MONSTER_COL(monster) - ((short *)&g_party_x)[1]) < 0xf && (*(int *)((char *)&g_map_cell_seen_byte + MONSTER_CELL(monster) * 2) & CELL_SEEN_BYTE1)) return 1;
    }
    return 0;
}

#undef MONSTER_FLAGS
#undef MONSTER_TYPE
#undef MONSTER_CELL
#undef MONSTER_ROW
#undef MONSTER_COL
/* monster record (0x16 bytes) as used by this module: row and column positions (16.16), the flag byte at +11 (bit 1 = dead,
   bits 4-5 = state), cell index, type, timer and hit points */
struct monster_rec { union FX y, x; unsigned lo : 24, fb0 : 1, dead : 1, fb2 : 2, state : 2, fb6 : 2;
    unsigned short cell, type; short timer, hp; unsigned short w14; };
extern struct monster_rec g_monsters[];
extern unsigned short g_level_map;
extern int g_party_x, g_party_y;


/* While resting outdoors: looks (for each of the three wandering monster types listed in the level header) for a
   living monster of that type that is not in view and more than 10 cells from the party in both axes, and tries to
   place it next to the party: first one row below, then one row above, then (still on that row) one column to the
   left and finally one to the right, each only when move_can_stand_at accepts the spot.  The first monster that
   fits gets state 1 and 1 is returned; a monster that fits nowhere is put back where it was.  Returns 0 when no
   monster arrived.
   NOTE (original behaviour): the two column attempts load the party row (g_party_y) into the monster column
   before adding the step, not the party column, and keep the row of the previous attempt (party row - 1). */
int rest_wandering_monster(void)
{
    int type_slot, monster, type, found, old_row, old_col;

    for (type_slot = 0; type_slot < 3; type_slot++) {
        type = B00075618_b1.unk_292[type_slot];
        for (monster = 0; monster < B00075618_b1.n_monsters; monster++) {
            if (g_monsters[monster].dead) continue;
            if (MAPC[g_monsters[monster].cell].in_view) continue;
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
                g_monsters[monster].state = 1;
                return 1;
            }
        }
    }
    return 0;
}

#define NB T8_NB
#define PARTY_MEMBERS ((struct party_member *)&g_party)
/* Called when a member is about to die of poison or disease during a rest: removes from the pending counters what the
   member would still have recovered.  For a mage caster every missing use (memorised - left) is subtracted from
   *mage_pending; for a priest caster one is subtracted from *priest_pending per cell with missing uses. */
#pragma pack(1)
#pragma pack()


void rest_count_unlearned(int member, int *priest_pending, int *mage_pending)
{
    int priest_slot, mage_slot, spell_level, spell; struct party_member *member_rec;
    priest_slot = spell_caster_slot(0, member);
    mage_slot = spell_caster_slot(1, member);
    member_rec = &PARTY_MEMBERS[member];
    for (spell_level = 0; spell_level < 8; spell_level++) {
        for (spell = 0; spell < 10; spell++) {
            if (mage_slot != 0 && member_rec->mage_spell[spell_level][spell].memorised != SPELL_NOT_KNOWN && member_rec->mage_spell[spell_level][spell].memorised != member_rec->mage_spell[spell_level][spell].left && member_rec->mage_spell[spell_level][spell].left < member_rec->mage_spell[spell_level][spell].memorised) *mage_pending -= member_rec->mage_spell[spell_level][spell].memorised - member_rec->mage_spell[spell_level][spell].left;
            if (priest_slot != 0 && member_rec->priest_spell[spell_level][spell].memorised != SPELL_NOT_KNOWN && member_rec->priest_spell[spell_level][spell].memorised != member_rec->priest_spell[spell_level][spell].left && member_rec->priest_spell[spell_level][spell].left < member_rec->priest_spell[spell_level][spell].memorised) (*priest_pending)--;
        }
    }
}

#undef PARTY_MEMBERS
#undef NB
#pragma pack()
#define PRIEST_CELLS ((struct spell_cell *)g_member0_priest_spells)
/* During a rest: party member `caster` casts the healing spell spell_id, kept in cell (spell_level_row, index) of
   its priest book, on every living party member who is hurt, one cast at a time, until the cell has no casts left or
   the target is at full hit points (spell_apply_cure; the portrait and party panels are redrawn).  *hurt_count is
   decremented for each target that ends at full hit points.  For every spell except Lay on Hands (PRIEST_SPELL(1, 7))
   the timer *timer_slot is armed once, if it is still 0, to rest minute `minute` + 0xf0: from then on the caster's
   spells count as used and are relearned after that minute.  Returns 1 when the timer was armed, else 0 (also at once
   for a cell marked SPELL_NOT_KNOWN or without casts left). */
extern void spell_apply_cure(int, int, int);
#define g_member0_flags (g_party[0].status)
   extern unsigned char g_portrait_dirty;
int rest_cast_cure(int caster, int spell_level_row, int index, int spell_id, int *timer_slot, int *hurt_count, int minute)
{
    int armed, target, cell_index, caster_offset;
    caster_offset = caster * MEMBER_SIZE;
    cell_index = index + (spell_level_row * 10 + caster_offset);
    if (PRIEST_CELLS[cell_index].memorised == SPELL_NOT_KNOWN) return 0;
    {
        if (!PRIEST_CELLS[cell_index].left) return 0;
        armed = 0;
        for (target = 0; target < PARTY_SIZE; target++) {
            if (!(*(unsigned short *)((char *)&g_member0_flags + target * MEMBER_SIZE) & (MEMBER_GONE | MEMBER_DEAD)) && g_party[target].hp != g_party[target].hp_max) {
                while (PRIEST_CELLS[cell_index].left && g_party[target].hp < g_party[target].hp_max) {
                    spell_apply_cure(spell_id, target, caster);
                    (&g_portrait_dirty)[target] = 1;
                    hud_draw_party_panels(1);
                    PRIEST_CELLS[cell_index].left--;
                    if (spell_id != PRIEST_SPELL(1, 7) && *timer_slot == 0) {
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
/* The rest command (game menu entry "rest").  Refuses with a message when rest_blocked.  Otherwise simulates resting
   in steps of 10 game minutes (each minute advances the game clock by CLOCK_TICKS_PER_MINUTE and the time of day by
   TIME_OF_DAY_PER_MINUTE) until nothing is left to recover or Escape is pressed.  First it counts what needs
   recovering: hurt members (hurt_count; also members at full hit points who are poisoned or diseased), mage spell
   uses to relearn (mage_pending) and priest casters whose prayers are used up (priest_pending, ready after
   PRIEST_RELEARN_MINUTES of rest).  Per 10-minute step:
     - when someone is hurt and a priest with a healing spell (or a paladin) is present the player is asked once
       whether the casters should heal (heal_wanted); the healing spells are then cast (rest_cast_cure);
     - a poisoned member loses 1 hit point and a diseased one 3, each with a one-time continue / stop prompt; a
       member who would die is removed from the pending counts (rest_count_unlearned);
     - members regain 3 hit points per 24 hours of rest, paladins regain Lay on Hands every hour, and at the start
       of a time-of-day cycle priests and paladins get their daily abilities back (cells [0][7] and [0][8]);
     - when the level has a sky, each step has a 4 per cent chance of a wandering monster (rest_wandering_monster),
       which ends the rest;
     - once REST_MINUTES_MAX (8 hours) of rest are over, spells are relearned: a priest caster gets all prayers back
       when `minute` passes its priest_ready_minute, a mage regains one spell use per member and 10-minute step,
       lowest spell level first; each relearned spell is announced.
   At the end the time rested is reported (hours and minutes).
   NOTE (original behaviour): heal_wanted is only assigned when somebody qualifies for the healing prompt; otherwise
   it is read uninitialised.  The test for the level 4, 5 and 6 healing cells ([3][0], [4][0], [5][0]) checks the
   cell [0][1] again in its second half, and cell [5][0] is asked about but never cast.
   NOTE (code generation): the declaration order of the locals, the dead stores to `scratch` and the STANDIN
   spellings below only steer the compiler's frame-slot and register allocation; they generate no code of their own. */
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
    int i;
    int mage_levels_ready;
    int mage_last_minute[4];
    int time_up;
    struct party_member *member; /* STANDIN: declaration order of the locals; it fixes the frame-slot order and exists only to reproduce the original code generation */
    int scratch; /* STANDIN: the dead stores below only create the constants of the function in a chosen order; no code, exists only to reproduce the original code generation */
    scratch = 0x1e0; scratch = 0x800; scratch = 0xa; scratch = -1; scratch = 0x42; scratch = 0; scratch = 0x6e; scratch = 0x50; scratch = 0x920; scratch = 0x438; scratch = MEMBER_SIZE; scratch = 0x1000; scratch = 0xff; scratch = 0x92; scratch = 0x5a0; scratch = 0x8000; scratch = 0xc000; scratch = 0xf; scratch = 0x78; scratch = -241; scratch = 0xef; scratch = 0x64; scratch = 0x11; scratch = 0x1b; scratch = 2; scratch = -256; /* STANDIN: constant creation order (see scratch) */
    time_up = 0;
    if (rest_blocked()) {
        strcpy(g_text_buf, g_rest_too_many_monsters);
        hud_msg_post(g_text_buf);
        hud_msg_draw();
        return;
    }
    priest_pending = mage_pending = hurt_count = 0;
    memset(priest_ready_minute, 0, sizeof(priest_ready_minute));
    for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
        if (PARTY_MEMBERS[member_index].status & MEMBER_PARALYSED) {
            g_portrait_dirty[member_index] = 1;
            ((unsigned char *)&PARTY_MEMBERS[member_index].status)[1] &= 0xef; /* STANDIN: byte view (constant temp EF of size 1 instead of FFFFEFFF of size 2) */
        }
    }
    told_poison = told_disease = 0; /* STANDIN: told_disease is stored first; exists only to reproduce the original code generation */
    for (member_index = 0; member_index < PARTY_SIZE; member_index -= -1) { /* STANDIN: SUB -1 instead of member_index++ (constant temp -1 in loop 1 and its chain) */
        member = &PARTY_MEMBERS[member_index];
        if (!(member->status & (MEMBER_GONE | MEMBER_DEAD)) && member->hp != member->hp_max) hurt_count++;
        if (member->hp == member->hp_max && (member->status & (MEMBER_POISONED | MEMBER_DISEASED))) hurt_count++;
        if (!(member->status & (MEMBER_GONE | MEMBER_DEAD))) {
            for (spell_level = 0; spell_level < 8; spell_level++) {
                for (i = 0; i < 10; i++) {
                    if (member->caster & CASTER_MAGE) {
                        if (member->mage_spell[spell_level][i].memorised != SPELL_NOT_KNOWN && member->mage_spell[spell_level][i].memorised != member->mage_spell[spell_level][i].left) {
                            if (member->mage_spell[spell_level][i].left > member->mage_spell[spell_level][i].memorised) member->mage_spell[spell_level][i].left = member->mage_spell[spell_level][i].memorised;
                            else mage_pending += member->mage_spell[spell_level][i].memorised - member->mage_spell[spell_level][i].left;
                        }
                    }
                    if (member->caster & (CASTER_PRIEST | CASTER_PALADIN)) {
                        if (member->priest_spell[spell_level][i].memorised != SPELL_NOT_KNOWN && member->priest_spell[spell_level][i].memorised != member->priest_spell[spell_level][i].left) {
                            if (member->priest_spell[spell_level][i].left > member->priest_spell[spell_level][i].memorised) member->priest_spell[spell_level][i].left = member->priest_spell[spell_level][i].memorised;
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
        for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
            if (!(PARTY_MEMBERS[member_index].status & (MEMBER_GONE | MEMBER_DEAD))) {
                if (spell_caster_slot(0, member_index) >= 0) {
                    if ((PARTY_MEMBERS[member_index].priest_spell[0][1].memorised != SPELL_NOT_KNOWN && PARTY_MEMBERS[member_index].priest_spell[0][1].memorised)
                        || (PARTY_MEMBERS[member_index].priest_spell[3][0].memorised != SPELL_NOT_KNOWN && PARTY_MEMBERS[member_index].priest_spell[0][1].memorised)
                        || (PARTY_MEMBERS[member_index].priest_spell[4][0].memorised != SPELL_NOT_KNOWN && PARTY_MEMBERS[member_index].priest_spell[0][1].memorised)
                        || (PARTY_MEMBERS[member_index].priest_spell[5][0].memorised != SPELL_NOT_KNOWN && PARTY_MEMBERS[member_index].priest_spell[0][1].memorised)) {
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
        for (i = 0; i < 10; i++) {
            minute++;
            g_game_clock += CLOCK_TICKS_PER_MINUTE;
            g_time_of_day += TIME_OF_DAY_PER_MINUTE;
            sky_hourly_update();
            if (!(g_time_of_day & 0xffff0000)) {
                for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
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
        for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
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
            for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
                if (!(PARTY_MEMBERS[member_index].status & (MEMBER_GONE | MEMBER_DEAD))) {
                    if (spell_caster_slot(0, member_index) >= 0) {
                        priest_pending += rest_cast_cure(member_index, 0, 1, PRIEST_SPELL(1, 1), &priest_ready_minute[member_index], &hurt_count, minute);
                        priest_pending += rest_cast_cure(member_index, 3, 0, PRIEST_SPELL(4, 0), &priest_ready_minute[member_index], &hurt_count, minute);
                        priest_pending += rest_cast_cure(member_index, 4, 0, PRIEST_SPELL(5, 0), &priest_ready_minute[member_index], &hurt_count, minute);
                    }
                    if (member_has_class(member_index, CLASS_PALADIN)) rest_cast_cure(member_index, 0, 7, PRIEST_SPELL(1, 7), 0, &hurt_count, minute);
                }
            }
        }
        if (minute % MINUTES_PER_HOUR == 0) {
            for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
                if (!(PARTY_MEMBERS[member_index].status & MEMBER_GONE) && PARTY_MEMBERS[member_index].cls[0] == CLASS_PALADIN) {
                    PARTY_MEMBERS[member_index].priest_spell[0][7].memorised = 1;
                    PARTY_MEMBERS[member_index].priest_spell[0][7].left = 1;
                }
            }
        }
        if (hurt_count && minute % MINUTES_PER_DAY == 0) {
            for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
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
                for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
                    member = &PARTY_MEMBERS[member_index];
                    if (!(member->status & (MEMBER_GONE | MEMBER_DEAD)) && (member->caster & (CASTER_PRIEST | CASTER_PALADIN)) && priest_ready_minute[member_index] && minute > priest_ready_minute[member_index]) {
                        priest_pending--;
                        priest_ready_minute[member_index] = 0;
                        for (spell_level = 0; spell_level < 8; spell_level++) {
                            for (i = 0; i < 10; i++) {
                                if (member->priest_spell[spell_level][i].memorised != SPELL_NOT_KNOWN && member->priest_spell[spell_level][i].left != member->priest_spell[spell_level][i].memorised) {
                                    member->priest_spell[spell_level][i].left = member->priest_spell[spell_level][i].memorised;
                                    sprintf(g_text_buf, g_rest_learned_fmt, PARTY_MEMBERS[member_index].name); /* STANDIN: the member name goes through its own hoisted slot; exists only to reproduce the original code generation */
                                    res_string_get(g_text_buf + strlen(g_text_buf), spell_level * 10 + STR_SPELL_NAMES_PRIEST + i);
                                    hud_msg_post(g_text_buf);
                                    hud_msg_draw();
                                }
                            }
                        }
                    }
                }
            }
            if (mage_pending) {
                for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
                    member = &PARTY_MEMBERS[member_index];
                    if (!(member->status & (MEMBER_GONE | MEMBER_DEAD)) && (member->caster & CASTER_MAGE)) {
                        mage_levels_ready = (minute - mage_last_minute[member_index]) / 10;
                        for (spell_level = 0; spell_level < mage_levels_ready && spell_level < 8; spell_level++) {
                            for (i = 0; i < 10; i++) {
                                if (member->mage_spell[spell_level][i].memorised != SPELL_NOT_KNOWN && member->mage_spell[spell_level][i].left != member->mage_spell[spell_level][i].memorised) {
                                    member->mage_spell[spell_level][i].left++;
                                    spell_number = spell_level * 10 + STR_SPELL_NAMES_MAGE + i; /* STANDIN: named spell number computed in place before the call; exists only to reproduce the original code generation */
                                    mage_last_minute[member_index] = minute;
                                    sprintf(g_text_buf, g_rest_learned_fmt, PARTY_MEMBERS[member_index].name);
                                    res_string_get(g_text_buf + strlen(g_text_buf), spell_number);
                                    hud_msg_post(g_text_buf);
                                    hud_msg_draw();
                                    mage_pending--;
                                    break;
                                }
                            }
                            if (i != 10) break;
                        }
                    }
                }
            }
        }
    } while (pf_key_peek() != KEY_ESCAPE);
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
    if (minute / MINUTES_PER_HOUR) sprintf(g_text_buf, g_rest_hours_fmt, minute / MINUTES_PER_HOUR, minute % MINUTES_PER_HOUR);
    else sprintf(g_text_buf, g_rest_minutes_fmt, minute % MINUTES_PER_HOUR);
    hud_msg_post(g_text_buf);
    hud_msg_draw();
    clock_set(g_game_clock);
}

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
extern void text_draw_at(int, int, char *, int), text_draw_clipped(int, int, char *, int, int), res_string_get(char *, int), gfx_remap_sprite(int, unsigned char *, unsigned char *);
extern void gfx_page_show_with_item(int, short, unsigned char); extern char *str_int_to_dec(int);
#pragma aux gfx_remap_sprite modify [eax ebx ecx edx esi edi];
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
    gfx_remap_sprite(0, g_ui_colour_map, g_cursor_shapes);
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


#undef g_spellbook_list_pos
#undef g_spellbook_rows
#undef g_priest_spells_per_level

#define pal_load ((void (*)(void *, int, int, char *, int))pal_load) /* STANDIN: retypes pal_load; exists only to reproduce the original code generation */
/* Called while the mouse is at the screen edge on a spell screen: once (flag g_spellbook_palette_bright), loads the
   full-brightness palette palette_res, redraws the background picture picture_res and shows it. */
extern void gfx_page_show(int), gfx_set_palette(void *);
extern unsigned char g_spellbook_palette_bright, g_palette[]; extern int g_draw_page;
void spellbook_palette_peek(int picture_res, int palette_res)
{
    if (g_spellbook_palette_bright == 0) {
        g_spellbook_palette_bright = 1;
        pal_load(g_palette, 0, palette_res, "COLORS", 0x100);
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(0, 0, picture_res, 0);
        gfx_draw_resource_picture(0xc8, 0, picture_res + 1, 0);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        gfx_set_palette(g_palette);
    }
}

#undef pal_load
#define gfx_page_show_with_item ((void (*)(int, int, int))gfx_page_show_with_item) /* STANDIN: retypes gfx_page_show_with_item; exists only to reproduce the original code generation */
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette) /* STANDIN: retypes gfx_set_palette; exists only to reproduce the original code generation */
#define pal_blend_toward ((void (*)(unsigned char *, int, int, int, int, unsigned char *))pal_blend_toward) /* STANDIN: retypes pal_blend_toward; exists only to reproduce the original code generation */
#define pal_load ((void (*)(unsigned char *, int, int, char *, int))pal_load) /* STANDIN: retypes pal_load; exists only to reproduce the original code generation */
/* Counterpart of spellbook_palette_peek: when the full-brightness palette is showing, reloads palette palette_res
   darkened to 6/8 for the entries 0-0xeb (the spell screen is normally shown dimmed), shows it and redraws the
   page with the held item. */
extern unsigned char g_spellbook_palette_bright, g_palette[], g_held_item_flag; extern short g_held_item; extern int g_draw_page;

void spellbook_palette_dim(int palette_res)
{
    unsigned char black[3] = { 0, 0, 0 };
    if (g_spellbook_palette_bright) {
        g_spellbook_palette_bright = 0;
        pal_load(g_palette, 0, palette_res, "COLORS", 0x100);
        pal_blend_toward(g_palette, 0, 0xec, 6, 3, black);
        gfx_set_palette(g_palette);
        gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
        g_draw_page ^= 1;
    }
}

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
extern void *mem_alloc(int); extern void mem_free(void *);

 extern short g_mouse, g_mouse_col;
int spellbook_menu(int kind, int selected, int picture_res, int palette_res, int cells, int level_points, int name_base)
{
    int k, clicked, button_y, button_row, click_x;
    for (k = 0; k < 6; k++) g_spellbook_rows[k] = mem_alloc(0x14);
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
    for (k = 0; k < 6; k++) mem_free(g_spellbook_rows[k]);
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
        if (g_party[member].cls[0] != CLASS_PALADIN) {
            for (k = 0; k < 8; k++) {
                if (g_cleric_slots[table_row * 8 + k]) g_spell_slots[k] += g_priest_bonus_by_wis[g_party[member].ability[ABIL_WIS][AB_CUR] * 8 + k];
            }
        }
    } else if (g_mage_max_level_by_int[g_party[member].ability[ABIL_INT][AB_CUR]] != 0) {
        for (k = g_mage_max_level_by_int[g_party[member].ability[ABIL_INT][AB_CUR]]; k < 8; k++) g_spell_slots[k] = 0;
    }
}

#include "chars.h"
#define g_spellbook_rows ((void **)g_spellbook_rows) /* STANDIN: retypes the column tables; exists only to reproduce the original code generation */
extern void *mem_alloc(int); extern void mem_free(void *);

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

extern void *mem_alloc(int); extern void mem_free(void *);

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

#undef g_spellbook_rows
#undef CB
#undef CW
/* Writes the 14 option bytes (g_opt_double_click_speed onwards) to GAME.OPT, replacing the file; shows an error
   message box (g_options_save_failed) when the file cannot be reopened for writing. */
extern void pf_file_delete(char *); extern int pf_file_create(char *); extern void pf_file_close(int); extern int pf_file_open_rw(char *);
extern void ui_msgbox(char *, int); extern void pf_file_write(void *, unsigned, int);
extern char *g_game_opt_name, *g_options_save_failed; extern unsigned char g_opt_double_click_speed;
void options_save(void)
{
    int file;
    pf_file_delete(g_game_opt_name);
    pf_file_close(pf_file_create(g_game_opt_name));
    file = pf_file_open_rw(g_game_opt_name);
    if (file == -1) { ui_msgbox(g_options_save_failed, 0x36); return; }
    pf_file_write(&g_opt_double_click_speed, 0xe, file);
    pf_file_close(file);
}

#define pal_load ((void (*)(void *, int, int, char *, int))pal_load) /* STANDIN: retypes pal_load; exists only to reproduce the original code generation */
/* Reads the 14 option bytes from GAME.OPT (if the file exists) and applies them: the palette intensity (copied to
   g_cfg[0x6c]; the palette is reloaded and installed), sound effects on / off and music on / off.  Does nothing
   when the file does not exist (the defaults stay). */
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void pf_file_close(int), gfx_set_palette(void *), snd_sfx_set_enabled(unsigned char), snd_music_set_enabled(int);
extern char *g_game_opt_name; extern unsigned char g_opt_double_click_speed, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_palette[]; extern int g_palette_set; extern char *g_cfg;
void options_load(void)
{
    int file = pf_file_open_read(g_game_opt_name);
    if (file != -1) {
        pf_file_read(&g_opt_double_click_speed, 0xe, file);
        pf_file_close(file);
        g_cfg[0x6c] = g_opt_palette_intensity;
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
        snd_sfx_set_enabled(g_opt_sound);
        snd_music_set_enabled(g_opt_music);
    }
}

#undef pal_load
/* Draws the ten option columns of the options screen (spaced 30 pixels apart; each has its label at the top and a
   control below) on the draw page: a slider handle for the double-click speed, distancing and palette intensity
   (handle offset = value * 10, value and value * 10 respectively) and an on / off check box (picture 2 or 3 of the
   resource) for the others. */
extern void text_draw_at(int, int, char *, int);
extern int g_draw_page; extern unsigned char g_opt_double_click_speed, g_opt_floors, g_opt_ceiling, g_opt_sky, g_opt_sprite_dither, g_opt_distancing, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_opt_step_movement;
extern char *g_option_labels[]; extern char *g_res_base_hud;
void options_draw(void)
{
    int row, label_pos, handle_pos;
    gfx_set_draw_page(g_draw_page);
    row = 0; label_pos = 0x17; handle_pos = 0xf;
    do {
        text_draw_at(label_pos, 0xf, g_option_labels[row], 1);
        switch (row) {
        case OPT_CLICK_SPEED: gfx_draw_res(0, handle_pos, g_opt_double_click_speed * 10 + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_FLOORS: gfx_draw_res(g_opt_floors + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_CEILING: gfx_draw_res(g_opt_ceiling + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_SKY: gfx_draw_res(g_opt_sky + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_SPRITE_DITHER: gfx_draw_res(g_opt_sprite_dither + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_DISTANCING: gfx_draw_res(0, handle_pos, g_opt_distancing + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_SOUND: gfx_draw_res(g_opt_sound + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_MUSIC: gfx_draw_res(g_opt_music + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_PALETTE: gfx_draw_res(0, handle_pos, g_opt_palette_intensity * 10 + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_STEP_MOVEMENT: gfx_draw_res(g_opt_step_movement + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        }
        label_pos += 30; row++; handle_pos += 30;
    } while (row < 10);
}

/* Draws the options screen background: a field of random stone tiles with a random stone border and corner
   pieces, the three framed slider tracks with their MIN / MAX captions, grabs the strip behind each of the ten
   option columns (g_ui_saved_strips, restored while a handle is dragged), draws the options (options_draw) and
   shows the page.  NOTE: the tile drawing calls take (x, y) but the first loop variable named y runs over the
   400 pixel width and x over the 320 pixel height. */
#include "world.h"
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette) /* STANDIN: retypes gfx_set_palette; exists only to reproduce the original code generation */
#define gfx_draw_res ((void (*)(int, int, int, char *, int))gfx_draw_res) /* STANDIN: retypes gfx_draw_res; exists only to reproduce the original code generation */
#define pal_load ((void (*)(unsigned char *, int, int, char *, int))pal_load) /* STANDIN: retypes pal_load; exists only to reproduce the original code generation */
int rand(void);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];
void options_draw_background(void)
{
    int x, y, row;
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
    for (row = 0, x = 0xf; row < 10; row++, x += 0x1e)
        g_ui_saved_strips[row] = gfx_grab_sprite(x, 0x78, 0x19, 0xc8, 0xff);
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
/* Drags the double-click speed slider while the mouse button is held: the value 0..9 follows the mouse position
   (y - 0x90) / 10; each change is stored in g_opt_double_click_speed and the handle redrawn over the saved strip. */
void options_drag_click_speed(void)
{
    int value;
    while (mouse_poll_buttons()) {
        value = (g_mouse_col - 0x90) / 10;
        if (value < 0) value = 0;
        if (value > 9) value = 9;
        if (value == g_opt_double_click_speed) continue;
        g_opt_double_click_speed = value;
        value *= 10;
        gfx_set_draw_page(g_draw_page);
        pf_video_blit(0, 0xf, 0x78, g_ui_saved_strips[OPT_CLICK_SPEED]);
        gfx_draw_res(1, 0xf, value + 0x78, g_res_base_hud + 0x40, 0);
        gfx_page_copy_region(g_draw_page, 0xf, 0x78, 0x19, 0xc8);
    }
}

extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];


extern unsigned char g_opt_palette_intensity, g_palette[]; extern int g_palette_set; extern char *g_cfg;
/* Drags the palette intensity slider (value 0..14, from (y - 0x90) / 10) while the mouse button is held: each change
   is stored in g_opt_palette_intensity and g_cfg[0x6c], the handle is redrawn and the palette reloaded and installed. */
void options_drag_palette(void)
{
    int value;
    while (mouse_poll_buttons()) {
        value = (g_mouse_col - 0x90) / 10;
        if (value < 0) value = 0;
        if (value > 14) value = 14;
        if (value == g_opt_palette_intensity) continue;
        g_opt_palette_intensity = value;
        gfx_set_draw_page(g_draw_page);
        pf_video_blit(0, 0xff, 0x78, g_ui_saved_strips[OPT_PALETTE]);
        gfx_draw_res(1, 0xff, value * 10 + 0x78, g_res_base_hud + 0x40, 0);
        gfx_page_copy_region(g_draw_page, 0xff, 0x78, 0x19, 0xc8);
        g_cfg[0x6c] = g_opt_palette_intensity;
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
    }
}

#undef gfx_set_palette
#undef gfx_draw_res
#undef pal_load
/* Drags the distancing slider (0..0x80) while the mouse button is held, then recomputes the depth-shading limit
   g_view_fog_limit from the level header's fog range and the chosen value:
   limit = 0x80 - ((0x80 - fog_range) * distancing + 0x40) / 128. */
#include "world.h"
#define pf_video_blit ((void (*)(int, int, int, int))pf_video_blit) /* STANDIN: retypes pf_video_blit; exists only to reproduce the original code generation */
extern int mouse_poll_buttons(void); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_page_copy_region(int, int, int, int, int);
extern short g_mouse_col; extern unsigned char g_opt_distancing, g_view_fog_limit; extern int g_draw_page; extern char *g_res_base_hud;
void options_drag_distancing(void)
{
    int value;
    { int d; d = g_palette_set; } /* STANDIN: dead read of a scalar this function does not use; a zero-savings memory node that steers the register allocator; exists only to reproduce the original code generation */
    while (mouse_poll_buttons()) {
        value = g_mouse_col - 0x90;
        if (value < 0) value = 0;
        if (value > 0x80) value = 0x80;
        if (value != g_opt_distancing) {
            g_opt_distancing = value;
            gfx_set_draw_page(g_draw_page);
            pf_video_blit(0, 0xa5, 0x78, g_ui_saved_strips[OPT_DISTANCING]);
            gfx_draw_res(1, 0xa5, value + 0x78, (int)g_res_base_hud + 0x40, 0);
            gfx_page_copy_region(g_draw_page, 0xa5, 0x78, 0x19, 0xc8);
        }
    }
    value = B00075618_b1.fog_range;
    value = 0x80 - ((0x80 - value) * g_opt_distancing + 0x40) / 128;
    g_view_fog_limit = value;
}

#undef pf_video_blit
/* The options screen: draws it, then repeatedly waits for a mouse click and handles the option column under the
   mouse (click speed, distancing and palette intensity are dragged sliders; the others are toggled when the
   click lies in the check box part, y < 0xa8; sound and music apply at once and switching the music on restarts
   the level music; step movement is toggled by interact_toggle_step_mode) and redraws, until the right mouse
   button is pressed.  Frees the saved handle strips on exit.
   NOTE (original behaviour): only the first nine of the ten saved strips are freed (the loop stops at 9). */
#include "world.h"

extern void interact_toggle_step_mode(void), gfx_page_show(int), gfx_page_show_back(void);
extern void res_sprite_free(void *);
extern short g_mouse, g_mouse_col, g_mouse_buttons;

extern int g_draw_page; extern void *g_ui_saved_strips[10];
void options_screen(void)
{
    int mouse_y, mouse_x, strip;
    options_draw_background();
    for (;;) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if (g_mouse_buttons & 2) break;
        mouse_y = g_mouse_col;
        mouse_x = g_mouse;
        if (mouse_y < 0x78) continue;
        mouse_x -= 0xf;
        if (mouse_x % 30 >= 25) continue;
        mouse_x /= 30;
        switch (mouse_x) {
        case OPT_CLICK_SPEED: options_drag_click_speed(); break;
        case OPT_FLOORS: if (mouse_y < 0xa8) g_opt_floors ^= 1; break;
        case OPT_CEILING: if (mouse_y < 0xa8) g_opt_ceiling ^= 1; break;
        case OPT_SKY: if (mouse_y < 0xa8) g_opt_sky ^= 1; break;
        case OPT_SPRITE_DITHER: if (mouse_y < 0xa8) g_opt_sprite_dither ^= 1; break;
        case OPT_DISTANCING: options_drag_distancing(); break;
        case OPT_SOUND: if (mouse_y < 0xa8) { g_opt_sound ^= 1; snd_sfx_set_enabled(g_opt_sound); } break;
        case OPT_MUSIC:
            if (mouse_y < 0xa8) {
                g_opt_music ^= 1;
                snd_music_set_enabled(g_opt_music);
                if (g_opt_music) snd_music_play_fade(B00075618_b1.music, 1, 0x9c4);
            }
            break;
        case OPT_PALETTE: options_drag_palette(); break;
        case OPT_STEP_MOVEMENT: if (mouse_y < 0xa8) interact_toggle_step_mode(); break;
        }
        options_draw();
        gfx_page_show(g_draw_page);
        gfx_page_show_back();
        g_draw_page ^= 1;
    }
    for (strip = 0; strip < 9; strip++) res_sprite_free(g_ui_saved_strips[strip]);
}

/* Writes the game state to SAVE.DAT in the work directory (replacing the file).  slot is the save slot whose name
   is stored first (-1 = the name TEMP; slot 0 is the quick save, slots 1-10 the save screen).  Blocks in file
   order: slot name (SAVE_NAME_SIZE bytes), quest flags (0x20),
   level, party x, y and facing (4 each), detect-undead, detect-enemies counts (2 each), see-illusions (4),
   detect-magic (2), raw tick count (4), time of day (4), held item (2) and its flag (1), the four party
   members (0x920), missile count (4) and the missile records (MISSILE_RECORD_SIZE each), the spell panel members (8), the game
   clock (4), the container types (slot array of capacity * 2 bytes plus the identified mask byte each),
   ambient light level and light boost (4 each), item charges (0xf), the ten NPC member templates (0x16d0) and the
   open container (0x10).  Returns 1 when the file cannot be created or a write comes up short, else 0.
   `tmp` is first the raw tick count that is written, then the container type index. */
#include <string.h>
#define g_spellpanel_member ((int *)&g_spellpanel_member) /* STANDIN: views the spell panel members as an int array; exists only to reproduce the original code generation */
#define M000718e0_iO ((char *)&g_party) /* STANDIN: views the party as bytes; exists only to reproduce the original code generation */
#define pf_file_write ((int (*)(void *, int, int))pf_file_write) /* STANDIN: retypes pf_file_write; exists only to reproduce the original code generation */
#pragma pack(1)
/* local G: struct container_type */
#pragma pack()
extern char g_dir_work[], g_quest_flags[], g_save_slot_names[], g_missiles[], g_npc_member_templates[];
extern int g_level, g_party_x, g_party_y, g_time_of_day;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, g_held_item; extern unsigned char g_held_item_flag, g_item_charges[], g_open_container[]; extern struct container_type g_container_types[];
extern int pf_file_create(char *), pf_file_open_rw(char *); extern void pf_file_delete(char *), pf_file_close(int); extern unsigned pf_ticks(void);
int save_write(int slot)
{
    int file; int tmp;
    strcpy(g_save_path, g_dir_work);
    strcat(g_save_path, "\\");
    strcat(g_save_path, "SAVE.DAT");
    pf_file_delete(g_save_path);
    pf_file_close(pf_file_create(g_save_path));
    file = pf_file_open_rw(g_save_path);
    if (file == -1) return 1;
    if (slot == -1) strcpy(g_save_path, "TEMP");
    else strcpy(g_save_path, g_save_slot_names + slot * SAVE_NAME_SIZE);
    if (pf_file_write(g_save_path, SAVE_NAME_SIZE, file) != SAVE_NAME_SIZE) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(g_quest_flags, 0x20, file) != 0x20) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_level, 4, file) != 4) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_party_x, 4, file) != 4) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_party_y, 4, file) != 4) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_party_facing, 4, file) != 4) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_detect_undead_count, 2, file) != 2) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_detect_enemies_count, 2, file) != 2) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_see_illusions_count, 4, file) != 4) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_detect_magic_count, 2, file) != 2) {
        pf_file_close(file);
        return 1;
    }
    tmp = pf_ticks();
    if (pf_file_write(&tmp, 4, file) != 4) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_time_of_day, 4, file) != 4) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_held_item, 2, file) != 2) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_held_item_flag, 1, file) != 1) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(M000718e0_iO, 0x920, file) != 0x920) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_missile_count, 4, file) != 4) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(g_missiles, g_missile_count * MISSILE_RECORD_SIZE, file) != g_missile_count * MISSILE_RECORD_SIZE) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(g_spellpanel_member, 8, file) != 8) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_game_clock, 4, file) != 4) {
        pf_file_close(file);
        return 1;
    }
    for (tmp = 0; tmp < CONTAINER_TYPE_COUNT; tmp++) {
        if (pf_file_write(g_container_types[tmp].slots, g_container_types[tmp].capacity * 2, file) != g_container_types[tmp].capacity * 2) {
            pf_file_close(file);
            return 1;
        }
        if (pf_file_write(&g_container_types[tmp].id_mask, 1, file) != 1) {
            pf_file_close(file);
            return 1;
        }
    }
    if (pf_file_write(&g_ambient_level, 4, file) != 4) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(&g_light_boost, 4, file) != 4) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(g_item_charges, 0xf, file) != 0xf) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(g_npc_member_templates, 0x16d0, file) != 0x16d0) {
        pf_file_close(file);
        return 1;
    }
    if (pf_file_write(g_open_container, 0x10, file) != 0x10) {
        pf_file_close(file);
        return 1;
    }
    pf_file_close(file);
    return 0;
}

#undef g_spellpanel_member
#undef M000718e0_iO
#undef pf_file_write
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
    int tmp; int level_number; int missile_count; int ambient_level; int light_boost; int facing; short held_item; unsigned char held_flag;
    int file; int count_read; int member; void *buffer;
    g_spellpanel_open = 0;
    g_spellpanel_open_1 = 0;
    strcpy(g_save_path, g_dir_work);
    strcat(g_save_path, "\\");
    strcat(g_save_path, "SAVE.DAT");
    file = pf_file_open_read(g_save_path);
    if (file == -1) return 1;
    pf_file_seek(SAVE_NAME_SIZE, 0, file);
    pf_file_read(g_quest_flags, 0x20, file);
    pf_file_read(&level_number, 4, file);
    pf_file_read(&g_party_x, 4, file);
    pf_file_read(&g_party_y, 4, file);
    pf_file_read(&facing, 4, file);
    view_set_facing(facing);
    if (g_opt_step_movement) {
        *(unsigned short *)&g_party_x = 0x8000;
        *(unsigned short *)&g_party_y = 0x8000;
    }
    pf_file_read(&g_detect_undead_count, 2, file);
    pf_file_read(&g_detect_enemies_count, 2, file);
    pf_file_read(&g_see_illusions_count, 4, file);
    pf_file_read(&g_detect_magic_count, 2, file);
    pf_file_read(&tmp, 4, file);
    pf_ticks_set(tmp);
    pf_file_read(&g_time_of_day, 4, file);
    pf_file_read(&held_item, 2, file);
    pf_file_read(&held_flag, 1, file);
    cursor_set_held_item(held_item, held_flag);
    pf_file_read(PARTY_MEMBERS, 0x920, file);
    pf_file_read(&missile_count, 4, file);
    pf_file_read(g_missiles, missile_count * MISSILE_RECORD_SIZE, file);
    for (member = 0; member < PARTY_SIZE; member++) {
        if (PARTY_MEMBERS[member].status & MEMBER_GONE) continue;
        if (PARTY_MEMBERS[member].cls[0] == CLASS_PALADIN) PARTY_MEMBERS[member].caster |= CASTER_PALADIN;
        if (PARTY_MEMBERS[member].cls[0] == CLASS_MAGE || PARTY_MEMBERS[member].cls[1] == CLASS_MAGE || PARTY_MEMBERS[member].cls[2] == CLASS_MAGE) PARTY_MEMBERS[member].caster |= CASTER_MAGE;
        if (PARTY_MEMBERS[member].cls[0] == CLASS_CLERIC || PARTY_MEMBERS[member].cls[1] == CLASS_CLERIC || PARTY_MEMBERS[member].cls[2] == CLASS_CLERIC) PARTY_MEMBERS[member].caster |= CASTER_PRIEST;
    }
    pf_file_read(&g_spellpanel_member, 8, file);
    pf_file_read(&tmp, 4, file);
    clock_set(tmp);
    for (tmp = 0; tmp < CONTAINER_TYPE_COUNT; tmp++) {
        pf_file_read(g_container_types[tmp].slots, g_container_types[tmp].capacity * 2, file);
        pf_file_read(&g_container_types[tmp].id_mask, 1, file);
    }
    pf_file_read(&ambient_level, 4, file);
    pf_file_read(&light_boost, 4, file);
    if ((count_read = pf_file_read(g_save_path, 0xf, file)) == 0xf) memmove(g_item_charges, g_save_path, count_read);
    buffer = mem_alloc(MEMBER_SIZE);
    for (tmp = 0; tmp < 10; tmp++) {
        if ((count_read = pf_file_read(buffer, MEMBER_SIZE, file)) == MEMBER_SIZE) memmove(g_npc_member_templates + count_read * tmp, buffer, count_read);
    }
    if ((count_read = pf_file_read(buffer, 0x10, file)) == 0x10) memmove(g_open_container, buffer, count_read);
    mem_free(buffer);
    pf_file_close(file);
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    shade_set_ambient(ambient_level);
    shade_set_boost(light_boost);
    g_member_sheet_mode = 0;
    g_member_sheet_mode_1 = 0;
    g_member_sheet_mode_2 = 0;
    g_member_sheet_mode_3 = 0;
    g_level = -1;
    level_enter(level_number);
    g_pending_story_event = 9999;
    g_missile_count = missile_count;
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
int rand(void);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);

extern int g_draw_page; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10]; extern char *g_res_base_hud;

void save_draw_slot_screen(int button_res)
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
    save_list_slots(button_res);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
}

#undef gfx_grab_sprite
/* Deletes all files of the current directory: builds the DOS FCB wildcard "???????????" (drive 0 = current) and
   calls the DOS delete-file-through-FCB function (INT 21h, AH=13h). */
#include <string.h>

void fcb_delete(char *fcb);
#pragma aux fcb_delete = 0xb4 0x13 0xcd 0x21 parm [edx] modify [eax];
void save_delete_dir_files(void)
{
    g_fcb_wildcard[0] = 0;
    strncpy(g_fcb_wildcard + 1, "???????????", 11);
    fcb_delete(g_fcb_wildcard);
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
    struct find_t found; int size, file; void *buffer;
    strcpy(g_copy_dir_mask, src);
    strcat(g_copy_dir_mask, "\\*.*");
    if (_dos_findfirst(g_copy_dir_mask, 0, &found)) return 0;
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
    } while (!_dos_findnext(&found));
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



#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define res_sprite_free ((void (*)(int))res_sprite_free) /* STANDIN: retypes res_sprite_free; exists only to reproduce the original code generation */
/* The save-game screen: shows the ten slots; a click on a slot button edits its name (save_edit_slot_name) and, on
   Enter, writes the game (save_write for that slot), creates / empties the directory SAVEnn and copies the work
   directory into it.  Returns 0 on success (or when the name edit is cancelled), 1 on a write or directory
   error, 2 when the right mouse button is pressed.
   NOTE (original behaviour): the right-click exit returns without freeing the ten saved screen strips. */
int mkdir(const char *); int chdir(const char *);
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
                mkdir(g_save_dir_template);
                if (chdir(g_save_dir_template) == 0) {
                    save_delete_dir_files();
                    if (chdir("..")) sys_fatal(g_dos_dir_error);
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
int chdir(const char *);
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
        if (chdir(g_dir_work) != 0) break;
        save_delete_dir_files();
        if (chdir("..")) sys_fatal(g_dos_dir_error);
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

#undef g_ui_saved_strips
#undef res_sprite_free
#define gfx_set_draw_page ((void (*)(int))gfx_set_draw_page) /* STANDIN: retypes gfx_set_draw_page; exists only to reproduce the original code generation */
/* Two-button confirmation dialogue: draws a stone frame (random tiles) with the text `msg` and two buttons (button
   picture frames 0/1 and 2/3 of the resource at hud + 0x63; presumably NO above and YES below), shows it and
   waits for a click on one of them (the button is drawn pressed).  Returns 1 for the lower button, 0 for the upper
   one; clicks elsewhere are ignored. */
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
/* Shows the message text `text` (a string pointer passed as int) in a small stone-framed panel, wrapped to the
   panel width, and flips the pages.  Used for the save / load failure messages. */
extern void gfx_page_show_back(void); extern void ui_draw_stone_frame(int, int, int, int, int);
extern void gfx_draw_text_wrapped(int, int, int, int, int, int, int); extern void gfx_page_show(int);

void ui_msg_panel(int text)
{
    gfx_page_show_back();
    ui_draw_stone_frame(g_draw_page, 0xf, 0x40, 0x32, 0xc0);
    gfx_draw_text_wrapped(0, 0x14, 0x46, 0x12, 0xb4, text, 1);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
}

/* The game menu: a column of eight entries at the left edge of the screen (rest, pray, memorize, automap, load,
   save, quit, options), opened when the mouse is at the left edge.  The clock is stopped and the strip under the
   menu is saved.  The entry under the mouse is highlighted; a click runs it: rest (rest_party), the priest
   (pray) and mage (memorize) spell screens, the automap, the load and save screens (a failure shows a message
   panel; saving first stores the level into the work directory), quit (after a yes / no confirmation) and the
   options screen (the options are saved afterwards).  The spell screens are entered with the held item put away.
   The view is redrawn after every screen.  The menu stays until the mouse leaves its strip (x >= 0x40); on exit
   the saved strip is restored.  Does nothing but clear g_menu_request when the mouse is not in the strip.  Marks
   the screen as ui screen 3 and inhibits level saving while it runs. */
extern void gfx_draw_image(int, int, int, void *);
extern void text_draw_centred(int, int, int, char *, int);
extern void pal_fade_in(unsigned char *, int, int, int, int, int);


extern short g_mouse, g_mouse_col, g_menu_request, g_pause_requested; extern unsigned char g_level_save_inhibit, g_ui_screen, g_frame_recapture;
extern char *g_menu_entries[], *g_restore_failed, *g_save_no_space, *g_quit_prompt;  extern char *g_res_base_hud;
void game_menu(void)
{
    int entry; int hover_entry; int highlighted; int held_flag_saved; int redraw; int held_item_saved; int saved_screen; int previous_entry; int row_height; void *menu_strip; /* STANDIN: menu_strip declared last (it fixes the frame-slot order); exists only to reproduce the original code generation */

    if (g_mouse >= 0x40) {
        g_menu_request = 0;
        return;
    }
    g_level_save_inhibit = 1;
    clock_state_push(0);
    gfx_page_show_back();
    saved_screen = g_ui_screen;
    g_ui_screen = 3;
    gfx_set_draw_page(g_draw_page);
    redraw = 1;
    menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
    while (g_mouse < 0x40) {
        if (redraw) {
            gfx_set_draw_page(g_draw_page);
            highlighted = g_mouse_col / MENU_ROW_HEIGHT;
            for (entry = 0; entry < 8; entry++) {
                gfx_draw_res(highlighted == entry, 0, entry * MENU_ROW_HEIGHT, (int)g_res_base_hud + 0x49, 0);
                text_draw_centred(0x1b, entry * MENU_ROW_HEIGHT, MENU_ROW_HEIGHT, g_menu_entries[entry], 1);
            }
            redraw = 0;
            gfx_page_copy_region(g_draw_page, 0, 0, 0x40, 0x140);
        }
        while (!mouse_poll_buttons() && g_mouse < 0x40) {
            hover_entry = g_mouse_col / MENU_ROW_HEIGHT;
            if (hover_entry == highlighted) continue;
            previous_entry = highlighted;
            highlighted = hover_entry;
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(0, 0, previous_entry * MENU_ROW_HEIGHT, (int)g_res_base_hud + 0x49, 0);
            text_draw_centred(0x1b, previous_entry * MENU_ROW_HEIGHT, MENU_ROW_HEIGHT, g_menu_entries[previous_entry], 1);
            gfx_draw_res(1, 0, hover_entry * MENU_ROW_HEIGHT, (int)g_res_base_hud + 0x49, 0);
            text_draw_centred(0x1b, hover_entry * MENU_ROW_HEIGHT, MENU_ROW_HEIGHT, g_menu_entries[hover_entry], 1);
            gfx_page_copy_region(g_draw_page, 0, previous_entry * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT);
            gfx_page_copy_region(g_draw_page, 0, hover_entry * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT);
        }
        if (!mouse_poll_buttons()) continue;
        row_height = MENU_ROW_HEIGHT; /* STANDIN: the row height as a named local, reused as the divisor, an argument and the product */
        previous_entry = highlighted;
        highlighted = g_mouse_col / row_height;
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(0, 0, previous_entry * MENU_ROW_HEIGHT, (int)g_res_base_hud + 0x49, 0);
        text_draw_centred(0x1b, previous_entry * MENU_ROW_HEIGHT, row_height, g_menu_entries[previous_entry], 1);
        row_height *= highlighted;
        gfx_draw_res(2, 0, row_height, (int)g_res_base_hud + 0x49, 0);
        text_draw_centred(0x1b, row_height, MENU_ROW_HEIGHT, g_menu_entries[highlighted], 1);
        gfx_page_copy_region(g_draw_page, 0, previous_entry * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT);
        gfx_page_copy_region(g_draw_page, 0, row_height, 0x40, MENU_ROW_HEIGHT);
        switch (g_mouse_col / MENU_ROW_HEIGHT) {
        case MENU_REST:
            rest_party();
            while (mouse_poll_buttons()) ;
            break;
        case MENU_PRAY:
            g_spellbook_palette_bright = 0;
            held_item_saved = g_held_item;
            held_flag_saved = g_held_item_flag;
            cursor_set_held_item(-1, 0);
            if (spellbook_screen_priest()) {
                g_frame_recapture = 0;
                view_redraw_screen();
                gfx_set_draw_page(g_draw_page);
                res_sprite_free(menu_strip);
                menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
                pal_load(g_palette, 0, (char *)g_palette_set, "COLORS", 0x100);
                redraw = 1;
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            cursor_set_held_item(held_item_saved, held_flag_saved);
            break;
        case MENU_MEMORIZE:
            g_spellbook_palette_bright = 0;
            held_item_saved = g_held_item;
            held_flag_saved = g_held_item_flag;
            cursor_set_held_item(-1, 0);
            if (spellbook_screen_mage()) {
                g_frame_recapture = 0;
                view_redraw_screen();
                gfx_set_draw_page(g_draw_page);
                res_sprite_free(menu_strip);
                menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
                pal_load(g_palette, 0, (char *)g_palette_set, "COLORS", 0x100);
                redraw = 1;
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            cursor_set_held_item(held_item_saved, held_flag_saved);
            break;
        case MENU_AUTOMAP:
            redraw = 1;
            automap_screen(0);
            break;
        case MENU_LOAD:
            if (save_screen_load() == 1) ui_msg_panel((int)g_restore_failed);
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(menu_strip);
            menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case MENU_SAVE:
            g_level_save_inhibit = 0;
            level_save_work(g_level);
            g_level_save_inhibit = 1;
            if (save_screen_save() == 1) ui_msg_panel((int)g_save_no_space);
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(menu_strip);
            menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case MENU_QUIT:
            if (ui_confirm_dialogue(g_quit_prompt)) {
                game_exit(-1);
                break;
            }
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(menu_strip);
            menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case MENU_OPTIONS:
            options_screen();
            options_save();
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(menu_strip);
            menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        }
    }
    gfx_set_draw_page(g_draw_page);
    gfx_draw_image(0, 0, 0, menu_strip);
    res_sprite_free(menu_strip);
    gfx_page_copy_region(g_draw_page, 0, 0, 0x40, 0x140);
    ui_click_flush();
    g_level_save_inhibit = 0;
    g_menu_request = 0;
    g_ui_screen = saved_screen;
    clock_state_pop();
    g_pause_requested = 0;
}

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
