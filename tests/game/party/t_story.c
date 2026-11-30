/* Class 3 unit test, CODE.2: the story and party helpers of m3c800 that call game rules, unmodified object, every callee a driver-side fake:
   story_finale_enter (the end: the party is put at the castle gate and Vladislav / Irmgarde / Tatian leave), story_vladislav_leaves,
   story_irmgarde_leaves, party_elf_vision (1 in 2 for the first able elf), party_spot_secret_door (1 in 6 for an elf, 4 in 6 for a
   dwarf, next to a hidden door), story_mirror_touch (the use of a mirror item in the castle levels, the crypt and elsewhere) and
   story_mirror_flight (the 0x47 pictures of the closing flight, Esc skips them).
   State is the driver's (party records g_party, portrait flags, the pending story event, the party position and facing, the level
   number, the level header, the map cells and the neighbour ring); the module's own bss is the previous position.  Fakes: the quest
   flags (a bit array that logs changes), party_find_npc (scripted by name), dice_roll (a script of values; logs its arguments),
   hud_party_say, party_drop_pack, npc_store_template, party_check_all_down, level_enter, combat_damage_member, the view / HUD /
   drawing calls, the key peek (scripted) and the timing calls: each logs its arguments, in call order.
   Recorded as found: party_spot_secret_door tests the map cell at c + 2 * ring offset for the door bit (it adds the ring offset twice);
   story_mirror_flight leaves the loop at once on an Esc and then still enters level 0x11 when the break came at frame 0xe or earlier. */
/* branch-review: story_finale_enter CODE2 (4.S11)
 *   source: src/game/party/move.c at phase3; case ids of tests/expected/code2/story.txt (500 cases, CRC finale.all: the three NPC slots
 *           -1 .. 3 each (also equal slots), Irmgarde able / down, quest flag 0x47)
 *   loop#1  members 0..3: exit at the bound finale (no early exit)
 *   if#1    i == Vladislav's slot: finale (v0: flags 8000 first); not taken finale (v3 i3 t3)
 *   if#2    quest flag 0x47: taken finale (q47=1: QC8;QS13); not taken finale (q47=0)
 *   if#3    i == Irmgarde's slot: finale (i1); not taken finale (i-1 in finale.all)
 *   if#4    Irmgarde's status < 0x4000: taken finale (down=0: 8000); not taken finale (v3 i3 t3 down=1: 4800 kept)
 *   if#5    i == Tatiana's slot: finale (t2: ev=11); not taken finale.all (t-1)
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
/* branch-review: story_mirror_flight CODE2 (4.S11)
 *   source: src/game/party/move.c at phase3; case ids of tests/expected/code2/story.txt (Esc at picture 0, 5, 14, 15, 30, never)
 *   loop#1  pictures 0 .. 0x46: exit at the bound flight.esc100; early exit (Esc) flight.esc0 flight.esc30
 *   if#1    i < 0xb || i > 0x44 (render the view): first operand flight.esc5; second operand flight.esc100; neither flight.esc30
 *   if#2    Esc: break flight.esc0; not taken flight.esc100
 *   if#3    i == 0xe: move the party flight.esc15 flight.esc30; not reached by i flight.esc5
 *   if#4    i <= 0xe after the loop: move the party flight.esc0 flight.esc5 flight.esc14; not taken flight.esc15 flight.esc100
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   4.V2: the Esc peek as an engine event: if#2 is `eng_next_event(&ev, ENG_EVENT_PEEK) && ev.code == KEY_ESCAPE` for
 *           `eng_key_peek() == KEY_ESCAPE`, one operand more: no key waiting flight.esc100; Esc (break) flight.esc0;
 *           another key waiting (no break) flight.key65.esc20.  The other branches (loop#1, if#1, if#3, if#4) are those
 *           above with the same cases (reviewed after the change, on 2026-11-25: link/modular/transition-2a.txt)
 *   cases added: flight.key65.esc20 (4.V2 review, after the fact)
 *   mutate-branches: 7 of 7 killed (CONFIG=modular, 4.V2's code: the 6 sites above and the added operand)
 */
