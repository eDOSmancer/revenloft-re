#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "world.h"
#include "records.h"
#include "t.h"
#include "state.h"
/* Cases of the trigger script tests trig1 (script_run_trigger through its UI, class 3) and trig2 (the rule of one
   operation, script_trigger_op, alone), docs/REFACTOR.md 6.4 step 3.11.  Both drivers link this file: the same
   generator gives the same inputs, and both print the same result lines (trig1 adds the log of the UI and sound calls
   on lines of their own, "ui...").  So trig2's expected file is trig1's without the ui lines: reference -> trig1 ->
   trig2.
   The callees of the rule part are fakes defined here and log into trig_log (the quest flags, the cell object lookup,
   the door toggle, the NPC lookup); the state they and the module change is CRC'd by trig_state_crc. */
extern unsigned char g_fixtures[450 * 0x16], g_monsters[100 * 0x16];
T_STATEDEF4 unsigned char g_portrait_dirty[4];   /* the four portrait flags, written as (&g_portrait_dirty)[member]: defined here with their full size (as a data
   stub the flag is one byte, and the writes for members 1..3 land in whatever stub follows it - step 3.10) */
extern unsigned short g_level_map[128 * 128];
extern struct party_member g_party[4];
extern P32T(uchar) g_level_trigger_scripts;
extern int g_pending_story_event, g_draw_page;
extern short g_held_item; extern unsigned char g_held_item_flag;

struct trig_obj { unsigned char kind, bits, c2, p3, p4, p5, c6, c7; };   /* bits: f0:2 open:1 (0x04) f3:3 b6 b7; c7: the byte behind (door_try_toggle writes door[7]) */
#define NPOOL 6
struct trig_obj trig_pool[NPOOL]; static int pool_cell[NPOOL][2];
unsigned char trig_flags[256]; static int npc_row;
/* the four scripts, and two bytes behind the last one: the sound and music operations read their id as an int at op + 4 (B180),
   the last operation of the last script two bytes past the script (lane 5.E: they were the driver's next statics, whose order
   and contents are the compiler's) */
static unsigned char scripts[4 * 26 + 2];

/* ---- the rule-side log */
char trig_log[1200]; static int ll;
static void L(const char *fmt, ...)
{
    va_list a; char b[80]; int n;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a);
    if (ll + n < (int)sizeof trig_log - 12) { strcpy(trig_log + ll, b); ll += n; }
    else if (ll < (int)sizeof trig_log - 12) { strcpy(trig_log + ll, " OVERFLOW"); ll = sizeof trig_log - 12; }
}

/* ---- fakes of the rule part's callees */
int quest_flag_test(int n) { L(" qt%d", n); return trig_flags[n & 255]; }
void quest_flag_set(int n) { L(" qs%d", n); trig_flags[n & 255] = 1; }
void quest_flag_clear(int n) { L(" qc%d", n); trig_flags[n & 255] = 0; }
void quest_flag_toggle(int n) { L(" qx%d", n); trig_flags[n & 255] ^= 1; }
int party_find_npc(char *name) { L(" npc(%s)", name); return npc_row; }
struct trig_obj *level_find_cell_object(int a, int b)
{
    int k; L(" find(%d,%d)", a, b);
    for (k = 0; k < NPOOL; k++) if (pool_cell[k][0] == a && pool_cell[k][1] == b) return &trig_pool[k];
    return 0;
}
int door_try_toggle(int a, int b, struct trig_obj *o)   /* records the open bit it sees, then changes the door as the game would */
{
    L(" door(%d,%d,%d,open=%d)", a, b, (int)(o - trig_pool), (o->bits >> 2) & 1);
    o->bits ^= 4; o->c7++; return o->c6;
}

