/* @modular CODE2 */
#include "c2state.h"
/* The rules of resting (lane 4.U1, docs/REFACTOR.md 6.5): what rest_party and rest_cast_cure (rest.c) do to the party,
   the clocks and the monsters, as steps between which the UI side asks, draws and announces in the original order
   (include/c2rest.h).  The rules make no call that draws, posts or ends the game: the effects' expiry and the damage of
   poison and disease are requests the UI side plays (lane 4.V6).  Made in phase 4: no original, no row in the symbol
   database. */
#include "records.h"
#include "world.h"
#include "codes.h"
#include "spells.h"
#include "c2clock.h"
#include "c2hud.h"
#include "c2lib.h"
#include "c2menu.h"
#include "c2party.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2view.h"
#include "c2world.h"
#include "c2rest.h"
#define REST_MINUTES_MAX       0x1e0    /* a rest lasts at most 8 hours (then spells are relearned) */
#define PRIEST_RELEARN_MINUTES 720      /* minutes a priest needs to relearn prayers */
#define CURE_TIMER_MINUTES     0xf0     /* a priest who healed relearns from this many minutes later */
#define LEARN_START   0                 /* struct rest_state.learn_phase */
#define LEARN_PRIESTS 1
#define LEARN_MAGE_TEST 2
#define LEARN_MAGES   3
#define LEARN_DONE    4

/* The start of a rest: paralysis is lifted (the portrait redrawn); then what needs recovering is counted - hurt members
   (also those at full hit points who are poisoned or diseased), mage spell uses to relearn, priests whose prayers are
   used up (ready after PRIEST_RELEARN_MINUTES); a cell holding more uses than memorised is cut back.  Every portrait is
   to be redrawn.  rs->heal_wanted is not set (B035: rest_heal_prompt_due decides whether it is asked at all). */
void rest_begin(struct rest_state *rs)
{
    int member_index, spell_level, i;
    struct party_member *member;
    rs->time_up = 0;
    rs->priest_pending = rs->mage_pending = rs->hurt_count = 0;
    for (member_index = 0; member_index < PARTY_SIZE; member_index++) rs->priest_ready_minute[member_index] = 0;
    for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
        if (g->party[member_index].status & MEMBER_PARALYSED) {
            pnl->portrait_dirty[member_index] = 1;
            g->party[member_index].status &= ~MEMBER_PARALYSED;
        }
    }
    rs->told_poison = rs->told_disease = 0;
    for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
        member = &g->party[member_index];
        if (!(member->status & (MEMBER_GONE | MEMBER_DEAD)) && member->hp != member->hp_max) rs->hurt_count++;
        if (member->hp == member->hp_max && (member->status & (MEMBER_POISONED | MEMBER_DISEASED))) rs->hurt_count++;
        if (!(member->status & (MEMBER_GONE | MEMBER_DEAD))) {
            for (spell_level = 0; spell_level < 8; spell_level++) {
                for (i = 0; i < 10; i++) {
                    if (member->caster & CASTER_MAGE) {
                        if (member->mage_spell[spell_level][i].memorised != SPELL_NOT_KNOWN && member->mage_spell[spell_level][i].memorised != member->mage_spell[spell_level][i].left) {
                            if (member->mage_spell[spell_level][i].left > member->mage_spell[spell_level][i].memorised) member->mage_spell[spell_level][i].left = member->mage_spell[spell_level][i].memorised;
                            else rs->mage_pending += member->mage_spell[spell_level][i].memorised - member->mage_spell[spell_level][i].left;
                        }
                    }
                    if (member->caster & (CASTER_PRIEST | CASTER_PALADIN)) {
                        if (member->priest_spell[spell_level][i].memorised != SPELL_NOT_KNOWN && member->priest_spell[spell_level][i].memorised != member->priest_spell[spell_level][i].left) {
                            if (member->priest_spell[spell_level][i].left > member->priest_spell[spell_level][i].memorised) member->priest_spell[spell_level][i].left = member->priest_spell[spell_level][i].memorised;
                            else rs->priest_ready_minute[member_index] = PRIEST_RELEARN_MINUTES;
                        }
                    }
                }
            }
        }
        if (rs->priest_ready_minute[member_index]) rs->priest_pending++;
    }
    for (member_index = 0; member_index < PARTY_SIZE; member_index++) pnl->portrait_dirty[member_index] = 1;
    rs->any_pending = rs->priest_pending | rs->mage_pending;
    rs->minute = 0;
    for (member_index = 0; member_index < PARTY_SIZE; member_index++) rs->mage_last_minute[member_index] = 0;
}

