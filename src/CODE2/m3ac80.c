#include "farproc.h"
#include "records.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
short g_view_group_fixture[10];
short g_view_group_dir[10];
struct DE g_view_draw_list[800];
short g_cell_ring2[16];
short g_cell_ring1[16];
short g_view_sprite_base[4];
/* BSS end */
/* Debug-info module 0003ac70.. (-3s -d2 -oe -s; the 16 zero bytes at 0003ac70 are the module's const for view_draw_sprites's int r[4] = {0}): fixture_type_is_clickable .. view_draw_sprites in address order (view_pick_sprite_frame and view_collect_monsters matched 2026-11-10: the original adds to e->h with +=, which evaluates the term first and adds into the register of e->h; "e->h = e->h + x" in either operand order adds into the term register); built with -ot ahead of -d2 (lea for index scaling); -oe inlines mon_type_is_hostile and fixture_type_is_clickable into later functions (only in statement-level ifs) */

#include "world.h"
struct DE { short f0; unsigned short dist; unsigned short h; short idx, kind, fa, f0c, f0e, f10, f12, f14; };
struct MO { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, type; short timer, w12; unsigned short lo : 6, frame : 3, rest : 7; };
struct CELL { unsigned short lo : 6, seen : 1, rest : 9; };
extern struct DE g_view_draw_list[800]; extern void *g_monster_types; extern struct MO g_fixtures[]; extern struct CELL g_level_map[];
 extern int g_draw_page; extern unsigned char g_view_fog_limit;
extern void view_project_point(int, int, void *, unsigned short *), view_pick_sprite_frame(void *, void *, int, int, int), view_add_light_source(int, int), view_sprite_screen_box(void *, int);
int rand(void);
extern short g_view_sprite_base[4];
#define g_view_missile_base (*(short *)((char *)&g_view_sprite_base + 6)) /* STANDIN: a name of its own in the original image, 6 bytes into g_view_sprite_base */


extern int math_abs(int); /* abs */
/* local O: struct monster */
extern struct monster g_monsters[];  extern int g_party_x, g_party_y;

int fixture_type_is_clickable(int t)
{
    if (t == 0x52) return 1;
    if (t == 0x71) return 1;
    if (t == 0x6e) return 1;
    if (t == 0x91) return 1;
    return 0;
}

int mon_type_is_hostile(int t)
{
    if (t < 0x22) return 1;
    if (t == 0x50) return 1;
    return 0;
}

extern int quest_flag_test(int);
int mon_type_is_talk_target(int t)
{
    if (t == 0x3b) {
        if (quest_flag_test(0x48)) return 0;
        if (quest_flag_test(0x35)) return 1;
    } else if (t == 0x3c) {
        if (quest_flag_test(0x48)) return 0;
        if (quest_flag_test(0x36)) return 1;
    } else if (t == 0x3a) return 0;
    else if (t >= 0x22 && t <= 0x46) return 1;
    else if (t == 0x52) return 1;
    return 0;
}

int mon_type_is_bystander(int t)
{
    if (t >= 0x48 && t <= 0x4a) return 1;
    if (t == 0x4d) return 1;
    if (t == 0x4f) return 1;
    return 0;
}

