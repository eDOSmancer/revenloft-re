/* The combat resolution rules alone, CODE.2 (lane 4.U2; modular-only: the functions are made in phase 4): src/game/combat/
   combrule.c with every callee a driver-side fake that logs its arguments (the dice, the generator, the clocks, the saving
   throw, the target test, the attack rolls, the NPC lookup, the ring, the strength change, the quest flags, the floor drop,
   the wall, the respawn, the hostility and company tests, the target picker, the invisibility break, the class tests, the
   resistance).  Nothing of the UI is linked: no sound, message, drawing or script function is defined here, and the stub
   report shows that the rules call none (stubs).  Per case the result, the blow and the CRC of the changed state (party,
   monster record, spell panel and portrait flags, story event, charges) with the ordered log.
   The rules' behaviour is certified by the class 3 test comb2 (the original's goldens: the wrappers in combat.c call these
   rules and comb2's expected file stays unchanged); this test's expected file is taken from the modular build at the
   commit of the split, a regression net for the rules' own interface, and runs natively (tests/host.txt). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
#include "state.h"
#include "c2rules.h"
/* covers: combat_monster_slays combat_monster_strike combat_monster_afflict combat_ward_damage combat_ward_spent combat_monster_take_damage combat_monster_remove party_attack_resolve party_attack_recovery */

extern struct party_member g_party[4];
extern unsigned char g_monsters[2200];
extern P32S(monster_type) g_monster_types;
extern int g_party_x, g_party_y, g_party_facing, g_level, g_pending_story_event;
extern unsigned char g_item_charges[14];
T_STATEDEF4 unsigned char g_monster_target_by_dir[10];   /* lane 5.L: inside g_combat_tables in the product (B1104); the fixture's values set in main */
T_STATEDEF4 signed char g_str_dmg_adj[51];   /* lane 4.A1d: inside g_combat_tables in the product (the label one byte ahead of cmbt->str_dmg_adj) */
/* the objects the rules index by member or panel are defined here with their full sizes (as data stubs each would be a
   single element followed by an unrelated stub) */
T_STATEDEF4 unsigned char g_portrait_dirty[4], g_spellpanel_open[2];
T_STATEDEF4 int g_spellpanel_member[2];

/* ---- fakes: every one logs */
static char flog[1200], ftmp[200];
static void lg(void) { if (strlen(flog) + strlen(ftmp) < sizeof flog - 2) strcat(flog, ftmp); }
static int dq[16], dqn = 1, dqi, rq[8], rqi, save_q, untarget_mask, roll_ret, npc_vlad, ring_ret, hostile, company, quest_bits, respawn_ret, pick_ret, class_has, mroll_ret;
int dice_roll(int n, int s, int a, int b) { int r = dq[dqi++ % dqn]; sprintf(ftmp, " d(%d,%d,%d,%d)=%d", n, s, a, b, r); lg(); return r; }
void rng_seed(unsigned v) { sprintf(ftmp, " seed(%u)", v); lg(); }
int rng_next(void) { int r = rq[rqi++ & 7]; sprintf(ftmp, " rng=%d", r); lg(); return r; }
unsigned clock_ticks(void) { sprintf(ftmp, " ticks"); lg(); return 4321; }
int clock_game_ticks(void) { sprintf(ftmp, " clock"); lg(); return 9000; }
int combat_saving_throw(int m) { int r = (save_q >> (m * 4 + (dqi & 3))) & 1; sprintf(ftmp, " save(%d)=%d", m, r); lg(); dqi++; return r; }
int combat_member_untargetable(int m, struct monster_type *t) { int r = (untarget_mask >> m) & 1; sprintf(ftmp, " untgt(%d)=%d", m, r); (void)t; lg(); return r; }
int combat_monster_hit_roll(int m, struct monster_type *t, struct monster *mo) { sprintf(ftmp, " mroll(%d)=%d", m, mroll_ret); (void)t; (void)mo; lg(); return mroll_ret; }   /* 4.V6: the roll rule; was combat_monster_attack_roll */
int party_find_npc(char *s) { sprintf(ftmp, " npc(%s)=%d", s, npc_vlad); lg(); return npc_vlad; }
int party_wears_ring(int m, int r) { sprintf(ftmp, " ring(%d,%x)=%d", m, r, ring_ret); lg(); return ring_ret; }
int member_add_strength(int m, int d) { sprintf(ftmp, " str(%d,%d)", m, d); lg(); return d; }
int mon_type_is_hostile(int t) { int r = (hostile >> (t & 31)) & 1; sprintf(ftmp, " host(%x)=%d", t, r); lg(); return r; }
int quest_flag_test(int q) { int r = (quest_bits >> (q & 31)) & 1; sprintf(ftmp, " qt(%x)=%d", q, r); lg(); return r; }
void quest_flag_set(int q) { sprintf(ftmp, " qs(%x)", q); lg(); }
int mon_type18_has_company(void) { sprintf(ftmp, " company=%d", company); lg(); return company; }
void level_open_wall_by_monster(struct monster *m) { sprintf(ftmp, " wall(%d)", (int)((unsigned char *)m - g_monsters)); lg(); }
void floor_item_drop(int a, int b, int c, int d, int e, int f, int g) { sprintf(ftmp, " drop(%x,%x,%d,%d,%d,%d,%d)", a, b, c, d, e, f, g); lg(); }
int mon_respawn_random_cell(int i) { sprintf(ftmp, " respawn(%d)=%d", i, respawn_ret); lg(); return respawn_ret; }
int combat_pick_target(unsigned m) { sprintf(ftmp, " pick(%u)=%d", m, pick_ret); lg(); return pick_ret; }
void party_break_invisibility(int m) { sprintf(ftmp, " uninvis(%d)", m); lg(); }
int combat_member_attack_roll(int m, struct monster *mo, struct monster_type *t, int item, int st) { sprintf(ftmp, " aroll(%d,%d,%d)=%d", m, item, st, roll_ret); (void)mo; (void)t; lg(); return roll_ret; }
int member_has_class(int m, int c) { int r = (class_has >> c) & 1; sprintf(ftmp, " has(%d,%d)=%d", m, c, r); lg(); return r; }
int party_class_level(int c, int m) { sprintf(ftmp, " lvl(%d,%d)=7", c, m); lg(); return 7; }
int combat_apply_resistance(int d, struct monster_type *t, int item) { sprintf(ftmp, " resist(%d,%d)", d, item); (void)t; lg(); return d > 3 ? d - 1 : 1; }