/* Is the healing prompt to be shown?  Only when someone is hurt: the first living member who is a priest caster with one
   of the healing cells known, or (not a priest caster) a paladin.
   NOTE (original behaviour, B035): the test for the level 4, 5 and 6 cells ([3][0], [4][0], [5][0]) checks cell [0][1]
   again in its second half. */
int rest_heal_prompt_due(struct rest_state *rs)
{
    int member_index;
    struct party_member *member;
    if (!rs->hurt_count) return 0;
    for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
        member = &g->party[member_index];
        if (member->status & (MEMBER_GONE | MEMBER_DEAD)) continue;
        if (spell_caster_slot(0, member_index) >= 0) {
            if ((member->priest_spell[0][1].memorised != SPELL_NOT_KNOWN && member->priest_spell[0][1].memorised)
                || (member->priest_spell[3][0].memorised != SPELL_NOT_KNOWN && member->priest_spell[0][1].memorised)
                || (member->priest_spell[4][0].memorised != SPELL_NOT_KNOWN && member->priest_spell[0][1].memorised)
                || (member->priest_spell[5][0].memorised != SPELL_NOT_KNOWN && member->priest_spell[0][1].memorised)) return 1;
        } else if (member_has_class(member_index, CLASS_PALADIN)) return 1;
    }
    return 0;
}

/* Nothing left to recover: no one hurt, no spell to relearn. */
int rest_finished(const struct rest_state *rs)
{
    return !rs->hurt_count && !rs->mage_pending && !rs->priest_pending;
}

/* Ten minutes of rest: each minute advances the game clock by a full clock hour (CLOCK_TICKS_PER_HOUR: effect timers run
   out sixty times faster than the time of day) and the time of day by a minute; at the start of a time-of-day cycle
   paladins (class 0) and priest casters get their daily abilities back (cells [0][7] and [0][8]).  Then the UI side lets
   the timed effects expire (party_expire_effects: its messages; lane 4.V6) and calls rest_step_wander. */
void rest_step_time(struct rest_state *rs)
{
    int i, member_index;
    for (i = 0; i < 10; i++) {
        rs->minute++;
        g_game_clock += CLOCK_TICKS_PER_HOUR;
        gvr->time_of_day += TIME_OF_DAY_PER_MINUTE;
        sky_hourly_update();
        if (!(gvr->time_of_day & 0xffff0000)) {
            for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
                if (!(g->party[member_index].status & (MEMBER_GONE | MEMBER_DEAD))) {
                    if (g->party[member_index].cls[0] == CLASS_PALADIN) {
                        g->party[member_index].priest_spell[0][7].memorised = 1;
                        g->party[member_index].priest_spell[0][7].left = 1;
                    }
                    if (spell_caster_slot(0, member_index) >= 0) {
                        g->party[member_index].priest_spell[0][8].memorised = 1;
                        g->party[member_index].priest_spell[0][8].left = 1;
                    }
                }
            }
        }
    }
    if (rs->minute >= REST_MINUTES_MAX) rs->time_up = 1;
}

/* The end of the ten minutes, after the effects expired: when the level has a sky a wandering monster may come (4 per
   cent): REST_MONSTER ends the rest.  The cursors of the step's later parts start again. */
int rest_step_wander(struct rest_state *rs)
{
    if (gd->level_header.sky_set != 0xff && (int)((unsigned)(rng_next() * 100) >> 15) > 0x5f && rest_wandering_monster()) return REST_MONSTER;
    rs->member = 0;
    rs->stage = 0;
    rs->learn_phase = LEARN_START;
    return REST_GO_ON;
}