extern unsigned char g_ui_screen; extern unsigned short g_view_draw_count[];
extern int mon_type_is_talk_target(int), mon_type_is_bystander(int);
struct DE2 { short f0; unsigned short dist; unsigned short h, idx, kind, fa, f0c, f0e, f10, f12, f14; };
struct SO2 { int row, col; unsigned char unk_8, unk_9, unk_a, fb; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
/* view_target_at_cursor @ 0003ae30: what the cursor at (x, y) in the 3-D view points at: 2 talk/attack target, 1 person, 0 nothing */
int view_target_at_cursor(int x, int y)
{
    int i, t; struct DE2 *e;
    if (g_ui_screen) return 0;
    e = (struct DE2 *)((char *)g_view_draw_list + (g_draw_page ^ 1) * 0x2260);
    for (i = 0; i < g_view_draw_count[g_draw_page ^ 1]; i++) {
        if (e[i].kind == 0) {
            if (mon_type_is_hostile(g_monsters[e[i].idx].type)) {
                if ((int)(e[i].dist - 0x7d00) >> 3 < 0x39) continue;
            }
        }
        if ((e[i].f0e <= x && e[i].f10 >= x) && (e[i].f12 <= y && e[i].f14 >= y)) {
            if (e[i].kind == 0) {
                t = g_monsters[e[i].idx].type;
                if (mon_type_is_talk_target(t) || mon_type_is_bystander(t)) return 2;
                if (mon_type_is_hostile(t)) return 1;
            } else if (e[i].kind == 1) {
                t = ((struct SO2 *)g_fixtures)[e[i].idx].type;
                if (fixture_type_is_clickable(t)) return 2;
            }
        }
    }
    return 0;
}

#include "records.h"
extern struct view_column g_view_columns[256]; extern short g_cell_ring1[16], g_cell_ring2[16];
void view_add_light_source(int n, int c)
{
    int last, j, i, v;
    last = -1;
    for (i = 0; i < 0x100; i++) {
        if (last != g_view_columns[i].cell) {
            last = g_view_columns[i].cell;
            v = g_view_columns[i].shade;
            if (last == c) v += n;
            else {
                if (n > 1) {
                    for (j = 0; j < 8; j++) {
                        if (g_cell_ring1[j] + c == last) { v += n - 1; break; }
                    }
                }
                if (n == 3) {
                    for (j = 0; j < 16; j++) {
                        if (g_cell_ring2[j] + c == last) { v++; break; }
                    }
                }
            }
        }
        g_view_columns[i].shade = v;
    }
}

int fixture_type_is_two_layer(int t)
{
    if (t >= 0x3c && t <= 0x43) return 1;
    return 0;
}

int mon_nearest_hostile_dist(void)
{
    {
        int i, best, d;
        best = 0xf;
        for (i = 0; i < B00075618_b1.n_monsters; i++) {
            if (g_monsters[i].dead) continue;
            if (g_monsters[i].type == 8) continue;
            if (mon_type_is_hostile(g_monsters[i].type)) {
                d = math_abs(g_monsters[i].col - g_party_x) > math_abs(g_monsters[i].row - g_party_y) ? math_abs(g_monsters[i].col - g_party_x) : math_abs(g_monsters[i].row - g_party_y);
                d += 0x8000;
                d >>= 16;
                if (d < best) best = d;
            }
        }
        return best;
    }
}

struct OB { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, type; short timer, w12; unsigned short lo1 : 1, st : 2, face : 3, rest : 10; };
struct DE3 { unsigned short f0, dist, h; short idx, kind, fa, f0c, f0e, f10, f12, f14; };
extern short g_view_group_dir[10], g_view_group_fixture[10], g_view_sprite_base[4]; extern int g_sintab_param3, g_party_facing;
/* view_pick_sprite_frame @ 0003b2f4: choose the frame of sprite e for object o of draw kind k, type t, with nf direction frames (groups of three scenery pieces share one direction) */
void view_pick_sprite_frame(void *o_p, void *e_p, int k, int t, int nf)
{
#define o ((struct OB *)o_p)
#define e ((struct DE3 *)e_p)
    int a, g, s, isg, tmp;
    g = (t - 2) / 3;
    s = (t - 2) % 3;
    if (g >= 0 && g < 10) isg = 1;
    else isg = 0;
    if (k == 1 && (isg && s > 0)) {
        a = g_sintab_param3 - g_view_group_dir[g];
        a /= 8;
        a += g_party_facing;
        a = a - 0xb4 + ((struct OB *)g_fixtures)[g_view_group_fixture[g]].face * 0x2d;
    } else {
        a = g_sintab_param3 - e->f0;
        a /= 8;
        a += g_party_facing;
        a = a - 0xb4 + o->face * 0x2d;
    }
    if (k == 1 && (isg && s == 0)) g_view_group_dir[g] = e->f0;
    if (nf == 0x10) {
        a += 0x16;
        a -= 16 / nf * 0xb;
        while (a >= 0x168) a += -0x168;
        while (a < 0) a += 0x168;
        a = a * 10 / 0xe1 % 16;
        if (k == 1 && fixture_type_is_two_layer(t)) {
            if (a < 8) e->h += a % 8;
            else e->h += 7 - a % 8;
        } else e->h += a % 8;
    } else if (nf == 2) {
        a += 0x16;
        while (a >= 0x168) a += -0x168;
        while (a < 0) a += 0x168;
        a = a / 0x2d % 8;
        e->h += a % 2;
    } else {
        a += 0x2c;
        a -= 8 / nf * 0x16;
        while (a >= 0x168) a += -0x168;
        while (a < 0) a += 0x168;
        a = a / 0x2d % 8;
        if (o->st == 1 || o->st == 2) {
            if (k != 0 || o->type != 0x21) {
                tmp = a / (8 / nf) % 5;
                tmp %= 3;
                e->h += tmp;
            }
        } else if (!o->st) e->h += a / (8 / nf);
    }
    e->h += g_view_sprite_base[k];
}
#undef o
#undef e
#undef o
#undef e

struct OC { int row, col; unsigned char unk_8, unk_9, unk_a; unsigned char fb0 : 1, dead : 1, big : 1, tab : 1, fb4 : 4; unsigned short cell, type; short timer, w12; unsigned short unk_bit0 : 1, st : 2, face : 3, fr : 3, b9 : 5, top : 2; };
#pragma pack(1)
struct TY { unsigned char p0[0x14]; unsigned short w14; unsigned char p16[2]; unsigned char f18, f19, f1a, f1b, f1c; unsigned char p1d[0xa]; unsigned short w27; unsigned char tab[0x1c]; };
#pragma pack()
/* the module declares g_monster_types as void * (cast view, recipe 29) */
#define g_monster_types (*(struct TY **)&g_monster_types)
extern short g_view_sprite_base[4];
int rand(void); void srand(unsigned); extern unsigned pf_ticks(void);
/* view_collect_monsters @ 0003b6d0: put the visible creatures into draw list slot n onwards (frame from type, state and animation), return the next free slot */
int view_collect_monsters(int n)
{
    int z, i; unsigned char *q; struct DE *e; struct OC *o; struct TY *ty;
    z = 0;
    for (i = 0; i < B00075618_b1.n_monsters; i++) {
        if (((struct OC *)g_monsters)[i].dead) continue;
        e = (struct DE *)((char *)g_view_draw_list + g_draw_page * 0x2260) + n;
        o = (struct OC *)g_monsters + i;
        ty = g_monster_types + o->type;
        if (g_level_map[o->cell].seen) {
            if (o->dead) continue;
            e->h = ty->w14;
            if (o->type == 8) {
                if (o->top == 3) e->h += (o->fr + 0xc);
                else switch (o->st) {
                case 3:
                    e->h += (((unsigned)rand() * 2 >> 15) + 0xa);
                    break;
                case 1:
                case 2:
                    e->h += (o->top * 2 + 4 + (o->st - 1));
                    break;
                case 0:
                    e->h += o->fr;
                    break;
                }
            } else if (o->st == 3) {
                e->h += ty->f19 * ty->f18;
                srand(i);
                e->h += ((unsigned)rand() * 2 >> 15) * (ty->f1a + 1);
                e->h += ty->f1a;
                e->h += g_view_sprite_base[0];
                srand(pf_ticks());
            } else if (o->st) {
                e->h += ty->f19 * ty->f18;
                e->h += (ty->f1a + ty->f1c) * (o->st - 1);
            } else if (o->tab) {
                q = ty->tab;
                e->h += q[o->fr] * ty->f18;
            } else if (o->big) {
                if (o->type == 0x51) e->h += (ty->f19 * o->top + o->fr);
                else e->h += ty->f18 * o->fr;
            } else e->h += ty->f18 * o->fr;
            view_project_point(o->row, o->col, e, &e->dist);
            e->f0e = 0;
            e->f10 = 0;
            e->f12 = 0;
            e->f14 = 0;
            if (e->dist > g_view_fog_limit) {
                e->f0e = 0;
                e->f10 = 0;
                e->f12 = 0;
                e->f14 = 0;
                e->f0c = ty->w27;
                if (e->dist != 0) {
                    if (n != 400) n++;
                    if (o->st != 3) view_pick_sprite_frame(o, e, 0, o->type, ty->f18);
                    if (ty->f1b) view_add_light_source(ty->f1b, o->cell);
                    e->kind = 0;
                    e->idx = i;
                    e->dist += 0x7d00;
                    view_sprite_screen_box(e, 0x28);
                    e->f12 += 0x20;
                    e->f14 += 0x20;
                    e->dist -= 0x7d00;
                }
            }
        }
    }
    return n;
}
#undef g_monster_types

int view_collect_fixtures(int n)
{
    int i; struct DE *e; struct MO *o;
    for (i = 0; i < B00075618_b1.n_fixtures; i++) {
        e = (struct DE *)((char *)g_view_draw_list + g_draw_page * 0x2260) + n;
        o = g_fixtures + i;
        if (g_level_map[o->cell].seen) {
            e->h = g_fixture_types[o->type * 7 + 4] * o->frame;
            e->h += *(unsigned short *)(g_fixture_types + o->type * 7);
            e->f0c = 0;
            view_project_point(o->row, o->col, e, &e->dist);
            e->f0e = 0;
            e->f10 = 0;
            e->f12 = 0;
            e->f14 = 0;
            if (e->dist != 0 && e->dist > g_view_fog_limit) {
                if (fixture_type_is_clickable(o->type)) {
                    e->dist += 0x7d00;
                    view_sprite_screen_box(e, 0x28);
                    e->f12 += 0x20;
                    e->f14 += 0x20;
                    e->dist -= 0x7d00;
                }
                if (n != 400) n++;
                view_pick_sprite_frame(o, e, 1, o->type, g_fixture_types[o->type * 7 + 4]);
                if (g_fixture_types[o->type * 7 + 6]) view_add_light_source(g_fixture_types[o->type * 7 + 6], o->cell);
                e->kind = 1;
                e->idx = i;
            }
        }
    }
    return n;
}

/* view_collect_floor_items @ 0003bdf4: add the visible items lying on the floor to the draw list from entry n on; returns the next free entry; debug-info module */
struct DEI { short f0; unsigned short dist; short h, idx, kind, fa, f0c, f0e, f10, f12, f14; };
struct MOI { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, item; short timer, w12; unsigned short lo : 6, frame : 3, rest : 7; };
extern struct MOI g_floor_items[];
 
int view_collect_floor_items(int n)
{
    int i; struct DEI *e; struct MOI *o;
    for (i = 0; i < B00075618_b1.n_floor_items; i++) {
        e = (struct DEI *)((char *)g_view_draw_list + g_draw_page * 0x2260) + n;
        o = g_floor_items + i;
        if (g_level_map[o->cell].seen) {
            e->h = ((unsigned char *)g_item_types)[o->item * 0x41 + 0x2a] * o->frame;
            e->h += *(short *)(((unsigned char *)g_item_types) + o->item * 0x41 + 0x28);
            e->f0c = 0;
            view_project_point(o->row, o->col, e, &e->dist);
            e->f0e = 0;
            e->f10 = 0;
            e->f12 = 0;
            e->f14 = 0;
            if (e->dist != 0 && e->dist > g_view_fog_limit) {
                if (n != 400) n++;
                view_pick_sprite_frame(o, e, 2, o->item, ((unsigned char *)g_item_types)[o->item * 0x41 + 0x2a]);
                if (((unsigned char *)g_item_types)[o->item * 0x41 + 0x2b]) view_add_light_source(((unsigned char *)g_item_types)[o->item * 0x41 + 0x2b], o->cell);
                e->kind = 2;
                e->idx = i;
                e->dist += 0x7d00;
                view_sprite_screen_box(e, 0x28);
                e->f12 += 0x20;
                e->f14 += 0x20;
                e->dist -= 0x7d00;
            }
        }
    }
    return n;
}

/* view_collect_missiles @ 0003bfec: add the visible projectiles to the draw list from entry n on (flames flicker); returns the next free entry; debug-info module */
extern struct MO g_missiles[];
extern int g_missile_count; extern unsigned char *g_missile_types;
int view_collect_missiles(int n)
{
    int i; struct DE *e; struct MO *o;
    for (i = 0; i < g_missile_count; i++) {
        e = (struct DE *)((char *)g_view_draw_list + g_draw_page * 0x2260) + n;
        o = g_missiles + i;
        if (g_level_map[o->cell].seen) {
            e->h = g_missile_types[o->type * 7 + 4] * o->frame;
            e->h += *(unsigned short *)(g_missile_types + o->type * 7);
            e->f0c = 0;
            view_project_point(o->row, o->col, e, &e->dist);
            if (e->dist != 0 && e->dist > g_view_fog_limit) {
                if (n != 400) n++;
                view_pick_sprite_frame(o, e, 3, o->type, g_missile_types[o->type * 7 + 4]);
                if (o->type == 0 || o->type == 3 || o->type == 4 || o->type == 7) {
                    if (e->h == *(unsigned short *)(g_missile_types + o->type * 7) + 4 + g_view_missile_base) {
                        if ((int)((unsigned)rand() * 10 >> 15) > 5) e->h = *(unsigned short *)(g_missile_types + o->type * 7) + 8 + g_view_missile_base + ((unsigned)rand() * 2 >> 15);
                    }
                }
                if (g_missile_types[o->type * 7 + 6]) view_add_light_source(g_missile_types[o->type * 7 + 6], o->cell);
                e->kind = 3;
                e->idx = i;
            }
        }
    }
    return n;
}

/* view_label_row @ 0003c230: screen x of a creature label for distance d (only inlined, the copy stays) */
int view_label_row(int d)
{
    int r;
    d /= 2;
    r = 0x84 - d / 2 + d / 8;
    r += d / 2;
    return r;
}

struct DE5 { unsigned short f0, dist, h, idx, kind, fa, f0c, f0e, f10, f12, f14; };
struct O5 { int row, col; unsigned char f80 : 3, glow : 1, f84 : 4; unsigned char unk_9, unk_a, fb; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
struct IT5 { unsigned char f0; unsigned char b0 : 1, big : 1, b2 : 6; unsigned char rest[0x14]; };
struct TY5 { unsigned char pad[0x31]; unsigned char nolabel : 1, b1 : 7; unsigned char rest[0x13]; };
#define g_floor_item0_state ((struct IT5 *)((char *)&g_floor_items + 20)) /* STANDIN: view, g_floor_items + 0x14 */
 extern char *g_res_base_hud; extern short g_detect_undead_count, g_detect_enemies_count;
extern void *memset(void *, int, unsigned);
extern void view_draw_walls(void), gfx_get_clip(int *), gfx_set_clip(int, int, int, int), view_draw_scaled_sprite(int, int, int, int, int, int), gfx_draw_res_clip(int, int, int, int, int);
/* view_draw_sprites @ 0003c294: build and draw the 3-D view list: collect creatures, objects, items and missiles, then draw them farthest first (creature labels in the debug views) */
extern int view_collect_monsters(int);
void view_draw_sprites(void)
{
    int r[4] = { 0 };
    int best, k, bi; struct DE5 *e; int j;
    memset((char *)g_view_draw_list + g_draw_page * 0x2260, 0, 0x1130);
    g_view_draw_count[g_draw_page] = 0;
    g_view_draw_count[g_draw_page] = view_collect_monsters(g_view_draw_count[g_draw_page]);
    g_view_draw_count[g_draw_page] = view_collect_fixtures(g_view_draw_count[g_draw_page]);
    g_view_draw_count[g_draw_page] = view_collect_floor_items(g_view_draw_count[g_draw_page]);
    g_view_draw_count[g_draw_page] = view_collect_missiles(g_view_draw_count[g_draw_page]);
    view_draw_walls();
    if (g_view_draw_count[g_draw_page]) {
        if (g_detect_undead_count || g_detect_enemies_count) {
            gfx_get_clip(r);
            gfx_set_clip(4, 0x20, 0x103, 0x11f);
        }
        for (k = 0; k < g_view_draw_count[g_draw_page]; k++) {
            best = 0x7d00;
            j = 0;
            e = (struct DE5 *)((char *)g_view_draw_list + g_draw_page * 0x2260);
            while (j < g_view_draw_count[g_draw_page]) {
                if (e->dist < best) {
                    best = e->dist;
                    bi = j;
                }
                j++;
                e = (struct DE5 *)((char *)g_view_draw_list + g_draw_page * 0x2260) + j;
            }
            e = (struct DE5 *)((char *)g_view_draw_list + g_draw_page * 0x2260) + bi;
            if (e->kind == 0 && g_monsters[e->idx].type == 8) {
                view_draw_scaled_sprite(e->f0, e->h + 0x12, (e->dist * 0x78 + 0x6c) / 0xd8, e->f0c, 0x58, e->dist);
                view_draw_scaled_sprite(e->f0, e->h, (e->dist * 0x78 + 0x6c) / 0xd8, e->f0c, 0, e->dist);
            } else {
                if (e->kind == 1) {
                    if (fixture_type_is_two_layer(g_fixtures[e->idx].type)) view_draw_scaled_sprite(e->f0, e->h + 8, e->dist, e->f0c, 0x58, e->dist);
                }
                if (e->kind == 2) {
                    if (g_floor_item0_state[e->idx].big) view_draw_scaled_sprite(e->f0, e->h, e->dist, e->f0c, 0x3c, e->dist);
                    else view_draw_scaled_sprite(e->f0, e->h, e->dist, e->f0c, 0, e->dist);
                } else view_draw_scaled_sprite(e->f0, e->h, e->dist, e->f0c, 0, e->dist);
            }
            if (e->kind == 0) {
                if (((struct O5 *)g_monsters)[e->idx].glow) view_draw_scaled_sprite(e->f0, g_view_missile_base + 0x41, e->dist, e->f0c, 0, e->dist);
            }
            if (g_detect_undead_count || g_detect_enemies_count) if (e->kind == 0) if (g_monsters[e->idx].type < 0x22) if (g_detect_enemies_count || !((struct TY5 *)g_monster_types)[g_monsters[e->idx].type].nolabel)
                gfx_draw_res_clip(0, view_label_row(e->dist), e->f0 + 0x18, (int)(g_res_base_hud + 0x48), 0);
            e->fa = k;
            e->dist += 0x7d00;
        }
        if (g_detect_undead_count || g_detect_enemies_count) gfx_set_clip(r[0], r[2], r[1], r[3]);
    }
}

/* ---- module data _DATA 0005f038-0005f040 (docs/data/dataown.CODE2.csv: certain (ref; some shared)), generated by tools/data2c.py */
unsigned short g_view_draw_count[2] = { 0 };
short g_detect_undead_count = 0;
short g_detect_enemies_count = 0;
/* ---- end of module data _DATA */
