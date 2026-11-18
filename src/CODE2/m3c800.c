#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int g_party_cell_saved;
int g_party_prev_col;
int g_party_prev_row;
/* BSS end */
/* Module: move_hits_monster, move_point_in_hostile, move_point_near_party, move_cell_has_exit_gate, story_finale_enter, move_fixture_blocks, story_mirror_flight,
   story_mirror_touch, story_vladislav_leaves, story_irmgarde_leaves, move_stub_empty, party_teleport, move_can_stand_at, party_elf_vision,
   party_spot_secret_door, party_move, move_step_vector, party_move_dir, party_motion_update */
/* One object, compiled as the original module (-3s -ot -d2 -oe -s). Every external has one declaration; where a
   function below sees a symbol with another type, it reads it through a cast view of that one symbol
   (#define X (*(T *)&X), ((T *)X) for arrays, a cast function pointer for calls) instead of a second extern
   name: an extra EXTDEF name fills the object writer's name buffer and moves the LEDATA record cuts
   (recipe 17). TODO types (plan step 2): give each symbol its one real type. */
/* ---- from build/var/mod/parts/p3c800.c */
/* move_hits_monster @ 0003c800: is (y, x) within reach of a living monster other than skip; unoptimised module */
#include "world.h"
struct O { int a, b; unsigned char f8, f9, fa; unsigned char fb0 : 1, dead : 1, fb2 : 6; unsigned short s, type; short timer, w12; unsigned short w14; };
extern struct O g_monsters[];  extern unsigned char *g_monster_types;
int move_hits_monster(unsigned y, unsigned x, int skip)
{
    {
        int i; int r; unsigned y0; unsigned y1; unsigned x0; unsigned x1;
        for (i = 0; i < B00075618_b1.n_monsters; i++) {
            if (i == skip) continue;
            if (g_monsters[i].dead) continue;
            y1 = g_monsters[i].b;
            y0 = y1;
            x1 = g_monsters[i].a;
            x0 = x1;
            r = *(unsigned short *)(g_monster_types + g_monsters[i].type * 0x45 + 0x16) + 1000;
            y0 -= r;
            y1 += r;
            x0 -= r;
            x1 += r;
            if ((x >= y0 && x <= y1) && (y >= x0 && y <= x1)) return 1;
        }
        return 0;
    }
}

/* ---- from build/var/mod/parts/p3c8e4.c */
#define O T1_O
/* move_point_in_hostile @ 0003c8e4: is (y, x) inside a living person monster other than skip; unoptimised module */
struct O { int a, b; unsigned char f8, f9, fa; unsigned char fb0 : 1, dead : 1, fb2 : 6; unsigned short s, type; short timer, w12; unsigned short w14; };
#define M00064d80_ay ((struct O *)g_monsters)
extern int mon_type_is_hostile(int);
int move_point_in_hostile(unsigned y, unsigned x, int skip)
{
    {
        int i; int r; unsigned y0; unsigned y1; unsigned x0; unsigned x1;
        for (i = 0; i < B00075618_b1.n_monsters; i++) {
            if (i == skip) continue;
            if (!mon_type_is_hostile(M00064d80_ay[i].type)) continue;
            if (M00064d80_ay[i].dead) continue;
            y1 = M00064d80_ay[i].b;
            y0 = y1;
            x1 = M00064d80_ay[i].a;
            x0 = x1;
            r = *(unsigned short *)(g_monster_types + M00064d80_ay[i].type * 0x45 + 0x16);
            y0 -= r;
            y1 += r;
            x0 -= r;
            x1 += r;
            if ((x >= y0 && x <= y1) && (y >= x0 && y <= x1)) return 1;
        }
        return 0;
    }
}

#undef M00064d80_ay
#undef O
/* ---- from build/var/mod/parts/p3c9dc.c */
/* move_point_near_party @ 0003c9dc: is the point (y, x) within 0x8fa0 of the party on both axes; debug-info module (-3s -d2 -oe -s: -d2 keeps "add [mem],-c" that -od turns into sub; locals in an inner block; first-declared gets the lowest slot) */
extern unsigned g_party_x, g_party_y;
int move_point_near_party(unsigned y, unsigned x)
{
    {
        unsigned x0, x1, y0, y1;
        x1 = g_party_x;
        x0 = x1;
        y1 = g_party_y;
        y0 = y1;
        x0 += -0x8fa0;
        x1 += 0x8fa0;
        y0 += -0x8fa0;
        y1 += 0x8fa0;
        if ((x >= x0 && x <= x1) && (y >= y0 && y <= y1)) return 1;
        return 0;
    }
}

