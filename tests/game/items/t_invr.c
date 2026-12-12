/* The inventory screen's rules alone, CODE.2 (docs/REFACTOR.md 6.5, lane 4.U4; modular-only: the functions are made in
   phase 4): src/game/items/invrules.c, src/game/spells/scribe.c, src/game/party/order.c and src/game/level/fog.c with
   the fakes below only - nothing of the UI is linked; the game callees (the identified flags, the quest flags, the
   class and ring tests, the spell slot refit, the container weights, the allocator) are fakes that log into the case's
   line.  Seeded cases per rule; each line prints the inputs, the result, the log and a CRC of the state the rule may
   write; a CRC line chains all cases.  Hand-computed checks besides (t_check: the values written in the driver).
   The golden: the modular build after the split, whose screen tests (inv2, item, opts1) still give their reference
   lines unchanged on these functions' callers - reference -> inv2 / opts1 -> this test (the commit says so). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "records.h"
#include "world.h"
#include "codes.h"
#include "chars.h"
#include "t.h"
#include "c2scrn.h"
/* covers: member_insert_quest_piece member_slot_store member_equipment_changed member_doll_slot_for_item container_window_accepts container_exchange_fits container_slot_store container_put_slot member_scribe_check member_learn_spell party_members_swap view_fog_limit_for */
extern struct party_member g_party[4];
extern struct container_type g_container_types[62];
extern struct placed_object g_missiles[150], g_floor_items[300];
extern int g_missile_count;
extern unsigned char g_mage_max_spells_by_int[13];

#define NT 300
static struct item_type items[NT];
static short slots[62][16];
static char lg[400];
static int ring_worn[4], caster[4], has_class[4][8], thief_armour[NT], weights[62];
static unsigned char alloc_buf[0x248];
static void cl(const char *f, int a, int b, int c)
{
    char s[60]; sprintf(s, f, a, b, c);
    if (strlen(lg) + strlen(s) < sizeof lg - 1) strcat(lg, s);
}
/* the game callees */
void quest_flag_set(int i) { cl(" quest(%d)", i, 0, 0); }
void party_set_slot_identified(int m, int s, int v) { cl(" setident(%d,%d,%d)", m, s, v); }
void container_set_slot_identified(int t, int s, int v) { cl(" contident(%d,%d,%d)", t, s, v); }
int party_wears_ring(int m, int item) { cl(" ring(%d,%d)", m, item, 0); return item == ITEM_RING_SPELL_SLOTS ? ring_worn[m & 3] : 0; }
int spell_caster_slot(int mode, int m) { cl(" caster(%d,%d)", mode, m, 0); return caster[m & 3]; }
void spellbook_fit_mage_slots(int m, int lvl) { cl(" fit(%d,%d)", m, lvl, 0); }
int member_has_class(int m, int c) { cl(" hasclass(%d,%d)", m, c, 0); return has_class[m & 3][c & 7]; }
int item_is_thief_armour(int i) { cl(" thiefarm(%d)", i, 0, 0); return thief_armour[(unsigned)i % NT]; }
int item_is_key(int i) { cl(" key(%d)", i, 0, 0); return items[(unsigned)i % NT].cls == ITEM_CLASS_KEY; }
int item_container_weight(int t) { cl(" weight(%d)", t, 0, 0); return weights[t]; }
int container_accepts_kind(unsigned outer, int inner) { cl(" acceptskind(%d,%d)", (int)outer, inner, 0); return (int)((outer + inner) % 3 != 0); }
void *eng_mem_alloc(int n) { cl(" alloc(%d)", n, 0, 0); return alloc_buf; }
void eng_mem_free(void *p) { cl(" free(%d)", p == alloc_buf, 0, 0); }