/* ---- fixture */
#define NT 0x60
static unsigned char mtypes[NT * 0x45], ittab[0x150 * 0x41];
static void party(void)
{
    int i, k;
    memset(g_party, 0, sizeof g_party);
    for (i = 0; i < 4; i++) {
        struct party_member *p = &g_party[i];
        static const unsigned short ST[] = { 0, 0, 0, 0x4000, 0x8000, 0x1000 };
        p->status = ST[t_rand_n(6)]; p->effects = (int)(t_rand_n(3) ? 0 : 0x4000) | (int)(t_rand() & 0x1230);
        p->race = (unsigned char)t_rand_n(7); p->cls[0] = (signed char)t_rand_n(6);
        p->hp = (short)(1 + t_rand_n(30)); p->absorb_extra = (int)t_rand_n(4); p->temp_hp = (int)t_rand_n(4);
        for (k = 0; k < 21; k++) p->inv[k] = (short)(t_rand_n(4) ? -1 : 0x86);
        for (k = 0; k < 26; k++) p->effect_timer[k] = 100 + k;
        p->ability[0][1] = (unsigned char)(t_rand_n(2) ? 18 : t_rand_n(19)); p->ability[6][1] = (unsigned char)t_rand_n(101);
    }
    memset(g_portrait_dirty, 0, 4);
    g_spellpanel_open[0] = (unsigned char)t_rand_n(2); g_spellpanel_open[1] = (unsigned char)t_rand_n(2); g_spellpanel_member[0] = (int)t_rand_n(2); g_spellpanel_member[1] = 2 + (int)t_rand_n(2);
    g_pending_story_event = 0;
}
static struct monster *mon(int k, int type)
{
    struct monster *m = (struct monster *)(g_monsters + k * 0x16);
    memset(m, 0, 0x16);
    m->row = g_party_y + (int)t_rand_n(0x30000) - 0x18000; m->col = g_party_x + (int)t_rand_n(0x30000) - 0x18000;
    m->type = (unsigned short)type; m->hp = (short)(t_rand_n(4) ? 1 + t_rand_n(20) : -(int)t_rand_n(3)); m->face = t_rand_n(8); m->top = t_rand_n(4); m->ai = t_rand_n(2);
    return m;
}
static void script(void) { int k; dqn = 8; dqi = 0; for (k = 0; k < 8; k++) { dq[k] = 1 + (int)t_rand_n(12); rq[k] = (int)t_rand_n(0x8000); } rqi = 0; flog[0] = 0; }
static unsigned long state(void)
{
    unsigned long c = t_crc(t_crc(0, g_party, sizeof g_party), g_monsters, sizeof g_monsters);
    c = t_crc(t_crc(c, g_portrait_dirty, 4), g_spellpanel_open, 2);
    return t_crc(t_crc_long(c, g_pending_story_event), g_item_charges, sizeof g_item_charges);
}