/* ---- from build/var/mod/parts/p3ca5c.c */
/* move_cell_has_exit_gate @ 0003ca5c: is there a scenery object of type 0xad at map cell (y, x); unoptimised module */
struct SO { short xf, x, yf, y; unsigned char f8, f9, fa, fb; unsigned short s, type; short timer, w12; unsigned short w14; };
extern struct SO g_fixtures[]; 
int move_cell_has_exit_gate(int y, int x)
{
    {
        int i;
        for (i = 0; i < B00075618_b1.n_fixtures; i++) {
            if (g_fixtures[i].type == 0xad) {
                if (g_fixtures[i].y == y && g_fixtures[i].x == x) return 1;
            }
        }
        return 0;
    }
}

/* ---- from build/var/mod/parts/p3cad4.c */
/* story_finale_enter @ 0003cad4: the end: the party is put at the gate and Vladislav, Irmgarde and Tatiana leave; debug-info module */
extern int party_find_npc(char *), quest_flag_test(int);
extern void level_enter(int), party_drop_pack(int), quest_flag_clear(int), quest_flag_set(int), party_check_all_down(void);
extern char g_party[];
#define g_member0_flags ((unsigned short *)((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */
extern int g_party_facing, g_pending_story_event;  extern unsigned char g_portrait_dirty[];
#define M000755d0_ao (*(int *)&g_party_x)
#define M000755d4_ak (*(int *)&g_party_y)
#define CH16(i) (*(unsigned short *)((char *)g_member0_flags + (i) * 0x248))
void story_finale_enter(void)
{
    int vl, ta, ir, i;
    ((short *)&M000755d0_ao)[1] = 0x26;
    ((short *)&M000755d0_ao)[0] = 0x8000;
    ((short *)&M000755d4_ak)[1] = 0x37;
    ((short *)&M000755d4_ak)[0] = 0x8000;
    g_party_facing = 0x5a;
    level_enter(0x18);
    g_pending_story_event = 0x12;
    vl = party_find_npc("VLADISLAV");
    ir = party_find_npc("IRMGARDE");
    ta = party_find_npc("TATIAN");
    for (i = 0; i < 4; i++) {
        if (i == vl) {
            party_drop_pack(i);
            quest_flag_clear(0xc);
            quest_flag_set(0x17);
            CH16(i) = 0x8000;
            g_portrait_dirty[i] = 1;
            if (quest_flag_test(0x47)) {
                quest_flag_clear(8);
                quest_flag_set(0x13);
            }
        }
        if (i == ir) {
            if (CH16(i) < 0x4000) {
                party_drop_pack(i);
                quest_flag_clear(9);
                quest_flag_set(0x14);
                CH16(i) = 0x8000;
                g_portrait_dirty[i] = 1;
            }
        }
        if (i == ta) {
            g_pending_story_event = 0x11;
            party_drop_pack(i);
            quest_flag_clear(8);
            quest_flag_set(0x13);
            CH16(i) = 0x8000;
            g_portrait_dirty[i] = 1;
        }
    }
    party_check_all_down();
}

#undef M000755d0_ao
#undef M000755d4_ak
#undef CH16
/* ---- from build/var/mod/parts/p3cc88.c */
extern void story_finale_enter(void); /* module prototype */
#define O T5_O
#define SO T5_SO
/* move_fixture_blocks @ 0003cc88: does a solid scenery object block (y, x) for mover who (-1: the party, who may pass the two gates and the exit); 2 when the party was moved; debug-info module */
struct SO { int a, b; unsigned char f8, f9, fa, fb; unsigned short s, type; short timer, w12; unsigned short lo : 6, st : 3, rest : 7; };
struct MT { unsigned char pad[0x39]; unsigned char lo : 7, ghost : 1; unsigned char rest[0x45 - 0x3a]; };
struct O { int a, b; unsigned char f8, f9, fa, fb; unsigned short s, type; short timer, w12; unsigned short w14; };

