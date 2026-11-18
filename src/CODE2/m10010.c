#include "farproc.h"
/* Module: script_open_door_fixture, story_strahd_returns, story_possess_member, story_irmgarde_breaks_wall, script_run_trigger */

/* ---- from build/var/mod/parts/p10010.c */
/* script_open_door_fixture @ 00010010: mark the door at (x, y) */
 
#include "world.h"
#define g_fixture0_type (*(unsigned short *)((char *)&B00072238_dL + 14)) /* STANDIN: view, B00072238_dL + 0xe */
#define g_fixture0_state (*(unsigned short *)((char *)&B00072238_dL + 20)) /* STANDIN: view, B00072238_dL + 0x14 */
extern unsigned char B00072238_dL[];
#define g_fixture0_row (*(short *)((char *)&B00072238_dL + 2)) /* STANDIN: view, B00072238_dL + 0x2 */
#define g_fixture0_col (*(short *)((char *)&B00072238_dL + 6)) /* STANDIN: view, B00072238_dL + 0x6 */
 
#define DR_KIND(i) (*(unsigned short *)((char *)&g_fixture0_type + (i) * 0x16))
#define DR_X(i)    (*(short *)((char *)&g_fixture0_col + (i) * 0x16))
#define DR_Y(i)    (*(short *)((char *)&g_fixture0_row + (i) * 0x16))
#define DR_ST(i)   (*(unsigned short *)((char *)&g_fixture0_state + (i) * 0x16))
void script_open_door_fixture(int x, int y)
{
    int i;
    for (i = 0; i < B00075618_b1.ndoor; i++) {
        if (DR_KIND(i) == 0x54 && DR_X(i) == x && DR_Y(i) == y) {
            DR_ST(i) &= 0xfe3f;
            DR_ST(i) |= 0x40;
            return;
        }
    }
}

#undef DR_KIND
#undef DR_X
#undef DR_Y
#undef DR_ST
/* ---- from build/var/mod/parts/p10074.c */
/* story_strahd_returns @ 00010074 */
#include "world.h"
struct R22 { unsigned char flags; char pad[2]; unsigned short type; char pad2[17]; };
extern unsigned char B00064d80_ay[];
#define g_monster_flags ((struct R22 *)((char *)&B00064d80_ay + 11)) /* STANDIN: view, B00064d80_ay + 0xb */
 
extern void dialogue_start_encounter(int); extern void quest_flag_set(int); extern void view_render_frame(void);
void story_strahd_returns(void)
{
    int i;
    dialogue_start_encounter(0x1c);
    quest_flag_set(0x3a);
    for (i = 0; i < B00075618_b1.nent; i++)
        if (g_monster_flags[i].type == 8) g_monster_flags[i].flags &= ~2;
    view_render_frame();
}

/* ---- from build/var/mod/parts/p100b8.c */
#include "chars.h"
#define M000718e0_iO ((char *)&B000718e0_iO)
/* story_possess_member: matched 2026-11-10 in module 0x10010. The else-branch loops count k only (the compiler makes the 0x248 offset itself; with an explicit off it strength-reduces name into a fourth induction register), and the flag is set before the possession byte. */
/* story_possess_member @ 000100b8: Strahd's possession: pick the first ordinary party member (not Irmgarde, Vladislav or Tatian) and mark them possessed */
int strcmp(const char *, const char *);
extern int quest_flag_test(int); extern void dialogue_start_encounter(int), quest_flag_set(int), quest_flag_clear(int);
#define g_member0_flags (B000718e0_iO[0].fl)
 extern unsigned char g_portrait_dirty; 
