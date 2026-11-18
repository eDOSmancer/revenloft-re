#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
#include "records.h"
int B00072200_ew[8];
/* the party records, 4 x 0x248 bytes at 0x718e0, are one object (include/chars.h, docs/BSS.md) */
struct PC B000718e0_iO[4];   /* the four character records (include/records.h, include/chars.h) */
unsigned short B000698e0_b7[128 * 128];   /* the map: one cell word per square */
char B00069660_dl[640];
char B000693e0_hM[640];
char *B00068fe0_eN[256];
struct OBJR B00067618_e7[300];
struct COL B00065a18_cn[256];
int B00065618_e1[256];
struct MONR B00064d80_ay[100];
char B00064580_eK[2048];
/* BSS end */
#define B000718f0_hO (*(unsigned char (*)[568])((char *)&B000718e0_iO + 16)) /* STANDIN: view, B000718e0_iO + 0x10 */

/* Module: view_set_facing, quest_flag_set, quest_flag_clear, quest_flag_toggle, quest_flag_test, hud_msg_post, hud_msg_draw,
   hud_msg_update, hud_msg_expire, FUN_0002c328, res_string_get, ui_draw_stone_frame, hud_party_say, party_random_able_member,
   party_find_by_condition, story_party_remark, story_event_dispatch, party_expire_hand_timers, hud_expire_spell_panels, party_poison_disease_tick, clock_set,
   clock_advance_time, level_find_cell_object, level_door_open_state, level_cell_object_facing, hud_draw_view_frame, gfx_present_page, hud_draw_hand_button,
   level_animate_wall_textures, snd_start_area_music, snd_update_ambient, view_render_frame, party_status_icon, hud_draw_party_panels, move_clamp_axis,
   move_set_limit, move_clear_velocity, move_reset_limits, script_run_timed_triggers, view_set_palette_set, view_redraw_screen, game_pause,
   game_main_loop, gfx_clear_both_pages, sys_check_disk_space, game_init, game_exit, main */
/* ---- from build/var/mod/parts/p2c0c0.c */
/* view_set_facing @ 0002c0c0 */
extern unsigned char DAT_0005c02f; extern int DAT_0005c658;
void view_set_facing(int a)
{
    if (DAT_0005c02f) DAT_0005c658 = (((a / 45 + 1) % 8) / 2) * 90;
    else DAT_0005c658 = a;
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
extern int B00072200_ew[8];
extern unsigned DAT_0005bf44;
extern void party_elf_vision(void);
extern int party_has_item(int), party_find_npc(char *);
void quest_flag_set(int i) { B00072200_ew[i / 32] |= 1 << (i % 32); }

/* ---- from build/var/mod/parts/p2c160.c */
/* quest_flag_clear, quest_flag_test: bit clear / test in B00072200_ew */
extern int B00072200_ew[8];
void quest_flag_clear(int i) { B00072200_ew[i / 32] &= ~(1 << (i % 32)); }

/* ---- from build/var/mod/parts/p2c1a0.c */
#define B00072200_ew ((unsigned *)B00072200_ew)
/* quest_flag_set, quest_flag_toggle: bit set / toggle in B00072200_ew */


void quest_flag_toggle(int i) { B00072200_ew[i / 32] ^= 1 << (i % 32); }

#undef B00072200_ew
/* ---- from build/var/mod/parts/p2c1dc.c */
extern int B00072200_ew[8];
extern unsigned DAT_0005bf44;
extern void party_elf_vision(void);
extern int party_has_item(int), party_find_npc(char *);

int quest_flag_test(int i) { return (B00072200_ew[i / 32] & (1 << (i % 32))) >> (i % 32); }

/* ---- from build/var/mod/parts/p2c21c.c */
/* hud_msg_post @ 0002c21c */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int pf_ticks(void);
extern int DAT_0005cf54; extern unsigned char DAT_0005cf59; extern char B00064580_eK[2048];
void hud_msg_post(const char *s)
{
    DAT_0005cf54 = pf_ticks() + 0x5a;
    strcpy(B00064580_eK, s);
    DAT_0005cf59 = 1;
}

/* ---- from build/var/mod/parts/p2c258.c */
/* hud_msg_draw @ 0002c258 */
extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void text_draw_at(int, int, void *, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern unsigned char DAT_0005cf59; extern int DAT_0005c050, B0007222c_cz; extern char B00064580_eK[2048];
void hud_msg_draw(void)
{
    if (DAT_0005cf59) {
        gfx_set_draw_page(DAT_0005c050);
        gfx_draw_image(0, 0x106, 0x20, B0007222c_cz);
        text_draw_at(0x107, 0x22, B00064580_eK, 1);
        gfx_page_copy_region(DAT_0005c050, 0x106, 0x20, 0xc, 0x100);
        DAT_0005cf59 = 0;
    }
}

/* ---- from build/var/mod/parts/p2c2c4.c */
extern void hud_msg_draw(void); /* module prototype */
#define pf_ticks ((unsigned (*)(void))pf_ticks)
/* hud_msg_expire @ 0002c2cc */
 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int DAT_0005cf54; extern int DAT_0005c050, B0007222c_cz;

void hud_msg_expire(void);
void hud_msg_update(void) { hud_msg_draw(); hud_msg_expire(); }

 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int DAT_0005cf54; extern int DAT_0005c050, B0007222c_cz;


void hud_msg_expire(void)
{
    if (pf_ticks() > DAT_0005cf54) {
        gfx_set_draw_page(DAT_0005c050);
        gfx_draw_image(0, 0x106, 0x20, B0007222c_cz);
        DAT_0005cf54 = -1;
        gfx_page_copy_region(DAT_0005c050, 0x106, 0x20, 0xc, 0x100);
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
extern void pf_file_seek(int, int, int), pf_file_read(void *, unsigned, int); extern int B00072224_hh;
void res_string_get(unsigned char *buf, int n)
{
    int off; unsigned short len;
    pf_file_seek(n * 4 + 4, 0, B00072224_hh);
    pf_file_read(&off, 4, B00072224_hh);
    pf_file_seek(off, 0, B00072224_hh);
    pf_file_read(&len, 2, B00072224_hh);
    pf_file_read(buf, len, B00072224_hh);
    buf[len] = 0;
    if (len) do buf[len - 1] ^= 0xdc; while (--len);
}

/* ---- from build/var/mod/parts/p2c40c.c */
/* Round 41: MATCH in module 0x2c0c0 (-3s -ox -oe -oa -ot). The top/bottom loop counts from 0 like the right-edge loop (i < (w - 0x40) / 2, x + i and x + w - 0x10 - i): the loop optimiser builds both inductions and the replaced bound, which gives the original preheader (x + w recomputed, one load of x for the bound and the start, bound in a frame slot). Round 15 had this shape but an early ebx/esi tie moved in the module text of that time; in the current module text it does not. Earlier notes (rounds 15-39) described the pointer-form loop. */
int rand(void);
extern void res_load(int, int), pagestack_push(int), gfx_draw_res_clip(int, int, int, int, int), pagestack_pop(void);
extern int B000758dc_cl;
void ui_draw_stone_frame(int win, int x, int y, int w, int h)
{
    int i, j, k, e;
    if (w < 0x40) w = 0x40;
    if (h < 0x50) h = 0x50;
    w = w + 0x1f & ~0x1f;
    h = h + 0xf & ~0xf;
    res_load(B000758dc_cl + 0x29, 0);
    res_load(B000758dc_cl + 0x2a, 0);
    res_load(B000758dc_cl + 0x2b, 0);
    pagestack_push(win);
    gfx_draw_res_clip(8, x - 0x10, y - 8, B000758dc_cl + 0x29, 0);
    gfx_draw_res_clip(4, x + w, y - 8, B000758dc_cl + 0x29, 0);
    gfx_draw_res_clip(7, x + w, y + h, B000758dc_cl + 0x29, 0);
    gfx_draw_res_clip(0xb, x - 0x10, y + h, B000758dc_cl + 0x29, 0);
    gfx_draw_res_clip(0, x + (w - 0x40) / 2, y - 0x20, B000758dc_cl + 0x2a, 0);
    gfx_draw_res_clip(1, x + (w - 0x40) / 2, y + h, B000758dc_cl + 0x2a, 0);
    gfx_draw_res_clip(0, x + w, (h - 0x50) / 2 + y, B000758dc_cl + 0x2b, 0);
    for (j = 0; j < h; j += 8) gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 9, x - 0x10, y + j, B000758dc_cl + 0x29, 0);
    for (j = 0; j < (h - 0x50) / 2; j += 8) {
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 5, x + w, y + j, B000758dc_cl + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 5, x + w, y + h - 8 - j, B000758dc_cl + 0x29, 0);
    }
    for (i = 0; i < (w - 0x40) / 2; i += 0x10) {
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 0xc, x + i, y - 8, B000758dc_cl + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 0xc, x + w - 0x10 - i, y - 8, B000758dc_cl + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 0xe, x + i, y + h, B000758dc_cl + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rand() * 2 >> 15) + 0xe, x + w - 0x10 - i, y + h, B000758dc_cl + 0x29, 0);
    }
    for (i = 0; i < w; i += 0x10)
        for (j = 0; j < h; j += 8) gfx_draw_res_clip((unsigned)rand() * 4 >> 15, x + i, y + j, B000758dc_cl + 0x29, 0);
    pagestack_pop();
}

