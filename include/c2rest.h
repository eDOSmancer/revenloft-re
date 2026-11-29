/* c2rest.h: the rules of resting (src/game/party/restrule.c; lane 4.U1, docs/REFACTOR.md 6.5).  rest_party and
   rest_cast_cure (src/game/party/rest.c) are the UI side: they ask, draw and announce; the steps below change the game
   state and return what is to be asked or shown next, so that the UI side makes its calls in the original order
   between them.  A step that stops for the UI keeps its place in struct rest_state and goes on at the next call.
   Made in phase 4: no original, no row in the symbol database. */
#ifndef C2REST_H
#define C2REST_H

struct spell_cell;

/* one healing spell to be cast by a member during a 10-minute step (rest_heal_next) */
struct rest_cure_req {
    int caster, row, index, spell_id;   /* the member and the cell [row][index] of its priest book holding spell_id */
    int *timer_slot;                    /* its relearn timer (0 for Lay on Hands: no timer) */
    int priest;                         /* 1: a priest's cure (an armed timer counts as a pending priest) */
};

/* a spell relearned at the end of a step (rest_relearn_next) */
struct rest_learned { int member, string_id; };

/* the state of one rest (rest_party's locals) */
struct rest_state {
    int hurt_count;                     /* members to heal (also poisoned / diseased ones at full hit points) */
    int mage_pending;                   /* mage spell uses to relearn */
    int priest_pending;                 /* priests whose prayers are not back yet */
    int priest_ready_minute[4];         /* rest minute after which a priest gets its prayers back, 0: none */
    int mage_last_minute[4];            /* rest minute of a mage's last relearned use */
    int minute;                         /* minutes rested */
    int told_poison, told_disease;      /* the prompt was shown */
    int any_pending;                    /* spells were to be relearned when the rest began (the panels are rebuilt) */
    int heal_wanted;                    /* the answer to the healing prompt; B035: assigned only when it was asked */
    int time_up;                        /* REST_MINUTES_MAX minutes are over: spells are relearned */
    int member, stage;                  /* the cursor of the step that stops for the UI (affliction, heal, relearn) */
    int learn_phase, learn_cell;          /* the relearning: its phase and the next priest cell */
    int damage;                         /* REST_DAMAGE: the damage of member `member` (lane 4.V6) */
};

#define REST_GO_ON          0           /* rest_step_wander: the step goes on */
#define REST_MONSTER        1           /* rest_step_wander: a wandering monster arrived, the rest is over */
#define REST_NO_PROMPT      0           /* rest_step_affliction: the poison and disease damage of the step is done */
#define REST_ASK_POISON     1           /* rest_step_affliction: the first poisoning: continue? */
#define REST_ASK_DISEASE    2           /* rest_step_affliction: the first disease: continue? */
#define REST_DAMAGE         3           /* rest_step_affliction: deal rs->damage to member rs->member (combat_damage_member) */

void rest_begin(struct rest_state *rs);                 /* paralysis lifted; what there is to recover, counted */
int rest_heal_prompt_due(struct rest_state *rs);        /* 1: ask whether the casters should heal */
int rest_finished(const struct rest_state *rs);         /* 1: nothing is left to recover */
void rest_step_time(struct rest_state *rs);             /* 10 minutes (then the UI: party_expire_effects) */
int rest_step_wander(struct rest_state *rs);            /* a wandering monster? REST_MONSTER or REST_GO_ON */
int rest_step_affliction(struct rest_state *rs);        /* poison and disease, up to the next damage or prompt */
int rest_heal_next(struct rest_state *rs, struct rest_cure_req *req);   /* 1: cast the cure req (rest_cast_cure) */
void rest_heal_cured(struct rest_state *rs, const struct rest_cure_req *req, int armed);
void rest_step_recover(struct rest_state *rs);          /* Lay on Hands every hour, hit points every day */
int rest_relearn_next(struct rest_state *rs, struct rest_learned *out);    /* 1: one spell relearned, to announce */

/* one cure cell cast on the hurt members (rest_cast_cure) */
struct rest_cure {
    struct spell_cell *cell;
    int caster, spell_id, minute, target, casting, armed;
    int *timer_slot, *hurt_count;
};
int rest_cure_begin(struct rest_cure *c, int caster, int row, int index, int spell_id, int *timer_slot, int *hurt_count, int minute);
int rest_cure_cast(struct rest_cure *c);                /* 1: one cast made (the panels are due), 0: done */
void rest_cure_cast_done(struct rest_cure *c);          /* after the panels: the cast used, the timer armed */

#endif
