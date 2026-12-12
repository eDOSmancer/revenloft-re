/* Class 3 characterisation test of m186c4 (spell effects), CODE.2 (docs/REFACTOR.md, section 5.5): the three functions t_spl2 did not
   name in its covers line, from the unmodified object build/CODE.2/cc/M186C4.OBJ.  Same fakes as t_spl2 (each logs its arguments; copied
   here, the driver is self-contained), the same real data of the module.
   spell_strength_boost    refused when the effect bit 12 (0x1000) is already set (returns 0, nothing happens); otherwise the sound, the portrait
                           flags set, the two spell panels closed around the animation and reopened as "2", the panels redrawn, the effect bit
                           set, the timer = clock + cleric level hours, the bonus 1 + level / 3 capped so the rolled strength stays at most 18
                           (17 for race 2), the amount actually added is what member_add_strength returns (stored in strength_boost).  Arms: refused
                           / taken; race 2 and other; at, below and above the cap; the panels open / closed
   spell_dexterity_boost   the same with effect bit 13 (0x2000), the current dexterity capped at 19 for races 2 and 5, 18 for the others,
                           the added amount stored in dex_boost and added to the current dexterity
   spell_mark_undead       flag 0x200 on every present monster whose type has the undead bit; absent monsters and other types untouched
   (t_spl2 calls spell_mark_undead too.) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include "records.h"
#include "world.h"
#include "t.h"
/* branch-review: spell_mark_undead CODE2 (4.G3)
 *   source: src/game/spells/cast.c at phase3; case ids of tests/expected/code2/spl3.txt (mark.s<n>: the first four of 200 seeded monster
 *   tables, the CRC of the table after the call; mark.crc: all of them, changed=111)
 *   loop#1  mon < g_level_header.n_monsters: exit at the bound mark.s0 (count=4) mark.crc (count 0 .. 6); no early exit
 *   if#1    !absent && the type's MTYPE_UNDEAD: both (flag 0x200 set) mark.crc (changed=111 tables); absent mark.crc (one record in
 *           three); not undead mark.crc
 *   mutate-branches: 3 of 5 killed (CONFIG=reference); survivors: +0x4c jbe, +0x114 jg (no instructions of this function, which ends
 *           at +0x48: the runner's extent of FUN_0001b6f4 in M186C4.OBJ runs to the next symbol, spell_cast, across spell_cast's
 *           switch table - 132 address words in the code segment, decoded as jumps; the function's own three jumps +0x15, +0x28,
 *           +0x3e are killed)
 */
/* covers: spell_strength_boost spell_dexterity_boost spell_mark_undead */

extern void missile_remove(int);
extern int spell_pick_direction(int), spell_monster_at_point(int, int), spell_pick_monster(void), party_give_item_or_drop(int, int, int, int, int, int);
extern int spell_conjure_hand_item(int, int, int, int, int, int, int), spell_apply_cure(int, int, int);
extern void spell_play_fx(int, int, int);
extern struct open_container g_open_container[4]; extern short g_click_boxes[88]; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
extern int g_view_columns[256 * 7];
extern void spell_lock_door(int), spell_knock(int), spell_dispel_magic(int), spell_wizard_eye(void), spell_death_spell(int), spell_flame_strike(int), spell_mark_undead(void), spell_turn_undead(int, int);
extern void spell_ray_fan(int, int, int, int, int, int, int, int, int, int);
extern int spell_cast(unsigned, int), spell_cast_on_member(int, int, int, int, int, int, int, int), spell_strength_boost(int), spell_dexterity_boost(int);
extern void ui_hide_side_panels(void), ui_restore_side_panels(void), spell_party_buff(int), spell_invisibility(int);
extern unsigned char g_view_draw_list[17600]; extern unsigned short g_view_draw_count[2];
extern void missile_launch(int, int, int, int, int), missile_play_sound(void *), missile_hit_party(void *, int);
extern int missile_hit_monsters(void *, int);
extern void spell_item_expire(int, int), spell_effect_expire(int, unsigned), party_expire_effects(void);
extern struct party_member g_party[4];
extern unsigned char g_monsters[2200];
extern char g_text_buf[177];
extern int g_light_boost, g_see_illusions_count, g_party_x, g_party_y, g_party_facing, g_snd_base_combat, g_snd_base_world, g_missile_count, g_draw_page, g_res_base_hud;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count;
extern unsigned char g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1, g_opt_step_movement, g_world_active;
extern unsigned char g_mouse[2];
extern P32T(char) g_monster_types;
extern unsigned short g_level_map[16384];
extern unsigned char g_missiles[150 * 0x16];