/* Poison and disease of the step, member by member: a poisoned member loses 1 hit point, a diseased one 3; a member who
   would die of it leaves the counts (rest_count_unlearned).  Returns REST_DAMAGE with the damage of member rs->member
   in rs->damage (the UI side deals it, combat_damage_member: a death dispels its magic, a party down ends the game;
   lane 4.V6), REST_ASK_POISON / REST_ASK_DISEASE at the first poisoning / disease of the rest (the UI asks whether to go
   on), REST_NO_PROMPT when every member is done; each next call goes on behind the last.  Whether a member is alive is
   decided once, before its poison. */
#define AFFLICT_ALIVE           0       /* struct rest_state.stage: is the member alive (then its poison) */
#define AFFLICT_DISEASE         1       /*   its disease */
#define AFFLICT_DONE            2       /*   the member is done */
#define AFFLICT_POISON_DEALT    3       /*   its poison damage was dealt */
#define AFFLICT_DISEASE_DEALT   4       /*   its disease damage was dealt */
int rest_step_affliction(struct rest_state *rs)
{
    struct party_member *member;
    for (; rs->member < PARTY_SIZE; rs->member++, rs->stage = AFFLICT_ALIVE) {
        member = &g->party[rs->member];
        if (rs->stage == AFFLICT_ALIVE) {
            if (member->status >= MEMBER_DEAD) continue;
            rs->stage = AFFLICT_DISEASE;
            if (member->status & MEMBER_POISONED) {
                if (member->hp == 1) {
                    rs->hurt_count--;
                    rest_count_unlearned(rs->member, &rs->priest_pending, &rs->mage_pending);
                }
                rs->damage = 1;
                rs->stage = AFFLICT_POISON_DEALT;
                return REST_DAMAGE;
            }
        }
        if (rs->stage == AFFLICT_POISON_DEALT) {
            rs->stage = AFFLICT_DISEASE;
            pnl->portrait_dirty[rs->member] = 1;
            if (rs->told_poison == 0) {
                rs->told_poison = 1;
                return REST_ASK_POISON;
            }
        }
        if (rs->stage == AFFLICT_DISEASE) {
            rs->stage = AFFLICT_DONE;
            if (member->status & MEMBER_DISEASED) {
                if (member->hp <= 3) {
                    rs->hurt_count--;
                    rest_count_unlearned(rs->member, &rs->priest_pending, &rs->mage_pending);
                }
                rs->damage = 3;
                rs->stage = AFFLICT_DISEASE_DEALT;
                return REST_DAMAGE;
            }
        }
        if (rs->stage == AFFLICT_DISEASE_DEALT) {
            rs->stage = AFFLICT_DONE;
            pnl->portrait_dirty[rs->member] = 1;
            if (rs->told_disease == 0) {
                rs->told_disease = 1;
                return REST_ASK_DISEASE;
            }
        }
    }
    rs->member = 0;
    rs->stage = 0;
    return REST_NO_PROMPT;
}

/* The healing casts of the step (when the player wanted them), one cure cell at a time: every living priest caster casts
   from its cells [0][1], [3][0] and [4][0] (cell [5][0] is asked about but never cast), and a paladin lays on hands
   ([0][7], no timer).  Returns 1 with *req to cast (rest_cast_cure; then rest_heal_cured), 0 when the casts are over. */
