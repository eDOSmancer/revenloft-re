/* @modular CODE2 */
#include "bssalign.h"
#include "records.h"
extern int g_quest_flags[8];
extern struct party_member g_party[4];
extern char g_msg_text[2048];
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
#include "c2pf.h"
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
#define g_member0_flags (*(unsigned char (*)[568])((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */
#include <stdlib.h>
extern int g_quest_flags[8];
extern int g_quest_flags[8];
#define g_quest_flags ((unsigned *)g_quest_flags)
#undef g_quest_flags
extern int g_quest_flags[8];
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int pf_ticks(void);
extern int g_msg_expire_tick; extern unsigned char g_msg_pending; extern char g_msg_text[2048];
extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void text_draw_at(int, int, void *, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern unsigned char g_msg_pending; extern int g_draw_page, g_msgline_saved_rect; extern char g_msg_text[2048];
#define pf_ticks ((unsigned (*)(void))pf_ticks)
 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;
 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;
#undef pf_ticks
int rng_next(void);
int rng_next(void);
#include "chars.h"
#define M000718e0_iO ((char *)&g_party)
extern void *mem_alloc(int); extern void gfx_page_show_back(void), gfx_set_draw_page(unsigned char), dialogue_expand_alternatives(unsigned char *, char *, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, char *, int); extern void gfx_draw_res(int, int, int, int, int), snd_play_voice(int), gfx_page_show(int), sys_wait_ticks(unsigned, int), ui_click_flush(void), snd_sfx_stop(void), mem_free(void *);
extern int g_draw_page, g_res_base_portraits, g_speech_voice, g_snd_base_dialogue; extern unsigned char g_text_buf[];  extern short g_move_panel_active, g_view_zone_active;
/* @fragment CODE2:m2c0c0:8 */

#undef M000718e0_iO
#include "chars.h"
int rng_next(void);
#define M000718f0_hO (*(unsigned short *)((char *)&g_member0_flags)) /* STANDIN: the first bytes of the object */

#define CH10(k) (*(unsigned short *)((char *)&M000718f0_hO + (k) * MEMBER_SIZE))
/* Returns a random member that can act, preferring members without flag 0x80 (guest NPCs). */
int party_random_able_member(void)
{
    int member, start;
    start = ((unsigned)rng_next() << 2) >> 15;
    member = start;
    do {
        if (!(CH10(member) & 0x80) && !(CH10(member) & 0xf240)) break;
        member = (member + 1) % 4;
    } while (member != start);
    while (CH10(member) & 0xf240) member = (member + 1) % 4;
    return member;
}

#undef CH10
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)

/* Returns the first able member meeting story condition n (alignment, high or low ability, race, sex, class,
   guest), or -1. */