extern unsigned char *g_fixture_types; extern int g_level;
#define M00072238_dL ((struct SO *)g_fixtures)
#define M00064d80_ay ((struct O *)g_monsters)
#define g_monster_types (*(struct MT **)&g_monster_types)
#define M000755d0_ao (*(int *)&g_party_x)
#define M000755d4_ak (*(int *)&g_party_y)
extern void view_set_facing(int), level_enter(int);
int move_fixture_blocks(unsigned y, unsigned x, int who)
{
    int i; unsigned a, b, c, d; unsigned char *t;
    for (i = 0; i < B00075618_b1.n_fixtures; i++) {
        b = M00072238_dL[i].b;
        a = b;
        d = M00072238_dL[i].a;
        c = d;
        if (*(unsigned short *)(g_fixture_types + M00072238_dL[i].type * 7 + 2) <= 1) continue;
        t = g_fixture_types + M00072238_dL[i].type * 7;
        a -= *(unsigned short *)(t + 2);
        b += *(unsigned short *)(t + 2);
        c -= *(unsigned short *)(t + 2);
        d += *(unsigned short *)(t + 2);
        if ((x >= a && x <= b) && (y >= c && y <= d)) {
            if (who == -1) {
                if (M00072238_dL[i].type == 0x54) {
                    if (M00072238_dL[i].st == 1) {
                        if (g_level == 0x17) {
                            ((short *)&M000755d0_ao)[1] = 3;
                            ((short *)&M000755d0_ao)[0] = 0x8000;
                            ((short *)&M000755d4_ak)[1] = 0xa;
                            ((short *)&M000755d4_ak)[0] = 0x8000;
                            view_set_facing(0xb4);
                            level_enter(0x13);
                            return 2;
                        } else if (g_level == 0xa) {
                            ((short *)&M000755d0_ao)[1] = 6;
                            ((short *)&M000755d0_ao)[0] = 0x8000;
                            ((short *)&M000755d4_ak)[1] = 0x3e;
                            ((short *)&M000755d4_ak)[0] = 0x8000;
                            view_set_facing(0xb4);
                            level_enter(6);
                            return 2;
                        }
                    }
                } else if (M00072238_dL[i].type == 0x7a) {
                    story_finale_enter();
                    return 2;
                } else return 1;
            } else {
                if (who >= 0 && who < 400) {
                    if (g_monster_types[M00064d80_ay[who].type].ghost) return 0;
                }
                return 1;
            }
        }
    }
    return 0;
}

#undef M00064d80_ay
#undef g_monster_types
#undef M00072238_dL
#undef M000755d0_ao
#undef M000755d4_ak
#undef O
#undef SO
/* ---- from build/var/mod/parts/p3ceb8.c */
/* story_mirror_flight @ 0003ceb8: play the 0x47 frames of the closing flight (Esc skips), then put the party at the castle gate; unoptimised module */
extern int g_view_overlay_mode, g_party_prev_row, g_party_prev_col, g_draw_page, g_res_base_view_pics, g_party_facing;
extern void sys_frame_mark(void), gfx_set_draw_page(unsigned char), view_render_frame(void), gfx_draw_resource_picture(int, int, int, int), res_release(int, int);
extern void hud_draw_view_frame(void), gfx_present_page(void), sys_wait_ticks(unsigned, int), level_enter(int); extern int pf_key_peek(void);
#define M000755d0_ao (*(int *)&g_party_x)
#define M000755d4_ak (*(int *)&g_party_y)
#define XF (((short *)&M000755d0_ao)[0])
#define XI (((short *)&M000755d0_ao)[1])
#define YF (((short *)&M000755d4_ak)[0])
#define YI (((short *)&M000755d4_ak)[1])
void story_mirror_flight(void)
{
    int i;
    g_view_overlay_mode = 2;
    M000755d0_ao = g_party_prev_col;
    M000755d4_ak = g_party_prev_row;
    for (i = 0; i < 0x47; i++) {
        sys_frame_mark();
        gfx_set_draw_page(g_draw_page);
        if (i < 0xb || i > 0x44) view_render_frame();
        gfx_draw_resource_picture(4, 0x20, g_res_base_view_pics + i, 9);
        res_release(g_res_base_view_pics + i, 9);
        hud_draw_view_frame();
        gfx_present_page();
        sys_wait_ticks(6, 0);
        if (pf_key_peek() == 0x1b) break;
        if (i == 0xe) {
            XI = 0xd;
            YI = 0x23;
            g_party_facing = 0xb4;
            XF = YF = 0x8000;
            level_enter(0x11);
        }
    }
    g_view_overlay_mode = 0;
    if (i <= 0xe) {
        XI = 0xd;
        YI = 0x23;
        g_party_facing = 0xb4;
        XF = YF = 0x8000;
        level_enter(0x11);
    }
}

#undef M000755d0_ao
#undef M000755d4_ak
#undef XF
#undef XI
#undef YF
#undef YI
/* ---- from build/var/mod/parts/p3d004.c */
extern void story_mirror_flight(void); /* module prototype */
/* story_mirror_touch @ 0003d004: use of item slot k: the mirror (items 0x242..0x247) ends the game in the castle areas or brings the party out of the crypt, else it hurts everybody and turns the party round; 1 when used; debug-info module */
extern int quest_flag_test(int), FUN_0002c328(int, int, int, int);
#pragma aux FUN_0002c328 modify [eax ebx ecx edx];
extern void level_enter(int), view_render_frame(void), gfx_present_page(void), combat_damage_member(int, int), gfx_draw_resource_picture(int, int, int, int), hud_draw_view_frame(void);
 extern int g_level, g_party_prev_row, g_party_prev_col, g_party_facing, g_res_base_view_pics, g_pending_story_event;

