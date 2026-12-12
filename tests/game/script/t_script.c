/* Class 3 unit test (log of the calls), CODE.2 (docs/REFACTOR.md, section 5.5): the trigger-script interpreter and the story
   events it starts, from the unmodified object build/CODE.2/cc/M10010.OBJ.  Everything the module calls is a driver fake
   that logs its arguments into one text log: the quest flags (a bit set of the driver), the dialogue, the level object lookup
   (a pool of objects chosen by cell), the door toggle, the missile and sound calls, the drawing calls and the mouse
   (a scripted button sequence).  The state the functions read and write belongs to other modules and is set by name
   (data stubs): the fixtures g_fixtures, the monsters, the map, the party, the level header, the trigger script table.
   script_open_door_fixture   the first fixture of type 0x54 at (x, y): state = (state & 0xfe3f) | 0x40
   story_strahd_returns   dialogue 0x1c, flag 0x3a, the monsters of type 8 lose bit 1, redraw
   story_possess_member   the possession of a member (flags 0x3d, 0x20, 0x3c select the branch; names IRMGARDE, VLADISLAV, TATIAN are skipped)
   story_irmgarde_breaks_wall   Irmgarde breaks the wall (flag 0x46, cell 54 of row width*0x12 loses its decoration)
   script_run_trigger   every entry type 0..12 on every kind of object (or none), the sub-events 11..13, the stop flag
   Per case: the log, the written objects (printed as CRC or text) and the property "nothing else changed" (CRC of all data
   stubs without the objects the case may write). */
/* branch-review: script_open_door_fixture CODE2 (4.S6)
 *   source: src/game/script/trigger.c at phase3; case ids of tests/expected/code2/script.txt
 *   loop#1  i < n_fixtures: not entered door.s0 (n=0); exit at the bound door.s1 (cells without a door); early return door.s1 (the first match)
 *   if#1    type == SECRET_DOOR && col == col && row == row: all door.s1 door.bits (2, 3); type differs door.bits (0x53) door.s1 (random types);
 *           column differs door.bits (3, 2: x and y not swapped) door.s2; row differs door.s2 door.s3 (the 4 x 4 grid, every cell)
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "world.h"
#include "records.h"
#include "t.h"
#include "state.h"
/* covers: script_open_door_fixture story_strahd_returns story_possess_member story_irmgarde_breaks_wall script_run_trigger */
extern void script_open_door_fixture(int x, int y), story_strahd_returns(void), story_possess_member(void), script_run_trigger(int n);
extern int story_irmgarde_breaks_wall(void);
extern unsigned char g_fixtures[450 * 0x16], g_monsters[100 * 0x16], g_text_buf[177];
T_STATEDEF4 unsigned char g_portrait_dirty[6];   /* (lane 4.A1: six bytes, the size of the flags and of the two bytes behind them in g_panels)  the four portrait flags (and what the original has behind them), written as (&g_portrait_dirty)[member]:
   defined here with their full size (as a data stub the flag is one byte, and the writes for members 1..3 land in
   whatever stub follows it - step 3.10) */
extern unsigned short g_level_map[128 * 128];
extern struct party_member g_party[4];
extern P32T(uchar) g_level_trigger_scripts;
extern int g_pending_story_event, g_draw_page;
extern short g_held_item; extern unsigned char g_held_item_flag;
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];

struct OBJ { unsigned char kind; unsigned char bits; signed char c2; unsigned char p3, p4, p5, c6; };   /* bits: f0:2 open:1 (0x04) f3:3 b6 b7 */

/* ---- the log (calls of the fakes append here) */
static char lg[4000]; static int ll;
static void L(const char *fmt, ...)
{
    va_list a; va_start(a, fmt); ll += vsprintf(lg + ll, fmt, a); va_end(a);
    if (ll > 3800) { strcpy(lg + 3800, "...OVERFLOW"); ll = 3811; }
}

