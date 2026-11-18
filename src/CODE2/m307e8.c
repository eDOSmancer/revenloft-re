#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
#include "records.h"
short g_move_intent_b;
short g_move_intent_a;
int g_res_base_textures;
int g_monster_type_count;
int g_missile_type_count;
int g_res_base_view_pics;
int g_item_type_count;
int g_res_base_portraits;
int g_fixture_type_count;
char *g_res_base_hud;
int g_res_base_item_icons[1];
int g_snd_base_combat;
char *g_snd_base_ui;
int g_res_base_dialogue;
int g_snd_base_script;
char *g_shade_table;
int g_snd_base_monster;
int g_snd_base_world;
struct level_header B00075618_b1;
int g_snd_base_dialogue;
int g_ray_aux_offset;
int g_view_scale;
int g_ray_step_c;
int g_ray_step_b;
int g_ray_step_a;
int g_view_sin;
int g_view_cos;
int g_ray_origin_x;
int g_ray_y;
int g_ray_origin_y;
int g_ray_x;
int g_ray_column_base;
int g_view_param_a;
unsigned char *g_fixture_types;
struct IT *g_item_types;
unsigned char g_party_y[4];
unsigned char g_party_x[4];
struct placed_object g_missiles[150];
int g_ray_aux_y;
int g_ray_aux_x;
struct placed_object g_fixtures[450];   /* doors and fixtures; 0x7223a ... 0x7224c are members of record 0 (docs/TYPES.md) */
void *g_missile_types;
char *g_monster_types;
int g_msgline_saved_rect;
int g_unused_72228;   /* no code references it */
int g_text_fd;
int g_ray_max_depth;
/* BSS end */
extern unsigned char g_party_y[4];
extern unsigned char g_party_x[4];
/* Module: mon_grid_step_vector, mon_snap_to_grid, interact_toggle_step_mode, door_play_sound, door_anim_step, door_try_toggle, interact_lock_key_pickable,
   party_find_thief, interact_click_lock, interact_click_switch, hud_click_member, hud_click_hand, floor_item_take, story_check_seed_puzzle,
   floor_item_drop, interact_talk_npc, interact_greet_npc, view_sprite_screen_box, ui_show_picture, fixture_show_picture, story_gather_relics_scene,
   interact_click_sprites, interact_wall_hit_far, interact_click, ui_click_push, ui_click_flush, ui_click_dispatch */
/* names inside g_time_of_day (tools/dataview.py): views of the object its module defines */
#define g_time_of_day_hi (*(short *)((char *)&g_time_of_day + 0x2))
/* names inside g_container_types (tools/dataview.py): views of the object its module defines */
#define g_container_type0_kind ((unsigned char *)((char *)g_container_types + 0x4))
/* names inside g_msg_inventory_full (tools/dataview.py): views of the object its module defines */
#define g_msg_you_pick_up (*(char * *)((char *)&g_msg_inventory_full + 0x4))
/* ---- from build/var/mod/parts/p307e8.c */
/* mon_grid_step_vector and story_check_seed_puzzle in one file (round 62 lane Z): story_check_seed_puzzle's auto initialiser cell[8] is module 0x307e8's lead data at 0x307e0 (ahead of the first function of the object); replaces src/CODE2/f307e8.c and src/CODE2/f31880.c, supersedes asmfb/w307d1.asm */
/* mon_grid_step_vector @ 000307e8: facing angle of a map entity (3-bit direction field) */
extern void move_step_vector(int, int, int, int);
struct ENT { unsigned short f0 : 3, dir : 3, rest : 10; };
extern char g_monsters[];
#define g_monster0_facing (*(struct ENT *)((char *)&g_monsters + 20)) /* STANDIN: view, g_monsters + 0x14 */

#define ENT(i) ((struct ENT *)((char *)&g_monster0_facing + (i) * 0x16))
void mon_grid_step_vector(int i, int turn, int c, int d)
{
    int t = 0;
    int ang = ((8 - ENT(i)->dir + 4 + turn) & 7) * 45;
    if (ang >= 360) ang -= 360;
    move_step_vector(d, c, t, ang);
}

#undef ENT
/* ---- from build/var/mod/parts/p30850.c */
extern void mon_grid_step_vector(int i, int turn, int c, int d); /* module prototype */
/* mon_snap_to_grid @ 00030850: monster wander pass: centre every active wanderer in its cell (keeping its facing), then try a random step for each */
#include "world.h"
#define mon_grid_step_vector ((void (*)(int, unsigned, int *, int *))mon_grid_step_vector)

extern int mon_type_is_hostile(int); extern short move_can_stand_at(int, int, int); extern void mon_respawn_random_cell(int);
 extern char g_monsters[];
#define EF(k) (*(int *)(g_monsters + (k) * 0x16 + 0xb))
#define EID(k) (*(unsigned short *)(g_monsters + (k) * 0x16 + 0xe))
#define EX(k) (*(int *)(g_monsters + (k) * 0x16))
#define EY(k) (*(int *)(g_monsters + (k) * 0x16 + 4))
struct DIR { unsigned short lo : 3, dir : 3, hi : 10; };
#define ED(k) (*(struct DIR *)(g_monsters + (k) * 0x16 + 0x14))
void mon_snap_to_grid(void)
{
    int k, x, y;
    for (k = 0; k < B00075618_b1.n_monsters; k++) {
        if (EF(k) & 2) continue;
        if (!mon_type_is_hostile(EID(k))) continue;
        *(short *)(g_monsters + k * 0x16) = 0x8000;
        *(short *)(g_monsters + k * 0x16 + 4) = 0x8000;
        ED(k).dir &= 6;
    }
    for (k = 0; k < B00075618_b1.n_monsters; k++) {
        if (EF(k) & 2) continue;
        if (!mon_type_is_hostile(EID(k))) continue;
        x = EX(k);
        y = EY(k);
        if (move_can_stand_at(x, y, k) == 0) {
            mon_grid_step_vector(k, (unsigned)(rand() * 8) >> 15, &x, &y);
            x += EX(k);
            y += EY(k);
            if (move_can_stand_at(x, y, k) == 0) { mon_respawn_random_cell(k); continue; }
        }
        EX(k) = x;
        EY(k) = y;
    }
}

#undef mon_grid_step_vector
#undef EF
#undef EID
#undef EX
#undef EY
#undef ED
/* ---- from build/var/mod/parts/p30994.c */
extern void mon_snap_to_grid(void); /* module prototype */
/* interact_toggle_step_mode @ 00030994: toggle stepping mode */
extern void hud_msg_post(char *);
#define g_party_x (*(short *)((char *)&g_party_x)) /* STANDIN: the first bytes of the object */
#define g_party_y (*(short *)((char *)&g_party_y)) /* STANDIN: the first bytes of the object */
extern unsigned char g_opt_step_movement; extern int g_party_facing;  extern char *g_msg_stepping_on, *g_msg_stepping_off;
void interact_toggle_step_mode(void)
{
    g_opt_step_movement ^= 1;
    if (g_opt_step_movement) {
        g_party_facing = (((g_party_facing / 45 + 1) % 8) / 2) * 90;
        g_party_x = 0x8000;
        g_party_y = 0x8000;
        mon_snap_to_grid();
    }
    if (g_opt_step_movement) hud_msg_post(g_msg_stepping_on);
    else hud_msg_post(g_msg_stepping_off);
}

