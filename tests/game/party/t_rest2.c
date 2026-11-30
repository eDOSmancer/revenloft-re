/* The rest rules alone, CODE.2 (lane 4.U1, docs/REFACTOR.md 6.5; modular-only: the functions are made in phase 4):
   src/game/party/restrule.c with nothing of the UI linked.  The driver does what rest_party and rest_cast_cure
   (rest.c, the UI side) do between the steps: the prompts are answered from the case, the panel redraws, the
   announcements and the key peeks are logged, Escape comes after the case's number of steps.  The rule callees of
   other modules are fakes logging into the line: spell_caster_slot (cleric, high paladin / mage by class 0),
   member_has_class, combat_damage_member and spell_apply_cure (hit points, as rest1's hooks), rest_count_unlearned,
   rest_wandering_monster, sky_hourly_update, party_expire_effects; rng_next is the generator (seeded per case).
   Cases 0 .. 26 are rest1's rest_party cases (its party set-ups and answers), so the two tests walk the same paths;
   27 and 28 are this test's own (all three priest cure cells cast; mage uses pending with none left to relearn).
   Per case: the log (its CRC beyond 600 characters), the minutes, the clocks, the counts left, hit points, status
   and the party's CRC.  Expected file from the modular build (no original; rest_party's steps are certified by rest1,
   whose expected file did not change with the split).  Chain: for cases 0 .. 26 the clock, time of day, hit points,
   status and party CRC of each case are those of rest1's expected file (taken from the reference); checked by script
   when the golden was taken.  Every conditional jump of the twelve rule functions is killed by this test.  Lane 4.V6 (thirteen with rest_step_wander, all killed):
   party_expire_effects and the poison / disease damage (combat_damage_member) are the UI side's now, between
   rest_step_time / rest_step_wander and on REST_DAMAGE: the driver makes those calls, the log is the one of before. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "records.h"
#include "codes.h"
#include "spells.h"
#include "c2rest.h"
#include "t.h"
#include "state.h"
/* covers: rest_begin rest_heal_prompt_due rest_finished rest_step_time rest_step_wander rest_step_affliction rest_heal_next rest_heal_cured rest_step_recover rest_relearn_next rest_cure_begin rest_cure_cast rest_cure_cast_done */
extern struct party_member g_party[4];
extern int g_game_clock; extern unsigned g_time_of_day;
T_STATEDEF4 unsigned char g_portrait_dirty[4];

static char lg[4000]; static int lgn, lgcalls;
static void L(const char *fmt, int a, int b, int c)
{
    char s[64]; int n; sprintf(s, fmt, a, b, c); n = (int)strlen(s); lgcalls++;
    if (lgn + n < (int)sizeof lg - 1) { strcpy(lg + lgn, s); lgn += n; }
}
static int curebonus, warrior_k, wander_ret, nans, posans; static int ans[8];
int spell_caster_slot(int kind, int m)
{
    int r = -1;
    if (kind == 0) { if (g_party[m].cls[0] == CLASS_CLERIC || (g_party[m].cls[0] == CLASS_PALADIN && g_party[m].level[0] >= 9)) r = 0; }
    else if (g_party[m].cls[0] == CLASS_MAGE) r = 0;
    if ((g_party[m].status & MEMBER_CANNOT_ACT) != 0) r = -1;
    L(" slot(%d,%d)=%d", kind, m, r); return r;
}
int member_has_class(int m, int cls) { int r = m == warrior_k && cls == CLASS_PALADIN; L(" class(%d,%d)=%d", m, cls, r); return r; }
void combat_damage_member(int m, int dmg) { L(" dmg(%d,%d)", m, dmg, 0); g_party[m].hp = (short)(g_party[m].hp - dmg); if (g_party[m].hp < 1) g_party[m].hp = 1; }
int spell_apply_cure(int spell, int k, int caster)
{
    L(" cure(%x,%d,%d)", spell, k, caster);
    g_party[k].hp = (short)(g_party[k].hp + curebonus); if (g_party[k].hp > g_party[k].hp_max) g_party[k].hp = g_party[k].hp_max; return 0;
}
void rest_count_unlearned(int m, int *priest, int *mage) { L(" unlearned(%d,%d,%d)", m, *priest, *mage); }
int rest_wandering_monster(void) { L(" wander=%d", wander_ret, 0, 0); return wander_ret; }
void sky_hourly_update(void) { L(" sky", 0, 0, 0); }
void party_expire_effects(void) { L(" expire", 0, 0, 0); }

