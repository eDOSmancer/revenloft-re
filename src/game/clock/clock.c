/* @modular CODE2 */
#include "c2state.h"
#include "bssalign.h"
#include "records.h"
#include "codes.h"
#include "c2clock.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
/* @fragment CODE2:m2c0c0:13 */

/* Sets the game clock and the hour mark to t. */
void clock_set(int ticks) { g_game_clock = ticks; g_clock_hour_mark = ticks; }

/* Advances in-game time: every CLOCK_TICKS_PER_HOUR ticks one hour (updates the sky, midnight spell refresh, regeneration),
   every half hour (0x21c ticks) one poison and disease tick. */
void clock_advance_time(void)
{
    int elapsed, member;
    struct party_member *p;
    if (g_effect_tick_phase == -1) {
        g_effect_tick_phase = 0;
        g_clock_hour_mark = g_game_clock;
        g_clock_effect_mark = g_game_clock;
    }
    if (g_game_clock - g_clock_hour_mark >= CLOCK_TICKS_PER_HOUR) {
        elapsed = g_game_clock - g_clock_hour_mark;
        g_clock_hour_mark = g_game_clock;
        while (elapsed >= CLOCK_TICKS_PER_HOUR) {
            g_time_of_day += 0x10000;
            sky_hourly_update();
            elapsed -= CLOCK_TICKS_PER_HOUR;
            if ((g_time_of_day & 0xffff0000) == 0) {
                for (member = 0; member < 4; member++) {
                    p = &g->party[member];
                    if (p->status < MEMBER_DEAD) {
                        if (p->cls[0] == CLASS_PALADIN) {
                            p->priest_spell[0][7].memorised = 1;
                            p->priest_spell[0][7].left = 1;
                        }
                        if (p->hp < p->hp_max) {
                            (&g_portrait_dirty)[member] = 1;
                            p->hp++;
                        }
                    }
                }
            }
            for (member = 0; member < 4; member++) {
                p = &g->party[member];
                /* B077 (original behaviour): `alive || not an elf` lets dead members regenerate */
                if ((p->status < MEMBER_DEAD || p->race != RACE_ELF) && party_wears_ring(member, 0x47) && p->hp < p->hp_max) {
                    (&g_portrait_dirty)[member] = 1;
                    p->hp++;
                }
            }
        }
    }
    if (g_game_clock - g_clock_effect_mark > CLOCK_TICKS_PER_HALF_HOUR) {
        g_clock_effect_mark = g_game_clock;
        party_poison_disease_tick(g_effect_tick_phase);
        g_effect_tick_phase = (g_effect_tick_phase + 1) % 4;
    }
}