int main(void)
{
    int n, k, r; unsigned long cc;
    static const int MT[] = { 0xf, 8, 8, 0x11, 3, 4, 0x20 }, DT[] = { 0xf, 8, 8, 9, 0x18, 0x18, 0x21, 0x12, 0x50, 5 }, WP[] = { -1, 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x4a, 0x30, 0x50 };
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)   /* lane 4.A1d: the charge table is a member of g_combat_tables in the product, with its
       content; a zero data stub in the reference's and the phase 3 build's run of this test - the same start here */
    { extern unsigned char g_item_charges[]; memset(g_item_charges, 0, 14); }
#endif
    { static const unsigned char by_dir[10] = { 0, 1, 5, 1, 0, 1, 5, 0, 0, 0 }; memcpy(g_monster_target_by_dir, by_dir, 10); }   /* lane 5.L: was the definition's initialiser */
    t_stub_counting = 1;
    t_seed(4002);
    for (k = 0; k < (int)sizeof mtypes; k++) mtypes[k] = (unsigned char)t_rand();
    for (k = 0; k < (int)sizeof ittab; k++) ittab[k] = (unsigned char)t_rand();
    for (k = 0; k < 0x150; k++) ittab[k * 0x41 + 0x31] = (unsigned char)t_rand_n(14);
    P32_SET(g_monster_types, (struct monster_type *)mtypes); P32_SET(g_item_types, (struct item_type *)ittab);
    for (k = 0; k < 51; k++) g_str_dmg_adj[k] = (signed char)(k % 5 - 1);
    memset(&g_level_header, 0, sizeof g_level_header); g_level_header.width = 30; g_level_header.height = 30;
    g_party_x = 0x100000; g_party_y = 0x100000;

    /* the gaze of type 0xf */
    for (n = 0, cc = 0; n < 200; n++) {
        int dmg = -1; party(); script(); save_q = (int)t_rand();
        r = combat_monster_slays((int)t_rand_n(4), &dmg);
        cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, r), dmg), state()), flog, strlen(flog));
        if (n < 6) t_line("slay.%d r=%d dmg=%d%s", n, r, dmg, flog);
    }
    t_line("slay.crc=%08lx", cc);

    /* a monster attacks: the strike, the afflictions, the ward */
    for (n = 0, cc = 0; n < 900; n++) {
        struct monster_blow b; struct monster *m; struct monster_type *t; int type = MT[t_rand_n(7)];
        party(); m = mon(3, type); t = (struct monster_type *)(mtypes + type * 0x45);
        *(int *)((char *)t + 0x39) = (int)(t_rand() & 0x21); t->flags = (int)(t_rand() & 0x36);
        g_level_header.sky_set = (unsigned char)(t_rand_n(2) ? 0xff : 0); g_party_facing = 45 * (int)t_rand_n(8);
        untarget_mask = (int)t_rand_n(16); mroll_ret = (int)t_rand_n(2); npc_vlad = t_rand_n(5) ? -1 : (int)t_rand_n(4); ring_ret = (int)t_rand_n(2); save_q = (int)t_rand();
        script(); memset(&b, 0x5a, sizeof b);
        r = combat_monster_strike(m, t, &b);
        if (r == MSTRIKE_HIT) {
            combat_monster_afflict(m, t, &b);
            if (b.retaliate) { b.damage += 100 * combat_ward_damage(); combat_ward_spent(b.target); }
        }
        cc = t_crc(t_crc(t_crc_long(t_crc_long(cc, r), state()), &b, sizeof b), flog, strlen(flog));
        if (n < 12 || n % 61 == 0)
            t_line("strike.%d type=%x r=%d tgt=%d ang=%d vlad=%d dmg=%d ret=%d drain=%d wound=%d state=%08lx%s", n, type, r, b.target, b.angle, b.vladislav, b.damage, b.retaliate, b.drain, b.wound, state(), flog);
    }
    t_line("strike.crc=%08lx", cc);

    /* damage to a monster, its death and removal */
    for (n = 0, cc = 0; n < 600; n++) {
        struct monster *m; struct monster_type *t; int type = DT[t_rand_n(10)];
        party(); m = mon(2, type); t = (struct monster_type *)(mtypes + t_rand_n(NT) * 0x45); t->flee = (unsigned char)t_rand_n(2);
        for (k = 0; k < 3; k++) g_level_header.respawn_types[k] = (unsigned char)(t_rand_n(3) ? t_rand_n(0x60) : type);
        g_level = t_rand_n(2) ? 0x19 : 3; quest_bits = (int)t_rand(); hostile = (int)t_rand(); company = (int)t_rand_n(2); respawn_ret = (int)t_rand_n(2);
        script();
        { int b = (int)t_rand_n(2), d = (int)t_rand_n(25); /* lane 5.E: drawn in the order the original compiler evaluates the arguments (right to left) */ r = combat_monster_take_damage(m, t, d, b); }
        if (r == MDMG_DEAD || r == MDMG_TYPE8_DEAD) combat_monster_remove(m, 2);
        cc = t_crc(t_crc_long(t_crc_long(cc, r), state()), flog, strlen(flog));
        if (n < 10 || n % 47 == 0) t_line("mdmg.%d type=%x r=%d hp=%d state=%08lx%s", n, type, r, m->hp, state(), flog);
    }
    t_line("mdmg.crc=%08lx", cc);

    /* a member attacks */
    for (n = 0, cc = 0; n < 900; n++) {
        struct member_blow b; int member = (int)t_rand_n(4), hand = (int)t_rand_n(2), wpn = WP[t_rand_n(13)], tgt;
        party(); for (k = 0; k < 6; k++) (void)mon(k, t_rand_n(3) ? (int)t_rand_n(NT) : (t_rand_n(2) ? 0x17 : 0x1f));
        if (t_rand_n(5) == 0) wpn = (int)t_rand_n(0x150);
        tgt = t_rand_n(2) ? -1 : (int)t_rand_n(6); pick_ret = t_rand_n(4) ? (int)t_rand_n(6) : -1;
        g_level_header.sky_set = (unsigned char)(t_rand_n(3) ? 0 : 0xff); roll_ret = (int)t_rand_n(2); class_has = (int)t_rand();
        for (k = 0; k < 14; k++) g_item_charges[k] = (unsigned char)t_rand_n(3);
        if (t_rand_n(3) == 0) g_party[member].effects |= 0x01000010;
        script(); memset(&b, 0x5a, sizeof b);
        party_attack_resolve(member, (unsigned)wpn, tgt, &b);
        r = party_attack_recovery(member, hand, (unsigned)wpn, &b);
        cc = t_crc(t_crc(t_crc_long(t_crc_long(cc, r), state()), &b, sizeof b), flog, strlen(flog));
        if (n < 12 || n % 53 == 0) t_line("pattack.%d m=%d h=%d wpn=%d tgt=%d mon=%d hit=%d dmg=%d sfx=%d rec=%d state=%08lx%s", n, member, hand, wpn, tgt, b.monster, b.hit, b.damage, b.sfx, r, state(), flog);
    }
    t_line("pattack.crc=%08lx", cc);

    /* a monster attacks a member whose Stoneskin takes the blow (MHIT_STONESKIN; lane 4.V6, after the families above) */
    for (n = 0, cc = 0; n < 120; n++) {
        struct monster_blow b; struct monster *m; struct monster_type *t; int type = MT[1 + t_rand_n(6)];
        party(); m = mon(3, type); t = (struct monster_type *)(mtypes + type * 0x45);
        g_level_header.sky_set = (unsigned char)(t_rand_n(2) ? 0xff : 0); g_party_facing = 45 * (int)t_rand_n(8);
        untarget_mask = (int)t_rand_n(16); mroll_ret = MHIT_STONESKIN; npc_vlad = t_rand_n(5) ? -1 : (int)t_rand_n(4); save_q = (int)t_rand();
        script(); memset(&b, 0x5a, sizeof b);
        r = combat_monster_strike(m, t, &b);
        cc = t_crc(t_crc(t_crc_long(t_crc_long(cc, r), state()), &b, sizeof b), flog, strlen(flog));
        if (n < 8) t_line("stoneskin.%d type=%x r=%d tgt=%d vlad=%d state=%08lx%s", n, type, r, b.target, b.vladislav, state(), flog);
    }
    t_line("stoneskin.crc=%08lx", cc);
    t_stub_report();
    return t_done();
}
