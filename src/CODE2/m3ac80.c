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
#include "c2eng.h"
#include "c2gfx.h"
#include "c2mon.h"
#include "c2res.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"

/* The 3D view's sprite list: collects the creatures, fixtures (doors and wall objects), floor items and missiles
   that are visible into the draw list of the current page, picks the animation frame for the viewing direction,
   sorts and draws them farthest first (view_draw_sprites), and answers what the cursor points at in the 3D view
   (view_target_at_cursor).  Also holds the type predicates used by the click and AI code (mon_type_is_*,
   fixture_type_is_*).  A draw list entry (struct DE, 22 bytes; 400 per page, two pages) is: screen column, distance
   (depth), image number, index into the source table, kind (0 monster, 1 fixture, 2 floor item, 3 missile), draw
   order and the screen box of the sprite.  Entries with distance 0 are not visible. */

#include "world.h"
#define DRAW_LIST_MAX        400        /* entries per page */
#define DRAW_LIST_PAGE_BYTES 0x2260     /* DRAW_LIST_MAX * sizeof(struct DE) */
#define DIST_DRAWN           0x7d00     /* added to an entry's distance once drawn; also the "farther than anything" start */
#define ITEM_TYPE_SIZE       0x41       /* bytes of an item type record */
#define SPRITE_TYPE_SIZE     7          /* bytes of a fixture / missile type record (image base, frame count, light) */
#define MON_TYPE_HOSTILE_BELOW 0x22     /* monster types below this number are hostile (see mon_type_is_hostile) */
struct DE { short column; unsigned short dist; unsigned short image; short idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
struct MO { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, type; short timer, unk_12; unsigned short unk_bits0 : 6, frame : 3, unk_bits9 : 7; };
struct CELL { unsigned short unk_bits0 : 6, seen : 1, unk_bits7 : 9; };
extern struct DE g_view_draw_list[800]; extern void *g_monster_types; extern struct MO g_fixtures[]; extern struct CELL g_level_map[];
 extern int g_draw_page; extern unsigned char g_view_fog_limit;
extern void view_project_point(int, int, void *, unsigned short *), view_sprite_screen_box(void *, int);
int rand(void);
extern short g_view_sprite_base[4];
#define g_view_missile_base (*(short *)((char *)&g_view_sprite_base + 6)) /* STANDIN: a name of its own in the original image, 6 bytes into g_view_sprite_base (the missile image base) */

extern struct monster g_monsters[];  extern int g_party_x, g_party_y;

/* True for the fixture types that react to a click in the 3D view (a short list of type numbers: 0x52, 0x6e, 0x71, 0x91). */
int fixture_type_is_clickable(int type)
{
    if (type == 0x52) return 1;
    if (type == 0x71) return 1;
    if (type == 0x6e) return 1;
    if (type == 0x91) return 1;
    return 0;
}

/* True for monster types that attack the party: types below 0x22 and type 0x50. */
int mon_type_is_hostile(int type)
{
    if (type < MON_TYPE_HOSTILE_BELOW) return 1;
    if (type == 0x50) return 1;
    return 0;
}

/* True for monster types the party can talk to (types 0x22 .. 0x46 except 0x3a, and 0x52).  Types 0x3b and 0x3c depend
   on the story: they only count while quest flag 0x35 / 0x36 is set and quest flag 0x48 is not. */
int mon_type_is_talk_target(int type)
{
    if (type == 0x3b) {
        if (quest_flag_test(0x48)) return 0;
        if (quest_flag_test(0x35)) return 1;
    } else if (type == 0x3c) {
        if (quest_flag_test(0x48)) return 0;
        if (quest_flag_test(0x36)) return 1;
    } else if (type == 0x3a) return 0;
    else if (type >= 0x22 && type <= 0x46) return 1;
    else if (type == 0x52) return 1;
    return 0;
}

/* True for the harmless bystander monster types (0x48 .. 0x4a, 0x4d, 0x4f): clickable like talk targets. */
int mon_type_is_bystander(int type)
{
    if (type >= 0x48 && type <= 0x4a) return 1;
    if (type == 0x4d) return 1;
    if (type == 0x4f) return 1;
    return 0;
}

extern unsigned char g_ui_screen; extern unsigned short g_view_draw_count[];

struct DE2 { short column; unsigned short dist; unsigned short image, idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
struct SO2 { int row, col; unsigned char unk_8, unk_9, unk_a, fb; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
/* Tells what the mouse cursor at screen position (x, y) points at in the 3D view, using the draw list of the page
   shown (the one not being drawn): 2 = something to click or talk to (talk target / bystander monster, clickable
   fixture), 1 = a hostile monster, 0 = nothing (also while a full-screen UI is open).  Hostile monsters that are
   far away (depth beyond 0x39 steps after the bias) are skipped. */
int view_target_at_cursor(int x, int y)
{
    int i, type; struct DE2 *entry;
    if (g_ui_screen) return 0;
    entry = (struct DE2 *)((char *)g_view_draw_list + (g_draw_page ^ 1) * DRAW_LIST_PAGE_BYTES);
    for (i = 0; i < g_view_draw_count[g_draw_page ^ 1]; i++) {
        if (entry[i].kind == 0) {
            if (mon_type_is_hostile(g_monsters[entry[i].idx].type)) {
                if ((int)(entry[i].dist - DIST_DRAWN) >> 3 < 0x39) continue;
            }
        }
        if ((entry[i].box_x0 <= x && entry[i].box_x1 >= x) && (entry[i].box_y0 <= y && entry[i].box_y1 >= y)) {
            if (entry[i].kind == 0) {
                type = g_monsters[entry[i].idx].type;
                if (mon_type_is_talk_target(type) || mon_type_is_bystander(type)) return 2;
                if (mon_type_is_hostile(type)) return 1;
            } else if (entry[i].kind == 1) {
                type = ((struct SO2 *)g_fixtures)[entry[i].idx].type;
                if (fixture_type_is_clickable(type)) return 2;
            }
        }
    }
    return 0;
}

#include "records.h"
extern struct view_column g_view_columns[256]; extern short g_cell_ring1[16], g_cell_ring2[16];
/* Adds the light of a source of strength strength (1..3) on map cell source_cell to the shade of the screen columns whose
   wall cell is that cell (full strength) or in the ring of 8 touching cells (strength - 1; strength 3 also lights
   the second ring of 16 cells by 1).  Runs over all 256 column records. */
void view_add_light_source(int strength, int source_cell)
{
    int last_cell, j, i, shade;
    last_cell = -1;
    for (i = 0; i < 0x100; i++) {
        if (last_cell != g_view_columns[i].cell) {
            last_cell = g_view_columns[i].cell;
            shade = g_view_columns[i].shade;
            if (last_cell == source_cell) shade += strength;
            else {
                if (strength > 1) {
                    for (j = 0; j < 8; j++) {
                        if (g_cell_ring1[j] + source_cell == last_cell) { shade += strength - 1; break; }
                    }
                }
                if (strength == 3) {
                    for (j = 0; j < 16; j++) {
                        if (g_cell_ring2[j] + source_cell == last_cell) { shade++; break; }
                    }
                }
            }
        }
        g_view_columns[i].shade = shade;
    }
}

/* True for the fixture types 0x3c .. 0x43, which are drawn as two sprite layers. */
int fixture_type_is_two_layer(int type)
{
    if (type >= 0x3c && type <= 0x43) return 1;
    return 0;
}

/* Returns the distance in cells (rounded, at most 15) to the nearest living hostile monster (type 8 excluded): the larger
   of the row and column differences to the party. */
int mon_nearest_hostile_dist(void)
{
    {
        int i, nearest, dist;
        nearest = 0xf;
        for (i = 0; i < B00075618_b1.n_monsters; i++) {
            if (g_monsters[i].dead) continue;
            if (g_monsters[i].type == 8) continue;
            if (mon_type_is_hostile(g_monsters[i].type)) {
                dist = math_abs(g_monsters[i].col - g_party_x) > math_abs(g_monsters[i].row - g_party_y) ? math_abs(g_monsters[i].col - g_party_x) : math_abs(g_monsters[i].row - g_party_y);
                dist += 0x8000;
                dist >>= 16;
                if (dist < nearest) nearest = dist;
            }
        }
        return nearest;
    }
}

struct OB { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, type; short timer, unk_12; unsigned short unk_bit0 : 1, state : 2, face : 3, unk_bits6 : 10; };
struct DE3 { unsigned short column, dist, image; short idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
extern short g_view_group_dir[10], g_view_group_fixture[10], g_view_sprite_base[4]; extern int g_sintab_param3, g_party_facing;
/* Chooses the animation frame of the sprite of entry (kind kind, source record obj, type type) for the angle the
   party views it from, and adds it to the entry's image number.  dir_frames is the number of facing frames the sprite
   type has (16, 2, or 8/4/1 for the others); the viewing angle (360 degrees = 0x168, 45 = 0x2d) is the angle to the
   object plus the party facing relative to the object's facing.  Fixtures of types 2 .. 31 form groups of three
   pieces that share one facing (g_view_group_dir / g_view_group_fixture); the last step adds the image base of
   the kind (g_view_sprite_base[kind]). */
void view_pick_sprite_frame(void *object_ptr, void *entry_ptr, int kind, int type, int dir_frames)
{
#define obj ((struct OB *)object_ptr)
#define entry ((struct DE3 *)entry_ptr)
    int angle, group, slot, in_group_range, step;
    group = (type - 2) / 3;
    slot = (type - 2) % 3;
    if (group >= 0 && group < 10) in_group_range = 1;
    else in_group_range = 0;
    if (kind == 1 && (in_group_range && slot > 0)) {
        angle = g_sintab_param3 - g_view_group_dir[group];
        angle /= 8;
        angle += g_party_facing;
        angle = angle - 0xb4 + ((struct OB *)g_fixtures)[g_view_group_fixture[group]].face * 0x2d;
    } else {
        angle = g_sintab_param3 - entry->column;
        angle /= 8;
        angle += g_party_facing;
        angle = angle - 0xb4 + obj->face * 0x2d;
    }
    if (kind == 1 && (in_group_range && slot == 0)) g_view_group_dir[group] = entry->column;
    if (dir_frames == 0x10) {
        angle += 0x16;
        angle -= 16 / dir_frames * 0xb;
        while (angle >= 0x168) angle += -0x168;
        while (angle < 0) angle += 0x168;
        angle = angle * 10 / 0xe1 % 16;
        if (kind == 1 && fixture_type_is_two_layer(type)) {
            if (angle < 8) entry->image += angle % 8;
            else entry->image += 7 - angle % 8;
        } else entry->image += angle % 8;
    } else if (dir_frames == 2) {
        angle += 0x16;
        while (angle >= 0x168) angle += -0x168;
        while (angle < 0) angle += 0x168;
        angle = angle / 0x2d % 8;
        entry->image += angle % 2;
    } else {
        angle += 0x2c;
        angle -= 8 / dir_frames * 0x16;
        while (angle >= 0x168) angle += -0x168;
        while (angle < 0) angle += 0x168;
        angle = angle / 0x2d % 8;
        if (obj->state == 1 || obj->state == 2) {
            if (kind != 0 || obj->type != 0x21) {
                step = angle / (8 / dir_frames) % 5;
                step %= 3;
                entry->image += step;
            }
        } else if (!obj->state) entry->image += angle / (8 / dir_frames);
    }
    entry->image += g_view_sprite_base[kind];
}
#undef obj
#undef entry

struct OC { int row, col; unsigned char unk_8, unk_9, unk_a; unsigned char unk_b0 : 1, dead : 1, big : 1, has_frame_table : 1, unk_b4 : 4; unsigned short cell, type; short timer, unk_12; unsigned short unk_bit0 : 1, state : 2, face : 3, frame : 3, unk_bits9 : 5, top : 2; };
#pragma pack(1)
struct TY { unsigned char unk_00[0x14]; unsigned short image_base; unsigned char unk_16[2]; unsigned char dir_frames, unk_19, unk_1a, light, unk_1c; unsigned char unk_1d[0xa]; unsigned short unk_27; unsigned char frame_table[0x1c]; };
#pragma pack()
#define g_monster_types (*(struct TY **)&g_monster_types)
extern short g_view_sprite_base[4];
int rand(void); void srand(unsigned); extern unsigned pf_ticks(void);
/* Adds the visible monsters (alive, on a seen cell, nearer than the fog limit) to the draw list of the page being drawn,
   from entry count on, and returns the new count (capped at 400).  The image number is the type's image base plus
   the frame for the state (attack states use the rows after the walking frames; state 3 picks a random frame, seeded
   from the monster number so it is stable, then the generator is reseeded from the tick count; type 8 has its own
   frame layout), then the sprite is projected and its screen box computed.  Monsters with light add it to the view
   columns (view_add_light_source). */
int view_collect_monsters(int count)
{
    int unused_zero, i; unsigned char *frames; struct DE *entry; struct OC *monster; struct TY *mtype;
    unused_zero = 0;
    for (i = 0; i < B00075618_b1.n_monsters; i++) {
        if (((struct OC *)g_monsters)[i].dead) continue;
        entry = (struct DE *)((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES) + count;
        monster = (struct OC *)g_monsters + i;
        mtype = g_monster_types + monster->type;
        if (g_level_map[monster->cell].seen) {
            if (monster->dead) continue;
            entry->image = mtype->image_base;
            if (monster->type == 8) {
                if (monster->top == 3) entry->image += (monster->frame + 0xc);
                else switch (monster->state) {
                case 3:
                    entry->image += (((unsigned)rand() * 2 >> 15) + 0xa);
                    break;
                case 1:
                case 2:
                    entry->image += (monster->top * 2 + 4 + (monster->state - 1));
                    break;
                case 0:
                    entry->image += monster->frame;
                    break;
                }
            } else if (monster->state == 3) {
                entry->image += mtype->unk_19 * mtype->dir_frames;
                srand(i);
                entry->image += ((unsigned)rand() * 2 >> 15) * (mtype->unk_1a + 1);
                entry->image += mtype->unk_1a;
                entry->image += g_view_sprite_base[0];
                srand(pf_ticks());
            } else if (monster->state) {
                entry->image += mtype->unk_19 * mtype->dir_frames;
                entry->image += (mtype->unk_1a + mtype->unk_1c) * (monster->state - 1);
            } else if (monster->has_frame_table) {
                frames = mtype->frame_table;
                entry->image += frames[monster->frame] * mtype->dir_frames;
            } else if (monster->big) {
                if (monster->type == 0x51) entry->image += (mtype->unk_19 * monster->top + monster->frame);
                else entry->image += mtype->dir_frames * monster->frame;
            } else entry->image += mtype->dir_frames * monster->frame;
            view_project_point(monster->row, monster->col, entry, &entry->dist);
            entry->box_x0 = 0;
            entry->box_x1 = 0;
            entry->box_y0 = 0;
            entry->box_y1 = 0;
            if (entry->dist > g_view_fog_limit) {
                entry->box_x0 = 0;
                entry->box_x1 = 0;
                entry->box_y0 = 0;
                entry->box_y1 = 0;
                entry->unk_0c = mtype->unk_27;
                if (entry->dist != 0) {
                    if (count != DRAW_LIST_MAX) count++;
                    if (monster->state != 3) view_pick_sprite_frame(monster, entry, 0, monster->type, mtype->dir_frames);
                    if (mtype->light) view_add_light_source(mtype->light, monster->cell);
                    entry->kind = 0;
                    entry->idx = i;
                    entry->dist += DIST_DRAWN;
                    view_sprite_screen_box(entry, 0x28);
                    entry->box_y0 += 0x20;
                    entry->box_y1 += 0x20;
                    entry->dist -= DIST_DRAWN;
                }
            }
        }
    }
    return count;
}
#undef g_monster_types

/* Adds the visible fixtures (doors and wall objects on a seen cell, nearer than the fog limit) to the draw list from entry
   count on and returns the new count (capped at 400).  Image number = type's image base + frame * frames per
   direction; clickable types also get a screen box for hit testing. */
int view_collect_fixtures(int count)
{
    int i; struct DE *entry; struct MO *fixture;
    for (i = 0; i < B00075618_b1.n_fixtures; i++) {
        entry = (struct DE *)((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES) + count;
        fixture = g_fixtures + i;
        if (g_level_map[fixture->cell].seen) {
            entry->image = g_fixture_types[fixture->type * SPRITE_TYPE_SIZE + 4] * fixture->frame;
            entry->image += *(unsigned short *)(g_fixture_types + fixture->type * SPRITE_TYPE_SIZE);
            entry->unk_0c = 0;
            view_project_point(fixture->row, fixture->col, entry, &entry->dist);
            entry->box_x0 = 0;
            entry->box_x1 = 0;
            entry->box_y0 = 0;
            entry->box_y1 = 0;
            if (entry->dist != 0 && entry->dist > g_view_fog_limit) {
                if (fixture_type_is_clickable(fixture->type)) {
                    entry->dist += DIST_DRAWN;
                    view_sprite_screen_box(entry, 0x28);
                    entry->box_y0 += 0x20;
                    entry->box_y1 += 0x20;
                    entry->dist -= DIST_DRAWN;
                }
                if (count != DRAW_LIST_MAX) count++;
                view_pick_sprite_frame(fixture, entry, 1, fixture->type, g_fixture_types[fixture->type * SPRITE_TYPE_SIZE + 4]);
                if (g_fixture_types[fixture->type * SPRITE_TYPE_SIZE + 6]) view_add_light_source(g_fixture_types[fixture->type * SPRITE_TYPE_SIZE + 6], fixture->cell);
                entry->kind = 1;
                entry->idx = i;
            }
        }
    }
    return count;
}

struct DEI { short column; unsigned short dist; short image, idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
struct MOI { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, item; short timer, unk_12; unsigned short unk_bits0 : 6, frame : 3, unk_bits9 : 7; };
extern struct MOI g_floor_items[];
 
/* Adds the visible items lying on the floor to the draw list from entry count on; returns the new count (capped at 400).
   Image number from the item type (image base at +0x28, direction frames at +0x2a, light at +0x2b). */
int view_collect_floor_items(int count)
{
    int i; struct DEI *entry; struct MOI *floor_item;
    for (i = 0; i < B00075618_b1.n_floor_items; i++) {
        entry = (struct DEI *)((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES) + count;
        floor_item = g_floor_items + i;
        if (g_level_map[floor_item->cell].seen) {
            entry->image = ((unsigned char *)g_item_types)[floor_item->item * ITEM_TYPE_SIZE + 0x2a] * floor_item->frame;
            entry->image += *(short *)(((unsigned char *)g_item_types) + floor_item->item * ITEM_TYPE_SIZE + 0x28);
            entry->unk_0c = 0;
            view_project_point(floor_item->row, floor_item->col, entry, &entry->dist);
            entry->box_x0 = 0;
            entry->box_x1 = 0;
            entry->box_y0 = 0;
            entry->box_y1 = 0;
            if (entry->dist != 0 && entry->dist > g_view_fog_limit) {
                if (count != DRAW_LIST_MAX) count++;
                view_pick_sprite_frame(floor_item, entry, 2, floor_item->item, ((unsigned char *)g_item_types)[floor_item->item * ITEM_TYPE_SIZE + 0x2a]);
                if (((unsigned char *)g_item_types)[floor_item->item * ITEM_TYPE_SIZE + 0x2b]) view_add_light_source(((unsigned char *)g_item_types)[floor_item->item * ITEM_TYPE_SIZE + 0x2b], floor_item->cell);
                entry->kind = 2;
                entry->idx = i;
                entry->dist += DIST_DRAWN;
                view_sprite_screen_box(entry, 0x28);
                entry->box_y0 += 0x20;
                entry->box_y1 += 0x20;
                entry->dist -= DIST_DRAWN;
            }
        }
    }
    return count;
}

extern struct MO g_missiles[];
extern int g_missile_count; extern unsigned char *g_missile_types;
/* Adds the visible missiles (spell projectiles) to the draw list from entry count on; returns the new count (capped at 400).
   Missile types 0, 3, 4 and 7 (flames) flicker: while showing the frame at image base + 4 they randomly switch to the
   frames at image base + 8 and + 9. */
int view_collect_missiles(int count)
{
    int i; struct DE *entry; struct MO *missile;
    for (i = 0; i < g_missile_count; i++) {
        entry = (struct DE *)((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES) + count;
        missile = g_missiles + i;
        if (g_level_map[missile->cell].seen) {
            entry->image = g_missile_types[missile->type * SPRITE_TYPE_SIZE + 4] * missile->frame;
            entry->image += *(unsigned short *)(g_missile_types + missile->type * SPRITE_TYPE_SIZE);
            entry->unk_0c = 0;
            view_project_point(missile->row, missile->col, entry, &entry->dist);
            if (entry->dist != 0 && entry->dist > g_view_fog_limit) {
                if (count != DRAW_LIST_MAX) count++;
                view_pick_sprite_frame(missile, entry, 3, missile->type, g_missile_types[missile->type * SPRITE_TYPE_SIZE + 4]);
                if (missile->type == 0 || missile->type == 3 || missile->type == 4 || missile->type == 7) {
                    if (entry->image == *(unsigned short *)(g_missile_types + missile->type * SPRITE_TYPE_SIZE) + 4 + g_view_missile_base) {
                        if ((int)((unsigned)rand() * 10 >> 15) > 5) entry->image = *(unsigned short *)(g_missile_types + missile->type * SPRITE_TYPE_SIZE) + 8 + g_view_missile_base + ((unsigned)rand() * 2 >> 15);
                    }
                }
                if (g_missile_types[missile->type * SPRITE_TYPE_SIZE + 6]) view_add_light_source(g_missile_types[missile->type * SPRITE_TYPE_SIZE + 6], missile->cell);
                entry->kind = 3;
                entry->idx = i;
            }
        }
    }
    return count;
}

/* Returns the screen row of the Detect label above a monster at distance d (a function of the sprite's scale;
   only expanded inline by the compiler, this copy stays). */
int view_label_row(int d)
{
    int row;
    d /= 2;
    row = 0x84 - d / 2 + d / 8;
    row += d / 2;
    return row;
}

struct DE5 { unsigned short column, dist, image, idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
struct O5 { int row, col; unsigned char f80 : 3, glow : 1, f84 : 4; unsigned char unk_9, unk_a, fb; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
struct IT5 { unsigned char f0; unsigned char b0 : 1, big : 1, b2 : 6; unsigned char rest[0x14]; };
struct TY5 { unsigned char pad[0x31]; unsigned char nolabel : 1, b1 : 7; unsigned char rest[0x13]; };
#define g_floor_item0_state ((struct IT5 *)((char *)&g_floor_items + 20)) /* STANDIN: view, g_floor_items + 0x14 */
 extern char *g_res_base_hud; extern short g_detect_undead_count, g_detect_enemies_count;
extern void *memset(void *, int, unsigned);
extern void gfx_get_clip(int *), gfx_draw_res_clip(int, int, int, int, int);

/* Builds and draws the sprite part of the 3D view for the current page: clears the draw list, collects monsters,
   fixtures, floor items and missiles, draws the walls (view_draw_walls), then draws the entries farthest first
   (picking the entry with the largest distance each time and marking it drawn by adding the 0x7d00 bias).  Type 8
   monsters are drawn in two layers, two-layer fixtures and big floor items with a second image; a glowing monster
   gets a halo sprite.  While Detect Undead / Detect Enemies is active the clip is widened and a label is drawn above
   the monster (undead, or any enemy for Detect Enemies; monsters of types below 0x22).
   NOTE (original behaviour): only the first 0x1130 bytes (200 entries) of the page's list are cleared although a
   page holds 400 entries; the entries used are all initialised when collected. */
void view_draw_sprites(void)
{
    int saved_clip[4] = { 0 };
    int best_dist, rank, best_index; struct DE5 *entry; int j;
    memset((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES, 0, 0x1130);
    g_view_draw_count[g_draw_page] = 0;
    g_view_draw_count[g_draw_page] = view_collect_monsters(g_view_draw_count[g_draw_page]);
    g_view_draw_count[g_draw_page] = view_collect_fixtures(g_view_draw_count[g_draw_page]);
    g_view_draw_count[g_draw_page] = view_collect_floor_items(g_view_draw_count[g_draw_page]);
    g_view_draw_count[g_draw_page] = view_collect_missiles(g_view_draw_count[g_draw_page]);
    view_draw_walls();
    if (g_view_draw_count[g_draw_page]) {
        if (g_detect_undead_count || g_detect_enemies_count) {
            gfx_get_clip(saved_clip);
            gfx_set_clip(4, 0x20, 0x103, 0x11f);
        }
        for (rank = 0; rank < g_view_draw_count[g_draw_page]; rank++) {
            best_dist = DIST_DRAWN;
            j = 0;
            entry = (struct DE5 *)((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES);
            while (j < g_view_draw_count[g_draw_page]) {
                if (entry->dist < best_dist) {
                    best_dist = entry->dist;
                    best_index = j;
                }
                j++;
                entry = (struct DE5 *)((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES) + j;
            }
            entry = (struct DE5 *)((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES) + best_index;
            if (entry->kind == 0 && g_monsters[entry->idx].type == 8) {
                view_draw_scaled_sprite(entry->column, entry->image + 0x12, (entry->dist * 0x78 + 0x6c) / 0xd8, entry->unk_0c, 0x58, entry->dist);
                view_draw_scaled_sprite(entry->column, entry->image, (entry->dist * 0x78 + 0x6c) / 0xd8, entry->unk_0c, 0, entry->dist);
            } else {
                if (entry->kind == 1) {
                    if (fixture_type_is_two_layer(g_fixtures[entry->idx].type)) view_draw_scaled_sprite(entry->column, entry->image + 8, entry->dist, entry->unk_0c, 0x58, entry->dist);
                }
                if (entry->kind == 2) {
                    if (g_floor_item0_state[entry->idx].big) view_draw_scaled_sprite(entry->column, entry->image, entry->dist, entry->unk_0c, 0x3c, entry->dist);
                    else view_draw_scaled_sprite(entry->column, entry->image, entry->dist, entry->unk_0c, 0, entry->dist);
                } else view_draw_scaled_sprite(entry->column, entry->image, entry->dist, entry->unk_0c, 0, entry->dist);
            }
            if (entry->kind == 0) {
                if (((struct O5 *)g_monsters)[entry->idx].glow) view_draw_scaled_sprite(entry->column, g_view_missile_base + 0x41, entry->dist, entry->unk_0c, 0, entry->dist);
            }
            if (g_detect_undead_count || g_detect_enemies_count) if (entry->kind == 0) if (g_monsters[entry->idx].type < MON_TYPE_HOSTILE_BELOW) if (g_detect_enemies_count || !((struct TY5 *)g_monster_types)[g_monsters[entry->idx].type].nolabel)
                gfx_draw_res_clip(0, view_label_row(entry->dist), entry->column + 0x18, (int)(g_res_base_hud + 0x48), 0);
            entry->order = rank;
            entry->dist += DIST_DRAWN;
        }
        if (g_detect_undead_count || g_detect_enemies_count) gfx_set_clip(saved_clip[0], saved_clip[2], saved_clip[1], saved_clip[3]);
    }
}

unsigned short g_view_draw_count[2] = { 0 };
short g_detect_undead_count = 0;
short g_detect_enemies_count = 0;