/* ---- from build/var/mod/parts/p2c77c.c */
extern void res_string_get(unsigned char *buf, int n); /* module prototype */
extern void ui_draw_stone_frame(int win, int x, int y, int w, int h); /* module prototype */
#include "chars.h"
#define M000718e0_iO ((char *)&B000718e0_iO)
/* hud_party_say @ 0002c77c: party member i says string s: bubble sized to the text, portrait, text, wait for a click */
void *memset(void *, int, unsigned);
extern void *mem_alloc(int); extern void gfx_page_show_back(void), gfx_set_draw_page(unsigned char), dialogue_expand_alternatives(unsigned char *, char *, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, char *, int); extern void gfx_draw_res(int, int, int, int, int), snd_play_voice(int), gfx_page_show(int), sys_wait_ticks(unsigned, int), ui_click_flush(void), snd_sfx_stop(void), mem_free(void *);
extern int mouse_poll_buttons(void);
extern int DAT_0005c050, B000758e4_h7, DAT_0005bf2c, B00075614_lm; extern unsigned char DAT_0005759c[];  extern short DAT_0005a6be, DAT_0005a6bc;
void hud_party_say(int i, int s)
{
    char *buf; int n, pic;
    buf = mem_alloc(0x800);
    memset(buf, 0, 0x800);
    gfx_page_show_back();
    gfx_set_draw_page(DAT_0005c050);
    res_string_get(DAT_0005759c, s);
    dialogue_expand_alternatives(DAT_0005759c, buf, 0x800);
    n = gfx_draw_text_wrapped(1, 0x7e, 0x55, 0xc, 0x96, buf, 1);
    n++;
    pic = *(unsigned char *)(M000718e0_iO + i * 0x248 + 0x13) * 0x17 + B000758e4_h7 + *(signed char *)(M000718e0_iO + i * 0x248 + 0x12);
    if (*(unsigned short *)(M000718e0_iO + i * 0x248 + 0x10) & 0x100) pic += 0x2e;
    ui_draw_stone_frame(DAT_0005c050, 0x20, 0x50, n * 0xc + 0x5e, 0xa0);
    gfx_draw_res(0, 0x24, 0x86, pic, 1);
    gfx_draw_text_wrapped(1, 0x7e, 0x55, 0xc, 0x96, buf, 1);
    if (DAT_0005bf2c) snd_play_voice(B00075614_lm + DAT_0005bf2c);
    gfx_page_show(DAT_0005c050);
    DAT_0005a6be = 0;
    DAT_0005a6bc = 0;
    DAT_0005c050 ^= 1;
    sys_wait_ticks(9, 0);
    while (mouse_poll_buttons()) ;
    while (!mouse_poll_buttons()) ;
    while (mouse_poll_buttons()) ;
    gfx_page_show(DAT_0005c050);
    DAT_0005c050 ^= 1;
    gfx_page_show_back();
    ui_click_flush();
    if (DAT_0005bf2c) {
        snd_sfx_stop();
        DAT_0005bf2c = 0;
    }
    mem_free(buf);
}

#undef M000718e0_iO
/* ---- from build/var/mod/parts/p2c924.c */
/* party_random_able_member @ 0002c924: pick a random living, able party member */
#include "chars.h"
int rand(void);
#define M000718f0_hO (*(unsigned short *)((char *)&B000718f0_hO)) /* STANDIN: the first bytes of the object */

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
/* MATCH (round 47): the record pointer is `p = &B000718e0_iO[i]` at the loop top of an index loop (recipes 127 / 144), struct PC from include/records.h. The stepped pointer in the for clauses put `mov eax, OFFSET` ahead of the hoisted load of n; as a strength-reduction temp its initialiser follows it, as in the original. Earlier notes (rounds 40-41: `for (...; i < 4 && r == -1; ...)`, q = p for the cases) still hold. */
/* party_find_by_condition @ 0002ca2c: first able party member that meets condition n (alignment, high/low ability, race, gender, class), -1 if none */
#include "records.h"
#define M000718e0_iO ((struct PC *)&B000718e0_iO)