/* ---- fakes: every one logs its arguments */
static char flog[30000], ftmp[400];
static int fover;
static void lg(void) { if (strlen(flog) + strlen(ftmp) < sizeof flog - 2) strcat(flog, ftmp); else fover = 1; }
static void tick_(void) { flog[0] = 0; fover = 0; }
static int dq[64], dqn = 1, dqi, ticks_game = 5000, base_str = 10, add_str_ret = 3, class_lvl = 3, ident_bits, wears_ring, saves, hostile_mask, throwable, npc_vlad = -1,
           near_n, near_left, step_set_st, can_stand_n, can_stand_left, key_q[8], key_n, key_i, mouse_q[64], mouse_n, mouse_i, mouse_calls, door_open_ret, lock_pick_ret,
           random_able = 2, toggle_ret, seen_ret;
static unsigned char cellobj[16];
static int cellobj_null;
static jmp_buf jb;

static int mon_idx(void *m) { int d = (int)((char *)m - (char *)g_monsters); return d >= 0 && d < 2200 ? d / 0x16 : -1; }
static int def_idx(void *m) { int d = (int)((char *)m - P32_GET(g_monster_types)); return d >= 0 && d < 0x60 * 0x45 ? d / 0x45 : -1; }
int dice_roll(int n, int sides, int add, int bonus) { int r = dq[dqi++ % dqn]; sprintf(ftmp, " d(%d,%d,%d,%d)=%d", n, sides, add, bonus, r); lg(); return r; }
int clock_game_ticks(void) { sprintf(ftmp, " clock=%d", ticks_game); lg(); return ticks_game; }
void clock_state_push(int v) { sprintf(ftmp, " push(%d)", v); lg(); }
void clock_state_pop(void) { sprintf(ftmp, " pop"); lg(); }
void script_run_trigger(int n) { sprintf(ftmp, " trig(%d)", n); lg(); }
void combat_damage_member(int i, int d) { sprintf(ftmp, " dmgmem(%d,%d)", i, d); lg(); }
int combat_saving_throw_spell(int i, int b) { int r = (saves >> (i * 2 + (b ? 1 : 0))) & 1; sprintf(ftmp, " save(%d,%d)=%d", i, b, r); lg(); return r; }
void combat_damage_monster(void *m, unsigned char *def, int ctx, int dmg, int mode) { sprintf(ftmp, " dmgmon(%d,t%d,%d,%d,%d)", mon_idx(m), def_idx(def), ctx, dmg, mode); lg(); }
void party_break_invisibility(int i) { sprintf(ftmp, " unvis(%d)", i); lg(); }
unsigned char party_slot_identified(int i, int bit) { int r = (ident_bits >> bit) & 1; sprintf(ftmp, " ident(%d,%d)=%d", i, bit, r); lg(); return (unsigned char)r; }
void party_set_slot_identified(int i, int bit, int v) { sprintf(ftmp, " setident(%d,%d,%d)", i, bit, v); lg(); }
int party_wears_ring(int i, int v) { sprintf(ftmp, " ring(%d,%x)=%d", i, v, wears_ring); lg(); return wears_ring; }
int member_add_strength(int i, int n) { sprintf(ftmp, " addstr(%d,%d)=%d", i, n, add_str_ret); lg(); return add_str_ret; }
int member_base_strength(int i) { sprintf(ftmp, " basestr(%d)=%d", i, base_str); lg(); return base_str; }
int party_find_npc(char *s) { sprintf(ftmp, " npc(%s)=%d", s, npc_vlad); lg(); return npc_vlad; }
static short mpx[16], mpy[16], mpb[16]; static int mpn, mpi;
int mouse_poll_buttons(void) { int r = mouse_i < mouse_n ? mouse_q[mouse_i++] : (mouse_calls & 1); short *ms = (short *)g_mouse; mouse_calls++;
    if (r && mpn) { int q = mpi < mpn ? mpi++ : mpn - 1; ms[0] = mpx[q]; ms[1] = mpy[q]; ms[2] = mpb[q]; } return r; }