#define M000755d0_ao (*(int *)&g_party_x)
#define M000755d4_ak (*(int *)&g_party_y)
int story_mirror_touch(int k)
{
    int sy, sx, i;
    if (quest_flag_test(0x3e)) {
        if (B00075618_b1.wall_tex0[k] >= 0x242 && B00075618_b1.wall_tex0[k] <= 0x247) {
            if (g_level == 8 || g_level == 0x12 || g_level == 0x17 || g_level == 0x18 || g_level == 0x19 || g_level == 0x1a || g_level == 0x1f) {
                story_mirror_flight();
                return 1;
            }
            if (g_level == 0x10 || g_level == 0x11) {
                ((short *)&M000755d0_ao)[1] = 0x21;
                ((short *)&M000755d0_ao)[0] = 0x8000;
                ((short *)&M000755d4_ak)[1] = 2;
                ((short *)&M000755d4_ak)[0] = 0x8000;
                g_party_facing = 0;
                level_enter(0x1f);
                return 1;
            }
        }
    } else {
        if (B00075618_b1.wall_tex0[k] >= 0x242 && B00075618_b1.wall_tex0[k] <= 0x247) {
            sy = M000755d0_ao;
            sx = M000755d4_ak;
            M000755d0_ao = g_party_prev_col;
            M000755d4_ak = g_party_prev_row;
            view_render_frame();
            gfx_present_page();
            for (i = 0; i < 4; i++) {
                if (*(unsigned short *)((char *)g_member0_flags + i * 0x248) >= 0x4000) continue;
                combat_damage_member(i, FUN_0002c328(1, 2, 0, 0));
            }
            view_render_frame();
            gfx_draw_resource_picture(4, 0x20, g_res_base_view_pics, 9);
            hud_draw_view_frame();
            gfx_present_page();
            g_party_facing += 0xb4;
            g_party_facing %= 0x168;
            view_render_frame();
            gfx_draw_resource_picture(4, 0x20, g_res_base_view_pics, 9);
            hud_draw_view_frame();
            gfx_present_page();
            g_pending_story_event = 0x2e;
            return 1;
        }
    }
    return 0;
}

#undef M000755d0_ao
#undef M000755d4_ak
/* ---- from build/var/mod/parts/p3d234.c */
/* story_vladislav_leaves @ 0003d234: Vladislav leaves the party for good; unoptimised module */
void *memset(void *, int, unsigned);
extern int party_find_npc(char *); extern void hud_party_say(int, int), party_drop_pack(int), npc_store_template(int), quest_flag_clear(int), party_check_all_down(void);
extern char g_party[]; extern unsigned char g_portrait_dirty[];
void story_vladislav_leaves(void)
{
    int k;
    k = party_find_npc("VLADISLAV");
    if (k != -1) {
        hud_party_say(k, 0x2fb);
        party_drop_pack(k);
        memset(g_party + k * 0x248 + 0x40, 0, 0x2a);
        npc_store_template(k);
        quest_flag_clear(0xc);
        memset(g_party + k * 0x248, 0xff, 0x248);
        *(unsigned short *)(g_party + k * 0x248 + 0x10) = 0x8000;
        g_portrait_dirty[k] = 1;
    }
    party_check_all_down();
}

/* ---- from build/var/mod/parts/p3d2f4.c */
/* story_irmgarde_leaves @ 0003d2f4: Irmgarde leaves the party for good unless she is gone already; unoptimised module */
void *memset(void *, int, unsigned);
extern int party_find_npc(char *); extern void party_drop_pack(int), npc_store_template(int), quest_flag_clear(int), party_check_all_down(void);
extern char g_party[]; extern unsigned char g_portrait_dirty[]; extern int g_pending_story_event;
void story_irmgarde_leaves(void)
{
    int k;
    k = party_find_npc("IRMGARDE");
    if (k != -1) {
        if (*(unsigned short *)(g_party + k * 0x248 + 0x10) < 0x4000) {
            g_pending_story_event = 0x49;
            party_drop_pack(k);
            memset(g_party + k * 0x248 + 0x40, 0, 0x2a);
            npc_store_template(k);
            quest_flag_clear(9);
            memset(g_party + k * 0x248, 0xff, 0x248);
            *(unsigned short *)(g_party + k * 0x248 + 0x10) = 0x8000;
            g_portrait_dirty[k] = 1;
        }
    }
    party_check_all_down();
}

/* ---- from build/var/mod/parts/p3d3c4.c */
/* move_stub_empty @ 0003d3c4: empty stub (debug-info module) */
void move_stub_empty(void)
{
}

