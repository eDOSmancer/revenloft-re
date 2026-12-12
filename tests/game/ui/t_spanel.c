/* Class 3 unit test, CODE.2: the party panel / projectile module m32e40 (spell list panels, class icons, missiles and
   thrown items), from the unmodified object build/CODE2/cc/M32E40.OBJ (docs/REFACTOR.md 5.5, class 3 technique).
   Everything the module calls (movement, missile hits, drawing, text, resources, spell casting, the clock, messages,
   the slot-identified bits, floor items, the sound queue) is a driver-side fake that logs its arguments (tests/include/lg.h)
   and returns scripted values; the game state the functions read (party records, level header, item table, map, floor
   items, the panel arrays) is a fixture set through data stubs.  Per case the output is the function's result, the state it
   changed, the ordered call log, and "nothing else changed": the CRC of every object the fixture knows, except the
   objects the function may write.
   Found: spellpanel_click does not bound n from below: a click with x < 0x136, or x = 0x147 - 1 .. 0x135 outside the level tabs, in a spell row computes n = (x - 0x147) / 11 + top < 0 and
   reads the spell list line before g_spell_list and writes through its garbage member / level fields (it ran into the map here); the test avoids those x outside the arrow row.
   covers: party_class_level missile_step hud_draw_caster_icon spellpanel_draw spellpanel_build_list spellpanel_toggle spellpanel_click member_give_item thrown_item_step thrown_item_launch thrown_item_throw */
/* branch-review: spellpanel_draw CODE2 (4.G3)
 *   source: src/game/ui/spellpanel.c at phase3; case ids of tests/expected/code2/spanel.txt (32 lines `spellpanel_draw s=.. flip=.. count=..
 *   busy=.. page=..` with the call log: side, copy to the screen, 3 lines from 0 or 9 lines from 3, busy, page, spell level 0 / 2)
 *   if#1    !panel: taken spellpanel_draw (s=0: the left column); not taken spellpanel_draw (s=1)
 *   loop#1  k < SPELLPANEL_VISIBLE: exit at the bound spellpanel_draw (count=9: six lines from line 3); early exit below
 *   if#2    first_shown + k == count (break): taken spellpanel_draw (count=3: three lines); not taken spellpanel_draw (count=9)
 *   if#3    g_spellpanel_busy_until[panel]: taken spellpanel_draw (busy=1: every line greyed); not taken spellpanel_draw (busy=0)
 *   if#4    the line's flag clear (a mage spell): taken spellpanel_draw (busy=0: lines 0, 3, 6 .. in tint 3); not taken spellpanel_draw (busy=0: the other lines)
 *   if#5    copy_to_screen: taken spellpanel_draw (flip=1: gfx_page_copy_region); not taken spellpanel_draw (flip=0)
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
/* branch-review: missile_step CODE2 (4.S4)
 *   source: src/game/ui/spellpanel.c at phase3; case ids of tests/expected/code2/spanel.txt (missile_step flag x stand x
 *           hit_mon; missile_step bits-in: the state bits against the others)
 *   if#1    move_can_stand_at(...) == 0: taken missile_step (stand=0); not taken missile_step (stand=1)
 *   if#2    hits_party (hurt the party): taken missile_step (flag=1 stand=0); not taken missile_step (flag=0 stand=0)
 *   if#3    hits_party (state 1): taken missile_step (flag=1 stand=0 hit_mon=1: bits fffb); not taken missile_step (flag=0
 *           stand=0 hit_mon=1: bits fff9)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: thrown_item_step CODE2 (4.S4)
 *   source: src/game/ui/spellpanel.c at phase3; case ids of tests/expected/code2/spanel.txt (step type=41 57 58 59 5a 20 x
 *           flag x timer x busy x st x stand x hit x wall: the per-type sweep CRC lines and every 37th case shown)
 *   if#1    item->timer: taken step (timer=7 before, shown timer=6); not taken step (timer=0)
 *   if#2    move_can_stand_at(...) == 0: taken step (stand=0); not taken step (stand=1)
 *   if#3    from_world_step && type != dagger && type != axe: all step (type=41 flag=1); flag=0 step (flag=0); dagger step
 *           (type=59 flag=1); axe step (type=57 flag=1)
 *   if#4    item->busy: taken step (busy=1); not taken step (busy=0)
 *   if#5    hit: taken step (busy=1 hit=0: missile_hit_monsters 0); not taken step (busy=1 hit=1)
 *   if#6    the cell's wall bit: taken step (wall=1); not taken step (wall=0)
 *   if#7    (from_world_step || hit) && type == ITEM_FIERY_OIL: flag step (type=41 flag=1), hit step (type=41 flag=0
 *           busy=1), oil false step (type=20); neither step (type=41 flag=0 busy=0)
 *   if#8    (type == 0x58 || type == 0x5a) && hit && st == 1: 0x58 step (type=58), 0x5a step (type=5a), other step
 *           (type=41); hit false step (type=58 busy=0); st step (st=0, 2)
 *   if#9    (type == dagger || type == axe) && !busy: dagger step (type=59), axe step (type=57), other step (type=41);
 *           busy step (type=57 busy=1 stand=1)
 *   if#10   item->st: taken step (type=57 st=1, 2: turns around); not taken step (type=57 st=0: given back)
 *   if#11   facing >= DEG_360: taken step (type=57 st=2: dir 280 + 180 ...); not taken step (st=1)
 *   if#12   item->timer < 0: taken step (weights 23 + 7 * st over 30: negative range); not taken step
 *   mutate-branches: 21 of 21 killed (CONFIG=reference)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 21 of 21 killed (CONFIG=modular)
 */