/* branch-review: story_mirror_touch CODE2 (4.S11)
 *   source: src/game/party/move.c at phase3; case ids of tests/expected/code2/story.txt (110 cases, CRC mirror.all: quest flag 0x3e x 11
 *           levels x 5 wall textures)
 *   case#1  MIRROR_FLIGHT: mirror.q1.l8.t242 (-> 1, the flight: pos 000d8000)
 *   case#2  MIRROR_GATE: mirror.q1.l10.t242 (-> 1, level 0x1f: pos 00218000)
 *   case#3  MIRROR_HURT: mirror.q0.l12.t247 (-> 1, ev=2e); no label (MIRROR_NONE) mirror.q1.l1.t242 (-> 0)
 *   loop#1  members 0..3 (MIRROR_HURT): exit at the bound mirror.q0.l12.t247 (no early exit)
 *   if#1    status >= 0x4000: skipped mirror.q0.l12.t247 (member 2 dead: three damage calls); living members mirror.q0.l12.t247
 *   mutate-branches: 16 of 16 killed (CONFIG=reference) (in the reference the mirror tests, story_mirror_kind since phase 3, are part of the function)
 */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* covers: story_finale_enter story_vladislav_leaves story_irmgarde_leaves party_elf_vision party_spot_secret_door story_mirror_touch story_mirror_flight */
extern void story_finale_enter(void), story_vladislav_leaves(void), story_irmgarde_leaves(void), party_elf_vision(void), party_spot_secret_door(int c), story_mirror_flight(void);
extern int story_mirror_touch(int k);
extern int g_party_prev_col, g_party_prev_row;
#include "state.h"
T_STATEDEF unsigned char g_party[0x920]; T_STATEDEF4 unsigned char g_portrait_dirty[4];
int g_pending_story_event, g_level, g_view_overlay_mode, g_draw_page;
T_STATEDEF4 int g_party_facing;   /* lane 4.A1d: a member of g_vars in the product */
T_STATEDEF4 int g_res_base_view_pics; /* members of g_world_data in the modular configuration (lane 4.G3) */
T_STATEDEF4 unsigned g_party_x, g_party_y;   /* members of g_world in the modular configuration (lane 4.G3) */
T_STATEDEF4 struct level_header g_level_header;
T_STATEDEF unsigned short g_level_map[2048]; short g_cell_ring1[16];

static char lg[8000]; static int ln;
static unsigned char qf[256]; static int npc_idx[3];
static int dice_vals[8], dice_n, dice_i, key_i;
int party_find_npc(char *name) { int k = strcmp(name, "VLADISLAV") == 0 ? 0 : strcmp(name, "IRMGARDE") == 0 ? 1 : strcmp(name, "TATIAN") == 0 ? 2 : -9; ln += sprintf(lg + ln, "N(%s);", name); return k < 0 ? -1 : npc_idx[k]; }
void hud_party_say(int i, int m) { ln += sprintf(lg + ln, "SAY%d,%x;", i, m); }
void party_drop_pack(int i) { ln += sprintf(lg + ln, "DROP%d;", i); }
void npc_store_template(int i) { ln += sprintf(lg + ln, "TPL%d;", i); }
void party_check_all_down(void) { ln += sprintf(lg + ln, "ALLDOWN;"); }
void quest_flag_set(int f) { ln += sprintf(lg + ln, "QS%x;", f); qf[f] = 1; }
void quest_flag_clear(int f) { ln += sprintf(lg + ln, "QC%x;", f); qf[f] = 0; }
int quest_flag_test(int f) { return qf[f]; }
void level_enter(int l) { ln += sprintf(lg + ln, "LVL%x;", l); }
void combat_damage_member(int i, int d) { ln += sprintf(lg + ln, "DMG%d,%d;", i, d); }
int dice_roll(int a, int b, int c, int d) { int v = dice_i < dice_n ? dice_vals[dice_i] : 1; dice_i++; ln += sprintf(lg + ln, "D%d,%d,%d,%d=%d;", a, b, c, d, v); return v; }
void world_step_and_render(void) { ln += sprintf(lg + ln, "RF;"); }
void gfx_present_page(void) { ln += sprintf(lg + ln, "PP;"); }
void hud_draw_view_frame(void) { ln += sprintf(lg + ln, "HF;"); }
void gfx_draw_resource_picture(int a, int b, int c, int d) { ln += sprintf(lg + ln, "PIC%d,%d,%d,%d;", a, b, c, d); }
void res_release(int a, int b) { ln += sprintf(lg + ln, "REL%d,%d;", a, b); }
void clock_frame_mark(void) { ln += sprintf(lg + ln, "FM;"); }
void gfx_set_draw_page(int p) { ln += sprintf(lg + ln, "DPG%d;", p); }
void clock_wait_ticks(unsigned t, int f) { ln += sprintf(lg + ln, "WT%u,%d;", t, f); }
static int key_at_call = -1, other_from = -1, other_to = -1;      /* other_from .. other_to - 1: the key 65 ('A') waits (4.V2 review) */
int pf_key_peek(void) { int k = key_i == key_at_call ? 0x1b : key_i >= other_from && key_i < other_to ? 0x41 : 0; key_i++; return k; }

