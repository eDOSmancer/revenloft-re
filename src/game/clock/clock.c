/* @modular CODE2 */
#include "bssalign.h"
#include "records.h"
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
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int pf_ticks(void);
extern int g_msg_expire_tick; extern unsigned char g_msg_pending; extern char g_msg_text[2048];
extern unsigned char g_msg_pending; extern int g_draw_page, g_msgline_saved_rect; extern char g_msg_text[2048];
#define pf_ticks ((unsigned (*)(void))pf_ticks)
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;
#undef pf_ticks
#include "chars.h"
#define M000718e0_iO ((char *)&g_party)
extern int g_draw_page, g_res_base_portraits, g_speech_voice, g_snd_base_dialogue; extern unsigned char g_text_buf[];  extern short g_move_panel_active, g_view_zone_active;
#undef M000718e0_iO
#include "chars.h"
#define M000718f0_hO (*(unsigned short *)((char *)&g_member0_flags)) /* STANDIN: the first bytes of the object */
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
#undef M000718e0_iO
#include "chars.h"
  extern unsigned char g_portrait_dirty[];
#include <string.h>
#define g_text_buf ((char *)g_text_buf)
#define M000718e0_iO ((struct CHR *)&g_party)
#define pf_ticks ((int (*)(void))pf_ticks)
struct CHR { char name[0x10]; unsigned short st; char p12[0x122]; unsigned char slow : 1, b1 : 7; char rest[0x113]; };
 extern char g_msg_text[2048], *g_msg_poison, *g_msg_disease; extern int g_msg_expire_tick; extern unsigned char g_msg_pending;
void party_poison_disease_tick(int tick);
/* @fragment CODE2:m2c0c0:13 */

#undef g_text_buf
#undef M000718e0_iO
#undef pf_ticks

/* Sets the game clock and the hour mark to t. */
void clock_set(int ticks) { g_game_clock = ticks; g_clock_hour_mark = ticks; }

struct ST { unsigned char f : 8; };
extern void sky_hourly_update(void); extern int party_wears_ring(int, int);
#define g_member0_priest_slot (*(struct ST *)((char *)&g_party + 193)) /* STANDIN: view, g_party + 0xc1 */
#define g_member0_hp (*(short *)((char *)&g_party + 28)) /* STANDIN: view, g_party + 0x1c */
#define g_member0_maxhp (*(short *)((char *)&g_party + 30)) /* STANDIN: view, g_party + 0x1e */
#define g_member0_race (*(unsigned char *)((char *)&g_party + 20)) /* STANDIN: view, g_party + 0x14 */
extern int g_effect_tick_phase, g_clock_hour_mark, g_clock_effect_mark, g_game_clock; extern unsigned g_time_of_day;   extern unsigned char g_portrait_dirty[];  
#define CH16(o) (*(unsigned short *)((char *)&M000718f0_hO + (o)))
#define HP(o) (*(short *)((char *)&g_member0_hp + (o)))
#define MAXHP(o) (*(short *)((char *)&g_member0_maxhp + (o)))
/* Advances in-game time: every CLOCK_TICKS_PER_HOUR ticks one hour (updates the sky, midnight spell refresh, regeneration),
   every half hour (0x21c ticks) one poison and disease tick. */
void clock_advance_time(void)
{
    int elapsed, member, member_off;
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
                for (member = 0, member_off = 0; member < 4; member++, member_off += MEMBER_SIZE) {
                    if (CH16(member_off) < 0x4000) {
                        if (*((signed char *)&g_member0_class0 + member_off) == 1) ((struct ST *)((char *)&g_member0_priest_slot + member_off))->f = 0x11;
                        if (HP(member_off) < MAXHP(member_off)) {
                            g_portrait_dirty[member] = 1;
                            HP(member_off)++;
                        }
                    }
                }
            }
            for (member = 0, member_off = 0; member < 4; member++, member_off += MEMBER_SIZE) {
                if ((CH16(member_off) < 0x4000 || *((unsigned char *)&g_member0_race + member_off) != 5) && party_wears_ring(member, 0x47) && HP(member_off) < MAXHP(member_off)) {
                    g_portrait_dirty[member] = 1;
                    HP(member_off)++;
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
