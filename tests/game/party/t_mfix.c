/* Class 3 unit test, CODE.2: the solid-object test move_fixture_blocks and the teleport party_teleport of m3c800, unmodified object (the
   module's own move_cell_has_exit_gate, story_finale_enter, story_vladislav_leaves and story_irmgarde_leaves run for real; they are the
   callees of these two).  State is the driver's: the fixture records (22 bytes: two coordinates at +0 / +4, cell, type at +0xe, state
   bits at +0x14), the fixture type table (7 bytes per type, the radius word at +2), the monster records (22 bytes: row, col, dead bit at +0xb,
   type at +0xe) and monster types (0x45 bytes: radius word at +0x16, ghost bit 0x80 at +0x39), the level header counts and the three
   respawn types, the party position (16.16), facing and level.  Fakes (logging): view_set_facing, level_enter (sets the level number to the
   scripted value), mon_respawn_random_cell (scripted), snd_sfx_queue, the quest flags (a bit array), party_find_npc (no NPC in the party),
   hud_party_say, party_drop_pack, npc_store_template, party_check_all_down and the drawing calls the finale reaches.
   Recorded as found: move_fixture_blocks compares the x argument with the fixture's second coordinate (+4) and y with the first (+0), the
   mover who -1 is the party (passes through type 0x54 doors in state 1 on levels 0x17 and 0xa, enters the finale at type 0x7a, blocked by
   anything else), who 0..399 ghosts pass; party_teleport adds the monsters' respawn only for the three types of the level header. */
/* branch-review: party_teleport CODE2 (4.S11)
 *   source: src/game/party/move.c at phase3; case ids of tests/expected/code2/mfix.txt (720 cases, CRC teleport.all: old / new level,
 *           facings 0 / 300 / 359 x turns 0, 1, 3, -2, 8, monsters in and out of the box, respawn scripts, the exit gate; teleport.repeat)
 *   loop#1  while facing >= 360: once teleport (facing=300 dirs=1 -> 345 no; 359 + 8 * 45 in teleport.all); exit teleport
 *   loop#2  monsters 0 .. n_monsters - 1: exit at the bound teleport (no early exit)
 *   if#1    absent: skipped teleport.all (monster 1 dead); present teleport
 *   if#2    party in the monster's box (four operands): inside teleport (RESP0=1); outside teleport.all (monster 3 far; who=2 cells)
 *   loop#3  respawn type slots 0..2: exit at the bound teleport.repeat (first=0 needs the second slot); early break teleport.repeat (first=1)
 *   if#3    monster type == respawn type: taken teleport (RESP0); not taken teleport (type 0 monster 2: RESP2 only on its slot)
 *   if#4    respawn succeeded: break teleport.repeat (first=1: one call); not taken teleport.repeat (first=0: two calls)
 *   if#5    old level == new level: play teleport (old=b new=ffffffff -> SFX7); changed level teleport (old=5 new=3: no sound)
 *   if#6    old level 5 && new level != 5: teleport (old=5 new=3: N(VLA)); not taken teleport (old=a)
 *   if#7    new level 0xb && old level != 0xb: teleport (old=a new=b: N(IRM)); not taken teleport (old=b new=b)
 *   if#8    new level 0xa && old level 0xa: empty statement teleport.all (both arms continue at the same place)
 *   if#9    play the sound: teleport (SFX7); silent teleport (old=5 new=3)
 *   mutate-branches: 16 of 17 killed (CONFIG=reference); survivors: +0x1d1 jne (the first operand of if#8, whose body is empty:
 *           an equivalent mutant)
 *   cases added: teleport.repeat (4.S11)
 *   4.X1: if#8 and its empty statement are deleted (two compares without effect: both arms continue at the same
 *          place, teleport.all passed through them); the other branches are those above
 *   4.X1: mutate-branches: 16 of 17 killed (CONFIG=modular, the code before the 4.X1 change); survivors: +0x1d4 jne
 *          (the first operand of if#8, as above: the survivor of the reference at its modular offset)
 *   4.X1: today's code (if#8 gone): mutate-branches: 16 of 16 killed (CONFIG=modular)
 */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* covers: move_fixture_blocks party_teleport */