int party_find_by_condition(int n)
{
    int r, i; struct PC *p, *q;
    r = -1;
    for (i = 0; i < 4 && r == -1; i++) {
        p = &M000718e0_iO[i];
        q = p;
        if (p->fl & 0xf240) continue;
        switch (n) {
        case 34: if (q->fl & 0x80) r = i; break;
        case 0: if (q->align == 0) r = i; break;
        case 1: if (q->align == 2) r = i; break;
        case 2: if (q->align == 4) r = i; break;
        case 3: if (q->align == 1) r = i; break;
        case 4: if (q->align == 3) r = i; break;
        case 5: if (q->align == 5) r = i; break;
        case 6: if (q->ab[10] > 16) r = i; break;
        case 7: if (q->ab[10] < 10) r = i; break;
        case 8: if (q->ab[0] > 16) r = i; break;
        case 9: if (q->ab[0] < 10) r = i; break;
        case 10: if (q->ab[6] > 16) r = i; break;
        case 11: if (q->ab[6] < 10) r = i; break;
        case 12: if (q->ab[2] > 16) r = i; break;
        case 13: if (q->ab[2] < 10) r = i; break;
        case 14: if (q->ab[4] > 16) r = i; break;
        case 15: if (q->ab[4] < 10) r = i; break;
        case 16: if (q->ab[8] > 16) r = i; break;
        case 17: if (q->ab[8] < 10) r = i; break;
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
 
extern int B00072200_ew[8];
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
    if (f != -1) B00072200_ew[f / 32] |= 1 << f % 32;
}

/* ---- from build/var/mod/parts/p2ce68.c */
extern void hud_party_say(int i, int s); /* module prototype */
extern int party_find_by_condition(int n); /* module prototype */
extern void story_party_remark(int f, int t1, int s1, int t2, int s2, int t3, int s3, int t4, int s4); /* module prototype */
extern int B00072200_ew[8];
extern unsigned DAT_0005bf44;
extern void party_elf_vision(void);
extern int party_has_item(int), party_find_npc(char *);




#define FLAG(n) ((B00072200_ew[(n) / 32] & 1 << (n) % 32) >> (n) % 32)
#define SETF(n) (B00072200_ew[(n) / 32] |= 1 << (n) % 32)
#define RND(n) ((unsigned)(rand() * (n)) >> 15)
void story_event_dispatch(void)
{
    int f;
    int r; /* STANDIN: named test results (allocation order) */
    switch (DAT_0005bf44) {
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
            if (DAT_0005bf44 != 0x12) story_party_remark(-1, 33, 38, -1, -1, -1, -1, -1, -1);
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
    DAT_0005bf44 = 0;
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
#define B000719eb_cp (*(unsigned *)((char *)&B000718e0_iO + 267)) /* STANDIN: view, B000718e0_iO + 0x10b */
#define B00071a7e_dD (*(unsigned *)((char *)&B000718e0_iO + 414)) /* STANDIN: view, B000718e0_iO + 0x19e */
  extern unsigned char DAT_0005cf5a[];
void party_expire_hand_timers(void)
{
    unsigned t = clock_game_ticks();
    int k, j;
    for (k = 0; k < 4; k++) {
        if (!(*(unsigned short *)((char *)&M000718f0_hO + k * 0x248) & 0x8000)) {
            for (j = 0; j < 2; j++) {
                if (*(unsigned *)((char *)&B000719eb_cp + (k * 0x248 + j * 4)) != 0 && *(unsigned *)((char *)&B000719eb_cp + (k * 0x248 + j * 4)) <= t) { DAT_0005cf5a[k] = 1; *(unsigned *)((char *)&B000719eb_cp + (k * 0x248 + j * 4)) = 0; }
            }
            for (j = 0; j < 3; j++) {
                if (*(unsigned *)((char *)&B00071a7e_dD + (k * 0x248 + j * 4)) != 0 && *(unsigned *)((char *)&B00071a7e_dD + (k * 0x248 + j * 4)) <= t) { DAT_0005cf5a[k] = 1; *(unsigned *)((char *)&B00071a7e_dD + (k * 0x248 + j * 4)) = 0; }
            }
        }
    }
}

/* ---- from build/var/mod/parts/p2e534.c */
/* hud_expire_spell_panels @ 0002e534 */
extern unsigned clock_game_ticks(void);
extern unsigned DAT_0005d8b8, DAT_0005d8bc; extern unsigned char DAT_0005d681, DAT_0005d682;
void hud_expire_spell_panels(void)
{
    unsigned t = clock_game_ticks();
    if (DAT_0005d8b8 && t >= DAT_0005d8b8) { DAT_0005d8b8 = 0; if (DAT_0005d681) DAT_0005d681 = 2; }
    if (DAT_0005d8bc && t >= DAT_0005d8bc) { DAT_0005d8bc = 0; if (DAT_0005d682) DAT_0005d682 = 2; }
}

/* ---- from build/var/mod/parts/p2e594.c */
/* party_poison_disease_tick @ 0002e594: poison and disease tick for the living party members: damage them and post "<name> FEELS THE EFFECT OF POISON/DISEASE." (poison only every fourth tick for members with slow poison) */
#include <string.h>
#define DAT_0005759c ((char *)DAT_0005759c)
#define M000718e0_iO ((struct CHR *)&B000718e0_iO)
#define pf_ticks ((int (*)(void))pf_ticks)
struct CHR { char name[0x10]; unsigned short st; char p12[0x122]; unsigned char slow : 1, b1 : 7; char rest[0x113]; };
 extern char B00064580_eK[2048], *DAT_0005bed8, *DAT_0005bedc; extern int DAT_0005cf54; extern unsigned char DAT_0005cf59;
extern void combat_damage_member(int, int); 
void party_poison_disease_tick(int t)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (M000718e0_iO[i].st & 0xc000) continue;
        if (M000718e0_iO[i].st & 0x800) {
            if (M000718e0_iO[i].slow && t % 4) return;
            combat_damage_member(i, 1);
            strcpy(DAT_0005759c, M000718e0_iO[i].name);
            strcat(DAT_0005759c, DAT_0005bed8);
            DAT_0005cf54 = pf_ticks() + 0x5a;
            strcpy(B00064580_eK, DAT_0005759c);
            DAT_0005cf59 = 1;
        }
        if (M000718e0_iO[i].st & 0x400) {
            combat_damage_member(i, 3);
            strcpy(DAT_0005759c, M000718e0_iO[i].name);
            strcat(DAT_0005759c, DAT_0005bedc);
            DAT_0005cf54 = pf_ticks() + 0x5a;
            strcpy(B00064580_eK, DAT_0005759c);
            DAT_0005cf59 = 1;
        }
    }
}

#undef DAT_0005759c
#undef M000718e0_iO
#undef pf_ticks
/* ---- from build/var/mod/parts/p2e74c.c */
/* clock_set @ 0002e74c: set the game clock and its last-update mark */
extern int DAT_0005a7e4, DAT_0005bf50;
void clock_set(int t) { DAT_0005a7e4 = t; DAT_0005bf50 = t; }

/* ---- from build/var/mod/parts/p2e75c.c */
extern void party_poison_disease_tick(int t); /* module prototype */
/* clock_advance_time @ 0002e75c: advance the game clock: every 0x438 ticks an hour passes (healing, hunger), every 0x21c ticks the torch flickers */
struct ST { unsigned char f : 8; };
extern void sky_hourly_update(void); extern int party_wears_ring(int, int);
#define B000719a1_bm (*(struct ST *)((char *)&B000718e0_iO + 193)) /* STANDIN: view, B000718e0_iO + 0xc1 */
#define B000718fc_i0 (*(short *)((char *)&B000718e0_iO + 28)) /* STANDIN: view, B000718e0_iO + 0x1c */
#define B000718fe_ar (*(short *)((char *)&B000718e0_iO + 30)) /* STANDIN: view, B000718e0_iO + 0x1e */
#define B000718f4_h3 (*(unsigned char *)((char *)&B000718e0_iO + 20)) /* STANDIN: view, B000718e0_iO + 0x14 */
extern int DAT_0005bf58, DAT_0005bf50, DAT_0005bf54, DAT_0005a7e4; extern unsigned DAT_0005cf4c;   extern unsigned char DAT_0005cf5a[];  
#define CH16(o) (*(unsigned short *)((char *)&M000718f0_hO + (o)))
#define HP(o) (*(short *)((char *)&B000718fc_i0 + (o)))
#define MAXHP(o) (*(short *)((char *)&B000718fe_ar + (o)))
void clock_advance_time(void)
{
    int d, k, off;
    if (DAT_0005bf58 == -1) {
        DAT_0005bf58 = 0;
        DAT_0005bf50 = DAT_0005a7e4;
        DAT_0005bf54 = DAT_0005a7e4;
    }
    if (DAT_0005a7e4 - DAT_0005bf50 >= 0x438) {
        d = DAT_0005a7e4 - DAT_0005bf50;
        DAT_0005bf50 = DAT_0005a7e4;
        while (d >= 0x438) {
            DAT_0005cf4c += 0x10000;
            sky_hourly_update();
            d -= 0x438;
            if ((DAT_0005cf4c & 0xffff0000) == 0) {
                for (k = 0, off = 0; k < 4; k++, off += 0x248) {
                    if (CH16(off) < 0x4000) {
                        if (*((signed char *)&B000718f5_h2 + off) == 1) ((struct ST *)((char *)&B000719a1_bm + off))->f = 0x11;
                        if (HP(off) < MAXHP(off)) {
                            DAT_0005cf5a[k] = 1;
                            HP(off)++;
                        }
                    }
                }
            }
            for (k = 0, off = 0; k < 4; k++, off += 0x248) {
                if ((CH16(off) < 0x4000 || *((unsigned char *)&B000718f4_h3 + off) != 5) && party_wears_ring(k, 0x47) && HP(off) < MAXHP(off)) {
                    DAT_0005cf5a[k] = 1;
                    HP(off)++;
                }
            }
        }
    }
    if (DAT_0005a7e4 - DAT_0005bf54 > 0x21c) {
        DAT_0005bf54 = DAT_0005a7e4;
        party_poison_disease_tick(DAT_0005bf58);
        DAT_0005bf58 = (DAT_0005bf58 + 1) % 4;
    }
}

#undef CH16
#undef HP
#undef MAXHP
/* ---- from build/var/mod/parts/p2e8c8.c */
/* level_find_cell_object @ 0002e8c8: find the object entry of map cell (x, y) in the two per-column lists */
#include "world.h"
 extern unsigned char *DAT_0005cb3c[], *DAT_0005cd3c[];
unsigned char *level_find_cell_object(int x, int y)
{
    unsigned char *e, *q;
    if (x >= B00075618_b1.w || y >= B00075618_b1.h) return 0;
    e = DAT_0005cb3c[x];
    if (e) {
        while (1) {
            if (*e == 0 && !(*(int *)(e + 1) & 0x10)) break;
            if (e[4] == y) return e;
            e += 10;
        }
    }
    q = DAT_0005cd3c[x];
    if (q) {
        for (e = q; *e; e += 10) if (e[4] == y) return e;
    }
    return 0;
}

/* ---- from build/var/mod/parts/p2e930.c */
/* level_door_open_state @ 0002e930: wall-decoration word of cell pos (0x8000 = none; 0 outside the map): early returns, the column list in q, the cursor p a copy of it */
#include "world.h"
 extern unsigned char *DAT_0005cd3c[];
unsigned short level_door_open_state(int pos)
{
    int w = B00075618_b1.w;
    int y = pos / w, x = pos % w;
    unsigned char *p, *q;
    if (x >= w) return 0;
    if (y >= B00075618_b1.h) return 0;
    q = DAT_0005cd3c[x];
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
 extern unsigned char *DAT_0005cb3c[];
unsigned short level_cell_object_facing(int pos)
{
    int w = B00075618_b1.w;
    int y = pos / w, x = pos % w;
    unsigned char *p;
    if (x < w && y < B00075618_b1.h && (p = DAT_0005cb3c[x]) != 0) {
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
extern int DAT_0005bf48, DAT_0005bf4c, DAT_0005bf5c[12], DAT_0005bf8c[12], DAT_0005c034; extern int B000758dc_cl;
void hud_draw_view_frame(void)
{
    int k;
    gfx_draw_image(0, 0, 0x20, DAT_0005bf48);
    gfx_draw_image(0, 0x104, 0x20, DAT_0005bf4c);
    for (k = 0; k < 12; k++)
        gfx_draw_image(k, DAT_0005bf5c[k], DAT_0005bf8c[k], res_get(B000758dc_cl + 3 + DAT_0005c034 * 3, 0));
}

/* ---- from build/var/mod/parts/p2ea78.c */
/* gfx_present_page @ 0002ea78 */
extern void gfx_page_show(int); extern int DAT_0005c050;
void gfx_present_page(void) { gfx_page_show(DAT_0005c050); DAT_0005c050 ^= 1; }

/* ---- from build/var/mod/parts/p2ea90.c */
/* hud_draw_hand_button @ 0002ea90: draw the hand button h of party member i (item picture or the bare-hand glyph) in palette state st (-1: derive it) */
#include "world.h"
#define M000718e0_iO ((char *)&B000718e0_iO)
#define clock_game_ticks ((int (*)(void))clock_game_ticks)
#define res_get ((unsigned char *(*)(int, int))res_get)
extern void pf_video_fill_rect(int, int, int, int, int), gfx_mirror_sprite(int, unsigned char *), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), gfx_draw_frame(int, int, int, int, unsigned char), gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int);
extern int member_hand_usable(int, int);  extern char *str_int_to_dec(int);
 extern short DAT_00056dae; extern int B000758dc_cl, DAT_0005cf60[]; extern unsigned char DAT_0005cf70[], DAT_0005cf68;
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
    if (DAT_00056dae && *(short *)CH(i, 0x5c + h * 2) != -1) {
        if (((char *)B000755d8_aw)[*(short *)CH(i, 0x5c + h * 2) * 0x41 + 0x37]) st = 5;
        if (*(short *)(((char *)B000755d8_aw) + *(short *)CH(i, 0x5c + h * 2) * 0x41 + 0x32)) st = 5;
    }
    if (!member_hand_usable(i, h)) st = 0;
    it = *(short *)CH(i, 0x5c + h * 2);
    if (it != -1) {
        if (h == 0 && (unsigned)it >= 0x7e && (unsigned)it < 0x86) gfx_mirror_sprite(h, res_get(*(short *)(((char *)B000755d8_aw) + it * 0x41 + 0x2d), 1));
        off = it * 0x41;
        gfx_draw_res_remap(0, 0x114, y, *(short *)(((char *)B000755d8_aw) + off + 0x2d), 1, DAT_0005cf70 + st * 0x100);
        if (h == 0 && (unsigned)it >= 0x7e && (unsigned)it < 0x86) gfx_mirror_sprite(h, res_get(*(short *)(((char *)B000755d8_aw) + off + 0x2d), 1));
    } else {
        off = (DAT_0005cf60[*(unsigned char *)CH(i, 0x13)] & 1 << *(signed char *)CH(i, 0x12)) != 0;
        if (h == 1) gfx_mirror_sprite(off, res_get(B000758dc_cl + 0x2d, 0));
        gfx_draw_res_remap(off, 0x114, y, B000758dc_cl + 0x2d, 0, DAT_0005cf70 + st * 0x100);
        if (h == 1) gfx_mirror_sprite(off, res_get(B000758dc_cl + 0x2d, 0));
    }
    if (DAT_0005cf68 / 2 == i && DAT_0005cf68 % 2 == h) gfx_draw_frame(0x114, y, 0x20, 0x10, 0x43);
    if (*(int *)CH(i, 0x19e + h * 4)) {
        if (clock_game_ticks() > *(int *)CH(i, 0x19e + h * 4)) *(int *)CH(i, 0x19e + h * 4) = 0;
        else {
            gfx_draw_res(0, 0x114, y, B000758dc_cl + 0x5c, 0);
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
extern struct REPL DAT_0005bfbc[10];
void level_animate_wall_textures(void)
{
    int i, j, done0, done2, t;
    for (i = 0; i < 63; i++) {
        done0 = done2 = 0;
        for (j = 0; j < 10; j++) {
            if (B00075618_b1.t0[i] == DAT_0005bfbc[j].from && !done0) {
                B00075618_b1.t0[i] = DAT_0005bfbc[j].to;
                done0 = 1;
            }
            if (B00075618_b1.t2[i] == DAT_0005bfbc[j].from && !done2) {
                B00075618_b1.t2[i] = DAT_0005bfbc[j].to;
                done2 = 1;
            }
        }
        if (B00075618_b1.t0[i] >= 0x242 && B00075618_b1.t0[i] <= 0x244) {
            t = B00075618_b1.t0[i] + 1;
            if (t > 0x244) t = 0x242;
            B00075618_b1.t0[i] = t;
            B00075618_b1.t1[i] = t + 6;
        }
        if (B00075618_b1.t2[i] >= 0x242 && B00075618_b1.t2[i] <= 0x244) {
            t = B00075618_b1.t2[i] + 1;
            if (t > 0x244) t = 0x242;
            B00075618_b1.t2[i] = t;
            B00075618_b1.t3[i] = t + 6;
        }
        if (B00075618_b1.t0[i] >= 0x245 && B00075618_b1.t0[i] <= 0x247) {
            t = B00075618_b1.t0[i] + 1;
            if (t > 0x247) t = 0x245;
            B00075618_b1.t0[i] = t;
            B00075618_b1.t1[i] = t + 6;
        }
        if (B00075618_b1.t2[i] >= 0x245 && B00075618_b1.t2[i] <= 0x247) {
            t = B00075618_b1.t2[i] + 1;
            if (t > 0x247) t = 0x245;
            B00075618_b1.t2[i] = t;
            B00075618_b1.t3[i] = t + 6;
        }
    }
}

/* ---- from build/var/mod/parts/p2ef7c.c */
/* snd_start_area_music @ 0002ef7c: start the music of the current area (night variants between 21:00 and 4:00) */
int rand(void);
extern void snd_sfx_queue(int, int, int, int);
extern unsigned DAT_0005cf4c; extern unsigned DAT_0005c6c8;
void snd_start_area_music(void)
{
    int h, night, m;
    h = DAT_0005cf4c >> 16;
    if (h >= 21 || h <= 4) night = 1; else night = 0;
    m = -1;
    switch (DAT_0005c6c8) {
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
extern int DAT_0005c050, DAT_0005fdbc, DAT_0005c044, DAT_0005c048, DAT_0005bff0, DAT_0005c658, B00072220_gw, B00065618_e1[256], DAT_0005ff50, DAT_0005f920, B000758f8_h3, DAT_0005ff4c, DAT_0005ff44, DAT_0005ff48;
  extern unsigned short B000755d4_ak, B000755d0_ao; extern unsigned char DAT_0005c026, DAT_0005c027, DAT_0005c028, DAT_0005bfe4[];  extern void *DAT_0005c040;
void view_render_frame(void)
{
    int c, b;
    gfx_set_draw_page(DAT_0005c050);
    DAT_0005fdbc = (DAT_0005c050 << 15) + 0xa0000;
    level_animate_wall_textures();
    view_cast();
    DAT_0005c044 = B000755d4_ak / 256;
    DAT_0005c048 = B000755d0_ao / 256;
    if ((DAT_0005c026 || DAT_0005c027) && DAT_0005bff0 != DAT_0005c658) {
        DAT_0005bff0 = DAT_0005c658;
        view_build_plane_table();
    }
    if (B00072220_gw != 0x800) {
        b = B00065618_e1[B00072220_gw / 8];
        DAT_0005ff50 = 0x80 - b / 2 + b / 8;
    } else {
        DAT_0005ff50 = 0x80;
        b = 0;
    }
    c = B00075618_b1.solo;
    if (c != 0xff) {
        if (B00075618_b1.b0 == 0x2c) pf_video_fill_rect(4, 0x20, 0x80, 0x100, DAT_0005bfe4[DAT_0005f920]);
        else if (DAT_0005c028) view_draw_sky(c);
        else view_fill_ceiling(B00075618_b1.b0);
    } else if (DAT_0005c027) {
        if (DAT_0005ff50 > 0) {
            DAT_0005c040 = res_get(B00075618_b1.s5 + B000758f8_h3, 4);
            DAT_0005ff4c = 1;
            DAT_0005ff44 = 0x50;
            DAT_0005ff48 = 0x148;
            view_draw_textured_plane();
        }
    } else {
        view_fill_ceiling(B00075618_b1.b0);
    }
    if (DAT_0005c026) {
        DAT_0005ff50 = 0x100 - (b + DAT_0005ff50);
        if (DAT_0005ff50 > 0) {
            DAT_0005c040 = res_get(B00075618_b1.s7 + B000758f8_h3, 4);
            DAT_0005ff4c = -1;
            DAT_0005ff44 = -0x50;
            DAT_0005ff48 = 0x50f8;
            view_draw_textured_plane();
        }
    } else {
        view_fill_floor(B00075618_b1.b1);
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
#define DAT_0005d681 ((unsigned char *)&DAT_0005d681)
#define M000718e0_iO ((unsigned char *)&B000718e0_iO)
#define res_get ((int *(*)(int, int))res_get)
/* hud_draw_party_panels @ 0002f494: redraw the dirty party portraits: dead marker or face, health bar, status overlays and hands, then flip each slot */
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), gfx_draw_picture_part(int, int, int, int, int *), gfx_draw_res(int, int, int, int, int), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), pf_video_fill_rect(int, int, int, int, int), gfx_draw_frame(int, int, int, int, unsigned char), text_draw_centred(int, int, int, char *, int), hud_draw_caster_icon(int, int), gfx_page_copy_region(int, int, int, int, int), spellpanel_draw(int, int);

extern int party_effective_hp(int);
extern char *str_int_to_dec(int);
extern int DAT_0005c050; extern unsigned char DAT_0005cf5a[], DAT_0005d682, DAT_0005cf70[];
extern int B000758dc_cl, DAT_0005c034, B000758e4_h7, DAT_0005d8a8[];

#define RW(o) (*(unsigned short *)(M000718e0_iO + (o) + k * 0x248))
#define RS(o) (*(short *)(M000718e0_iO + (o) + k * 0x248))
#define RI(o) (*(int *)(M000718e0_iO + (o) + k * 0x248))
#define RB(o) (M000718e0_iO[(o) + k * 0x248])
void hud_draw_party_panels(int flip)
{
    int k, y, vis, p, r, face, pct, yy, x;
    gfx_set_draw_page(DAT_0005c050);
    for (k = 0; k < 4; k++) {
        if (!DAT_0005cf5a[k]) continue;
        y = k % 2 * 0x35;
        DAT_0005cf5a[k] = 0;
        y += k / 2 * 0xd3;
        vis = 1;
        if (k < 2 && DAT_0005d681[0]) vis = 0;
        if (k >= 2 && DAT_0005d682) vis = 0;
        if (RW(0x10) & 0x8000) {
            p = B000758dc_cl + 0x10 + DAT_0005c034;
            if (vis) gfx_draw_resource_picture(0x113, y + 2, p, 0);
            else gfx_draw_picture_part(0x113, y + 2, 0, 0x23, res_get(p, vis));
        } else {
            if (vis) {
                r = party_status_icon(k);
                face = (signed char)RB(0x12) + (RB(0x13) * 0x17 + B000758e4_h7);
                if (RW(0x10) & 0x100) face += 0x2e;
                gfx_draw_res(0, 0x136, y + 1, B000758dc_cl + 0x24 + DAT_0005c034, 0);
                gfx_draw_res_remap(0, 0x138, y + 4, face, 1, DAT_0005cf70 + r * 0x100);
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
                    gfx_draw_res(0, 0x138, y + 4, B000758dc_cl + 0x5b, 0);
                    text_draw_centred(0x15c, y + 4, 0x30, str_int_to_dec(RI(0x1b2)), 0);
                }
            }
            if (DAT_0005d681[k / 2] && DAT_0005d8a8[k / 2] == k) hud_draw_caster_icon(k, 4);
            else hud_draw_caster_icon(k, party_status_icon(k));
            hud_draw_hand_button(k, 0, -1);
            hud_draw_hand_button(k, 1, -1);
        }
        if (flip) gfx_page_copy_region(DAT_0005c050, 0x113, y, 0x7d, 0x35);
    }
    if (DAT_0005d681[0] == 2) spellpanel_draw(0, flip);
    if (DAT_0005d682 == 2) spellpanel_draw(1, flip);
}

#undef DAT_0005d681
#undef M000718e0_iO
#undef res_get
#undef RW
#undef RS
#undef RI
#undef RB
/* ---- from build/var/mod/parts/p2f7b0.c */
/* move_clamp_axis @ 0002f7b0: clamp the value of axis i to plus or minus its limit */
extern short DAT_0005c000[], B00064570_dX;
void move_clamp_axis(int i)
{
    if (DAT_0005c000[i] > (&B00064570_dX)[i]) DAT_0005c000[i] = (&B00064570_dX)[i];
    else if (DAT_0005c000[i] < -(&B00064570_dX)[i]) DAT_0005c000[i] = -(&B00064570_dX)[i];
}

/* ---- from build/var/mod/parts/p2f7f8.c */
/* move_set_limit @ 0002f7f8: store into a short table */
extern short B00064570_dX;
void move_set_limit(int i, int v) { (&B00064570_dX)[i] = v; }

/* ---- from build/var/mod/parts/p2f80c.c */
#define DAT_0005c000 ((char *)DAT_0005c000)
/* move_clear_velocity @ 0002f80c: clear the 12-byte block at DAT_0005c000 */
void *memset(void *, int, unsigned); 
void move_clear_velocity(void) { memset(DAT_0005c000, 0, 0xc); }

#undef DAT_0005c000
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
extern int DAT_0005c050, B000758dc_cl, DAT_0005c034, DAT_0005bf48, DAT_0005bf4c, B0007222c_cz, DAT_0005d8e4, DAT_0005d8e0, DAT_0005bf30, B000758ec_bl;
extern unsigned char DAT_0005cf58, DAT_0005cf5a[], DAT_0005cf5b, DAT_0005cf5c, DAT_0005cf5d, DAT_0005d681, DAT_0005d682, DAT_0005c054[], DAT_00058602, DAT_0005d680;
extern short DAT_00058600;
extern short B00064570_dX, B00064572_eN, B00064574_eL, B00064576_dR, B00064578_eP, B0006457a_ay;
/* Q1/Q2 were static helpers that the compiler expanded in line; 10.0a emits every referenced static out of line, so they are macros */
#define Q1(a, p) gfx_draw_resource_picture((a), 0, (p) + DAT_0005c034 * 3, 0) /* STANDIN: p ahead of the product: p is evaluated first and spilled to the one stack slot, as the expanded parameter was */
#define Q2(p) res_release((p) + DAT_0005c034 * 3, 0) /* STANDIN: p ahead of the product (as Q1) */
void move_reset_limits(void)
{
    B00064570_dX = 0xa0; B00064572_eN = 0x50; B00064574_eL = 0xa0;
    B00064576_dR = 0xa0; B00064578_eP = 0x50; B0006457a_ay = 0x50;
}

extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), res_release(int, int), res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char), ui_click_flush(void), sys_poll_quit(void), kbd_restore_last_key(void);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int DAT_0005c050, B000758dc_cl, DAT_0005c034, DAT_0005bf48, DAT_0005bf4c, B0007222c_cz, DAT_0005d8e4, DAT_0005d8e0, DAT_0005bf30, B000758ec_bl;
extern unsigned char DAT_0005cf58, DAT_0005cf5a[], DAT_0005cf5b, DAT_0005cf5c, DAT_0005cf5d, DAT_0005d681, DAT_0005d682, DAT_0005c054[], DAT_00058602, DAT_0005d680;
extern short DAT_00058600;
extern short B00064570_dX, B00064572_eN, B00064574_eL, B00064576_dR, B00064578_eP, B0006457a_ay;

 extern void script_run_trigger(int);
extern int DAT_0005c018, DAT_0005c01c;
void view_redraw_screen(void);
void script_run_timed_triggers(void)
{
    if (clock_game_ticks() > DAT_0005c01c + 0xb4) {
        switch (DAT_0005c018) {
        case 4:
            script_run_trigger(0x2d);
            DAT_0005c018 = -1;
        case 3:
            script_run_trigger(0x2e);
        case 2:
            script_run_trigger(0x2f);
        case 1:
            script_run_trigger(0x30);
        case 0:
            script_run_trigger(0x31);
        }
        DAT_0005c018++;
        DAT_0005c01c = clock_game_ticks();
    }
}

extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), res_release(int, int), res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char), ui_click_flush(void), sys_poll_quit(void), kbd_restore_last_key(void);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int DAT_0005c050, B000758dc_cl, DAT_0005c034, DAT_0005bf48, DAT_0005bf4c, B0007222c_cz, DAT_0005d8e4, DAT_0005d8e0, DAT_0005bf30, B000758ec_bl;
extern unsigned char DAT_0005cf58, DAT_0005cf5a[], DAT_0005cf5b, DAT_0005cf5c, DAT_0005cf5d, DAT_0005d681, DAT_0005d682, DAT_0005c054[], DAT_00058602, DAT_0005d680;
extern short DAT_00058600;
extern short B00064570_dX, B00064572_eN, B00064574_eL, B00064576_dR, B00064578_eP, B0006457a_ay;

void view_set_palette_set(int m)
{
    DAT_0005cf58 = 1;
    if (DAT_0005c034 == m) return;
    DAT_0005c034 = m;
    view_redraw_screen();
}

extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), res_release(int, int), res_sprite_free(int);
extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), gfx_page_show_with_item(int, short, unsigned char), ui_click_flush(void), sys_poll_quit(void), kbd_restore_last_key(void);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int DAT_0005c050, B000758dc_cl, DAT_0005c034, DAT_0005bf48, DAT_0005bf4c, B0007222c_cz, DAT_0005d8e4, DAT_0005d8e0, DAT_0005bf30, B000758ec_bl;
extern unsigned char DAT_0005cf58, DAT_0005cf5a[], DAT_0005cf5b, DAT_0005cf5c, DAT_0005cf5d, DAT_0005d681, DAT_0005d682, DAT_0005c054[], DAT_00058602, DAT_0005d680;
extern short DAT_00058600;
extern short B00064570_dX, B00064572_eN, B00064574_eL, B00064576_dR, B00064578_eP, B0006457a_ay;