void story_possess_member(void)
{
    int k, off; char *name;
    if (quest_flag_test(0x3d) == 1) return;
    if (quest_flag_test(0x20)) {
        dialogue_start_encounter(9);
        quest_flag_set(0x3d);
        quest_flag_clear(0x3c);
        k = 0;
        off = 0;
        while (1) {
            (&g_portrait_dirty)[k] = 1;
            *(unsigned short *)((char *)&g_member0_flags + off) &= 0xfebf;
            off += 0x248;
            k++;
            if (k >= 4) break;
        }
    } else {
        if (quest_flag_test(0x3c)) return;
        for (k = 0; k < 4; k++) {
            if (!(*(unsigned short *)((char *)&g_member0_flags + k * 0x248) & 0xe000) && !(*(unsigned short *)((char *)&g_member0_flags + k * 0x248) & 0x80)) break;
        }
        if (k == 4) {
            for (k = 0; k < 4; k++) {
                if (!(*(unsigned short *)((char *)&g_member0_flags + k * 0x248) & 0xe000)) {
                    name = M000718e0_iO + k * 0x248;
                    if (strcmp(name, "IRMGARDE") && strcmp(name, "VLADISLAV") && strcmp(name, "TATIAN")) break;
                }
            }
        }
        dialogue_start_encounter(9);
        *(unsigned short *)((char *)&g_member0_flags + k * 0x248) |= 0x100;
        (&g_portrait_dirty)[k] = 1;
        quest_flag_set(0x3c);
    }
}

#undef M000718e0_iO
/* ---- from build/var/mod/parts/p101fc.c */
/* story_irmgarde_breaks_wall @ 000101fc */
#include "chars.h"
#include "world.h"
extern int quest_flag_test(int), party_find_npc(char *); extern void quest_flag_set(int);
extern struct CELL B000698e0_b7[];
#define g_map_cell_54 (*(unsigned short *)((char *)&B000698e0_b7 + 108)) /* STANDIN: view, B000698e0_b7 + 0x6c */
 extern int g_pending_story_event;  
int story_irmgarde_breaks_wall(void)
{
    int k, r;
    if (quest_flag_test(0x46) == 0) {
        k = party_find_npc("IRMGARDE");
        if (k == -1) { g_pending_story_event = 0x4a; return 0; }
        if ((*(unsigned short *)(CHAR_REC(k) + 0x10) & 0x5000) == 0) {
            r = B00075618_b1.w * 0x12;
            ((unsigned short *)&g_map_cell_54)[r] &= 0xffc0;
            quest_flag_set(0x46);
            g_pending_story_event = 0x33;
            return 1;
        }
    }
    return 0;
}

