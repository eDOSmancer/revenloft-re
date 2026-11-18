#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
#include "records.h"
int g_quest_flags[8];
/* the party records, 4 x 0x248 bytes at 0x718e0, are one object (include/chars.h, docs/BSS.md) */
struct party_member g_party[4];   /* the four character records (include/records.h, include/chars.h) */
unsigned short g_level_map[128 * 128];   /* the map: one cell word per square */
char g_sintab_table_dl[640];
char g_sintab_table_hm[640];
char *g_tile_data_ptr[256];
struct placed_object g_floor_items[300];
struct view_column g_view_columns[256];
int g_view_scale_table[256];
struct monster g_monsters[100];
char g_msg_text[2048];
/* BSS end */
#define g_member0_flags (*(unsigned char (*)[568])((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */

/* Module: view_set_facing, quest_flag_set, quest_flag_clear, quest_flag_toggle, quest_flag_test, hud_msg_post, hud_msg_draw,
   hud_msg_update, hud_msg_expire, FUN_0002c328, res_string_get, ui_draw_stone_frame, hud_party_say, party_random_able_member,
   party_find_by_condition, story_party_remark, story_event_dispatch, party_expire_hand_timers, hud_expire_spell_panels, party_poison_disease_tick, clock_set,
   clock_advance_time, level_find_cell_object, level_door_open_state, level_cell_object_facing, hud_draw_view_frame, gfx_present_page, hud_draw_hand_button,
   level_animate_wall_textures, snd_start_area_music, snd_update_ambient, view_render_frame, party_status_icon, hud_draw_party_panels, move_clamp_axis,
   move_set_limit, move_clear_velocity, move_reset_limits, script_run_timed_triggers, view_set_palette_set, view_redraw_screen, game_pause,
   game_main_loop, gfx_clear_both_pages, sys_check_disk_space, game_init, game_exit, main */
/* ---- from build/var/mod/parts/p2c0c0.c */
/* view_set_facing @ 0002c0c0 */
extern unsigned char g_opt_step_movement; extern int g_party_facing;
void view_set_facing(int a)
{
    if (g_opt_step_movement) g_party_facing = (((a / 45 + 1) % 8) / 2) * 90;
    else g_party_facing = a;
}

/* ---- from build/var/mod/parts/p2c124.c */
/* (quest_flag_set and quest_flag_test are defined in this module) */
/* MATCH (round 66 lane BA): story_event_dispatch, 5688/5688, flags -3s -ox -oe -oa -ot -w0
   (python3 tools/realcc.py match CODE.2 <file> "-3s -ox -oe -oa -ot -w0": quest_flag_set, quest_flag_test, story_event_dispatch MATCH).
   Key: the flag test / set are the module's own functions quest_flag_test / quest_flag_set, defined earlier in the module
   and expanded in line under -oe (<= 20 nodes).  An expanded call gives the same instructions as the macro but two more
   savings-4 conflicts (the argument copy and the f piece) at the head of its case, and a named result `r = call;`
   adds one more (a copy after the sar result that decides shape A when it is allocated first).  These change the
   ShellSort order of the savings-4 tie group, which decides each test's shape.  Calls in the second operand of && / ||
   and in comma expressions are not expanded (cases 56, 84 keep real calls, as in the original).
   Per site (layout order: shape, source form):  0x92 A macro | 0x84 A call+r | 0x4b(c10) B macro | 0x4c B macro |
   0x30 B call | 0x49 B macro | 0x4b(c28) A call+r | 0x4d C macro | 0xac B macro | 0x3e A call+r | 0x4e B macro |
   0xaf B call+r | 0x2b B macro | 0x38 B call | 0x4a A macro | 0xbd B call | 9 C macro | 0x50 B call | 0x17 B call |
   0xd1 B call | 0x28 B macro.  Sets: SETF(0x55) macro, quest_flag_set for 0xca and 0xcf.  Case 20 as nested ifs (the
   0x30 test is expanded only outside the comma/&& form); case 96 names the
   rand() result in place (one more savings-4 conflict in the tail).  Found with build/var/r66ba/s3.c (splice simulator
   over per-case conflict segments, ShellSort + K/tA/tS/R model, verified against the real compiler).
   The macro/call choice per site and the named r exist only for the bytes (marked STANDIN). */
#include <stdlib.h>
extern int g_quest_flags[8];
extern unsigned g_pending_story_event;
extern void party_elf_vision(void);
extern int party_has_item(int), party_find_npc(char *);
void quest_flag_set(int i) { g_quest_flags[i / 32] |= 1 << (i % 32); }

/* ---- from build/var/mod/parts/p2c160.c */
/* quest_flag_clear, quest_flag_test: bit clear / test in g_quest_flags */
extern int g_quest_flags[8];
void quest_flag_clear(int i) { g_quest_flags[i / 32] &= ~(1 << (i % 32)); }

/* ---- from build/var/mod/parts/p2c1a0.c */
#define g_quest_flags ((unsigned *)g_quest_flags)
/* quest_flag_set, quest_flag_toggle: bit set / toggle in g_quest_flags */


void quest_flag_toggle(int i) { g_quest_flags[i / 32] ^= 1 << (i % 32); }

#undef g_quest_flags
/* ---- from build/var/mod/parts/p2c1dc.c */
extern int g_quest_flags[8];
extern unsigned g_pending_story_event;
extern void party_elf_vision(void);
extern int party_has_item(int), party_find_npc(char *);

int quest_flag_test(int i) { return (g_quest_flags[i / 32] & (1 << (i % 32))) >> (i % 32); }

/* ---- from build/var/mod/parts/p2c21c.c */
/* hud_msg_post @ 0002c21c */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int pf_ticks(void);
extern int g_msg_expire_tick; extern unsigned char g_msg_pending; extern char g_msg_text[2048];
void hud_msg_post(const char *s)
{
    g_msg_expire_tick = pf_ticks() + 0x5a;
    strcpy(g_msg_text, s);
    g_msg_pending = 1;
}

/* ---- from build/var/mod/parts/p2c258.c */
/* hud_msg_draw @ 0002c258 */
extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void text_draw_at(int, int, void *, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern unsigned char g_msg_pending; extern int g_draw_page, g_msgline_saved_rect; extern char g_msg_text[2048];
void hud_msg_draw(void)
{
    if (g_msg_pending) {
        gfx_set_draw_page(g_draw_page);
        gfx_draw_image(0, 0x106, 0x20, g_msgline_saved_rect);
        text_draw_at(0x107, 0x22, g_msg_text, 1);
        gfx_page_copy_region(g_draw_page, 0x106, 0x20, 0xc, 0x100);
        g_msg_pending = 0;
    }
}

/* ---- from build/var/mod/parts/p2c2c4.c */
extern void hud_msg_draw(void); /* module prototype */
#define pf_ticks ((unsigned (*)(void))pf_ticks)
/* hud_msg_expire @ 0002c2cc */
 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;

void hud_msg_expire(void);
void hud_msg_update(void) { hud_msg_draw(); hud_msg_expire(); }

 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;


void hud_msg_expire(void)
{
    if (pf_ticks() > g_msg_expire_tick) {
        gfx_set_draw_page(g_draw_page);
        gfx_draw_image(0, 0x106, 0x20, g_msgline_saved_rect);
        g_msg_expire_tick = -1;
        gfx_page_copy_region(g_draw_page, 0x106, 0x20, 0xc, 0x100);
    }
}

#undef pf_ticks
/* ---- from build/var/mod/parts/p2c328.c */
/* FUN_0002c328 @ 0002c328: roll n dice of d sides, each plus b, then add bonus; at least 1 */
int rand(void);
#pragma aux FUN_0002c328 modify [ebx ecx edx];
int FUN_0002c328(int n, int d, int b, int bonus)
{
    int t, k;
    t = 0;
    for (k = 0; k < n; k++) {
        t += ((unsigned)rand() * d >> 15) + 1;
        t += b;
    }
    t += bonus;
    if (t < 1) t = 1;
    return t;
}

/* ---- from build/var/mod/parts/p2c368.c */
/* res_string_get @ 0002c368: read string n of the open string file into buf (stored XOR 0xdc) */
extern void pf_file_seek(int, int, int), pf_file_read(void *, unsigned, int); extern int g_text_fd;
void res_string_get(unsigned char *buf, int n)
{
    int off; unsigned short len;
    pf_file_seek(n * 4 + 4, 0, g_text_fd);
    pf_file_read(&off, 4, g_text_fd);
    pf_file_seek(off, 0, g_text_fd);
    pf_file_read(&len, 2, g_text_fd);
    pf_file_read(buf, len, g_text_fd);
    buf[len] = 0;
    if (len) do buf[len - 1] ^= 0xdc; while (--len);
}

/* ---- from build/var/mod/parts/p2c40c.c */
/* Round 41: MATCH in module 0x2c0c0 (-3s -ox -oe -oa -ot). The top/bottom loop counts from 0 like the right-edge loop (i < (w - 0x40) / 2, x + i and x + w - 0x10 - i): the loop optimiser builds both inductions and the replaced bound, which gives the original preheader (x + w recomputed, one load of x for the bound and the start, bound in a frame slot). Round 15 had this shape but an early ebx/esi tie moved in the module text of that time; in the current module text it does not. Earlier notes (rounds 15-39) described the pointer-form loop. */
int rand(void);
extern void res_load(int, int), pagestack_push(int), gfx_draw_res_clip(int, int, int, int, int), pagestack_pop(void);
extern int g_res_base_hud;
void ui_draw_stone_frame(int win, int x, int y, int w, int h)
{
    int i, j, k, e;
    if (w < 0x40) w = 0x40;
    if (h < 0x50) h = 0x50;
    w = w + 0x1f & ~0x1f;
    h = h + 0xf & ~0xf;
    res_load(g_res_base_hud + 0x29, 0);
    res_load(g_res_base_hud + 0x2a, 0);
    res_load(g_res_base_hud + 0x2b, 0);
    pagestack_push(win);
    gfx_draw_res_clip(8, x - 0x10, y - 8, g_res_base_hud + 0x29, 0);
    gfx_draw_res_clip(4, x + w, y - 8, g_res_base_hud + 0x29, 0);
    gfx_draw_res_clip(7, x + w, y + h, g_res_base_hud + 0x29, 0);
    gfx_draw_res_clip(0xb, x - 0x10, y + h, g_res_base_hud + 0x29, 0);
    gfx_draw_res_clip(0, x + (w - 0x40) / 2, y - 0x20, g_res_base_hud + 0x2a, 0);
    gfx_draw_res_clip(1, x + (w - 0x40) / 2, y + h, g_res_base_hud + 0x2a, 0);
    gfx_draw_res_clip(0, x + w, (h - 0x50) / 2 + y, g_res_base_hud + 0x2b, 0);
    for (j = 0; j < h; j += 8) gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 9, x - 0x10, y + j, g_res_base_hud + 0x29, 0);
    for (j = 0; j < (h - 0x50) / 2; j += 8) {
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 5, x + w, y + j, g_res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 5, x + w, y + h - 8 - j, g_res_base_hud + 0x29, 0);
    }
    for (i = 0; i < (w - 0x40) / 2; i += 0x10) {
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 0xc, x + i, y - 8, g_res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 0xc, x + w - 0x10 - i, y - 8, g_res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 0xe, x + i, y + h, g_res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 0xe, x + w - 0x10 - i, y + h, g_res_base_hud + 0x29, 0);
    }
    for (i = 0; i < w; i += 0x10)
        for (j = 0; j < h; j += 8) gfx_draw_res_clip((unsigned)rand() * 4 >> 15, x + i, y + j, g_res_base_hud + 0x29, 0);
    pagestack_pop();
}

/* ---- from build/var/mod/parts/p2c77c.c */
extern void res_string_get(unsigned char *buf, int n); /* module prototype */
extern void ui_draw_stone_frame(int win, int x, int y, int w, int h); /* module prototype */
#include "chars.h"
#define M000718e0_iO ((char *)&g_party)
/* hud_party_say @ 0002c77c: party member i says string s: bubble sized to the text, portrait, text, wait for a click */
void *memset(void *, int, unsigned);
extern void *mem_alloc(int); extern void gfx_page_show_back(void), gfx_set_draw_page(unsigned char), dialogue_expand_alternatives(unsigned char *, char *, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, char *, int); extern void gfx_draw_res(int, int, int, int, int), snd_play_voice(int), gfx_page_show(int), sys_wait_ticks(unsigned, int), ui_click_flush(void), snd_sfx_stop(void), mem_free(void *);
extern int mouse_poll_buttons(void);
extern int g_draw_page, g_res_base_portraits, g_speech_voice, g_snd_base_dialogue; extern unsigned char g_text_buf[];  extern short g_move_panel_active, g_view_zone_active;
void hud_party_say(int i, int s)
{
    char *buf; int n, pic;
    buf = mem_alloc(0x800);
    memset(buf, 0, 0x800);
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
    res_string_get(g_text_buf, s);
    dialogue_expand_alternatives(g_text_buf, buf, 0x800);
    n = gfx_draw_text_wrapped(1, 0x7e, 0x55, 0xc, 0x96, buf, 1);
    n++;
    pic = *(unsigned char *)(M000718e0_iO + i * 0x248 + 0x13) * 0x17 + g_res_base_portraits + *(signed char *)(M000718e0_iO + i * 0x248 + 0x12);
    if (*(unsigned short *)(M000718e0_iO + i * 0x248 + 0x10) & 0x100) pic += 0x2e;
    ui_draw_stone_frame(g_draw_page, 0x20, 0x50, n * 0xc + 0x5e, 0xa0);
    gfx_draw_res(0, 0x24, 0x86, pic, 1);
    gfx_draw_text_wrapped(1, 0x7e, 0x55, 0xc, 0x96, buf, 1);
    if (g_speech_voice) snd_play_voice(g_snd_base_dialogue + g_speech_voice);
    gfx_page_show(g_draw_page);
    g_move_panel_active = 0;
    g_view_zone_active = 0;
    g_draw_page ^= 1;
    sys_wait_ticks(9, 0);
    while (mouse_poll_buttons()) ;
    while (!mouse_poll_buttons()) ;
    while (mouse_poll_buttons()) ;
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
    ui_click_flush();
    if (g_speech_voice) {
        snd_sfx_stop();
        g_speech_voice = 0;
    }
    mem_free(buf);
}