/* ---- from build/var/mod/parts/p3d3d8.c */
extern int move_cell_has_exit_gate(int y, int x); /* module prototype */
extern void story_vladislav_leaves(void); /* module prototype */
extern void story_irmgarde_leaves(void); /* module prototype */
#define O T11_O
/* party_teleport @ 0003d3d8: teleport the party to map cell (cy, cx) of level lev, turning by dirs * 45 degrees; monsters standing there are pushed away; debug-info module */
struct O { int a, b; unsigned char f8, f9, fa; unsigned char fb0 : 1, dead : 1, fb2 : 6; unsigned short s, type; short timer, w12; unsigned short w14; };
#define M00064d80_ay ((struct O *)g_monsters)

extern unsigned g_party_x, g_party_y; extern int g_party_facing, g_level;
extern int mon_respawn_random_cell(int);
extern void view_set_facing(int), level_enter(int), snd_sfx_queue(int, int, int, int);
void party_teleport(int y, int x, int cy, int cx, int dirs, int lev)
{
    int found, old, i, r; unsigned a, b, c, d;
    found = move_cell_has_exit_gate(y, x);
    ((short *)&g_party_x)[1] = cy;
    ((short *)&g_party_x)[0] = 0x8000;
    ((short *)&g_party_y)[1] = cx;
    ((short *)&g_party_y)[0] = 0x8000;
    g_party_facing += dirs * 0x2d;
    while (g_party_facing >= 0x168) g_party_facing -= 0x168;
    view_set_facing(g_party_facing);
    old = g_level;
    level_enter(lev);
    for (i = 0; i < B00075618_b1.n_monsters; i++) {
        if (M00064d80_ay[i].dead) continue;
        b = M00064d80_ay[i].b;
        a = b;
        d = M00064d80_ay[i].a;
        c = d;
        r = *(unsigned short *)(g_monster_types + M00064d80_ay[i].type * 0x45 + 0x16);
        a -= r * 2;
        b += r * 2;
        c -= r * 2;
        d += r * 2;
        if ((g_party_x >= a && g_party_x <= b) && (g_party_y >= c && g_party_y <= d)) {
            for (y = 0; y < 3; y++) {
                if (M00064d80_ay[i].type == B00075618_b1.unk_292[y]) {
                    if (mon_respawn_random_cell(i)) break;
                }
            }
        }
    }
    if (old == g_level) found = 1;
    if (old == 5 && g_level != 5) story_vladislav_leaves();
    if (g_level == 0xb && old != 0xb) story_irmgarde_leaves();
    if (g_level == 0xa && old == 0xa) ;
    if (found) snd_sfx_queue(7, 0xff, 1, 1);
}

#undef M00064d80_ay
#undef O
/* ---- from build/var/mod/parts/p3d5d0.c */
extern int move_hits_monster(unsigned y, unsigned x, int skip); /* module prototype */
extern int move_point_near_party(unsigned y, unsigned x); /* module prototype */
extern int move_fixture_blocks(unsigned y, unsigned x, int who); /* module prototype */
extern int story_mirror_touch(int k); /* module prototype */
extern void party_teleport(int y, int x, int cy, int cx, int dirs, int lev); /* module prototype */
#define O T12_O
/* move_can_stand_at @ 0003d5d0: can mover who (-1 party, -2 probe, 0..0x18f a creature, 0x190 missile) stand at (x, y)?  Scans the squares under its bounding box for walls, doors and markers, then tests objects and creatures; 1 free, 0 blocked, -1 hit; debug-info module */
struct CELL { unsigned short lo : 6, seen : 1, door : 1, m8 : 3, mark : 1, pass : 1, rest : 3; };
struct MK { unsigned char kind; unsigned char b0 : 2, on : 1, b3 : 3, lock : 1, b7 : 1; signed char a2, a3; unsigned char a4, a5, a6, a7, a8, a9; };
struct O { int a, b; unsigned char f8, f9, fa, fb; unsigned short s, type; short timer, w12; unsigned short w14; };
struct TY { unsigned char pad[0x39]; unsigned char b0 : 6, open : 1, ghost : 1; unsigned char rest[0xb]; };
extern struct CELL g_level_map[];
#define M00064d80_ay ((struct O *)g_monsters)
#define g_monster_types (*(struct TY **)&g_monster_types)
 extern int g_party_teleported;
extern struct MK *level_find_cell_object(int, int);
extern unsigned short level_door_open_state(int);
extern void door_try_toggle(int, int, struct MK *);