void gfx_page_copy_region(int pg, int x, int y, int w, int h) { sprintf(ftmp, " copy(%d,%d,%d,%d,%d)", pg, x, y, w, h); lg(); }
void gfx_page_show_back(void) { sprintf(ftmp, " showback"); lg(); }
void hud_msg_post(char *s) { sprintf(ftmp, " msg[%s]", s); lg(); }
void hud_msg_draw(void) { sprintf(ftmp, " msgdraw"); lg(); }
void hud_msg_expire(void) { sprintf(ftmp, " msgexp"); lg(); }
void res_string_get(unsigned char *b, int n) { sprintf((char *)b, "<%d>", n); sprintf(ftmp, " res(%d)", n); lg(); }
void hud_party_say(int i, int s) { sprintf(ftmp, " say(%d,%x)", i, s); lg(); }
int party_random_able_member(void) { sprintf(ftmp, " able=%d", random_able); lg(); return random_able; }
unsigned char *level_find_cell_object(int x, int y) { sprintf(ftmp, " obj(%d,%d)=%d", x, y, !cellobj_null); lg(); return cellobj_null ? 0 : cellobj; }
unsigned short level_door_open_state(int pos) { sprintf(ftmp, " door(%d)=%d", pos, door_open_ret); lg(); return (unsigned short)door_open_ret; }
void hud_draw_view_frame(void) { sprintf(ftmp, " frame"); lg(); }
void gfx_present_page(void) { sprintf(ftmp, " present"); lg(); }
void hud_draw_hand_button(int i, int h, int st) { sprintf(ftmp, " hand(%d,%d,%d)", i, h, st); lg(); }
void world_step_and_render(void) { sprintf(ftmp, " render"); lg(); }
void hud_draw_party_panels(int f) { sprintf(ftmp, " panels(%d)", f); lg(); }
int door_try_toggle(int x, int y, unsigned char *o) { sprintf(ftmp, " toggle(%d,%d,k%d,fl%x)=%d", x, y, o[0], o[1], toggle_ret); lg(); return toggle_ret; }
int interact_lock_key_pickable(int k) { sprintf(ftmp, " pickable(%d)=%d", k, lock_pick_ret); lg(); return lock_pick_ret; }
void floor_item_drop(int a, int b, int c, int d, int e, int f, int g) { sprintf(ftmp, " drop(%x,%x,%d,%d,%d,%d,%d)", a, b, c, d, e, f, g); lg(); }
void ui_click_flush(void) { sprintf(ftmp, " clickflush"); lg(); }
int party_class_level(int c, int i) { sprintf(ftmp, " lvl(%d,%d)=%d", c, i, class_lvl); lg(); return class_lvl; }
void missile_step(void *p, int f) { sprintf(ftmp, " step(%d)", f); lg(); if (step_set_st) *(unsigned short *)((char *)p + 0x14) |= 2; }
int item_is_throwable(int k) { sprintf(ftmp, " throwable(%x)=%d", k, throwable); lg(); return throwable; }
void hud_clear_hand(int who, int s) { sprintf(ftmp, " clearhand(%d,%d)", who, s); lg(); }
void snd_sfx_queue(int id, int vol, int ch, int pr) { sprintf(ftmp, " sfxq(%d,%d,%d,%d)", id, vol, ch, pr); lg(); }
void snd_sfx_flush_queue(void) { sprintf(ftmp, " sfxflush"); lg(); }
void gfx_draw_res(int pg, int x, int y, int id, int sub) { sprintf(ftmp, " res(%d,%d,%d,%d,%d)", pg, x, y, id, sub); lg(); }
int mon_type_is_hostile(int t) { int r = (hostile_mask >> (t & 31)) & 1; sprintf(ftmp, " host(%x)=%d", t, r); lg(); return r; }
int move_point_near_party(unsigned y, unsigned x) { int r = near_left > 0; if (r) near_left--; sprintf(ftmp, " near=%d", r); lg(); return r; }
short move_can_stand_at(int x, int y, int who) { int r = can_stand_left > 0; if (r) can_stand_left--; sprintf(ftmp, " stand(%d)=%d", who, r); lg(); return (short)r; }
void move_step_vector(int *py, int *px, int dist, int ang) { *py = (ang * 0x1b3) % 0x14000 - 0xa000; *px = (ang * 0x2f1) % 0x14000 - 0xa000; sprintf(ftmp, " stepvec(%x,%d)", dist, ang); lg(); }
void clock_frame_mark(void) { sprintf(ftmp, " mark"); lg(); }
int clock_wait_ticks(unsigned t, int f) { sprintf(ftmp, " wait(%u,%d)", t, f); lg(); return 0; }
void sys_fatal(char *s) { sprintf(ftmp, " FATAL[%s]", s); lg(); longjmp(jb, 1); }
int pf_key_peek(void) { int r = key_i < key_n ? key_q[key_i++] : 0; sprintf(ftmp, " key=%d", r); lg(); return r; }
void shade_set_boost(int v) { sprintf(ftmp, " shade(%d)", v); lg(); }
int view_sprite_screen_box(void *e, int mn) { int r = seen_ret; sprintf(ftmp, " box(%d)=%d", mn, r); lg(); return r; }