/* ---- fakes */
static unsigned char flags[256];
int quest_flag_test(int n) { L(" qt%d", n); return flags[n & 255]; }
void quest_flag_set(int n) { L(" qs%d", n); flags[n & 255] = 1; }
void quest_flag_clear(int n) { L(" qc%d", n); flags[n & 255] = 0; }
void quest_flag_toggle(int n) { L(" qx%d", n); flags[n & 255] ^= 1; }
void dialogue_start_encounter(int n) { L(" dlg%d", n); }
void world_step_and_render(void) { L(" render"); }
static int npc_row;
int party_find_npc(char *name) { L(" find(%s)", name); return npc_row; }
static struct OBJ pool[16]; static int pool_cell[16][2]; static int npool;
struct OBJ *level_find_cell_object(int a, int b)
{
    int k; L(" find(%d,%d)", a, b);
    for (k = 0; k < npool; k++) if (pool_cell[k][0] == a && pool_cell[k][1] == b) return &pool[k];
    return 0;
}
int door_try_toggle(int a, int b, struct OBJ *o) { L(" door(%d,%d,open=%d)", a, b, (o->bits >> 2) & 1); return 0; }
int cine_play(int n) { L(" cine%d", n); return 0; }
void missile_launch(int a, int b, int c, int d, int e) { L(" missile(%d,%d,%d,%08x,%08x)", a, b, c, d, e); }
void snd_sfx_queue(int a, int b, int c, int d) { L(" sfx(%d,%d,%d,%d)", a, b, c, d); }
void snd_music_fade_out(int a) { L(" fade(%d)", a); }
void snd_music_wait_fade(void) { L(" waitfade"); }
void snd_music_play(int a, int b) { L(" music(%d,%d)", a, b); }
void gfx_set_draw_page(unsigned char a) { L(" page(%d)", a); }
void cursor_hide(void) { L(" curoff"); }
void cursor_show(void) { L(" curon"); }
void pf_video_copy_page(int a) { L(" copy(%d)", a); }
void ui_draw_stone_frame(int a, int b, int c, int d, int e) { L(" frame(%d,%d,%d,%d,%d)", a, b, c, d, e); }
void res_string_get(unsigned char *p, int n) { L(" str(%s,%d)", p == g_text_buf ? "textbuf" : "?", n); strcpy((char *)p, "TXT"); }
int gfx_draw_text_wrapped(int a, int b, int c, int d, int e, unsigned char *p, int f) { L(" text(%d,%d,%d,%d,%d,%s,%d)", a, b, c, d, e, p, f); return 0; }
void gfx_page_show(int a) { L(" show(%d)", a); }
void gfx_page_show_with_item(int a, short b, unsigned char c) { L(" showitem(%d,%d,%d)", a, b, c); }
static int mseq[12], mn, mpos;
int mouse_poll_buttons(void)
{
    int r; if (++mpos > 100) { printf("FAILED: mouse polled more than 100 times\n"); exit(2); }
    r = mn > 0 ? mseq[--mn] : 0; if (mn == 0 && r == 0 && 0) r = 1; L(" m%d", r); return r;
}
static void mouse_script(void)        /* 1,0 | 0,1 | 1,0 then the loops end: stored reversed for a stack pop; afterwards 0 */
{ static const int s[] = { 0, 1, 1, 0, 0, 1 }; int k; mn = 6; for (k = 0; k < 6; k++) mseq[k] = s[k]; mpos = 0; }

static unsigned long snap(const t_span *ex, int n) { return t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n); }

static void flush_log(const char *id) { t_line("%s%s", id, lg); ll = 0; lg[0] = 0; }

static void reset_state(void)
{
    memset(flags, 0, sizeof flags); *(unsigned short *)((char *)g_party + sizeof g_party + 0x10) = 0; g_portrait_dirty[4] = 0; npc_row = -1; npool = 0; ll = 0; lg[0] = 0; mn = 0; mpos = 0;
}

static unsigned long wr_crc(void)    /* the objects script_run_trigger may write, as one CRC */
{
    unsigned long c = t_crc(0, g_fixtures, sizeof g_fixtures);
    c = t_crc(c, g_monsters, sizeof g_monsters); c = t_crc(c, g_level_map, 128 * 8 * 2);
    c = t_crc(c, g_party, sizeof g_party); c = t_crc(c, g_portrait_dirty, 4);
    c = t_crc_long(c, g_pending_story_event); c = t_crc_long(c, g_draw_page); c = t_crc(c, pool, sizeof pool);
    c = t_crc(c, flags, sizeof flags); return c;
}

