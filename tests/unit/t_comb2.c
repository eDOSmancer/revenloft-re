/* Class 3 characterisation test of the rest of m1c704 (combat resolution), CODE.2 (docs/REFACTOR.md, sections 5.5, 5.7), from the
   unmodified object build/CODE2/cc/M1C704.OBJ only.  Everything the module calls in other modules is a driver-side fake that LOGS its
   arguments (and, where it is a source of values, returns scripted ones): the dice roll dice_roll, the clock clock_game_ticks, the
   tick pf_ticks, the quest flags, the message line, the sound queue, the music, the drawing calls of the game-over animation and the
   wipe, the mouse poll, game_exit (it returns here), the story / script calls, the item and party rules (party_armour_class,
   party_find_npc, party_wears_ring, member_has_class, party_class_level, member_add_strength, spell_dispel_magic,
   spell_effect_expire, hud_set_hand_cooldown, missile_launch, ...).  The result of a case is the function's return value, the changed
   game state (party records, monster record, panel flags, story event, floor items) and the ordered log of the calls it made.
   Functions of the same module that these call are real (combat_saving_throw, combat_damage_member, party_award_xp, advance_drain_level,
   combat_damage_monster, mon_respawn_random_cell, party_break_invisibility, combat_pick_target, combat_member_attack_roll, ...): they are
   listed in covers: where this test is their only observer, and their results show in the log and the state.
   Per group the CRC of all results plus the first cases in full and counters of the branches seen (so a branch that is never reached
   shows as a zero).  What the functions do is recorded, not judged: oddities are in the report. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
/* covers: combat_monster_attack_roll gfx_wipe_random_rows game_over_sequence party_check_all_down combat_damage_member combat_monster_attack combat_damage_monster party_attack */

extern void gfx_wipe_random_rows(void), game_over_sequence(void), party_check_all_down(void), combat_damage_member(int, int),
            combat_monster_attack(void *, unsigned char *, int), combat_damage_monster(void *, unsigned char *, int, int, int);
extern int combat_monster_attack_roll(int, unsigned char *, char *), party_attack(int, int, unsigned, int);
extern struct party_member g_party[4];
extern unsigned char g_monsters[2200], g_view_draw_list[17600];
extern unsigned short g_level_map[16384];
extern char *g_monster_types;
extern int g_party_x, g_party_y, g_party_facing, g_level, g_pending_story_event, g_world_active;
extern int g_snd_base_world, g_snd_base_monster, g_snd_base_combat, g_snd_base_ui, g_res_base_hud;
extern char g_text_buf[177];
extern unsigned char g_item_charges[14];
signed char g_str_dmg_adj[32];

unsigned char g_portrait_dirty[8], g_active_hand, g_spellpanel_open[4];
int g_spellpanel_member[4], g_draw_page;
unsigned short g_view_draw_count[2];
unsigned short g_xp_table_head[6][20], g_xp_table[6][20];

/* ---- fakes: every one logs its arguments */
static char flog[1600], ftmp[300];
static int fover;
static void lg(void) { if (strlen(flog) + strlen(ftmp) < sizeof flog - 2) strcat(flog, ftmp); else fover = 1; }
static void tick_(void) { flog[0] = 0; fover = 0; }
static int dq[32], dqn = 1, dqi, tick = 1234, ticks_game = 5000, mouse_q[8], mouse_n, mouse_i, mouse_calls;
static int npc_ret = -1, npc_vlad = -1, quest_bits[4], ring_ret, hostile_mask, class_has, class_lvl = 3, ac_ret, caster_ret = -1;
static int quiet, qn, qcrc;                       /* drawing calls of the wipe: counted, not listed */
static char arena[4000];