int party_find_by_condition(int condition)
{
    int found, i; struct party_member *slot, *member;
    found = -1;
    for (i = 0; i < 4 && found == -1; i++) {
        slot = &M000718e0_iO[i];
        member = slot;
        if (slot->status & MEMBER_CANNOT_ACT) continue;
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
/* @modular CODE2 */
#undef M000718e0_iO
extern int g_quest_flags[8];
extern int g_quest_flags[8];
#define FLAG(n) ((g_quest_flags[(n) / 32] & 1 << (n) % 32) >> (n) % 32)
#define SETF(n) (g_quest_flags[(n) / 32] |= 1 << (n) % 32)
#define RND(n) ((unsigned)(rng_next() * (n)) >> 15)
/* @fragment CODE2:m2c0c0:10 */

#undef FLAG
#undef SETF
#undef RND
#include "chars.h"
extern unsigned clock_game_ticks(void);
#define g_member0_runtime (*(unsigned *)((char *)&g_party + 267)) /* STANDIN: view, g_party + 0x10b */
#define g_member0_ready_time (*(unsigned *)((char *)&g_party + 414)) /* STANDIN: view, g_party + 0x19e */
  extern unsigned char g_portrait_dirty[];
/* Clears hand lock timers (+0x10b) and ready timers (+0x19e) that have expired and marks the portrait for
   redraw. */
void party_expire_hand_timers(void)
{
    unsigned now = clock_game_ticks();
    int member, slot;
    for (member = 0; member < 4; member++) {
        if (!(*(unsigned short *)((char *)&M000718f0_hO + member * MEMBER_SIZE) & 0x8000)) {
            for (slot = 0; slot < 2; slot++) {
                if (*(unsigned *)((char *)&g_member0_runtime + (member * MEMBER_SIZE + slot * 4)) != 0 && *(unsigned *)((char *)&g_member0_runtime + (member * MEMBER_SIZE + slot * 4)) <= now) { g_portrait_dirty[member] = 1; *(unsigned *)((char *)&g_member0_runtime + (member * MEMBER_SIZE + slot * 4)) = 0; }
            }
            for (slot = 0; slot < 3; slot++) {
                if (*(unsigned *)((char *)&g_member0_ready_time + (member * MEMBER_SIZE + slot * 4)) != 0 && *(unsigned *)((char *)&g_member0_ready_time + (member * MEMBER_SIZE + slot * 4)) <= now) { g_portrait_dirty[member] = 1; *(unsigned *)((char *)&g_member0_ready_time + (member * MEMBER_SIZE + slot * 4)) = 0; }
            }
        }
    }
}
/* @modular CODE2 */
extern unsigned clock_game_ticks(void);
extern int clock_ticks(void);
/* @fragment CODE2:m2c0c0:12 */

#include <string.h>
#define g_text_buf ((char *)g_text_buf)
#define M000718e0_iO ((struct CHR *)&g_party)
#define clock_ticks ((int (*)(void))clock_ticks)
struct CHR { char name[0x10]; unsigned short st; char p12[0x122]; unsigned char slow : 1, b1 : 7; char rest[0x113]; };
 extern char g_msg_text[2048], *g_msg_poison, *g_msg_disease; extern int g_msg_expire_tick; extern unsigned char g_msg_pending;

/* Applies poison (1 damage) and disease (3 damage) to living members and posts "<name> FEELS THE EFFECT OF
   POISON/DISEASE."; slow-poison members only every fourth tick. */
void party_poison_disease_tick(int tick)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (M000718e0_iO[i].st & 0xc000) continue;
        if (M000718e0_iO[i].st & 0x800) {
            if (M000718e0_iO[i].slow && tick % 4) return;
            combat_damage_member(i, 1);
            strcpy(g_text_buf, M000718e0_iO[i].name);
            strcat(g_text_buf, g_msg_poison);
            g_msg_expire_tick = clock_ticks() + 0x5a;
            strcpy(g_msg_text, g_text_buf);
            g_msg_pending = 1;
        }
        if (M000718e0_iO[i].st & 0x400) {
            combat_damage_member(i, 3);
            strcpy(g_text_buf, M000718e0_iO[i].name);
            strcat(g_text_buf, g_msg_disease);
            g_msg_expire_tick = clock_ticks() + 0x5a;
            strcpy(g_msg_text, g_text_buf);
            g_msg_pending = 1;
        }
    }
}
/* @modular CODE2 */
#undef g_text_buf
#undef M000718e0_iO
#undef clock_ticks
extern int g_effect_tick_phase, g_clock_hour_mark, g_clock_effect_mark, g_game_clock; extern unsigned g_time_of_day;   extern unsigned char g_portrait_dirty[];  
#include "world.h"
#include "world.h"
#include "world.h"
extern void gfx_draw_image(int, int, int, int); extern int res_get(int, int);
extern void gfx_page_show(int); extern int g_draw_page;
#include "world.h"
#define M000718e0_iO ((char *)&g_party)
#define clock_game_ticks ((int (*)(void))clock_game_ticks)
#define res_get ((unsigned char *(*)(int, int))res_get)
#undef M000718e0_iO
#undef clock_game_ticks
#undef res_get
#include "world.h"
int rng_next(void);
extern unsigned g_time_of_day; extern unsigned g_level;
int rng_next(void);
#include "world.h"
#define res_get ((void *(*)(int, int))res_get)
/* @fragment CODE2:m2c0c0:21 */

#undef res_get
#include "chars.h"

#define CH10(i) (*(unsigned short *)((char *)&M000718f0_hO + (i) * MEMBER_SIZE))
/* Maps a member's state flags to a status index 0..5 (0 dead, 1 flag 0x40, 2 normal, 3 poisoned, 4 flag
   0x1000, 5 diseased). */
int party_status_icon(int i)
{
    int r = 2;
    if (CH10(i) & 0x4000) r = 0;
    else if (CH10(i) & 0x1000) r = 4;
    else if (CH10(i) & 0x40) r = 1;
    else if (CH10(i) & 0x800) r = 3;
    else if (CH10(i) & 0x400) r = 5;
    return r;
}