int rest_heal_next(struct rest_state *rs, struct rest_cure_req *req)
{
    for (; rs->member < PARTY_SIZE; rs->member++, rs->stage = 0) {
        if (rs->stage == 0) {
            if (g->party[rs->member].status & (MEMBER_GONE | MEMBER_DEAD)) continue;
            rs->stage = spell_caster_slot(0, rs->member) >= 0 ? 1 : 4;
        }
        req->caster = rs->member;
        if (rs->stage <= 3) {
            if (rs->stage == 1) { req->row = 0; req->index = 1; req->spell_id = PRIEST_SPELL(1, 1); }
            else if (rs->stage == 2) { req->row = 3; req->index = 0; req->spell_id = PRIEST_SPELL(4, 0); }
            else { req->row = 4; req->index = 0; req->spell_id = PRIEST_SPELL(5, 0); }
            req->timer_slot = &rs->priest_ready_minute[rs->member];
            req->priest = 1;
            rs->stage++;
            return 1;
        }
        if (rs->stage == 4) {
            rs->stage = 5;
            if (member_has_class(rs->member, CLASS_PALADIN)) {
                req->row = 0; req->index = 7; req->spell_id = PRIEST_SPELL(1, 7);
                req->timer_slot = 0;
                req->priest = 0;
                return 1;
            }
        }
    }
    rs->member = 0;
    rs->stage = 0;
    return 0;
}

/* A priest's cure that armed its relearn timer makes the priest pending (Lay on Hands counts for nothing). */
void rest_heal_cured(struct rest_state *rs, const struct rest_cure_req *req, int armed)
{
    if (req->priest) rs->priest_pending += armed;
}

/* The end of the step's recovery: on a full hour paladins (class 0, not gone) regain Lay on Hands; on a full day each
   living hurt member regains 3 hit points (and leaves the hurt count at the maximum). */
void rest_step_recover(struct rest_state *rs)
{
    int member_index;
    struct party_member *member;
    if (rs->minute % MINUTES_PER_HOUR == 0) {
        for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
            if (!(g->party[member_index].status & MEMBER_GONE) && g->party[member_index].cls[0] == CLASS_PALADIN) {
                g->party[member_index].priest_spell[0][7].memorised = 1;
                g->party[member_index].priest_spell[0][7].left = 1;
            }
        }
    }
    if (rs->hurt_count && rs->minute % MINUTES_PER_DAY == 0) {
        for (member_index = 0; member_index < PARTY_SIZE; member_index++) {
            member = &g->party[member_index];
            if (!(member->status & (MEMBER_GONE | MEMBER_DEAD)) && member->hp != member->hp_max) {
                member->hp += 3;
                if (member->hp >= member->hp_max) {
                    member->hp = member->hp_max;
                    rs->hurt_count--;
                }
                pnl->portrait_dirty[member_index] = 1;
            }
        }
    }
}

/* Once the rest time is up, the spells come back, one announcement at a time: a living priest / paladin caster whose
   ready minute has passed gets every prayer back (each cell announced), then a living mage regains one spell use per
   step, lowest spell level first, from the levels its rest since the last use allows (10 minutes a level).  Returns 1
   with *out (the member and the string of the spell name) to announce, 0 when the step's relearning is done. */