#define FIX(i) (g_fixtures + (i) * 0x16)
static void fixtures(unsigned seed, int n)
{
    int i; t_seed(seed); memset(g_fixtures, 0, sizeof g_fixtures); g_level_header.n_fixtures = (short)n;
    for (i = 0; i < n; i++) {
        unsigned char *f = FIX(i);
        *(unsigned short *)(f + 14) = (unsigned short)(t_rand_n(3) ? 0x54 : t_rand_n(0x60));
        *(short *)(f + 2) = (short)t_rand_n(4); *(short *)(f + 6) = (short)t_rand_n(4);
        *(unsigned short *)(f + 20) = (unsigned short)t_rand();
    }
}

int main(void)
{
    unsigned long before, after, crc; t_span ex[12]; int bad = 0, i, k, j, x, y, n, c, t, s;
    unsigned seed; unsigned char *sc; static unsigned char scr[26 * 40];
    t_check("stub data present", t_stubdata_size() > 20000, 1);
    t_stub_counting = 1;

    /* ---- script_open_door_fixture: random fixtures in a 4x4 area; every cell; the first match only, the rest untouched */
    for (seed = 0; seed < 4; seed++) {
        int nf = 0; crc = 0; n = seed == 0 ? 0 : (int)(seed * 6);
        for (y = -1; y < 5; y++) for (x = -1; x < 5; x++) {
            fixtures(100 + seed, n); g_level_header.n_fixtures = (short)n;
            ex[0].p = g_fixtures; ex[0].n = sizeof g_fixtures; before = snap(ex, 1);
            script_open_door_fixture(x, y); after = snap(ex, 1); if (before != after) { bad++; t_line("STATE CHANGED at source line %d", __LINE__); }
            crc = t_crc(crc, g_fixtures, n * 0x16); nf++;
        }
        fixtures(100 + seed, n); script_open_door_fixture(1, 2); script_open_door_fixture(1, 2);
        t_line("door.s%u n=%d cells=%d crc=%08lx twice(1,2)=%08lx", seed, n, nf, crc, t_crc(0, g_fixtures, n * 0x16));
    }
    {   /* the exact bit changes, on a hand-made fixture of every state pattern */
        static const unsigned short st[] = { 0, 0xffff, 0x01c0, 0x003f, 0x0040, 0x0180, 0xfe3f, 0x1234 };
        char w[200]; w[0] = 0; fixtures(7, 1); g_level_header.n_fixtures = 1;
        for (i = 0; i < 8; i++) {
            *(unsigned short *)(FIX(0) + 14) = 0x54; *(short *)(FIX(0) + 2) = 3; *(short *)(FIX(0) + 6) = 2; *(unsigned short *)(FIX(0) + 20) = st[i];
            script_open_door_fixture(2, 3); sprintf(w + strlen(w), " %04x>%04x", st[i], *(unsigned short *)(FIX(0) + 20));
            *(unsigned short *)(FIX(0) + 14) = 0x53; *(unsigned short *)(FIX(0) + 20) = st[i]; script_open_door_fixture(2, 3);
            if (*(unsigned short *)(FIX(0) + 20) != st[i]) bad++;
            *(unsigned short *)(FIX(0) + 14) = 0x54; script_open_door_fixture(3, 2);          /* x and y not swapped */
            if (*(unsigned short *)(FIX(0) + 20) != st[i]) bad++;
        }
        t_line("door.bits%s", w);
    }

    /* ---- story_strahd_returns: monsters of every type, flags */
    for (seed = 0; seed < 3; seed++) {
        char w[300]; reset_state(); t_seed(200 + seed); n = seed == 0 ? 0 : seed * 8;
        memset(g_monsters, 0, sizeof g_monsters); g_level_header.n_monsters = (short)n;
        for (i = 0; i < 100; i++) { g_monsters[i * 0x16 + 11] = (unsigned char)t_rand(); *(unsigned short *)(g_monsters + i * 0x16 + 14) = (unsigned short)(t_rand_n(3) ? 8 : t_rand_n(20)); }
        ex[0].p = g_monsters; ex[0].n = sizeof g_monsters; ex[1].p = flags; ex[1].n = 0; before = snap(ex, 1);
        story_strahd_returns(); after = snap(ex, 1); if (before != after) { bad++; t_line("STATE CHANGED at source line %d", __LINE__); }
        w[0] = 0; for (i = 0; i < 40; i++) sprintf(w + strlen(w), "%02x", g_monsters[i * 0x16 + 11]);
        t_line("strahd.s%u n=%d monsters=%08lx first40=%s flag3a=%d log:%s", seed, n, t_crc(0, g_monsters, sizeof g_monsters), w, flags[0x3a], lg); ll = 0; lg[0] = 0;
    }

    /* ---- story_possess_member: every flag combination (0x3d, 0x20, 0x3c), party statuses and names; the member found; a random batch */
    {
        static const char *names[] = { "IRMGARDE", "VLADISLAV", "TATIAN", "ERASMUS", "KARL", "GRAIN", "IRMGARD", "", "TATIANA" };
        static const unsigned short sts[] = { 0, 0x80, 0x100, 0x2000, 0x4000, 0x8000, 0xe000, 0x6080, 0x00ff, 0xfebf, 0x0140 };
        for (c = 0; c < 8; c++) {
            for (seed = 0; seed < 10; seed++) {
                char w[100]; reset_state(); t_seed(300 + seed + 16 * c);
                memset(g_party, 0, sizeof g_party); memset(g_portrait_dirty, 0, 4);
                for (i = 0; i < 4; i++) {
                    strcpy(g_party[i].name, names[t_rand_n(9)]); g_party[i].status = sts[t_rand_n(11)];
                    if (seed < 3) strcpy(g_party[i].name, names[(seed + i) % 3 == 0 ? 0 : (seed + i) % 3 == 1 ? 1 : 2]);
                    if (seed == 3) { g_party[i].status = 0; strcpy(g_party[i].name, i == 3 ? "TATIAN" : "VLADISLAV"); }
                    if (seed == 4) g_party[i].status = 0x2000;
                    if (seed == 5) { g_party[i].status = 0x80; strcpy(g_party[i].name, "TATIAN"); }
                }
                flags[0x3d] = (unsigned char)(c & 1); flags[0x20] = (unsigned char)((c >> 1) & 1); flags[0x3c] = (unsigned char)((c >> 2) & 1);
                ex[0].p = g_party; ex[0].n = sizeof g_party; ex[1].p = g_portrait_dirty; ex[1].n = 4; ex[2].p = (char *)g_party + sizeof g_party + 0x10; ex[2].n = 2; ex[3].p = g_portrait_dirty + 4; ex[3].n = 1; before = snap(ex, 4);
                story_possess_member(); after = snap(ex, 4); if (before != after) { bad++; t_line("STATE CHANGED at source line %d", __LINE__); }
                w[0] = 0; for (i = 0; i < 4; i++) sprintf(w + strlen(w), " %04x/%d", g_party[i].status, g_portrait_dirty[i]);
                t_line("possess.c%d.s%u flags(3d,20,3c)=%d%d%d>%d%d%d members:%s oob=%04x/%d log:%s", c, seed, c & 1, (c >> 1) & 1, (c >> 2) & 1,
                       flags[0x3d], flags[0x20], flags[0x3c], w, *(unsigned short *)ex[2].p, g_portrait_dirty[4], lg); ll = 0; lg[0] = 0;
            }
        }
    }

    /* ---- story_irmgarde_breaks_wall */
    for (c = 0; c < 8; c++) {
        static const int widths[] = { 1, 5, 20 };
        for (k = 0; k < 3; k++) {
            int r; reset_state(); memset(g_party, 0, sizeof g_party); g_pending_story_event = 99;
            flags[0x46] = (unsigned char)(c & 1); npc_row = (c & 2) ? -1 : 2;
            g_party[2].status = (unsigned short)((c & 4) ? 0x5000 : 0); if (c == 5) g_party[2].status = 0x1000;
            if (c == 7) g_party[2].status = 0x4000 | 0x0fff; if (c == 6) g_party[2].status = 0x0fff;
            g_level_header.width = (short)widths[k];
            for (i = 0; i < 128 * 128; i++) g_level_map[i] = (unsigned short)(0xffff - (i & 0xff));
            { static unsigned short mapcopy[128 * 40]; static int init; if (!init) { init = 1; } memcpy(mapcopy, g_level_map, sizeof mapcopy);
              ex[0].p = g_level_map; ex[0].n = sizeof g_level_map; ex[1].p = &g_pending_story_event; ex[1].n = 4; ex[2].p = flags; ex[2].n = 0; before = snap(ex, 2);
              r = story_irmgarde_breaks_wall(); after = snap(ex, 2); if (before != after) { bad++; t_line("STATE CHANGED at source line %d", __LINE__); }
              for (i = 0, j = -1; i < 128 * 40; i++) if (mapcopy[i] != g_level_map[i]) { if (j < 0) j = i; } }
            t_line("irmgarde.c%d.w%d ret=%d event=%d changed-cell=%d value=%04x flag46=%d log:%s", c, widths[k], r, g_pending_story_event, j, j >= 0 ? g_level_map[j] : 0, flags[0x46], lg); ll = 0; lg[0] = 0;
            for (i = 0; i < 128 * 128; i++) if (g_level_map[i] != (unsigned short)(0xffff - (i & 0xff)) && i != j) bad++;
        }
    }

    /* ---- script_run_trigger */
    P32_SET(g_level_trigger_scripts, scr); g_level_header.width = 10; g_level_header.height = 10; g_draw_page = 0; g_held_item = 0x55; g_held_item_flag = 7;
    ex[0].p = g_fixtures; ex[0].n = sizeof g_fixtures; ex[1].p = g_monsters; ex[1].n = sizeof g_monsters; ex[2].p = g_level_map; ex[2].n = 128 * 8 * 2;
    ex[3].p = g_party; ex[3].n = sizeof g_party; ex[4].p = g_portrait_dirty; ex[4].n = 4; ex[5].p = &g_pending_story_event; ex[5].n = 4;
    ex[6].p = &g_draw_page; ex[6].n = 4; ex[7].p = &g_level_trigger_scripts; ex[7].n = 4; ex[8].p = (char *)g_party + sizeof g_party + 0x10; ex[8].n = 2; ex[9].p = g_portrait_dirty + 4; ex[9].n = 1; ex[10].p = g_text_buf; ex[10].n = sizeof g_text_buf;
    /* n = -1: nothing at all */
    reset_state(); before = snap(ex, 11); script_run_trigger(-1); after = snap(ex, 11); if (before != after) { bad++; t_line("STATE CHANGED at source line %d", __LINE__); } flush_log("trig.minus1");
    /* each type on each object kind: one entry at cell (x=3, y=4) -> p[3]=3, p[2]=4 */
    for (t = 0; t <= 13; t++) {
        for (k = 0; k < 10; k++) {          /* object: none, kind 1 (door) c6 0/1, kind 6 open 0/1, other kinds, open bit */
            int kind = k == 0 ? -1 : k < 3 ? 1 : k < 5 ? 6 : k < 7 ? 0 : 3, c6 = (k == 2 || k == 8) ? 1 : 0, op = (k & 1);
            if (t != 0 && t != 1 && t != 2 && t != 13 && t != 11 && k > 1) continue;      /* the other types do not look at the object (except 11/13) */
            reset_state(); fixtures(400 + t, 3); *(unsigned short *)(FIX(0) + 14) = 0x54; *(short *)(FIX(0) + 2) = 4; *(short *)(FIX(0) + 6) = 3; *(unsigned short *)(FIX(0) + 20) = 0x01ff;
            memset(pool, 0, sizeof pool); npool = 0;
            if (kind >= 0) { pool[0].kind = (unsigned char)kind; pool[0].bits = (unsigned char)((op ? 4 : 0) | 0x93); pool[0].c6 = (unsigned char)c6; pool_cell[0][0] = 3; pool_cell[0][1] = 4; npool = 1; }
            memset(scr, 0xee, sizeof scr); memset(g_level_map, 0, 128 * 8 * 2); scr[0] = 1; scr[1] = (unsigned char)t; scr[2] = 4; scr[3] = 3; scr[4] = (unsigned char)(t == 11 ? 11 + k % 4 : 0x2b); scr[5] = 3;
            if (t == 11) scr[4] = (unsigned char)(11 + (k % 4)), npc_row = (k & 4) ? -1 : 1;
            flags[0x46] = 0; flags[0x3d] = 0; flags[0x20] = 0; flags[0x3c] = 0; mouse_script();
            memset(g_party, 0, sizeof g_party); g_party[1].status = 0;
            before = snap(ex, 11); script_run_trigger(0); after = snap(ex, 11); if (before != after) { bad++; t_line("STATE CHANGED at source line %d", __LINE__); }
            { char w[60]; sprintf(w, "trig.t%d.o%d", t, k);
              t_line("%s obj=%02x%02x%02x%02x%02x%02x%02x map0=%04x fix0=%04x ev=%d page=%d wr=%08lx log:%s", w, pool[0].kind, pool[0].bits, pool[0].c2, pool[0].p3, pool[0].p4, pool[0].p5, pool[0].c6,
                     g_level_map[4 * 10 + 3], *(unsigned short *)(FIX(0) + 20), g_pending_story_event, g_draw_page, wr_crc(), lg); ll = 0; lg[0] = 0; }
        }
    }
    /* the sub-events 11..14 of type 11, with the story flags in the several states; type 13 breaking the wall closes the object */
    for (c = 0; c < 4; c++) for (k = 0; k < 4; k++) {
        reset_state(); memset(pool, 0, sizeof pool); pool[0].kind = 1; pool[0].bits = 4; pool_cell[0][0] = 3; pool_cell[0][1] = 4; npool = 1;
        memset(g_party, 0, sizeof g_party); g_party[1].status = (unsigned short)(c & 1 ? 0x4000 : 0); npc_row = c & 2 ? -1 : 1; g_level_header.width = 10;
        flags[0x46] = (unsigned char)(c == 3); memset(scr, 0, sizeof scr); scr[0] = 2; scr[1] = 11; scr[2] = 4; scr[3] = 3; scr[4] = (unsigned char)(11 + k); scr[6] = 5; scr[7] = 1; scr[8] = 1; scr[9] = 1; scr[10] = 0x34; scr[11] = 0x12;
        script_run_trigger(0); t_line("trig.sub%d.c%d obj=%02x flags46=%d ev=%d log:%s", 11 + k, c, pool[0].bits, flags[0x46], g_pending_story_event, lg); ll = 0; lg[0] = 0;
    }
    /* sound / music / flag / event entries read their payload: int at p+4 (two bytes read as the low half), the entry before the end, several entries in a row */
    reset_state(); memset(scr, 0, sizeof scr); scr[0] = 5;
    scr[1] = 5; scr[2] = 1; scr[3] = 2; scr[4] = 0x34; scr[5] = 0x12;                       /* entry 0: type 5 */
    scr[6] = 6; scr[7] = 1; scr[8] = 2; scr[9] = 0x78; scr[10] = 0x56;                     /* entry 1 starts at s+5: p[1] = s[6] */
    scr[11] = 8; scr[12] = 0; scr[13] = 0; scr[14] = 20; scr[15] = 0;
    scr[16] = 9; scr[17] = 0; scr[18] = 0; scr[19] = 21; scr[20] = 0;
    scr[21] = 10; scr[22] = 0; scr[23] = 0; scr[24] = 22; scr[25] = 0;
    script_run_trigger(0); flush_log("trig.chain5");
    for (n = 1; n <= 5; n++) { reset_state(); scr[0] = (unsigned char)n; script_run_trigger(0); { char id[20]; sprintf(id, "trig.chain.count%d", n); flush_log(id); } }
    /* case 12 sets the pending event, case 3 aims the missile for every direction byte */
    for (k = 0; k < 9; k++) {
        reset_state(); memset(scr, 0, sizeof scr); scr[0] = 2; scr[1] = 3; scr[2] = (unsigned char)(2 + k); scr[3] = (unsigned char)(5 + k); scr[4] = (unsigned char)(0x30 + k); scr[5] = (unsigned char)k;
        scr[6] = 12; scr[9] = (unsigned char)(0x40 + k); g_pending_story_event = 0; script_run_trigger(0); { char id[20]; sprintf(id, "trig.missile%d ev=%d", k, g_pending_story_event); flush_log(id); }
    }
    /* the pictures entry (type 7): twice, with the draw page 0 and 1 */
    for (k = 0; k < 2; k++) {
        reset_state(); memset(scr, 0, sizeof scr); scr[0] = 2; scr[1] = 7; scr[4] = 0x21; scr[6] = 5; scr[9] = 0x77; g_draw_page = k; mouse_script();
        script_run_trigger(0); { char id[30]; sprintf(id, "trig.picture.page%d>%d", k, g_draw_page); flush_log(id); }
    }
    /* trigger table index: n * 0x1a */
    for (n = 0; n < 40; n += 13) {
        reset_state(); memset(scr, 0, sizeof scr); for (i = 0; i < 40; i++) { sc = scr + i * 26; sc[0] = 1; sc[1] = 5; sc[4] = (unsigned char)(i + 100); }
        script_run_trigger(n); { char id[20]; sprintf(id, "trig.index%d", n); flush_log(id); }
    }
    /* random scripts: all types incl. undefined ones (the entry is skipped), 1 to 5 entries, a pool of objects, stop by a cinematic */
    for (seed = 0; seed < 6; seed++) {
        unsigned long lc = 0, wc = 0; int nstop = 0;
        for (n = 0; n < 150; n++) {
            reset_state(); fixtures(seed * 1000 + n, 6); t_seed((unsigned long)(1000 + seed * 1000 + n) * 2654435761UL); memset(scr, 0, sizeof scr);
            memset(pool, 0, sizeof pool); npool = 6;
            for (i = 0; i < 6; i++) { pool[i].kind = (unsigned char)(t_rand_n(3) ? t_rand_n(8) : 1); pool[i].bits = (unsigned char)t_rand(); pool[i].c6 = (unsigned char)t_rand_n(2); pool_cell[i][0] = (int)t_rand_n(5); pool_cell[i][1] = (int)t_rand_n(5); }
            for (i = 0; i < 6; i++) *(unsigned short *)(FIX(i) + 14) = 0x54;
            scr[0] = (unsigned char)(1 + t_rand_n(5)); for (i = 1; i < 26; i++) scr[i] = (unsigned char)t_rand_n(i % 5 == 1 ? 14 : i % 5 == 2 ? 5 : i % 5 == 3 ? 5 : 20);
            for (i = 0; i < 5; i++) { if (scr[1 + 5 * i] == 11 && t_rand_n(2)) scr[1 + 5 * i + 3] = (unsigned char)(10 + t_rand_n(4)); }
            for (i = 0; i < 5; i++) if (scr[1 + 5 * i] == 7) scr[1 + 5 * i] = 0xff;      /* no pictures in the batch (they need the mouse script) */
            flags[0x3d] = (unsigned char)t_rand_n(2); flags[0x20] = (unsigned char)t_rand_n(2); flags[0x3c] = (unsigned char)t_rand_n(2); npc_row = (int)t_rand_n(3) - 1;
            memset(g_party, 0, sizeof g_party); for (i = 0; i < 4; i++) { g_party[i].status = (unsigned short)(t_rand_n(3) ? 0 : t_rand()); strcpy(g_party[i].name, t_rand_n(3) ? "NAME" : "TATIAN"); }
            before = snap(ex, 11); script_run_trigger(0); after = snap(ex, 11); if (before != after) { bad++; t_line("STATE CHANGED at source line %d", __LINE__); }
            lc = t_crc(lc, lg, strlen(lg)); wc = t_crc_long(wc, (long)wr_crc()); if (strstr(lg, " cine")) nstop++;
        }
        t_line("trig.random.s%u 150 scripts log=%08lx written=%08lx cinematics=%d", seed, lc, wc, nstop);
    }
    t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