extern int move_fixture_blocks(unsigned y, unsigned x, int who);
extern void party_teleport(int y, int x, int cy, int cx, int dirs, int lev);
#include "state.h"
T_STATEDEF4 struct level_header g_level_header;
T_STATEDEF4 unsigned char g_fixtures[8 * 22];   /* members of g_world in the modular configuration (lane 4.G3) */
T_STATEDEF unsigned char g_monsters[6 * 22];
unsigned char g_monster_types_data[4 * 0x45], g_fixture_types_data[0xb0 * 7];
T_STATEDEF4 P32T(uchar) g_fixture_types; T_STATEDEF4 P32T(uchar) g_monster_types;
T_STATEDEF4 unsigned g_party_x, g_party_y; T_STATEDEF4 int g_party_facing; int g_level, g_pending_story_event;
T_STATEDEF unsigned char g_party[0x920];
T_STATEDEF4 unsigned char g_portrait_dirty[4];

static char lg[3000]; static int ln; static int newlevel; static int respawn_script[8], respawn_n, respawn_i; static unsigned char qf[256];
void view_set_facing(int a) { ln += sprintf(lg + ln, "FACE%d;", a); }
void level_enter(int l) { ln += sprintf(lg + ln, "LVL%x;", l); g_level = newlevel >= 0 ? newlevel : l; }
int mon_respawn_random_cell(int i) { int v = respawn_i < respawn_n ? respawn_script[respawn_i] : 0; respawn_i++; ln += sprintf(lg + ln, "RESP%d=%d;", i, v); return v; }
void snd_sfx_queue(int a, int b, int c, int d) { ln += sprintf(lg + ln, "SFX%d,%d,%d,%d;", a, b, c, d); }
void quest_flag_set(int f) { ln += sprintf(lg + ln, "QS%x;", f); qf[f] = 1; }
void quest_flag_clear(int f) { ln += sprintf(lg + ln, "QC%x;", f); qf[f] = 0; }
int quest_flag_test(int f) { return qf[f]; }
int party_find_npc(char *n) { ln += sprintf(lg + ln, "N(%.3s);", n); return -1; }
void hud_party_say(int i, int m) { ln += sprintf(lg + ln, "SAY%d,%x;", i, m); }
void party_drop_pack(int i) { ln += sprintf(lg + ln, "DROP%d;", i); }
void npc_store_template(int i) { ln += sprintf(lg + ln, "TPL%d;", i); }
void party_check_all_down(void) { ln += sprintf(lg + ln, "ALLDOWN;"); }

static void clear(void) { ln = 0; lg[0] = 0; respawn_i = 0; }
static void put(unsigned char *b, int off, int v, int n) { int i; for (i = 0; i < n; i++) b[off + i] = (unsigned char)(v >> (8 * i)); }
static void fixture_rec(int i, int a, int b, int cell, int type, int st) { unsigned char *r = g_fixtures + i * 22; memset(r, 0, 22); put(r, 0, a, 4); put(r, 4, b, 4); put(r, 12, cell, 2); put(r, 14, type, 2); put(r, 20, st << 6, 2); }
static void monster_rec(int i, int row, int col, int dead, int type) { unsigned char *r = g_monsters + i * 22; memset(r, 0, 22); put(r, 0, row, 4); put(r, 4, col, 4); r[11] = (unsigned char)(dead ? 2 : 0); put(r, 14, type, 2); }