/* ---- from build/var/mod/parts/p30a24.c */
/* MATCH (round 36, real 10.0a trace + DOSBox match.py alone and modmerge 0x307e8 19 -> 20/27): the cell sum assigned to type first and type reused for the t0 lookup, as the sibling interact_click_switch writes `id = o->x + W * o->y; id = t0[cell[id] & 0x3f];` (type's web then starts at the sum, which takes ECX); that left a pure pass-1 tie (abs temps t10/t11, t14/t15 and the setg index t27/dist at 46/48 savings) that a replay showed flips with one conflict node fewer; `snd += g_snd_base_world;` before the first call (recipe 105, same add edi,[DAT]) is that node. */
/* Round 31 (real 10.0a, module m307e8 -oa, 48 compiles): a named cell variable placed before, between or after the two abs lines x both abs operand orders x four sum orders: best 3 lines (unchanged); the product still receives the sum. */
/* Round 29 (real 10.0a, module m307e8 -oa, 35 compiles): 3 lines; the sum takes the product's register (add edx,ebx) where the original adds the product into e[5]'s (movzx ecx,e[5]; add ecx,edx). Tried: 16 operand orders / pointer forms of the cell index, casts on e[5], on the product and on the index, (e[5] & 0xff), *(e + 5), the cell in a named variable (type, k, v, dist, vol, snd; 64-80 lines). The split oracle (docs/data/splitoracle.CODE2.csv) changes nothing. */
/* NEAR MISS (round 22): 6 lines in module 0x307e8 (was 10). First difference was the cell product: the original loads the map width first and multiplies into its register (`imul edx, ebx` with W in edx), i.e. `B00075618_b1.width * e[4]` (left operand W; with the LEV member the operand order of round 19 no longer gives it). Left (also tried c = e[5]; c += W * e[4]: 177 lines; the party y as the cast view ((short *)&g_party_y)[1] as in automap_find_monster_at/missile_play_sound: 8, with e[4] * W 12): the sum e[5] + product goes to the product's register (edx) here, to e[5]'s (ecx) in the original - a register choice of the sum temp; `W * e[4] + e[5]` is worse (8), the scalar short W (as in module 0x2af90) is worse (10). 3 real compiles. Round 27 (gate STRUCTURE, so no trace; 12 real in module): original block - edx=party x, eax=e[4]-x abs -> [esp]; same for y -> [esp+4] (eax stays live to the compare); edx=W, ebx=e[4], imul edx,ebx; ecx=e[5], add ecx,edx (sum in e[5]'s register, which then carries the t0 index and type). Tested: (unsigned)e[5], parenthesised product, the cell as a bit-field view .lo, *(g_level_map + ...): no change (6); the cell in a named variable (type, dist, k, v, vol, snd reused): the sum goes to ecx as in the original, but the abs operands and the d[] index swap registers (177, +4 bytes). Most likely untested cause: the abs() parts written differently so that the named cell variable keeps them (e.g. differences in variables before abs), or a cell helper the original expanded (-oe parameter copies). */
/* [2026-11-09: declaration order from an automatic sweep, 6 diff lines] */
/* NEAR MISS 284/284 with -oa, 4 instr: with "e[5] + e[4] * W" the product matches; left: e[5] is loaded into ebx (orig ecx, then add ecx,edx) and the d[] index byte goes through ebp (orig eax). Index local, casts, d[0] < d[1] do not change it */
/* door_play_sound @ 00030a24: play entity e's ambient sound, its volume falling off with the distance to the party */
#include <stdlib.h>
#include "world.h"
extern void snd_sfx_queue(int, int, int, int), snd_sfx_queue_pan_stub(int, int, unsigned char);
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */
extern short g_door_sound_table[]; extern unsigned short g_level_map[]; extern int g_snd_base_world;
void door_play_sound(unsigned char *e)
{
    int dist; int v; int d[2]; int type; int k; int vol; int snd;
    { extern int g_view_param_a, g_ray_column_base; int d; d = g_view_param_a; d = g_ray_column_base; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes the party cell words 0x755d2 / 0x755d6 had as globals of their own (they are views of the position ints) */
    d[0] = abs(e[4] - g_party_row);
    d[1] = abs(e[5] - g_party_col);
    type = e[5] + B00075618_b1.width * e[4];
    type = B00075618_b1.wall_tex0[g_level_map[type] & 0x3f];
    dist = d[d[1] > d[0]];
    v = 0x40 - dist * 8;
    vol = ((unsigned short)v * 0xff + 0x20) / 0x40;
    if (v > 0) {
        snd = 0xe;
        for (k = 0; k < 0x22; k++) if (g_door_sound_table[k * 2] == type) break;
        if (k != 0x22) snd = g_door_sound_table[k * 2 + 1];
        if ((e[6] == 0 || e[6] == 8) && e[7]) {
            snd += g_snd_base_world;
            snd_sfx_queue(snd, vol, 0, dist);
        } else snd_sfx_queue_pan_stub(g_snd_base_world + snd, 0, vol);
    }
}

/* ---- from build/var/mod/parts/p30b40.c */
/* door_anim_step @ 00030b40: advance the animation counters of all map objects (-oa module; the object scans are goto loops, which stay top-tested) */
#include "world.h"
extern unsigned char g_doors_moving;  extern unsigned char *g_level_col_doors[];
void door_anim_step(void)
{
    int x2, x1, off;
    if (g_doors_moving) {
        for (x1 = 0; x1 < B00075618_b1.width; x1++) {
            if (g_level_col_doors[x1]) {
                off = 0;
            l1: if (g_level_col_doors[x1][off] != 0) {
                    unsigned char *p = g_level_col_doors[x1] + off;
                    if (p[7]) {
                        p[6] += p[7];
                        if (p[6] == 0 || p[6] == 8) { g_doors_moving--; p[7] = 0; }
                    }
                    off += 10;
                    goto l1;
                }
            }
        }
        if (g_doors_moving == 0) {
            for (x2 = 0; x2 < B00075618_b1.width; x2++) {
                if (g_level_col_doors[x2]) {
                    off = 0;
                l2: if (g_level_col_doors[x2][off] != 0) {
                        unsigned char *p = g_level_col_doors[x2] + off;
                        if (p[6] != 8) p[6] = 0;
                        off += 10;
                        goto l2;
                    }
                }
            }
        }
    }
}

/* ---- from build/var/mod/parts/p30c0c.c */
extern void door_play_sound(unsigned char *e); /* module prototype */
/* door_try_toggle @ 00030c0c: start the open/close animation of a door object if the way is clear (2-bit mode bitfield compared as a byte; -oa) */
union FIX { int v; struct { short lo, hi; } h; };
extern int move_hits_monster(unsigned, unsigned, int), move_point_in_hostile(unsigned, unsigned, int), move_point_near_party(unsigned, unsigned); 
extern unsigned char g_doors_moving;
struct DB { unsigned char mode:2, rest:6; };
int door_try_toggle(int x, int y, unsigned char *obj)
{
    union FIX b, a;
    if ((*(int *)(obj + 1) & 4) && !(*(int *)(obj + 1) & 0x40) && obj[7] == 0) {
        a.h.hi = y; a.h.lo = 0x8000;
        b.h.hi = x; b.h.lo = 0x8000;
        if (move_hits_monster(a.v, b.v, -1) == 0) {
            if (move_point_in_hostile(a.v, b.v, -1) == 0) {
                if (move_point_near_party(a.v, b.v) == 0) {
                    if (((struct DB *)(obj + 1))->mode == 1) {
                        if (obj[6] == 0) obj[7] = 1;
                        else { obj[7] = 0xff; obj[6] = 8; }
                        g_doors_moving++;
                        door_play_sound(obj);
                        return 1;
                    }
                    if (((struct DB *)(obj + 1))->mode == 2) {
                        g_doors_moving++;
                        obj[7] = 0xff;
                        door_play_sound(obj);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* ---- from build/var/mod/parts/p30cf4.c */
/* interact_lock_key_pickable @ 00030cf4: is monster type k one of the undead kinds */
int interact_lock_key_pickable(int k)
{
    if (k == 0x6a) return 1;
    if (k == 0x90) return 1;
    if (k == 0x91) return 1;
    if (k == 0x95) return 1;
    if (k == 0x97) return 1;
    if (k == 0x9a) return 1;
    if (k == 0x9c) return 1;
    if (k == 0xa1) return 1;
    if (k == 0xa2) return 1;
    if (k == 0xa3) return 1;
    return 0;
}

/* ---- from build/var/mod/parts/p30d7c.c */
/* party_find_thief @ 00030d7c: find the first party member holding a level-5 class */
extern unsigned char g_party[];
#define g_member0_flags (*(unsigned short *)((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */

#define CB(off, o) (*(signed char *)((char *)&g_member0_flags + (off) + (o)))
#define CW(off, o) (*(short *)((char *)&g_member0_flags + (off) + (o)))
void party_find_thief(int *w, int *lvl)
{
    int k; int *who = w; int off; int *l = lvl;
    for (k = 0, off = 0; off < 0x920; off += 0x248, k++) {
        if ((*(unsigned short *)((char *)&g_member0_flags + off) & 0xf240) == 0) {
            if (CB(off, 5) == 5) { *who = k; *l = CW(off, 0x10); return; }
            if (CB(off, 6) == 5) { *who = k; *l = CW(off, 0x12); return; }
            if (CB(off, 7) == 5) { *who = k; *l = CW(off, 0x14); return; }
        }
    }
    *who = -1;
    *l = -1;
}

#undef CB
#undef CW
/* ---- from build/var/mod/parts/p30e08.c */
extern int interact_lock_key_pickable(int k); /* module prototype */
extern void party_find_thief(int *w, int *lvl); /* module prototype */
/* MATCH (round 47, module 0x307e8 -oa): (1) the thieves-tools branch is one if / else-if nest that falls to a single `return 1;` (no return after each g_pending_story_event store, no goto r3f): the compiler duplicates the short return tail itself, and `mov eax,1` then comes from the join block, so it stays behind the `add esp,8` of the cursor_set_held_item call as in the original (written in each arm it was scheduled ahead of it); (2) declaration order `k, pick, r, skill` re-climbed for that form (all 24 orders: x in edi, y in its slot); (3) `== 0x32U` reloads the held item for the != -1 test (recipe 82, TODO types). Earlier notes: rounds 23 / 41. */
/* interact_click_lock @ 00030e08: click (x, y) on locked object obj of entity e: inside its lock area, pick the lock (thieves' tools, item 0x32) or try the held key; 1 when handled */
#include "dice.h"
 extern int item_container_holds(short, short); extern void cursor_set_held_item(short, unsigned char), snd_sfx_queue(int, int, int, int), script_run_trigger(int);
extern short g_held_item, g_lock_wall_types[]; extern int g_pending_story_event, g_snd_base_world;
int interact_click_lock(int x, int y, int obj, unsigned char *e)
{
    int k, pick, r, skill;
    if (!(*(int *)e & 0x400)) goto fail;
    if (obj == 0x15b) {
        if (x < 0x12 || x > 0x33 || y < 0x15) goto fail;
        if (y <= 0x29) goto use;
        goto fail;
    } else if (obj == 0x182) {
        if (x < 0x26 || x > 0x42 || y < 0x17) goto fail;
        if (y <= 0x29) goto use;
        return 0;
    } else if (obj == 0x18b) {
        if (x < 0x1c || x > 0x35 || y < 0x19) goto fail;
        if (y <= 0x29) goto use;
        return 0;
    } else {
        for (k = 0; g_lock_wall_types[k] != -1; k++) {
            if (g_lock_wall_types[k] == obj) {
                if (x < 0x1d || x > 0x35 || y < 0x1d) goto fail;
                if (y > 0x28) return 0;
                break;
            }
        }
        if (g_lock_wall_types[k] == -1) goto fail;
    }
use:
    if (g_held_item == 0x32U) { /* TODO types: the unsigned constant (another CONVERT than the != -1 test's) keeps the original's reload of the held item, recipe 82 */
        if (interact_lock_key_pickable(e[6])) {
            party_find_thief(&pick, &skill);
            if (pick != -1) {
                r = FUN_0002c328(1, 0x14, 0, 0);
                skill += 3;
                if (r != 0x14 && r >= skill) {
                    snd_sfx_queue(g_snd_base_world + 6, 0xff, 1, 2);
                    script_run_trigger((signed char)e[2]);
                    e[1] &= 0xfb;
                } else if (FUN_0002c328(1, 0x14, 0, 0) <= 2) {
                    cursor_set_held_item(-1, 0);
                    g_pending_story_event = 0x41;
                } else g_pending_story_event = 0x40;
            } else if (FUN_0002c328(1, 0x14, 0, 0) <= 2) {
                cursor_set_held_item(-1, 0);
                g_pending_story_event = 0x41;
            } else g_pending_story_event = 0x40;
        } else g_pending_story_event = 0x3f;
        return 1;
    }
    if (g_held_item != -1) {
        if (item_container_holds(g_held_item, e[6])) {
            snd_sfx_queue(g_snd_base_world + 6, 0xff, 1, 2);
            script_run_trigger((signed char)e[2]);
            e[1] &= 0xfb;
        } else {
            g_pending_story_event = 0x3e;
        }
    }
    return 1;
fail:
    return 0;
}

/* ---- from build/var/mod/parts/p310b0.c */
/* interact_click_switch @ 000310b0: use a key/lever object on the door in front: toggles its state and plays the sound */
#include "world.h"
struct OBJ { unsigned char b0; unsigned char dir : 2, flag4 : 1, rest : 5; signed char snd; unsigned char b3, y, x; };
extern void snd_sfx_queue(int, int, int, int), script_run_trigger(int);
extern unsigned short g_switch_hit_table; extern unsigned char g_switch_hit_v0, g_switch_hit_v1, g_switch_hit_u0, g_switch_hit_u1; extern short g_switch_sound_table, g_switch_sound_table_e0; extern unsigned short g_level_map[]; extern int g_snd_base_world;
int interact_click_switch(int a, int b, unsigned c, struct OBJ *o)
{
    int k; int off; int j; int v; int id; int idx; unsigned t;
    if (!o->flag4) goto fail;
    for (k = 0, off = 0; (t = *(unsigned short *)((char *)&g_switch_hit_table + off)) != 0xffffffff; off += 6, k++) {
        if (c == t || c == t + 1) {
            idx = k * 6;
            if (a < (&g_switch_hit_v0)[idx]) goto fail;
            if ((&g_switch_hit_v1)[idx] < a) goto fail;
            if (b < (&g_switch_hit_u0)[idx]) goto fail;
            if ((&g_switch_hit_u1)[idx] >= b) break;
            goto fail;
        }
    }
    if (*(unsigned short *)((char *)&g_switch_hit_table + k * 6) == 0xffffffff) goto fail;
    id = o->x + B00075618_b1.width * o->y;
    id = B00075618_b1.wall_tex0[g_level_map[id] & 0x3f];
    v = 3;
    for (j = 0, off = 0; off < 0x44; j++, off += 4) {
        if (*(short *)((char *)&g_switch_sound_table + off) == id) break;
    }
    if (j != 0x11) v = *(short *)((char *)&g_switch_sound_table_e0 + j * 4);
    o->dir ^= 1;
    snd_sfx_queue(v + g_snd_base_world, 0xff, 1, 2);
    script_run_trigger(o->snd);
    return 1;
fail:
    return 0;
}

/* ---- from build/var/mod/parts/p311d8.c */
/* hud_click_member @ 000311d8: drop the held item on party member m: into an open bag, into a quiver/holder in either hand, else into the first free pack slot (or complain); a plain click opens the sheet */
/* r69bp: module 0x307e8 -oa set (-3s -ox -oe -oa -ot -w0). Under -oa every scalar global is a zero-savings memory node
   in the pass-1 list; the four this function reads (the item-table pointer, the held item id / flags, the message pointer)
   are read as record members, so the list is the one of the plain compile, which gives the original registers. */
#include "world.h"
struct IP { unsigned char *p; };
#define ITEMP (((struct IP *)((char *)&B00075618_b1 - 0x40))->p) /* STANDIN: the item-table pointer g_item_types read through the level record B00075618_b1 (0x75618 - 0x40 = 0x755d8, same address and bytes): a record access is no -oa memory node, and the module keeps world.h's one declaration of g_item_types */
#include "records.h"
#define M000718f0_hO ((char *)&g_member0_flags)
#define cursor_set_held_item ((void (*)(int, unsigned char))cursor_set_held_item)
extern struct cursor_state g_cursor; /* STANDIN: held item g_held_item / g_held_item_flag as CURSOR members .id / .f - removes two -oa memory nodes */
#pragma pack(1)
struct BAG { unsigned char n, b1, b2, b3, kind; short *slots; char pad; };
#pragma pack()
extern void spellpanel_click(int, int, int), container_set_slot_identified(int, int, int), hud_msg_post(char *), inventory_loop(void);
extern unsigned char g_spellpanel_open[];
extern struct BAG g_container_types[];
struct FL { unsigned short x : 15, busy : 1; };
extern unsigned char g_party[];
#define g_member0_quiver ((char *)((char *)&g_party + 102)) /* STANDIN: view, g_party + 0x66 */
#define g_member0_hand0 ((char *)((char *)&g_party + 92)) /* STANDIN: view, g_party + 0x5c */
#define g_member0_hand1 ((char *)((char *)&g_party + 94)) /* STANDIN: view, g_party + 0x5e */
#define g_member0_inv ((char *)((char *)&g_party + 64)) /* STANDIN: view, g_party + 0x40 */

struct MSGQ { char *s; int q; }; extern struct MSGQ g_msg_inventory_full; /* STANDIN: message pointer as a record member - removes its -oa memory node */
#define RS(f) (*(short *)((f) + m * 0x248))
#define ITEM(i, o) ITEMP[(i) * 0x41 + (o)]
void hud_click_member(int m, int a, int b, int flags)
{
    int e, k, v, it, ok, slot;
    struct BAG *pk;
    if (g_spellpanel_open[m / 2]) {
        spellpanel_click(m / 2, a, b);
        return;
    }
    if (flags & 8) {
        it = g_cursor.held_item;
        if (it == -1) return;
        ok = 1;
        if (ITEM(it, 0x2f) == 0xf) {
            e = RS(g_member0_quiver);
            if (e != -1) {
                pk = &g_container_types[(signed char)ITEM(e, 0x31)];
                for (k = 0; k < pk->n; k++) {
                    v = pk->slots[k];
                    if (v == -1) {
                        pk->slots[k] = g_cursor.held_item;
                        container_set_slot_identified((signed char)ITEM(RS(g_member0_quiver), 0x31), k, g_cursor.held_identified);
                        cursor_set_held_item(v, 0);
                        ok = 0;
                        break;
                    }
                }
            }
        } else if (ITEM(it, 0x2f) == 0xd) {
            slot = -1;
            e = RS(g_member0_hand0);
            if (e != -1) {
                if (ITEM(e, 0x2f) == 1 && g_container_types[(signed char)ITEM(e, 0x31)].kind == 3) slot = 0;
                else e = -1;
            }
            if (e == -1) {
                e = RS(g_member0_hand1);
                if (e != -1) {
                    if (ITEM(e, 0x2f) == 1 && g_container_types[(signed char)ITEM(e, 0x31)].kind == 3) slot = 1;
                    else e = -1;
                }
            }
            if (e != -1) {
                pk = &g_container_types[(signed char)ITEM(*(short *)(g_member0_hand0 + slot * 2 + m * 0x248), 0x31)];
                for (k = 0; k < pk->n; k++) {
                    v = pk->slots[k];
                    if (v == -1) {
                        pk->slots[k] = g_cursor.held_item;
                        container_set_slot_identified((signed char)ITEM(*(short *)(g_member0_hand0 + slot * 2 + m * 0x248), 0x31), k, g_cursor.held_identified);
                        cursor_set_held_item(v, 0);
                        ok = 0;
                        break;
                    }
                }
            }
        }
        if (ok) {
            for (k = 0; k < 12; k++)
                if (*(short *)(g_member0_inv + m * 0x248 + k * 2) == -1) {
                    *(short *)(g_member0_inv + m * 0x248 + k * 2) = g_cursor.held_item;
                    cursor_set_held_item(-1, 0);
                    break;
                }
            if (k == 12) hud_msg_post(g_msg_inventory_full.s);
        }
    } else if (flags & 1) {
        if (!(*(unsigned short *)(M000718f0_hO + m * 0x248) & 0x8000)) inventory_loop();
    }
}

#undef M000718f0_hO
#undef cursor_set_held_item
#undef ITEMP
#undef RS
#undef ITEM
#pragma pack()
/* ---- from build/var/mod/parts/p314b8.c */
/* hud_click_hand: click on hand slot s of party member m: put the held item into the hand (shield / weapon icons redrawn, the ammunition readout of the second hand updated), or use the item in the hand */
/* r69bp: module 0x307e8 -oa set (-3s -ox -oe -oa -ot -w0): the held item and the item-table pointer read as record members
   (no -oa memory nodes), so the pass-1 list is the plain one, where the tt stand-in already gives the original registers. */
extern void gfx_set_draw_page(unsigned char), party_set_slot_identified(int, int, int), hud_draw_hand_button(int, int, int);
extern void gfx_page_copy_region(int, int, int, int, int), item_use_hand(int, int, int);
extern unsigned char party_slot_identified(int, int);
extern int member_hand_usable(int, int);
#define g_member0_ready_time ((char *)((char *)&g_party + 414)) /* STANDIN: view, g_party + 0x19e */

#include "records.h"
extern struct cursor_state g_cursor; /* STANDIN: held item g_held_item / g_held_item_flag as CURSOR members .id / .f - removes two -oa memory nodes */
extern int g_draw_page;
#include "world.h"
#define M000718f0_hO ((char *)&g_member0_flags)
#define cursor_set_held_item ((void (*)(short, int))cursor_set_held_item)
/* struct IP: defined above */
#define ITEMP (((struct IP *)((char *)&B00075618_b1 - 0x40))->p) /* STANDIN: the item-table pointer g_item_types read through the level record B00075618_b1 (0x75618 - 0x40 = 0x755d8, same address and bytes): a record access is no -oa memory node, and the module keeps world.h's one declaration of g_item_types */
extern signed char g_open_container[];

#define FL(m) (*(unsigned short *)(M000718f0_hO + (m) * 0x248))
#define HAND(m, s) (*(short *)(g_member0_hand0 + (m) * 0x248 + (s) * 2))
#define ITEM(i, o) ITEMP[(i) * 0x41 + (o)]
void hud_click_hand(int m, int s, int flags)
{
    int x, cls, id; unsigned it; int n, f, k;
    int tt; /* STANDIN: named temp for x (declared last: lowest local id) */
    if (FL(m) & 0x8000) return;
    if (flags & 8) {
        tt = m % 2 * 0x35 + 4 + m / 2 * 0xd3; /* STANDIN: x copied through tt: extra node, the (signed char)ITEM(n, 0x31) * 10 temp sorts ahead of the idiv EDX temp and takes ECX */
        x = tt;
        it = HAND(m, s);
        if (it >= 0x7e && it <= 0x86) return;
        n = g_cursor.held_item;
        f = g_cursor.held_identified;
        cls = ITEM(n, 0x2f);
        if (cls == 3 || cls == 4 || cls == 8 || cls == 6 || cls == 7 || cls == 5) return;
        gfx_set_draw_page(g_draw_page);
        k = s + 0xe;
        cursor_set_held_item(it, party_slot_identified(m, k));
        HAND(m, s) = n;
        party_set_slot_identified(m, k, f);
        *(int *)(g_member0_ready_time + m * 0x248 + s * 4) = 0;
        hud_draw_hand_button(m, s, -1);
        hud_draw_hand_button(m, s ^ 1, -1);
        gfx_page_copy_region(g_draw_page, 0x113, x, 0x7d, 0x35);
        gfx_page_copy_region(g_draw_page, 0x113, x + 0x21, 0x7d, 0x35);
        if (s == 1) {
            if (g_open_container[m * 4] != -1) {
                g_open_container[m * 4] = -1;
                g_open_container[m * 4 + 1] = -1;
                g_open_container[m * 4 + 2] = -1;
                g_open_container[m * 4 + 3] = -1;
            }
            if (ITEM(n, 0x2f) == 1) {
                id = (signed char)ITEM(n, 0x31);
                g_open_container[m * 4] = g_container_type0_kind[id * 10];
                g_open_container[m * 4 + 1] = ITEM(n, 0x31);
                g_open_container[m * 4 + 2] = 3;
                g_open_container[m * 4 + 3] = n;
            }
        }
    } else if (flags & 1) {
        if (!(FL(m) & 0xf240) && member_hand_usable(m, s)) item_use_hand(m, s, -1);
    }
}

#undef M000718f0_hO
#undef cursor_set_held_item
#undef ITEMP
#undef FL
#undef HAND
#undef ITEM
/* ---- from build/var/mod/parts/p31704.c */
/* floor_item_take @ 00031704: remove map object i from the object list and refresh the cursor state for the spot under the mouse (the count DAT_000758a4 is struct LCNT's n4, recipe 27: under the module's -oa the plain short shared a register with the held-item tests) */
 
#include "world.h"
struct OBJ2 { char pad[0xe]; short f; char pad2[4]; unsigned short b0 : 10, b10 : 1, rest : 5; };
void *memmove(void *, const void *, unsigned);
extern void cursor_set_held_item(short, unsigned char); extern int party_has_item(short), item_is_elven_chain(int), quest_flag_test(int);
extern struct OBJ2 g_floor_items[]; extern short g_held_item; extern int g_pending_story_event;
void floor_item_take(int i)
{
    cursor_set_held_item(g_floor_items[i].f, g_floor_items[i].b10);
    memmove(&g_floor_items[i], &g_floor_items[i + 1], (B00075618_b1.n_floor_items - 1 - i) * 0x16);
    B00075618_b1.n_floor_items--;
    if (g_held_item >= 0x61 && g_held_item <= 0x64 && party_has_item(0x35)) g_pending_story_event = 0xf;
    if (g_held_item == 0x49) g_pending_story_event = 0x25;
    if (g_held_item == 0x9e) g_pending_story_event = 0x36;
    if (g_held_item == 0x5f) g_pending_story_event = 0x37;
    if (g_held_item == 0x8b) g_pending_story_event = 0x38;
    if (item_is_elven_chain(g_held_item) && g_held_item != 0x5f) g_pending_story_event = 0x39;
    if (g_held_item >= 0xa7 && g_held_item <= 0xc9) g_pending_story_event = 0x3a;
    if (g_held_item == 0x77) g_pending_story_event = 0x3c;
    if (g_held_item == 0x75) g_pending_story_event = 0x29;
    if (g_held_item == 0x74 && quest_flag_test(0x51)) g_pending_story_event = 0x2f;
}

/* ---- from build/var/mod/parts/p31880.c */
#define OBJ T13_OBJ
extern void move_step_vector(int, int, int, int);


/* story_check_seed_puzzle: in area 16, once all four marker objects (type 0x89) stand on their four cells, solve the puzzle */
#include "world.h"
#define M00067618_e7 ((struct OBJ *)g_floor_items)
void *memset(void *, int, unsigned);
extern int quest_flag_test(int);
extern void quest_flag_set(int), cine_play(int), party_give_item(int);
extern int g_level;
struct OBJ { unsigned short yf; short y; unsigned short xf; short x; unsigned char p8[6]; unsigned short type; unsigned char p10[6]; };

void story_check_seed_puzzle(void)
{
    unsigned char cell[8] = { 13, 19, 11, 21, 13, 23, 15, 21 };
    int found[4];
    int i, k;
    if (g_level != 16) return;
    if (quest_flag_test(0x44)) return;
    memset(found, 0, sizeof(found));
    for (i = 0; i < B00075618_b1.n_floor_items; i++) {
        if (M00067618_e7[i].type == 0x89) {
            for (k = 0; k < 4; k++) {
                if (M00067618_e7[i].x == cell[k * 2] && M00067618_e7[i].y == cell[k * 2 + 1]) {
                    found[k] = 1;
                    break;
                }
            }
        }
    }
    if (found[0] && found[1] && found[2] && found[3]) {
        quest_flag_set(0x44);
        cine_play(8);
        party_give_item(0x73);
    }
}

#undef M00067618_e7
#undef OBJ
/* ---- from build/var/mod/parts/p3195c.c */
extern void story_check_seed_puzzle(void); /* module prototype */
/* floor_item_drop @ 0003195c: drop object type t at position (px, py) (thrown along the view from screen column sx when thrown), append it to the floor-object list (oldest dropped when full) */
/* In module 0x307e8 (-ox -oe -oa -ot, 2026-11-10): matches only without -oa. Under -oa the two cell products
   B00075618_b1.width * y take the other operand order (first: y loaded into eax, width into edx; second: the product in
   eax instead of ebx, x added into ebx). Q1 no clobber; Q2 equal; Q3 operand order of a commutative multiply, which
   under -oa depends on the conflict list (the width is a plain global); Q4 -. Tried (with the count as LCNT.n4):
   swapping the first product's operands (fixes the first site), x + W * y, x + y * W, y * W + x at the second
   site (the product stays in eax); 6 experiments. Blocked. */
#include "world.h"
#define M00067618_e7 ((char *)g_floor_items)
#define move_step_vector ((void (*)(int *, int *, int, int))move_step_vector)
void *memmove(void *, const void *, unsigned);
extern void cursor_set_held_item(short, unsigned char); extern short move_can_stand_at(int, int, int);
extern int g_party_facing; extern unsigned char g_opt_step_movement; 

struct FB { unsigned short lo : 3, z : 6, keep : 1, flag : 1, hi : 5; };
/* Round 18: inside module 0x307e8 (-oa) this file matches with the two cell sums written `((short *)pos)[3] * B00075618_b1.width +
   ((short *)pos)[1]` (first) and `((short *)pos)[1] + ((short *)pos)[3] * B00075618_b1.width` (second); alone (default flags) only the orders
   below match. Apply the swap when the module is promoted.
   Round 29 (real 10.0a, all 16 operand-order combinations of the two sites in build/var/mod/m307e8.c, then DOSBox
   match.py on that text): in the current module text (world.h declarations) the in-module form is
   first `cell = ((short *)pos)[3] * B00075618_b1.width + ((short *)pos)[1];`, second
   `cell = B00075618_b1.width * ((short *)pos)[3] + ((short *)pos)[1];` (the two forms below exchanged): MATCH under
   -ox -oe -oa -ot (also `x + y * W` first); the round-18 forms give 3 lines now. Alone under plain -ox this form fails,
   so the file keeps the alone form until module 0x307e8 is turned into a module file or promoted. */
void floor_item_drop(int sx, int t, int flag, int px, int py, int thrown, int redraw)
{
    int a, pos[2], cell, n, o;
    if (thrown) {
        a = g_party_facing - (sx - 0xa0) / 3;
        if (a < 0) a += 0x168;
        if (a >= 0x168) a -= 0x168;
        move_step_vector(&pos[0], &pos[1], 0x18000, a);
        pos[1] += py;
        pos[0] += px;
    } else {
        pos[1] = py;
        pos[0] = px;
    }
    if (g_opt_step_movement) {
        *(short *)&pos[1] = 0x8000;
        *(short *)&pos[0] = 0x8000;
    }
    cell = ((short *)pos)[3] * B00075618_b1.width + ((short *)pos)[1];
    if (move_can_stand_at(pos[1], pos[0], 0x190) == 0) {
        pos[1] = py;
        pos[0] = px;
        cell = ((short *)pos)[3] * B00075618_b1.width + ((short *)pos)[1];
    }
    n = B00075618_b1.n_floor_items;
    if (n == 300) {
        memmove(M00067618_e7, M00067618_e7 + 0x16, 0x19b2);
        n = 299;
    }
    o = n * 0x16;
    *(short *)(M00067618_e7 + o + 0xe) = t;
    *(int *)(M00067618_e7 + o) = pos[1];
    *(int *)(M00067618_e7 + o + 4) = pos[0];
    *(short *)(M00067618_e7 + o + 0xc) = cell;
    ((struct FB *)(M00067618_e7 + o + 0x14))->z = 0;
    ((struct FB *)(M00067618_e7 + o + 0x14))->flag = flag;
    B00075618_b1.n_floor_items++;
    if (redraw) cursor_set_held_item(-1, 0);
    if (t == 0x89) story_check_seed_puzzle();
}

#undef M00067618_e7
#undef move_step_vector
/* ---- from build/var/mod/parts/p31adc.c */
/* interact_talk_npc @ 00031adc */
struct R22 { unsigned char flags; char pad[2]; unsigned short type; char pad2[17]; };
#define g_monster_flags (*(struct R22 (*)[])((char *)&g_monsters + 11)) /* STANDIN: view, g_monsters + 0xb */

extern int mon_type_is_talk_target(int); extern void dialogue_start_encounter(int);
int interact_talk_npc(int i, int c)
{
    if (c == 0 && mon_type_is_talk_target(g_monster_flags[i].type)) {
        if (g_monster_flags[i].type == 0x52) dialogue_start_encounter(0x25);
        else dialogue_start_encounter(g_monster_flags[i].type - 0x22);
        return 1;
    }
    return 0;
}

/* ---- from build/var/mod/parts/p31b44.c */
/* interact_greet_npc @ 00031b44: on first sight (t == 0) of a talking monster e, say its greeting line; 1 when one was said */
extern int mon_type_is_bystander(int); extern void story_party_remark(int, int, int, int, int, int, int, int, int);
#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view, g_monsters + 0xe */

int interact_greet_npc(int e, int t)
{
    int r = 0;
    if (t == 0 && mon_type_is_bystander(*(unsigned short *)((char *)&g_monster0_type + e * 0x16))) {
        switch (*(unsigned short *)((char *)&g_monster0_type + e * 0x16)) {
        case 0x48: r = 1; story_party_remark(-1, 0x21, 0x34, -1, -1, -1, -1, -1, -1); break;
        case 0x49: r = 1; story_party_remark(-1, 0x21, 0x33, -1, -1, -1, -1, -1, -1); break;
        case 0x4a: r = 1; story_party_remark(-1, 0x21, 0x31, -1, -1, -1, -1, -1, -1); break;
        case 0x4d: r = 1; story_party_remark(-1, 0x21, 0x32, -1, -1, -1, -1, -1, -1); break;
        case 0x4f: r = 1; story_party_remark(-1, 0x21, 0x35, -1, -1, -1, -1, -1, -1); break;
        }
    }
    return r;
}

/* ---- from build/var/mod/parts/p31bf0.c */
/* view_sprite_screen_box: scale sprite e (image img, depth from dist) and set its screen box; returns 1 when drawn (lv >= min) */
struct SP { unsigned short x, dist, img; short idx, kind, fa, f0c, f0e, f10, f12, f14; };
extern short *res_get(int, int);
int view_sprite_screen_box(struct SP *e, int min)
{
    int oy, cx, q, tt, img, sc, ht, lv, w, base, r, ox, x; /* STANDIN: declaration order (tt placed for the rough / slot sort) */
    short *h;
    lv = (e->dist - 32000) >> 3;
    img = e->img;
    x = e->x;
    if (lv >= min) {
        r = 1;
        h = res_get(img, 3) + 1;
        cx = h[0] / 2;
        tt = h[2] - h[1]; /* STANDIN: w copied through the named temp tt: an in-block node of the h block (EDX for the cx product) */
        w = tt;
        ox = h[1];
        oy = h[3];
        ht = h[4] - h[3];
        q = lv / 4;
        lv -= lv / 8;
        sc = lv * 4;
        if (sc == 0) sc = 4;
        oy = ((unsigned short)oy * sc + 0x40) / 0x80;
        ox = ((unsigned short)ox * sc + 0x40) / 0x80;
        ht = ((unsigned short)ht * sc + 0x40) / 0x80;
        w = ((unsigned short)w * sc + 0x40) / 0x80;
        cx = ((unsigned short)cx * sc + 0x40) / 0x80;
        ox = x - (cx - ox);
        base = q + 4 + (0x100 - lv * 4) / 2;
        oy += lv * 4 / 8 + base;
        if (ht + oy > 0x104) ht = 0x104 - oy;
        e->f12 = ox;
        e->f10 = ht + oy;
        e->f0e = oy;
        e->f14 = ox + w;
    } else r = 0;
    return r;
}

/* ---- from build/var/mod/parts/p31db4.c */
extern void ui_click_flush(void); /* module prototype */
#define res_get ((unsigned char *(*)(int, int))res_get)
/* (ui_click_flush, expanded in line here, is defined in this module) */
/* The copy of ui_click_flush after the function is the module's own definition (src/CODE2/f32ce0.c): the original expands it in line here (-oe), which needs both in one compile; it goes away when module 0x307e8 becomes one module file. */
/* ui_show_picture @ 00031db4: show picture id centred on screen (picture 4 gets its caption), wait for a click or key */
 extern void gfx_set_draw_page(unsigned char), gfx_draw_picture(int, int, unsigned char *), res_string_get(unsigned char *, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, unsigned char *, int); extern void hud_draw_view_frame(void), gfx_page_show(int), gfx_page_show_with_item(int, int, int);
extern int mouse_poll_buttons(void), pf_key_peek(void); 
extern unsigned char g_ui_screen, g_text_buf[], g_held_item_flag, g_mouse_toggle_request; extern int g_draw_page; extern short g_held_item, g_cursor_busy;
void ui_show_picture(int id)
{
    unsigned char *img; int old, h, w, x, y;
    old = g_ui_screen;
    g_ui_screen = 2;
    img = res_get(id, 9);
    h = img[6] * 8;
    w = *(unsigned short *)(img + 2) * *(unsigned short *)(img + 4);
    x = 0x84 - w / 2;
    y = 0xa0 - h / 2;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    gfx_set_draw_page(g_draw_page);
    gfx_draw_picture(x, y, img);
    if (id == 4) {
        res_string_get(g_text_buf, 0x36f);
        gfx_draw_text_wrapped(0, 0x20, 0x40, 0x12, 0xc0, g_text_buf, 2);
    }
    if (w == 0x100 && h == 0x100) hud_draw_view_frame();
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    while (mouse_poll_buttons()) ;
    while (!mouse_poll_buttons() && !pf_key_peek()) ;
    while (mouse_poll_buttons() || pf_key_peek()) ;
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    ui_click_flush();
    g_draw_page ^= 1;
    g_ui_screen = old;
}

#undef res_get
/* ---- from build/var/mod/parts/p31f1c.c */
extern void ui_show_picture(int id); /* module prototype */
/* fixture_show_picture @ 00031f1c */
 extern void quest_flag_set(int);
void fixture_show_picture(int k)
{
    if (k == 0x52) ui_show_picture(1);
    if (k == 0x71) ui_show_picture(2);
    if (k == 0x6e) { ui_show_picture(8); quest_flag_set(0x53); }
    if (k == 0x91) ui_show_picture(9);
}

/* ---- from build/var/mod/parts/p31f70.c */
#define snd_sfx_queue ((void (*)(char *, int, int, int))snd_sfx_queue)
/* story_gather_relics_scene: end-game walk: turn the party to face the exit and step to row 0x17 / column 7, turn again, play the closing animation and scroll the final text */
extern void clock_state_push(int), view_render_frame(void), gfx_present_page(void), story_party_remark(int, int, int, int, int, int, int, int, int), sky_hourly_update(void);
extern void snd_sfx_is_playing(void), sys_frame_mark(void), gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), hud_draw_view_frame(void), snd_sfx_flush_queue(void), sys_wait_ticks(unsigned, int), level_enter(int), party_remove_item(int), clock_state_pop(void);
extern int g_party_facing;
extern int g_view_overlay_mode;


extern unsigned g_time_of_day;


extern char *g_snd_base_ui, *g_res_base_hud;
void story_gather_relics_scene(void)
{
    int i;
    clock_state_push(0);
    view_render_frame();
    gfx_present_page();
    g_view_overlay_mode = 1;
    if (g_party_col > 0x17) {
        for (;;) {
            if (g_party_facing == 0x5a) break;
            if (g_party_facing >= 0x55 && g_party_facing <= 0x5f) g_party_facing = 0x5a;
            else {
                if (g_party_facing > 0x5a && g_party_facing < 0x10e) {
                    if (g_party_facing < 0x5a) g_party_facing = 0x5f;
                    else g_party_facing -= 10;
                } else {
                    if (g_party_facing > 0x50) g_party_facing = 0x5a;
                    else g_party_facing += 10;
                    if (g_party_facing >= 0x168) g_party_facing -= 0x168;
                }
            }
            view_render_frame();
            gfx_present_page();
        }
        g_party_x = 0x8000;
        while (g_party_col != 0x17) {
            g_party_col--;
            view_render_frame();
            gfx_present_page();
        }
    } else {
        for (;;) {
            if (g_party_facing == 0x10e) break;
            if (g_party_facing >= 0x109 && g_party_facing <= 0x113) g_party_facing = 0x10e;
            else {
                if (g_party_facing > 0x10e || g_party_facing < 0x5a) {
                    if (g_party_facing < 0x10e) g_party_facing = 0x113;
                    else g_party_facing -= 10;
                    if (g_party_facing < 0) g_party_facing += 0x168;
                } else {
                    if (g_party_facing > 0x109) g_party_facing = 0x113;
                    else g_party_facing += 10;
                }
            }
            view_render_frame();
            gfx_present_page();
        }
        g_party_x = 0x8000;
        while (g_party_col != 0x17) {
            g_party_col++;
            view_render_frame();
            gfx_present_page();
        }
    }
    if (g_party_row > 7) {
        for (;;) {
            if (g_party_facing == 0xb4) break;
            if (g_party_facing >= 0xaf && g_party_facing <= 0xb9) g_party_facing = 0xb4;
            else if (g_party_facing > 0xb4) {
                if (g_party_facing < 0xb4) g_party_facing = 0xb9;
                else g_party_facing -= 10;
            } else if (g_party_facing > 0xaa) g_party_facing = 0xb4;
            else {
                g_party_facing += 10;
            }
            view_render_frame();
            gfx_present_page();
        }
        g_party_y = 0x8000;
        while (g_party_row != 7) {
            g_party_row--;
            view_render_frame();
            gfx_present_page();
        }
    } else {
        for (;;) {
            if (g_party_facing == 0) break;
            if (g_party_facing >= 5 && g_party_facing <= 0x163) {
                if (g_party_facing > 0) {
                    if (g_party_facing < 10) goto snap0;
                    g_party_facing -= 10;
                } else {
                    if (g_party_facing > 0x159) g_party_facing = 0;
                    else g_party_facing += 10;
                    if (g_party_facing >= 0x168) goto snap0;
                }
            } else {
            snap0:
                g_party_facing = 0;
            }
            view_render_frame();
            gfx_present_page();
        }
        g_party_y = 0x8000;
        while (g_party_row != 7) {
            g_party_row++;
            view_render_frame();
            gfx_present_page();
        }
    }
    for (;;) {
        if (g_party_facing == 0xd5) break;
        if (g_party_facing < 0xd2 || g_party_facing > 0xdc) {
            if (g_party_facing >= 0xb4 && g_party_facing < 0xd5) {
                g_party_facing += 10;
                if (g_party_facing < 0xd2) goto next;
            } else {
                g_party_facing -= 10;
                if (g_party_facing < 0) g_party_facing += 0x168;
                if (g_party_facing > 0xdc) goto next;
            }
        }
        g_party_facing = 0xd5;
    next:
        view_render_frame();
        gfx_present_page();
    }
    story_party_remark(2, 0x21, 7, -1, -1, -1, -1, -1, -1);
    while (g_time_of_day >> 16 != 2) {
        g_time_of_day_hi++;
        sky_hourly_update();
        view_render_frame();
        gfx_present_page();
    }
    for (i = 0; i < 0x16; i++) {
        if (!snd_sfx_is_playing) snd_sfx_queue(g_snd_base_ui + 5, 0xff, 0, 1);
        sys_frame_mark();
        gfx_set_draw_page(((unsigned char)g_draw_page));
        gfx_draw_resource_picture(4, 0x20, (int)(g_res_base_hud + 0x67 + i), 0);
        hud_draw_view_frame();
        gfx_present_page();
        snd_sfx_flush_queue();
        sys_wait_ticks(9, 0);
        if (i == 0x14) {
            g_party_col = 9;
            g_party_row = 0x3a;
            g_party_facing = 0xb4;
            g_party_y = 0x8000;
            g_party_x = 0x8000;
            level_enter(0x17);
        }
    }
    party_remove_item(0x87);
    party_remove_item(0x88);
    party_remove_item(0x74);
    clock_state_pop();
    g_view_overlay_mode = 0;
}

#undef snd_sfx_queue
/* ---- from build/var/mod/parts/p323f4.c */
extern void floor_item_take(int i); /* module prototype */
extern int interact_talk_npc(int i, int c); /* module prototype */
extern int interact_greet_npc(int e, int t); /* module prototype */
extern int view_sprite_screen_box(struct SP *e, int min); /* module prototype */
extern void fixture_show_picture(int k); /* module prototype */
extern void story_gather_relics_scene(void); /* module prototype */
/* interact_click_sprites @ 000323f4: handle a click at (x, y) on the topmost matching button of the current page: pick up a floor item (with the four-piece set check), use or talk to a map entity, or open a door; 1 when handled */
#include <string.h>
#include "world.h"
#define g_text_buf ((char *)g_text_buf)
extern unsigned short g_view_draw_list;
#define g_draw_list0_order (*(unsigned short *)((char *)&g_view_draw_list + 10)) /* STANDIN: a name of its own in the original image, 10 bytes into g_view_draw_list */
#define g_floor_item0_type (*(unsigned short *)((char *)&g_floor_items + 14)) /* STANDIN: view, g_floor_items + 0xe */
#define g_fixture0_type (*(unsigned short *)((char *)&g_fixtures + 14)) /* STANDIN: view, g_fixtures + 0xe */
extern int g_draw_page, g_pending_story_event; extern unsigned short g_view_draw_count[], g_view_draw_list;
extern unsigned char g_held_item_flag, g_active_hand; 
extern int fixture_type_is_clickable(int), party_has_item(short), quest_flag_test(int), mon_type_is_talk_target(int), mon_type_is_bystander(int), mon_type_is_hostile(int);
extern int member_hand_usable(int, int), member_hand_can_attack(int, int);
extern void hud_msg_post(char *), item_use_hand(int, int, int), party_select_next_hand(void);
extern char *str_int_to_dec(int);
#define BW(b, o) (*(unsigned short *)((b) + (o)))
int interact_click_sprites(int x, int y, int fl)
{
    int n, k, off, id, type; unsigned item; char *b;
    for (n = g_view_draw_count[g_draw_page ^ 1] - 1; n >= 0; n--) {
        for (k = 0, off = 0; k < g_view_draw_count[g_draw_page ^ 1]; off += 0x16, k++) {
            if (*(unsigned short *)((char *)&g_draw_list0_order + (g_draw_page ^ 1) * 0x2260 + off) == n) break;
        }
        b = (char *)&g_view_draw_list + (g_draw_page ^ 1) * 0x2260 + k * 0x16;
        if (BW(b, 8) == 3) continue;
        if (BW(b, 8) == 1 && !fixture_type_is_clickable(*(unsigned short *)((char *)&g_fixture0_type + BW(b, 6) * 0x16))) continue;
        if (!view_sprite_screen_box(b, 0x1e)) continue;
        id = BW(b, 6);
        type = BW(b, 8);
        if (BW(b, 0xe) > x || BW(b, 0x10) < x || BW(b, 0x12) > y || BW(b, 0x14) < y) continue;
        if (type == 2 && (fl & 1)) {
            item = *(unsigned short *)((char *)&g_floor_item0_type + id * 0x16);
            floor_item_take(id);
            strcpy(g_text_buf, g_msg_you_pick_up);
            strcat(g_text_buf, ((char *)g_item_types) + item * 0x41);
            if (g_held_item_flag && ((char *)g_item_types)[item * 0x41 + 0x37]) {
                strcat(g_text_buf, " +");
                strcat(g_text_buf, str_int_to_dec((unsigned char)((char *)g_item_types)[item * 0x41 + 0x37]));
            }
            hud_msg_post(g_text_buf);
            if ((item == 0x87 && party_has_item(0x88) && party_has_item(0x74) && party_has_item(0xe9))
             || (item == 0x88 && party_has_item(0x87) && party_has_item(0x74) && party_has_item(0xe9))
             || (item == 0x74 && party_has_item(0x87) && party_has_item(0x88) && party_has_item(0xe9))
             || (item == 0xe9 && party_has_item(0x87) && party_has_item(0x88) && party_has_item(0x74))) story_gather_relics_scene();
            if (!quest_flag_test(0x8f) && item >= 0x61 && item <= 0x62 && party_has_item(0x35)) g_pending_story_event = 0xf;
            return 1;
        }
        if (BW(b, 8) == 0) {
            k = *(unsigned short *)((char *)&g_monster0_type + BW(b, 6) * 0x16);
            if (mon_type_is_talk_target(k) && (fl & 1)) return interact_talk_npc(id, type);
            if (mon_type_is_bystander(k) && (fl & 1)) return interact_greet_npc(id, type);
            if (!mon_type_is_hostile(k)) continue;
            if (*(int *)((char *)&(*(int *)&g_monster_flags) + BW(b, 6) * 0x16) & 2) continue;
            if (((BW(b, 2) - 0x7d00) >> 3) < 0x39) continue;
            if ((fl & 1) && member_hand_usable(g_active_hand / 2, g_active_hand % 2) && member_hand_can_attack(g_active_hand / 2, g_active_hand % 2))
                item_use_hand(g_active_hand / 2, g_active_hand % 2, BW(b, 6));
            party_select_next_hand();
            return 1;
        }
        if (BW(b, 8) == 1) {
            fixture_show_picture(*(unsigned short *)((char *)&g_fixture0_type + BW(b, 6) * 0x16));
            return 1;
        }
    }
    return 0;
}

#undef g_text_buf
#undef BW
/* ---- from build/var/mod/parts/p32894.c */
/* interact_wall_hit_far @ 00032894: hit-test row y of a perspective strip of width r against window win; report the window geometry and the column index; round 21: the map width is the level header member (the old `const short` fit stood in for the module -oa) */
#include "world.h"
extern struct view_column g_view_columns[256];
void interact_wall_hit_far(int r, int y, int win, int *ph, int *pd, int *res, int *pcol, int *prow)
{
    struct view_column *w; int k, s, base;
    w = (struct view_column *)(win * 0x1c + (int)g_view_columns);
    *ph = w->tex_wall;
    *pd = w->tex_col >> 6;
    *pcol = w->cell % B00075618_b1.width;
    *prow = w->cell / B00075618_b1.width;
    s = r * 4;
    base = 0x84 - s / 2;
    base += s / 8;
    for (k = 0; k < 0x80; k++) {
        if (y < (s * k + 0x40) / 128 + base) {
            *res = k;
            return;
        }
    }
}

/* ---- from build/var/mod/parts/p329cc.c */
extern void interact_toggle_step_mode(void); /* module prototype */
extern int door_try_toggle(int x, int y, unsigned char *obj); /* module prototype */
extern int interact_click_lock(int x, int y, int obj, unsigned char *e); /* module prototype */
extern int interact_click_switch(int a, int b, unsigned c, struct OBJ *o); /* module prototype */
extern void hud_click_member(int m, int a, int b, int flags); /* module prototype */
extern void hud_click_hand(int m, int s, int flags); /* module prototype */
extern void floor_item_drop(int sx, int t, int flag, int px, int py, int thrown, int redraw); /* module prototype */
extern void ui_show_picture(int id); /* module prototype */
extern int interact_click_sprites(int x, int y, int fl); /* module prototype */
extern void interact_wall_hit_far(int r, int y, int win, int *ph, int *pd, int *res, int *pcol, int *prow); /* module prototype */
/* r69bp: declarations brought in line with module 0x307e8 (g_spellpanel_open an array as in hud_click_member, the party cells short
   as in mon_grid_step_vector with an int view for the 32-bit pushes), so the merged module needs no ALT alias for them; code unchanged.
   Its 820/788 failure in the merged module was not this function: ui_click_push's file defined `static int next()`, which a
   one-file module emits out of line (32 bytes) right after interact_click - fixed in final/f32ce0.c (macro). */
struct BOX { short x0, y0, x1, y1; };
extern struct BOX g_click_boxes[];
extern struct view_column g_view_columns[256];
extern short g_held_item; extern unsigned char g_held_item_flag, g_spellpanel_open[], g_spellpanel_open_1;
 extern int g_sintab_tile_count;
extern void party_select_next_hand(void);

extern void view_pick_wall_point(int, int, int, int *, int *, int *, int *, int *);
extern unsigned char *level_find_cell_object(int, int);

extern void thrown_item_throw(int, int, int, int), cursor_set_held_item(short, unsigned char), mouse_begin_view_click(void), mouse_click_move(int, int);
extern void spellpanel_toggle(int), spellpanel_click(int, int, int);
void interact_click(int x, int y, int fl)
{
    int i, v, a, c, b, miss, ok, col, row;
    unsigned char *p;
    ok = 1;
    miss = 0;
    for (i = 0; g_click_boxes[i].x0 != -1; i++)
        if (x >= g_click_boxes[i].x0 && x <= g_click_boxes[i].x1 && y >= g_click_boxes[i].y0 && y <= g_click_boxes[i].y1) break;
    switch (i) {
    case 0:
        if (fl & 2) party_select_next_hand();
        else if (g_held_item != -1 && x > 0xbc)
            floor_item_drop(y, g_held_item, g_held_item_flag, *(int *)&g_party_x, *(int *)&g_party_y, 1, 1);
        else {
            y -= 0x20;
            if (!interact_click_sprites(x, y, fl)) {
                v = g_view_columns[y].height / 8;
                if (v >= 0x2d) {
                    if (v >= g_sintab_tile_count) interact_wall_hit_far(v, x, y, &a, &b, &c, &col, &row);
                    else view_pick_wall_point(v, x, y, &a, &b, &c, &col, &row);
                    p = level_find_cell_object(col, row);
                    if (p != 0 && b >= 0) {
                        switch (*p) {
                        case 1: if (door_try_toggle(col, row, p)) ok = 0; break;
                        case 2: if (interact_click_switch(c, b, a, p)) ok = 0; break;
                        case 4: if (interact_click_lock(c, b, a, p)) ok = 0; break;
                        case 10: ui_show_picture(p[9]); break;
                        default: miss = 1; break;
                        }
                    } else miss = 1;
                } else miss = 1;
            } else ok = 0;
        }
        if (miss && g_held_item != -1) {
            thrown_item_throw(g_held_item, g_held_item_flag, y, -1);
            cursor_set_held_item(-1, 0);
            ok = 0;
        }
        if (ok) {
            mouse_begin_view_click();
            mouse_click_move(x, y);
        }
        break;
    case 1: case 5: case 9: case 13: hud_click_hand((i - 1) / 4, 0, fl); break;
    case 2: case 6: case 10: case 14: spellpanel_toggle((i - 2) / 4); break;
    case 3: case 7: case 11: case 15: hud_click_hand((i - 3) / 4, 1, fl); break;
    case 4: case 8: case 12: case 16: hud_click_member((i - 4) / 4, x, y, fl); break;
    case 17: if (g_spellpanel_open[0]) spellpanel_click(0, x, y); break;
    case 18: if (g_spellpanel_open_1) spellpanel_click(1, x, y); break;
    case 19: interact_toggle_step_mode(); break;
    case 20: mouse_click_move(x, y); break;
    }
}

/* ---- from build/var/mod/parts/p32ce0.c */
extern void interact_click(int x, int y, int fl); /* module prototype */
/* ui_click_push, ui_click_flush, ui_click_dispatch: the 20-entry sound-event ring (queue, flush, process); one -oa module, the ring index through an inlined next() */
struct EV { short a, b, c; };
struct EQ { unsigned char tail, head; struct EV q[20]; };
extern unsigned char g_ui_screen; extern struct EQ g_click_queue;
#define next(h) (((h) + 1) % 20) /* r69bp: a macro, not a static function: in the one-file module 0x307e8 the static was emitted out of line (32 bytes after interact_click, which then failed 820/788); 10.0a C has no __inline */
void ui_click_push(int a, int b, int c)
{
    if (g_ui_screen == 0 || g_ui_screen == 1 || g_ui_screen == 4) {
        if (next(g_click_queue.head) != g_click_queue.tail) {
            g_click_queue.q[g_click_queue.head].a = a;
            g_click_queue.q[g_click_queue.head].b = b;
            g_click_queue.q[g_click_queue.head].c = c;
            g_click_queue.head = next(g_click_queue.head);
        }
    }
}

extern unsigned char g_ui_screen; extern struct EQ g_click_queue;

/* ui_click_flush @ 00032d70 */
extern unsigned char g_mouse_toggle_request;
extern short g_cursor_busy;
void ui_click_flush(void) { g_mouse_toggle_request = 0; g_cursor_busy = 0; g_click_queue.tail = g_click_queue.head; }

extern unsigned char g_ui_screen; extern struct EQ g_click_queue;

/* ui_click_dispatch @ 00032d8c: process the queued sound events */
extern void sys_poll_quit(void), inventory_panel_click(int, int, int), automap_click(int, int, int);
extern short g_cursor_save_rects, g_cursor_save_rects_1, g_cursor_save_rects_2, g_cursor_save_rects_3;
void ui_click_dispatch(void)
{
    int z, x, y, k, again; /* STANDIN: declaration order (x before y: the x / y load tie at the ring read, ESI for x as in the original) */
    do {
        sys_poll_quit();
        again = 0;
        if (g_click_queue.tail != g_click_queue.head) {
            k = g_click_queue.tail;
            x = g_click_queue.q[k].a;
            y = g_click_queue.q[k].b;
            z = g_click_queue.q[k].c;
            g_click_queue.tail = next(k);
            g_cursor_save_rects = -1;
            g_cursor_save_rects_1 = -1;
            g_cursor_save_rects_2 = -1;
            g_cursor_save_rects_3 = -1;
            again = 1;
            switch (g_ui_screen) {
            case 0: interact_click(x, y, z); break;
            case 1: inventory_panel_click(x, y, z); break;
            case 4: automap_click(x, y, z); break;
            }
        }
    } while (again);
}

#undef next

/* ---- module data _DATA 0005d670-0005d89c (docs/data/dataown.CODE2.csv: inferred (ref; some shared)), generated by tools/data2c.py */
char *g_msg_stepping_on = "Stepping Mode On";
char *g_msg_stepping_off = "Stepping Mode Off";
struct MSGQ g_msg_inventory_full = { "NOT ENOUGH SPACE IN INVENTORY.", "You pick up " };
unsigned char g_ui_screen = 0;
unsigned char g_spellpanel_open[1] = { 0 };
unsigned char g_spellpanel_open_1 = 0;
unsigned char g_pad_5d683[1] = { 0x6e };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
struct BOX g_click_boxes[22] = {
    4, 0x20, 0x103, 0x11f,
    0x114, 4, 0x133, 0x13,
    0x114, 0x15, 0x133, 0x23,
    0x114, 0x25, 0x133, 0x34,
    0x138, 4, 0x187, 0x33,
    0x114, 0x39, 0x133, 0x48,
    0x114, 0x4a, 0x133, 0x58,
    0x114, 0x5a, 0x133, 0x69,
    0x138, 0x39, 0x187, 0x68,
    0x114, 0xd7, 0x133, 0xe6,
    0x114, 0xe8, 0x133, 0xf6,
    0x114, 0xf8, 0x133, 0x107,
    0x138, 0xd7, 0x187, 0x106,
    0x114, 0x10c, 0x133, 0x11b,
    0x114, 0x11d, 0x133, 0x12b,
    0x114, 0x12d, 0x133, 0x13c,
    0x138, 0x10c, 0x187, 0x13b,
    0x138, 0x34, 0x187, 0x38,
    0x138, 0x107, 0x187, 0x10b,
    0x113, 0x8c, 0x121, 0xb3,
    0x124, 0x7e, 0x187, 0xc3,
    -1, -1, -1, -1
};
unsigned short g_switch_hit_table = 0x64;
unsigned char g_switch_hit_u0 = 0x1c;
unsigned char g_switch_hit_v0 = 0x1a;
unsigned char g_switch_hit_u1 = 0x27;
unsigned char g_switch_hit_v1 = 0x25;
unsigned char g_switch_hit_table_rest[102] = { 0xd1, 0, 0x10, 0x2d, 0x1a, 0x45, 0xd7, 0, 0, 0x54, 8, 0x68, 0x42, 1, 0x1c, 0x1a, 0x27, 0x25, 0x49, 1, 0x1c, 0x1a, 0x27, 0x25, 0x4d, 1, 0x1c, 0x1b, 0x25, 0x26, 0x53, 1, 0x1c, 0x1a, 0x27, 0x25, 0x55, 1, 4, 0x28, 0x10, 0x3c, 0x57, 1, 0x1c, 0x14, 0x26, 0x51, 0x69, 1, 0x1c, 0x4b, 0x26, 0x5f, 0x6b, 1, 0x1c, 0x1a, 0x27, 0x25, 0x7e, 1, 5, 0x40, 0xf, 0x58, 0x80, 1, 0x1c, 0x1a, 0x27, 0x25, 0x89, 1, 0x1c, 0x1a, 0x27, 0x3a, 0x8e, 1, 0, 0x4e, 0xa, 0x67, 0xbd, 1, 0x1d, 0x1d, 0x27, 0x45, 0x40, 2, 0x10, 0x46, 0x1c, 0x55, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };   /* no name in the sources */
short g_door_sound_table[68] = {
    0x195, 0xe, 0x20, 0xf, 0x9c, 0xf, 0x119, 0x10, 0x130, 0x10, 0x2e, 0x11, 0x3c, 0x11, 0xb5, 0x11,
    0xb7, 0x11, 0xeb, 0x11, 0xf0, 0x11, 0x1cc, 0x11, 0x122, 0x11, 0x193, 0x11, 0x1c2, 0x11, 0x1c4, 0x11,
    0x1c6, 0x11, 0x1c8, 0x11, 0x1ca, 0x11, 0x134, 0x12, 0x167, 0x12, 0x1a2, 0x12, 0x24, 0x13, 0x83, 0x13,
    0x87, 0x13, 0xcf, 0x13, 0x109, 0x13, 0x10b, 0x13, 0x13f, 0x13, 0x191, 0x13, 0xb9, 0x15, 0xbb, 0x15,
    0xd5, 0x15, 0xfd, 0x15
};
short g_lock_wall_types[24] = {
    0x14b, 0x14c, 0x152, 0x160, 0x161, 0x162, 0x163, 0x176, 0x177, 0x17a, 0x17b, 0x17c, 0x17d, 0x18c, 0x1a1, 0x1d6,
    0x1d7, 0x1d8, 0x1d9, 0x1da, 0x1db, 0x1dc, 0x1dd, -1
};
short g_switch_sound_table = 0x64;
short g_switch_sound_table_e0 = 3;
unsigned char g_switch_sound_table_rest[64] = { 0xd7, 0, 3, 0, 0x42, 1, 3, 0, 0x49, 1, 3, 0, 0x4d, 1, 3, 0, 0x53, 1, 3, 0, 0x55, 1, 3, 0, 0x6b, 1, 3, 0, 0x80, 1, 3, 0, 0x8e, 1, 3, 0, 0xd1, 0, 4, 0, 0x69, 1, 4, 0, 0x40, 2, 4, 0, 0x57, 1, 5, 0, 0x7e, 1, 5, 0, 0x89, 1, 5, 0, 0xbd, 1, 5, 0 };   /* no name in the sources */
/* ---- end of module data _DATA */