static int nkeys, kcalls, other_from, other_to;
static int peek(void) { kcalls++; L(" peek", 0, 0, 0); return kcalls > nkeys ? 0x1b : kcalls >= other_from && kcalls < other_to ? 0x41 : 0; }
static int ask(int which) { int r = posans < nans ? ans[posans++] : 1; L(" ask(%d)=%d", which, r, 0); return r; }
static void ms(int r, int row, int col) { (void)row; if (r) ans[nans++] = col >= 0xb0; }

/* what rest_cast_cure does around the cure steps */
static int cast_cure(int caster, int row, int index, int spell_id, int *timer_slot, int *hurt_count, int minute)
{
    struct rest_cure c;
    if (!rest_cure_begin(&c, caster, row, index, spell_id, timer_slot, hurt_count, minute)) return 0;
    while (rest_cure_cast(&c)) { L(" panels", 0, 0, 0); rest_cure_cast_done(&c); }
    return c.armed;
}
/* what rest_party does around the steps; heal: the value rs.heal_wanted has when it is not asked (B035) */
static int rest(int heal, int *minute, int *left)
{
    struct rest_state rs; struct rest_cure_req req; struct rest_learned learned; int a, end = 0;
    rs.heal_wanted = heal;
    rest_begin(&rs);
    if (rest_heal_prompt_due(&rs)) rs.heal_wanted = ask(0);
    do {
        if (rest_finished(&rs)) break;
        rest_step_time(&rs); party_expire_effects();
        if (rest_step_wander(&rs) == REST_MONSTER) { end = 1; break; }
        while ((a = rest_step_affliction(&rs)) != REST_NO_PROMPT) {
            if (a == REST_DAMAGE) { combat_damage_member(rs.member, rs.damage); continue; }      /* the UI side deals it (lane 4.V6) */
            if (!ask(a)) { end = 2; break; }
        }
        if (end) break;
        if (rs.heal_wanted) while (rest_heal_next(&rs, &req)) rest_heal_cured(&rs, &req, cast_cure(req.caster, req.row, req.index, req.spell_id, req.timer_slot, &rs.hurt_count, rs.minute));
        rest_step_recover(&rs);
        L(" panels", 0, 0, 0);
        if (rs.time_up) while (rest_relearn_next(&rs, &learned)) L(" learned(%d,%x)", learned.member, learned.string_id, 0);
    } while (peek() != 0x1b);
    *minute = rs.minute; left[0] = rs.hurt_count; left[1] = rs.mage_pending; left[2] = rs.priest_pending; left[3] = rs.any_pending;
    return end;
}

static void healthy_party(void)
{
    int k; memset(g_party, 0, sizeof g_party);
    for (k = 0; k < 4; k++) { g_party[k].cls[0] = g_party[k].cls[1] = g_party[k].cls[2] = -1; g_party[k].hp = g_party[k].hp_max = (short)(20 + k); g_party[k].level[0] = 4; g_party[k].name[0] = (char)('A' + k); g_party[k].name[1] = 0; }
    g_level_header.sky_set = 0xff; g_game_clock = 1000; g_time_of_day = 0x20000 + 100;
}