/* branch-review: thrown_item_launch CODE2 (4.S4)
 *   source: src/game/ui/spellpanel.c at phase3; case ids of tests/expected/code2/spanel.txt (launch it who ang flag nfloor0
 *           near: 18 items x 12; launch sweep crc; throw k: through thrown_item_throw)
 *   if#1    n_floor_items == FLOOR_ITEM_MAX: taken launch (nfloor0=300); not taken launch (nfloor0=2)
 *   if#2    item == dagger || item == axe: dagger launch (it=59), axe launch (it=57); neither launch (it=23)
 *   if#3    thrower != -1: taken launch (who=0, who=1); not taken launch (who=-1)
 *   if#9    range < 0: taken launch (weights 31 .. 69 of the driver's table: 30 - weight rounded to tens below 0); not taken
 *           launch (weight 0 .. 29)
 *   if#4    class arrow || class bullet: arrow launch (table class 0xf), bullet launch (class 0xd); neither launch (class 3)
 *   if#5    angle >= DEG_360: taken launch (ang 344 .. 359 + 0x16); not taken launch (ang=0)
 *   if#6    the reversed-sprite items (8 operands + class arrow): launch (it=24, 25, f4, f7, 2a, 100, 101, 65, 69; class
 *           0xf); none launch (it=41, 57, f8)
 *   loop#1  do ... while (flying): exit at the flying bit launch (near=2: the step ends it); early exits below
 *   if#7    !move_point_near_party(...): taken launch (near=0); not taken launch (near=1, 2)
 *   if#8    thrown_item_step(...) == 1: taken launch (an item that ends at once: n back to nfloor0); not taken launch
 *   mutate-branches: 21 of 21 killed (CONFIG=reference)
 *   4.G3: g_level_header and g_snd_base_world are members of g_world_data (gd->level_header, gd->snd_base_world;
 *         include/c2state.h): no -oa memory nodes, other registers and addressing; the text is otherwise as lane
 *         4.S4 left it, the branches are those above (rule 2a)
 *   mutate-branches: 21 of 21 killed (CONFIG=modular)
 *   4.G3: (the second change) g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory
 *         node, other registers and addressing; the text is otherwise as the g_world_data change left it, the
 *         branches are those above (rule 2a)
 *   mutate-branches: 21 of 21 killed (CONFIG=modular; the code after the g_world_data change)
 */
/* branch-review: spellpanel_build_list CODE2 (4.S4)
 *   source: src/game/ui/spellpanel.c at phase3; case ids of tests/expected/code2/spanel.txt (build_list m=0..3 lvl=0..2 x
 *           armour x elven chain x race 2 / 5; cells 0xf every third mage / every second priest spell, left 0..3)
 *   if#1    party_wears_body_armour(member): taken build_list (armour=1); not taken build_list (armour=0)
 *   if#2    race != RACE_ELF || !item_is_elven_chain(armour): race build_list (armour=1 race=2); chain build_list (armour=1
 *           elven=0 race=5); neither build_list (armour=1 elven=1 race=5)
 *   loop#1  k < SPELLS_PER_LEVEL: exit at the bound build_list; no early exit
 *   if#3    mage_allowed && memorised != 0xf: both build_list (armour=0); mage not allowed build_list (armour=1 race=2);
 *           not known build_list (cells 0, 3, 6, 9)
 *   loop#2  copies (mage) down to 0: exit build_list (left 0 .. 3); runs build_list (left 1 .. 3)
 *   if#4    priest memorised != 0xf: taken build_list (even cells); not taken build_list (odd cells)
 *   loop#3  copies (priest) down to 0: exit build_list (left 1 .. 3); runs build_list
 *   mutate-branches: 11 of 11 killed (CONFIG=reference)
 */
/* branch-review: spellpanel_click CODE2 (4.S4)
 *   source: src/game/ui/spellpanel.c at phase3; case ids of tests/expected/code2/spanel.txt (click s x y v: both panels x 8
 *           rows x 9 columns x three list states; click cast result kind dead busy0: a spell line with each cast result)
 *   if#1    !panel: taken click (s=0); not taken click (s=1)
 *   if#2    member status >= MEMBER_DEAD: taken click (cast ... dead=1); not taken click (s=0 x=146)
 *   if#3    the panel busy: taken click (cast ... busy0=1); not taken click (s=0 x=146)
 *   if#4    col0 <= col && col0 + 6 >= col (scroll strip): both click (s=0 y=2, 8; s=1 y=213, 219); col < col0 click
 *           (s=0 y=0); col > col0 + 6 click (s=0 y=9; s=1 y=220)
 *   if#5    row <= 0x15f: taken click (x=146, 15f: up); not taken click (x=160: down)
 *   if#6    first_shown > 0: taken click (v=1, v=2: first 6); not taken click (v=0)
 *   if#7    first_shown + 6 < count: taken click (x=160 v=1: 6 + 6 < 20); not taken click (x=160 v=0: 0 + 6 >= 4)
 *   if#8    0x136 <= row <= 0x146 (level tabs): taken click (x=136, 146); row below click (x=147 ..); row above unreached
 *           (row < 0x136 outside the strip is the unbounded line of B500, not probed)
 *   if#9    line >= count: taken click (v=0 x=17a: line 5 of 4); not taken click (x=147, 160)
 *   if#10   result == 1: taken click (cast result=1); not taken click (cast result=0)
 *   if#11   kind == 0 (used up, cast): taken click (cast result=1 kind=0); not taken click (cast result=1 kind=1)
 *   if#12   result == 0: taken click (cast result=0); not taken click (cast result=-2)
 *   if#13   kind == 0 (used up, failed): taken click (cast result=0 kind=0); not taken click (cast result=0 kind=1)
 *   if#14   result == -2: taken click (cast result=-2); not taken click (cast result=5, -1)
 *   unreached: line < 0 (a row 0x147 - 1 .. 0x135 or below 0x136 outside the strip) - B500, the line before the list,
 *           pinned (the rewrite keeps the index unchecked)
 *   mutate-branches: 16 of 16 killed (CONFIG=reference)
 *   4.A1: pnl->spellpanel_member[panel], pnl->spellpanel_busy_until[panel], pnl->spellpanel_open[panel]: members of
 *         g_panels (include/c2state.h; the original's g_spellpanel_member, g_spellpanel_busy_until,
 *         g_spellpanel_open and their _1 objects, read through array views), no -oa memory nodes: other registers
 *         and addressing; the text is otherwise as the earlier lanes left it, the branches are those above (rule 2a)
 *   mutate-branches: 16 of 16 killed (CONFIG=modular)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "state.h"
#include "lg.h"
#include "records.h"
#include "world.h"
#include "codes.h"

extern int party_class_level(int cls, int i);
extern void missile_step(void *p, int flag), hud_draw_caster_icon(int i, int c), spellpanel_draw(int s, int flip), spellpanel_build_list(int m, int lvl);
extern void spellpanel_toggle(int i), spellpanel_click(int s, int x, int y), member_give_item(int item, int b, int i);
extern int thrown_item_step(void *p, int flag);
extern void thrown_item_launch(int it, int flag, int ang, int who, int x, int y), thrown_item_throw(int a, int b, int dir, int who);

extern struct party_member g_party[4];
extern int g_res_base_hud, g_palette_set, g_draw_page, g_party_facing, g_party_x, g_party_y, g_snd_base_world;
extern unsigned char g_status_tint_0_2[768], g_status_tint_3[256], g_portrait_dirty[6];   /* lane 4.A1: the four flags and the two bytes behind them (g_panels) */
T_STATEDEF4 unsigned char g_spellpanel_open[2];   /* the two panels' flags, indexed by panel: defined here with their full size (as a data stub the flag is
   one byte, and the second panel's lands in whatever stub follows it - step 3.10) */