short move_can_stand_at(int x, int y, int who)
{
    int x0, y0, x1, y1, blocked, n, last, cell, i, j, r, door, sv, t; struct MK *p;
    t = x; t += -0x5800; x0 = ((short *)&t)[1];
    t = y; t += -0x5800; y0 = ((short *)&t)[1];
    t = x; t += 0x5800; x1 = ((short *)&t)[1];
    t = y; t += 0x5800; y1 = ((short *)&t)[1];
    last = -1;
    blocked = 0;
    n = 0;
    for (i = y0; i <= y1; i++) {
        for (j = x0; j <= x1; j++) {
            if (g_party_teleported) continue;
            cell = B00075618_b1.width * j + i;
            if (j < 0 || j >= B00075618_b1.height) continue;
            if (i < 0 || i >= B00075618_b1.width) continue;
            if (last != cell) {
                last = cell;
                p = level_find_cell_object(i, j);
            }
            if (g_level_map[cell].door) {
                door = level_door_open_state(cell);
                if (door) {
                    if (p && p->kind != 8) {
                        if (door == 0x8000) {
                            if (p->on && !p->lock && (who >= 0 && who < 0x190) && g_monster_types[M00064d80_ay[who].type].open) {
                                if (!p->a7) {
                                    sv = p->on;
                                    p->on = 1;
                                    door_try_toggle(i, j, p);
                                    p->on = sv;
                                } else blocked = 1;
                            } else {
                                if (who != -2) blocked = 1;
                            }
                        } else {
                            if (who >= 0 && who < 0x190) {
                                if (!g_monster_types[M00064d80_ay[who].type].ghost) blocked = 1;
                            } else blocked = 1;
                        }
                    }
                }
            }
            if (g_level_map[cell].lo) {
                if (!g_level_map[cell].mark) {
                    if (!g_level_map[cell].pass) {
                        if (who == -1 && story_mirror_touch(g_level_map[cell].lo)) return 1;
                        blocked = 1;
                    } else {
                        if (p) {
                            if (who == -2) blocked = 1;
                            else switch (p->kind) {
                            case 8:
                                if (who == 0x190) blocked = 1;
                                else if (who == -1) {
                                    party_teleport(i, j, p->a7, p->a8, p->a9, p->a6);
                                    g_party_teleported = 1;
                                    return 1;
                                }
                                break;
                            case 1:
                                break;
                            default:
                                blocked = 1;
                            }
                        }
                    }
                } else {
                    if (who != -1) blocked = 1;
                }
            }
        }
    }
    if (who != -2) {
        if (move_hits_monster(x, y, who)) return 0;
        if (who != 0x190) {
            r = move_fixture_blocks(x, y, who);
            if (r == 2) return -1;
            if (r == 1) return 0;
        }
        if (who >= 0 && move_point_near_party(x, y)) return 0;
    }
    return !blocked;
}

#undef M00064d80_ay
#undef g_monster_types
#undef O
/* ---- from build/var/mod/parts/p3d9fc.c */
/* party_elf_vision @ 0003d9fc: the first able elf in the party may get a vision (1 in 2) */
#define g_member0_race ((unsigned char *)((char *)&g_party + 20)) /* STANDIN: view, g_party + 0x14 */
 
extern int FUN_0002c328(int, int, int, int); extern void hud_party_say(int, int);
void party_elf_vision(void)
{
    {
        int i;
        for (i = 0; i < 4; i++) {
            if (*(unsigned short *)((char *)g_member0_flags + i * 0x248) & 0xf240) continue;
            if (g_member0_race[i * 0x248] == 5) {
                if (FUN_0002c328(1, 2, 0, 0) == 1) {
                    hud_party_say(i, 0x2cd);
                    break;
                }
            }
        }
    }
}

/* ---- from build/var/mod/parts/p3da7c.c */
#define CELL T14_CELL
/* party_spot_secret_door @ 0003da7c: next to map cell c a hidden door may be spotted by the first able elf (1 in 6) or dwarf (4 in 6); unoptimised module */
struct CELL { unsigned short lo : 10, b10 : 1, b11 : 1, rest : 4; };
#define M000698e0_b7 ((struct CELL *)g_level_map)
extern short g_cell_ring1[];
 
extern int FUN_0002c328(int, int, int, int); extern void hud_party_say(int, int);
void party_spot_secret_door(int c)
{
    int i; int j;
    for (i = 0; i < 8; i++) {
        if (M000698e0_b7[g_cell_ring1[i] + c].b11) {
            if (!M000698e0_b7[g_cell_ring1[i] + (c + g_cell_ring1[i])].b10) {
                for (j = 0; j < 4; j++) {
                    if (*(unsigned short *)((char *)g_member0_flags + j * 0x248) & 0xf240) continue;
                    if (g_member0_race[j * 0x248] == 5) {
                        if (FUN_0002c328(1, 6, 0, 0) == 1) {
                            hud_party_say(j, 0x2cc);
                            break;
                        }
                    } else if (g_member0_race[j * 0x248] == 4) {
                        if (FUN_0002c328(1, 6, 0, 0) <= 4) {
                            hud_party_say(j, 0x2cc);
                            break;
                        }
                    }
                }
                break;
            }
        }
    }
}