/* ---- helpers */
static int bad;
static void badat(int line) { bad++; if (bad < 6) t_line("MISMATCH at source line %d", line); }
static unsigned char *p8(void *o) { return (unsigned char *)o; }
static unsigned long sdcrc(void)       /* all data stubs except what the driver reads back separately: the mouse record, g_text_buf, g_party, the portrait / panel flags; the two table pointers (absolute addresses) are masked */
{
    unsigned long c; char *a = P32_GET(g_monster_types); void *b = (void *)P32_GET(g_item_types); unsigned char sv[6], tb[177], pa[sizeof g_party], fl[8], mo[2200], mi[sizeof g_missiles]; int mcnt = g_missile_count, sil = g_see_illusions_count; short sd_[3]; unsigned char sw = g_world_active, oc[16];  memcpy(oc, g_open_container, 16); memset(g_open_container, 0, 16); sd_[0] = g_detect_undead_count; sd_[1] = g_detect_magic_count; sd_[2] = g_detect_enemies_count;
    memcpy(sv, g_mouse, 6); memcpy(tb, g_text_buf, 177); memcpy(pa, g_party, sizeof pa); fl[0] = g_portrait_dirty; fl[1] = g_portrait_dirty_1; fl[2] = g_portrait_dirty_2; fl[3] = g_portrait_dirty_3; fl[4] = g_spellpanel_open; fl[5] = g_spellpanel_open_1;
    memcpy(mo, g_monsters, 2200); memcpy(mi, g_missiles, sizeof mi); memset(g_monsters, 0, 2200); memset(g_missiles, 0, sizeof mi); g_missile_count = 0; g_see_illusions_count = 0; g_detect_undead_count = g_detect_magic_count = g_detect_enemies_count = 0; g_world_active = 0;
    memset(g_mouse, 0, 6); memset(g_text_buf, 0, 177); memset(g_party, 0, sizeof g_party); g_portrait_dirty = g_portrait_dirty_1 = g_portrait_dirty_2 = g_portrait_dirty_3 = g_spellpanel_open = g_spellpanel_open_1 = 0;
    P32_SET(g_monster_types, 0); P32_SET(g_item_types, 0); c = t_crc_stubdata(); P32_SET(g_monster_types, a); P32_SET(g_item_types, (struct item_type *)b);
    memcpy(g_monsters, mo, 2200); memcpy(g_missiles, mi, sizeof mi); g_missile_count = mcnt; g_see_illusions_count = sil; g_detect_undead_count = sd_[0]; g_detect_magic_count = sd_[1]; g_detect_enemies_count = sd_[2]; g_world_active = sw; memcpy(g_open_container, oc, 16); memcpy(g_mouse, sv, 6); memcpy(g_text_buf, tb, 177); memcpy(g_party, pa, sizeof pa); g_portrait_dirty = fl[0]; g_portrait_dirty_1 = fl[1]; g_portrait_dirty_2 = fl[2]; g_portrait_dirty_3 = fl[3]; g_spellpanel_open = fl[4]; g_spellpanel_open_1 = fl[5];
    return c;
}
static unsigned char *mrec(int i) { return g_monsters + i * 0x16; }
static unsigned char mtypes[0x60 * 0x45], ittab[0x150 * 0x41 + 16];
static unsigned long dirty(void) { unsigned long c = 0; int k; for (k = 0; k < 4; k++) c = c * 3 + (&g_portrait_dirty)[k]; return c * 8 + g_spellpanel_open * 3 + g_spellpanel_open_1; }
static void clr_dirty(void) { int k; for (k = 0; k < 4; k++) (&g_portrait_dirty)[k] = 0; }
static void dice_script(int n, int lo, int hi) { int k; dqn = n; dqi = 0; for (k = 0; k < n; k++) dq[k] = lo + (int)t_rand_n(hi - lo + 1); }
static void mkname(void) { int i; for (i = 0; i < 4; i++) { memset(g_party[i].name, 0, 16); memcpy(g_party[i].name, "Hero", 4); g_party[i].name[4] = (char)('A' + i); } }
static void party_fixture(void)
{
    int i, k;
    memset(g_party, 0, sizeof g_party);
    for (i = 0; i < 4; i++) {
        struct party_member *p = &g_party[i];
        p->status = (unsigned short)(t_rand_n(4) ? 0 : (t_rand_n(2) ? 0x4000 : t_rand_n(2) ? 0x8000 : 0x2000));
        p->effects = (int)t_rand();
        p->item_effects = (int)(t_rand() & 0x1ff);
        p->race = (unsigned char)t_rand_n(7);
        for (k = 0; k < 3; k++) { p->cls[k] = (signed char)(k == 0 || t_rand_n(2) ? (int)t_rand_n(6) : -1); p->level[k] = (short)(1 + t_rand_n(9)); }
        for (k = 0; k < 21; k++) p->inv[k] = (short)(t_rand_n(3) ? -1 : (int)t_rand_n(0x150));
        for (k = 0; k < 26; k++) p->effect_timer[k] = t_rand_n(3) ? (int)t_rand_n(10000) : 0;
        for (k = 0; k < 9; k++) p->item_timer[k] = t_rand_n(3) ? (int)t_rand_n(10000) : 0;
        p->str_drain_tick = t_rand_n(2) ? (int)t_rand_n(10000) : 0;
        p->hp = (short)(1 + t_rand_n(30)); p->hp_max = (short)(p->hp + t_rand_n(10));
        for (k = 0; k < 7; k++) { p->ability[k][0] = (unsigned char)(3 + t_rand_n(17)); p->ability[k][1] = (unsigned char)(3 + t_rand_n(17)); }
        p->strength_boost = (int)t_rand_n(5); p->dex_boost = (int)t_rand_n(5); p->giant_strength_saved = (int)t_rand_n(5);
        p->absorb_extra = (int)t_rand_n(9); p->unk_1f2 = (int)t_rand_n(9); p->armour_absorb = (int)t_rand_n(9);
        p->identified = (int)t_rand();
    }
    mkname();
    clr_dirty(); g_spellpanel_open = (unsigned char)t_rand_n(2); g_spellpanel_open_1 = (unsigned char)t_rand_n(3);
}
static void world_fixture(void)
{
    int k;
    for (k = 0; k < (int)sizeof mtypes; k++) mtypes[k] = (unsigned char)t_rand();
    for (k = 0; k < 0x60; k++) { int c; for (c = 0; c < 0x15; c++) mtypes[k * 0x45 + c] = (unsigned char)('A' + (mtypes[k * 0x45 + c] & 15)); mtypes[k * 0x45 + 0x15] = 0;
        *(unsigned short *)(mtypes + k * 0x45 + 0x16) = (unsigned short)(t_rand_n(3) ? t_rand_n(0x40000) : t_rand_n(0x1000)); mtypes[k * 0x45 + 0x1d] = (unsigned char)(1 + t_rand_n(6));
        *(int *)(mtypes + k * 0x45 + 0x31) = (int)t_rand(); *(int *)(mtypes + k * 0x45 + 0x32) = (int)t_rand(); *(int *)(mtypes + k * 0x45 + 0x3a) = t_rand_n(2) ? 0x20 : (int)(t_rand() & ~0x20UL); }
    P32_SET(g_monster_types, (char *)mtypes);
    for (k = 0; k < (int)sizeof ittab; k++) ittab[k] = (unsigned char)t_rand();
    P32_SET(g_item_types, (struct item_type *)ittab);
    for (k = 0; k < 0x150; k++) { unsigned char *it = ittab + k * 0x41; it[0x2f] = (unsigned char)(t_rand_n(2) ? 9 + t_rand_n(3) : t_rand_n(16)); it[0x38] = (unsigned char)t_rand_n(4); it[0x39] = (unsigned char)(2 + t_rand_n(9)); it[0x3a] = (unsigned char)t_rand_n(5); it[0x37] = (unsigned char)t_rand_n(4); }
    memset(&g_level_header, 0, sizeof g_level_header);
    g_level_header.width = 30; g_level_header.height = 28; g_level_header.n_monsters = 6;
    g_party_x = 0x100000 + (int)t_rand_n(0x10000); g_party_y = 0x100000 + (int)t_rand_n(0x10000);
    memset(g_monsters, 0, sizeof g_monsters);
    for (k = 0; k < (int)sizeof g_level_map / 2; k++) g_level_map[k] = (unsigned short)(t_rand() & 0xff);
    g_snd_base_combat = 300; g_snd_base_world = 100; g_res_base_hud = 500; g_light_boost = 9;
}
static const char *state_str(void) { static char b[120]; sprintf(b, "dirty=%lx light=%d ill=%d det=%d/%d/%d", dirty(), g_light_boost, g_see_illusions_count, g_detect_undead_count, g_detect_magic_count, g_detect_enemies_count); return b; }

