/* @modular CODE2 */
#include "c2state.h"
#include "bssalign.h"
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
#define REST_MINUTES_MAX    0x1e0      /* a rest lasts at most 8 hours */
#define PRIEST_RELEARN_MINUTES 720     /* minutes a priest needs to relearn prayers */
#include "chars.h"
#define g_member0_priest_spells ((struct spell_cell *)((char *)&g->party + 186)) /* STANDIN: view of the priest spell cells at member 0 (party + 0xba), exists only to reproduce the original code generation */
#define NB T2_NB
#define PARTY_MEMBERS ((struct party_member *)&g->party)
#pragma pack(1)
#pragma pack()
#undef PARTY_MEMBERS
#undef NB
#pragma pack()
#define PRIEST_CELLS ((struct spell_cell *)g_member0_priest_spells)
#undef PRIEST_CELLS
extern int mouse_poll_buttons(void), eng_key_peek(void); extern int g_draw_page; extern short g_held_item; extern unsigned char g_held_item_flag;
/* @fragment CODE2:m13a78:4 */

#include "world.h"
/* 16.16 map position: i = cell index, f = fraction inside the cell */
union FX { int v; struct { unsigned short f; short i; } s; };
struct CELL { unsigned short wall : 6, in_view : 1, door : 1, rest : 8; };
#define MAPC ((struct CELL *)&g->level_map)
extern int g_party_x, g_party_y;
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
            cell = pos_y.s.i * g_level_header.width + pos_x.s.i;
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

#define g_map_cell_seen_byte (*(unsigned short *)((char *)&g->level_map + 1)) /* STANDIN: view of the second byte of the map word (bit 2 = seen), exists only to reproduce the original code generation */
#define g_monster_flags (*(int *)((char *)&g->monsters + 11)) /* STANDIN: view of the monster flag byte of monster 0 (read as an int), exists only to reproduce the original code generation */
#define g_monster0_type (*(unsigned short *)((char *)&g->monsters + 14)) /* STANDIN: view of the type field of monster 0, exists only to reproduce the original code generation */
#define g_monster0_cell (*(unsigned short *)((char *)&g->monsters + 12)) /* STANDIN: view of the cell field of monster 0, exists only to reproduce the original code generation */
#define g_monster0_row (*(short *)((char *)&g->monsters + 2)) /* STANDIN: view of the row field of monster 0, exists only to reproduce the original code generation */
#define g_monster0_col (*(short *)((char *)&g->monsters + 6)) /* STANDIN: view of the column field of monster 0, exists only to reproduce the original code generation */
extern int g_rest_enclosed, g_level; extern int g_party_x, g_party_y;   
#define MONSTER_FLAGS(i) (*(int *)((char *)&g_monster_flags + (i) * OBJECT_RECORD_SIZE))
#define MONSTER_TYPE(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * OBJECT_RECORD_SIZE))
#define MONSTER_CELL(i) (*(unsigned short *)((char *)&g_monster0_cell + (i) * OBJECT_RECORD_SIZE))
#define MONSTER_ROW(i) (*(short *)((char *)&g_monster0_row + (i) * OBJECT_RECORD_SIZE))
#define MONSTER_COL(i) (*(short *)((char *)&g_monster0_col + (i) * OBJECT_RECORD_SIZE))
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
    for (monster = 0; monster < g_level_header.n_monsters; monster++) {
        if (MONSTER_FLAGS(monster) & MONSTER_ABSENT_0B) continue;
        if (!mon_type_is_hostile(MONSTER_TYPE(monster))) continue;
        if (*(int *)((char *)&g->level_map + MONSTER_CELL(monster) * 2) & CELL_IN_VIEW) return 1;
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
#pragma pack(1)
struct monster_rec { union FX y, x; unsigned lo : 24, fb0 : 1, absent : 1, fb2 : 2, state : 2, fb6 : 2;
    unsigned short cell, type; short timer, hp; unsigned short w14; };
#pragma pack()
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
        type = g_level_header.respawn_types[type_slot];
        for (monster = 0; monster < g_level_header.n_monsters; monster++) {
            if ((*(struct monster_rec (*)[])&g->monsters)[monster].absent) continue;
            if (MAPC[(*(struct monster_rec (*)[])&g->monsters)[monster].cell].in_view) continue;
            if ((*(struct monster_rec (*)[])&g->monsters)[monster].type != type) continue;
            found = 0;
            if (abs((*(struct monster_rec (*)[])&g->monsters)[monster].x.s.i - ((short *)&g_party_x)[1]) > 10 &&
                abs((*(struct monster_rec (*)[])&g->monsters)[monster].y.s.i - ((short *)&g_party_y)[1]) > 10) {
                old_row = (*(struct monster_rec (*)[])&g->monsters)[monster].y.v;
                old_col = (*(struct monster_rec (*)[])&g->monsters)[monster].x.v;
                (*(struct monster_rec (*)[])&g->monsters)[monster].x.v = g_party_x;
                (*(struct monster_rec (*)[])&g->monsters)[monster].y.v = g_party_y;
                (*(struct monster_rec (*)[])&g->monsters)[monster].y.s.i++;
                if (!move_can_stand_at((*(struct monster_rec (*)[])&g->monsters)[monster].y.v, (*(struct monster_rec (*)[])&g->monsters)[monster].x.v, monster)) {
                    (*(struct monster_rec (*)[])&g->monsters)[monster].y.v = g_party_y;
                    (*(struct monster_rec (*)[])&g->monsters)[monster].y.s.i--;
                    if (!move_can_stand_at((*(struct monster_rec (*)[])&g->monsters)[monster].y.v, (*(struct monster_rec (*)[])&g->monsters)[monster].x.v, monster)) {
                        (*(struct monster_rec (*)[])&g->monsters)[monster].x.v = g_party_y;
                        (*(struct monster_rec (*)[])&g->monsters)[monster].x.s.i--;
                        if (!move_can_stand_at((*(struct monster_rec (*)[])&g->monsters)[monster].y.v, (*(struct monster_rec (*)[])&g->monsters)[monster].x.v, monster)) {
                            (*(struct monster_rec (*)[])&g->monsters)[monster].x.v = g_party_y;
                            (*(struct monster_rec (*)[])&g->monsters)[monster].x.s.i++;
                            if (!move_can_stand_at((*(struct monster_rec (*)[])&g->monsters)[monster].y.v, (*(struct monster_rec (*)[])&g->monsters)[monster].x.v, monster)) {
                                (*(struct monster_rec (*)[])&g->monsters)[monster].x.v = old_col;
                                (*(struct monster_rec (*)[])&g->monsters)[monster].y.v = old_row;
                            } else found = 1;
                        } else found = 1;
                    } else found = 1;
                } else found = 1;
            }
            if (found) {
                (*(struct monster_rec (*)[])&g->monsters)[monster].state = 1;
                return 1;
            }
        }
    }
    return 0;
}

