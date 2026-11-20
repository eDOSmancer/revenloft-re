/* Class 3 unit test (call-log fakes), CODE.2 (docs/REFACTOR.md, section 5.5): resting in module m13a78 from the unmodified object
   build/CODE.2/cc/M13A78.OBJ.  Callees of other modules are the fakes of tests/unit/t_fk13a78.c (log of the calls); the keyboard
   (ESC ends the rest), the mouse (the confirmation dialogue), the cure spell, the damage and the placement test are scripted
   by hooks of this driver; the party, the monsters, the clocks and the level header (other modules) are data stubs set by
   field.  The module's own callees (rest_blocked, rest_count_unlearned, spell_caster_slot and the confirmation dialogue) are
   real.  The hit points of the party change through the hooks only.
   rest_cast_cure  cure spell from a slot until the member is healed or the charges are used up, the reported charge
   rest_wandering_monster  a monster of one of the three wandering types, out of sight and more than 10 cells away, moved next
                  to the party: the four candidate cells in turn (the placement fake answers from a bit mask)
   rest_party  blocked place; nothing to do; healing by time; poison and disease with both answers; healing by spells; priests
               and mages learning on the way (messages), the spell panels refreshed, the final message in hours and minutes
   Per case "nothing else changed" is a CRC of the data and bss of the module and of all data stubs, without the objects the
   function may write.  The stack garbage read as `heal` by rest_party when no caster was found (see the report) is pinned by
   filling the stack below the call with a pattern first. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "records.h"
#include "codes.h"
#include "t.h"
/* covers: rest_cast_cure rest_wandering_monster rest_party */
extern struct party_member g_party[4];
extern void rest_party(void); extern int rest_cast_cure(int a, int b, int c, int d, int *e, int *f, int g), rest_wandering_monster(void);
extern int g_draw_page, g_palette_set, g_time_of_day, g_game_clock, g_level, g_party_x, g_party_y, g_rest_enclosed, g_spellpanel_member, g_spellpanel_member_1; extern char *g_res_base_hud;
extern unsigned char g_portrait_dirty, g_spellpanel_open, g_spellpanel_open_1, g_monsters[], g_level_map[];
extern unsigned char g_mouse_col[2], g_mouse[2], g_mouse_buttons[2]; extern char g_text_buf[177];
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int), (*fk_fn_pf_key_peek)(int, int, int, int, int, int), (*fk_fn_spell_apply_cure)(int, int, int, int, int, int),
           (*fk_fn_combat_damage_member)(int, int, int, int, int, int), (*fk_fn_move_can_stand_at)(int, int, int, int, int, int), (*fk_fn_member_has_class)(int, int, int, int, int, int),
           (*fk_fn_clock_set)(int, int, int, int, int, int);
extern void fk_L(const char *fmt, ...);

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{ return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n); }

typedef struct { int r, row, col; } ms_t;
static ms_t script[16]; static int nscript, pos; static int nkeys, kcalls;
static int h_poll(int a, int b, int c, int d, int e, int f) { ms_t *m; if (pos >= nscript) return 0; m = &script[pos++]; *(short *)g_mouse = (short)m->row; *(short *)g_mouse_col = (short)m->col; return m->r; }
static void ms(int r, int row, int col) { script[nscript].r = r; script[nscript].row = row; script[nscript++].col = col; }
static int h_key(int a, int b, int c, int d, int e, int f) { kcalls++; return kcalls > nkeys ? 0x1b : 0; }     /* nkeys idle polls, then ESC for good */
static int curebonus;
static int h_cure(int spell, int k, int caster, int d, int e, int f) { g_party[k].hp = (short)(g_party[k].hp + curebonus); if (g_party[k].hp > g_party[k].hp_max) g_party[k].hp = g_party[k].hp_max; return 0; }
static int h_dmg(int k, int dmg, int c, int d, int e, int f) { g_party[k].hp = (short)(g_party[k].hp - dmg); if (g_party[k].hp < 1) g_party[k].hp = 1; return 0; }
static unsigned stand_mask; static int stand_calls;
static int h_stand(int y, int x, int who, int d, int e, int f) { int r = (int)((stand_mask >> stand_calls) & 1); stand_calls++; fk_L("[stand %d]", r); return r; }
static int warrior_k = -1;
static int h_class(int k, int cls, int c, int d, int e, int f) { return k == warrior_k && cls == 1; }
static void rep(const char *tag)
{
    if (fk_len < 600) t_line("%s calls=%d log:%s", tag, fk_calls, fk_lg);
    else t_line("%s calls=%d crc=%08lx head:%.240s", tag, fk_calls, fk_crc, fk_lg);
}
static void poison(int v) { volatile int a[600]; int i; for (i = 0; i < 600; i++) a[i] = v; }
static void hps(char *s) { int k; s[0] = 0; for (k = 0; k < 4; k++) sprintf(s + strlen(s), " %d/%d", g_party[k].hp, g_party[k].hp_max); }
static void healthy_party(void)
{
    int k; memset(g_party, 0, sizeof g_party);
    for (k = 0; k < 4; k++) { g_party[k].cls[0] = g_party[k].cls[1] = g_party[k].cls[2] = -1; g_party[k].hp = g_party[k].hp_max = (short)(20 + k); g_party[k].level[0] = 4; g_party[k].name[0] = (char)('A' + k); g_party[k].name[1] = 0; }
    g_level = 0xb; g_party_x = 5 << 16; g_party_y = 8 << 16; g_level_header.sky_set = 0xff; g_game_clock = 1000; g_time_of_day = 0x20000 + 100; g_draw_page = 0; g_rest_enclosed = 7;
    g_spellpanel_open = 0; g_spellpanel_open_1 = 0;
}

