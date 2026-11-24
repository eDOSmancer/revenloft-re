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
#include <stdlib.h>
#include <string.h>
int rng_next(void);
/* @fragment CODE2:m2c0c0:8 */

/* Returns a random member that can act, preferring members without flag 0x80 (guest NPCs).
   B080 (original behaviour): never returns when nobody can act. */
int party_random_able_member(void)
{
    int member, start;
    start = ((unsigned)rng_next() << 2) >> 15;
    member = start;
    do {
        if (!(g->party[member].status & MEMBER_GUEST) && !(g->party[member].status & MEMBER_CANNOT_ACT)) break;
        member = (member + 1) % 4;
    } while (member != start);
    while (g->party[member].status & MEMBER_CANNOT_ACT) member = (member + 1) % 4;
    return member;
}

/* Returns the first able member meeting story condition n (alignment, high or low ability, race, sex, class,
   guest), or -1. */
int party_find_by_condition(int condition)
{
    int found, i; struct party_member *member;
    found = -1;
    for (i = 0; i < 4 && found == -1; i++) {
        member = &g->party[i];
        if (member->status & MEMBER_CANNOT_ACT) continue;
        switch (condition) {
        case 34: if (member->status & MEMBER_GUEST) found = i; break;
        case 0: if (member->alignment == ALIGN_LG) found = i; break;
        case 1: if (member->alignment == ALIGN_NG) found = i; break;
        case 2: if (member->alignment == ALIGN_CG) found = i; break;
        case 3: if (member->alignment == ALIGN_LN) found = i; break;
        case 4: if (member->alignment == ALIGN_TN) found = i; break;
        case 5: if (member->alignment == ALIGN_CN) found = i; break;
        case 6: if (member->ability[ABIL_CHA][AB_CUR] > 16) found = i; break;
        case 7: if (member->ability[ABIL_CHA][AB_CUR] < 10) found = i; break;
        case 8: if (member->ability[ABIL_STR][AB_CUR] > 16) found = i; break;
        case 9: if (member->ability[ABIL_STR][AB_CUR] < 10) found = i; break;
        case 10: if (member->ability[ABIL_INT][AB_CUR] > 16) found = i; break;
        case 11: if (member->ability[ABIL_INT][AB_CUR] < 10) found = i; break;
        case 12: if (member->ability[ABIL_DEX][AB_CUR] > 16) found = i; break;
        case 13: if (member->ability[ABIL_DEX][AB_CUR] < 10) found = i; break;
        case 14: if (member->ability[ABIL_CON][AB_CUR] > 16) found = i; break;
        case 15: if (member->ability[ABIL_CON][AB_CUR] < 10) found = i; break;
        case 16: if (member->ability[ABIL_WIS][AB_CUR] > 16) found = i; break;
        case 17: if (member->ability[ABIL_WIS][AB_CUR] < 10) found = i; break;
        case 18: if (member->race == RACE_HUMAN) found = i; break;
        case 19: if (member->race == RACE_ELF) found = i; break;
        case 20: if (member->race == RACE_HALF_ELF) found = i; break;
        case 21: if (member->race == RACE_DWARF) found = i; break;
        case 22: if (member->race == RACE_GNOME) found = i; break;
        case 23: if (member->race == RACE_HALFLING) found = i; break;
        case 24: if (member->race != RACE_HUMAN && member->race != RACE_HALF_ELF) found = i; break;
        case 31: if (member->sex == 0) found = i; break;
        case 32: if (member->sex == 1) found = i; break;
        case 27: if (member->cls[0] == CLASS_PALADIN) found = i; break;
        case 25: if (member->cls[0] == CLASS_FIGHTER || member->cls[1] == CLASS_FIGHTER || member->cls[2] == CLASS_FIGHTER) found = i; break;
        case 26: if (member->cls[0] == CLASS_RANGER || member->cls[1] == CLASS_RANGER || member->cls[2] == CLASS_RANGER) found = i; break;
        case 30: if (member->cls[0] == CLASS_THIEF || member->cls[1] == CLASS_THIEF || member->cls[2] == CLASS_THIEF) found = i; break;
        case 29: if (member->cls[0] == CLASS_CLERIC || member->cls[1] == CLASS_CLERIC || member->cls[2] == CLASS_CLERIC) found = i; break;
        case 28: if (member->cls[0] == CLASS_MAGE || member->cls[1] == CLASS_MAGE || member->cls[2] == CLASS_MAGE) found = i; break;
        }
    }
    return found;
}
/* @fragment CODE2:m2c0c0:10 */
/* Clears hand lock timers (+0x10b) and ready timers (+0x19e) that have expired and marks the portrait for
   redraw. */