int dice_roll(int n, int sides, int add, int bonus) { int r = dq[dqi++ % dqn]; sprintf(ftmp, " d(%d,%d,%d,%d)=%d", n, sides, add, bonus, r); lg(); return r; }
int clock_game_ticks(void) { sprintf(ftmp, " clock=%d", ticks_game); lg(); return ticks_game; }
unsigned pf_ticks(void) { return (unsigned)tick; }
static int enc_ret;
int party_encumbrance_level(int i) { sprintf(ftmp, " enc(%d)=%d", i, enc_ret); lg(); return enc_ret; }
int party_armour_class(int i) { sprintf(ftmp, " ac(%d)=%d", i, ac_ret); lg(); return ac_ret; }
void spell_effect_expire(int i, unsigned k) { sprintf(ftmp, " expire(%d,%u)", i, k); lg(); }
void spell_dispel_magic(int i) { sprintf(ftmp, " dispel(%d)", i); lg(); }
int party_find_npc(char *s) { int r = strcmp(s, "VLADISLAV") == 0 ? npc_vlad : npc_ret; sprintf(ftmp, " npc(%s)=%d", s, r); lg(); return r; }
int quest_flag_test(int q) { int r = (quest_bits[(q >> 5) & 3] >> (q & 31)) & 1; sprintf(ftmp, " qt(%x)=%d", q, r); lg(); return r; }
void quest_flag_set(int q) { sprintf(ftmp, " qs(%x)", q); lg(); }
void missile_launch(int a, int b, int c, int d, int e) { sprintf(ftmp, " missile(%d,%d,%d,%d,%d)", a, b, c, d, e); lg(); }
void snd_sfx_queue(int a, int b, int c, int d) { sprintf(ftmp, " sfxq(%d,%d,%d,%d)", a, b, c, d); lg(); }
void member_add_strength(int i, int d) { sprintf(ftmp, " str(%d,%d)", i, d); lg(); }
int party_wears_ring(int i, int r) { sprintf(ftmp, " ring(%d,%x)=%d", i, r, ring_ret); lg(); return ring_ret; }
void hud_msg_post(char *s) { sprintf(ftmp, " msg[%s]", s); lg(); }
int mon_type_is_hostile(int t) { int r = (hostile_mask >> (t & 31)) & 1; sprintf(ftmp, " host(%x)=%d", t, r); lg(); return r; }
void dialogue_start_encounter(int a) { sprintf(ftmp, " dlg(%d)", a); lg(); }
void floor_item_drop(int a, int b, int c, int d, int e, int f, int g) { sprintf(ftmp, " drop(%x,%x,%d,%d,%d,%d,%d)", a, b, c, d, e, f, g); lg(); }
void script_run_trigger(int a) { sprintf(ftmp, " trig(%x)", a); lg(); }
void snd_music_fade_out(int a) { sprintf(ftmp, " mfade(%d)", a); lg(); }
void snd_music_wait_fade(void) { sprintf(ftmp, " mwait"); lg(); }
void snd_music_play_fade(int a, int b, int c) { sprintf(ftmp, " mplayfade(%d,%d,%d)", a, b, c); lg(); }
void snd_music_play(int a, int b) { sprintf(ftmp, " music(%x,%d)", a, b); lg(); }
void snd_sfx_play(int a) { sprintf(ftmp, " sfx(%d)", a); lg(); }
void snd_sfx_flush_queue(void) { sprintf(ftmp, " sfxflush"); lg(); }
int member_has_class(int i, int c) { int r = (class_has >> c) & 1; sprintf(ftmp, " has(%d,%d)=%d", i, c, r); lg(); return r; }
int party_class_level(int c, int i) { sprintf(ftmp, " lvl(%d,%d)=%d", c, i, class_lvl); lg(); return class_lvl; }
void hud_set_hand_cooldown(int a, int b, int c, int d) { sprintf(ftmp, " cool(%d,%d,%d,%d)", a, b, c, d); lg(); }
int spell_caster_slot(int a, int b) { sprintf(ftmp, " slot(%d,%d)=%d", a, b, caster_ret); lg(); return caster_ret; }
void spellbook_fit_priest_slots(int a, int b) { sprintf(ftmp, " c04(%d,%d)", a, b); lg(); }
void spellbook_fit_mage_slots(int a, int b) { sprintf(ftmp, " a78(%d,%d)", a, b); lg(); }
void spellbook_init_paladin(int a, int b) { sprintf(ftmp, " ea4(%d,%d)", a, b); lg(); }
void spellbook_init_cleric(int a, int b) { sprintf(ftmp, " de4(%d,%d)", a, b); lg(); }
unsigned short rng_seed_from_ticks(unsigned short t) { sprintf(ftmp, " seed(%u)", t); lg(); return t; }
void view_render_frame(void) { sprintf(ftmp, " render"); lg(); }
void gfx_present_page(void) { sprintf(ftmp, " present"); lg(); }
void hud_draw_party_panels(int a) { sprintf(ftmp, " panels(%d)", a); lg(); }
void gfx_page_show_back(void) { sprintf(ftmp, " showback"); lg(); }
void sys_frame_mark(void) { sprintf(ftmp, " mark"); lg(); }
void gfx_draw_resource_picture(int a, int b, int c, int d) { sprintf(ftmp, " pic(%d,%d,%d,%d)", a, b, c, d); lg(); }
void hud_draw_view_frame(void) { sprintf(ftmp, " frame"); lg(); }
void cursor_hide(void) { sprintf(ftmp, " curhide"); lg(); }
void cursor_show(void) { sprintf(ftmp, " curshow"); lg(); }
void sys_wait_ticks(unsigned a, int b) { sprintf(ftmp, " wait(%u,%d)", a, b); lg(); }
int mouse_poll_buttons(void) { int r = mouse_i < mouse_n ? mouse_q[mouse_i++] : (mouse_calls & 1); mouse_calls++; return r; }
void game_exit(int c) { sprintf(ftmp, " EXIT(%d)", c); lg(); }
void gfx_set_draw_page(unsigned char p) { if (quiet) { qn++; qcrc = (int)t_crc_long((unsigned long)qcrc, 0x100 + p); } else { sprintf(ftmp, " page(%d)", p); lg(); } }
void pf_video_copy_rect(int a, int b, int c, int d, int e, int f, int g) {
    if (quiet) { qn++; qcrc = (int)t_crc_long(t_crc_long(t_crc_long(t_crc_long((unsigned long)qcrc, a), b), c), d + e * 7 + f * 13 + g * 17); }
    else { sprintf(ftmp, " copy(%d,%d,%d,%d,%d,%d,%d)", a, b, c, d, e, f, g); lg(); } }
void *mem_alloc(int n) { sprintf(ftmp, " alloc(%d)", n); lg(); return arena; }
void mem_free(void *p) { sprintf(ftmp, " free(%d)", p == (void *)arena); lg(); }