#undef M000718e0_iO
/* ---- from build/var/mod/parts/p2c924.c */
/* party_random_able_member @ 0002c924: pick a random living, able party member */
#include "chars.h"
int rand(void);
#define M000718f0_hO (*(unsigned short *)((char *)&g_member0_flags)) /* STANDIN: the first bytes of the object */

#define CH10(k) (*(unsigned short *)((char *)&M000718f0_hO + (k) * 0x248))
int party_random_able_member(void)
{
    int k, start;
    start = ((unsigned)rand() << 2) >> 15;
    k = start;
    do {
        if (!(CH10(k) & 0x80) && !(CH10(k) & 0xf240)) break;
        k = (k + 1) % 4;
    } while (k != start);
    while (CH10(k) & 0xf240) k = (k + 1) % 4;
    return k;
}

#undef CH10
/* ---- from build/var/mod/parts/p2ca2c.c */
/* MATCH (round 47): the record pointer is `p = &g_party[i]` at the loop top of an index loop (recipes 127 / 144), struct party_member from include/records.h. The stepped pointer in the for clauses put `mov eax, OFFSET` ahead of the hoisted load of n; as a strength-reduction temp its initialiser follows it, as in the original. Earlier notes (rounds 40-41: `for (...; i < 4 && r == -1; ...)`, q = p for the cases) still hold. */
/* party_find_by_condition @ 0002ca2c: first able party member that meets condition n (alignment, high/low ability, race, gender, class), -1 if none */
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)

int party_find_by_condition(int n)
{
    int r, i; struct party_member *p, *q;
    r = -1;
    for (i = 0; i < 4 && r == -1; i++) {
        p = &M000718e0_iO[i];
        q = p;
        if (p->status & 0xf240) continue;
        switch (n) {
        case 34: if (q->status & 0x80) r = i; break;
        case 0: if (q->alignment == 0) r = i; break;
        case 1: if (q->alignment == 2) r = i; break;
        case 2: if (q->alignment == 4) r = i; break;
        case 3: if (q->alignment == 1) r = i; break;
        case 4: if (q->alignment == 3) r = i; break;
        case 5: if (q->alignment == 5) r = i; break;
        case 6: if (q->ability[5][1] > 16) r = i; break;
        case 7: if (q->ability[5][1] < 10) r = i; break;
        case 8: if (q->ability[0][1] > 16) r = i; break;
        case 9: if (q->ability[0][1] < 10) r = i; break;
        case 10: if (q->ability[3][1] > 16) r = i; break;
        case 11: if (q->ability[3][1] < 10) r = i; break;
        case 12: if (q->ability[1][1] > 16) r = i; break;
        case 13: if (q->ability[1][1] < 10) r = i; break;
        case 14: if (q->ability[2][1] > 16) r = i; break;
        case 15: if (q->ability[2][1] < 10) r = i; break;
        case 16: if (q->ability[4][1] > 16) r = i; break;
        case 17: if (q->ability[4][1] < 10) r = i; break;
        case 18: if (q->race == 0) r = i; break;
        case 19: if (q->race == 5) r = i; break;
        case 20: if (q->race == 1) r = i; break;
        case 21: if (q->race == 4) r = i; break;
        case 22: if (q->race == 3) r = i; break;
        case 23: if (q->race == 2) r = i; break;
        case 24: if (q->race != 0 && q->race != 1) r = i; break;
        case 31: if (q->sex == 0) r = i; break;
        case 32: if (q->sex == 1) r = i; break;
        case 27: if (q->cls[0] == 1) r = i; break;
        case 25: if (q->cls[0] == 0 || q->cls[1] == 0 || q->cls[2] == 0) r = i; break;
        case 26: if (q->cls[0] == 2 || q->cls[1] == 2 || q->cls[2] == 2) r = i; break;
        case 30: if (q->cls[0] == 5 || q->cls[1] == 5 || q->cls[2] == 5) r = i; break;
        case 29: if (q->cls[0] == 3 || q->cls[1] == 3 || q->cls[2] == 3) r = i; break;
        case 28: if (q->cls[0] == 4 || q->cls[1] == 4 || q->cls[2] == 4) r = i; break;
        }
    }
    return r;
}

#undef M000718e0_iO
/* ---- from build/var/mod/parts/p2cd48.c */
extern int quest_flag_test(int i); /* module prototype */
extern void hud_party_say(int i, int s); /* module prototype */
extern int party_random_able_member(void); /* module prototype */
extern int party_find_by_condition(int n); /* module prototype */
/* story_party_remark @ 0002cd48: unless flag f (+0x80) is already set, say the first of up to four lines whose condition t holds (t == 0x21: always, by the party leader), then set the flag (party_random_able_member takes no arguments: the pushed s is the second argument of hud_party_say) */
 
extern int g_quest_flags[8];
void story_party_remark(int f, int t1, int s1, int t2, int s2, int t3, int s3, int t4, int s4)
{
    int r, s;
    if (f != -1) f += 0x80;
    if (f == -1 || !quest_flag_test(f)) {
        s = s1 + 0x292;
        if (t1 == 0x21) hud_party_say(party_random_able_member(), s);
        else if ((r = party_find_by_condition(t1)) != -1) hud_party_say(r, s);
        else {
            s = s2 + 0x292;
            if (t2 == 0x21) hud_party_say(party_random_able_member(), s);
            else if ((r = party_find_by_condition(t2)) != -1) hud_party_say(r, s);
            else {
                s = s3 + 0x292;
                if (t3 == 0x21) hud_party_say(party_random_able_member(), s);
                else if ((r = party_find_by_condition(t3)) != -1) hud_party_say(r, s);
                else {
                    s = s4 + 0x292;
                    if (t4 == 0x21) hud_party_say(party_random_able_member(), s);
                    else if ((r = party_find_by_condition(t4)) != -1) hud_party_say(r, s);
                }
            }
        }
    }
    if (f != -1) g_quest_flags[f / 32] |= 1 << f % 32;
}

/* ---- from build/var/mod/parts/p2ce68.c */
extern void hud_party_say(int i, int s); /* module prototype */
extern int party_find_by_condition(int n); /* module prototype */
extern void story_party_remark(int f, int t1, int s1, int t2, int s2, int t3, int s3, int t4, int s4); /* module prototype */
extern int g_quest_flags[8];
extern unsigned g_pending_story_event;
extern void party_elf_vision(void);
extern int party_has_item(int), party_find_npc(char *);




