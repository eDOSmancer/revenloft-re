/* The member target rules of the spells alone, CODE.2 (docs/REFACTOR.md 6.4 step 3.11; modular-only: the functions are
   made in phase 3): src/game/spells/memtgt.c with the generator somcase.c only (nothing of the UI is linked; clock,
   dice and class level are the generator's fakes).  The driver does what spell_cast_on_member does with the clicks -
   a right click cancels (0), a click on a portrait of a member who may receive the spell casts it (1), any other click
   is ignored - and prints som1's result lines.  Expected file: som1's expected file (from the reference) without its
   "ui" lines. */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "c2rules.h"
/* covers: spell_member_at_click spell_member_targetable spell_member_effect_apply spell_member_cast_end */
struct som_click { short x, y, buttons; };
extern char som_log[]; extern int som_mask, som_spell, som_anim, som_duration, som_sound, som_caster, som_unit, som_nclicks; extern struct som_click som_click[4];
void som_case(void); unsigned long som_state(void);

int main(void)
{
    int n, q, r, target; unsigned long cc = 0;
    t_seed(3114);
    for (n = 0; n < 1000; n++) {
        som_case();
        for (q = 0, r = -1; r == -1; q++) {
            struct som_click *c = &som_click[q < som_nclicks ? q : som_nclicks - 1];
            if (c->buttons & 2) { r = 0; break; }
            target = spell_member_at_click(c->x, c->y);
            if (target != -1 && spell_member_targetable(som_spell, target)) {
                spell_member_effect_apply(som_mask, som_spell, som_duration, som_caster, som_unit, target);
                spell_member_cast_end(som_spell, target);
                r = 1;
            }
        }
        cc = t_crc(t_crc_long(t_crc_long(cc, r), som_state()), som_log, strlen(som_log));
        if (n < 40) t_line("som.%d spell=%d mask=%x clicks=%d -> %d state=%08lx%s", n, som_spell, som_mask, som_nclicks, r, som_state(), som_log);
    }
    t_line("som.crc=%08lx", cc);
    return t_done();
}