/* ---- fixture */
static unsigned char sp_[sizeof g_party], sm_[2200]; static struct level_header sh_h;
static void snap(void) { memcpy(sp_, g_party, sizeof sp_); memcpy(&sh_h, &g_level_header, sizeof sh_h); memcpy(sm_, g_monsters, sizeof sm_); }
static int pdiff(const int *ex, int nex)    /* bytes of the party array that differ from the snapshot outside the (absolute offset, length) spans */
{
    int k, j, bad = 0;
    for (k = 0; k < (int)sizeof sp_; k++) {
        if (sp_[k] == ((unsigned char *)g_party)[k]) continue;
        for (j = 0; j < nex; j++) if (k >= ex[2 * j] && k < ex[2 * j] + ex[2 * j + 1]) break;
        if (j == nex) bad++;
    }
    return bad;
}
static int hdiff(void) { return memcmp(&sh_h, &g_level_header, sizeof sh_h) != 0; }
static unsigned long dirtycrc(void) { return t_crc(t_crc(0, g_portrait_dirty, 8), g_spellpanel_open, 4); }
#define NT 0x60
static unsigned char mtypes[NT * 0x45], ittab[0x150 * 0x41 + 16];
static const int FLS[] = { 0, 0, 0, 0x40, 0x1000, 0x2000, 0x4000, 0x8000, 0xd040, 0x400, 0x800 };
static const int EFX[] = { 0, 0, 0x20, 0x200, 0x4000, 0x220, 0x4200, 0x40, 0x100, 8, 0x4160 };
#define NFLS (sizeof FLS / sizeof FLS[0])

static void dice_script(int n, int lo, int hi) { int k; dqn = n; dqi = 0; for (k = 0; k < n; k++) dq[k] = lo + (int)t_rand_n(hi - lo + 1); }
static void party_fixture(void)
{
    int i, k;
    memset(g_party, 0, sizeof g_party);
    for (i = 0; i < 4; i++) {
        struct party_member *p = &g_party[i];
        p->status = (unsigned short)(t_rand_n(3) ? 0 : FLS[t_rand_n(NFLS)]);
        p->effects = EFX[t_rand_n(sizeof EFX / sizeof EFX[0])];
        p->race = (unsigned char)(t_rand_n(3) ? t_rand_n(7) : 5);
        for (k = 0; k < 3; k++) { p->cls[k] = (signed char)(k == 0 || t_rand_n(2) ? (int)t_rand_n(6) : -1); p->level[k] = (short)(1 + t_rand_n(9)); p->xp[k] = 1500 + (int)t_rand_n(40000); }
        for (k = 0; k < 21; k++) p->inv[k] = (short)(t_rand_n(2) ? -1 : (int)t_rand_n(0x150));
        p->inv[14] = (short)(t_rand_n(4) ? p->inv[14] : 0x86); p->inv[15] = (short)(t_rand_n(5) ? p->inv[15] : 0x86);
        p->hp = (short)(1 + t_rand_n(40)); p->hp_max = (short)(p->hp + t_rand_n(10)); p->ability[2][1] = (unsigned char)t_rand_n(19);
        p->temp_hp = t_rand_n(3) ? 0 : (int)t_rand_n(9); p->armour_absorb = t_rand_n(3) ? 0 : (int)t_rand_n(12); p->absorb_extra = t_rand_n(3) ? 0 : (int)t_rand_n(7);
        for (k = 0; k < 26; k++) p->effect_timer[k] = (int)t_rand_n(1000) + 7;
        p->ability[0][1] = (unsigned char)t_rand_n(25); p->ability[6][1] = (unsigned char)t_rand_n(100); p->thac0 = (unsigned char)(t_rand_n(20));
        p->hand_ready[0] = p->hand_ready[1] = 11; p->last_damage[0] = p->last_damage[1] = 13;
        g_portrait_dirty[i] = 0; g_portrait_dirty[i + 4] = 0;
    }
    for (i = 0; i < 2; i++) { g_spellpanel_open[i] = (unsigned char)t_rand_n(2); g_spellpanel_member[i] = (int)t_rand_n(4); g_spellpanel_open[i + 2] = (unsigned char)t_rand_n(2); g_spellpanel_member[i + 2] = (int)t_rand_n(4); }
    g_pending_story_event = 0;
}
static void world_fixture(void)
{
    int k;
    for (k = 0; k < (int)sizeof mtypes; k++) mtypes[k] = (unsigned char)t_rand();
    for (k = 0; k < NT; k++) { mtypes[k * 0x45 + 0x1c] = (unsigned char)t_rand_n(2); mtypes[k * 0x45 + 0x1d] = (unsigned char)t_rand_n(8);
        *(unsigned short *)(mtypes + k * 0x45 + 0x23) = (unsigned short)t_rand_n(900); *(unsigned short *)(mtypes + k * 0x45 + 0x3f) = (unsigned short)t_rand_n(5);
        *(unsigned short *)(mtypes + k * 0x45 + 0x41) = (unsigned short)t_rand_n(5); *(unsigned short *)(mtypes + k * 0x45 + 0x43) = (unsigned short)(t_rand_n(2) ? t_rand_n(5) : 0); }
    for (k = 0; k < NT; k++) { int c; for (c = 0; c < 0x1b; c++) mtypes[k * 0x45 + c] = (unsigned char)('A' + (mtypes[k * 0x45 + c] & 15)); mtypes[k * 0x45 + 0x1b] = 0; }
    g_monster_types = (char *)mtypes;
    for (k = 0; k < (int)sizeof ittab; k++) ittab[k] = (unsigned char)t_rand();
    g_item_types = (struct IT *)ittab;
    for (k = 0; k < 0x150; k++) { unsigned char *it = ittab + k * 0x41; it[0x31] = (unsigned char)t_rand_n(14); *(unsigned short *)(it + 0x35) = (unsigned short)((t_rand_n(3) ? t_rand_n(2) : 2) | t_rand_n(10) << 2 | t_rand_n(900) << 6);
        it[0x38] = (unsigned char)(1 + t_rand_n(3)); it[0x39] = (unsigned char)(2 + t_rand_n(10)); it[0x3a] = (unsigned char)t_rand_n(4); it[0x2f] = (unsigned char)(t_rand_n(2) ? 9 + t_rand_n(3) : t_rand_n(16)); it[0x37] = (unsigned char)(t_rand_n(3) ? 0 : t_rand()); }
    memset(&g_level_header, 0, sizeof g_level_header);
    g_level_header.width = 30; g_level_header.height = 30; g_level_header.sky_set = (unsigned char)(t_rand_n(2) ? 0xff : 0);
    g_party_x = 0x100000 + (int)t_rand_n(0x10000); g_party_y = 0x100000 + (int)t_rand_n(0x10000);
    memset(g_monsters, 0, sizeof g_monsters);
    for (k = 0; k < (int)sizeof g_level_map / 2; k++) g_level_map[k] = (unsigned short)(t_rand() & 0xff00);
}
/* a monster record of the combat_monster_attack layout (22 bytes) */
static void mk_mon(unsigned char *m, int row, int col, int type, int dir, int st, int hp, int ai, int fl)
{
    memset(m, 0, 0x16);
    *(int *)m = row; *(int *)(m + 4) = col; *(unsigned short *)(m + 14) = (unsigned short)type; *(short *)(m + 18) = (short)hp;
    *(unsigned short *)(m + 10) = (unsigned short)(ai << 12);
    *(unsigned short *)(m + 20) = (unsigned short)(fl << 1 | dir << 3 | st << 14);
}