#define FLAG(n) ((g_quest_flags[(n) / 32] & 1 << (n) % 32) >> (n) % 32)
#define SETF(n) (g_quest_flags[(n) / 32] |= 1 << (n) % 32)
#define RND(n) ((unsigned)(rand() * (n)) >> 15)
void story_event_dispatch(void)
{
    int f;
    int r; /* STANDIN: named test results (allocation order) */
    switch (g_pending_story_event) {
    case 9999:
        story_party_remark(0, 26, 0, 19, 1, 33, 2, -1, -1);
        break;
    case 1:
        story_party_remark(1, 29, 3, 0, 4, 28, 5, 33, 6);
        break;
    case 4:
        f = 0x84;
        r = quest_flag_test(f); /* STANDIN: named test result (allocation order) */
        if (!r) {
            story_party_remark(4, 33, 8, -1, -1, -1, -1, -1, -1);
            story_party_remark(-1, 33, 9, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 5:
        story_party_remark(5, 30, 10, 33, 11, -1, -1, -1, -1);
        break;
    case 7:
        story_party_remark(-1, 8, 15, 25, 16, 33, 17, -1, -1);
        break;
    case 8:
        story_party_remark(8, 26, 18, 19, 19, -1, -1, -1, -1);
        break;
    case 9:
        story_party_remark(9, 33, 20, -1, -1, -1, -1, -1, -1);
        break;
    case 10:
        f = 0x4b;
        if (FLAG(f)) story_party_remark(10, 26, 21, -1, -1, -1, -1, -1, -1); /* STANDIN: macro, not the expanded quest_flag_test call (allocation order) */
        SETF(0x8a);
        break;
    case 12:
        story_party_remark(12, 27, 26, 0, 26, -1, -1, -1, -1);
        break;
    case 13:
        story_party_remark(13, 29, 27, -1, -1, -1, -1, -1, -1);
        break;
    case 14:
        story_party_remark(14, 29, 28, 27, 28, 33, 29, -1, -1);
        break;
    case 15:
        story_party_remark(15, 10, 30, -1, -1, -1, -1, -1, -1);
        break;
    case 16:
        story_party_remark(16, 27, 31, 0, 31, 26, 33, 33, 32);
        story_party_remark(17, 28, 34, 19, 35, 21, 36, -1, -1);
        break;
    case 17:
    case 18:
        f = 0x92;
        if (!FLAG(f)) { /* STANDIN: macro, not the expanded quest_flag_test call (allocation order) */
            story_party_remark(18, 33, 37, -1, -1, -1, -1, -1, -1);
            if (g_pending_story_event != 0x12) story_party_remark(-1, 33, 38, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 19:
        story_party_remark(19, 21, 39, 33, 40, -1, -1, -1, -1);
        break;
    case 20:
        f = 0x55; SETF(f);
        f = 0x4c;
        if (FLAG(f) == 1) { /* STANDIN: macro, not the expanded quest_flag_test call (allocation order) */
            f = 0x30;
            if (!quest_flag_test(f)) story_party_remark(20, 33, 41, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 21:
        f = 0x49;
        if (FLAG(f)) story_party_remark(-1, 33, 43, -1, -1, -1, -1, -1, -1); /* STANDIN: macro, not the expanded quest_flag_test call (allocation order) */
        else story_party_remark(-1, 33, 42, -1, -1, -1, -1, -1, -1);
        break;
    case 22:
        story_party_remark(-1, 33, 44, -1, -1, -1, -1, -1, -1);
        break;
    case 23:
        story_party_remark(23, 33, 45, -1, -1, -1, -1, -1, -1);
        break;
    case 24:
        story_party_remark(24, 33, 46, -1, -1, -1, -1, -1, -1);
        break;
    case 25:
        story_party_remark(-1, 33, 47, -1, -1, -1, -1, -1, -1);
        break;
    case 26:
        story_party_remark(-1, 33, 48, -1, -1, -1, -1, -1, -1);
        break;
    case 28:
        f = 0x4b;
        r = quest_flag_test(f); /* STANDIN: named test result (allocation order) */
        if (r) story_party_remark(28, 33, 54, -1, -1, -1, -1, -1, -1);
        SETF(0x9c);
        break;
    case 29:
        story_party_remark(29, 33, 55, -1, -1, -1, -1, -1, -1);
        break;
    case 32:
        party_elf_vision();
        break;
    case 36:
        story_party_remark(36, 25, 63, -1, -1, -1, -1, -1, -1);
        break;
    case 37:
        story_party_remark(37, 29, 64, -1, -1, -1, -1, -1, -1);
        break;
    case 38:
        story_party_remark(38, 33, 65, -1, -1, -1, -1, -1, -1);
        break;
    case 39:
        story_party_remark(39, 33, 66, -1, -1, -1, -1, -1, -1);
        break;
    case 41:
        f = 0x4d;
        if (FLAG(f) == 1) story_party_remark(41, 33, 68, -1, -1, -1, -1, -1, -1); /* STANDIN: macro, not the expanded quest_flag_test call (allocation order) */
        else story_party_remark(41, 33, 69, -1, -1, -1, -1, -1, -1);
        break;
    case 42:
        story_party_remark(42, 33, 70, -1, -1, -1, -1, -1, -1);
        break;
    case 43:
        story_party_remark(43, 34, 71, -1, -1, -1, -1, -1, -1);
        break;
    case 44:
        f = 0xac;
        if (!FLAG(f) && (party_find_by_condition(0x1b) != -1 || party_find_by_condition(0) != -1)) { /* STANDIN: macro, not the expanded quest_flag_test call (allocation order) */
            story_party_remark(44, 27, 72, 0, 72, -1, -1, -1, -1);
            story_party_remark(-1, 33, 73, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 45:
        story_party_remark(45, 33, 74, -1, -1, -1, -1, -1, -1);
        story_party_remark(-1, 33, 75, -1, -1, -1, -1, -1, -1);
        break;
    case 46:
        f = 0x3e;
        r = quest_flag_test(f); /* STANDIN: named test result (allocation order) */
        if (!r) {
            f = 0x4e;
            if (FLAG(f) == 1) story_party_remark(-1, 33, 76, -1, -1, -1, -1, -1, -1); /* STANDIN: macro, not the expanded quest_flag_test call (allocation order) */
            else story_party_remark(-1, 33, 141, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 47:
        f = 0xaf;
        r = quest_flag_test(f); /* STANDIN: named test result (allocation order) */
        if (!r) {
            story_party_remark(47, 33, 78, -1, -1, -1, -1, -1, -1);
            if (party_has_item(0x74) && party_has_item(0x5c) && party_has_item(0x76) && party_has_item(0x8b) && party_has_item(0x77)) story_party_remark(-1, 33, 79, -1, -1, -1, -1, -1, -1);
            else story_party_remark(-1, 33, 80, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 48:
        story_party_remark(48, 33, 81, -1, -1, -1, -1, -1, -1);
        break;
    case 49:
        story_party_remark(49, 33, 82, -1, -1, -1, -1, -1, -1);
        break;
    case 50:
        story_party_remark(50, 21, 83, -1, -1, -1, -1, -1, -1);
        break;
    case 51:
        hud_party_say(party_find_npc("IRMGARDE"), 0x2e6);
        break;
    case 52:
        story_party_remark(52, 10, 85, -1, -1, -1, -1, -1, -1);
        break;
    case 53:
        story_party_remark(-1, 33, 86, -1, -1, -1, -1, -1, -1);
        break;
    case 54:
        story_party_remark(54, 27, 87, 25, 87, 26, 87, -1, -1);
        break;
    case 55:
        story_party_remark(55, 19, 88, -1, -1, -1, -1, -1, -1);
        break;
    case 56:
        f = 0x2b;
        if (FLAG(f) == 1 && !quest_flag_test(0x4a)) story_party_remark(56, 33, 89, -1, -1, -1, -1, -1, -1); /* STANDIN: macro, not the expanded quest_flag_test call (allocation order) */
        else if (quest_flag_test(0x4a) == 1) story_party_remark(56, 33, 90, -1, -1, -1, -1, -1, -1);
        SETF(0xb8);
        break;
    case 57:
        story_party_remark(57, 19, 91, -1, -1, -1, -1, -1, -1);
        break;
    case 58:
        story_party_remark(58, 33, 92, -1, -1, -1, -1, -1, -1);
        break;
    case 59:
        f = 0x38;
        if (quest_flag_test(f)) story_party_remark(59, 33, 93, -1, -1, -1, -1, -1, -1);
        break;
    case 60:
        f = 0x4a;
        if (FLAG(f) == 1) story_party_remark(60, 33, 95, -1, -1, -1, -1, -1, -1); /* STANDIN: macro, not the expanded quest_flag_test call (allocation order) */
        else story_party_remark(60, 30, 94, -1, -1, -1, -1, -1, -1);
        break;
    case 61:
        f = 0xbd;
        if (quest_flag_test(f)) break;
        story_party_remark(61, 33, 96, -1, -1, -1, -1, -1, -1);
    case 104:
        story_party_remark(-1, 33, 137, -1, -1, -1, -1, -1, -1);
        break;
    case 62:
        story_party_remark(-1, 33, 97, -1, -1, -1, -1, -1, -1);
        break;
    case 63:
        story_party_remark(-1, 30, 98, 33, 98, -1, -1, -1, -1);
        break;
    case 64:
        story_party_remark(-1, 30, 99, 33, 99, -1, -1, -1, -1);
        break;
    case 65:
        story_party_remark(-1, 30, 100, 33, 100, -1, -1, -1, -1);
        break;
    case 66:
        story_party_remark(66, 33, 101, -1, -1, -1, -1, -1, -1);
        break;
    case 67:
        story_party_remark(67, 33, 102, -1, -1, -1, -1, -1, -1);
        break;
    case 68:
        story_party_remark(68, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 69:
        story_party_remark(69, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 70:
        story_party_remark(70, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 71:
        story_party_remark(71, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 72:
        story_party_remark(72, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 73:
        story_party_remark(-1, 33, 104, -1, -1, -1, -1, -1, -1);
        break;
    case 74:
        f = 0x9;
        if (FLAG(f) == 1) { /* STANDIN: macro, not the expanded quest_flag_test call (allocation order) */
            f = 0xca; quest_flag_set(f); /* STANDIN: expanded call instead of SETF (allocation order) */
            break;
        }
        f = 0x50;
        if (quest_flag_test(f) == 1) story_party_remark(74, 33, 107, -1, -1, -1, -1, -1, -1);
        else story_party_remark(74, 33, 106, -1, -1, -1, -1, -1, -1);
        break;
    case 75:
        story_party_remark(75, 33, 108, -1, -1, -1, -1, -1, -1);
        break;
    case 76:
        story_party_remark(76, 27, 109, 19, 110, 33, RND(2) + 0x6f, -1, -1);
        break;
    case 77:
        f = 0x17;
        if (quest_flag_test(f) == 1) story_party_remark(77, 27, 113, 0, 113, 33, 114, -1, -1);
        break;
    case 78:
        story_party_remark(78, 33, 115, -1, -1, -1, -1, -1, -1);
        break;
    case 79:
        if (party_has_item(0x72)) {
            f = 0xcf; quest_flag_set(f); /* STANDIN: expanded call instead of SETF (allocation order) */
            break;
        }
        story_party_remark(79, 33, 116, -1, -1, -1, -1, -1, -1);
        break;
    case 80:
        if (party_has_item(0x72)) story_party_remark(80, 33, 117, -1, -1, -1, -1, -1, -1);
        break;
    case 81:
        f = 0xd1;
        if (!quest_flag_test(f)) story_party_remark(-1, 33, 118, -1, -1, -1, -1, -1, -1);
        break;
    case 84:
        f = 0x28;
        if (!FLAG(f) || !quest_flag_test(0x28)) story_party_remark(84, 33, 124, -1, -1, -1, -1, -1, -1); /* STANDIN: macro, not the expanded quest_flag_test call (allocation order) */
        break;
    case 85:
        story_party_remark(85, 33, 125, -1, -1, -1, -1, -1, -1);
        break;
    case 86:
        story_party_remark(86, 33, 126, -1, -1, -1, -1, -1, -1);
        break;
    case 87:
        story_party_remark(87, 33, 127, -1, -1, -1, -1, -1, -1);
        break;
    case 88:
        story_party_remark(88, 33, 128, -1, -1, -1, -1, -1, -1);
        break;
    case 89:
        story_party_remark(89, 33, 129, -1, -1, -1, -1, -1, -1);
        break;
    case 90:
        story_party_remark(90, 33, 130, -1, -1, -1, -1, -1, -1);
        break;
    case 91:
        story_party_remark(91, 33, 131, -1, -1, -1, -1, -1, -1);
        break;
    case 92:
        story_party_remark(92, 33, 132, -1, -1, -1, -1, -1, -1);
        break;
    case 93:
        story_party_remark(93, 33, 133, -1, -1, -1, -1, -1, -1);
        break;
    case 95:
        story_party_remark(-1, 33, 135, -1, -1, -1, -1, -1, -1);
        break;
    case 96:
        story_party_remark(96, 19, 110, 33, ((unsigned)((r = rand()) * 2) >> 15) + 0x6f, -1, -1, -1, -1); /* STANDIN: named rand() result (one more tie conflict) */
        break;
    case 97:
        story_party_remark(97, 33, RND(2) + 0x6f, -1, -1, -1, -1, -1, -1);
        break;
    case 98:
        story_party_remark(98, 33, RND(2) + 0x6f, -1, -1, -1, -1, -1, -1);
        break;
    case 99:
        break;
    case 100:
        story_party_remark(100, 33, 22, -1, -1, -1, -1, -1, -1);
        break;
    case 101:
        story_party_remark(101, 33, 23, -1, -1, -1, -1, -1, -1);
        break;
    case 102:
        story_party_remark(102, 33, 24, -1, -1, -1, -1, -1, -1);
        break;
    case 103:
        story_party_remark(103, 33, 25, -1, -1, -1, -1, -1, -1);
        break;
    case 105:
        story_party_remark(-1, 33, 143, -1, -1, -1, -1, -1, -1);
        break;
    case 106:
        story_party_remark(-1, 33, 144, -1, -1, -1, -1, -1, -1);
        break;
    case 107:
        story_party_remark(107, 33, 145, -1, -1, -1, -1, -1, -1);
        break;
    }
    g_pending_story_event = 0;
}

#undef FLAG
#undef SETF
#undef RND
/* ---- from build/var/mod/parts/p2e4a0.c */
/* party_expire_hand_timers @ 0002e4a0: expire the five per-character timers (the record offset is written as one
   parenthesised expression so it folds into the displacement) */
/* party_expire_hand_timers @ 0002e4a0: expire the five per-character timers */
#include "chars.h"
extern unsigned clock_game_ticks(void);
#define g_member0_runtime (*(unsigned *)((char *)&g_party + 267)) /* STANDIN: view, g_party + 0x10b */
#define g_member0_ready_time (*(unsigned *)((char *)&g_party + 414)) /* STANDIN: view, g_party + 0x19e */
  extern unsigned char g_portrait_dirty[];
void party_expire_hand_timers(void)
{
    unsigned t = clock_game_ticks();
    int k, j;
    for (k = 0; k < 4; k++) {
        if (!(*(unsigned short *)((char *)&M000718f0_hO + k * 0x248) & 0x8000)) {
            for (j = 0; j < 2; j++) {
                if (*(unsigned *)((char *)&g_member0_runtime + (k * 0x248 + j * 4)) != 0 && *(unsigned *)((char *)&g_member0_runtime + (k * 0x248 + j * 4)) <= t) { g_portrait_dirty[k] = 1; *(unsigned *)((char *)&g_member0_runtime + (k * 0x248 + j * 4)) = 0; }
            }
            for (j = 0; j < 3; j++) {
                if (*(unsigned *)((char *)&g_member0_ready_time + (k * 0x248 + j * 4)) != 0 && *(unsigned *)((char *)&g_member0_ready_time + (k * 0x248 + j * 4)) <= t) { g_portrait_dirty[k] = 1; *(unsigned *)((char *)&g_member0_ready_time + (k * 0x248 + j * 4)) = 0; }
            }
        }
    }
}

/* ---- from build/var/mod/parts/p2e534.c */
/* hud_expire_spell_panels @ 0002e534 */
extern unsigned clock_game_ticks(void);
extern unsigned g_spellpanel_busy_until, g_spellpanel_busy_until_1; extern unsigned char g_spellpanel_open, g_spellpanel_open_1;
void hud_expire_spell_panels(void)
{
    unsigned t = clock_game_ticks();
    if (g_spellpanel_busy_until && t >= g_spellpanel_busy_until) { g_spellpanel_busy_until = 0; if (g_spellpanel_open) g_spellpanel_open = 2; }
    if (g_spellpanel_busy_until_1 && t >= g_spellpanel_busy_until_1) { g_spellpanel_busy_until_1 = 0; if (g_spellpanel_open_1) g_spellpanel_open_1 = 2; }
}

/* ---- from build/var/mod/parts/p2e594.c */
/* party_poison_disease_tick @ 0002e594: poison and disease tick for the living party members: damage them and post "<name> FEELS THE EFFECT OF POISON/DISEASE." (poison only every fourth tick for members with slow poison) */
#include <string.h>
#define g_text_buf ((char *)g_text_buf)
#define M000718e0_iO ((struct CHR *)&g_party)
#define pf_ticks ((int (*)(void))pf_ticks)
struct CHR { char name[0x10]; unsigned short st; char p12[0x122]; unsigned char slow : 1, b1 : 7; char rest[0x113]; };
 extern char g_msg_text[2048], *g_msg_poison, *g_msg_disease; extern int g_msg_expire_tick; extern unsigned char g_msg_pending;
extern void combat_damage_member(int, int); 
void party_poison_disease_tick(int t)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (M000718e0_iO[i].st & 0xc000) continue;
        if (M000718e0_iO[i].st & 0x800) {
            if (M000718e0_iO[i].slow && t % 4) return;
            combat_damage_member(i, 1);
            strcpy(g_text_buf, M000718e0_iO[i].name);
            strcat(g_text_buf, g_msg_poison);
            g_msg_expire_tick = pf_ticks() + 0x5a;
            strcpy(g_msg_text, g_text_buf);
            g_msg_pending = 1;
        }
        if (M000718e0_iO[i].st & 0x400) {
            combat_damage_member(i, 3);
            strcpy(g_text_buf, M000718e0_iO[i].name);
            strcat(g_text_buf, g_msg_disease);
            g_msg_expire_tick = pf_ticks() + 0x5a;
            strcpy(g_msg_text, g_text_buf);
            g_msg_pending = 1;
        }
    }
}

#undef g_text_buf
#undef M000718e0_iO
#undef pf_ticks
/* ---- from build/var/mod/parts/p2e74c.c */
/* clock_set @ 0002e74c: set the game clock and its last-update mark */
extern int g_game_clock, g_clock_hour_mark;
void clock_set(int t) { g_game_clock = t; g_clock_hour_mark = t; }

/* ---- from build/var/mod/parts/p2e75c.c */
extern void party_poison_disease_tick(int t); /* module prototype */
/* clock_advance_time @ 0002e75c: advance the game clock: every 0x438 ticks an hour passes (healing, hunger), every 0x21c ticks the torch flickers */
struct ST { unsigned char f : 8; };
extern void sky_hourly_update(void); extern int party_wears_ring(int, int);
#define g_member0_priest_slot (*(struct ST *)((char *)&g_party + 193)) /* STANDIN: view, g_party + 0xc1 */
#define g_member0_hp (*(short *)((char *)&g_party + 28)) /* STANDIN: view, g_party + 0x1c */
#define g_member0_maxhp (*(short *)((char *)&g_party + 30)) /* STANDIN: view, g_party + 0x1e */
#define g_member0_race (*(unsigned char *)((char *)&g_party + 20)) /* STANDIN: view, g_party + 0x14 */
extern int g_effect_tick_phase, g_clock_hour_mark, g_clock_effect_mark, g_game_clock; extern unsigned g_time_of_day;   extern unsigned char g_portrait_dirty[];  
#define CH16(o) (*(unsigned short *)((char *)&M000718f0_hO + (o)))
#define HP(o) (*(short *)((char *)&g_member0_hp + (o)))
#define MAXHP(o) (*(short *)((char *)&g_member0_maxhp + (o)))
void clock_advance_time(void)
{
    int d, k, off;
    if (g_effect_tick_phase == -1) {
        g_effect_tick_phase = 0;
        g_clock_hour_mark = g_game_clock;
        g_clock_effect_mark = g_game_clock;
    }
    if (g_game_clock - g_clock_hour_mark >= 0x438) {
        d = g_game_clock - g_clock_hour_mark;
        g_clock_hour_mark = g_game_clock;
        while (d >= 0x438) {
            g_time_of_day += 0x10000;
            sky_hourly_update();
            d -= 0x438;
            if ((g_time_of_day & 0xffff0000) == 0) {
                for (k = 0, off = 0; k < 4; k++, off += 0x248) {
                    if (CH16(off) < 0x4000) {
                        if (*((signed char *)&g_member0_class0 + off) == 1) ((struct ST *)((char *)&g_member0_priest_slot + off))->f = 0x11;
                        if (HP(off) < MAXHP(off)) {
                            g_portrait_dirty[k] = 1;
                            HP(off)++;
                        }
                    }
                }
            }
            for (k = 0, off = 0; k < 4; k++, off += 0x248) {
                if ((CH16(off) < 0x4000 || *((unsigned char *)&g_member0_race + off) != 5) && party_wears_ring(k, 0x47) && HP(off) < MAXHP(off)) {
                    g_portrait_dirty[k] = 1;
                    HP(off)++;
                }
            }
        }
    }
    if (g_game_clock - g_clock_effect_mark > 0x21c) {
        g_clock_effect_mark = g_game_clock;
        party_poison_disease_tick(g_effect_tick_phase);
        g_effect_tick_phase = (g_effect_tick_phase + 1) % 4;
    }
}

#undef CH16
#undef HP
#undef MAXHP
/* ---- from build/var/mod/parts/p2e8c8.c */
/* level_find_cell_object @ 0002e8c8: find the object entry of map cell (x, y) in the two per-column lists */
#include "world.h"
 extern unsigned char *g_level_col_wall_objects[], *g_level_col_doors[];
unsigned char *level_find_cell_object(int x, int y)
{
    unsigned char *e, *q;
    if (x >= B00075618_b1.width || y >= B00075618_b1.height) return 0;
    e = g_level_col_wall_objects[x];
    if (e) {
        while (1) {
            if (*e == 0 && !(*(int *)(e + 1) & 0x10)) break;
            if (e[4] == y) return e;
            e += 10;
        }
    }
    q = g_level_col_doors[x];
    if (q) {
        for (e = q; *e; e += 10) if (e[4] == y) return e;
    }
    return 0;
}

/* ---- from build/var/mod/parts/p2e930.c */
/* level_door_open_state @ 0002e930: wall-decoration word of cell pos (0x8000 = none; 0 outside the map): early returns, the column list in q, the cursor p a copy of it */
#include "world.h"
 extern unsigned char *g_level_col_doors[];
unsigned short level_door_open_state(int pos)
{
    int w = B00075618_b1.width;
    int y = pos / w, x = pos % w;
    unsigned char *p, *q;
    if (x >= w) return 0;
    if (y >= B00075618_b1.height) return 0;
    q = g_level_col_doors[x];
    if (q) {
        p = q;
        if (*q) do {
            if (p[4] == y) return p[6] << 12;
            p += 10;
        } while (*p);
    }
    return 0x8000;
}

/* ---- from build/var/mod/parts/p2e9a0.c */
/* level_cell_object_facing @ 0002e9a0: object list lookup for a map cell (while(1)/break keeps the loop top-tested) */
#include "world.h"
 extern unsigned char *g_level_col_wall_objects[];
unsigned short level_cell_object_facing(int pos)
{
    int w = B00075618_b1.width;
    int y = pos / w, x = pos % w;
    unsigned char *p;
    if (x < w && y < B00075618_b1.height && (p = g_level_col_wall_objects[x]) != 0) {
        while (1) {
            if (!(p[0] || (*(int *)(p + 1) & 0x10))) break;
            if (p[4] == y) return p[1] & 3;
            p += 10;
        }
    }
    return 0;
}

/* ---- from build/var/mod/parts/p2ea04.c */
/* hud_draw_view_frame @ 0002ea04 */
extern void gfx_draw_image(int, int, int, int); extern int res_get(int, int);
extern int g_frame_strip_left, g_frame_strip_right, g_view_frame_piece_row[12], g_view_frame_piece_col[12], g_palette_set; extern int g_res_base_hud;
void hud_draw_view_frame(void)
{
    int k;
    gfx_draw_image(0, 0, 0x20, g_frame_strip_left);
    gfx_draw_image(0, 0x104, 0x20, g_frame_strip_right);
    for (k = 0; k < 12; k++)
        gfx_draw_image(k, g_view_frame_piece_row[k], g_view_frame_piece_col[k], res_get(g_res_base_hud + 3 + g_palette_set * 3, 0));
}

/* ---- from build/var/mod/parts/p2ea78.c */
/* gfx_present_page @ 0002ea78 */
extern void gfx_page_show(int); extern int g_draw_page;
void gfx_present_page(void) { gfx_page_show(g_draw_page); g_draw_page ^= 1; }

/* ---- from build/var/mod/parts/p2ea90.c */
/* hud_draw_hand_button @ 0002ea90: draw the hand button h of party member i (item picture or the bare-hand glyph) in palette state st (-1: derive it) */
#include "world.h"
#define M000718e0_iO ((char *)&g_party)
#define clock_game_ticks ((int (*)(void))clock_game_ticks)
#define res_get ((unsigned char *(*)(int, int))res_get)
extern void pf_video_fill_rect(int, int, int, int, int), gfx_mirror_sprite(int, unsigned char *), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), gfx_draw_frame(int, int, int, int, unsigned char), gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int);
extern int member_hand_usable(int, int);  extern char *str_int_to_dec(int);
 extern short g_detect_magic_count; extern int g_res_base_hud, g_hand_glyph_mask[]; extern unsigned char g_status_tint_0_2[], g_active_hand;
#define CH(i, o) (M000718e0_iO + (i) * 0x248 + (o))
void hud_draw_hand_button(int i, int h, int st)
{
    int y, it, off;
    y = h * 0x21 + 4 + i % 2 * 0x35 + i / 2 * 0xd3;
    pf_video_fill_rect(0x114, y, 0x20, 0x10, 0);
    if (st == -1) {
        st = 2;
        if (*(int *)CH(i, 0x10b + h * 4) || (*(unsigned short *)CH(i, 0x10) & 0xf240)) st = 0;
        else if (*(unsigned short *)CH(i, 0x10) & 0x2000) st = 1;
    }
    if (g_detect_magic_count && *(short *)CH(i, 0x5c + h * 2) != -1) {
        if (((char *)g_item_types)[*(short *)CH(i, 0x5c + h * 2) * 0x41 + 0x37]) st = 5;
        if (*(short *)(((char *)g_item_types) + *(short *)CH(i, 0x5c + h * 2) * 0x41 + 0x32)) st = 5;
    }
    if (!member_hand_usable(i, h)) st = 0;
    it = *(short *)CH(i, 0x5c + h * 2);
    if (it != -1) {
        if (h == 0 && (unsigned)it >= 0x7e && (unsigned)it < 0x86) gfx_mirror_sprite(h, res_get(*(short *)(((char *)g_item_types) + it * 0x41 + 0x2d), 1));
        off = it * 0x41;
        gfx_draw_res_remap(0, 0x114, y, *(short *)(((char *)g_item_types) + off + 0x2d), 1, g_status_tint_0_2 + st * 0x100);
        if (h == 0 && (unsigned)it >= 0x7e && (unsigned)it < 0x86) gfx_mirror_sprite(h, res_get(*(short *)(((char *)g_item_types) + off + 0x2d), 1));
    } else {
        off = (g_hand_glyph_mask[*(unsigned char *)CH(i, 0x13)] & 1 << *(signed char *)CH(i, 0x12)) != 0;
        if (h == 1) gfx_mirror_sprite(off, res_get(g_res_base_hud + 0x2d, 0));
        gfx_draw_res_remap(off, 0x114, y, g_res_base_hud + 0x2d, 0, g_status_tint_0_2 + st * 0x100);
        if (h == 1) gfx_mirror_sprite(off, res_get(g_res_base_hud + 0x2d, 0));
    }
    if (g_active_hand / 2 == i && g_active_hand % 2 == h) gfx_draw_frame(0x114, y, 0x20, 0x10, 0x43);
    if (*(int *)CH(i, 0x19e + h * 4)) {
        if (clock_game_ticks() > *(int *)CH(i, 0x19e + h * 4)) *(int *)CH(i, 0x19e + h * 4) = 0;
        else {
            gfx_draw_res(0, 0x114, y, g_res_base_hud + 0x5c, 0);
            text_draw_centred(0x120, y, 0x10, str_int_to_dec(*(int *)CH(i, 0x1aa + h * 4)), 0);
        }
    }
}

#undef M000718e0_iO
#undef clock_game_ticks
#undef res_get
#undef CH
/* ---- from build/var/mod/parts/p2edac.c */
/* level_animate_wall_textures: swap the level's wall textures through the replacement table, then step the animated ones */
#include "world.h"
struct REPL { unsigned short from, to; };
extern struct REPL g_wall_tex_swap[10];
void level_animate_wall_textures(void)
{
    int i, j, done0, done2, t;
    for (i = 0; i < 63; i++) {
        done0 = done2 = 0;
        for (j = 0; j < 10; j++) {
            if (B00075618_b1.wall_tex0[i] == g_wall_tex_swap[j].from && !done0) {
                B00075618_b1.wall_tex0[i] = g_wall_tex_swap[j].to;
                done0 = 1;
            }
            if (B00075618_b1.wall_tex2[i] == g_wall_tex_swap[j].from && !done2) {
                B00075618_b1.wall_tex2[i] = g_wall_tex_swap[j].to;
                done2 = 1;
            }
        }
        if (B00075618_b1.wall_tex0[i] >= 0x242 && B00075618_b1.wall_tex0[i] <= 0x244) {
            t = B00075618_b1.wall_tex0[i] + 1;
            if (t > 0x244) t = 0x242;
            B00075618_b1.wall_tex0[i] = t;
            B00075618_b1.wall_tex1[i] = t + 6;
        }
        if (B00075618_b1.wall_tex2[i] >= 0x242 && B00075618_b1.wall_tex2[i] <= 0x244) {
            t = B00075618_b1.wall_tex2[i] + 1;
            if (t > 0x244) t = 0x242;
            B00075618_b1.wall_tex2[i] = t;
            B00075618_b1.wall_tex3[i] = t + 6;
        }
        if (B00075618_b1.wall_tex0[i] >= 0x245 && B00075618_b1.wall_tex0[i] <= 0x247) {
            t = B00075618_b1.wall_tex0[i] + 1;
            if (t > 0x247) t = 0x245;
            B00075618_b1.wall_tex0[i] = t;
            B00075618_b1.wall_tex1[i] = t + 6;
        }
        if (B00075618_b1.wall_tex2[i] >= 0x245 && B00075618_b1.wall_tex2[i] <= 0x247) {
            t = B00075618_b1.wall_tex2[i] + 1;
            if (t > 0x247) t = 0x245;
            B00075618_b1.wall_tex2[i] = t;
            B00075618_b1.wall_tex3[i] = t + 6;
        }
    }
}

/* ---- from build/var/mod/parts/p2ef7c.c */
/* snd_start_area_music @ 0002ef7c: start the music of the current area (night variants between 21:00 and 4:00) */
int rand(void);
extern void snd_sfx_queue(int, int, int, int);
extern unsigned g_time_of_day; extern unsigned g_level;
void snd_start_area_music(void)
{
    int h, night, m;
    h = g_time_of_day >> 16;
    if (h >= 21 || h <= 4) night = 1; else night = 0;
    m = -1;
    switch (g_level) {
    case 22: m = 0; break;
    case 9: case 23: case 24: case 25: case 26: case 31:
        if (night) m = (unsigned)rand() * 3 / 0x8000 + 4; else m = (unsigned)rand() * 3 / 0x8000 + 1; break;
    case 11:
        if (night) m = (unsigned)rand() * 4 / 0x8000 + 11; else m = (unsigned)rand() * 4 / 0x8000 + 7; break;
    case 1: m = 15; break;
    case 2: m = (unsigned)rand() * 2 / 0x8000 + 16; break;
    case 0: m = (unsigned)rand() * 2 / 0x8000 + 18; break;
    case 8:
        if (night) m = (unsigned)rand() * 2 / 0x8000 + 22; else m = (unsigned)rand() * 2 / 0x8000 + 20; break;
    case 3: m = (unsigned)rand() * 2 / 0x8000 + 24; break;
    case 4: m = (unsigned)rand() * 2 / 0x8000 + 26; break;
    case 12: case 13: case 14: m = (unsigned)rand() * 3 / 0x8000 + 28; break;
    case 28: case 29: m = (unsigned)rand() * 3 / 0x8000 + 32; break;
    case 6: m = (unsigned)rand() * 4 / 0x8000 + 34; break;
    case 5: m = (unsigned)rand() * 4 / 0x8000 + 38; break;
    case 16: case 17: m = (unsigned)rand() * 4 / 0x8000 + 42; break;
    }
    if (m != -1) snd_sfx_queue(m, 0xff, 1, 6);
}

/* ---- from build/var/mod/parts/p2f120.c */
extern void snd_start_area_music(void); /* module prototype */
/* snd_update_ambient @ 0002f120: ambient sound/music for the current area */
int rand(void);
extern int mon_nearest_hostile_dist(void), snd_music_get_song(void); extern void snd_music_switch(int, int), snd_music_start(int), snd_music_set_volume(int), snd_music_set_tempo(int);
void snd_update_ambient(void)
{
    int n = mon_nearest_hostile_dist();
    if (n > 1) {
        if (snd_music_get_song() != 1) {
            if (snd_music_get_song() == 2) snd_music_switch(1, 0x9c4);
            else snd_music_start(1);
        }
        n--;
        snd_music_set_volume(100 - n);
        snd_music_set_tempo(107 - n / 2);
    } else {
        if (snd_music_get_song() != 2) {
            snd_music_start(2);
            snd_music_set_volume(100);
            snd_music_set_tempo(100);
        }
    }
    if ((int)((unsigned)(rand() * 1000) >> 15) > 0x3e6) snd_start_area_music();
}

/* ---- from build/var/mod/parts/p2f1c8.c */
extern void hud_draw_view_frame(void); /* module prototype */
extern void level_animate_wall_textures(void); /* module prototype */
/* view_render_frame @ 0002f1c8: draw one frame of the 3D view: walls, position, ambient sound, light, the left/right overlays and the HUD; round 21: with the level header struct (world.h) the locals are declared c, b (the solo flag read into c takes edx as in the original) */
#include "world.h"
#define res_get ((void *(*)(int, int))res_get)
extern void gfx_set_draw_page(unsigned char), view_cast(void), view_build_plane_table(void), pf_video_fill_rect(int, int, int, int, int), view_draw_sky(int), view_fill_ceiling(int), view_draw_textured_plane(void), view_fill_floor(int);
extern void decal_draw_all(void), world_step(void), view_draw_sprites(void), view_draw_compass(void), sys_poll_quit(void); 
extern int g_draw_page, g_view_page_base, g_view_subcell_row, g_view_subcell_col, g_sky_last_facing, g_party_facing, g_ray_max_depth, g_view_scale_table[256], g_plane_row_count, g_ambient_level, g_res_base_textures, g_plane_direction, g_plane_row_step, g_plane_start_offset;
  extern unsigned short g_party_y, g_party_x; extern unsigned char g_opt_floors, g_opt_ceiling, g_opt_sky, g_sky_fill_by_light[];  extern void *g_view_side_image;
void view_render_frame(void)
{
    int c, b;
    gfx_set_draw_page(g_draw_page);
    g_view_page_base = (g_draw_page << 15) + 0xa0000;
    level_animate_wall_textures();
    view_cast();
    g_view_subcell_row = g_party_y / 256;
    g_view_subcell_col = g_party_x / 256;
    if ((g_opt_floors || g_opt_ceiling) && g_sky_last_facing != g_party_facing) {
        g_sky_last_facing = g_party_facing;
        view_build_plane_table();
    }
    if (g_ray_max_depth != 0x800) {
        b = g_view_scale_table[g_ray_max_depth / 8];
        g_plane_row_count = 0x80 - b / 2 + b / 8;
    } else {
        g_plane_row_count = 0x80;
        b = 0;
    }
    c = B00075618_b1.sky_set;
    if (c != 0xff) {
        if (B00075618_b1.ceiling_tex == 0x2c) pf_video_fill_rect(4, 0x20, 0x80, 0x100, g_sky_fill_by_light[g_ambient_level]);
        else if (g_opt_sky) view_draw_sky(c);
        else view_fill_ceiling(B00075618_b1.ceiling_tex);
    } else if (g_opt_ceiling) {
        if (g_plane_row_count > 0) {
            g_view_side_image = res_get(B00075618_b1.scenery_right + g_res_base_textures, 4);
            g_plane_direction = 1;
            g_plane_row_step = 0x50;
            g_plane_start_offset = 0x148;
            view_draw_textured_plane();
        }
    } else {
        view_fill_ceiling(B00075618_b1.ceiling_tex);
    }
    if (g_opt_floors) {
        g_plane_row_count = 0x100 - (b + g_plane_row_count);
        if (g_plane_row_count > 0) {
            g_view_side_image = res_get(B00075618_b1.scenery_left + g_res_base_textures, 4);
            g_plane_direction = -1;
            g_plane_row_step = -0x50;
            g_plane_start_offset = 0x50f8;
            view_draw_textured_plane();
        }
    } else {
        view_fill_floor(B00075618_b1.floor_tex);
    }
    decal_draw_all();
    world_step();
    view_draw_sprites();
    hud_draw_view_frame();
    view_draw_compass();
    sys_poll_quit();
}

#undef res_get
/* ---- from build/var/mod/parts/p2f3fc.c */
/* party_status_icon @ 0002f3fc: status icon of party member i */
#include "chars.h"

#define CH10(i) (*(unsigned short *)((char *)&M000718f0_hO + (i) * 0x248))
int party_status_icon(int i)
{
    int r = 2;
    if (CH10(i) & 0x4000) r = 0;
    else if (CH10(i) & 0x1000) r = 4;
    else if (CH10(i) & 0x40) r = 1;
    else if (CH10(i) & 0x800) r = 3;
    else if (CH10(i) & 0x400) r = 5;
    return r;
}

#undef CH10
/* ---- from build/var/mod/parts/p2f494.c */
extern void hud_draw_hand_button(int i, int h, int st); /* module prototype */
extern int party_status_icon(int i); /* module prototype */
#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open)
#define M000718e0_iO ((unsigned char *)&g_party)
#define res_get ((int *(*)(int, int))res_get)
/* hud_draw_party_panels @ 0002f494: redraw the dirty party portraits: dead marker or face, health bar, status overlays and hands, then flip each slot */
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), gfx_draw_picture_part(int, int, int, int, int *), gfx_draw_res(int, int, int, int, int), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), pf_video_fill_rect(int, int, int, int, int), gfx_draw_frame(int, int, int, int, unsigned char), text_draw_centred(int, int, int, char *, int), hud_draw_caster_icon(int, int), gfx_page_copy_region(int, int, int, int, int), spellpanel_draw(int, int);

extern int party_effective_hp(int);
extern char *str_int_to_dec(int);
extern int g_draw_page; extern unsigned char g_portrait_dirty[], g_spellpanel_open_1, g_status_tint_0_2[];
extern int g_res_base_hud, g_palette_set, g_res_base_portraits, g_spellpanel_member[];

#define RW(o) (*(unsigned short *)(M000718e0_iO + (o) + k * 0x248))
#define RS(o) (*(short *)(M000718e0_iO + (o) + k * 0x248))
#define RI(o) (*(int *)(M000718e0_iO + (o) + k * 0x248))
#define RB(o) (M000718e0_iO[(o) + k * 0x248])
void hud_draw_party_panels(int flip)
{
    int k, y, vis, p, r, face, pct, yy, x;
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 4; k++) {
        if (!g_portrait_dirty[k]) continue;
        y = k % 2 * 0x35;
        g_portrait_dirty[k] = 0;
        y += k / 2 * 0xd3;
        vis = 1;
        if (k < 2 && g_spellpanel_open[0]) vis = 0;
        if (k >= 2 && g_spellpanel_open_1) vis = 0;
        if (RW(0x10) & 0x8000) {
            p = g_res_base_hud + 0x10 + g_palette_set;
            if (vis) gfx_draw_resource_picture(0x113, y + 2, p, 0);
            else gfx_draw_picture_part(0x113, y + 2, 0, 0x23, res_get(p, vis));
        } else {
            if (vis) {
                r = party_status_icon(k);
                face = (signed char)RB(0x12) + (RB(0x13) * 0x17 + g_res_base_portraits);
                if (RW(0x10) & 0x100) face += 0x2e;
                gfx_draw_res(0, 0x136, y + 1, g_res_base_hud + 0x24 + g_palette_set, 0);
                gfx_draw_res_remap(0, 0x138, y + 4, face, 1, g_status_tint_0_2 + r * 0x100);
                if (RW(0x10) < 0x4000) {
                    pct = (party_effective_hp(k) * 0x50 + (RS(0x1e) >> 1)) / RS(0x1e);
                    yy = y + 0x30;
                    if (pct > 0x50) pf_video_fill_rect(0x138, yy, 0x50, 4, 0x1b);
                    else {
                        x = 0x50 - pct + 0x138;
                        if (pct > 0x14) pf_video_fill_rect(x, yy, pct, 4, 0x43);
                        else pf_video_fill_rect(x, yy, pct, 4, 0x57);
                    }
                }
                if (RI(0x132)) gfx_draw_frame(0x138, y + 4, 0x50, 0x30, 0x43);
                if (RW(0x10) & 0x1e00) gfx_draw_frame(0x139, y + 5, 0x4e, 0x2e, 0x53);
                if (RI(0x1a6)) {
                    gfx_draw_res(0, 0x138, y + 4, g_res_base_hud + 0x5b, 0);
                    text_draw_centred(0x15c, y + 4, 0x30, str_int_to_dec(RI(0x1b2)), 0);
                }
            }
            if (g_spellpanel_open[k / 2] && g_spellpanel_member[k / 2] == k) hud_draw_caster_icon(k, 4);
            else hud_draw_caster_icon(k, party_status_icon(k));
            hud_draw_hand_button(k, 0, -1);
            hud_draw_hand_button(k, 1, -1);
        }
        if (flip) gfx_page_copy_region(g_draw_page, 0x113, y, 0x7d, 0x35);
    }
    if (g_spellpanel_open[0] == 2) spellpanel_draw(0, flip);
    if (g_spellpanel_open_1 == 2) spellpanel_draw(1, flip);
}

#undef g_spellpanel_open
#undef M000718e0_iO
#undef res_get
#undef RW
#undef RS
#undef RI
#undef RB
/* ---- from build/var/mod/parts/p2f7b0.c */
/* move_clamp_axis @ 0002f7b0: clamp the value of axis i to plus or minus its limit */
extern short g_move_vel[], g_move_limit;
void move_clamp_axis(int i)
{
    if (g_move_vel[i] > (&g_move_limit)[i]) g_move_vel[i] = (&g_move_limit)[i];
    else if (g_move_vel[i] < -(&g_move_limit)[i]) g_move_vel[i] = -(&g_move_limit)[i];
}

/* ---- from build/var/mod/parts/p2f7f8.c */
/* move_set_limit @ 0002f7f8: store into a short table */
extern short g_move_limit;
void move_set_limit(int i, int v) { (&g_move_limit)[i] = v; }

/* ---- from build/var/mod/parts/p2f80c.c */
#define g_move_vel ((char *)g_move_vel)
/* move_clear_velocity @ 0002f80c: clear the 12-byte block at g_move_vel */
void *memset(void *, int, unsigned); 
void move_clear_velocity(void) { memset(g_move_vel, 0, 0xc); }

#undef g_move_vel
/* ---- from build/var/mod/parts/p2f820.c */
extern void hud_draw_view_frame(void); /* module prototype */
extern void snd_update_ambient(void); /* module prototype */
extern void view_render_frame(void); /* module prototype */
extern void hud_draw_party_panels(int flip); /* module prototype */
#define clock_game_ticks ((int (*)(void))clock_game_ticks)
/* Module 0002f820..0002fb80: move_reset_limits, script_run_timed_triggers (switch; its jump table sits between the two), view_set_palette_set (early return jumps to script_run_timed_triggers's ret; the tail call to view_redraw_screen falls through), view_redraw_screen. The palette-colour calls of view_redraw_screen go through the helper macros Q1/Q2: their argument p is the stack temporary the original stores and reloads */
/* view_redraw_screen @ 0002f8fc: redraw the whole main screen: frame, compass, view, panels, palette and the cursor; then flip pages */
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), res_release(int, int), res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char), ui_click_flush(void), sys_poll_quit(void), kbd_restore_last_key(void);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page, g_res_base_hud, g_palette_set, g_frame_strip_left, g_frame_strip_right, g_msgline_saved_rect, g_compass_last_angle_page1, g_compass_last_angle, g_view_overlay_mode, g_res_base_view_pics;
extern unsigned char g_frame_recapture, g_portrait_dirty[], g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1, g_palette[], g_held_item_flag, g_ui_screen;
extern short g_held_item;
extern short g_move_limit, g_move_limit_1, g_move_limit_2, g_move_limit_3, g_move_limit_4, g_move_limit_5;
/* Q1/Q2 were static helpers that the compiler expanded in line; 10.0a emits every referenced static out of line, so they are macros */
#define Q1(a, p) gfx_draw_resource_picture((a), 0, (p) + g_palette_set * 3, 0) /* STANDIN: p ahead of the product: p is evaluated first and spilled to the one stack slot, as the expanded parameter was */
#define Q2(p) res_release((p) + g_palette_set * 3, 0) /* STANDIN: p ahead of the product (as Q1) */
void move_reset_limits(void)
{
    g_move_limit = 0xa0; g_move_limit_1 = 0x50; g_move_limit_2 = 0xa0;
    g_move_limit_3 = 0xa0; g_move_limit_4 = 0x50; g_move_limit_5 = 0x50;
}

extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), res_release(int, int), res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char), ui_click_flush(void), sys_poll_quit(void), kbd_restore_last_key(void);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page, g_res_base_hud, g_palette_set, g_frame_strip_left, g_frame_strip_right, g_msgline_saved_rect, g_compass_last_angle_page1, g_compass_last_angle, g_view_overlay_mode, g_res_base_view_pics;
extern unsigned char g_frame_recapture, g_portrait_dirty[], g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1, g_palette[], g_held_item_flag, g_ui_screen;
extern short g_held_item;
extern short g_move_limit, g_move_limit_1, g_move_limit_2, g_move_limit_3, g_move_limit_4, g_move_limit_5;

 extern void script_run_trigger(int);
extern int g_timed_script_phase, g_timed_script_mark;
void view_redraw_screen(void);
void script_run_timed_triggers(void)
{
    if (clock_game_ticks() > g_timed_script_mark + 0xb4) {
        switch (g_timed_script_phase) {
        case 4:
            script_run_trigger(0x2d);
            g_timed_script_phase = -1;
        case 3:
            script_run_trigger(0x2e);
        case 2:
            script_run_trigger(0x2f);
        case 1:
            script_run_trigger(0x30);
        case 0:
            script_run_trigger(0x31);
        }
        g_timed_script_phase++;
        g_timed_script_mark = clock_game_ticks();
    }
}

extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), res_release(int, int), res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char), ui_click_flush(void), sys_poll_quit(void), kbd_restore_last_key(void);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page, g_res_base_hud, g_palette_set, g_frame_strip_left, g_frame_strip_right, g_msgline_saved_rect, g_compass_last_angle_page1, g_compass_last_angle, g_view_overlay_mode, g_res_base_view_pics;
extern unsigned char g_frame_recapture, g_portrait_dirty[], g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1, g_palette[], g_held_item_flag, g_ui_screen;
extern short g_held_item;
extern short g_move_limit, g_move_limit_1, g_move_limit_2, g_move_limit_3, g_move_limit_4, g_move_limit_5;

void view_set_palette_set(int m)
{
    g_frame_recapture = 1;
    if (g_palette_set == m) return;
    g_palette_set = m;
    view_redraw_screen();
}

extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), res_release(int, int), res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char), ui_click_flush(void), sys_poll_quit(void), kbd_restore_last_key(void);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page, g_res_base_hud, g_palette_set, g_frame_strip_left, g_frame_strip_right, g_msgline_saved_rect, g_compass_last_angle_page1, g_compass_last_angle, g_view_overlay_mode, g_res_base_view_pics;
extern unsigned char g_frame_recapture, g_portrait_dirty[], g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1, g_palette[], g_held_item_flag, g_ui_screen;
extern short g_held_item;
extern short g_move_limit, g_move_limit_1, g_move_limit_2, g_move_limit_3, g_move_limit_4, g_move_limit_5;

void view_redraw_screen(void)
{
    gfx_set_draw_page(g_draw_page);
    Q1(0, g_res_base_hud + 1);
    Q1(0xc8, g_res_base_hud + 2);
    Q2(g_res_base_hud + 1);
    Q2(g_res_base_hud + 2);
    if (g_frame_recapture) {
        if (g_frame_strip_left) {
            res_sprite_free(g_frame_strip_left);
            res_sprite_free(g_frame_strip_right);
            res_sprite_free(g_msgline_saved_rect);
        }
        g_frame_strip_left = gfx_grab_sprite(0, 0x20, 4, 0x100, 0xff);
        g_frame_strip_right = gfx_grab_sprite(0x104, 0x20, 4, 0x100, 0xff);
        g_msgline_saved_rect = gfx_grab_sprite(0x106, 0x20, 0xb, 0x100, 0xff);
    }
    g_portrait_dirty[0] = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    hud_draw_party_panels(0);
    g_compass_last_angle_page1 = -1;
    g_compass_last_angle = -1;
    view_render_frame();
    snd_update_ambient();
    if (g_frame_recapture) {
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
    }
    if (g_view_overlay_mode == 1) {
        gfx_draw_resource_picture(4, 0x20, g_res_base_hud + 0x7b, 0);
        hud_draw_view_frame();
    }
    if (g_view_overlay_mode == 2) {
        gfx_draw_resource_picture(4, 0x20, g_res_base_view_pics + 0x14, 9);
        hud_draw_view_frame();
    }
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
    ui_click_flush();
    g_ui_screen = 0;
    sys_poll_quit();
    kbd_restore_last_key();
    g_frame_recapture = 0;
}

#undef clock_game_ticks
#undef Q1
#undef Q2
/* ---- from build/var/mod/parts/p2fb80.c */
extern void hud_msg_draw(void); /* module prototype */
extern void hud_msg_expire(void); /* module prototype */
/* game_pause @ 0002fb80: pause the game until P is pressed again (the message pointer is read before the timer call) */
/* game_pause @ 0002fb80: pause the game until P is pressed again */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern void clock_state_push(int), pf_key_get(void), clock_state_pop(void); extern int pf_ticks(void), pf_key_peek(void);
extern unsigned char g_world_active, g_msg_pending; extern int g_msg_expire_tick; extern char g_msg_text[2048], *g_msg_game_paused; extern short g_pause_requested;
void game_pause(void)
{
    char *s;
    g_world_active = 0;
    clock_state_push(0);
    s = g_msg_game_paused;
    g_msg_expire_tick = pf_ticks() + 0x5a;
    strcpy(g_msg_text, s);
    g_msg_pending = 1;
    hud_msg_draw();
    while (pf_key_peek() == 0x50) ;
    while (pf_key_peek() != 0x50) ;
    pf_key_get();
    g_msg_expire_tick = pf_ticks() - 1;
    hud_msg_expire();
    clock_state_pop();
    g_world_active = 1;
    g_pause_requested = 0;
}

/* ---- from build/var/mod/parts/p2fc14.c */
extern void hud_msg_draw(void); /* module prototype */
extern void hud_msg_expire(void); /* module prototype */
extern void story_event_dispatch(void); /* module prototype */
extern void party_expire_hand_timers(void); /* module prototype */
extern void hud_expire_spell_panels(void); /* module prototype */
extern void clock_advance_time(void); /* module prototype */
extern void snd_update_ambient(void); /* module prototype */
extern void view_render_frame(void); /* module prototype */
extern void hud_draw_party_panels(int flip); /* module prototype */
extern void move_clamp_axis(int i); /* module prototype */
extern void script_run_timed_triggers(void); /* module prototype */
extern void game_pause(void); /* module prototype */
#define g_text_buf ((char *)g_text_buf)
#define sys_wait_ticks ((int (*)(unsigned, int))sys_wait_ticks)
int abs(int);
#pragma intrinsic(abs)
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
void *memset(void *, int, unsigned); int sprintf(char *, const char *, ...);
extern int pf_key_is_down(int), pf_key_peek(void), pf_shift_state(int), pf_ticks(void), kbd_take_space(void);
extern void mouse_poll_move_input(void), save_quick_load(void), save_quick_save(void);
extern void sys_frame_mark(void), party_expire_effects(void), party_motion_update(void), door_anim_step(void);
extern void gfx_page_show(int), snd_sfx_flush_queue(void), game_menu(void);
extern void ui_click_dispatch(void), mouse_toggle_capture(void);



extern short g_move_intent_a, g_move_intent_b, g_move_limit, g_move_limit_1, g_move_limit_2, g_move_limit_3, g_move_limit_4, g_move_limit_5, g_pause_requested, g_menu_request;
extern short g_move_vel[], g_move_accel[], g_move_decel[];
extern int g_move_forward, g_move_turn, g_move_strafe, g_msg_expire_tick, g_draw_page, g_view_spin, g_party_facing; extern unsigned g_pending_story_event;
extern unsigned g_time_of_day; extern char *g_fmt_time_of_day; extern char g_msg_text[2048];
extern unsigned char g_msg_pending, g_opt_step_movement, g_mouse_toggle_request;
void game_main_loop(void)
{
    int i;

    g_move_intent_a = -1;
    mouse_poll_move_input();
    g_move_limit = 0xa0;
    g_move_limit_1 = 0x50;
    g_move_limit_2 = 0xa0;
    g_move_limit_3 = 0xa0;
    g_move_limit_4 = 0x50;
    g_move_limit_5 = 0x50;
    g_pause_requested = 0;
    pf_ticks();
    for (;;) {
        g_move_forward = 0;
        g_move_turn = 0;
        g_move_strafe = 0;
        mouse_poll_move_input();
        switch ((unsigned short)pf_key_peek()) {
        case 0x53:
            save_quick_save();
            break;
        case 0x149:
            if (pf_key_is_down(0x48)) { g_move_intent_a = 4; g_move_intent_b = 1; }
            else if (pf_key_is_down(0x50)) { g_move_intent_a = 5; g_move_intent_b = 1; }
            else { g_move_intent_a = 1; g_move_intent_b = 1; }
            break;
        case 0x147:
            if (pf_key_is_down(0x48)) { g_move_intent_a = 4; g_move_intent_b = -1; }
            else if (pf_key_is_down(0x50)) { g_move_intent_a = 5; g_move_intent_b = -1; }
            else { g_move_intent_a = 1; g_move_intent_b = -1; }
            break;
        case 0x148:
            if (pf_key_is_down(0x47)) { g_move_intent_a = 4; g_move_intent_b = -1; }
            else if (pf_key_is_down(0x49)) { g_move_intent_a = 4; g_move_intent_b = 1; }
            else { g_move_intent_a = 0; g_move_intent_b = -1; }
            break;
        case 0x150:
            if (pf_key_is_down(0x47)) { g_move_intent_a = 5; g_move_intent_b = -1; }
            else if (pf_key_is_down(0x49)) { g_move_intent_a = 5; g_move_intent_b = 1; }
            else { g_move_intent_a = 0; g_move_intent_b = 1; }
            break;
        case 0x14d:
        case 0x151:
            g_move_intent_a = 2; g_move_intent_b = 1;
            break;
        case 0x14b:
        case 0x14f:
            g_move_intent_a = 2; g_move_intent_b = -1;
            break;
        case 0x14c:
            memset(g_move_vel, 0, 12);
            g_move_intent_a = -1;
            break;
        case 0x52:
            if (pf_shift_state(3)) save_quick_load();
            break;
        case 0x54:
            sprintf(g_text_buf, g_fmt_time_of_day, g_time_of_day >> 16, ((g_time_of_day >> 16) + 1) % 24);
            g_msg_expire_tick = pf_ticks() + 0x5a;
            strcpy(g_msg_text, g_text_buf);
            g_msg_pending = 1;
            hud_msg_draw();
            break;
        }
        if (g_pause_requested) game_pause();
        i = 0;
        if (g_move_intent_a > -1) {
            if (g_move_intent_a == 4 && g_move_vel[4] == 0) g_move_vel[4] = abs(g_move_vel[0]) * g_move_intent_b;
            if (g_move_intent_a == 5 && g_move_vel[5] == 0) g_move_vel[5] = abs(g_move_vel[5]) * g_move_intent_b;
            g_move_vel[g_move_intent_a] += g_move_intent_b * g_move_accel[g_move_intent_a];
            move_clamp_axis(g_move_intent_a);
            if (g_move_intent_a == 4) {
                g_move_vel[0] = abs(g_move_vel[4]);
                g_move_vel[0] = -g_move_vel[0];
                g_move_vel[1] = g_move_vel[4];
                move_clamp_axis(0);
                i = 2;
                move_clamp_axis(1);
            }
            if (g_move_intent_a == 5) {
                g_move_vel[0] = abs(g_move_vel[5]);
                g_move_vel[1] = g_move_vel[5];
                move_clamp_axis(0);
                i = 2;
                move_clamp_axis(1);
            }
        }
        for (; i < 5; i++) {
            if (i != g_move_intent_a || g_move_intent_b * g_move_vel[i] < 0) {
                if (g_move_vel[i] > 0) {
                    g_move_vel[i] -= g_move_decel[i];
                    if (g_move_vel[i] < 0) g_move_vel[i] = 0;
                } else if (g_move_vel[i] < 0) {
                    g_move_vel[i] += g_move_decel[i];
                    if (g_move_vel[i] > 0) g_move_vel[i] = 0;
                }
            }
        }
        if (g_move_forward || g_move_turn || g_move_strafe) {
            g_move_turn = (short)((unsigned)(g_move_turn * 10) >> 3);
            g_move_forward = (short)((unsigned)(g_move_forward * 20) >> 3);
        } else {
            g_move_strafe = g_move_vel[2];
            g_move_turn = (short)((unsigned)(g_move_vel[1] * 20) >> 3);
            g_move_forward = (short)((unsigned)((g_move_vel[3] + g_move_vel[0]) * 20) >> 3);
        }
        g_move_intent_a = -1;
        sys_frame_mark();
        party_expire_hand_timers();
        party_expire_effects();
        hud_expire_spell_panels();
        party_motion_update();
        door_anim_step();
        view_render_frame();
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        hud_draw_party_panels(1);
        snd_sfx_flush_queue();
        snd_update_ambient();
        sys_wait_ticks(2, 0);
        if (g_pending_story_event) story_event_dispatch();
        if (g_menu_request) game_menu();
        ui_click_dispatch();
        hud_msg_draw();
        hud_msg_expire();
        clock_advance_time();
        if (g_view_spin) {
            if (g_opt_step_movement) g_party_facing = (g_party_facing + 0x5a) % 360;
            else g_party_facing = (g_party_facing + 0xf) % 360;
        }
        script_run_timed_triggers();
        if (g_mouse_toggle_request || kbd_take_space()) {
            mouse_toggle_capture();
            g_mouse_toggle_request = 0;
        }
    }
}

#undef g_text_buf
#undef sys_wait_ticks
/* ---- from build/var/mod/parts/p30294.c */
/* gfx_clear_both_pages @ 00030294 */
extern void pagestack_push(int); extern void gfx_set_draw_page(unsigned char); extern void pf_video_fill_rect(int, int, int, int, int); extern void pagestack_pop(void);
extern short g_gfx_rows;
void gfx_clear_both_pages(void)
{
    pagestack_push(0);
    gfx_set_draw_page(0);
    pf_video_fill_rect(0, 0, g_gfx_rows, 0x140, 0);
    gfx_set_draw_page(1);
    pf_video_fill_rect(0, 0, g_gfx_rows, 0x140, 0);
    pagestack_pop();
}

/* ---- from build/var/mod/parts/p302f0.c */
/* sys_check_disk_space @ 000302f0: check the free disk space at start-up and warn or exit */
struct DF { unsigned short total, avail, spc, bps; };
extern unsigned _dos_getdiskfree(unsigned, struct DF *); extern void exit(int), pf_dos_print(char *), pf_key_get(void);
extern char *g_msg_disk_low_1, *g_msg_disk_low_2, *g_msg_disk_low_3, *g_msg_disk_warn_1, *g_msg_disk_warn_2, *g_msg_disk_warn_3, *g_msg_disk_warn_4, *g_msg_disk_warn_5, *g_msg_disk_warn_6, *g_msg_press_any_key, *g_msg_disk_unknown_1, *g_msg_disk_unknown_2, *g_msg_disk_unknown_3, *g_msg_disk_unknown_4, *g_msg_disk_unknown_5, *g_msg_disk_unknown_6, *g_msg_disk_unknown_7;
void sys_check_disk_space(void)
{
    struct DF d; unsigned free;
    if (_dos_getdiskfree(0, &d) == 0) {
        free = d.bps;
        free *= d.spc;
        free *= d.avail;
        if (free < 0x200000) {
            pf_dos_print(g_msg_disk_low_1);
            pf_dos_print(g_msg_disk_low_2);
            pf_dos_print(g_msg_disk_low_3);
            exit(1);
        }
        if (free < 0x306000) {
            pf_dos_print(g_msg_disk_warn_1);
            pf_dos_print(g_msg_disk_warn_2);
            pf_dos_print(g_msg_disk_warn_3);
            pf_dos_print(g_msg_disk_warn_4);
            pf_dos_print(g_msg_disk_warn_5);
            pf_dos_print(g_msg_disk_warn_6);
            pf_dos_print(g_msg_press_any_key);
            pf_key_get();
        }
    } else {
        pf_dos_print(g_msg_disk_unknown_1);
        pf_dos_print(g_msg_disk_unknown_2);
        pf_dos_print(g_msg_disk_unknown_3);
        pf_dos_print(g_msg_disk_unknown_4);
        pf_dos_print(g_msg_disk_unknown_5);
        pf_dos_print(g_msg_disk_unknown_6);
        pf_dos_print(g_msg_disk_unknown_7);
        pf_key_get();
    }
}

/* ---- from build/var/mod/parts/p30440.c */
extern void gfx_clear_both_pages(void); /* module prototype */
extern void sys_check_disk_space(void); /* module prototype */
#define res_load ((void (*)(char *, int))res_load)
/* game_init @ 00030440: start the game: title, palette, music, load or create the party, set up the view; resume a saved game (arg) when one exists */
void *memset(void *, int, unsigned);
extern void sys_init(char *, int), ui_set_msgbox_style(char *, int, char), gfx_set_mode(int), gfx_set_palette(unsigned char *), options_load(void), snd_music_set_volume(int);
extern int pf_file_exists(char *, unsigned short), pf_file_open_read(char *); extern void res_load_game_data(void), sintab_load(void), front_intro_and_title(void), party_load_chars(void), pal_load(unsigned char *, int, int, char *, int);
extern void sys_quit_enable(void), gfx_set_draw_page(unsigned char), gfx_set_show_page(unsigned char), res_lock(char *, int), mouse_init_cursor(void), cursor_show(void), level_enter(int);
extern char *g_cfg; extern int g_res_base_hud;
extern unsigned char g_palette[], g_cursor_page; extern int g_palette_set, g_draw_page, g_text_fd, g_clock_running; extern unsigned g_time_of_day;
void game_init(int arg)
{
    int r;
    sys_init("RES", 0xb);
    if (!g_cfg[0x72]) sys_check_disk_space();
    ui_set_msgbox_style("Ravenloft", 1, 0x3c);
    gfx_set_mode(3);
    memset(g_palette, 0, 0x300);
    gfx_set_palette(g_palette);
    gfx_clear_both_pages();
    options_load();
    snd_music_set_volume(0x5a);
    r = pf_file_exists("CHARS", 0);
    g_text_fd = pf_file_open_read("t");
    res_load_game_data();
    sintab_load();
    if (!r) front_intro_and_title();
    else {
        party_load_chars();
        gfx_clear_both_pages();
    }
    pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
    gfx_set_palette(g_palette);
    sys_quit_enable();
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    res_load((char *)g_res_base_hud + 0x2c, 0);
    res_lock((char *)g_res_base_hud + 0x2c, 0);
    g_time_of_day = 0xe0000;
    if (r) {
        mouse_init_cursor();
        g_cursor_page = g_draw_page ^ 1;
        cursor_show();
        level_enter(arg);
    }
    g_clock_running = 1;
}

#undef res_load
/* ---- from build/var/mod/parts/p305b4.c */
extern void game_main_loop(void); /* module prototype */
extern void game_init(int arg); /* module prototype */
/* game_exit @ 000305b4: shut down and exit; main @ 00030608 (round 61 blind rewrite: the party position cells are records { unsigned short f; short i; } - the two records take four zero-savings memory nodes out of the level / n / x / y tie). main ends in game_exit(-1), expanded in line, so both live in this file. */
char *getenv(const char *); int atoi(const char *); void exit(int);
extern void mouse_refresh_cursor(void); extern void mem_free(void *); extern void sintab_free(void); extern void sys_shutdown_devices(void); extern void gfx_set_mode(int);

extern void *g_sintab_block_a, *g_sintab_block_b;
extern int g_view_param_a, g_ray_column_base, g_ray_x, g_ray_origin_y, g_ray_y, g_ray_origin_x, g_view_cos, g_view_sin;
extern int g_ray_step_a, g_ray_step_b, g_ray_step_c, g_view_scale, g_ray_aux_offset, g_ray_aux_x, g_ray_aux_y;
extern int g_quest_flags[8];
#include "world.h"
struct POS { unsigned short f; short i; };
/* STANDIN: the party cells 0x755d0 / 0x755d4 read as records through the level record (B00075618_b1 - 0x48 / - 0x44): the module declares them as unsigned short scalars (view_render_frame needs their -oa memory nodes), main needs no node for them */
#define PX (*(struct POS *)((char *)&B00075618_b1 - 0x48))
#define PY (*(struct POS *)((char *)&B00075618_b1 - 0x44))
extern int g_party_facing; extern unsigned g_pending_story_event;
void game_exit(int code)
{
    mouse_refresh_cursor();
    mem_free(g_sintab_block_a);
    mem_free(g_sintab_block_b);
    sintab_free();
    sys_shutdown_devices();
    if (code != 10 && code != 12) gfx_set_mode(0xff);
    exit(code);
}

extern void mouse_refresh_cursor(void); extern void mem_free(void *); extern void sintab_free(void); extern void sys_shutdown_devices(void); extern void gfx_set_mode(int);

extern void *g_sintab_block_a, *g_sintab_block_b;
extern int g_view_param_a, g_ray_column_base, g_ray_x, g_ray_origin_y, g_ray_y, g_ray_origin_x, g_view_cos, g_view_sin;
extern int g_ray_step_a, g_ray_step_b, g_ray_step_c, g_view_scale, g_ray_aux_offset, g_ray_aux_x, g_ray_aux_y;
extern int g_quest_flags[8];
extern int g_party_facing; extern unsigned g_pending_story_event;

void main(void)
{
    int level, x, y, n;
    level = 0x16;
    x = 4;
    y = 4;
    n = 0x10e;
    if (getenv("ALSIU")) {
        level = atoi(getenv("ALSIU"));
        x = atoi(getenv("KHSSDKJ"));
        y = atoi(getenv("CANLW"));
        n = atoi(getenv("SEPVON"));
    }
    g_view_param_a = 0;
    g_view_scale = 0;
    g_view_cos = 0;
    g_view_sin = 0;
    g_ray_origin_x = 0;
    g_ray_origin_y = 0;
    g_ray_column_base = 0;
    g_ray_step_a = 0;
    g_ray_step_c = 0;
    g_ray_x = 0;
    g_ray_y = 0;
    g_ray_step_b = 0;
    g_ray_aux_offset = 0;
    g_ray_aux_y = 0;
    g_ray_aux_x = 0;
    g_quest_flags[0] = 0;
    g_quest_flags[1] = 0;
    g_quest_flags[2] = 0;
    g_quest_flags[3] = 0;
    PX.f = 0x8000;
    PY.f = 0x8000;
    PX.i = x;
    PY.i = y;
    g_party_facing = n;
    game_init(level);
    g_pending_story_event = 0x270f;
    game_main_loop();
    game_exit(-1);
}

#undef PX
#undef PY

/* ---- module data _DATA 0005bed8-0005d670 (docs/data/dataown.CODE2.csv: inferred (ref; some shared)), generated by tools/data2c.py */
char *g_msg_poison = " FEELS THE EFFECT OF POISON.";
char *g_msg_disease = " FEELS THE EFFECT OF DISEASE.";
char *g_msg_game_paused = "Game is paused...Press 'P' to continue";
char *g_fmt_time_of_day = "It is currently between %d:00 and %d:00 R.S.T.";
char *g_msg_disk_low_1 = "\x0a\x0dRavenloft requires at LEAST 512K disk space to run properly\x0a\x0d";
char *g_msg_disk_low_2 = "and approximately another 1.5M for save games.\x0a\x0d";
char *g_msg_disk_low_3 = "Please make sure that you have 2M free on your hard drive.\x0a\x0d";
char *g_msg_disk_warn_1 = "\x0a\x0dYou have between 2 and 3 Meg. on your hard drive.  Ravenloft\x0a\x0d";
char *g_msg_disk_warn_2 = "requires approximately 2M on your hard drive to run properly\x0a\x0d";
char *g_msg_disk_warn_3 = "and for a couple save games.  If you are running a hard drive\x0a\x0d";
char *g_msg_disk_warn_4 = "compression utility, you may want to free some more space since\x0a\x0d";
char *g_msg_disk_warn_5 = "these programs may not report the true amount of hard drive\x0a\x0d";
char *g_msg_disk_warn_6 = "space available.\x0a\x0d\x0a\x0d";
char *g_msg_press_any_key = "Press any key to continue.";
char *g_msg_disk_unknown_1 = "\x0a\x0dRavenloft cannot get the amount of free space on your hard drive.\x0a\x0d";
char *g_msg_disk_unknown_2 = "It requires approximately 2M on your hard drive to run properly\x0a\x0d";
char *g_msg_disk_unknown_3 = "and for a couple save games.  If you are running a hard drive\x0a\x0d";
char *g_msg_disk_unknown_4 = "compression utility, you may want to free some more space since\x0a\x0d";
char *g_msg_disk_unknown_5 = "these programs may not report the true amount of hard drive\x0a\x0d";
char *g_msg_disk_unknown_6 = "space available.\x0a\x0d\x0a\x0d";
char *g_msg_disk_unknown_7 = "Press any key to continue.";
int g_speech_voice = 0;
int g_view_overlay_mode = 0;
unsigned char g_pad_0005bf34[4] = { 0, 0, 0, 0 };   /* no name in the sources */
unsigned char g_world_active = 1;
unsigned char g_pad_0005bf39[11] = { 0x3b, 0xd, 0xa, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
unsigned g_pending_story_event = 0;
int g_frame_strip_left = 0;
int g_frame_strip_right = 0;
int g_clock_hour_mark = 0;
int g_clock_effect_mark = 0;
int g_effect_tick_phase = -1;
int g_view_frame_piece_row[12] = { 4, 0x3e, 0x5d, 0xb6, 0xc7, 0x100, 4, 0x37, 0x5d, 0xb5, 0xc7, 0xff };
int g_view_frame_piece_col[12] = { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x100, 0x11b, 0x11d, 0x11d, 0x11e, 0x113 };
struct REPL g_wall_tex_swap[10] = {
    0x15c, 0x15d,
    0x15d, 0x15e,
    0x15e, 0x15c,
    0xaa, 0xab,
    0xab, 0xaa,
    0x11b, 0x11c,
    0x11c, 0x11d,
    0x11d, 0x11b,
    0x101, 0x102,
    0x102, 0x101
};
unsigned char g_sky_fill_by_light[12] = { 0x2b, 0x2b, 0x2a, 0x29, 0x28, 0x27, 0x26, 0x25, 0x24, 0x24, 0x24 };
int g_sky_last_facing = -1;
short g_move_accel[6] = { 10, 0xf, 10, 0x14, 10, 10 };
short g_move_vel[6] = { 0 };
short g_move_decel[6] = { 0x19, 0x50, 0x14, 0x14, 0x19, 0x19 };
int g_timed_script_phase = 0;
int g_timed_script_mark = 0;
unsigned char g_dir_work[5] = { 0x57, 0x4f, 0x52, 0x4b };   /* only other modules name it: bytes */
unsigned char g_opt_double_click_speed = 9;   /* type from another module's declaration */
unsigned char g_opt_floors = 1;
unsigned char g_opt_ceiling = 1;
unsigned char g_opt_sky = 1;
unsigned char g_opt_sprite_dither = 1;   /* type from another module's declaration */
unsigned char g_opt_distancing = 0x80;   /* type from another module's declaration */
unsigned char g_opt_sound = 1;   /* type from another module's declaration */
unsigned char g_opt_music = 1;   /* type from another module's declaration */
unsigned char g_view_fog_limit = 0;   /* type from another module's declaration */
unsigned char g_opt_palette_intensity = 0;   /* type from another module's declaration */
unsigned char g_opt_step_movement = 0;
unsigned char g_opt_tail[4] = { 0, 0, 0, 0x6e };   /* no name in the sources */
int g_palette_set = 0;
int g_missile_count = 0;   /* type from another module's declaration */
unsigned char g_pad_0005c03c[4] = { 1, 0x74, 0x20, 0x70 };   /* no name in the sources */
void *g_view_side_image = 0;
int g_view_subcell_row = 0;
int g_view_subcell_col = 0;
int g_mouse_turn_accum = 0;   /* type from another module's declaration */
int g_draw_page = 1;
unsigned char g_palette[769] = { 0xff };
unsigned char g_palette_backup[771] = { 0xff };   /* only other modules name it: bytes */
int g_party_facing = 0;
void *g_sintab_block_a = 0;
void *g_sintab_block_b = 0;
unsigned char g_sintab_block_a_part[100] = {
    0, 0, 0, 0, 0, 1, 3, 7, 0xf, 0xf, 0xf, 0xf, 0xf, 2, 6, 0xe,
    0xe, 0xe, 0xe, 0xe, 0xe, 4, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 8, 8, 8,
    8, 8, 8, 8, 8, 0, 0, 0, 0, 1, 3, 7, 0xf, 0, 0, 0,
    1, 3, 7, 0xf, 0xf, 0, 0, 1, 3, 7, 0xf, 0xf, 0xf, 0, 1, 3,
    7, 0xf, 0xf, 0xf, 0xf, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 3, 0, 0, 0,
    0, 0, 1, 3
};   /* only other modules name it: bytes */
unsigned g_level = 0xffffffff;
int g_sintab_param7 = 0;   /* type from another module's declaration */
int g_sintab_param3 = 0;   /* type from another module's declaration */
int g_sintab_param2 = 0;   /* type from another module's declaration */
int g_sintab_param1 = 0;   /* type from another module's declaration */
int g_sintab_param4 = 0;   /* type from another module's declaration */
int g_sintab_param5 = 0;   /* type from another module's declaration */
int g_turn_accum = 0;   /* type from another module's declaration */
int g_move_forward = 0;
int g_move_turn = 0;
int g_move_strafe = 0;
unsigned char g_view_scratch_c6f4[60] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
int g_sintab_shade_max = 0;   /* type from another module's declaration */
int g_sintab_param12 = 0;   /* type from another module's declaration */
int g_sintab_tile_count = 0;   /* type from another module's declaration */
unsigned char g_sintab_table_400[1024] = { 0 };   /* only other modules name it: bytes */
unsigned char *g_level_col_wall_objects[128] = { 0 };
unsigned char *g_level_col_doors[130] = { 0 };
unsigned char g_level_trigger_scripts[4] = { 0 };   /* only other modules name it: bytes */
short g_mouse_pointer_mode = 1;   /* type from another module's declaration */
unsigned char g_mouse_toggle_request = 0;
unsigned char g_pad_0005cf4b[1] = { 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
unsigned g_time_of_day = 0;
unsigned char g_doors_moving = 0;   /* type from another module's declaration */
unsigned char g_pad_0005cf51[3] = { 0, 0, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int g_msg_expire_tick = -1;
unsigned char g_frame_recapture = 1;
unsigned char g_msg_pending = 0;
unsigned char g_portrait_dirty[1] = { 0 };
unsigned char g_portrait_dirty_1 = 0;
unsigned char g_portrait_dirty_2 = 0;
unsigned char g_portrait_dirty_3 = 0;
unsigned char g_pad_0005cf5e[2] = { 0, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int g_hand_glyph_mask[2] = { 0x88000, 0x80100 };
unsigned char g_active_hand = 0;
unsigned char g_pad_0005cf69[3] = { 0, 0, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int g_view_spin = 0;
unsigned char g_status_tint_0_2[768] = {
    0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 3, 4, 5, 6, 7,
    8, 9, 10, 0xb, 0xc, 0xd, 0xe, 0xf, 0x10, 0x11, 0x12, 0x13, 0x1c, 0x1c, 0x1c, 0x1c,
    0x1c, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27,
    0x30, 0x30, 0x30, 0x30, 0x30, 0x31, 0x31, 0x31, 0x31, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37,
    0xd2, 0xd4, 0xd5, 0xd6, 0xd8, 0xda, 0xdc, 0xde, 0x48, 0x48, 0x48, 0x48, 0x48, 0x49, 0x49, 0x49,
    0x49, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57,
    0x60, 0x60, 0x60, 0x60, 0x60, 0x61, 0x61, 0x61, 0x61, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67,
    0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d, 0x6e, 0x6f, 0x78, 0x78, 0x78, 0x78, 0x78, 0x79, 0x79, 0x79,
    0x79, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
    0x90, 0x90, 0x90, 0x90, 0x90, 0x91, 0x91, 0x91, 0x91, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97,
    0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f, 0xa8, 0xa8, 0xa8, 0xa8, 0xa8, 0xa9, 0xa9, 0xa9,
    0xa9, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf, 0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7,
    0xb8, 0xb9, 0xba, 0xc3, 0xc3, 0xc3, 0xc3, 0xc3, 0xc4, 0xc4, 0xc4, 0xc4, 0xc4, 0xc5, 0xc6, 0xc7,
    0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7,
    0xd8, 0xd9, 0xe2, 0xe2, 0xe2, 0xe2, 0xe2, 0xe3, 0xe3, 0xe3, 0xe3, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7,
    0xe8, 0xe9, 0xea, 0xeb, 0xec, 0xed, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff,
    0, 0, 1, 1, 2, 2, 3, 3, 4, 5, 6, 7, 8, 9, 10, 0xb,
    0xc, 0xd, 0xe, 0xf, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x1c, 0x1c, 0x1d, 0x1d,
    0x1e, 0x1e, 0x1f, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b,
    0x30, 0x30, 0x31, 0x31, 0x32, 0x32, 0x33, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b,
    0xbc, 0xbd, 0xd9, 0xda, 0xdb, 0xdd, 0xde, 0xdf, 0x48, 0x48, 0x49, 0x49, 0x4a, 0x4a, 0x4b, 0x4b,
    0x4c, 0x4d, 0x4e, 0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b,
    0x60, 0x60, 0x61, 0x61, 0x62, 0x62, 0x63, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b,
    0x6c, 0x6d, 0x6e, 0x6f, 0x70, 0x71, 0x72, 0x73, 0x78, 0x78, 0x79, 0x79, 0x7a, 0x7a, 0x7b, 0x7b,
    0x7c, 0x7d, 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b,
    0x90, 0x90, 0x91, 0x91, 0x92, 0x92, 0x93, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0x9b,
    0x9c, 0x9d, 0x9e, 0x9f, 0xa0, 0xa1, 0xa2, 0xa3, 0xa8, 0xa8, 0xa9, 0xa9, 0xaa, 0xaa, 0xab, 0xab,
    0xac, 0xad, 0xae, 0xaf, 0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xbb,
    0xbc, 0xbd, 0xbe, 0xc3, 0xc3, 0xc4, 0xc4, 0xc5, 0xc5, 0xc6, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb,
    0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb,
    0xdc, 0xdd, 0xe2, 0xe2, 0xe3, 0xe3, 0xe4, 0xe4, 0xe5, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xeb,
    0xec, 0xed, 0xee, 0xef, 0xf0, 0xf1, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0xb, 0xc, 0xd, 0xe, 0xf,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d, 0x6e, 0x6f,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f,
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e, 0x8f,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f,
    0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf,
    0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xbb, 0xbc, 0xbd, 0xbe, 0xbf,
    0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf,
    0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf,
    0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xeb, 0xec, 0xed, 0xee, 0xef,
    0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff
};
unsigned char g_status_tint_3[256] = {
    0, 0x92, 0x92, 0x92, 0x93, 0x93, 0x93, 0x95, 0x95, 0x97, 0x98, 0x99, 0x99, 0x9a, 0x9b, 0x9c,
    0x9d, 0x9e, 0x9e, 0x9f, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa4, 0xa5, 0xa6, 0x92, 0x92, 0x92, 0x93,
    0x95, 0x95, 0x97, 0x97, 0x98, 0x99, 0x99, 0x9a, 0x9b, 0x9c, 0x9e, 0x9f, 0xa1, 0xa3, 0xa4, 0xa5,
    0x92, 0x92, 0x92, 0x93, 0x95, 0x95, 0x96, 0x97, 0x97, 0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e,
    0x9f, 0x9f, 0xa1, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0x92, 0x92, 0x92, 0x93, 0x94, 0x94, 0x95, 0x96,
    0x96, 0x97, 0x98, 0x98, 0x99, 0x99, 0x9a, 0x9b, 0x9b, 0x9c, 0x9d, 0x9e, 0xa0, 0xa1, 0xa3, 0xa4,
    0x92, 0x92, 0x92, 0x93, 0x95, 0x96, 0x97, 0x97, 0x98, 0x98, 0x99, 0x99, 0x9a, 0x9a, 0x9b, 0x9c,
    0x9d, 0x9e, 0x9f, 0xa0, 0xa1, 0xa3, 0xa4, 0xa4, 0x92, 0x92, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97,
    0x97, 0x98, 0x99, 0x99, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9e, 0x9e, 0x9f, 0xa1, 0xa4, 0xa5,
    0x92, 0x92, 0x93, 0x94, 0x96, 0x97, 0x97, 0x98, 0x99, 0x99, 0x99, 0x99, 0x9a, 0x9b, 0x9b, 0x9c,
    0x9e, 0x9e, 0xa0, 0xa1, 0xa2, 0xa4, 0xa4, 0xa5, 0x92, 0x92, 0x92, 0x93, 0x94, 0x96, 0x97, 0x97,
    0x96, 0x97, 0x97, 0x97, 0x98, 0x99, 0x99, 0x9a, 0x9b, 0x9c, 0x9e, 0x9e, 0x9f, 0xa0, 0xa2, 0xa3,
    0xa4, 0xa4, 0xa6, 0x92, 0x92, 0x92, 0x92, 0x94, 0x94, 0x95, 0x96, 0x97, 0x97, 0x98, 0x98, 0x99,
    0x99, 0x9a, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9e, 0x9f, 0xa0, 0xa1, 0xa2, 0xa2, 0xa3, 0xa4, 0xa4,
    0xa5, 0xa6, 0x92, 0x92, 0x92, 0x94, 0x96, 0x97, 0x97, 0x98, 0x99, 0x99, 0x9a, 0x9a, 0x9b, 0x9c,
    0x9e, 0x9f, 0xa0, 0xa2, 0xa3, 0xa4, 0x96, 0x97, 0x97, 0x98, 0x98, 0x99, 0x99, 0x99, 0x99, 0xa6
};   /* only other modules name it: bytes */
unsigned char g_status_tint_4[256] = {
    0, 2, 2, 2, 3, 3, 3, 6, 6, 8, 9, 10, 0xb, 0xc, 0xd, 0xe,
    0xf, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 2, 2, 2, 3,
    6, 6, 8, 8, 9, 10, 0xb, 0xc, 0xd, 0xe, 0x10, 0x12, 0x14, 0x16, 0x18, 0x19,
    2, 2, 2, 3, 6, 6, 7, 8, 8, 9, 0xb, 0xc, 0xd, 0xe, 0xf, 0x10,
    0x12, 0x12, 0x14, 0x14, 0x15, 0x16, 0x18, 0x19, 2, 2, 2, 3, 5, 5, 6, 7,
    7, 8, 9, 9, 10, 0xb, 0xc, 0xd, 0xd, 0xe, 0xf, 0x11, 0x13, 0x14, 0x16, 0x18,
    2, 2, 2, 3, 6, 7, 8, 8, 9, 9, 10, 0xb, 0xc, 0xc, 0xd, 0xe,
    0xf, 0x11, 0x12, 0x13, 0x14, 0x16, 0x17, 0x18, 2, 2, 2, 3, 5, 6, 7, 8,
    8, 9, 10, 0xb, 0xb, 0xc, 0xd, 0xe, 0xf, 0x10, 0x10, 0x11, 0x12, 0x14, 0x17, 0x19,
    2, 2, 3, 5, 7, 8, 8, 9, 10, 10, 0xb, 0xb, 0xc, 0xd, 0xd, 0xe,
    0x10, 0x11, 0x13, 0x14, 0x15, 0x17, 0x18, 0x19, 2, 2, 2, 3, 5, 7, 8, 8,
    7, 8, 8, 8, 9, 10, 0xb, 0xc, 0xd, 0xe, 0x10, 0x11, 0x12, 0x13, 0x15, 0x16,
    0x17, 0x18, 0x1a, 2, 2, 2, 2, 5, 5, 6, 7, 8, 8, 9, 9, 10,
    0xb, 0xc, 0xc, 0xd, 0xe, 0xf, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x15, 0x16, 0x17, 0x18,
    0x19, 0x1a, 2, 2, 2, 5, 7, 8, 8, 9, 10, 10, 0xc, 0xc, 0xd, 0xe,
    0x10, 0x12, 0x13, 0x15, 0x16, 0x18, 7, 8, 8, 9, 9, 10, 0xb, 0xb, 0xb, 0x1a
};   /* only other modules name it: bytes */
unsigned char g_status_tint_5[512] = {
    0x60, 0x60, 0x61, 0x62, 0x62, 0x63, 0x63, 0x65, 0x66, 0x67, 0x68, 0x69, 0x69, 0x6a, 0x6b, 0x6c,
    0x6d, 0x6e, 0x6e, 0x6f, 0x70, 0x71, 0x72, 0x73, 0x74, 0x74, 0x75, 0x76, 0x60, 0x60, 0x62, 0x63,
    0x64, 0x65, 0x65, 0x66, 0x67, 0x68, 0x69, 0x69, 0x6b, 0x6c, 0x6e, 0x6f, 0x71, 0x72, 0x74, 0x75,
    0x60, 0x61, 0x63, 0x63, 0x63, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d,
    0x6e, 0x6f, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x60, 0x60, 0x62, 0x62, 0x62, 0x63, 0x63, 0x63,
    0x63, 0x64, 0x65, 0x67, 0x68, 0x69, 0x69, 0x6a, 0x6a, 0x6b, 0x6c, 0x6d, 0x6f, 0x71, 0x72, 0x74,
    0x60, 0x60, 0x62, 0x63, 0x63, 0x63, 0x65, 0x66, 0x66, 0x67, 0x68, 0x69, 0x69, 0x6a, 0x6a, 0x6b,
    0x6c, 0x6e, 0x6f, 0x70, 0x72, 0x73, 0x73, 0x74, 0x60, 0x61, 0x62, 0x63, 0x63, 0x65, 0x65, 0x65,
    0x67, 0x67, 0x68, 0x69, 0x69, 0x6a, 0x6a, 0x6b, 0x6c, 0x6d, 0x6d, 0x6e, 0x6f, 0x71, 0x73, 0x75,
    0x60, 0x61, 0x63, 0x64, 0x66, 0x67, 0x67, 0x68, 0x68, 0x69, 0x69, 0x69, 0x6a, 0x6a, 0x6b, 0x6c,
    0x6d, 0x6e, 0x6f, 0x71, 0x72, 0x73, 0x74, 0x75, 0x60, 0x60, 0x61, 0x62, 0x63, 0x63, 0x63, 0x65,
    0x63, 0x64, 0x65, 0x65, 0x67, 0x68, 0x69, 0x69, 0x6a, 0x6c, 0x6c, 0x6e, 0x6e, 0x70, 0x71, 0x72,
    0x73, 0x74, 0x75, 0x60, 0x62, 0x63, 0x63, 0x63, 0x63, 0x64, 0x65, 0x65, 0x66, 0x67, 0x68, 0x69,
    0x69, 0x69, 0x6a, 0x6b, 0x6c, 0x6c, 0x6d, 0x6e, 0x6f, 0x6f, 0x71, 0x71, 0x72, 0x73, 0x74, 0x74,
    0x75, 0x76, 0x60, 0x61, 0x63, 0x63, 0x63, 0x65, 0x66, 0x67, 0x67, 0x68, 0x69, 0x69, 0x6a, 0x6c,
    0x6d, 0x6e, 0x6f, 0x72, 0x73, 0x74, 0x71, 0x73, 0x74, 0x74, 0x65, 0x67, 0x69, 0x6a, 0x69, 0x72,
    0x78, 0x78, 0x78, 0x78, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f, 0x80, 0x80, 0x81, 0x82, 0x83, 0x84,
    0x84, 0x86, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8c, 0x8d, 0x8d, 0x78, 0x78, 0x78, 0x78,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x7a, 0x7d, 0x7f, 0x80, 0x81, 0x84, 0x86, 0x88, 0x8a, 0x8c, 0x8d,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x7b, 0x7d, 0x7e, 0x7f,
    0x81, 0x82, 0x84, 0x86, 0x87, 0x89, 0x8b, 0x8c, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x7a, 0x7b, 0x7d, 0x80, 0x83, 0x86, 0x87, 0x8a,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x7a, 0x7b, 0x7c, 0x7d,
    0x80, 0x81, 0x84, 0x86, 0x86, 0x88, 0x8a, 0x8b, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78,
    0x78, 0x7a, 0x7c, 0x7d, 0x7f, 0x7f, 0x80, 0x80, 0x81, 0x82, 0x83, 0x83, 0x84, 0x87, 0x89, 0x8c,
    0x78, 0x78, 0x78, 0x78, 0x7a, 0x7b, 0x7c, 0x7c, 0x7d, 0x7e, 0x7f, 0x80, 0x80, 0x81, 0x82, 0x82,
    0x84, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8c, 0x8c, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x7b, 0x7b, 0x7d, 0x80, 0x81, 0x81, 0x83, 0x85, 0x86, 0x88,
    0x89, 0x8b, 0x8c, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x7b, 0x7b,
    0x7b, 0x7e, 0x7f, 0x7f, 0x80, 0x81, 0x81, 0x83, 0x83, 0x84, 0x86, 0x86, 0x87, 0x89, 0x8a, 0x8c,
    0x8c, 0x8d, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x7b, 0x7b, 0x7c, 0x80,
    0x81, 0x83, 0x86, 0x86, 0x89, 0x8a, 0x80, 0x84, 0x89, 0x8b, 0x78, 0x78, 0x7a, 0x7b, 0x80, 0x8a
};   /* only other modules name it: bytes */
/* ---- end of module data _DATA */
#include "sizes.h"