int main(void)
{
    int i, j, k, who, lv, st, r; unsigned long crc; char w[200];
    static const int whos[] = { -1, -2, 0, 1, 2, 399, 400 };
    t_stub_counting = 1; P32_SET(g_fixture_types, g_fixture_types_data); P32_SET(g_monster_types, g_monster_types_data);

    /* radius table: type 0 / 1: no hit box (radius <= 1), 2: radius 3, 0x54 and 0x7a: radius 4, 0xad: 2 */
    memset(g_fixture_types_data, 0, sizeof g_fixture_types_data);
    put(g_fixture_types_data, 0 * 7 + 2, 0, 2); put(g_fixture_types_data, 1 * 7 + 2, 1, 2); put(g_fixture_types_data, 2 * 7 + 2, 3, 2);
    put(g_fixture_types_data, 0x54 * 7 + 2, 4, 2); put(g_fixture_types_data, 0x7a * 7 + 2, 4, 2); put(g_fixture_types_data, 0xad * 7 + 2, 2, 2);
    memset(g_monster_types_data, 0, sizeof g_monster_types_data); g_monster_types_data[0x39] = 0; g_monster_types_data[0x45 + 0x39] = 0x80; g_monster_types_data[2 * 0x45 + 0x39] = 0x40;
    put(g_monster_types_data, 0x16, 8, 2); put(g_monster_types_data, 0x45 + 0x16, 10, 2); put(g_monster_types_data, 2 * 0x45 + 0x16, 1, 2);

    /* move_fixture_blocks: one fixture at (a = 20, b = 30) of each type; points around its box; every mover; every level; every state */
    crc = 0; k = 0;
    {
        static const int types[] = { 0, 1, 2, 0x54, 0x7a, 0xad };
        static const int levs[] = { 3, 0xa, 0x17 };
        static const int dy[] = { -5, -4, -3, 0, 3, 4, 5 }, dx[] = { -5, -4, -3, 0, 3, 4, 5 };
        for (i = 0; i < 6; i++) for (lv = 0; lv < 3; lv++) for (st = 0; st < 3; st++) for (who = 0; who < 7; who++) for (j = 0; j < 7; j++) {
            int yy, xx;
            memset(g_fixtures, 0, sizeof g_fixtures); fixture_rec(0, 20, 30, 77, types[i], st); fixture_rec(1, 200, 200, 0, 0, 0);
            memset(g_monsters, 0, sizeof g_monsters); monster_rec(0, 0, 0, 0, 0); monster_rec(1, 0, 0, 0, 1); monster_rec(2, 0, 0, 0, 2); monster_rec(3, 0, 0, 0, 1);
            memset(&g_level_header, 0, sizeof g_level_header); g_level_header.n_fixtures = 2; g_level = levs[lv];
            yy = 20 + dy[j]; xx = 30 + dx[(j * 3 + who) % 7]; g_party_x = 0x111; g_party_y = 0x222; g_party_facing = 5; memset(qf, 0, sizeof qf); memset(g_party, 0x20, sizeof g_party);
            clear(); r = move_fixture_blocks((unsigned)yy, (unsigned)xx, whos[who]);
            crc = t_crc(crc, lg, (unsigned)ln); crc = t_crc_long(crc, r); crc = t_crc_long(crc, g_party_x); crc = t_crc_long(crc, g_party_y); crc = t_crc_long(crc, g_party_facing); k++;
            if (who == 0 && (types[i] == 0x54 || types[i] == 0x7a) && st == 1 && (j == 3 || j == 0)) t_line("fixture type=%x level=%x who=-1 at (%d,%d) -> %d pos=%08x,%08x face=%d log=%s", types[i], levs[lv], yy, xx, r, g_party_x, g_party_y, g_party_facing, lg);
        }
        t_line("fixture.all cases=%d crc=%08lx", k, crc);
        /* the monster as mover: the ghost type passes, the open type and the plain type are blocked; indices at the limit */
        memset(g_fixtures, 0, sizeof g_fixtures); fixture_rec(0, 20, 30, 77, 2, 0); memset(&g_level_header, 0, sizeof g_level_header); g_level_header.n_fixtures = 1;
        for (who = 0; who < 4; who++) { memset(g_monsters, 0, sizeof g_monsters); for (j = 0; j < 4; j++) monster_rec(j, 0, 0, 0, j % 3); clear(); t_line("fixture monster %d type %d -> %d", who, who % 3, move_fixture_blocks(20, 30, who)); }
        t_line("fixture past end (y wraps) -> %d", move_fixture_blocks((unsigned)-1, 30, -2));
    }

    /* party_teleport: levels (old / new), facing wraps, monsters in the box, respawn scripts, the exit gate */
    crc = 0; k = 0;
    {
        static const int olds[] = { 5, 0xb, 0xa, 3 }, news[] = { 5, 0xb, 3, -1 }, facings[] = { 0, 300, 359 }, dirs[] = { 0, 1, 3, -2, 8 };
        for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) for (lv = 0; lv < 3; lv++) for (st = 0; st < 5; st++) for (who = 0; who < 3; who++) {
            memset(g_fixtures, 0, sizeof g_fixtures); fixture_rec(0, 0, 0, 0, 0xad, 0); *(short *)(g_fixtures + 2) = 11; *(short *)(g_fixtures + 6) = 12;   /* gate at x = 11, y = 12 */
            memset(g_monsters, 0, sizeof g_monsters);
            monster_rec(0, 0x00208000, 0x00108000, 0, 1); monster_rec(1, 0x00208000, 0x00108000, 1, 1); monster_rec(2, 0x00208000, 0x00108000, 0, 0); monster_rec(3, 0x00900000, 0x00900000, 0, 1);
            memset(&g_level_header, 0, sizeof g_level_header); g_level_header.n_monsters = 4; g_level_header.respawn_types[0] = 1; g_level_header.respawn_types[1] = 7; g_level_header.respawn_types[2] = 0;
            g_level = olds[i]; newlevel = news[j] < 0 ? olds[i] : news[j]; g_party_facing = facings[lv]; g_party_x = 5; g_party_y = 6; memset(qf, 0, sizeof qf); memset(g_party, 0x20, sizeof g_party);
            respawn_n = 3; respawn_script[0] = who == 0; respawn_script[1] = who == 1; respawn_script[2] = 1; clear();
            { int cy = 0x10 + (who == 2 ? 0x30 : 0), cx = 0x20 + (who == 2 ? 0x30 : 0); int px = (who == 2) ? 11 : 1, py = (who == 2) ? 12 : 2;
              /* box of monster 0: col 0x100000 +- 2 * 8 -> party cell (cy, cx) = (0x10, 0x20) is the 16.16 value 0x108000 / 0x208000 */
              party_teleport(py, px, who == 2 ? 0x20 : 0x10, who == 2 ? 0x10 : 0x20, dirs[st], news[j] < 0 ? olds[i] : news[j]); (void)cy; (void)cx; }
            crc = t_crc(crc, lg, (unsigned)ln); crc = t_crc_long(crc, g_party_x); crc = t_crc_long(crc, g_party_y); crc = t_crc_long(crc, g_party_facing); crc = t_crc_long(crc, g_level); crc = t_crc(crc, g_party, 0x920); k++;
            if (lv == 1 && st == 1 && who == 0 && ((i == 0 && j == 2) || (i == 1 && j == 3) || (i == 2 && j == 1)))
                t_line("teleport old=%x new=%x facing=%d dirs=%d who=%d -> pos=%08x,%08x face=%d level=%x log=%s", olds[i], news[j], facings[lv], dirs[st], who, g_party_x, g_party_y, g_party_facing, g_level, lg);
        }
        t_line("teleport.all cases=%d crc=%08lx", k, crc);
    }
    /* the respawn loop leaves at the first successful respawn: the same type listed three times, a monster of it in the box */
    for (k = 0; k < 2; k++) {
        memset(g_fixtures, 0, sizeof g_fixtures); memset(g_monsters, 0, sizeof g_monsters); monster_rec(0, 0x00208000, 0x00108000, 0, 1);
        memset(&g_level_header, 0, sizeof g_level_header); g_level_header.n_monsters = 1; g_level_header.respawn_types[0] = 1; g_level_header.respawn_types[1] = 1; g_level_header.respawn_types[2] = 1;
        g_level = 3; newlevel = 3; g_party_facing = 0; g_party_x = 5; g_party_y = 6; memset(qf, 0, sizeof qf); memset(g_party, 0x20, sizeof g_party);
        respawn_n = 3; respawn_script[0] = k; respawn_script[1] = 1; respawn_script[2] = 1; clear();
        party_teleport(2, 1, 0x10, 0x20, 0, 3);
        t_line("teleport.repeat first=%d log=%s", k, lg);
    }
    (void)w;
    return t_done();
}