static void make_world(void)
{
    int i, k;
    for (i = 0; i < NT; i++) {
        memset(&items[i], 0, sizeof items[i]);
        items[i].cls = (unsigned char)t_rand_n(16); items[i].weight = (unsigned char)t_rand_n(60);
        items[i].sub = (signed char)t_rand_n(62); items[i].grip = t_rand_n(4);
        thief_armour[i] = t_rand_n(3) == 0;
    }
    P32_SET(g_item_types, items);
    for (i = 0; i < 62; i++) {
        g_container_types[i].capacity = (unsigned char)(1 + t_rand_n(16)); g_container_types[i].kind = (unsigned char)t_rand_n(8);
        g_container_types[i].max_weight = (unsigned char)t_rand_n(80); P32_SET(g_container_types[i].slots, slots[i]);
        for (k = 0; k < 16; k++) slots[i][k] = (short)(t_rand_n(3) ? -1 : (int)t_rand_n(NT));
        weights[i] = (int)t_rand_n(200);
    }
    for (i = 0; i < 4; i++) {
        unsigned char *r = (unsigned char *)&g_party[i];
        for (k = 0; k < (int)sizeof g_party[i]; k++) r[k] = (unsigned char)t_rand();
        for (k = 0; k < 21; k++) g_party[i].inv[k] = (short)(t_rand_n(4) ? (int)t_rand_n(NT) : -1);
        g_party[i].cls[0] = (signed char)t_rand_n(6); g_party[i].cls[1] = (signed char)(t_rand_n(2) ? CLASS_NONE : t_rand_n(6));
        ring_worn[i] = (int)t_rand_n(2); caster[i] = (int)t_rand_n(3);
        g_party[i].level[0] = (short)t_rand_n(20); g_party[i].level[1] = (short)t_rand_n(20); g_party[i].level[2] = (short)t_rand_n(20);
        g_party[i].ability[ABIL_INT][AB_CUR] = (unsigned char)(3 + t_rand_n(10));
        for (k = 0; k < 8; k++) has_class[i][k] = (int)t_rand_n(2);
    }
    for (i = 0; i < 13; i++) g_mage_max_spells_by_int[i] = (unsigned char)(1 + t_rand_n(10));
    g_missile_count = (int)t_rand_n(150);
    for (i = 0; i < 150; i++) g_missiles[i].owner = t_rand_n(8);
    g_level_header.n_floor_items = (short)t_rand_n(300);
    for (i = 0; i < 300; i++) g_floor_items[i].owner = t_rand_n(8);
    lg[0] = 0;
}
static unsigned long state_crc(void)
{
    unsigned long c = t_crc(0, g_party, sizeof g_party);
    c = t_crc(c, slots, sizeof slots); c = t_crc(c, g_missiles, sizeof g_missiles);
    return t_crc(c, g_floor_items, sizeof g_floor_items);
}
static unsigned long cc;
static void rep(const char *tag, int n, int shown, int r)
{
    unsigned long s = state_crc();
    cc = t_crc(t_crc_long(t_crc_long(cc, r), (long)s), lg, strlen(lg));
    if (n < shown) t_line("%s.%d -> %d state=%08lx%s", tag, n, r, s, lg);
}