extern int g_spellpanel_member[2], g_spellpanel_count[2], g_spellpanel_busy_until[2];
extern char g_text_buf[200];
extern unsigned short g_level_map[128 * 128];
extern char g_spell_list[33];                   /* 2 panels of 90 lines of 0x22 bytes, then the six KB tail of the module's bss */
extern unsigned char g_spell_list_tail[6095];

struct fo { int x, y, dir; short cell, item, z, pw; unsigned short fb; };      /* 22 bytes: g_floor_items */
extern struct fo g_floor_items[300];
struct prj { int row, col, dir; short s; unsigned short type; short pad; short timer; unsigned short bits; };   /* 22 bytes, thrown objects */

/* ---- scripted values for the fakes */
static int sc_vec_da, sc_vec_db, sc_stand, sc_hit_mon, sc_clock, sc_cast, sc_armour, sc_elven, sc_near, sc_status_icon;
static int sc_near_n;
static const char *tintname(const unsigned char *p)
{
    static char b[24];
    if (p == 0) return "0";
    if (p >= g_status_tint_0_2 && p < g_status_tint_0_2 + 768) { sprintf(b, "t02+%d", (int)(p - g_status_tint_0_2)); return b; }
    if (p == g_status_tint_3) return "t3";
    return "?";
}
void move_step_vector(int *da, int *db, int a, int dir) { lg("move_step_vector", 2, a, dir); *da = sc_vec_da; *db = sc_vec_db; }
void missile_hit_party(void *p, int a) { lg("missile_hit_party", 1, a); }
int missile_hit_monsters(void *p, int a) { lg("missile_hit_monsters", 1, a); return sc_hit_mon; }
void missile_play_sound(void *p) { lg("missile_play_sound", 0); }
short move_can_stand_at(int r, int c, int a) { lg("move_can_stand_at", 3, r, c, a); return (short)sc_stand; }
void gfx_draw_res_remap(int a, int b, int c, int d, int e, void *f) { lg("gfx_draw_res_remap", 6, a, b, c, d, e, (int)strcmp(tintname((unsigned char *)f), "?")); lg_s(" tint", tintname((unsigned char *)f)); }
int party_status_icon(int w) { lg("party_status_icon", 1, w); return sc_status_icon; }
void gfx_draw_resource_picture(int a, int b, int c, int d) { lg("gfx_draw_resource_picture", 4, a, b, c, d); }
void gfx_draw_res(int a, int b, int c, int d, int e) { lg("gfx_draw_res", 5, a, b, c, d, e); }
void text_set_colour(unsigned char *p) { lg_s("text_set_colour", tintname(p)); }
void text_draw_at(int a, int b, char *s, int c) { char t[48]; sprintf(t, "%d,%d,%d:%s", a, b, c, s); lg_s("text_draw_at", t); }
void gfx_page_copy_region(int a, int b, int c, int d, int e) { lg("gfx_page_copy_region", 5, a, b, c, d, e); }
int party_wears_body_armour(int m) { lg("party_wears_body_armour", 1, m); return sc_armour; }
int item_is_elven_chain(int it) { lg("item_is_elven_chain", 1, it); return sc_elven; }
void res_string_get(char *d, int id) { lg("res_string_get", 1, id); sprintf(d, "S%d", id); }
int spell_cast(int sp, int who) { lg("spell_cast", 2, sp, who); return sc_cast; }
int clock_game_ticks(void) { return sc_clock; }
void hud_msg_post(char *s) { lg_s("hud_msg_post", s); }
void party_set_slot_identified(int a, int b, int c) { lg("party_set_slot_identified", 3, a, b, c); }
void floor_item_drop(int a, int b, int c, int d, int e, int f, int g) { lg("floor_item_drop", 7, a, b, c, d, e, f, g); }
void party_break_invisibility(int w) { lg("party_break_invisibility", 1, w); }
void missile_launch(int a, int b, int c, int d, int e) { lg("missile_launch", 5, a, b, c, d, e); }
int move_point_near_party(unsigned x, unsigned y) { int r = sc_near_n-- > 0; lg("move_point_near_party", 3, (int)x, (int)y, r); return r; }
void snd_sfx_queue(int a, int b, int c, int d) { lg("snd_sfx_queue", 4, a, b, c, d); }