/* ---- from build/var/mod/parts/p102a8.c */
extern void script_open_door_fixture(int x, int y); /* module prototype */
extern void story_strahd_returns(void); /* module prototype */
extern void story_possess_member(void); /* module prototype */
extern int story_irmgarde_breaks_wall(void); /* module prototype */
/* script_run_trigger (module 0x10010, -3s -ox -oe -oa -ot -w0): MATCH with stand-ins (round 63 lane AG); see the STANDIN comments */
/* script_run_trigger @ 000102a8: run trigger script n: open/close/toggle doors, set wall decorations, spawn monsters, sounds, music, pictures, end the game */
#include "world.h"
struct OBJ { unsigned char kind; unsigned char f0 : 2, open : 1, f3 : 3, b6 : 1, b7 : 1; signed char c2; unsigned char p3, p4, p5, c6; };
union POS { int v; struct { unsigned short f; short i; } s; };
struct CELL { unsigned short deco : 6, rest : 10; };
extern unsigned char *g_level_trigger_scripts, g_text_buf[]; extern struct CELL B000698e0_b7[]; extern short g_held_item; extern unsigned char g_held_item_flag;
extern int g_draw_page, g_pending_story_event;
extern struct OBJ *level_find_cell_object(int, int); extern int door_try_toggle(int, int, struct OBJ *), cine_play(int), mouse_poll_buttons(void);
extern void missile_launch(int, int, int, int, int), snd_sfx_queue(int, int, int, int), snd_music_fade_out(int), snd_music_wait_fade(void), snd_music_play(int, int);
extern void quest_flag_set(int), quest_flag_clear(int), quest_flag_toggle(int), gfx_set_draw_page(unsigned char), cursor_hide(void), pf_video_copy_page(int), cursor_show(void), ui_draw_stone_frame(int, int, int, int, int), res_string_get(unsigned char *, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, unsigned char *, int); extern void gfx_page_show(int); extern void gfx_page_show_with_item(int, short, unsigned char);
void script_run_trigger(int n)
{
    unsigned char *s, *p; union POS Y, X; int t; volatile int stop; /* STANDIN: volatile keeps stop a memory variable with its frame slot below t (non-volatile: it is enregistered and the t webs take EBX in case 0); a volatile store keeps its place among the memory accesses, see the block below */ int k, m; struct OBJ *o;
    if (n == -1) return;
    { /* STANDIN: s = g_level_trigger_scripts + n * 0x1a split so that both memory reads (n, g_level_trigger_scripts) come before the volatile stop = 0 and the add after it, as in the original */
        int nn = n * 0x1a; /* STANDIN: copy-propagated; orders the read of n before stop = 0 */
        unsigned char *b = g_level_trigger_scripts; /* STANDIN: copy-propagated; orders the read of g_level_trigger_scripts before stop = 0 */
        stop = 0;
        s = b + nn; /* STANDIN: the add after stop = 0 */
    }
    for (k = 0, p = s; k < s[0]; p += 5, k++) {
        o = level_find_cell_object(p[3], p[2]);
        switch (p[1]) {
        case 0:
            if (o) {
                if (o->kind == 1) {
                    if (!o->c6) break;
                    t = o->open;
                    o->open = 1;
                    door_try_toggle(p[3], p[2], o);
                    o->open = t;
                } else o->open = 1;
            } else script_open_door_fixture(p[3], p[2]);
            break;
        case 1:
            if (!o) break;
            if (o->kind == 1) {
                if (o->c6) break;
                t = o->open;
                o->open = 1;
                door_try_toggle(p[3], p[2], o);
                o->open = t;
            } else o->open = 0;
            break;
        case 2:
            if (!o) break;
            if (o->kind == 1) {
                t = o->open;
                o->open = 1;
                door_try_toggle(p[3], p[2], o);
                o->open = t;
            } else if (o->kind == 6) o->open ^= 1;
            else o->f0 ^= 1;
            break;
        case 4:
            t = p[2] * B00075618_b1.w + p[3]; /* product first: sum in edx, stored, then copied to eax (original order) */
            B000698e0_b7[t].deco = p[4];
            break;
        case 3:
            m = p[4];
            X.s.i = p[3];
            Y.s.i = p[2];
            X.s.f = 0x8000;
            Y.s.f = 0x8000;
            missile_launch(m, (8 - p[5]) % 8 * 0x2d, 4, Y.v, X.v);
            break;
        case 11:
            if (p[4] == 11) story_strahd_returns();
            else if (p[4] == 12) story_possess_member();
            else if (p[4] == 13) { if (story_irmgarde_breaks_wall() && o) o->open = 0; }
            else { cine_play(p[4]); stop = 1; }
            break;
        case 5: snd_sfx_queue(*(int *)(p + 4), 0xff, 0, 0); break;
        case 6: snd_music_fade_out(0x9c4); snd_music_wait_fade(); snd_music_play(*(int *)(p + 4), 1); break;
        case 8: quest_flag_set(p[4]); break;
        case 9: quest_flag_clear(p[4]); break;
        case 10: quest_flag_toggle(p[4]); break;
        case 7:
            gfx_set_draw_page(g_draw_page ^ 1);
            cursor_hide();
            pf_video_copy_page(g_draw_page);
            cursor_show();
            gfx_set_draw_page(g_draw_page);
            ui_draw_stone_frame(g_draw_page, 0x10, 0x30, 0xc8, 0xc8);
            res_string_get(g_text_buf, p[4]);
            gfx_draw_text_wrapped(0, 0x10, 0x30, 10, 0xc8, g_text_buf, 1);
            gfx_page_show(g_draw_page);
            g_draw_page ^= 1;
            while (mouse_poll_buttons()) ;
            while (!mouse_poll_buttons()) ;
            while (mouse_poll_buttons()) ;
            gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
            g_draw_page ^= 1;
            break;
        case 12: g_pending_story_event = p[4]; break;
        }
        if (stop) break;
    }
}