/* ---- one case: the level state, four trigger scripts in the table; returns the script number to run (-1 sometimes) */
int trig_case(void)
{
    static const char *names[] = { "IRMGARDE", "VLADISLAV", "TATIAN", "ERASMUS", "KARL", "NAME" };
    static const unsigned short sts[] = { 0, 0, 0, 0x80, 0x100, 0x1000, 0x2000, 0x4000, 0x8000, 0x5000, 0x0140 };
    static const unsigned char fl[] = { 0x20, 0x3a, 0x3c, 0x3d, 0x3e, 0x46, 0x10, 0x00, 0xff };
    int i, k, n; unsigned char *op;
    ll = 0; trig_log[0] = 0;
    memset(trig_flags, 0, sizeof trig_flags);
    for (i = 0; i < 6; i++) trig_flags[fl[t_rand_n(9)]] = (unsigned char)t_rand_n(2);
    npc_row = (int)t_rand_n(5) - 1; if (npc_row == 3) npc_row = 1;
    g_level_header.width = (short)(5 + t_rand_n(8)); g_level_header.height = 10;
    for (i = 0; i < 128 * 8; i++) g_level_map[i] = (unsigned short)t_rand();
    g_level_header.n_fixtures = (short)t_rand_n(7);
    memset(g_fixtures, 0, 8 * 0x16);
    for (i = 0; i < 7; i++) {
        unsigned char *f = g_fixtures + i * 0x16;
        *(unsigned short *)(f + 14) = (unsigned short)(t_rand_n(3) ? 0x54 : t_rand_n(0x60));
        *(short *)(f + 2) = (short)t_rand_n(5); *(short *)(f + 6) = (short)t_rand_n(5);
        *(unsigned short *)(f + 20) = (unsigned short)t_rand();
    }
    g_level_header.n_monsters = (short)t_rand_n(12);
    for (i = 0; i < 12; i++) { g_monsters[i * 0x16 + 11] = (unsigned char)t_rand(); *(unsigned short *)(g_monsters + i * 0x16 + 14) = (unsigned short)(t_rand_n(3) ? 8 : t_rand_n(20)); }
    memset(g_party, 0, sizeof g_party); memset(g_portrait_dirty, 0, 4);
    for (i = 0; i < 4; i++) { strcpy(g_party[i].name, names[t_rand_n(6)]); g_party[i].status = sts[t_rand_n(11)]; }
    for (i = 0; i < 4 && (g_party[i].status & 0xe080); i++) ;
    if (i == 4) g_party[0].status = 0;      /* (no member story_possess_member could take: it would mark "member 4", the bytes behind
                                               the party records - B202; what lies there depends on the link, step 3.10) */
    for (k = 0; k < NPOOL; k++) {
        trig_pool[k].kind = (unsigned char)(t_rand_n(3) ? (t_rand_n(2) ? 1 : 6) : t_rand_n(8));
        trig_pool[k].bits = (unsigned char)t_rand(); trig_pool[k].c2 = (unsigned char)t_rand(); trig_pool[k].p3 = trig_pool[k].p4 = trig_pool[k].p5 = 0;
        trig_pool[k].c6 = (unsigned char)t_rand_n(2); trig_pool[k].c7 = 0;
        pool_cell[k][0] = (int)t_rand_n(5); pool_cell[k][1] = (int)t_rand_n(5);
    }
    g_pending_story_event = (int)t_rand_n(3) ? 0 : (int)t_rand_n(100);
    g_draw_page = (int)t_rand_n(2); g_held_item = (short)t_rand_n(300); g_held_item_flag = (unsigned char)t_rand_n(4);
    for (n = 0; n < 4; n++) {
        unsigned char *s = scripts + n * 26;
        for (i = 0; i < 26; i++) s[i] = (unsigned char)t_rand();
        s[0] = (unsigned char)(t_rand_n(8) ? 1 + t_rand_n(5) : 0);
        for (k = 0, op = s; k < 5; k++, op += 5) {
            int t = (int)t_rand_n(16);
            op[1] = (unsigned char)(t == 15 ? 0xff : t > 13 ? 13 : t);
            op[2] = (unsigned char)t_rand_n(5); op[3] = (unsigned char)t_rand_n(5);
            if (op[1] == 11) op[4] = (unsigned char)(t_rand_n(4) ? 11 + t_rand_n(3) : t_rand_n(40));
            else if (op[1] >= 8 && op[1] <= 10) op[4] = fl[t_rand_n(9)];
            else op[4] = (unsigned char)t_rand_n(t_rand_n(2) ? 64 : 256);
            op[5] = (unsigned char)t_rand_n(t_rand_n(2) ? 9 : 256);
        }
    }
    P32_SET(g_level_trigger_scripts, scripts);
    return t_rand_n(20) ? (int)t_rand_n(4) : -1;
}

/* the state a script may change, as one CRC (the cell objects, the fixtures and monsters in use, the map rows, the party
   and portraits, the quest flags, the pending story event, the draw page) */
unsigned long trig_state_crc(void)
{
    unsigned long c = t_crc(0, trig_pool, sizeof trig_pool);
    c = t_crc(c, g_fixtures, 8 * 0x16); c = t_crc(c, g_monsters, 12 * 0x16); c = t_crc(c, g_level_map, 128 * 8 * 2);
    c = t_crc(c, g_party, sizeof g_party); c = t_crc(c, g_portrait_dirty, 4); c = t_crc(c, trig_flags, sizeof trig_flags);
    c = t_crc_long(c, g_pending_story_event); c = t_crc_long(c, g_draw_page);
    return c;
}