/* ---- the state the functions can touch, and the CRC of the rest */
static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long parts[16], oldparts[16];
static unsigned long world_crc(const t_span *ex, int n)
{
    unsigned long c = 0; int q = 0;
    parts[q] = t_crc_except(g_party, g_party + 4, ex, n); c ^= parts[q]; q++;
    parts[q] = t_crc_except(&g_level_header, &g_level_header + 1, ex, n); c ^= parts[q] * 3; q++;
    parts[q] = t_crc_except(g_floor_items, g_floor_items + 300, ex, n); c ^= parts[q] * 5; q++;
    parts[q] = t_crc_except(g_portrait_dirty, g_portrait_dirty + 6, ex, n); c ^= parts[q] * 7; q++;
    parts[q] = t_crc_except(g_spellpanel_open, g_spellpanel_open + 2, ex, n); c ^= parts[q] * 9; q++;
    parts[q] = t_crc_except(g_spellpanel_member, g_spellpanel_member + 2, ex, n); c ^= parts[q] * 11; q++;
    parts[q] = t_crc_except(g_spellpanel_count, g_spellpanel_count + 2, ex, n); c ^= parts[q] * 13; q++;
    parts[q] = t_crc_except(g_spellpanel_busy_until, g_spellpanel_busy_until + 2, ex, n); c ^= parts[q] * 15; q++;
    parts[q] = t_crc_except(g_level_map, g_level_map + 128 * 128, ex, n); c ^= parts[q] * 17; q++;
    parts[q] = t_crc_except(dlo, dhi, ex, n); c ^= parts[q] * 19; q++;
    parts[q] = t_crc_except(blo, bhi, ex, n); c ^= parts[q] * 21; q++;
    parts[q] = t_crc_except(&g_party_x, &g_party_x + 2, ex, n); c ^= parts[q] * 23; q++;
    parts[q] = t_crc_except(&g_palette_set, &g_palette_set + 1, ex, n); c ^= parts[q] * 25; q++;
    return c;
}
static unsigned long logcrc(void)
{
    unsigned long c = 0; int k;
    for (k = 0; k < lg_n && k < LG_MAX; k++) c = t_crc(c, lg_text[k], strlen(lg_text[k]));
    return t_crc_long(c, lg_n);
}
static void keepparts(void) { memcpy(oldparts, parts, sizeof parts); }
static void dumpc(const char *id) { if (lg_n > 12) { t_line("%s calls=%d crc=%08lx first=%.30s last=%.30s", id, lg_n, logcrc(), lg_text[0], lg_text[(lg_n < LG_MAX ? lg_n : LG_MAX) - 1]); lg_reset(); } else lg_dump(id); }
static unsigned long wc0(const t_span *ex, int n) { unsigned long c = world_crc(ex, n); keepparts(); return c; }
/* short check: the function changed nothing outside ex */
static void same(const char *id, unsigned long before, const t_span *ex, int n)
{
    unsigned long after = world_crc(ex, n); int q;
    if (before != after) { t_line("%s: STATE CHANGED OUTSIDE THE WRITE SET (parts:", id); for (q = 0; q < 13; q++) if (parts[q] != oldparts[q]) t_line("   part %d", q); t_fails++; }
}

static void reset(void)
{
    int k;
    memset(g_party, 0, sizeof g_party); memset(&g_level_header, 0, sizeof g_level_header); memset(g_floor_items, 0, sizeof g_floor_items);
    memset(g_portrait_dirty, 0, 6); memset(g_spellpanel_open, 0, 2); memset(g_spellpanel_member, 0, 8); memset(g_spellpanel_count, 0, 8); memset(g_spellpanel_busy_until, 0, 8);
    memset(g_level_map, 0, sizeof g_level_map); memset(g_spell_list, 0, 6128);
    for (k = 0; k < 4; k++) memset(g_party[k].inv, 0xff, sizeof g_party[k].inv);
    g_res_base_hud = 100; g_palette_set = 3; g_draw_page = 1; g_party_facing = 90; g_party_x = 0x00050000 + 0x1234; g_party_y = 0x00070000 + 0x4321; g_snd_base_world = 1000;
    lg_reset(); sc_vec_da = sc_vec_db = 0; sc_stand = 1; sc_hit_mon = 0; sc_clock = 5000; sc_cast = 1; sc_armour = 0; sc_elven = 0; sc_near = 1; sc_near_n = 3; sc_status_icon = 7;
    g_level_header.width = 40;
}
static void showp(const char *id, const struct prj *p)
{
    t_line("%s: row=%08x col=%08x dir=%d s=%d type=%x timer=%d bits=%04x lo=%d face=%d mid=%d busy=%d side=%d owner=%d st=%d", id, p->row, p->col, p->dir, p->s, p->type, p->timer, p->bits,
           p->bits & 7, (p->bits >> 3) & 7, (p->bits >> 6) & 7, (p->bits >> 9) & 1, (p->bits >> 10) & 1, (p->bits >> 11) & 7, (p->bits >> 14) & 3);
}

