/* Fix test (phase 6, docs/fixes.md FIX_B035), CODE.2: rest_party (src/game/party/rest.c), the UI side of resting.  The
   answer to the healing prompt (rest_state.heal_wanted) is assigned only when the prompt is asked (somebody hurt and a
   healer present); otherwise the original reads it uninitialised and, when the stack held a non-zero value there,
   looks for healing casts every step.  With FIX_B035 it starts at 0.  The rules (src/game/party/restrule.c) are fakes:
   one 10-minute step, nobody to heal, no prompt; the stack is filled with 0xff first.  Expected values written by hand
   (tests/expected-fix/). */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "c2rest.h"
#include "t.h"
#include "p32.h"
extern void rest_party(void);
extern P32T(char) g_rest_minutes_fmt; extern P32T(char) g_rest_hours_fmt;
static int finished_calls, heal_next_calls, steps, msgs;
int rest_blocked(void) { return 0; }
void rest_begin(struct rest_state *rs)          /* every member but heal_wanted, as the rule leaves it */
{
    int keep = rs->heal_wanted, k;
    rs->hurt_count = rs->mage_pending = rs->priest_pending = 0;
    for (k = 0; k < 4; k++) rs->priest_ready_minute[k] = rs->mage_last_minute[k] = 0;
    rs->minute = rs->told_poison = rs->told_disease = rs->any_pending = rs->time_up = rs->member = rs->stage = 0;
    rs->learn_phase = rs->learn_cell = rs->damage = 0;
    rs->heal_wanted = keep;
}
int rest_heal_prompt_due(struct rest_state *rs) { (void)rs; return 0; }
int ui_confirm_dialogue(char *s) { (void)s; return 1; }
int rest_finished(const struct rest_state *rs) { (void)rs; return finished_calls++ > 0; }
void rest_step_time(struct rest_state *rs) { steps++; rs->minute += 10; }
void party_expire_effects(void) { }
int rest_step_wander(struct rest_state *rs) { (void)rs; return REST_GO_ON; }
int rest_step_affliction(struct rest_state *rs) { (void)rs; return REST_NO_PROMPT; }
int rest_heal_next(struct rest_state *rs, struct rest_cure_req *c) { (void)rs; (void)c; heal_next_calls++; return 0; }
void rest_step_recover(struct rest_state *rs) { (void)rs; }
void hud_draw_party_panels(int f) { (void)f; }
int eng_next_event(void *ev, int mode) { (void)ev; (void)mode; return 0; }
void hud_msg_post(char *s) { msgs++; t_line("message: %s", s); }
void hud_msg_draw(void) { }
void clock_set(int c) { (void)c; }

static int dirty(int n) { volatile unsigned char b[1024]; int k; for (k = 0; k < (int)sizeof b; k++) b[k] = 0xff; return b[n & 1023] + n; }

int main(void)
{
    static char mfmt[] = "rested %d minutes", hfmt[] = "rested %d hours %d minutes";
    t_check("fix.B035 switch on", FIX_B035, 1);
    P32_SET(g_rest_minutes_fmt, mfmt); P32_SET(g_rest_hours_fmt, hfmt);
    dirty(1);
    rest_party();
    t_check("steps", steps, 1);
    t_check("healing casts looked for", heal_next_calls, 0);
    t_check("messages", msgs, 1);
    return t_done();
}
