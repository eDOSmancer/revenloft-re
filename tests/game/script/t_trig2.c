/* The trigger operation rule alone, CODE.2 (docs/REFACTOR.md 6.4 step 3.11; modular-only: the function is made in
   phase 3): src/game/script/trigops.c (with trigger.c for the fixture door, Irmgarde's wall and the two story events;
   the missile, sound, music, text page, mouse and cinematic imports are stubs that fail the test; the dialogue and the
   redraw of the story events are silent fakes).  The cases are trig1's (trigcase.c); the driver does what
   script_run_trigger does with the rule's answers - the cell object lookup per operation, the story events, a
   cinematic ends the script - and prints trig1's result lines.  Expected file: trig1's expected file (from the
   reference) without its "ui" lines. */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "story.h"
#include "c2rules.h"
#include "p32.h"
/* covers: script_trigger_op */
extern void story_strahd_returns(void), story_possess_member(void);
extern void *level_find_cell_object(int, int);
extern P32T(uchar) g_level_trigger_scripts;
/* the cases of trig1 / trig2: tests/game/script/trigcase.c */
#define CASES 3000
int trig_case(void); unsigned long trig_state_crc(void); extern char trig_log[1200];

void dialogue_start_encounter(int n) { n = n; }
void world_step_and_render(void) { }

int main(void)
{
    int n, id, k; unsigned long cc = 0, after; unsigned char *script, *op;
    t_seed(3111);
    for (n = 0; n < CASES; n++) {
        id = trig_case();
        if (id != -1) {
            script = P32_GET(g_level_trigger_scripts) + id * TRIGGER_SCRIPT_SIZE;
            for (k = 0, op = script; k < script[0]; k++, op += TRIGGER_OP_SIZE) {
                if (script_trigger_op(op, (struct OBJ *)level_find_cell_object(op[3], op[2])) != TRIG_STORY) continue;
                if (op[4] == STORY_STRAHD_RETURNS) story_strahd_returns();
                else if (op[4] == STORY_POSSESS_MEMBER) story_possess_member();
                else break;
            }
        }
        after = trig_state_crc();
        cc = t_crc(t_crc_long(t_crc_long(cc, n), (long)after), trig_log, strlen(trig_log));
        if (n < 40) t_line("trig.%d id=%d state=%08lx log:%s", n, id, after, trig_log);
    }
    t_line("trig.crc=%08lx cases=%d", cc, CASES);
    return t_done();
}