void party_expire_hand_timers(void)
{
    unsigned now = clock_game_ticks();
    int member, slot;
    struct party_member *p;
    for (member = 0; member < 4; member++) {
        p = &g->party[member];
        if (!(p->status & MEMBER_GONE)) {
            for (slot = 0; slot < 2; slot++) {
                if (p->hand_cooldown[slot] != 0 && (unsigned)p->hand_cooldown[slot] <= now) { (&g_portrait_dirty)[member] = 1; p->hand_cooldown[slot] = 0; }
            }
            for (slot = 0; slot < 3; slot++) {
                if (p->hand_ready[slot] != 0 && (unsigned)p->hand_ready[slot] <= now) { (&g_portrait_dirty)[member] = 1; p->hand_ready[slot] = 0; }
            }
        }
    }
}
/* @modular CODE2 */
extern int clock_ticks(void);
/* @fragment CODE2:m2c0c0:12 */

#define EFFECT_SLOW_POISON 0x00010000   /* bit 16 of the effects word: poison works only every fourth tick */

/* Applies poison (1 damage) and disease (3 damage) to living members and posts "<name> FEELS THE EFFECT OF
   POISON/DISEASE."; slow-poison members only every fourth tick.
   B079 (original behaviour): a slow-poisoned member off its tick ends the whole loop (`return`, not `continue`). */
void party_poison_disease_tick(int tick)
{
    int i;
    struct party_member *p;
    for (i = 0; i < 4; i++) {
        p = &g->party[i];
        if (p->status & (MEMBER_GONE | MEMBER_DEAD)) continue;
        if (p->status & MEMBER_POISONED) {
            if ((p->effects & EFFECT_SLOW_POISON) && tick % 4) return;
            combat_damage_member(i, 1);
            strcpy(g_text_buf, p->name);
            strcat(g_text_buf, g_msg_poison);
            g_msg_expire_tick = clock_ticks() + 0x5a;
            strcpy(g->msg_text, g_text_buf);
            g_msg_pending = 1;
        }
        if (p->status & MEMBER_DISEASED) {
            combat_damage_member(i, 3);
            strcpy(g_text_buf, p->name);
            strcat(g_text_buf, g_msg_disease);
            g_msg_expire_tick = clock_ticks() + 0x5a;
            strcpy(g->msg_text, g_text_buf);
            g_msg_pending = 1;
        }
    }
}
/* @modular CODE2 */
#include "world.h"
/* @fragment CODE2:m2c0c0:21 */

/* Maps a member's state flags to a status index 0..5 (0 dead, 1 flag 0x40, 2 normal, 3 poisoned, 4 flag
   0x1000, 5 diseased). */
int party_status_icon(int i)
{
    int r = 2;
    if (g->party[i].status & MEMBER_DEAD) r = 0;
    else if (g->party[i].status & MEMBER_PARALYSED) r = 4;
    else if (g->party[i].status & MEMBER_STATE_0040) r = 1;
    else if (g->party[i].status & MEMBER_POISONED) r = 3;
    else if (g->party[i].status & MEMBER_DISEASED) r = 5;
    return r;
}
