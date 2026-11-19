#include <string.h>
#include "t.h"
/* Cases of the spell target tests tgt1 (the pickers of cast.c, class 3: prompt, mouse wait) and tgt2 (the target
   rules of target.c alone), docs/REFACTOR.md 6.4 step 3.11.  Both drivers link this file: the same generator gives
   the same inputs, and both print the same result lines (tgt1 adds the log of the prompt and wait calls on lines of
   their own, "ui...").  So tgt2's expected file is tgt1's without the ui lines: reference -> tgt1 -> tgt2.
   The two non-UI callees of the rules (the hostile type predicate and the sprite screen box of the engine) are
   fakes defined here, answering from the case's masks. */
extern unsigned char g_view_draw_list[17600], g_monsters[2200];
extern unsigned short g_view_draw_count[2];
extern int g_draw_page, g_party_facing;
extern unsigned char g_opt_step_movement;

#define DIR_CASES 400
#define MON_CASES 500
struct tgt_click { short x, y, buttons; };
struct tgt_case { int mode, step, facing, nclicks; struct tgt_click click[6]; };
struct tgt_case tc;
unsigned long tgt_hostile_mask, tgt_box_mask;

int mon_type_is_hostile(int t) { return (int)((tgt_hostile_mask >> (t & 31)) & 1); }
int view_sprite_screen_box(void *e, int mn)
{
    int d = (int)((unsigned char *)e - g_view_draw_list) % 0x2260 / 0x16; mn = mn;
    return (int)((tgt_box_mask >> (d & 31)) & 1);
}

/* direction picker: the step-movement option, the facing, 1..4 clicks of which only the last one is sure to be
   inside the view (x 4 .. 0x103, y 0x20 .. 0x11f; the others hit the edges or lie anywhere) */
void tgt_dir_case(void)
{
    static const short XB[] = { 2, 3, 4, 0x103, 0x104, 0x200, -1 }, YB[] = { 0x1f, 0x20, 0x9f, 0xa0, 0xa1, 0x11f, 0x120, 0, 0x300 };
    int q;
    tc.mode = (int)t_rand_n(2); tc.step = t_rand_n(4) == 0; tc.facing = (int)t_rand_n(360); tc.nclicks = 1 + (int)t_rand_n(4);
    for (q = 0; q < tc.nclicks; q++) {
        if (q < tc.nclicks - 1) {
            tc.click[q].x = (short)(t_rand_n(2) ? XB[t_rand_n(7)] : (int)t_rand_n(0x120));
            tc.click[q].y = (short)(t_rand_n(2) ? YB[t_rand_n(9)] : (int)t_rand_n(0x140));
        } else {
            tc.click[q].x = (short)(t_rand_n(3) ? 4 + (int)t_rand_n(0x100) : (t_rand_n(2) ? 4 : 0x103));
            tc.click[q].y = (short)(t_rand_n(3) ? 0x20 + (int)t_rand_n(0x100) : YB[1 + t_rand_n(5)]);
        }
        tc.click[q].buttons = 1;
    }
    g_opt_step_movement = (unsigned char)tc.step; g_party_facing = tc.facing;
}

/* monster picker: the draw list of the page not drawn (0..5 entries in a shuffled drawing order, kinds 0 = monster
   or 1..3, monster index, screen box), the entry behind the end, the monster types, the masks of the two fakes, and
   2..5 clicks (on a box, in the view, outside it) ending with a right click (the picker's cancel) */
void tgt_mon_case(void)
{
    int pg = (int)t_rand_n(2), cnt = (int)t_rand_n(6), ord[5], e, q; unsigned char *b;
    memset(g_view_draw_list, 0, sizeof g_view_draw_list); memset(g_monsters, 0, sizeof g_monsters);
    g_draw_page = pg; g_view_draw_count[0] = g_view_draw_count[1] = 0; g_view_draw_count[pg ^ 1] = (unsigned short)cnt;
    for (e = 0; e < 5; e++) ord[e] = e;
    for (e = 4; e > 0; e--) { int k = (int)t_rand_n(e + 1), tmp = ord[e]; ord[e] = ord[k]; ord[k] = tmp; }
    for (e = 0; e < 6; e++) {
        b = g_view_draw_list + (pg ^ 1) * 0x2260 + e * 0x16;
        *(unsigned short *)(b + 10) = (unsigned short)(e < 5 ? ord[e] : 9);
        *(unsigned short *)(b + 6) = (unsigned short)t_rand_n(6);
        *(short *)(b + 8) = (short)(t_rand_n(3) ? 0 : 1 + (int)t_rand_n(3));
        *(unsigned short *)(b + 14) = (unsigned short)t_rand_n(240); *(unsigned short *)(b + 16) = (unsigned short)(*(unsigned short *)(b + 14) + 1 + t_rand_n(60));
        *(unsigned short *)(b + 18) = (unsigned short)t_rand_n(240); *(unsigned short *)(b + 20) = (unsigned short)(*(unsigned short *)(b + 18) + 1 + t_rand_n(60));
    }
    for (e = 0; e < 6; e++) *(unsigned short *)(g_monsters + e * 0x16 + 14) = (unsigned short)t_rand_n(32);
    tgt_hostile_mask = t_rand() | t_rand(); tgt_box_mask = t_rand_n(4) ? 0xffffffffUL : t_rand();
    tc.nclicks = 2 + (int)t_rand_n(4);
    for (q = 0; q < tc.nclicks; q++) {
        int how = (int)t_rand_n(6);
        if (q == tc.nclicks - 1 || (how == 0 && t_rand_n(2))) { tc.click[q].x = (short)t_rand_n(0x140); tc.click[q].y = (short)t_rand_n(0x140); tc.click[q].buttons = 2; }
        else if (how <= 3) {
            b = g_view_draw_list + (pg ^ 1) * 0x2260 + (int)t_rand_n(5) * 0x16;
            tc.click[q].x = (short)(*(unsigned short *)(b + 14) + (int)t_rand_n(*(unsigned short *)(b + 16) - *(unsigned short *)(b + 14) + (how == 3)));   /* how 3: one past the box possible */
            tc.click[q].y = (short)(0x20 + *(unsigned short *)(b + 18) + (int)t_rand_n(*(unsigned short *)(b + 20) - *(unsigned short *)(b + 18) + (how == 3))); tc.click[q].buttons = 1;
        } else { tc.click[q].x = (short)t_rand_n(0x120); tc.click[q].y = (short)t_rand_n(0x140); tc.click[q].buttons = 1; }
    }
}