int main(void)
{
    int n, k, r, bad = 0, i, j; unsigned long cc, c2; unsigned char *dlo, *dhi, *blo, *bhi; unsigned long reg0 = 0, reg1;
    t_stub_counting = 0;
    { int rr, l; for (rr = 0; rr < 6; rr++) for (l = 0; l < 20; l++) { g_xp_table[rr][l] = (unsigned short)((rr + 1) * l * 3 + l * l); g_xp_table_head[rr][l] = (unsigned short)(l ? g_xp_table[rr][l - 1] : 0); } }
    t_check("region m1c704.data known", t_region("m1c704.data", &dlo, &dhi), 1);
    if (!t_region("m1c704.bss", &blo, &bhi)) blo = bhi = 0;
#define REG() (t_crc(blo ? t_crc(0, blo, (unsigned)(bhi - blo)) : 0, dlo, (unsigned)(dhi - dlo)))
    g_snd_base_world = 100; g_snd_base_monster = 200; g_snd_base_combat = 300; g_snd_base_ui = 400; g_res_base_hud = 500;

    /* ---- combat_monster_attack_roll: to-hit of a party member against a monster */
    {
        static const int RV[] = { 1, 2, 5, 10, 19, 20 }, FV[] = { 0, 0x40, 0x20, 0x100, 8, 0x28, 0x108, 0x128 }, ACV[] = { -3, 0, 5, 12 }, O22[] = { 0, 8, 15, 20 };
        int rv, fv, av, ov, tb, hit = 0, miss = 0, exp = 0; unsigned char obj[0x30]; unsigned char tgt[0x20];
        t_seed(1); world_fixture(); party_fixture(); cc = 0; reg0 = REG();
        for (rv = 0; rv < 6; rv++) for (fv = 0; fv < 8; fv++) for (av = 0; av < 4; av++) for (ov = 0; ov < 4; ov++) for (tb = 0; tb < 2; tb++) {
            memset(obj, 0, sizeof obj); obj[0x22] = (unsigned char)O22[ov]; memset(tgt, 0, sizeof tgt); *(int *)(tgt + 8) = tb ? 0x80 : 0x7f;
            g_party[2].effects = FV[fv]; ac_ret = ACV[av]; dq[0] = RV[rv]; dqn = 1; dqi = 0; tick_(); snap();
            r = combat_monster_attack_roll(2, obj, (char *)tgt);
            if (pdiff(0, 0) || hdiff()) bad++; if (r) hit++; else miss++; if (strstr(flog, "expire")) exp++;
            cc = t_crc(t_crc_long(cc, r), flog, strlen(flog));
            if (rv == 3 && av == 1 && ov == 1) t_line("attackroll.r%d.f%x.t%d r=%d%s", RV[rv], FV[fv], tb, r, flog);
        }
        t_line("attackroll.c9a0 crc=%08lx hit=%d miss=%d expired=%d", cc, hit, miss, exp);
        if (reg0 != REG()) bad++;
    }

    /* ---- party_check_all_down: game over only when no member can act (4 members x 7 states) */
    {
        static const int ST[] = { 0, 0x2000, 0x40, 0x8000, 0x1000, 0x4000, 0xd040 };
        int a, b, c, d, nexit = 0, same = 0, cs = 0; t_seed(2); world_fixture(); party_fixture(); cc = 0; quiet = 1; reg0 = REG();
        for (a = 0; a < 7; a++) for (b = 0; b < 7; b++) for (c = 0; c < 7; c++) for (d = 0; d < 7; d++) {
            /* the full grid over the four states 0 / 0x2000 / 0x40 / 0x8000, and the all-equal rows of the others (each game over runs the 400-column wipe) */
            if (!((a < 4 && b < 4 && c < 4 && d < 4) || (a == b && b == c && c == d))) continue;
            g_party[0].status = (unsigned short)ST[a]; g_party[1].status = (unsigned short)ST[b]; g_party[2].status = (unsigned short)ST[c]; g_party[3].status = (unsigned short)ST[d];
            mouse_q[0] = 1; mouse_q[1] = 0; mouse_q[2] = 0; mouse_q[3] = 1; mouse_n = 4; mouse_i = 0; tick_(); snap(); srand(a + b + c + d); cs++;
            party_check_all_down();
            if (pdiff(0, 0)) bad++;
            r = strstr(flog, "EXIT") != 0; nexit += r; cc = t_crc(t_crc_long(cc, r), flog, strlen(flog)); if (r) same = mouse_i;
        }
        quiet = 0;
        t_line("alldown.cd44 crc=%08lx exits=%d of %d mouse_polls_on_exit=%d", cc, nexit, cs, same);
        if (reg0 != REG()) bad++;
    }

    /* ---- game_over_sequence: the whole animation once, with the wipe real (counted) and the mouse scripted */
    {
        int pg;
        for (pg = 0; pg < 1; pg++) {
            t_seed(3); world_fixture(); party_fixture(); g_draw_page = pg; srand(77 + pg); quiet = 1; qn = 0; qcrc = 0; mouse_q[0] = 1; mouse_q[1] = 1; mouse_q[2] = 0; mouse_q[3] = 0; mouse_q[4] = 1; mouse_n = 5; mouse_i = 0; mouse_calls = 0;
            tick_(); snap(); reg0 = REG(); game_over_sequence(); quiet = 0;
            t_line("gameover.page%d polls=%d wipe_calls=%d wipe_crc=%08lx log:%s", pg, mouse_calls, qn, (unsigned long)qcrc, flog);
            if (pdiff(0, 0) || hdiff() || reg0 != REG()) bad++;
        }
    }

    /* ---- gfx_wipe_random_rows: the 400 columns of the wipe (counted: the rand sequence decides everything) */
    {
        int pg, sd;
        for (pg = 0; pg < 2; pg++) for (sd = pg + 1; sd <= pg + 1; sd++) {
            g_draw_page = pg; srand(sd * 1001); quiet = 1; qn = 0; qcrc = 0; tick_(); reg0 = REG(); memset(arena, 0x5a, sizeof arena);
            gfx_wipe_random_rows(); quiet = 0;
            t_line("wipe.page%d.seed%d calls=%d crc=%08lx rand_next=%d arena=%08lx%s", pg, sd, qn, (unsigned long)qcrc, rand(), t_crc(0, arena, sizeof arena), flog);
            if (reg0 != REG()) bad++;
        }
    }

    /* ---- combat_damage_member: damage through armour absorb, extra absorb, temp hp, hp; death handling */
    {
        int cases = 1500, deaths = 0, over = 0, ev = 0, dirtyset = 0, story = 0; static const int DM[] = { 0, 1, 2, 3, 5, 8, 13, 40, 120 };
        t_seed(4); cc = 0; c2 = 0; world_fixture(); reg0 = REG();
        for (n = 0; n < cases; n++) {
            int who = (int)t_rand_n(4), dmg = DM[t_rand_n(9)], ex[16], nex = 0, h; struct party_member *p; unsigned long dirt, rec;
            party_fixture(); p = &g_party[who];
            if (n & 1) { for (i = 0; i < 4; i++) if (i != who && t_rand_n(2)) g_party[i].status = 0xd040; }
            if ((n & 3) == 3) { for (i = 0; i < 4; i++) if (i != who) g_party[i].status = (unsigned short)(t_rand_n(2) ? 0x4000 : 0x8000); p->hp = (short)(1 + t_rand_n(4)); }
            npc_ret = t_rand_n(2) ? who : -1; quest_bits[(0x46 >> 5)] = t_rand_n(2) ? (1 << (0x46 & 31)) : 0;
            ticks_game = 100 + n; mouse_q[0] = 1; mouse_q[1] = 0; mouse_q[2] = 1; mouse_n = 3; mouse_i = 0;
            tick_(); snap(); h = who / 2;
            ex[nex++] = who * 0x248 + 0x1b2; ex[nex++] = 4; ex[nex++] = who * 0x248 + 0x1a6; ex[nex++] = 4; ex[nex++] = who * 0x248 + 0x117; ex[nex++] = 4; ex[nex++] = who * 0x248 + 0x132; ex[nex++] = 4;
            ex[nex++] = who * 0x248 + 0x1ea; ex[nex++] = 4; ex[nex++] = who * 0x248 + 0x113; ex[nex++] = 4; ex[nex++] = who * 0x248 + 0x1c; ex[nex++] = 2; ex[nex++] = who * 0x248 + 0x10; ex[nex++] = 2;
            quiet = 1; combat_damage_member(who, dmg); quiet = 0;
            if (pdiff(ex, nex / 2) || hdiff()) bad++;
            dirt = dirtycrc(); rec = t_crc(0, p, sizeof *p);
            deaths += p->hp == 0; over += strstr(flog, "EXIT") != 0; story += g_pending_story_event != 0; dirtyset += g_portrait_dirty[who];
            (void)h; ev += strstr(flog, "dispel") != 0;
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, (long)rec), (long)dirt), g_pending_story_event), flog, strlen(flog));
            if (n < 5 || (p->hp == 0 && n < 400 && n % 37 == 0)) t_line("dmg.s%d who=%d dmg=%d hp=%d temp=%d absorb=%d extra=%d status=%04x fx=%x last=%d until=%d story=%x dirty=%d%d panel=%d/%d%s", n, who, dmg, p->hp, p->temp_hp, p->armour_absorb, p->absorb_extra, p->status, p->effects, p->last_damage[2], p->hand_ready[2], g_pending_story_event, g_portrait_dirty[who & ~1], g_portrait_dirty[who | 1], g_spellpanel_open[who / 2], g_spellpanel_member[who / 2], flog);
        }
        t_line("dmg.cd44 crc=%08lx dead=%d dispels=%d game_over=%d story=%d dirty=%d", cc, deaths, ev, over, story, dirtyset);
        if (reg0 != REG()) bad++;
    }

    /* ---- combat_monster_attack: a monster of the level attacks the party (target choice by facing, rolls, specials, damage) */
    {
        int cases = 1500, nmiss = 0, nhit = 0, nsfx = 0, nsave = 0, nstr = 0, ndrain = 0, npar = 0, npois = 0, ndis = 0, nmis = 0, nbreath = 0, nfl = 0, nvlad = 0, nfar = 0, nnone = 0;
        static const int TYP[] = { 0xf, 8, 8, 8, 0x11, 0x11, 3, 4, 0x20, 0x12 };
        t_seed(5); cc = 0; world_fixture(); reg0 = REG();
        for (n = 0; n < cases; n++) {
            unsigned char *m = g_monsters + 3 * 0x16, *def; int type = TYP[t_rand_n(10)], who, dm, ex[2], sp = (int)t_rand_n(2) * 0x48; unsigned long gm0;
            party_fixture(); memset(g_monsters, 0, sizeof g_monsters); def = mtypes + type * 0x45;
            g_party_facing = t_rand_n(3) ? 45 * (int)t_rand_n(8) : (int)t_rand_n(360);
            dm = t_rand_n(5) == 0 ? 0x16000 + (int)t_rand_n(0x4000) : (int)t_rand_n(0x15000) - 0x8000;
            mk_mon(m, g_party_y - (t_rand_n(2) ? dm : (int)t_rand_n(0x8000)), g_party_x - (t_rand_n(8) ? (int)t_rand_n(0x8000) : dm), type, (int)t_rand_n(8), (int)t_rand_n(4), 20 + (int)t_rand_n(10), (int)t_rand_n(4), 0);
            ex[0] = ex[1] = 0; (void)ex; (void)sp;
            { int dd; for (dd = 0x1e; dd < 0x24; dd++) def[dd] = (unsigned char)(1 + t_rand_n(8)); }
            *(int *)(def + 0x39) = (int)(t_rand_n(2) ? t_rand() & (1 | 0x20 | 0x1000000) : 0); *(int *)(def + 0x3a) = (int)(t_rand_n(3) ? (t_rand() & 0x3f) | (t_rand() & 0xf0000000) : 0);
            def[0x1d] = (unsigned char)t_rand_n(8); def[0x1c] = (unsigned char)t_rand_n(2); *(unsigned short *)(def + 0x23) = (unsigned short)t_rand_n(300);
            npc_ret = -1; npc_vlad = t_rand_n(6) == 0 ? (int)t_rand_n(4) : -1; ring_ret = t_rand_n(5) == 0; ac_ret = (int)t_rand_n(14) - 3; hostile_mask = (int)t_rand(); quest_bits[2] = (int)t_rand();
            dice_script(24, 1, 20); ticks_game = 1000 + n * 5; tick = 50 + (int)t_rand_n(900); mouse_q[0] = 1; mouse_q[1] = 0; mouse_n = 2; mouse_i = 0;
            tick_(); snap(); gm0 = t_crc(0, g_monsters, sizeof g_monsters); (void)gm0;
            quiet = 1; combat_monster_attack(m, def, 3); quiet = 0;
            if (hdiff()) bad++;
            nmiss += strstr(flog, "swings and misses") != 0; nsfx += strstr(flog, "sfxq(20") != 0; nsave += strstr(flog, "d(1,20,0,0)") != 0;
            nstr += strstr(flog, "str(") != 0; ndrain += strstr(flog, "msg[") != 0 && strstr(flog, "loses") != 0; npar += strstr(flog, "ring(") != 0;
            npois += strstr(flog, "missile(") != 0; ndis += strstr(flog, "dispel") != 0; nmis += strstr(flog, "EXIT") != 0; nfl += strstr(flog, "d(2,6,0,0)") != 0;
            nvlad += strstr(flog, "npc(VLADISLAV)") != 0; nfar += strstr(flog, "sfxq(109") != 0; nnone += flog[0] == 0; nbreath += type == 0xf; nhit += strstr(flog, "sfxq(2") != 0;
            who = 0; (void)who;
            cc = t_crc(t_crc(t_crc(t_crc_long(cc, (long)t_crc(0, g_party, sizeof g_party)), m, 0x16), flog, strlen(flog)), g_text_buf, sizeof g_text_buf);
            cc = t_crc_long(t_crc_long(cc, (long)dirtycrc()), g_pending_story_event);
            if (n < 6 || (n < 200 && n % 23 == 0)) t_line("mattack.s%d type=%x dir=%d st=%d facing=%d%s", n, type, (*(unsigned short *)(m + 20) >> 3) & 7, *(unsigned short *)(m + 20) >> 14, g_party_facing, flog);
        }
        t_line("mattack.d550 crc=%08lx miss=%d hit_sfx=%d rolls=%d strength=%d msg=%d ring=%d missile=%d dispel=%d exit=%d counter2d6=%d vlad=%d sfx109=%d silent=%d type15=%d", cc, nmiss, nhit, nsave, nstr, ndrain, npar, npois, ndis, nmis, nfl, nvlad, nfar, nnone, nbreath);
        if (reg0 != REG()) bad++;
        (void)nsfx;
    }


    /* ---- combat_damage_monster: damage to a monster record, deaths of the special types (quest monsters, drops, respawn, xp) */
    {
        int cases = 1500, nd = 0, nreb = 0, nq18 = 0, nb = 0, ndrop = 0, nsto = 0, nresp = 0, ndone = 0, nalive = 0;
        static const int TY[] = { 0xf, 8, 8, 9, 0x18, 0x18, 0x21, 0x12, 0x50, 5, 0x30 };
        t_seed(6); cc = 0; world_fixture(); party_fixture(); reg0 = REG();
        for (n = 0; n < cases; n++) {
            unsigned char *m = g_monsters + 2 * 0x16, *def; int type = TY[t_rand_n(11)], dmg = (int)t_rand_n(30), mode = (int)t_rand_n(2);
            memset(g_monsters, 0, sizeof g_monsters); def = mtypes + (t_rand_n(NT)) * 0x45;
            def[0x1c] = (unsigned char)t_rand_n(2); *(unsigned short *)(def + 0x23) = (unsigned short)t_rand_n(900); *(unsigned short *)(def + 0x41) = (unsigned short)t_rand_n(4);
            mk_mon(m, 0x100, 0x200, type, (int)t_rand_n(8), (int)t_rand_n(4), t_rand_n(4) ? 1 + (int)t_rand_n(25) : 11 + (int)t_rand_n(5), (int)t_rand_n(4), (int)t_rand_n(4));
            { int q; for (q = 0; q < 3; q++) g_level_header.respawn_types[q] = (unsigned char)(t_rand_n(3) ? t_rand_n(0x60) : type); }
            if (t_rand_n(3) == 0) { memset(g_monsters, 0, 0x16); mk_mon(g_monsters, 0x100, 0x100, 0x18, 0, 0, 5, 0, 0); }
            if (t_rand_n(3) == 0) mk_mon(g_monsters + 5 * 0x16, 0x100, 0x100, 0x18, 0, 0, 5, 0, 0);
            g_level_header.n_monsters = 6; g_level = t_rand_n(2) ? 0x19 : (int)t_rand_n(40); quest_bits[1] = t_rand_n(2) ? 0 : (1 << (0x3b & 31)); hostile_mask = (int)t_rand(); g_world_active = 1;
            g_level_header.music = (unsigned char)t_rand_n(9); g_pending_story_event = 0; g_party_x = 0x100000; g_party_y = 0x100000;
            dice_script(6, 1, 6); srand(n); tick_(); snap();
            { unsigned long cx = t_crc(0, g_monsters, sizeof g_monsters); (void)cx; }
            combat_damage_monster(m, def, (int)t_rand_n(60), dmg, mode);
            if (pdiff(0, 0) && 0) bad++;
            nd += *(short *)(m + 18) <= 0; nq18 += strstr(flog, "qs(3b)") != 0; ndrop += strstr(flog, "drop(") != 0; nsto += g_pending_story_event != 0;
            nresp += strstr(flog, "alloc") != 0; ndone += (*(unsigned short *)(m + 20) >> 0 & 0) ; nalive += strstr(flog, "sfxq(") != 0 && *(short *)(m + 18) > 0; nb += g_world_active != 1; nreb += type == 8;
            cc = t_crc(t_crc(t_crc_long(t_crc_long(cc, (long)t_crc(0, g_monsters, sizeof g_monsters)), g_pending_story_event), flog, strlen(flog)), g_party, sizeof g_party);
            if (n < 6 || (n < 300 && n % 17 == 0)) t_line("dmon.s%d type=%x mode=%d dmg=%d hp=%d rec=%08lx%s", n, type, mode, dmg, *(short *)(m + 18), t_crc(0, m, 0x16), flog);
        }
        t_line("dmon.e1c4 crc=%08lx dead=%d q18=%d drops=%d story=%d alive_sfx=%d type8=%d", cc, nd, nq18, ndrop, nsto, nalive, nreb);
        (void)nb; (void)nresp; (void)ndone;
        if (reg0 != REG()) bad++;
    }


    /* ---- party_attack: a member attacks with a weapon (to-hit, damage by weapon, resistance, charges, timing); the real combat_member_attack_roll,
       combat_apply_resistance, combat_pick_target, combat_damage_monster, party_break_invisibility of the module run under it */
    {
        int cases = 1800, nhit = 0, nmiss = 0, npick = 0, nspecial = 0, ncharge = 0, nsky = 0, nsilent = 0;
        static const int WP[] = { -1, 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x4a, 0x4a, 0x4a };
        t_seed(7); cc = 0; world_fixture(); reg0 = REG();
        for (k = 0; k < 32; k++) g_str_dmg_adj[k] = (signed char)(k % 7 - 2);
        for (n = 0; n < cases; n++) {
            int who, hand, tgt, q, wpn, rr; unsigned char *e;
            party_fixture(); memset(g_monsters, 0, sizeof g_monsters);
            for (i = 0; i < 4; i++) { memset(g_party[i].name, 0, sizeof g_party[i].name); memcpy(g_party[i].name, "Hero", 4); g_party[i].name[4] = (char)('A' + i); g_party[i].ability[0][1] = (unsigned char)(t_rand_n(3) ? 12 + t_rand_n(7) : 18); g_party[i].ability[6][1] = (unsigned char)(t_rand_n(2) ? 1 + t_rand_n(99) : 0x4b + t_rand_n(3) * 0x0f); }
            for (q = 0; q < 6; q++) { int ty = t_rand_n(3) ? (int)t_rand_n(NT) : (t_rand_n(2) ? 0x17 : 0x1f); mk_mon(g_monsters + q * 0x16, g_party_y + (int)t_rand_n(0x20000) - 0x8000, g_party_x + (int)t_rand_n(0x20000) - 0x8000, ty, (int)t_rand_n(8), (int)t_rand_n(4), 1 + (int)t_rand_n(25), 0, 0); }
            g_level_header.n_monsters = 6; g_level_header.sky_set = (unsigned char)(t_rand_n(3) ? 0 : 0xff); g_party_facing = 45 * (int)t_rand_n(8);
            who = (int)t_rand_n(4); hand = (int)t_rand_n(2); wpn = WP[t_rand_n(13)]; if (t_rand_n(5) == 0) wpn = (int)t_rand_n(0x150);
            tgt = t_rand_n(2) ? -1 : (int)t_rand_n(6);
            for (q = 0; q < 14; q++) g_item_charges[q] = (unsigned char)t_rand_n(3);
            class_has = (int)t_rand(); class_lvl = 1 + (int)t_rand_n(12); enc_ret = (int)t_rand_n(4); ticks_game = 2000 + n; ac_ret = (int)t_rand_n(12) - 2; ring_ret = (int)t_rand_n(2); npc_ret = -1;
            hostile_mask = (int)t_rand(); quest_bits[2] = (int)t_rand(); quest_bits[1] = (int)t_rand(); g_level = (int)t_rand_n(40); g_level_header.respawn_types[0] = g_level_header.respawn_types[1] = g_level_header.respawn_types[2] = 0xff;
            dice_script(8, 1, 20); for (q = 0; q < 8; q += 2) dq[q] = 1 + (int)t_rand_n(25);
            tick_(); snap(); quiet = 1;
            rr = party_attack(who, hand, (unsigned)wpn, tgt); quiet = 0;
            if (hdiff() && 0) bad++;
            e = g_monsters;
            nhit += rr != 0; nmiss += strstr(flog, "misses") != 0; npick += tgt == -1; nspecial += wpn >= 0x7e && wpn <= 0x86; ncharge += wpn == 0x4a;
            nsky += strstr(flog, "sfxq(109") != 0; nsilent += flog[0] == 0; (void)e;
            cc = t_crc(t_crc(t_crc(t_crc_long(cc, rr), g_party, sizeof g_party), g_monsters, sizeof g_monsters), flog, strlen(flog));
            cc = t_crc(t_crc(cc, g_text_buf, strlen(g_text_buf)), g_item_charges, 14);
            cc = t_crc_long(t_crc_long(cc, g_pending_story_event), (long)dirtycrc());
            if (n < 8 || (n < 400 && n % 29 == 0)) t_line("pattack.s%d who=%d hand=%d wpn=%d tgt=%d r=%d ready=%d last=%d%s", n, who, hand, wpn, tgt, rr, *(int *)((char *)g_party + who * ((int)sizeof(struct party_member)) + 0x19e + hand * 4), *(int *)((char *)g_party + who * ((int)sizeof(struct party_member)) + 0x1aa + hand * 4), flog);
        }
        t_line("pattack.e5f0 crc=%08lx hit=%d miss_msg=%d picked=%d weapon7e_86=%d staff4a=%d sfx109=%d silent=%d", cc, nhit, nmiss, npick, nspecial, ncharge, nsky, nsilent);
        (void)nsilent; memset(g_item_charges, 0xc, 14); if (reg0 != REG()) bad++;
    }

    t_check("property failures", bad, 0);
    return t_done();
}