static unsigned long pcrc(int m) { return t_crc(0, (char *)&g_party[m], sizeof g_party[m]); }
int main(void)
{
    int k, r, mem, lvl, race, cs, rolled, n, e; unsigned long cc, sd0, sd1; unsigned char *dlo, *dhi, *blo, *bhi; unsigned long reg0;
    t_stub_counting = 0;
    t_check("region m186c4.data known", t_region("m186c4.data", &dlo, &dhi), 1);
    if (!t_region("m186c4.bss", &blo, &bhi)) blo = bhi = 0;
#define REG() (t_crc(blo ? t_crc(0, blo, (unsigned)(bhi - blo)) : 0, dlo, (unsigned)(dhi - dlo)))
    t_seed(3); world_fixture(); reg0 = REG();
    for (k = 0; k < 2; k++) {
        static const int races[4] = { 0, 2, 5, 6 };
        unsigned bit = k == 0 ? 0x1000u : 0x2000u; int nok = 0, nrefused = 0; cc = 0;
        for (mem = 0; mem < 4; mem++) for (cs = 0; cs < 4; cs++) for (lvl = 1; lvl <= 10; lvl += 3) for (rolled = 3; rolled <= 20; rolled += 4) for (e = 0; e < 3; e++) {
            party_fixture(); race = races[cs]; g_party[mem].race = (unsigned char)race; class_lvl = lvl; add_str_ret = 2 + (rolled & 3); ticks_game = 7000 + lvl;
            g_party[mem].ability[k == 0 ? 0 : 1][k == 0 ? 0 : 1] = (unsigned char)rolled; if (k == 0) g_party[mem].ability[0][0] = (unsigned char)rolled;
            if (e == 0) g_party[mem].effects &= ~bit; else if (e == 1) g_party[mem].effects |= bit; else { g_party[mem].effects &= ~bit; g_spellpanel_open = 0; g_spellpanel_open_1 = 0; }
            g_snd_base_combat = 300; tick_(); sd0 = sdcrc(); r = k == 0 ? spell_strength_boost(mem) : spell_dexterity_boost(mem); sd1 = sdcrc(); (void)sd1;
            nok += r == 1; nrefused += r == 0;
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, r), (long)pcrc(mem)), (long)sd0), flog, strlen(flog));
            cc = t_crc_long(cc, dirty());
            if (mem == 1 && lvl == 4 && (rolled == 15 || rolled == 19 || rolled == 3) && cs < 3) t_line("%s.m%d race=%d lvl=%d rolled=%d e=%d ret=%d eff=%08x timer=%d boost=%d str/dex=%d,%d %s logcrc=%08lx head:%.120s", k == 0 ? "strength" : "dexterity", mem, race, lvl, rolled, e, r,
                g_party[mem].effects, g_party[mem].effect_timer[k == 0 ? 12 : 13], k == 0 ? g_party[mem].strength_boost : g_party[mem].dex_boost, g_party[mem].ability[0][0], g_party[mem].ability[1][1], state_str(), t_crc(0, flog, strlen(flog)), flog);
        }
        t_line("%s.crc=%08lx taken=%d refused=%d", k == 0 ? "strength" : "dexterity", cc, nok, nrefused); if (reg0 != REG()) badat(__LINE__);
    }
    /* spell_mark_undead */
    {
        int nmark = 0; cc = 0; t_seed(61);
        for (n = 0; n < 200; n++) {
            int count = (int)t_rand_n(7); world_fixture(); memset(g_monsters, 0, sizeof g_monsters); g_level_header.n_monsters = (short)count;
            for (e = 0; e < 6; e++) { unsigned char *m = mrec(e); *(int *)m = (int)t_rand(); *(int *)(m + 4) = (int)t_rand(); *(int *)(m + 8) = t_rand_n(3) ? 0 : 0x2000000; *(unsigned short *)(m + 12) = (unsigned short)t_rand_n(0x60); *(unsigned short *)(m + 14) = (unsigned short)t_rand_n(0x60); }
            { unsigned long m0 = t_crc(0, g_monsters, sizeof g_monsters); tick_(); spell_mark_undead(); nmark += m0 != t_crc(0, g_monsters, sizeof g_monsters); }
            cc = t_crc(t_crc_long(cc, count), g_monsters, sizeof g_monsters); cc = t_crc(cc, flog, strlen(flog));
            if (n < 4) t_line("mark.s%d count=%d monsters crc=%08lx log:%s", n, count, t_crc(0, g_monsters, sizeof g_monsters), flog);
        }
        t_line("mark.crc=%08lx changed=%d", cc, nmark); if (reg0 != REG()) badat(__LINE__);
    }
    t_check("bad", bad, 0);
    return t_done();
}
