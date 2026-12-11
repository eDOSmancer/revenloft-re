/* Original defects whose target is a neighbour in the program's data layout (lane 5.L; docs/refactor/original-bugs.md
   B1102 - B1104, the OPEN lines of link/modular/layoutaudit.txt as lane 5.H found them), CODE.2.  Each case drives the
   defect's own path and prints the neighbour it reaches, with the expected values from the reference: the modular
   build must reach the same bytes (the layout restored in lane 5.L: include/c2state.h, link/modular/CODE2/order.txt).
   The objects the paths read across lie as in the program: manifest span= lays the map range out in the stub region
   (the reference and the phase 3 build), the stubs of g_party .. g_fixtures touch in the map; in the working tree's
   build they are members of one state object, or of g_game and g_world, which the runner lays one behind the other.
   The product's own distances are gate b's (link/modular/adjacent.txt, the B1102 - B1104 pairs) and the layout audit's.
   B1103  party_break_invisibility(-1) (a monster missile, the fiery oil: caster -1) tests party[-1].effects - the
          last 0x248 bytes of the level map - and when bit 9 (Invisibility to Undead) is set clears party[-1]'s timer
          9 and the bit, and sets portrait_dirty[-1]: g_msg_pending, the byte ahead of the four flags.
   B1102  a returning weapon thrown from the cursor has thrower -1, kept as owner 7 in the floor item's 3-bit field: when
          it turns back, thrown_item_step takes its range from party[7]'s strength (behind the four records:
          0xff8 bytes into them, in g_fixtures behind g_quest_flags and the m307e8 scalars), and when it arrives
          member_give_item gives it to member 7 (party[7]'s slots) and portrait_dirty[7] is set: byte 1 of
          g_hand_glyph_mask[0], two bytes behind the spill bytes.
   B1104  a strength drained below 0 is 255 (an unsigned byte; strength_drain, member_add_strength(target, -1)): a hit
          of party_attack with a weapon then adds str_dmg_adj[strength - 1] to the damage roll - the label one byte
          ahead of the table + 255, a byte of the saving throw table against death (g_save_death_table_rest), 10
          bytes behind g_monster_target_by_dir.  The bonus shows as dice_roll's fourth argument (further drains: 254, 253); strengths 1 and 25 for
          comparison. */
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include "records.h"
#include "world.h"
#include "codes.h"
#include "t.h"
/* covers: party_attack party_break_invisibility thrown_item_step member_give_item */
extern void party_break_invisibility(int member);
extern int party_attack(int member, int hand, unsigned weapon, int target);
extern int thrown_item_step(struct placed_object *item, int from_world_step);
extern unsigned char g_monsters[2200];
extern P32T(char) g_monster_types;

/* ---- fakes: the calls out of the module on the paths driven, logged */
static char flog[400], ftmp[100];
static void lg(void) { if (strlen(flog) + strlen(ftmp) < sizeof flog - 2) strcat(flog, ftmp); }
int dice_roll(int n, int sides, int add, int bonus) { sprintf(ftmp, " d(%d,%d,%d,%d)", n, sides, add, bonus); lg(); return 3; }
void snd_sfx_queue(int a, int b, int c, int d) { sprintf(ftmp, " sfxq(%d,%d,%d,%d)", a, b, c, d); lg(); }
void hud_set_hand_cooldown(int m, int h, int a, int t) { sprintf(ftmp, " cool(%d,%d,%d,%d)", m, h, a, t); lg(); }
int clock_game_ticks(void) { sprintf(ftmp, " clock"); lg(); return 5000; }
void hud_msg_post(char *s) { sprintf(ftmp, " msg[%s]", s); lg(); }
void party_set_slot_identified(int m, int slot, int id) { sprintf(ftmp, " ident(%d,%d,%d)", m, slot, id); lg(); }
void floor_item_drop(int a, int item, int id, int x, int y, int b, int c) { sprintf(ftmp, " drop(%x,%x,%d)", a, item, id); lg(); }
int mon_type_is_hostile(int t) { sprintf(ftmp, " hostile(%d)", t); lg(); return 0; }
extern struct party_member g_party[4];
extern unsigned short g_level_map[16384];
extern unsigned char g_portrait_dirty[4], g_spellpanel_open[2];
#define MSG_PENDING (g_portrait_dirty[-1])   /* g_msg_pending, read as the code reaches it (manifest span: the byte ahead of the flags) */