#define NB T8_NB
#define PARTY_MEMBERS ((struct party_member *)&g->party)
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
#define g_member0_flags (g->party[0].status)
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
            if (!(*(unsigned short *)((char *)&g_member0_flags + target * MEMBER_SIZE) & (MEMBER_GONE | MEMBER_DEAD)) && g->party[target].hp != g->party[target].hp_max) {
                while (PRIEST_CELLS[cell_index].left && g->party[target].hp < g->party[target].hp_max) {
                    spell_apply_cure(spell_id, target, caster);
                    (&g_portrait_dirty)[target] = 1;
                    hud_draw_party_panels(1);
                    PRIEST_CELLS[cell_index].left--;
                    if (spell_id != PRIEST_SPELL(1, 7) && *timer_slot == 0) {
                        armed = 1;
                        *timer_slot = minute + 0xf0;
                    }
                }
                if (g->party[target].hp == g->party[target].hp_max) (*hurt_count)--;
            }
        }
    }
    return armed;
}

#undef PRIEST_CELLS
/* The rest command (game menu entry "rest").  Refuses with a message when rest_blocked.  Otherwise simulates resting
   in steps of 10 game minutes (each minute advances the time of day by TIME_OF_DAY_PER_MINUTE, but the game clock by
   CLOCK_TICKS_PER_HOUR, a full clock hour: effect timers run out sixty times faster than the time of day) until nothing is left to recover or Escape is pressed.  First it counts what needs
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
#define PARTY_MEMBERS ((struct party_member *)&g->party)
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty)
int rng_next(void);
extern int eng_key_get(void);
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
            g_game_clock += CLOCK_TICKS_PER_HOUR;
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
        if (g_level_header.sky_set != 0xff && (int)((unsigned)(rng_next() * 100) / 0x8000) > 0x5f && rest_wandering_monster()) { /* STANDIN: divide instead of >> 15 (constant 0x8000 in the do loop) */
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
    } while (eng_key_peek() != KEY_ESCAPE);
    if (eng_key_peek()) eng_key_get();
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