static void clear(void) { ln = 0; lg[0] = 0; dice_i = 0; key_i = 0; }
#define MS 0x248
static unsigned short *fl(int i) { return (unsigned short *)(g_party + i * MS + 0x10); }
static void fixture(unsigned long seed)
{
    int i; t_seed(seed);
    for (i = 0; i < 0x920; i++) g_party[i] = (unsigned char)(1 + t_rand_n(250));
    memset(qf, 0, sizeof qf); memset(g_portrait_dirty, 0, 4); g_pending_story_event = 0; g_party_x = 0x11110000u; g_party_y = 0x22220000u; g_party_facing = 7;
}
static unsigned long pcrc(void) { return t_crc(0, g_party, 0x920); }
static void state(char *out)
{
    sprintf(out, "pos=%08x,%08x face=%d ev=%x dirty=%d%d%d%d flags=%04x,%04x,%04x,%04x party=%08lx q=%08lx", g_party_x, g_party_y, g_party_facing, g_pending_story_event, g_portrait_dirty[0], g_portrait_dirty[1], g_portrait_dirty[2], g_portrait_dirty[3],
            *fl(0), *fl(1), *fl(2), *fl(3), pcrc(), t_crc(0, qf, 256));
}

int main(void)
{
    char st[300]; int i, j, k, v, ir, ta; unsigned long crc;
    t_stub_counting = 1;

    /* the two leaving scenes: slot of the NPC in the party (or -1), flags below / above 0x4000 */
    for (k = -1; k < 4; k++) for (i = 0; i < 2; i++) {
        fixture(10 + k); npc_idx[0] = k; *fl(k < 0 ? 0 : k) = (unsigned short)(i ? 0x4001 : 0x1000); qf[0xc] = 1; clear();
        story_vladislav_leaves(); state(st); t_line("vladislav.k%d.%s %s log=%s", k, i ? "down" : "able", st, lg);
        fixture(20 + k); npc_idx[1] = k; *fl(k < 0 ? 0 : k) = (unsigned short)(i ? 0x4001 : 0x1000); qf[9] = 1; clear();
        story_irmgarde_leaves(); state(st); t_line("irmgarde.k%d.%s %s log=%s", k, i ? "down" : "able", st, lg);
    }
    { fixture(1); npc_idx[0] = 2; *fl(2) = 0x3fff; clear(); story_irmgarde_leaves(); npc_idx[1] = 2; story_irmgarde_leaves(); state(st); t_line("irmgarde.edge 0x3fff %s", st); }
    { fixture(2); npc_idx[1] = 2; *fl(2) = 0x4000; clear(); story_irmgarde_leaves(); state(st); t_line("irmgarde.edge 0x4000 %s log=%s", st, lg); }

    /* the finale: the three NPC slots (-1 .. 3 each, also equal slots), Irmgarde's flags, quest flag 0x47 */
    crc = 0; k = 0;
    for (v = 0; v < 5; v++) for (ir = 0; ir < 5; ir++) for (ta = 0; ta < 5; ta++) for (i = 0; i < 2; i++) for (j = 0; j < 2; j++) {
        static const int slots[] = { -1, 0, 1, 2, 3 };
        fixture(300 + k); npc_idx[0] = slots[v]; npc_idx[1] = slots[ir]; npc_idx[2] = slots[ta];
        if (j) qf[0x47] = 1;
        *fl(1) = (unsigned short)(i ? 0x4800 : 0x2000); clear();
        story_finale_enter(); state(st); crc = t_crc(crc, st, (unsigned)strlen(st)); crc = t_crc(crc, lg, (unsigned)ln); k++;
        if ((v == 1 && ir == 2 && ta == 3 && (i == 0)) || (v == 4 && ir == 4 && ta == 4 && i == 1 && j == 1)) t_line("finale v%d i%d t%d down=%d q47=%d %s log=%s", slots[v], slots[ir], slots[ta], i, j, st, lg);
    }
    t_line("finale.all cases=%d crc=%08lx", k, crc);

    /* the elf's vision: every combination of race / flags for four members, dice 1 and 2 */
    crc = 0; k = 0;
    {
        static const int races[] = { 5, 4, 1 }; static const unsigned short fls[] = { 0, 0x0040, 0x0200, 0x1000, 0x2000, 0x8000, 0x4000, 0xf240 };
        t_seed(77);
        for (i = 0; i < 400; i++) {
            int m; fixture(900 + i);
            for (m = 0; m < 4; m++) { g_party[m * MS + 0x14] = (unsigned char)races[t_rand_n(3)]; *fl(m) = fls[t_rand_n(8)]; }
            dice_n = 1 + (int)t_rand_n(3); for (m = 0; m < dice_n; m++) dice_vals[m] = 1 + (int)t_rand_n(2);
            clear(); party_elf_vision(); crc = t_crc(crc, lg, (unsigned)ln); crc = t_crc_long(crc, pcrc()); k++;
            if (i < 3) t_line("elf.%d races=%d,%d,%d,%d log=%s", i, g_party[0x14], g_party[MS + 0x14], g_party[2 * MS + 0x14], g_party[3 * MS + 0x14], lg);
        }
        t_line("elf.all cases=%d crc=%08lx", k, crc);
    }

    /* the secret door: a ring of 8 neighbour offsets, door-bit 11 on a neighbour, bit 10 at the doubled offset */
    {
        static const short ring[8] = { -33, -32, -31, -1, 1, 31, 32, 33 };
        int c = 200, m, r; unsigned long cc = 0;
        for (i = 0; i < 16; i++) g_cell_ring1[i] = i < 8 ? ring[i] : 0;
        t_seed(555);
        for (i = 0; i < 300; i++) {
            memset(g_level_map, 0, sizeof g_level_map); fixture(1200 + i);
            for (r = 0; r < 8; r++) { if (t_rand_n(3) == 0) g_level_map[c + ring[r]] |= 0x800; if (t_rand_n(2)) g_level_map[c + 2 * ring[r]] |= 0x400; }
            for (m = 0; m < 4; m++) { static const int races[] = { 5, 4, 1, 3 }; g_party[m * MS + 0x14] = (unsigned char)races[t_rand_n(4)]; *fl(m) = (unsigned short)(t_rand_n(3) ? 0 : 0x0040); }
            dice_n = 4; for (m = 0; m < 4; m++) dice_vals[m] = 1 + (int)t_rand_n(6);
            clear(); party_spot_secret_door(c); cc = t_crc(cc, lg, (unsigned)ln); cc = t_crc_long(cc, pcrc());
            if (i < 4) t_line("secret.%d log=%s", i, lg);
        }
        t_line("secret.random crc=%08lx", cc);
        /* one door, one dwarf: dice 4 spots it, dice 5 does not; an elf needs a 1 */
        memset(g_level_map, 0, sizeof g_level_map); g_level_map[c - 1] |= 0x800; for (m = 0; m < 4; m++) { g_party[m * MS + 0x14] = 4; *fl(m) = 0; }
        for (v = 4; v <= 5; v++) { dice_n = 1; dice_vals[0] = v; clear(); party_spot_secret_door(c); t_line("secret dwarf dice=%d log=%s", v, lg); }
        for (m = 0; m < 4; m++) g_party[m * MS + 0x14] = 5;
        for (v = 1; v <= 2; v++) { dice_n = 1; dice_vals[0] = v; clear(); party_spot_secret_door(c); t_line("secret elf dice=%d log=%s", v, lg); }
        g_level_map[c - 2] |= 0x400; g_level_map[c - 1] |= 0x800; g_level_map[c - 1 + 0 + (-1)] |= 0x400; dice_n = 1; dice_vals[0] = 1; clear(); party_spot_secret_door(c); t_line("secret doubled-offset bit log=%s", lg);
    }

    /* story_mirror_touch: with quest flag 0x3e set / clear x level numbers x mirror or ordinary texture */
    crc = 0; k = 0;
    {
        static const int lvls[] = { 1, 8, 0x10, 0x11, 0x12, 0x17, 0x18, 0x19, 0x1a, 0x1f, 0x20 }, tex[] = { 0x241, 0x242, 0x245, 0x247, 0x248 };
        for (v = 0; v < 2; v++) for (i = 0; i < 11; i++) for (j = 0; j < 5; j++) {
            int r;
            fixture(2000 + k); memset(&g_level_header, 0, sizeof g_level_header); g_level_header.wall_tex0[5] = (short)tex[j]; g_level = lvls[i]; qf[0x3e] = (unsigned char)v;
            g_party_prev_col = 0x1234; g_party_prev_row = 0x5678; g_party_facing = 100 + 100 * j; for (r = 0; r < 4; r++) *fl(r) = (unsigned short)(r == 2 ? 0x4000 : 0x100); g_res_base_view_pics = 50;
            dice_n = 4; dice_vals[0] = 1; dice_vals[1] = 2; dice_vals[2] = 1; dice_vals[3] = 2; clear(); g_party_x = 0xabcd0000u; g_party_y = 0x1234;
            r = story_mirror_touch(5); state(st); crc = t_crc(crc, st, (unsigned)strlen(st)); crc = t_crc(crc, lg, (unsigned)ln); crc = t_crc_long(crc, r); crc = t_crc_long(crc, g_view_overlay_mode); k++;
            if (j == 1 && (i == 1 || i == 2 || i == 0) && v == 1) t_line("mirror.q%d.l%x.t%x -> %d %s overlay=%d log=%.200s", v, lvls[i], tex[j], r, st, g_view_overlay_mode, lg);
            if (j == 3 && i == 4 && v == 0) t_line("mirror.q%d.l%x.t%x -> %d %s log=%s", v, lvls[i], tex[j], r, st, lg);
        }
        t_line("mirror.all cases=%d crc=%08lx", k, crc);
    }

    /* the flight: Esc at frame 0, 5, 14, 15 and never */
    for (k = 0; k < 6; k++) {
        static const int esc[] = { 0, 5, 14, 15, 30, 100 };
        fixture(3000 + k); g_party_prev_col = 0x11; g_party_prev_row = 0x22; g_res_base_view_pics = 200; g_draw_page = 1; clear();
        dice_n = 0; key_at_call = esc[k]; g_view_overlay_mode = 9;
        story_mirror_flight(); state(st);
        t_line("flight.esc%d overlay=%d %s len=%d crc=%08lx head=%.70s tail=%.90s", esc[k], g_view_overlay_mode, st, ln, t_crc(0, lg, ln), lg, lg + (ln > 90 ? ln - 90 : 0));
    }
    /* the flight with another key waiting: 'A' (65) at the peeks of frames 2 .. 6, then Esc at frame 20 (4.V2 review) */
    fixture(3010); g_party_prev_col = 0x11; g_party_prev_row = 0x22; g_res_base_view_pics = 200; g_draw_page = 1; clear();
    dice_n = 0; key_at_call = 20; other_from = 2; other_to = 7; g_view_overlay_mode = 9;
    story_mirror_flight(); state(st); other_from = other_to = -1;
    t_line("flight.key65.esc20 overlay=%d %s len=%d crc=%08lx head=%.70s tail=%.90s", g_view_overlay_mode, st, ln, t_crc(0, lg, ln), lg, lg + (ln > 90 ? ln - 90 : 0));
    return t_done();
}
