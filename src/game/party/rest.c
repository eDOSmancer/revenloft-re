/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#include "c2lib.h"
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
#include "c2res.h"
#include "keys.h"
#include "spells.h"
#include "c2rest.h"
extern int mouse_poll_buttons(void); extern int g_draw_page;
/* @fragment CODE2:m13a78:4 */

#include "world.h"
/* 16.16 map position: i = cell index, f = fraction inside the cell */
union FX { int v; struct { unsigned short f; short i; } s; };
#define MAPC ((struct map_cell *)&g->level_map)
extern void move_step_vector(int *, int *, int, int);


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
        pos_x.v = gw->party_x;
        pos_y.v = gw->party_y;
        move_step_vector(&dx, &dy, step, angle);
        for (;;) {
            pos_x.v += dx;
            pos_y.v += dy;
            cell = pos_y.s.i * gd->level_header.width + pos_x.s.i;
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
#include <stdlib.h>

extern int g_rest_enclosed;
int rest_blocked(void)
{
    int monster;
    struct monster *m;
    g_rest_enclosed = 0;
    if (g_level == 0x1d && gw->party_x >> 16 > 0x41) return 1;
    if (g_level == 0xb && gw->party_x >> 16 >= 4 && gw->party_x >> 16 <= 7 && gw->party_y >> 16 >= 7 && gw->party_y >> 16 <= 0xb) return 0;
    if (rest_area_enclosed()) {
        g_rest_enclosed = 1;
        return 0;
    }
    for (monster = 0; monster < gd->level_header.n_monsters; monster++) {
        m = &gh->monsters[monster];
        if (m->absent) continue;
        if (!mon_type_is_hostile(m->type)) continue;
        if (MAPC[m->cell].in_view) return 1;
        if (abs((m->row >> 16) - (gw->party_y >> 16)) < 0xf && abs((m->col >> 16) - (gw->party_x >> 16)) < 0xf && MAPC[m->cell].seen) return 1;
    }
    return 0;
}

/* monster record (0x16 bytes) as used by this module: row and column positions (16.16), the flag byte at +11 (bit 1 = dead,
   bits 4-5 = state), cell index, type, timer and hit points */
#pragma pack(1)
struct monster_rec { union FX y, x; unsigned lo : 24, fb0 : 1, absent : 1, fb2 : 2, state : 2, fb6 : 2;
    unsigned short cell, type; short timer, hp; unsigned short w14; };
#pragma pack()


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
        type = gd->level_header.respawn_types[type_slot];
        for (monster = 0; monster < gd->level_header.n_monsters; monster++) {
            if ((*(struct monster_rec (*)[])&gh->monsters)[monster].absent) continue;
            if (MAPC[(*(struct monster_rec (*)[])&gh->monsters)[monster].cell].in_view) continue;
            if ((*(struct monster_rec (*)[])&gh->monsters)[monster].type != type) continue;
            found = 0;
            if (abs((*(struct monster_rec (*)[])&gh->monsters)[monster].x.s.i - ((short *)&gw->party_x)[1]) > 10 &&
                abs((*(struct monster_rec (*)[])&gh->monsters)[monster].y.s.i - ((short *)&gw->party_y)[1]) > 10) {
                old_row = (*(struct monster_rec (*)[])&gh->monsters)[monster].y.v;
                old_col = (*(struct monster_rec (*)[])&gh->monsters)[monster].x.v;
                (*(struct monster_rec (*)[])&gh->monsters)[monster].x.v = gw->party_x;
                (*(struct monster_rec (*)[])&gh->monsters)[monster].y.v = gw->party_y;
                (*(struct monster_rec (*)[])&gh->monsters)[monster].y.s.i++;
                if (!move_can_stand_at((*(struct monster_rec (*)[])&gh->monsters)[monster].y.v, (*(struct monster_rec (*)[])&gh->monsters)[monster].x.v, monster)) {
                    (*(struct monster_rec (*)[])&gh->monsters)[monster].y.v = gw->party_y;
                    (*(struct monster_rec (*)[])&gh->monsters)[monster].y.s.i--;
                    if (!move_can_stand_at((*(struct monster_rec (*)[])&gh->monsters)[monster].y.v, (*(struct monster_rec (*)[])&gh->monsters)[monster].x.v, monster)) {
                        (*(struct monster_rec (*)[])&gh->monsters)[monster].x.v = gw->party_y;
                        (*(struct monster_rec (*)[])&gh->monsters)[monster].x.s.i--;
                        if (!move_can_stand_at((*(struct monster_rec (*)[])&gh->monsters)[monster].y.v, (*(struct monster_rec (*)[])&gh->monsters)[monster].x.v, monster)) {
                            (*(struct monster_rec (*)[])&gh->monsters)[monster].x.v = gw->party_y;
                            (*(struct monster_rec (*)[])&gh->monsters)[monster].x.s.i++;
                            if (!move_can_stand_at((*(struct monster_rec (*)[])&gh->monsters)[monster].y.v, (*(struct monster_rec (*)[])&gh->monsters)[monster].x.v, monster)) {
                                (*(struct monster_rec (*)[])&gh->monsters)[monster].x.v = old_col;
                                (*(struct monster_rec (*)[])&gh->monsters)[monster].y.v = old_row;
                            } else found = 1;
                        } else found = 1;
                    } else found = 1;
                } else found = 1;
            }
            if (found) {
                (*(struct monster_rec (*)[])&gh->monsters)[monster].state = 1;
                return 1;
            }
        }
    }
    return 0;
}