#undef CELL
#undef M000698e0_b7
/* ---- from build/var/mod/parts/p3dbac.c */
extern void party_teleport(int y, int x, int cy, int cx, int dirs, int lev); /* module prototype */
extern short move_can_stand_at(int x, int y, int who); /* module prototype */
extern void party_spot_secret_door(int c); /* module prototype */
#define CELL T15_CELL
#define MK T15_MK
/* party_move @ 0003dbac: move the party by (dx, dy), sliding along walls; on entering a new square handle its markers (wall plate light, teleport/trap/turn objects); debug-info module */
struct CELL { unsigned short lo : 6, mid : 5, mark : 1, rest : 4; };
#define M000698e0_b7 ((struct CELL *)g_level_map)
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
extern void script_run_trigger(int);
struct MK { unsigned char kind; unsigned char b0 : 2, on : 1, b3 : 5; signed char a2, a3; unsigned char a4, a5, a6, a7, a8, a9; };
#define level_find_cell_object ((struct MK *(*)(int, int))level_find_cell_object)
#define M000755d0_ao (*(int *)&g_party_x)
#define M000755d4_ak (*(int *)&g_party_y)
extern int g_party_prev_row, g_party_prev_col, g_party_last_col, g_party_last_row, g_party_teleported, g_party_cell_saved, g_view_spin, g_party_facing;
 extern char *g_snd_base_world;
void party_move(int dx, int dy)
{
    int a, b, cell; struct MK *p;
    g_party_prev_row = M000755d4_ak;
    g_party_prev_col = M000755d0_ao;
    a = M000755d4_ak;
    b = M000755d0_ao;
    M000755d4_ak = a + dx;
    M000755d0_ao = b + dy;
    g_party_teleported = 0;
    if (!move_can_stand_at(M000755d4_ak, M000755d0_ao, -1)) if (!g_party_teleported) {
        M000755d4_ak = a + dx;
        M000755d0_ao = b;
        if (!move_can_stand_at(M000755d4_ak, M000755d0_ao, -1)) if (!g_party_teleported) {
            M000755d4_ak = a;
            M000755d0_ao = b + dy;
            if (!move_can_stand_at(M000755d4_ak, M000755d0_ao, -1)) if (!g_party_teleported) {
                M000755d4_ak = a;
                M000755d0_ao = b;
            }
        }
    }
    if (((short *)&M000755d4_ak)[1] != g_party_last_row || ((short *)&M000755d0_ao)[1] != g_party_last_col) {
        cell = B00075618_b1.width * g_party_last_row + g_party_last_col;
        party_spot_secret_door(cell);
        if (M000698e0_b7[cell].mark) {
            M000698e0_b7[cell].lo = g_party_cell_saved;
            snd_sfx_queue(g_snd_base_world + 10, 0xff, 1, 4);
        }
        if (g_party_last_row != -1 && !g_party_teleported) {
            p = level_find_cell_object(g_party_last_col, g_party_last_row);
            if (p) {
                switch (p->kind) {
                case 3:
                    if (p->on) script_run_trigger(p->a3);
                    break;
                case 6:
                    if (p->on) {
                        if (p->a6) g_view_spin = 0;
                    }
                    break;
                }
            }
        }
        g_party_last_col = ((short *)&M000755d0_ao)[1];
        g_party_last_row = ((short *)&M000755d4_ak)[1];
        cell = B00075618_b1.width * g_party_last_row + g_party_last_col;
        if (M000698e0_b7[cell].mark) {
            snd_sfx_queue(g_snd_base_world + 10, 0xff, 1, 4);
            g_party_cell_saved = M000698e0_b7[cell].lo;
            M000698e0_b7[cell].lo = 0;
        }
        p = level_find_cell_object(((short *)&M000755d0_ao)[1], ((short *)&M000755d4_ak)[1]);
        if (p) {
            switch (p->kind) {
            case 3:
                if (p->on) script_run_trigger(p->a2);
                break;
            case 8:
                party_teleport(((short *)&M000755d0_ao)[1], ((short *)&M000755d4_ak)[1], p->a7, p->a8, p->a9, p->a6);
                break;
            case 6:
                if (p->on) {
                    if (!p->a6) g_party_facing = (g_party_facing + 0xb4) % 0x168;
                    else g_view_spin = 1;
                }
                break;
            }
        }
    }
    g_party_teleported = 0;
}