int main(void)
{
    int i, j, k, m, a, b, c, r, s, n, x, y, lvl; char id[100]; unsigned long before; t_span ex[8]; unsigned long crc;
    t_check("region m32e40.data", t_region("m32e40.data", &dlo, &dhi), 1);
    if (!t_region("m32e40.bss", &blo, &bhi)) blo = bhi = 0;
    t_stub_counting = 1;

    /* ---- party_class_level: every class value over the three slots, member 0..3 */
    reset(); crc = 0; n = 0;
    for (a = -1; a <= 5; a++) for (b = -1; b <= 5; b++) for (c = -1; c <= 5; c += 2) {
        for (i = 0; i < 4; i++) {
            g_party[i].cls[0] = (signed char)a; g_party[i].cls[1] = (signed char)b; g_party[i].cls[2] = (signed char)c;
            g_party[i].level[0] = (short)(10 + i); g_party[i].level[1] = (short)(20 + i); g_party[i].level[2] = (short)(30 + i);
        }
        before = wc0(0, 0);
        for (i = 0; i < 4; i++) for (k = -1; k <= 6; k++) { r = party_class_level(k, i); crc = t_crc_long(crc, r); n += r; }
        same("party_class_level", before, 0, 0);
    }
    t_line("party_class_level sweep crc=%08lx sum=%d", crc, n);
    g_party[2].cls[0] = 1; g_party[2].cls[1] = 2; g_party[2].cls[2] = 1; g_party[2].level[0] = 4; g_party[2].level[1] = 5; g_party[2].level[2] = 6;
    t_line("party_class_level first match wins: cls 1 -> %d, cls 2 -> %d, cls 3 -> %d", party_class_level(1, 2), party_class_level(2, 2), party_class_level(3, 2));

    /* ---- hud_draw_caster_icon: status empty bit, caster value, member, tint row */
    for (i = 0; i < 4; i++) for (k = 0; k < 2; k++) for (a = 0; a <= 5; a++) for (c = 0; c < 4; c += 3) {
        reset(); g_party[i].status = (unsigned short)(k ? 0x8000 : 0x4000 * (a & 1)); g_party[i].caster = (unsigned char)a; before = wc0(0, 0);
        hud_draw_caster_icon(i, c); sprintf(id, "caster_icon i=%d st=%04x caster=%d c=%d", i, g_party[i].status, a, c); dumpc(id); same(id, before, 0, 0);
    }

    /* ---- missile_step */
    for (k = 0; k < 8; k++) {
        struct prj p; int flag = k & 1;
        reset(); sc_stand = (k >> 1) & 1; sc_hit_mon = (k >> 2) & 1; sc_vec_da = 0x00018000; sc_vec_db = -0x00004000; memset(&p, 0, sizeof p); p.row = 0x00030000 + 0x2000; p.col = 0x00050000 + 0x1000; p.dir = 45; p.bits = 0xffff; p.s = 99;
        ex[0].p = &p; ex[0].n = sizeof p; before = wc0(ex, 0);
        missile_step(&p, flag); sprintf(id, "missile_step flag=%d stand=%d hit_mon=%d", flag, sc_stand, sc_hit_mon); showp(id, &p); dumpc("   log"); same(id, before, 0, 0);
    }
    /* the module's own type: mode bits unaffected by the other bits */
    for (k = 0; k < 4; k++) { struct prj p; reset(); sc_stand = 0; sc_hit_mon = k & 1; memset(&p, 0, sizeof p); p.bits = (unsigned short)(k & 2 ? 0x0001 : 0x0006);
        missile_step(&p, 0); sprintf(id, "missile_step bits-in=%04x hit_mon=%d", (k & 2) ? 1 : 6, sc_hit_mon); showp(id, &p); }

    /* ---- spellpanel_build_list: member m, level, armour / race / elven chain, spells */
    for (k = 0; k < 24; k++) {
        m = k & 3; lvl = (k >> 2) % 3; reset();
        sc_armour = (k >> 3) & 1; sc_elven = (k >> 4) & 1;
        for (i = 0; i < 4; i++) { memset(g_party[i].mage_spell, 0xff, sizeof g_party[i].mage_spell); memset(g_party[i].priest_spell, 0xff, sizeof g_party[i].priest_spell);
            g_party[i].race = (unsigned char)((k & 2) ? 5 : 2); g_party[i].inv[SLOT_BODY] = (short)(0x40 + i); }
        for (j = 0; j < 10; j++) { g_party[m].mage_spell[lvl][j].memorised = (j % 3 == 0) ? 0xf : 1; g_party[m].mage_spell[lvl][j].left = (j % 4); g_party[m].priest_spell[lvl][j].memorised = (j % 2) ? 0xf : 2; g_party[m].priest_spell[lvl][j].left = 1 + j % 3; }
        g_spellpanel_count[m / 2] = 77;
        ex[0].p = g_spellpanel_count; ex[0].n = 8; ex[1].p = g_spell_list; ex[1].n = 6128; before = wc0(ex, 2);
        spellpanel_build_list(m, lvl);
        sprintf(id, "build_list m=%d lvl=%d armour=%d elven=%d race=%d", m, lvl, sc_armour, sc_elven, g_party[m].race);
        { int s2 = m / 2, e; char w[1200]; w[0] = 0; t_line("%s: count=%d crc=%08lx", id, g_spellpanel_count[s2], t_crc(0, g_spell_list + s2 * 0xbf4, 90 * 0x22));
          for (e = 0; e < g_spellpanel_count[s2] && e < 40; e++) { unsigned char *ln = (unsigned char *)g_spell_list + s2 * 0xbf4 + e * 0x22; sprintf(w + strlen(w), "%s/%d.%d.%d.%d ", ln, ln[30], ln[31], ln[32], ln[33]); }
          t_line("   lines %s", w); }
        dumpc("   log"); same(id, before, ex, 2);
    }

    /* ---- spellpanel_toggle */
    for (k = 0; k < 64; k++) {
        i = k & 3; reset(); g_party[i].status = (unsigned short)((k & 4) ? 0x4000 : (k & 8) ? 0x3fff : 0); g_party[i].caster = (unsigned char)((k & 16) ? 0 : 2); g_party[i].spell_level_shown = (signed char)((k >> 5) ? 1 : 0);
        g_spellpanel_open[i / 2] = (unsigned char)((k >> 5) & 1 ? 1 : 0); g_spellpanel_member[i / 2] = ((k >> 3) & 1) ? i : (i ^ 1); g_spellpanel_busy_until[i / 2] = 99;
        for (j = 0; j < 10; j++) { g_party[i].mage_spell[0][j].memorised = 1; g_party[i].mage_spell[0][j].left = 1; g_party[i].priest_spell[0][j].memorised = 0xf; }
        sc_armour = 0;
        ex[0].p = g_spellpanel_open; ex[0].n = 2; ex[1].p = g_spellpanel_member; ex[1].n = 8; ex[2].p = g_spellpanel_busy_until; ex[2].n = 8; ex[3].p = g_portrait_dirty; ex[3].n = 6;
        ex[4].p = g_spellpanel_count; ex[4].n = 8; ex[5].p = g_spell_list; ex[5].n = 6128; before = wc0(ex, 6);
        spellpanel_toggle(i); sprintf(id, "toggle i=%d st=%04x caster=%d open0=%d", i, g_party[i].status, g_party[i].caster, (k >> 5) & 1);
        t_line("%s: open=%d,%d member=%d,%d busy=%d,%d dirty=%d%d%d%d%d%d%d%d count=%d,%d", id, g_spellpanel_open[0], g_spellpanel_open[1], g_spellpanel_member[0], g_spellpanel_member[1],
               g_spellpanel_busy_until[0], g_spellpanel_busy_until[1], g_portrait_dirty[0], g_portrait_dirty[1], g_portrait_dirty[2], g_portrait_dirty[3], g_portrait_dirty[4], g_portrait_dirty[5], 0, 0,
               g_spellpanel_count[0], g_spellpanel_count[1]);
        dumpc("   log"); same(id, before, ex, 6);
    }

    /* ---- spellpanel_draw: side, flip, line count, busy, enabled flags */
    for (k = 0; k < 32; k++) {
        s = k & 1; reset(); g_spellpanel_member[s] = s ? 3 : 0; g_spellpanel_count[s] = (k & 2) ? 9 : 3; g_spellpanel_busy_until[s] = (k >> 2) & 1; g_draw_page = (k >> 3) & 1;
        g_party[g_spellpanel_member[s]].spell_level_shown = (signed char)((k >> 4) ? 2 : 0); g_party[g_spellpanel_member[s]].spell_first_shown = (unsigned char)((k & 2) ? 3 : 0);
        for (j = 0; j < 90; j++) { unsigned char *ln = (unsigned char *)g_spell_list + s * 0xbf4 + j * 0x22; sprintf((char *)ln, "SP%d_%d", s, j); ln[33] = (unsigned char)(j % 3 != 0); }
        for (j = 0; j < 4; j++) { g_party[j].caster = (unsigned char)(j + 1); g_party[j].status = 0; }
        sc_status_icon = 2;
        ex[0].p = g_spellpanel_open; ex[0].n = 2; before = wc0(ex, 1);
        spellpanel_draw(s, (k >> 1) & 1 ? 0 : 1); sprintf(id, "spellpanel_draw s=%d flip=%d count=%d busy=%d page=%d", s, !((k >> 1) & 1), g_spellpanel_count[s], g_spellpanel_busy_until[s], g_draw_page);
        t_line("%s: open=%d,%d", id, g_spellpanel_open[0], g_spellpanel_open[1]); dumpc("   log"); same(id, before, ex, 1);
    }

    /* ---- spellpanel_click: the arrows, the level tabs, a spell line with each cast result, the guards */
    {
        static const int xs[] = { 0x146, 0x15f, 0x160, 0x136, 0x146, 0x147, 0x147 + 11 * 2 + 3, 0x147 + 11 * 5 };
        static const int ys[] = { 0, 2, 8, 9, 0xd5, 0xd5 + 6, 0xd5 + 7, 40, 100 };
        int cnt = 0;
        for (s = 0; s < 2; s++) for (a = 0; a < 8; a++) for (b = 0; b < 9; b++) {
            int variant;
            for (variant = 0; variant < 3; variant++) {
                reset(); i = s ? 3 : 0; g_spellpanel_member[s] = i; g_spellpanel_count[s] = variant == 0 ? 4 : 20; g_party[i].spell_first_shown = (unsigned char)(variant == 2 ? 6 : variant == 1 ? 6 : 0);
                g_party[i].status = 0; g_party[i].spell_level_shown = 3; g_party[i].spell_first_shown = (unsigned char)(variant == 0 ? 0 : 6);
                g_spellpanel_busy_until[s] = 0; sc_cast = 1; strcpy(g_party[i].name, "HERO");
                for (j = 0; j < 90; j++) { unsigned char *ln = (unsigned char *)g_spell_list + s * 0xbf4 + j * 0x22; sprintf((char *)ln, "L%d", j); ln[30] = (unsigned char)(j % 4); ln[31] = (unsigned char)(j % 5); ln[32] = (unsigned char)i; ln[33] = (unsigned char)(j & 1); }
                for (j = 0; j < 10; j++) { g_party[i].mage_spell[0][j].memorised = 1; g_party[i].mage_spell[0][j].left = 3; g_party[i].priest_spell[0][j].memorised = 1; g_party[i].priest_spell[0][j].left = 3; }
                for (j = 0; j < 8; j++) for (k = 0; k < 10; k++) { g_party[i].mage_spell[j][k].memorised = 1; g_party[i].mage_spell[j][k].left = 3; g_party[i].priest_spell[j][k].memorised = 1; g_party[i].priest_spell[j][k].left = 3; }
                crc = 0;
                ex[0].p = g_spellpanel_open; ex[0].n = 2; ex[1].p = &g_party[i]; ex[1].n = sizeof g_party[i]; ex[2].p = g_spellpanel_busy_until; ex[2].n = 8; ex[3].p = g_spellpanel_count; ex[3].n = 8;
                ex[4].p = g_spell_list; ex[4].n = 6128; ex[5].p = g_text_buf; ex[5].n = 200; before = wc0(ex, 5);
                spellpanel_click(s, xs[a], ys[b]); cnt++;
                sprintf(id, "click s=%d x=%x y=%d v=%d", s, xs[a], ys[b], variant);
                t_line("%s: open=%d,%d first=%d level=%d busy=%d count=%d name_crc=%08lx party_crc=%08lx text=%s", id, g_spellpanel_open[0], g_spellpanel_open[1], g_party[i].spell_first_shown, g_party[i].spell_level_shown, g_spellpanel_busy_until[s], g_spellpanel_count[s],
                       t_crc(0, g_spell_list + s * 0xbf4, 90 * 0x22), t_crc(0, &g_party[i], sizeof g_party[i]), g_text_buf);
                dumpc("   log"); same(id, before, ex, 5);
            }
        }
        t_line("click grid cases=%d", cnt);
        /* a spell line: each result of the cast, mage and priest line, a dead member, a busy panel */
        for (k = 0; k < 5 * 2 * 2 * 2; k++) {
            static const int results[] = { 1, 0, -2, 5, -1 };
            s = 1; i = 2 + 1; reset(); g_spellpanel_member[s] = i; g_spellpanel_count[s] = 6; g_party[i].spell_first_shown = 0; g_party[i].spell_level_shown = 1;
            g_party[i].status = (unsigned short)((k & 8) ? 0x4000 : 0); g_spellpanel_busy_until[s] = (k >> 4) & 1 ? 77 : 0; sc_cast = results[k % 5]; strcpy(g_party[i].name, "PRIEST");
            for (j = 0; j < 8; j++) for (a = 0; a < 10; a++) { g_party[i].mage_spell[j][a].memorised = 1; g_party[i].mage_spell[j][a].left = 3; g_party[i].priest_spell[j][a].memorised = 1; g_party[i].priest_spell[j][a].left = 3; }
            for (j = 0; j < 6; j++) { unsigned char *ln = (unsigned char *)g_spell_list + s * 0xbf4 + j * 0x22; sprintf((char *)ln, "N%d", j); ln[30] = 2; ln[31] = (unsigned char)(1 + j); ln[32] = (unsigned char)i; ln[33] = (unsigned char)((k >> 2) & 1); }
            ex[0].p = g_spellpanel_open; ex[0].n = 2; ex[1].p = &g_party[i]; ex[1].n = sizeof g_party[i]; ex[2].p = g_spellpanel_busy_until; ex[2].n = 8; ex[3].p = g_spellpanel_count; ex[3].n = 8;
            ex[4].p = g_spell_list; ex[4].n = 6128; ex[5].p = g_text_buf; ex[5].n = 200; before = wc0(ex, 6);
            spellpanel_click(s, 0x147 + 11 * 2, 100); sprintf(id, "click cast result=%d kind=%d dead=%d busy0=%d", sc_cast, (k >> 2) & 1, (k >> 3) & 1, (k >> 4) & 1);
            t_line("%s: open=%d,%d busy=%d count=%d left(mage L2 k3)=%d left(priest L2 k3)=%d text=%s", id, g_spellpanel_open[0], g_spellpanel_open[1], g_spellpanel_busy_until[s], g_spellpanel_count[s], g_party[i].mage_spell[2][3].left, g_party[i].priest_spell[2][3].left, g_text_buf);
            dumpc("   log"); same(id, before, ex, 6);
        }
    }

    /* ---- member_give_item: hand 0 free, hand 1 free, pack slots, full */
    for (k = 0; k < 16; k++) {
        reset(); i = k & 3; g_party[i].inv[SLOT_HAND0] = (short)((k & 4) ? 5 : -1); g_party[i].inv[SLOT_HAND0 + 1] = (short)((k & 8) ? 6 : -1);
        for (j = 0; j < 12; j++) g_party[i].inv[j] = (short)((k & 4 && k & 8 && (k >> 2) != 3) ? 70 + j : (k == 12 ? 70 + j : (j < (k & 3) ? 70 + j : -1)));
        if ((k & 12) == 12 && (k & 3) == 1) g_party[i].inv[11] = -1;
        ex[0].p = &g_party[i]; ex[0].n = sizeof g_party[i]; before = wc0(ex, 1);
        member_give_item(300 + k, 40 + k, i); sprintf(id, "give_item k=%d", k);
        t_line("%s: hands=%d,%d pack_crc=%08lx", id, g_party[i].inv[SLOT_HAND0], g_party[i].inv[SLOT_HAND0 + 1], t_crc(0, g_party[i].inv, sizeof g_party[i].inv)); dumpc("   log"); same(id, before, ex, 1);
    }

    /* ---- thrown_item_launch: item table of the driver */
    {
        static unsigned char tab[0x41 * 0x130]; static const int items[] = { 0x23, 0x24, 0x25, 0x2a, 0x57, 0x59, 0x65, 0x69, 0x100, 0x101, 0xf4, 0xf7, 0xf8, 0x41, 0x58, 0x5a, 0x40, 0x12c };
        int nit = sizeof items / sizeof items[0]; unsigned long rs = 0;
        for (k = 0; k < (int)sizeof tab; k++) tab[k] = (unsigned char)(k * 7 + (k >> 3));
        for (k = 0; k < nit; k++) { tab[items[k] * 0x41 + 0x30] = (unsigned char)(k * 11 % 70); tab[items[k] * 0x41 + 0x2f] = (unsigned char)((k % 5 == 0) ? 0xf : (k % 5 == 1) ? 0xd : 3); }
        for (k = 0; k < nit * 12; k++) {
            int it = items[k % nit], who = (k / nit) % 3 - 1 + ((k / nit) % 3 == 2 ? 1 : 0), ang = ((k * 37) % 360), fl = (k >> 1) & 1;
            reset(); P32_SET(g_item_types, (struct item_type *)tab); g_level_header.n_floor_items = (short)(k % 7 == 3 ? 300 : 2); g_level_header.width = 40; sc_near_n = k % 3;
            for (j = 0; j < 4; j++) g_party[j].ability[0][1] = (unsigned char)(8 + 3 * j);
            ex[0].p = g_floor_items; ex[0].n = sizeof g_floor_items; ex[1].p = &g_level_header; ex[1].n = sizeof g_level_header; before = wc0(ex, 2);
            thrown_item_launch(it, fl, ang, who, 0x00040000 + k * 99, 0x00060000 + k * 57); sprintf(id, "launch it=%x who=%d ang=%d flag=%d nfloor0=%d near=%d", it, who, ang, fl, k % 7 == 3 ? 300 : 2, k % 3);
            t_line("%s: n=%d floor_crc=%08lx", id, g_level_header.n_floor_items, t_crc(0, g_floor_items, sizeof g_floor_items)); dumpc("   log"); same(id, before, ex, 2);
            rs ^= t_crc(0, g_floor_items, sizeof g_floor_items);
        }
        t_line("launch sweep crc=%08lx", rs);
        /* thrown_item_throw: the compass maths (facing - (dir - 0x80) / 3, wrapped), launch logged by its own effects */
        for (k = 0; k < 24; k++) {
            reset(); P32_SET(g_item_types, (struct item_type *)tab); g_party_facing = (k * 61) % 360; a = (k % 3 == 0) ? 0x80 : (k * 29) % 256; g_level_header.n_floor_items = 1; sc_near_n = 0;
            g_party[2].ability[0][1] = 12;
            thrown_item_throw(0x24, k & 1, a, 2); t_line("throw k=%d facing=%d dir=%d -> n=%d item=%d dirfield=%d flag=%d", k, g_party_facing, a, g_level_header.n_floor_items, g_floor_items[1].item, g_floor_items[1].dir, (g_floor_items[1].fb >> 10) & 1);
            dumpc("   log");
        }
        /* thrown_item_step */
        {
            static const int types[] = { 0x41, 0x57, 0x58, 0x59, 0x5a, 0x20 }; int ty, fl, tm, bs, st, sd, hm, wl, cnt = 0; unsigned long sw = 0, tcrc;
            for (ty = 0; ty < 6; ty++) { tcrc = 0;
              for (fl = 0; fl < 2; fl++) for (tm = 0; tm < 2; tm++) for (bs = 0; bs < 2; bs++) for (st = 0; st < 3; st++) for (sd = 0; sd < 2; sd++) for (hm = 0; hm < 2; hm++) for (wl = 0; wl < 2; wl++) {
                struct prj p; int ret, own = (ty + st) & 3;
                reset(); P32_SET(g_item_types, (struct item_type *)tab); g_level_header.width = 40; sc_vec_da = 0x00008000 * (sd ? 1 : -1); sc_vec_db = 0x00010000; sc_stand = sd; sc_hit_mon = hm;
                memset(&p, 0, sizeof p); p.row = 0x00030000 + 0x1800; p.col = 0x00050000 + 0x2800; p.dir = 100 + 90 * st; p.type = (unsigned short)types[ty]; p.timer = (short)(tm ? 7 : 0);
                p.bits = (unsigned short)(bs << 9 | sd << 10 | own << 11 | st << 14 | 0x1 | 0x8); p.s = 0;
                g_level_map[(unsigned short)(3 * 40 + 5)] = (unsigned short)(wl ? 0x3f : 0); g_level_map[(unsigned short)(4 * 40 + 5)] = (unsigned short)(wl ? 0x01 : 0); g_level_map[(unsigned short)(3 * 40 + 4)] = (unsigned short)(wl ? 2 : 0);
                g_party[own].ability[0][1] = (unsigned char)(10 + own * 2); tab[types[ty] * 0x41 + 0x30] = (unsigned char)(23 + 7 * st);
                ex[0].p = &p; ex[0].n = sizeof p; ex[1].p = g_portrait_dirty; ex[1].n = 6; ex[2].p = g_party; ex[2].n = sizeof g_party;   /* member_give_item (types 0x57 / 0x59 coming back) writes the owner's pack */
                before = wc0(ex, 3);
                ret = thrown_item_step(&p, fl); cnt++;
                tcrc = t_crc(tcrc, &p, sizeof p); tcrc = t_crc_long(tcrc, ret); tcrc = t_crc_long(tcrc, logcrc()); tcrc = t_crc(tcrc, g_portrait_dirty, 4);
                if ((cnt & 7) == 0) same("thrown_item_step", before, ex, 3);
                if (cnt % 37 == 1) { sprintf(id, "step type=%x flag=%d timer=%d busy=%d st=%d stand=%d hit=%d wall=%d", types[ty], fl, p.timer, bs, st, sd, hm, wl); }
                if (cnt % 37 == 1) { char q[160]; sprintf(q, "%s ret=%d", id, ret); showp(q, &p); dumpc("   log"); }
                sw ^= tcrc;
              }
              t_line("step type=%x sweep crc=%08lx", types[ty], tcrc);
            }
            t_line("step cases=%d all=%08lx", cnt, sw);
        }
    }
    t_line("stubs reached:"); t_stub_report();
    return t_done();
}