/* Called when a member is about to die of poison or disease during a rest: removes from the pending counters what the
   member would still have recovered.  For a mage caster every missing use (memorised - left) is subtracted from
   *mage_pending; for a priest caster one is subtracted from *priest_pending per cell with missing uses. */
void rest_count_unlearned(int member, int *priest_pending, int *mage_pending)
{
    int priest_slot, mage_slot, spell_level, spell; struct party_member *member_rec;
    priest_slot = spell_caster_slot(0, member);
    mage_slot = spell_caster_slot(1, member);
    member_rec = &g->party[member];
    for (spell_level = 0; spell_level < 8; spell_level++) {
        for (spell = 0; spell < 10; spell++) {
            if (mage_slot != 0 && member_rec->mage_spell[spell_level][spell].memorised != SPELL_NOT_KNOWN && member_rec->mage_spell[spell_level][spell].memorised != member_rec->mage_spell[spell_level][spell].left && member_rec->mage_spell[spell_level][spell].left < member_rec->mage_spell[spell_level][spell].memorised) *mage_pending -= member_rec->mage_spell[spell_level][spell].memorised - member_rec->mage_spell[spell_level][spell].left;
            if (priest_slot != 0 && member_rec->priest_spell[spell_level][spell].memorised != SPELL_NOT_KNOWN && member_rec->priest_spell[spell_level][spell].memorised != member_rec->priest_spell[spell_level][spell].left && member_rec->priest_spell[spell_level][spell].left < member_rec->priest_spell[spell_level][spell].memorised) (*priest_pending)--;
        }
    }
}

/* During a rest: party member `caster` casts the healing spell spell_id, kept in cell (spell_level_row, index) of
   its priest book, on every living party member who is hurt, one cast at a time, until the cell has no casts left or
   the target is at full hit points.  The UI side of the cure: the casts are the rule (rest_cure_cast, include/c2rest.h),
   the party panels are redrawn after each.  *hurt_count is decremented for each target that ends at full hit points.
   For every spell except Lay on Hands (PRIEST_SPELL(1, 7)) the timer *timer_slot is armed once, if it is still 0, to rest
   minute `minute` + 0xf0: from then on the caster's spells count as used and are relearned after that minute.  Returns 1
   when the timer was armed, else 0 (also at once for a cell marked SPELL_NOT_KNOWN or without casts left). */
int rest_cast_cure(int caster, int spell_level_row, int index, int spell_id, int *timer_slot, int *hurt_count, int minute)
{
    struct rest_cure cure;
    if (!rest_cure_begin(&cure, caster, spell_level_row, index, spell_id, timer_slot, hurt_count, minute)) return 0;
    while (rest_cure_cast(&cure)) {
        hud_draw_party_panels(1);
        rest_cure_cast_done(&cure);
    }
    return cure.armed;
}

/* The rest command (game menu entry "rest"), the UI side: the rules are the steps of include/c2rest.h
   (src/game/party/restrule.c); this function asks, draws and announces between them, in the original order.  Refuses
   with a message when rest_blocked.  Otherwise rests in steps of 10 game minutes until nothing is left to recover or
   Escape is pressed: once at the start, when someone is hurt and a priest with a healing spell (or a paladin) is
   present, the player is asked whether the casters should heal; per step, the first poisoning and the first disease
   of the rest ask whether to go on (no: the rest ends), the healing casts redraw the panels after each cast, the
   panels are redrawn at the end of the step, and each spell relearned once the rest time is up is announced.  A
   wandering monster ends the rest at once.  At the end the spell panels are rebuilt (when spells were to be relearned)
   and the time rested is reported (hours and minutes).
   NOTE (original behaviour, B035): rs.heal_wanted is only assigned when the prompt was asked; otherwise it is read
   uninitialised. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131, lane 6.O (docs/gamepad.md 9; include/engpad.h): the rest on the game pad - B or Start is its Esc */