int main(void)
{
    int k, bit9; struct party_member *below; unsigned long crc;
    {   /* B1104 */
        static struct monster_type mtypes[2]; static struct item_type items[0x60]; struct monster *mon = (struct monster *)g_monsters;
        static const int strengths[5] = { 1, 25, 253, 254, 255 }; int i;
        P32_SET(g_monster_types, (char *)mtypes); P32_SET(g_item_types, items);
        memset(mtypes, 0, sizeof mtypes); memset(items, 0, sizeof items);
        items[0x20].dmg_dice = 1; items[0x20].dmg_sides = 8; items[0x20].speed = 4;   /* a weapon: 1d8 */
        mtypes[1].ac = 5;
        for (i = 0; i < 5; i++) {
            memset(g_party, 0, sizeof g_party); memset(g_monsters, 0, sizeof g_monsters);
            g_party[0].ability[ABIL_STR][AB_CUR] = (unsigned char)strengths[i];
            mon->type = 1; mon->hp = 100; MONSTER_FLAG_WORD(mon) = 8;   /* flag 8: every blow hits (no to-hit roll) */
            flog[0] = 0;
            k = party_attack(0, 0, 0x20, 0);
            t_line("b1104.str%d hit=%d hp=%d log:%s", strengths[i], k, mon->hp, flog);
        }
    }
    /* B1103 */
    below = (struct party_member *)((char *)g_level_map + sizeof g_level_map - sizeof(struct party_member));   /* party[-1] */
    for (bit9 = 0; bit9 < 2; bit9++) {
        memset(g_level_map, 0, sizeof g_level_map); memset(g_party, 0, sizeof g_party);
        for (k = 0; k < 4; k++) g_party[k].effects = k == 2 ? 0x20 : 0x200;   /* member 2 invisible: its flag set too */
        below->effects = 0x10000 | 0x20 | (bit9 ? 0x200 : 0); below->effect_timer[9] = 0x1234;
        MSG_PENDING = 0; memset(g_portrait_dirty, 0, 4); g_spellpanel_open[0] = 0; g_spellpanel_open[1] = 0;
        party_break_invisibility(-1);
        crc = t_crc(t_crc(0, g_level_map, sizeof g_level_map), g_party, sizeof g_party);
        t_line("b1103.bit9_%d msg_pending=%d dirty=%d%d%d%d open=%d,%d below.effects=%x below.timer9=%x state=%08lx", bit9, MSG_PENDING,
               g_portrait_dirty[0], g_portrait_dirty[1], g_portrait_dirty[2], g_portrait_dirty[3], g_spellpanel_open[0], g_spellpanel_open[1],
               (unsigned)below->effects, (unsigned)below->effect_timer[9], crc);
    }
    {   /* B1102 */
        static struct placed_object it; static struct item_type items[0x60]; int top, r;
        struct party_member *p7 = g_party + 7;      /* behind the four records, as the code reaches it (manifest span: g_party .. g_fixtures) */
        P32_SET(g_item_types, items); memset(items, 0, sizeof items); items[ITEM_RETURNING_DAGGER].weight = 10;
        for (top = 1; top >= 0; top--) {
            memset(g_party, 0, sizeof g_party); memset(p7, 0, sizeof *p7); memset(p7->inv, 0xff, sizeof p7->inv);
            p7->ability[ABIL_STR][AB_CUR] = 17;
            memset(g_portrait_dirty, 0, 6); *(int *)(g_portrait_dirty + 6) = 0x88000;   /* g_hand_glyph_mask[0] (manifest span) */
            memset(&it, 0, sizeof it); it.type = ITEM_RETURNING_DAGGER; it.owner = 7; it.top = top; it.identified = 1; it.dir = 90;
            flog[0] = 0;
            r = thrown_item_step(&it, 1);
            t_line("b1102.top%d result=%d count=%d flying=%d dir=%d face=%d member7.hands=%d,%d mask0=%x dirty=%d%d%d%d log:%s", top, r, it.count,
                   it.flying, it.dir, it.face, p7->inv[14], p7->inv[15], *(int *)(g_portrait_dirty + 6), g_portrait_dirty[0], g_portrait_dirty[1],
                   g_portrait_dirty[2], g_portrait_dirty[3], flog);
        }
    }
    return t_done();
}