int rest_relearn_next(struct rest_state *rs, struct rest_learned *out)
{
    struct party_member *member;
    int spell_level, i, levels_ready;
    if (rs->learn_phase == LEARN_START) {           /* both counts are tested once, the mages' after the priests */
        rs->learn_phase = rs->priest_pending ? LEARN_PRIESTS : LEARN_MAGE_TEST;
        rs->member = 0;
        rs->stage = 0;
    }
    if (rs->learn_phase == LEARN_PRIESTS) {
        for (; rs->member < PARTY_SIZE; rs->member++, rs->stage = 0) {
            member = &g->party[rs->member];
            if (rs->stage == 0) {
                if (!(!(member->status & (MEMBER_GONE | MEMBER_DEAD)) && (member->caster & (CASTER_PRIEST | CASTER_PALADIN)) && rs->priest_ready_minute[rs->member] && rs->minute > rs->priest_ready_minute[rs->member])) continue;
                rs->priest_pending--;
                rs->priest_ready_minute[rs->member] = 0;
                rs->stage = 1;
                rs->learn_cell = 0;
            }
            while (rs->learn_cell < 80) {
                spell_level = rs->learn_cell / 10;
                i = rs->learn_cell % 10;
                rs->learn_cell++;
                if (member->priest_spell[spell_level][i].memorised != SPELL_NOT_KNOWN && member->priest_spell[spell_level][i].left != member->priest_spell[spell_level][i].memorised) {
                    member->priest_spell[spell_level][i].left = member->priest_spell[spell_level][i].memorised;
                    out->member = rs->member;
                    out->string_id = spell_level * 10 + STR_SPELL_NAMES_PRIEST + i;
                    return 1;
                }
            }
        }
        rs->learn_phase = LEARN_MAGE_TEST;
    }
    if (rs->learn_phase == LEARN_MAGE_TEST) {
        rs->learn_phase = rs->mage_pending ? LEARN_MAGES : LEARN_DONE;
        rs->member = 0;
    }
    if (rs->learn_phase == LEARN_MAGES) {
        for (; rs->member < PARTY_SIZE; rs->member++) {
            member = &g->party[rs->member];
            if (!(!(member->status & (MEMBER_GONE | MEMBER_DEAD)) && (member->caster & CASTER_MAGE))) continue;
            levels_ready = (rs->minute - rs->mage_last_minute[rs->member]) / 10;
            for (spell_level = 0; spell_level < levels_ready && spell_level < 8; spell_level++) {
                for (i = 0; i < 10; i++) {
                    if (member->mage_spell[spell_level][i].memorised != SPELL_NOT_KNOWN && member->mage_spell[spell_level][i].left != member->mage_spell[spell_level][i].memorised) {
                        member->mage_spell[spell_level][i].left++;
                        rs->mage_last_minute[rs->member] = rs->minute;
                        rs->mage_pending--;
                        out->member = rs->member;
                        out->string_id = spell_level * 10 + STR_SPELL_NAMES_MAGE + i;
                        rs->member++;               /* one use per mage and step: the next call goes on with the next member */
                        return 1;
                    }
                }
            }
        }
        rs->learn_phase = LEARN_DONE;
    }
    return 0;
}

/* The start of a cure from cell [row][index] of caster's priest book: 0 when the cell is not known or has no casts
   left (nothing is cast), else 1. */
int rest_cure_begin(struct rest_cure *c, int caster, int row, int index, int spell_id, int *timer_slot, int *hurt_count, int minute)
{
    c->cell = &g->party[caster].priest_spell[row][index];
    if (c->cell->memorised == SPELL_NOT_KNOWN) return 0;
    if (!c->cell->left) return 0;
    c->caster = caster;
    c->spell_id = spell_id;
    c->timer_slot = timer_slot;
    c->hurt_count = hurt_count;
    c->minute = minute;
    c->armed = 0;
    c->target = 0;
    c->casting = 0;
    return 1;
}

/* The next cast of the cure: on every living hurt member in turn, one cast at a time (spell_apply_cure, the portrait
   redrawn) while the cell has casts left and the member is hurt; a member healed to the maximum leaves *hurt_count.
   Returns 1 after a cast (the UI draws the panels, then rest_cure_cast_done), 0 when the cure is over. */
int rest_cure_cast(struct rest_cure *c)
{
    for (; c->target < PARTY_SIZE; c->target++) {
        if (!c->casting) {
            if ((g->party[c->target].status & (MEMBER_GONE | MEMBER_DEAD)) || g->party[c->target].hp == g->party[c->target].hp_max) continue;
            c->casting = 1;
        }
        if (c->cell->left && g->party[c->target].hp < g->party[c->target].hp_max) {
            spell_apply_cure(c->spell_id, c->target, c->caster);
            pnl->portrait_dirty[c->target] = 1;
            return 1;
        }
        c->casting = 0;
        if (g->party[c->target].hp == g->party[c->target].hp_max) (*c->hurt_count)--;
    }
    return 0;
}

/* After a cast: one cast of the cell used; for every spell but Lay on Hands the caster's timer is armed once, to the rest
   minute + CURE_TIMER_MINUTES (its spells count as used from then on). */
void rest_cure_cast_done(struct rest_cure *c)
{
    c->cell->left--;
    if (c->spell_id != PRIEST_SPELL(1, 7) && *c->timer_slot == 0) {
        c->armed = 1;
        *c->timer_slot = c->minute + CURE_TIMER_MINUTES;
    }
}