int main(void)
{
    int n, m, a, b, r, lvl, idx;
    t_seed(4404);

    /* member_insert_quest_piece: the slot item 0x35 and the pieces 0x61 .. 0x64 around their bounds */
    {
        static const int S[] = { 0x35, 0x34, 0x36, -1 }, H[] = { 0x60, 0x61, 0x62, 0x64, 0x65, -1 };
        for (a = 0; a < 4; a++) for (b = 0; b < 6; b++) { make_world(); r = member_insert_quest_piece(S[a], H[b]); t_line("piece.%d.%d slot %d held %d", a, b, S[a], H[b]); rep("piece", 0, 1, r); }
    }
    /* member_slot_store, member_equipment_changed */
    for (n = 0; n < 200; n++) {
        make_world(); m = (int)t_rand_n(4); a = (int)t_rand_n(21); b = t_rand_n(5) ? (int)t_rand_n(NT) : (t_rand_n(2) ? -1 : 0x67);
        member_slot_store(m, a, b, (int)t_rand_n(2)); rep("store", n, 20, 0);
    }
    for (n = 0; n < 200; n++) {
        make_world(); m = (int)t_rand_n(4);
        if (n % 4 == 1) g_party[m].inv[SLOT_HAND0] = 0x67;
        if (n % 4 == 2) g_party[m].inv[SLOT_HAND1] = 0x67;
        g_party[m].effects = (int)t_rand();
        member_equipment_changed(m, n % 3 == 0 ? 1 : (int)t_rand_n(2) * 2); rep("equip", n, 30, g_party[m].effects);
    }
    /* member_doll_slot_for_item */
    for (n = 0; n < 400; n++) {
        make_world(); m = (int)t_rand_n(4); a = (int)t_rand_n(NT);
        if (n % 5 == 0) items[a].cls = ITEM_CLASS_ARMOUR;
        if (n % 10 == 0) { g_party[m].cls[0] = CLASS_MAGE; g_party[m].cls[1] = CLASS_NONE; }
        r = member_doll_slot_for_item(m, a, n % 2 ? 0x28 : 0x29); rep("doll", n, 40, r);
    }
    /* container_window_accepts */
    for (n = 0; n < 600; n++) {
        make_world(); a = (int)t_rand_n(8); b = t_rand_n(6) ? (int)t_rand_n(NT) : -1;
        if (n % 7 == 0 && b != -1) { items[b].cls = ITEM_CLASS_CONTAINER; if (n % 2) g_container_types[(int)items[b].sub].kind = (unsigned char)a; }
        r = container_window_accepts(a, b); rep("accepts", n, 40, r);
    }
    /* container_exchange_fits, container_slot_store */
    for (n = 0; n < 400; n++) {
        int t, ci, old, held;
        make_world(); t = (int)t_rand_n(62); ci = (int)t_rand_n(NT); old = t_rand_n(3) ? (int)t_rand_n(NT) : -1; held = t_rand_n(3) ? (int)t_rand_n(NT) : -1;
        if (n % 5 == 0 && old != -1) items[old].cls = ITEM_CLASS_CONTAINER;
        if (n % 5 == 1 && held != -1) items[held].cls = ITEM_CLASS_CONTAINER;
        r = container_exchange_fits(t, ci, old, held); rep("fits", n, 40, r);
        if (r) { int idf = (int)t_rand_n(2), sl = (int)t_rand_n(g_container_types[t].capacity); /* lane 5.E: drawn in the order the original compiler evaluates the arguments (right to left) */ container_slot_store(t, sl, held, idf); rep("cstore", n, 10, 0); }
    }
    /* container_put_slot: every kind, items of every class, the scroll case's refused items, full containers, item -1 */
    for (n = 0; n < 600; n++) {
        static const int SPECIAL[] = { 0x50, 0x114, 0x115, 0x128, -1 };
        int t, item;
        make_world(); t = (int)t_rand_n(62); item = n % 6 == 5 ? SPECIAL[(n / 6) % 5] : (int)t_rand_n(NT);
        if (n % 4 == 0) g_container_types[t].kind = CONTAINER_KIND_SCROLLS;
        if (n % 9 == 0 && item != -1) items[item % NT].cls = ITEM_CLASS_CONTAINER;
        if (n % 11 == 0) { int q; for (q = 0; q < 16; q++) slots[t][q] = 1; }
        r = container_put_slot(t, item); rep("put", n, 40, r);
    }
    /* member_scribe_check, member_learn_spell: the mage scrolls 167 .. 201 */
    for (n = 0; n < 35 * 6; n++) {
        int sc = 167 + n % 35, k;
        make_world(); m = (int)t_rand_n(4); lvl = idx = -1;
        for (k = 0; k < 6; k++) { int j; for (j = 0; j < 10; j++) g_party[m].mage_spell[k][j].memorised = (unsigned char)(t_rand_n(3) ? 0xf : t_rand_n(4)); }
        r = member_scribe_check(m, sc, &lvl, &idx); cl(" level=%d index=%d", lvl, idx, 0);
        if (r == SCRIBE_NEW) member_learn_spell(m, lvl, idx);
        rep("scribe", n, 40, r);
    }
    /* party_members_swap */
    for (n = 0; n < 40; n++) {
        make_world(); a = (int)t_rand_n(4); b = (a + 1 + (int)t_rand_n(3)) % 4;
        party_members_swap(a, b); rep("swap", n, 12, a * 4 + b);
    }
    /* view_fog_limit_for */
    for (a = 0; a < 300; a += 7) for (b = 0; b <= 0x80; b += 16) { r = view_fog_limit_for(a, b); cc = t_crc_long(cc, r); if (b == 0x80) t_line("fog.%d.%d -> %d", a, b, r); }

    /* hand-computed values */
    t_check("fog 110 / 0x80", view_fog_limit_for(110, 0x80), 110);
    t_check("fog 110 / 0", view_fog_limit_for(110, 0), 128);
    t_check("fog 0 / 0x40", view_fog_limit_for(0, 0x40), 64);
    t_check("fog 200 / 0x80 (a negative quotient truncates)", view_fog_limit_for(200, 0x80), 199);
    make_world(); g_party[1].ability[ABIL_INT][AB_CUR] = 9; g_mage_max_spells_by_int[9] = 3;
    { int k; for (k = 0; k < 10; k++) g_party[1].mage_spell[2][k].memorised = 0xf; }
    t_check("scribe 185: new", member_scribe_check(1, 185, &lvl, &idx), SCRIBE_NEW); t_check("scribe 185: level 2", lvl, 2); t_check("scribe 185: index 5", idx, 5);
    member_learn_spell(1, 2, 5); t_check("learned: memorised 0", g_party[1].mage_spell[2][5].memorised, 0); t_check("learned: casts 0", g_party[1].mage_spell[2][5].left, 0);
    t_check("scribe 185 again: known", member_scribe_check(1, 185, &lvl, &idx), SCRIBE_KNOWN);
    g_party[1].mage_spell[2][0].memorised = 1; g_party[1].mage_spell[2][1].memorised = 1;
    t_check("scribe 180: book full", member_scribe_check(1, 180, &lvl, &idx), SCRIBE_NOT_UNDERSTOOD);
    make_world(); items[7].cls = ITEM_CLASS_HELM; t_check("helm to the head", member_doll_slot_for_item(0, 7, 0x10), SLOT_HEAD);
    items[7].cls = ITEM_CLASS_RING; t_check("ring at 0x28: ring 0", member_doll_slot_for_item(0, 7, 0x28), SLOT_RING0); t_check("ring at 0x29: ring 1", member_doll_slot_for_item(0, 7, 0x29), SLOT_RING1);
    items[7].cls = ITEM_CLASS_KEY; t_check("key at the top: key slot", member_doll_slot_for_item(0, 7, 0), SLOT_KEY); t_check("key below: off hand", member_doll_slot_for_item(0, 7, 0x30), SLOT_HAND1);
    items[7].cls = ITEM_CLASS_ARMOUR; g_party[0].cls[0] = CLASS_MAGE; g_party[0].cls[1] = CLASS_NONE; t_check("armour: a pure mage refused", member_doll_slot_for_item(0, 7, 0), -1);
    items[7].cls = ITEM_CLASS_SCROLL; t_check("scroll case takes a scroll", container_window_accepts(CONTAINER_KIND_SCROLLS, 7), 1);
    items[7].cls = ITEM_CLASS_KEY; t_check("scroll case refuses a key", container_window_accepts(CONTAINER_KIND_SCROLLS, 7), 0);
    t_check("an empty hand is always taken", container_window_accepts(0, -1), 1);
    items[7].cls = 0; items[7].grip = 2; t_check("kind 1 refuses a two-handed item", container_window_accepts(1, 7), 0); t_check("kind 2 takes it", container_window_accepts(2, 7), 1);
    make_world(); g_container_types[5].kind = CONTAINER_KIND_SCROLLS; g_container_types[5].capacity = 4; g_container_types[5].max_weight = 100; weights[5] = 0; items[5].weight = 0;
    slots[5][0] = 1; slots[5][1] = -1; items[9].cls = ITEM_CLASS_SCROLL; items[9].grip = 0; items[9].weight = 10;
    t_check("a scroll into a scroll case: the first free slot", container_put_slot(5, 9), 1);
    t_check("item 0x114 refused by the scroll case", container_put_slot(5, 0x114), -1);
    items[9].weight = 201; t_check("over the weight limit", container_put_slot(5, 9), -1);
    t_check("piece 0x62 into 0x35", member_insert_quest_piece(0x35, 0x62), 1); t_check("0x65 is no piece", member_insert_quest_piece(0x35, 0x65), 0);
    make_world(); g_missile_count = 2; g_missiles[0].owner = 1; g_missiles[1].owner = 3; g_level_header.n_floor_items = 1; g_floor_items[0].owner = 3;
    strcpy(g_party[1].name, "ONE"); strcpy(g_party[3].name, "THREE"); party_members_swap(1, 3);
    t_check("swap: names", strcmp(g_party[1].name, "THREE") == 0 && strcmp(g_party[3].name, "ONE") == 0, 1);
    t_check("swap: missile owners", g_missiles[0].owner * 10 + g_missiles[1].owner, 31); t_check("swap: floor owner", g_floor_items[0].owner, 1);
    t_line("invr.crc=%08lx", cc);
    return t_done();
}