#undef CELL
#undef M000698e0_b7
#undef M000755d0_ao
#undef M000755d4_ak
#undef level_find_cell_object
#undef snd_sfx_queue
#undef MK
/* ---- from build/var/mod/parts/p3df2c.c */
/* move_step_vector @ 0003df2c: step vector (px, py) for distance dist in direction ang (16.16); one of eight fixed unit steps when g_opt_step_movement is set; debug-info module, built with -ot before -d2 (lea for index scaling) */
union FX { int v; struct { unsigned short f; short i; } s; };
extern unsigned char g_opt_step_movement; extern int *g_sintab_block_a_part, *g_sintab_block_a;
extern int fixed_mul_trig(int, int);
void move_step_vector(int *py, int *px, union FX dist, int ang)
{
    int s;
    if (ang >= 0x168) ang -= 0x168;
    if (ang < 0) ang += 0x168;
    if (!g_opt_step_movement) {
        if (dist.s.i >= 0) {
            if (dist.s.i == 0 && dist.s.f >= (unsigned short)0xb000) {
                dist.s.i = 0;
                dist.s.f = 0xafff;
            }
        }
        s = g_sintab_block_a_part[ang];
        *px = fixed_mul_trig(dist.v, s);
        s = g_sintab_block_a[ang];
        *py = -fixed_mul_trig(dist.v, s);
    } else {
        switch (ang / 45) {
        case 0: *px = 0x10000; *py = 0; break;
        case 1: *px = 0x10000; *py = -0x10000; break;
        case 2: *px = 0; *py = -0x10000; break;
        case 3: *px = -0x10000; *py = -0x10000; break;
        case 4: *px = -0x10000; *py = 0; break;
        case 5: *px = -0x10000; *py = 0x10000; break;
        case 6: *px = 0; *py = 0x10000; break;
        case 7: *px = 0x10000; *py = 0x10000; break;
        }
    }
}

/* ---- from build/var/mod/parts/p3e0e4.c */
extern void party_move(int dx, int dy); /* module prototype */
#define FX T17_FX
/* party_move_dir, party_motion_update (debug-info module, -3s -d2 -oe -s: party_move_dir is inlined twice into party_motion_update; party_move_dir was missed by the Ghidra export, it sits where Ghidra ended move_step_vector) */
union FX { int v; struct { short f, i; } s; };

extern int math_abs(int); /* abs */
extern int g_turn_accum, g_move_turn, g_party_facing, g_move_strafe, g_move_forward; extern unsigned char g_opt_step_movement;
/* party_move_dir @ 0003e0e4: move the party by dist in direction ang */
void party_move_dir(int ang, int dist)
{
    int px, py;
    ((void (*)(int *, int *, int, int))move_step_vector)(&py, &px, dist, ang);
    party_move(px, py);
}


extern int math_abs(int); 
extern int g_turn_accum, g_move_turn, g_party_facing, g_move_strafe, g_move_forward; extern unsigned char g_opt_step_movement;

/* party_motion_update @ 0003e120: per-frame movement: turn by the accumulated turn speed, then walk forward/back or sidestep */
void party_motion_update(void)
{
    int d; union FX k, m; int a, t, back;
    g_turn_accum += g_move_turn;
    t = g_turn_accum / 20;
    g_turn_accum -= t * 20;
    if (!g_opt_step_movement) {
        g_party_facing -= t;
        if (g_party_facing >= 0x168) g_party_facing -= 0x168;
        if (g_party_facing < 0) g_party_facing += 0x168;
    } else {
        if (t < 0) t = -0x5a;
        else if (t > 0) t = 0x5a;
        g_party_facing -= t;
        if (g_party_facing >= 0x168) g_party_facing -= 0x168;
        if (g_party_facing < 0) g_party_facing += 0x168;
    }
    a = g_party_facing;
    if (g_move_strafe) {
        g_move_forward = math_abs(g_move_strafe);
        if (g_move_strafe < 0) a += -0x5a;
        else a += 0x5a;
        if (a >= 0x168) a += -0x168;
        if (a < 0) a += 0x168;
    }
    if (g_move_forward < 0) {
        k.s.i = 0; k.s.f = 0x96;
        m.s.i = 0; m.s.f = g_move_forward; m.s.f = -m.s.f; m.v = m.s.f;
        d = k.v * m.v;
        party_move_dir(a, d);
    } else if (g_move_forward > 0) {
        back = a;
        back += 0xb4;
        if (back >= 0x168) back += -0x168;
        k.s.i = 0; k.s.f = 0x64;
        m.v = g_move_forward;
        d = k.v * m.v;
        party_move_dir(back, d);
    }
}

#undef move_step_vector
#undef FX

/* ---- module data _DATA 0005f040-0005f04c (docs/data/dataown.CODE2.csv: certain), generated by tools/data2c.py */
int g_party_last_col = -1;
int g_party_last_row = -1;
int g_party_teleported = 0;
/* ---- end of module data _DATA */