int main(void)
{
    int bad = 0, i, k, r, e1, e2; unsigned long before, after; t_span ex[12]; char s[160], t2[100];
    t_check("region m13a78.data known", t_region("m13a78.data", &dlo, &dhi), 1);
    t_check("region m13a78.bss known", t_region("m13a78.bss", &blo, &bhi), 1);
    t_stub_counting = 1; g_res_base_hud = (char *)1000; g_palette_set = 3;
    fk_fn_mouse_poll_buttons = h_poll; fk_fn_pf_key_peek = h_key; fk_fn_spell_apply_cure = h_cure; fk_fn_combat_damage_member = h_dmg; fk_fn_move_can_stand_at = h_stand; fk_fn_member_has_class = h_class;
    ex[0].p = &g_draw_page; ex[0].n = 4; ex[1].p = g_party; ex[1].n = sizeof g_party; ex[2].p = &g_time_of_day; ex[2].n = 4; ex[3].p = &g_game_clock; ex[3].n = 4; ex[4].p = &g_portrait_dirty; ex[4].n = 4;
    ex[5].p = g_text_buf; ex[5].n = 177; ex[6].p = &g_rest_enclosed; ex[6].n = 4; ex[7].p = &g_spellpanel_open; ex[7].n = 1; ex[8].p = &g_spellpanel_open_1; ex[8].n = 1;
    ex[9].p = g_mouse; ex[9].n = 2; ex[10].p = g_mouse_col; ex[10].n = 2; ex[11].p = g_monsters; ex[11].n = 0;

    /* ---- rest_cast_cure: the slot, the member, the target hit points, the report flags */
    for (k = 0; k < 8; k++) {
        int e = (k & 1) ? 5 : 0, f = 3, a = k % 3, row = k % 2 ? 3 : 0, idx = k % 2 ? 0 : 1; unsigned char *cell;
        healthy_party(); g_party[1].hp = 5; g_party[2].hp = 10; g_party[3].status = MEMBER_DEAD; g_party[3].hp = 1; g_party[0].status = (unsigned short)(k == 7 ? MEMBER_GONE : 0);
        curebonus = k < 4 ? 4 : 30;
        cell = (unsigned char *)&g_party[a].priest_spell[row][idx]; *cell = (unsigned char)(k == 5 ? 0x0f : k == 6 ? 0x30 : 0x35);
        e1 = e; e2 = f; fk_reset(); before = snap(ex, 12); r = rest_cast_cure(a, row, idx, k == 4 ? 0x57 : 0x51, &e1, &e2, 100 + k); after = snap(ex, 12);
        if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        hps(t2); sprintf(s, "cure.%d", k); rep(s); t_line("  returned %d e=%d f=%d cell=%02x hp%s", r, e1, e2, *cell, t2);
    }
    /* ---- rest_wandering_monster */
    for (k = 0; k < 20; k++) {
        unsigned char *m; healthy_party(); memset(g_monsters, 0, 4 * 0x16); memset(g_level_map, 0, 64);
        g_level_header.respawn_types[0] = 3; g_level_header.respawn_types[1] = 4; g_level_header.respawn_types[2] = 5; g_level_header.n_monsters = 4;
        for (i = 0; i < 4; i++) {
            m = g_monsters + i * 0x16; *(int *)(m + 4) = (30 + i) << 16 | 0x1111; *(int *)m = (30 + (k & 1 ? i : 0)) << 16 | 0x2222;
            *(unsigned short *)(m + 12) = (unsigned short)i; *(unsigned short *)(m + 14) = (unsigned short)(3 + (i + k) % 4);
        }
        if (k & 2) g_monsters[11] |= 2;                         /* the first one dead */
        if (k & 4) g_level_map[1] = 0x40;                       /* the second one in sight */
        if (k & 8) *(int *)(g_monsters + 0x16 * 2) = 8 << 16;   /* the third one within 10 rows */
        if (k == 16) for (i = 0; i < 4; i++) *(unsigned short *)(g_monsters + i * 0x16 + 14) = 9;
        if (k == 17) memset(g_level_map, 0x40, 8);
        if (k == 18) for (i = 0; i < 4; i++) *(int *)(g_monsters + i * 0x16 + 4) = 6 << 16;
        if (k == 19) for (i = 0; i < 4; i++) g_monsters[i * 0x16 + 11] |= 2;
        stand_mask = (unsigned)(k * 7 + 1); stand_calls = 0; ex[11].n = 4 * 0x16;
        fk_reset(); before = snap(ex, 12); r = rest_wandering_monster(); after = snap(ex, 12); ex[11].n = 0;
        { unsigned long c = 0; c = t_crc(0, g_monsters, 4 * 0x16); sprintf(s, "wander.%d", k); rep(s); t_line("  returned %d stand calls %d monsters crc=%08lx st=%d,%d,%d,%d", r, stand_calls, c, (g_monsters[11] >> 4) & 3, (g_monsters[0x16 + 11] >> 4) & 3, (g_monsters[0x2c + 11] >> 4) & 3, (g_monsters[0x42 + 11] >> 4) & 3); }
        if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
    }
    /* ---- rest_party */
    for (k = 0; k < 12; k++) {
        healthy_party(); stand_mask = 0; stand_calls = 0; curebonus = 6; nkeys = 3; kcalls = 0; nscript = 0; pos = 0; srand(77 + k); g_level_header.n_monsters = 0; memset(g_level_map, 0, 64);
        g_portrait_dirty = 0; warrior_k = k == 11 ? 3 : -1;
        switch (k) {
        case 0: g_level = 0x1d; g_party_x = 0x50 << 16; break;                                       /* blocked: message only */
        case 1: break;                                                                              /* nothing to do */
        case 2: g_party[0].hp = 5; g_party[1].hp = 3; nkeys = 150; break;                           /* hurt, no casters: heals by time (1440 minutes) */
        case 3: g_party[1].status = MEMBER_POISONED; g_party[1].hp = 3; g_party[0].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;     /* poison, continue */
        case 4: g_party[1].status = MEMBER_POISONED; g_party[1].hp = 3; g_party[0].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0x70); break;     /* poison, stop */
        case 5: g_party[2].status = MEMBER_DISEASED; g_party[2].hp = 2; g_party[3].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;     /* disease, continue */
        case 6: g_party[2].status = MEMBER_DISEASED; g_party[2].hp = 2; g_party[3].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0x70); break;     /* disease, stop */
        case 7: case 8: case 9: case 10: case 11:                                                   /* priests heal; mages / priests learn */
            g_party[0].cls[0] = 3; g_party[0].caster = CASTER_PRIEST; g_party[0].level[0] = 3; g_party[0].priest_spell[0][1].memorised = 3; g_party[0].priest_spell[0][1].left = 3;
            g_party[1].hp = 6; g_party[3].hp = 8; nkeys = 3; ms(0, 0, 0); ms(1, 0xd0, k == 8 ? 0x70 : 0xb0);
            if (k >= 9) { g_party[1].cls[0] = 4; g_party[1].caster = CASTER_MAGE; g_party[1].mage_spell[1][2].memorised = 2; g_party[1].mage_spell[1][2].left = 0; g_party[1].mage_spell[0][0].memorised = 1; g_party[1].mage_spell[0][0].left = 0;
                          g_party[0].priest_spell[2][3].memorised = 1; g_party[0].priest_spell[2][3].left = 0; g_party[0].priest_spell[0][4].memorised = 2; g_party[0].priest_spell[0][4].left = 1; nkeys = 60; g_spellpanel_open = 1; g_spellpanel_member = 1; g_spellpanel_open_1 = (unsigned char)(k == 11); g_spellpanel_member_1 = 0; }
            if (k == 10) { g_party[2].cls[0] = CLASS_PALADIN; g_party[2].status = MEMBER_PARALYSED; g_party[3].status = MEMBER_DEAD; }
            break;
        }
        fk_reset(); before = snap(ex, 12);
        poison(k % 2 ? -1 : 0);              /* behind snap(): its frames would leave their own values in the slot (step 3.10) */
        rest_party(); after = snap(ex, 12); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        hps(t2); sprintf(s, "rest.%d", k); rep(s);
        t_line("  clock=%d tod=%x keys=%d script used %d of %d text=[%s] hp%s status %x %x %x %x spellopen=%d,%d party crc=%08lx", g_game_clock, g_time_of_day, kcalls, pos, nscript, g_text_buf, t2,
               g_party[0].status, g_party[1].status, g_party[2].status, g_party[3].status, g_spellpanel_open, g_spellpanel_open_1, t_crc(0, g_party, sizeof g_party));
    }
    t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