int main(void)
{
    int i, k, end, minute, left[4]; unsigned long cc = 0;
    for (k = 0; k < 29; k++) {
        healthy_party(); curebonus = 6; nkeys = 3; kcalls = 0; other_from = other_to = -1; nans = posans = 0; wander_ret = 0; srand(77 + k);
        warrior_k = k == 11 ? 3 : -1; memset(g_portrait_dirty, 0, 4);
        switch (k) {                        /* rest1's cases (0: the blocked place is rest_blocked's, here an ordinary rest) */
        case 2: g_party[0].hp = 5; g_party[1].hp = 3; nkeys = 150; break;
        case 3: g_party[1].status = MEMBER_POISONED; g_party[1].hp = 3; g_party[0].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;
        case 4: g_party[1].status = MEMBER_POISONED; g_party[1].hp = 3; g_party[0].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0x70); break;
        case 5: g_party[2].status = MEMBER_DISEASED; g_party[2].hp = 2; g_party[3].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;
        case 6: g_party[2].status = MEMBER_DISEASED; g_party[2].hp = 2; g_party[3].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0x70); break;
        case 7: case 8: case 9: case 10: case 11:
            g_party[0].cls[0] = 3; g_party[0].caster = CASTER_PRIEST; g_party[0].level[0] = 3; g_party[0].priest_spell[0][1].memorised = 3; g_party[0].priest_spell[0][1].left = 3;
            g_party[1].hp = 6; g_party[3].hp = 8; nkeys = 3; ms(0, 0, 0); ms(1, 0xd0, k == 8 ? 0x70 : 0xb0);
            if (k >= 9) { g_party[1].cls[0] = 4; g_party[1].caster = CASTER_MAGE; g_party[1].mage_spell[1][2].memorised = 2; g_party[1].mage_spell[1][2].left = 0; g_party[1].mage_spell[0][0].memorised = 1; g_party[1].mage_spell[0][0].left = 0;
                          g_party[0].priest_spell[2][3].memorised = 1; g_party[0].priest_spell[2][3].left = 0; g_party[0].priest_spell[0][4].memorised = 2; g_party[0].priest_spell[0][4].left = 1; nkeys = 60; }
            if (k == 10) { g_party[2].cls[0] = CLASS_PALADIN; g_party[2].status = MEMBER_PARALYSED; g_party[3].status = MEMBER_DEAD; }
            break;
        case 12:
            g_time_of_day = 0x100; g_party[1].hp = 3; g_party[2].cls[0] = CLASS_PALADIN; g_party[3].cls[0] = CLASS_CLERIC; g_party[3].caster = CASTER_PRIEST; g_party[3].level[0] = 2;
            g_party[0].status = MEMBER_DEAD; g_party[0].cls[0] = CLASS_PALADIN; nkeys = 10; break;
        case 13:
            g_party[0].status = MEMBER_POISONED; g_party[1].status = MEMBER_GONE; g_party[1].cls[0] = CLASS_PALADIN; g_party[1].hp = 4; nkeys = 8; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;
        case 14: case 15: case 16: case 17: case 18: case 19:
            { static const unsigned char c01[] = { 0x0f, 0x00, 0x0f, 0x0f, 0x0f, 0x22 }, c30[] = { 0x01, 0x00, 0x0f, 0x0f, 0x0f, 0x0f }, c40[] = { 0x0f, 0x00, 0x0f, 0x01, 0x0f, 0x0f }, c50[] = { 0x0f, 0x00, 0x0f, 0x0f, 0x01, 0x0f };
              int v = k - 14; unsigned char *b = (unsigned char *)g_party[0].priest_spell;
              g_party[0].cls[0] = CLASS_CLERIC; g_party[0].caster = CASTER_PRIEST; g_party[0].level[0] = 3; g_party[1].hp = 5;
              b[0 * 10 + 1] = c01[v]; b[3 * 10 + 0] = c30[v]; b[4 * 10 + 0] = c40[v]; b[5 * 10 + 0] = c50[v]; nkeys = 1; ms(0, 0, 0); ms(1, 0xd0, 0x70); }
            break;
        case 20: g_level_header.sky_set = 0; g_party[1].hp = 3; nkeys = 200; wander_ret = 1; break;
        case 21:
            g_party[1].cls[0] = CLASS_MAGE; g_party[1].caster = CASTER_MAGE; g_party[1].level[0] = 9; g_party[1].hp = 7;
            for (i = 0; i < 3; i++) { g_party[1].mage_spell[i][0].memorised = 3; g_party[1].mage_spell[i][0].left = 0; g_party[1].mage_spell[i][4].memorised = 1; g_party[1].mage_spell[i][4].left = 0; }
            g_party[1].mage_spell[4][9].memorised = 2; g_party[1].mage_spell[4][9].left = 5;
            g_party[3].cls[0] = CLASS_MAGE; g_party[3].caster = CASTER_MAGE; g_party[3].status = MEMBER_DEAD; g_party[3].mage_spell[0][0].memorised = 2; nkeys = 120; break;
        case 22:
            g_party[0].cls[0] = CLASS_CLERIC; g_party[0].caster = CASTER_PRIEST; g_party[0].level[0] = 5; g_party[0].priest_spell[1][3].memorised = 2; g_party[0].priest_spell[1][3].left = 0;
            g_party[0].priest_spell[2][2].memorised = 1; g_party[0].priest_spell[2][2].left = 4;
            g_party[2].cls[0] = CLASS_PALADIN; g_party[2].caster = CASTER_PALADIN; g_party[2].priest_spell[0][2].memorised = 1; g_party[2].priest_spell[0][2].left = 0;
            g_party[3].caster = CASTER_PRIEST; g_party[3].status = MEMBER_DEAD; g_party[3].priest_spell[0][0].memorised = 1; nkeys = 120; break;
        case 23:
            g_party[0].cls[0] = CLASS_MAGE; g_party[0].caster = CASTER_MAGE; g_party[0].mage_spell[0][1].memorised = 2; g_party[0].mage_spell[0][1].left = 0; g_party[0].status = MEMBER_POISONED; g_party[0].hp = 1;
            g_party[1].cls[0] = CLASS_CLERIC; g_party[1].caster = CASTER_PRIEST; g_party[1].priest_spell[0][3].memorised = 2; g_party[1].priest_spell[0][3].left = 1; g_party[1].status = MEMBER_DISEASED; g_party[1].hp = 3;
            nkeys = 6; ms(0, 0, 0); ms(1, 0xd0, 0xb0); ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;
        case 24: g_party[0].hp = 2; g_party[1].hp = 20; g_party[2].status = MEMBER_DEAD; g_party[2].hp = 3; nkeys = 500; break;
        case 25:
            warrior_k = 2; curebonus = 1; g_party[0].cls[0] = CLASS_CLERIC; g_party[0].caster = CASTER_PRIEST; g_party[0].level[0] = 3; g_party[0].priest_spell[0][1].memorised = 1; g_party[0].priest_spell[0][1].left = 1;
            g_party[2].cls[0] = CLASS_PALADIN; g_party[2].priest_spell[0][7].memorised = 1; g_party[2].priest_spell[0][7].left = 1; g_party[1].hp = 5; nkeys = 30; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;
        case 26: g_party[0].hp = 5; g_party[1].hp = 3; nkeys = 10; other_from = 3; other_to = 7; break;
        case 27:                            /* (rest2 only) a cleric casting from all three cure cells; a mage's level 8 spell */
            g_party[0].cls[0] = CLASS_CLERIC; g_party[0].caster = CASTER_PRIEST; g_party[0].level[0] = 9;
            g_party[0].priest_spell[0][1].memorised = 1; g_party[0].priest_spell[0][1].left = 1; g_party[0].priest_spell[3][0].memorised = 2; g_party[0].priest_spell[3][0].left = 2;
            g_party[0].priest_spell[4][0].memorised = 2; g_party[0].priest_spell[4][0].left = 2; g_party[1].hp = 2; g_party[2].hp = 3; g_party[3].hp = 4; curebonus = 2;
            g_party[1].cls[0] = CLASS_MAGE; g_party[1].caster = CASTER_MAGE; g_party[1].mage_spell[7][3].memorised = 2; g_party[1].mage_spell[7][3].left = 0; nkeys = 120; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;
        case 28:                            /* (rest2 only) mage uses pending but none left to relearn: the level loop ends at 8 */
            g_party[1].cls[0] = CLASS_MAGE; g_party[1].caster = CASTER_MAGE; g_party[1].mage_spell[2][3].memorised = 2; g_party[1].mage_spell[2][3].left = 0; g_party[1].hp = 3;
            g_party[0].status = MEMBER_POISONED; g_party[0].hp = 1; nkeys = 120; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;
        }
        lgn = 0; lg[0] = 0; lgcalls = 0;
        end = rest(k % 2 ? -1 : 0, &minute, left);
        cc = t_crc(t_crc(cc, lg, (unsigned)lgn), g_party, sizeof g_party);
        if (lgn < 600) t_line("rest.%d calls=%d log:%s", k, lgcalls, lg);
        else t_line("rest.%d calls=%d crc=%08lx head:%.240s", k, lgcalls, t_crc(0, lg, (unsigned)lgn), lg);
        t_line("  end=%d minute=%d clock=%d tod=%x keys=%d answers %d of %d left=%d,%d,%d,%d hp %d/%d %d/%d %d/%d %d/%d status %x %x %x %x dirty=%d%d%d%d party crc=%08lx", end, minute, g_game_clock, g_time_of_day, kcalls, posans, nans,
               left[0], left[1], left[2], left[3], g_party[0].hp, g_party[0].hp_max, g_party[1].hp, g_party[1].hp_max, g_party[2].hp, g_party[2].hp_max, g_party[3].hp, g_party[3].hp_max,
               g_party[0].status, g_party[1].status, g_party[2].status, g_party[3].status, g_portrait_dirty[0], g_portrait_dirty[1], g_portrait_dirty[2], g_portrait_dirty[3], t_crc(0, g_party, sizeof g_party));
    }
    t_line("rest.crc=%08lx", cc);
    return t_done();
}