void view_redraw_screen(void)
{
    gfx_set_draw_page(DAT_0005c050);
    Q1(0, B000758dc_cl + 1);
    Q1(0xc8, B000758dc_cl + 2);
    Q2(B000758dc_cl + 1);
    Q2(B000758dc_cl + 2);
    if (DAT_0005cf58) {
        if (DAT_0005bf48) {
            res_sprite_free(DAT_0005bf48);
            res_sprite_free(DAT_0005bf4c);
            res_sprite_free(B0007222c_cz);
        }
        DAT_0005bf48 = gfx_grab_sprite(0, 0x20, 4, 0x100, 0xff);
        DAT_0005bf4c = gfx_grab_sprite(0x104, 0x20, 4, 0x100, 0xff);
        B0007222c_cz = gfx_grab_sprite(0x106, 0x20, 0xb, 0x100, 0xff);
    }
    DAT_0005cf5a[0] = 1;
    DAT_0005cf5b = 1;
    DAT_0005cf5c = 1;
    DAT_0005cf5d = 1;
    if (DAT_0005d681) DAT_0005d681 = 2;
    if (DAT_0005d682) DAT_0005d682 = 2;
    hud_draw_party_panels(0);
    DAT_0005d8e4 = -1;
    DAT_0005d8e0 = -1;
    view_render_frame();
    snd_update_ambient();
    if (DAT_0005cf58) {
        pal_load(DAT_0005c054, 0, DAT_0005c034, "COLORS", 0x100);
        gfx_set_palette(DAT_0005c054);
    }
    if (DAT_0005bf30 == 1) {
        gfx_draw_resource_picture(4, 0x20, B000758dc_cl + 0x7b, 0);
        hud_draw_view_frame();
    }
    if (DAT_0005bf30 == 2) {
        gfx_draw_resource_picture(4, 0x20, B000758ec_bl + 0x14, 9);
        hud_draw_view_frame();
    }
    gfx_page_show_with_item(DAT_0005c050, DAT_00058600, DAT_00058602);
    DAT_0005c050 ^= 1;
    ui_click_flush();
    DAT_0005d680 = 0;
    sys_poll_quit();
    kbd_restore_last_key();
    DAT_0005cf58 = 0;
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
extern unsigned char DAT_0005bf38, DAT_0005cf59; extern int DAT_0005cf54; extern char B00064580_eK[2048], *PTR_s_Game_is_paused_0005bee0; extern short B0006457c_bO;
void game_pause(void)
{
    char *s;
    DAT_0005bf38 = 0;
    clock_state_push(0);
    s = PTR_s_Game_is_paused_0005bee0;
    DAT_0005cf54 = pf_ticks() + 0x5a;
    strcpy(B00064580_eK, s);
    DAT_0005cf59 = 1;
    hud_msg_draw();
    while (pf_key_peek() == 0x50) ;
    while (pf_key_peek() != 0x50) ;
    pf_key_get();
    DAT_0005cf54 = pf_ticks() - 1;
    hud_msg_expire();
    clock_state_pop();
    DAT_0005bf38 = 1;
    B0006457c_bO = 0;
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
#define DAT_0005759c ((char *)DAT_0005759c)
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



extern short B000758fc_kL, B000758fe_j6, B00064570_dX, B00064572_eN, B00064574_eL, B00064576_dR, B00064578_eP, B0006457a_ay, B0006457c_bO, DAT_0005a6c2;
extern short DAT_0005c000[], DAT_0005bff4[], DAT_0005c00c[];
extern int DAT_0005c6e8, DAT_0005c6ec, DAT_0005c6f0, DAT_0005cf54, DAT_0005c050, DAT_0005cf6c, DAT_0005c658; extern unsigned DAT_0005bf44;
extern unsigned DAT_0005cf4c; extern char *PTR_DAT_0005bee4; extern char B00064580_eK[2048];
extern unsigned char DAT_0005cf59, DAT_0005c02f, DAT_0005cf4a;
void game_main_loop(void)
{
    int i;

    B000758fc_kL = -1;
    mouse_poll_move_input();
    B00064570_dX = 0xa0;
    B00064572_eN = 0x50;
    B00064574_eL = 0xa0;
    B00064576_dR = 0xa0;
    B00064578_eP = 0x50;
    B0006457a_ay = 0x50;
    B0006457c_bO = 0;
    pf_ticks();
    for (;;) {
        DAT_0005c6e8 = 0;
        DAT_0005c6ec = 0;
        DAT_0005c6f0 = 0;
        mouse_poll_move_input();
        switch ((unsigned short)pf_key_peek()) {
        case 0x53:
            save_quick_save();
            break;
        case 0x149:
            if (pf_key_is_down(0x48)) { B000758fc_kL = 4; B000758fe_j6 = 1; }
            else if (pf_key_is_down(0x50)) { B000758fc_kL = 5; B000758fe_j6 = 1; }
            else { B000758fc_kL = 1; B000758fe_j6 = 1; }
            break;
        case 0x147:
            if (pf_key_is_down(0x48)) { B000758fc_kL = 4; B000758fe_j6 = -1; }
            else if (pf_key_is_down(0x50)) { B000758fc_kL = 5; B000758fe_j6 = -1; }
            else { B000758fc_kL = 1; B000758fe_j6 = -1; }
            break;
        case 0x148:
            if (pf_key_is_down(0x47)) { B000758fc_kL = 4; B000758fe_j6 = -1; }
            else if (pf_key_is_down(0x49)) { B000758fc_kL = 4; B000758fe_j6 = 1; }
            else { B000758fc_kL = 0; B000758fe_j6 = -1; }
            break;
        case 0x150:
            if (pf_key_is_down(0x47)) { B000758fc_kL = 5; B000758fe_j6 = -1; }
            else if (pf_key_is_down(0x49)) { B000758fc_kL = 5; B000758fe_j6 = 1; }
            else { B000758fc_kL = 0; B000758fe_j6 = 1; }
            break;
        case 0x14d:
        case 0x151:
            B000758fc_kL = 2; B000758fe_j6 = 1;
            break;
        case 0x14b:
        case 0x14f:
            B000758fc_kL = 2; B000758fe_j6 = -1;
            break;
        case 0x14c:
            memset(DAT_0005c000, 0, 12);
            B000758fc_kL = -1;
            break;
        case 0x52:
            if (pf_shift_state(3)) save_quick_load();
            break;
        case 0x54:
            sprintf(DAT_0005759c, PTR_DAT_0005bee4, DAT_0005cf4c >> 16, ((DAT_0005cf4c >> 16) + 1) % 24);
            DAT_0005cf54 = pf_ticks() + 0x5a;
            strcpy(B00064580_eK, DAT_0005759c);
            DAT_0005cf59 = 1;
            hud_msg_draw();
            break;
        }
        if (B0006457c_bO) game_pause();
        i = 0;
        if (B000758fc_kL > -1) {
            if (B000758fc_kL == 4 && DAT_0005c000[4] == 0) DAT_0005c000[4] = abs(DAT_0005c000[0]) * B000758fe_j6;
            if (B000758fc_kL == 5 && DAT_0005c000[5] == 0) DAT_0005c000[5] = abs(DAT_0005c000[5]) * B000758fe_j6;
            DAT_0005c000[B000758fc_kL] += B000758fe_j6 * DAT_0005bff4[B000758fc_kL];
            move_clamp_axis(B000758fc_kL);
            if (B000758fc_kL == 4) {
                DAT_0005c000[0] = abs(DAT_0005c000[4]);
                DAT_0005c000[0] = -DAT_0005c000[0];
                DAT_0005c000[1] = DAT_0005c000[4];
                move_clamp_axis(0);
                i = 2;
                move_clamp_axis(1);
            }
            if (B000758fc_kL == 5) {
                DAT_0005c000[0] = abs(DAT_0005c000[5]);
                DAT_0005c000[1] = DAT_0005c000[5];
                move_clamp_axis(0);
                i = 2;
                move_clamp_axis(1);
            }
        }
        for (; i < 5; i++) {
            if (i != B000758fc_kL || B000758fe_j6 * DAT_0005c000[i] < 0) {
                if (DAT_0005c000[i] > 0) {
                    DAT_0005c000[i] -= DAT_0005c00c[i];
                    if (DAT_0005c000[i] < 0) DAT_0005c000[i] = 0;
                } else if (DAT_0005c000[i] < 0) {
                    DAT_0005c000[i] += DAT_0005c00c[i];
                    if (DAT_0005c000[i] > 0) DAT_0005c000[i] = 0;
                }
            }
        }
        if (DAT_0005c6e8 || DAT_0005c6ec || DAT_0005c6f0) {
            DAT_0005c6ec = (short)((unsigned)(DAT_0005c6ec * 10) >> 3);
            DAT_0005c6e8 = (short)((unsigned)(DAT_0005c6e8 * 20) >> 3);
        } else {
            DAT_0005c6f0 = DAT_0005c000[2];
            DAT_0005c6ec = (short)((unsigned)(DAT_0005c000[1] * 20) >> 3);
            DAT_0005c6e8 = (short)((unsigned)((DAT_0005c000[3] + DAT_0005c000[0]) * 20) >> 3);
        }
        B000758fc_kL = -1;
        sys_frame_mark();
        party_expire_hand_timers();
        party_expire_effects();
        hud_expire_spell_panels();
        party_motion_update();
        door_anim_step();
        view_render_frame();
        gfx_page_show(DAT_0005c050);
        DAT_0005c050 ^= 1;
        hud_draw_party_panels(1);
        snd_sfx_flush_queue();
        snd_update_ambient();
        sys_wait_ticks(2, 0);
        if (DAT_0005bf44) story_event_dispatch();
        if (DAT_0005a6c2) game_menu();
        ui_click_dispatch();
        hud_msg_draw();
        hud_msg_expire();
        clock_advance_time();
        if (DAT_0005cf6c) {
            if (DAT_0005c02f) DAT_0005c658 = (DAT_0005c658 + 0x5a) % 360;
            else DAT_0005c658 = (DAT_0005c658 + 0xf) % 360;
        }
        script_run_timed_triggers();
        if (DAT_0005cf4a || kbd_take_space()) {
            mouse_toggle_capture();
            DAT_0005cf4a = 0;
        }
    }
}

#undef DAT_0005759c
#undef sys_wait_ticks
/* ---- from build/var/mod/parts/p30294.c */
/* gfx_clear_both_pages @ 00030294 */
extern void pagestack_push(int); extern void gfx_set_draw_page(unsigned char); extern void pf_video_fill_rect(int, int, int, int, int); extern void pagestack_pop(void);
extern short DAT_0005ef3f;
void gfx_clear_both_pages(void)
{
    pagestack_push(0);
    gfx_set_draw_page(0);
    pf_video_fill_rect(0, 0, DAT_0005ef3f, 0x140, 0);
    gfx_set_draw_page(1);
    pf_video_fill_rect(0, 0, DAT_0005ef3f, 0x140, 0);
    pagestack_pop();
}

/* ---- from build/var/mod/parts/p302f0.c */
/* sys_check_disk_space @ 000302f0: check the free disk space at start-up and warn or exit */
struct DF { unsigned short total, avail, spc, bps; };
extern unsigned _dos_getdiskfree(unsigned, struct DF *); extern void exit(int), pf_dos_print(char *), pf_key_get(void);
extern char *PTR_0005bee8, *PTR_0005beec, *PTR_0005bef0, *PTR_0005bef4, *PTR_0005bef8, *PTR_0005befc, *PTR_0005bf00, *PTR_0005bf04, *PTR_0005bf08, *PTR_0005bf0c, *PTR_0005bf10, *PTR_0005bf14, *PTR_0005bf18, *PTR_0005bf1c, *PTR_0005bf20, *PTR_0005bf24, *PTR_0005bf28;
void sys_check_disk_space(void)
{
    struct DF d; unsigned free;
    if (_dos_getdiskfree(0, &d) == 0) {
        free = d.bps;
        free *= d.spc;
        free *= d.avail;
        if (free < 0x200000) {
            pf_dos_print(PTR_0005bee8);
            pf_dos_print(PTR_0005beec);
            pf_dos_print(PTR_0005bef0);
            exit(1);
        }
        if (free < 0x306000) {
            pf_dos_print(PTR_0005bef4);
            pf_dos_print(PTR_0005bef8);
            pf_dos_print(PTR_0005befc);
            pf_dos_print(PTR_0005bf00);
            pf_dos_print(PTR_0005bf04);
            pf_dos_print(PTR_0005bf08);
            pf_dos_print(PTR_0005bf0c);
            pf_key_get();
        }
    } else {
        pf_dos_print(PTR_0005bf10);
        pf_dos_print(PTR_0005bf14);
        pf_dos_print(PTR_0005bf18);
        pf_dos_print(PTR_0005bf1c);
        pf_dos_print(PTR_0005bf20);
        pf_dos_print(PTR_0005bf24);
        pf_dos_print(PTR_0005bf28);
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
extern char *DAT_0005f050; extern int B000758dc_cl;
extern unsigned char DAT_0005c054[], DAT_00059e39; extern int DAT_0005c034, DAT_0005c050, B00072224_hh, DAT_0005a7e8; extern unsigned DAT_0005cf4c;
void game_init(int arg)
{
    int r;
    sys_init("RES", 0xb);
    if (!DAT_0005f050[0x72]) sys_check_disk_space();
    ui_set_msgbox_style("Ravenloft", 1, 0x3c);
    gfx_set_mode(3);
    memset(DAT_0005c054, 0, 0x300);
    gfx_set_palette(DAT_0005c054);
    gfx_clear_both_pages();
    options_load();
    snd_music_set_volume(0x5a);
    r = pf_file_exists("CHARS", 0);
    B00072224_hh = pf_file_open_read("t");
    res_load_game_data();
    sintab_load();
    if (!r) front_intro_and_title();
    else {
        party_load_chars();
        gfx_clear_both_pages();
    }
    pal_load(DAT_0005c054, 0, DAT_0005c034, "COLORS", 0x100);
    gfx_set_palette(DAT_0005c054);
    sys_quit_enable();
    gfx_set_draw_page(DAT_0005c050);
    gfx_set_show_page(DAT_0005c050 ^ 1);
    res_load((char *)B000758dc_cl + 0x2c, 0);
    res_lock((char *)B000758dc_cl + 0x2c, 0);
    DAT_0005cf4c = 0xe0000;
    if (r) {
        mouse_init_cursor();
        DAT_00059e39 = DAT_0005c050 ^ 1;
        cursor_show();
        level_enter(arg);
    }
    DAT_0005a7e8 = 1;
}

#undef res_load
/* ---- from build/var/mod/parts/p305b4.c */
extern void game_main_loop(void); /* module prototype */
extern void game_init(int arg); /* module prototype */
/* game_exit @ 000305b4: shut down and exit; main @ 00030608 (round 61 blind rewrite: the party position cells are records { unsigned short f; short i; } - the two records take four zero-savings memory nodes out of the level / n / x / y tie). main ends in game_exit(-1), expanded in line, so both live in this file. */
char *getenv(const char *); int atoi(const char *); void exit(int);
extern void mouse_refresh_cursor(void); extern void mem_free(void *); extern void sintab_free(void); extern void sys_shutdown_devices(void); extern void gfx_set_mode(int);

extern void *DAT_0005c65c, *DAT_0005c660;
extern int B000755e0_bo, B000755e4_bk, B000755e8_ag, B000755ec_aH, B000755f0_co, B000755f4_ck, B000755f8_bg, B000755fc_ax;
extern int B00075600_b9, B00075604_mM, B00075608_c1, B0007560c_hn, B00075610_a9, B000748e4_h8, B000748e8_jD;
extern int B00072200_ew[8];
#include "world.h"
struct POS { unsigned short f; short i; };
/* STANDIN: the party cells 0x755d0 / 0x755d4 read as records through the level record (B00075618_b1 - 0x48 / - 0x44): the module declares them as unsigned short scalars (view_render_frame needs their -oa memory nodes), main needs no node for them */
#define PX (*(struct POS *)((char *)&B00075618_b1 - 0x48))
#define PY (*(struct POS *)((char *)&B00075618_b1 - 0x44))
extern int DAT_0005c658; extern unsigned DAT_0005bf44;
void game_exit(int code)
{
    mouse_refresh_cursor();
    mem_free(DAT_0005c65c);
    mem_free(DAT_0005c660);
    sintab_free();
    sys_shutdown_devices();
    if (code != 10 && code != 12) gfx_set_mode(0xff);
    exit(code);
}

extern void mouse_refresh_cursor(void); extern void mem_free(void *); extern void sintab_free(void); extern void sys_shutdown_devices(void); extern void gfx_set_mode(int);

extern void *DAT_0005c65c, *DAT_0005c660;
extern int B000755e0_bo, B000755e4_bk, B000755e8_ag, B000755ec_aH, B000755f0_co, B000755f4_ck, B000755f8_bg, B000755fc_ax;
extern int B00075600_b9, B00075604_mM, B00075608_c1, B0007560c_hn, B00075610_a9, B000748e4_h8, B000748e8_jD;
extern int B00072200_ew[8];
extern int DAT_0005c658; extern unsigned DAT_0005bf44;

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
    B000755e0_bo = 0;
    B0007560c_hn = 0;
    B000755f8_bg = 0;
    B000755fc_ax = 0;
    B000755f4_ck = 0;
    B000755ec_aH = 0;
    B000755e4_bk = 0;
    B00075600_b9 = 0;
    B00075608_c1 = 0;
    B000755e8_ag = 0;
    B000755f0_co = 0;
    B00075604_mM = 0;
    B00075610_a9 = 0;
    B000748e8_jD = 0;
    B000748e4_h8 = 0;
    B00072200_ew[0] = 0;
    B00072200_ew[1] = 0;
    B00072200_ew[2] = 0;
    B00072200_ew[3] = 0;
    PX.f = 0x8000;
    PY.f = 0x8000;
    PX.i = x;
    PY.i = y;
    DAT_0005c658 = n;
    game_init(level);
    DAT_0005bf44 = 0x270f;
    game_main_loop();
    game_exit(-1);
}

#undef PX
#undef PY

/* ---- module data _DATA 0005bed8-0005d670 (docs/data/dataown.CODE2.csv: inferred (ref; some shared)), generated by tools/data2c.py */
char *DAT_0005bed8 = " FEELS THE EFFECT OF POISON.";
char *DAT_0005bedc = " FEELS THE EFFECT OF DISEASE.";
char *PTR_s_Game_is_paused_0005bee0 = "Game is paused...Press 'P' to continue";
char *PTR_DAT_0005bee4 = "It is currently between %d:00 and %d:00 R.S.T.";
char *PTR_0005bee8 = "\x0a\x0dRavenloft requires at LEAST 512K disk space to run properly\x0a\x0d";
char *PTR_0005beec = "and approximately another 1.5M for save games.\x0a\x0d";
char *PTR_0005bef0 = "Please make sure that you have 2M free on your hard drive.\x0a\x0d";
char *PTR_0005bef4 = "\x0a\x0dYou have between 2 and 3 Meg. on your hard drive.  Ravenloft\x0a\x0d";
char *PTR_0005bef8 = "requires approximately 2M on your hard drive to run properly\x0a\x0d";
char *PTR_0005befc = "and for a couple save games.  If you are running a hard drive\x0a\x0d";
char *PTR_0005bf00 = "compression utility, you may want to free some more space since\x0a\x0d";
char *PTR_0005bf04 = "these programs may not report the true amount of hard drive\x0a\x0d";
char *PTR_0005bf08 = "space available.\x0a\x0d\x0a\x0d";
char *PTR_0005bf0c = "Press any key to continue.";
char *PTR_0005bf10 = "\x0a\x0dRavenloft cannot get the amount of free space on your hard drive.\x0a\x0d";
char *PTR_0005bf14 = "It requires approximately 2M on your hard drive to run properly\x0a\x0d";
char *PTR_0005bf18 = "and for a couple save games.  If you are running a hard drive\x0a\x0d";
char *PTR_0005bf1c = "compression utility, you may want to free some more space since\x0a\x0d";
char *PTR_0005bf20 = "these programs may not report the true amount of hard drive\x0a\x0d";
char *PTR_0005bf24 = "space available.\x0a\x0d\x0a\x0d";
char *PTR_0005bf28 = "Press any key to continue.";
int DAT_0005bf2c = 0;
int DAT_0005bf30 = 0;
unsigned char DAT_0005bf34[4] = { 0, 0, 0, 0 };   /* no name in the sources */
unsigned char DAT_0005bf38 = 1;
unsigned char DAT_0005bf39[11] = { 0x3b, 0xd, 0xa, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
unsigned DAT_0005bf44 = 0;
int DAT_0005bf48 = 0;
int DAT_0005bf4c = 0;
int DAT_0005bf50 = 0;
int DAT_0005bf54 = 0;
int DAT_0005bf58 = -1;
int DAT_0005bf5c[12] = { 4, 0x3e, 0x5d, 0xb6, 0xc7, 0x100, 4, 0x37, 0x5d, 0xb5, 0xc7, 0xff };
int DAT_0005bf8c[12] = { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x100, 0x11b, 0x11d, 0x11d, 0x11e, 0x113 };
struct REPL DAT_0005bfbc[10] = {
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
unsigned char DAT_0005bfe4[12] = { 0x2b, 0x2b, 0x2a, 0x29, 0x28, 0x27, 0x26, 0x25, 0x24, 0x24, 0x24 };
int DAT_0005bff0 = -1;
short DAT_0005bff4[6] = { 10, 0xf, 10, 0x14, 10, 10 };
short DAT_0005c000[6] = { 0 };
short DAT_0005c00c[6] = { 0x19, 0x50, 0x14, 0x14, 0x19, 0x19 };
int DAT_0005c018 = 0;
int DAT_0005c01c = 0;
unsigned char DAT_0005c020[5] = { 0x57, 0x4f, 0x52, 0x4b };   /* only other modules name it: bytes */
unsigned char DAT_0005c025 = 9;   /* type from another module's declaration */
unsigned char DAT_0005c026 = 1;
unsigned char DAT_0005c027 = 1;
unsigned char DAT_0005c028 = 1;
unsigned char DAT_0005c029 = 1;   /* type from another module's declaration */
unsigned char DAT_0005c02a = 0x80;   /* type from another module's declaration */
unsigned char DAT_0005c02b = 1;   /* type from another module's declaration */
unsigned char DAT_0005c02c = 1;   /* type from another module's declaration */
unsigned char DAT_0005c02d = 0;   /* type from another module's declaration */
unsigned char DAT_0005c02e = 0;   /* type from another module's declaration */
unsigned char DAT_0005c02f = 0;
unsigned char DAT_0005c030[4] = { 0, 0, 0, 0x6e };   /* no name in the sources */
int DAT_0005c034 = 0;
int DAT_0005c038 = 0;   /* type from another module's declaration */
unsigned char DAT_0005c03c[4] = { 1, 0x74, 0x20, 0x70 };   /* no name in the sources */
void *DAT_0005c040 = 0;
int DAT_0005c044 = 0;
int DAT_0005c048 = 0;
int DAT_0005c04c = 0;   /* type from another module's declaration */
int DAT_0005c050 = 1;
unsigned char DAT_0005c054[769] = { 0xff };
unsigned char DAT_0005c355[771] = { 0xff };   /* only other modules name it: bytes */
int DAT_0005c658 = 0;
void *DAT_0005c65c = 0;
void *DAT_0005c660 = 0;
unsigned char DAT_0005c664[100] = {
    0, 0, 0, 0, 0, 1, 3, 7, 0xf, 0xf, 0xf, 0xf, 0xf, 2, 6, 0xe,
    0xe, 0xe, 0xe, 0xe, 0xe, 4, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 8, 8, 8,
    8, 8, 8, 8, 8, 0, 0, 0, 0, 1, 3, 7, 0xf, 0, 0, 0,
    1, 3, 7, 0xf, 0xf, 0, 0, 1, 3, 7, 0xf, 0xf, 0xf, 0, 1, 3,
    7, 0xf, 0xf, 0xf, 0xf, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 3, 0, 0, 0,
    0, 0, 1, 3
};   /* only other modules name it: bytes */
unsigned DAT_0005c6c8 = 0xffffffff;
int DAT_0005c6cc = 0;   /* type from another module's declaration */
int DAT_0005c6d0 = 0;   /* type from another module's declaration */
int DAT_0005c6d4 = 0;   /* type from another module's declaration */
int DAT_0005c6d8 = 0;   /* type from another module's declaration */
int DAT_0005c6dc = 0;   /* type from another module's declaration */
int DAT_0005c6e0 = 0;   /* type from another module's declaration */
int DAT_0005c6e4 = 0;   /* type from another module's declaration */
int DAT_0005c6e8 = 0;
int DAT_0005c6ec = 0;
int DAT_0005c6f0 = 0;
unsigned char DAT_0005c6f4[60] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
int DAT_0005c730 = 0;   /* type from another module's declaration */
int DAT_0005c734 = 0;   /* type from another module's declaration */
int DAT_0005c738 = 0;   /* type from another module's declaration */
unsigned char DAT_0005c73c[1024] = { 0 };   /* only other modules name it: bytes */
unsigned char *DAT_0005cb3c[128] = { 0 };
unsigned char *DAT_0005cd3c[130] = { 0 };
unsigned char DAT_0005cf44[4] = { 0 };   /* only other modules name it: bytes */
short DAT_0005cf48 = 1;   /* type from another module's declaration */
unsigned char DAT_0005cf4a = 0;
unsigned char DAT_0005cf4b[1] = { 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
unsigned DAT_0005cf4c = 0;
unsigned char DAT_0005cf50 = 0;   /* type from another module's declaration */
unsigned char DAT_0005cf51[3] = { 0, 0, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int DAT_0005cf54 = -1;
unsigned char DAT_0005cf58 = 1;
unsigned char DAT_0005cf59 = 0;
unsigned char DAT_0005cf5a[1] = { 0 };
unsigned char DAT_0005cf5b = 0;
unsigned char DAT_0005cf5c = 0;
unsigned char DAT_0005cf5d = 0;
unsigned char DAT_0005cf5e[2] = { 0, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int DAT_0005cf60[2] = { 0x88000, 0x80100 };
unsigned char DAT_0005cf68 = 0;
unsigned char DAT_0005cf69[3] = { 0, 0, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int DAT_0005cf6c = 0;
unsigned char DAT_0005cf70[768] = {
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
unsigned char DAT_0005d270[256] = {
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
unsigned char DAT_0005d370[256] = {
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
unsigned char DAT_0005d470[512] = {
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