#include "engpad.h"
#include "keys.h"
static const struct epad_screen padr_rest = { .kind = EPAD_KEYS, .b_scan = SCAN_ESC, .start_back = 1, .grid_row = -1 };
#endif
void rest_party(void)
{
    struct rest_state rs;
    struct rest_cure_req cure;
    struct rest_learned learned;
    struct eng_event ev;
    int ask;
    if (rest_blocked()) {
        strcpy(g_text_buf, P32_GET(g_rest_too_many_monsters));
        hud_msg_post(g_text_buf);
        hud_msg_draw();
        return;
    }
    rest_begin(&rs);
#if FIX_B035
    rs.heal_wanted = 0;                 /* FIX_B035 (docs/fixes.md): no answer unless the prompt is asked */
#endif
    if (rest_heal_prompt_due(&rs)) rs.heal_wanted = ui_confirm_dialogue(P32_GET(g_rest_heal_prompt));
#if FIX_B1131 && !defined(__WATCOMC__)
    epad_push(&padr_rest);              /* lane 6.O: B / Start end the rest (its Esc) */
#endif
    do {
        if (rest_finished(&rs)) break;
        rest_step_time(&rs);
        party_expire_effects();
        if (rest_step_wander(&rs) == REST_MONSTER) {
            clock_set(g_game_clock);
            #if FIX_B1131 && !defined(__WATCOMC__)
            epad_pop();
#endif
            return;
        }
        while ((ask = rest_step_affliction(&rs)) != REST_NO_PROMPT) {
            if (ask == REST_DAMAGE) {
                combat_damage_member(rs.member, rs.damage);
                continue;
            }
            if (!ui_confirm_dialogue(ask == REST_ASK_POISON ? P32_GET(g_rest_poisoned_prompt) : P32_GET(g_rest_diseased_prompt))) {
                clock_set(g_game_clock);
                #if FIX_B1131 && !defined(__WATCOMC__)
            epad_pop();
#endif
            return;
            }
        }
        if (rs.heal_wanted) {
            while (rest_heal_next(&rs, &cure))
                rest_heal_cured(&rs, &cure, rest_cast_cure(cure.caster, cure.row, cure.index, cure.spell_id, cure.timer_slot, &rs.hurt_count, rs.minute));
        }
        rest_step_recover(&rs);
        hud_draw_party_panels(1);
        if (rs.time_up) {
            while (rest_relearn_next(&rs, &learned)) {
                sprintf(g_text_buf, P32_GET(g_rest_learned_fmt), g->party[learned.member].name);
                res_string_get(g_text_buf + strlen(g_text_buf), learned.string_id);
                hud_msg_post(g_text_buf);
                hud_msg_draw();
            }
        }
    } while (!eng_next_event(&ev, ENG_EVENT_PEEK) || ev.code != KEY_ESCAPE);
    if (eng_next_event(&ev, ENG_EVENT_PEEK)) eng_next_event(&ev, ENG_EVENT_WAIT);
#if FIX_B1131 && !defined(__WATCOMC__)
    epad_pop();
#endif
    if (rs.any_pending) {
        if (pnl->spellpanel_open[0]) {
            pnl->spellpanel_open[0] = 2;
            spellpanel_build_list(pnl->spellpanel_member[0], (unsigned char)g->party[pnl->spellpanel_member[0]].spell_level_shown);
        }
        if (pnl->spellpanel_open[1]) {
            pnl->spellpanel_open[1] = 2;
            spellpanel_build_list(pnl->spellpanel_member[1], (unsigned char)g->party[pnl->spellpanel_member[1]].spell_level_shown);
        }
    }
    if (rs.minute / MINUTES_PER_HOUR) sprintf(g_text_buf, P32_GET(g_rest_hours_fmt), rs.minute / MINUTES_PER_HOUR, rs.minute % MINUTES_PER_HOUR);
    else sprintf(g_text_buf, P32_GET(g_rest_minutes_fmt), rs.minute % MINUTES_PER_HOUR);
    hud_msg_post(g_text_buf);
    hud_msg_draw();
    clock_set(g_game_clock);
}
