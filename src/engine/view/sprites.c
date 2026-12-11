/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#if FIX_B1122
extern void rng_draw_seed(unsigned); extern int rng_draw_next(void);   /* FIX_B1122: the drawing generator (src/core/rng.c) */
#endif
#include "c2lib.h"
#include "c2pf.h"
#include "records.h"
struct DE { short column; unsigned short dist; unsigned short image; short idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
extern short g_view_group_dir[10];
extern short g_cell_ring2[16];
/* @fragment CODE2:m3ac80:2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2game.h"
#include "c2level.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2res.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"

/* The 3D view's sprite list: collects the creatures, fixtures (doors and wall objects), floor items and missiles
   that are visible into the draw list of the current page, picks the animation frame for the viewing direction,
   sorts and draws them farthest first (view_draw_sprites).  Also holds the drawing predicate fixture_type_is_two_layer
   (the game's type predicates and view_target_at_cursor, what the cursor points at in the 3D view, are in
   src/game/monster/kinds.c since lane 4.M1).  A draw list entry (struct DE, 22 bytes; 400 per page, two pages) is: screen column, distance
   (depth), image number, index into the source table, kind (0 monster, 1 fixture, 2 floor item, 3 missile), draw
   order and the screen box of the sprite.  Entries with distance 0 are not visible. */

#include "world.h"
#include "codes.h"
#include "viewscn.h"   /* lane 4.G4: the game's objects through the scene description */
#define DIST_DRAWN           0x7d00     /* added to an entry's distance once drawn; also the "farther than anything" start */
#define MON_TYPE_HOSTILE_BELOW 0x22     /* monster types below this number are hostile (see mon_type_is_hostile) */
 extern int g_draw_page; extern unsigned char g_view_fog_limit;


/* fixture_type_is_clickable, mon_type_is_hostile, mon_type_is_talk_target, mon_type_is_bystander: src/game/monster/kinds.c (lane 4.M1) */


/* view_target_at_cursor: src/game/monster/kinds.c (lane 4.M1) */

#include "records.h"
 extern short g_cell_ring2[16];
/* Adds the light of a source of strength strength (1..3) on map cell source_cell to the shade of the screen columns whose
   wall cell is that cell (full strength) or in the ring of 8 touching cells (strength - 1; strength 3 also lights
   the second ring of 16 cells by 1).  Runs over all 256 column records. */
void view_add_light_source(int strength, int source_cell)
{
    int last_cell, j, i, shade;
    last_cell = -1;
    for (i = 0; i < 0x100; i++) {
        if (last_cell != gv->columns[i].cell) {
            last_cell = gv->columns[i].cell;
            shade = gv->columns[i].shade;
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
        gv->columns[i].shade = shade;
    }
}

/* True for the fixture types 0x3c .. 0x43, which are drawn as two sprite layers. */
int fixture_type_is_two_layer(int type)
{
    if (type >= 0x3c && type <= 0x43) return 1;
    return 0;
}

/* mon_nearest_hostile_dist: src/game/monster/kinds.c (lane 4.M1) */

#pragma pack(1)
struct OB { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, type; short timer, unk_12; unsigned short unk_bit0 : 1, state : 2, face : 3, unk_bits6 : 10; };
#pragma pack()
struct DE3 { unsigned short column, dist, image; short idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
extern short g_view_group_dir[10]; extern int g_sintab_param3;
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
#if FIX_B1130 && !defined(__WATCOMC__)
        angle += CAMERA_OR(facing, gvr->party_facing);
#else
        angle += gvr->party_facing;
#endif
        angle = angle - 0xb4 + g_view_scene.fixtures[g_view_group_fixture[group]].face * 0x2d;
    } else {
        angle = g_sintab_param3 - entry->column;
        angle /= 8;
#if FIX_B1130 && !defined(__WATCOMC__)
        angle += CAMERA_OR(facing, gvr->party_facing);
#else
        angle += gvr->party_facing;
#endif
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

#pragma pack(1)
struct OC { int row, col; unsigned char unk_8, unk_9, unk_a; unsigned char unk_b0 : 1, absent : 1, big : 1, has_frame_table : 1, unk_b4 : 4; unsigned short cell, type; short timer, unk_12; unsigned short unk_bit0 : 1, state : 2, face : 3, frame : 3, unk_bits9 : 5, top : 2; };
#pragma pack()
/* Adds the visible monsters (alive, on a seen cell, nearer than the fog limit) to the draw list of the page being drawn,
   from entry count on, and returns the new count (capped at 400).  The image number is the type's image base plus
   the frame for the state (attack states use the rows after the walking frames; state 3 picks a random frame, seeded
   from the monster number so it is stable, then the generator is reseeded from the tick count; type 8 has its own
   frame layout), then the sprite is projected and its screen box computed.  Monsters with light add it to the view
   columns (view_add_light_source). */
int view_collect_monsters(int count)
{
    int unused_zero, i; unsigned char *frames; struct DE *entry; struct OC *monster; struct monster_type *mtype;
    unused_zero = 0;
    for (i = 0; i < g_view_scene.level->n_monsters; i++) {
        if (((struct OC *)g_view_scene.monsters)[i].absent) continue;
        entry = (struct DE *)((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES) + count;
        monster = (struct OC *)g_view_scene.monsters + i;
        mtype = P32_GET(*g_view_scene.monster_types) + monster->type;
        if (((struct map_cell *)g_view_scene.map)[monster->cell].in_view) {
            if (monster->absent) continue;
            entry->image = mtype->image_base;
            if (monster->type == 8) {
                if (monster->top == 3) entry->image += (monster->frame + 0xc);
                else switch (monster->state) {
                case 3:
#if FIX_B1122
                    /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator */
                    entry->image += (((unsigned)rng_draw_next() * 2 >> 15) + 0xa);
#else
                    entry->image += (((unsigned)rng_next() * 2 >> 15) + 0xa);
#endif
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
                entry->image += mtype->frames * mtype->dir_frames;
#if FIX_B1122
                /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator, seeded as the original seeds the game's */
                rng_draw_seed(i);
                entry->image += ((unsigned)rng_draw_next() * 2 >> 15) * (mtype->unk_1a + 1);
                entry->image += mtype->unk_1a;
                entry->image += g_view_sprite_base[0];
#if FIX_B1130 && !defined(__WATCOMC__)
                if (!g_view_camera) rng_draw_seed(pf_ticks());  /* FIX_B1130: a presentation frame reads no clock */
#else
                rng_draw_seed(pf_ticks());
#endif
#else
                rng_seed(i);
                entry->image += ((unsigned)rng_next() * 2 >> 15) * (mtype->unk_1a + 1);
                entry->image += mtype->unk_1a;
                entry->image += g_view_sprite_base[0];
                rng_seed(pf_ticks());
#endif
            } else if (monster->state) {
                entry->image += mtype->frames * mtype->dir_frames;
                entry->image += (mtype->unk_1a + mtype->flee) * (monster->state - 1);
            } else if (monster->has_frame_table) {
                frames = MTYPE_FRAME_SEQ(mtype);
                entry->image += frames[monster->frame] * mtype->dir_frames;
            } else if (monster->big) {
                if (monster->type == 0x51) entry->image += (mtype->frames * monster->top + monster->frame);
                else entry->image += mtype->dir_frames * monster->frame;
            } else entry->image += mtype->dir_frames * monster->frame;
            view_project_point(monster->row, monster->col, &entry->column, &entry->dist);
            entry->box_x0 = 0;
            entry->box_x1 = 0;
            entry->box_y0 = 0;
            entry->box_y1 = 0;
            if (entry->dist > g_view_fog_limit) {
                entry->box_x0 = 0;
                entry->box_x1 = 0;
                entry->box_y0 = 0;
                entry->box_y1 = 0;
                entry->unk_0c = mtype->lift;
                if (entry->dist != 0) {
                    if (count != DRAW_LIST_MAX) count++;
                    if (monster->state != 3) view_pick_sprite_frame(monster, entry, 0, monster->type, mtype->dir_frames);
                    if (mtype->light) view_add_light_source(mtype->light, monster->cell);
                    entry->kind = 0;
                    entry->idx = i;
                    entry->dist += DIST_DRAWN;
                    view_sprite_screen_box((struct draw_entry *)entry, 0x28);
                    entry->box_y0 += 0x20;
                    entry->box_y1 += 0x20;
                    entry->dist -= DIST_DRAWN;
                }
            }
        }
    }
    return count;
}

/* Adds the visible fixtures (doors and wall objects on a seen cell, nearer than the fog limit) to the draw list from entry
   count on and returns the new count (capped at 400).  Image number = type's image base + frame * frames per
   direction; clickable types (the game's answer: g_view_scene_ops.fixture_has_box) also get a screen box for hit testing. */
struct view_scene_ops { unsigned char *(*cell_object)(int col, int row); int (*fixture_has_box)(int type); };
extern struct view_scene_ops g_view_scene_ops;   /* step 3.12: src/game/level/scene_ops.c */
int view_collect_fixtures(int count)
{
    int i; struct DE *entry; struct placed_object *fixture;
    for (i = 0; i < g_view_scene.level->n_fixtures; i++) {
        entry = (struct DE *)((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES) + count;
        fixture = g_view_scene.fixtures + i;
        if (((struct map_cell *)g_view_scene.map)[fixture->cell].in_view) {
            entry->image = (P32_GET(*g_view_scene.fixture_types))[fixture->type * OBJECT_TYPE_SIZE + 4] * fixture->frame;
            entry->image += *(unsigned short *)(P32_GET(*g_view_scene.fixture_types) + fixture->type * OBJECT_TYPE_SIZE);
            entry->unk_0c = 0;
            view_project_point(fixture->row, fixture->col, &entry->column, &entry->dist);
            entry->box_x0 = 0;
            entry->box_x1 = 0;
            entry->box_y0 = 0;
            entry->box_y1 = 0;
            if (entry->dist != 0 && entry->dist > g_view_fog_limit) {
                if (g_view_scene_ops.fixture_has_box(fixture->type)) {
                    entry->dist += DIST_DRAWN;
                    view_sprite_screen_box((struct draw_entry *)entry, 0x28);
                    entry->box_y0 += 0x20;
                    entry->box_y1 += 0x20;
                    entry->dist -= DIST_DRAWN;
                }
                if (count != DRAW_LIST_MAX) count++;
                view_pick_sprite_frame(fixture, entry, 1, fixture->type, (P32_GET(*g_view_scene.fixture_types))[fixture->type * OBJECT_TYPE_SIZE + 4]);
                if ((P32_GET(*g_view_scene.fixture_types))[fixture->type * OBJECT_TYPE_SIZE + 6]) view_add_light_source((P32_GET(*g_view_scene.fixture_types))[fixture->type * OBJECT_TYPE_SIZE + 6], fixture->cell);
                entry->kind = 1;
                entry->idx = i;
            }
        }
    }
    return count;
}

struct DEI { short column; unsigned short dist; short image, idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
#pragma pack(1)
struct MOI { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, item; short timer, unk_12; unsigned short unk_bits0 : 6, frame : 3, unk_bits9 : 7; };
#pragma pack()
 
/* Adds the visible items lying on the floor to the draw list from entry count on; returns the new count (capped at 400).
   Image number from the item type (image base at +0x28, direction frames at +0x2a, light at +0x2b). */
int view_collect_floor_items(int count)
{
    int i; struct DEI *entry; struct MOI *floor_item;
    for (i = 0; i < g_view_scene.level->n_floor_items; i++) {
        entry = (struct DEI *)((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES) + count;
        floor_item = (struct MOI *)g_view_scene.floor_items + i;
        if (((struct map_cell *)g_view_scene.map)[floor_item->cell].in_view) {
            entry->image = ((unsigned char *)P32_GET(*g_view_scene.item_types))[floor_item->item * ITEM_TYPE_SIZE + 0x2a] * floor_item->frame;
            entry->image += *(short *)(((unsigned char *)P32_GET(*g_view_scene.item_types)) + floor_item->item * ITEM_TYPE_SIZE + 0x28);
            entry->unk_0c = 0;
            view_project_point(floor_item->row, floor_item->col, &entry->column, &entry->dist);
            entry->box_x0 = 0;
            entry->box_x1 = 0;
            entry->box_y0 = 0;
            entry->box_y1 = 0;
            if (entry->dist != 0 && entry->dist > g_view_fog_limit) {
                if (count != DRAW_LIST_MAX) count++;
                view_pick_sprite_frame(floor_item, entry, 2, floor_item->item, ((unsigned char *)P32_GET(*g_view_scene.item_types))[floor_item->item * ITEM_TYPE_SIZE + 0x2a]);
                if (((unsigned char *)P32_GET(*g_view_scene.item_types))[floor_item->item * ITEM_TYPE_SIZE + 0x2b]) view_add_light_source(((unsigned char *)P32_GET(*g_view_scene.item_types))[floor_item->item * ITEM_TYPE_SIZE + 0x2b], floor_item->cell);
                entry->kind = 2;
                entry->idx = i;
                entry->dist += DIST_DRAWN;
                view_sprite_screen_box((struct draw_entry *)entry, 0x28);
                entry->box_y0 += 0x20;
                entry->box_y1 += 0x20;
                entry->dist -= DIST_DRAWN;
            }
        }
    }
    return count;
}

/* Adds the visible missiles (spell projectiles) to the draw list from entry count on; returns the new count (capped at 400).
   Missile types 0, 3, 4 and 7 (flames) flicker: while showing the frame at image base + 4 they randomly switch to the
   frames at image base + 8 and + 9. */
int view_collect_missiles(int count)
{
    int i; struct DE *entry; struct placed_object *missile;
    for (i = 0; i < *g_view_scene.missile_count; i++) {
        entry = (struct DE *)((char *)g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES) + count;
        missile = g_view_scene.missiles + i;
        if (((struct map_cell *)g_view_scene.map)[missile->cell].in_view) {
            entry->image = (P32_GET(*g_view_scene.missile_types))[missile->type * OBJECT_TYPE_SIZE + 4] * missile->frame;
            entry->image += *(unsigned short *)(P32_GET(*g_view_scene.missile_types) + missile->type * OBJECT_TYPE_SIZE);
            entry->unk_0c = 0;
            view_project_point(missile->row, missile->col, &entry->column, &entry->dist);
            if (entry->dist != 0 && entry->dist > g_view_fog_limit) {
                if (count != DRAW_LIST_MAX) count++;
                view_pick_sprite_frame(missile, entry, 3, missile->type, (P32_GET(*g_view_scene.missile_types))[missile->type * OBJECT_TYPE_SIZE + 4]);
                if (missile->type == 0 || missile->type == 3 || missile->type == 4 || missile->type == 7) {
                    if (entry->image == *(unsigned short *)(P32_GET(*g_view_scene.missile_types) + missile->type * OBJECT_TYPE_SIZE) + 4 + g_view_sprite_base[SPRITE_KIND_MISSILE]) {
#if FIX_B1122
                        /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator */
                        if ((int)((unsigned)rng_draw_next() * 10 >> 15) > 5) entry->image = *(unsigned short *)(P32_GET(*g_view_scene.missile_types) + missile->type * OBJECT_TYPE_SIZE) + 8 + g_view_sprite_base[SPRITE_KIND_MISSILE] + ((unsigned)rng_draw_next() * 2 >> 15);
#else
                        if ((int)((unsigned)rng_next() * 10 >> 15) > 5) entry->image = *(unsigned short *)(P32_GET(*g_view_scene.missile_types) + missile->type * OBJECT_TYPE_SIZE) + 8 + g_view_sprite_base[SPRITE_KIND_MISSILE] + ((unsigned)rng_next() * 2 >> 15);
#endif
                    }
                }
                if ((P32_GET(*g_view_scene.missile_types))[missile->type * OBJECT_TYPE_SIZE + 6]) view_add_light_source((P32_GET(*g_view_scene.missile_types))[missile->type * OBJECT_TYPE_SIZE + 6], missile->cell);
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

#define MONSTER_GLOW 0x08                /* monster flags (+8): drawn with a halo (item_use sets it) */
#define MTYPE_NO_LABEL 0x01              /* struct monster_type.flags_31: no Detect Undead label */
extern short g_detect_undead_count, g_detect_enemies_count;
#include <string.h>

/* Builds and draws the sprite part of the 3D view for the current page: clears the draw list, collects monsters,
   fixtures, floor items and missiles, draws the walls (view_draw_walls), then draws the entries farthest first
   (picking the entry with the largest distance each time and marking it drawn by adding the 0x7d00 bias).  Type 8
   monsters are drawn in two layers, two-layer fixtures and big floor items with a second image; a glowing monster
   gets a halo sprite.  While Detect Undead / Detect Enemies is active the clip is widened and a label is drawn above
   the monster (undead, or any enemy for Detect Enemies; monsters of types below 0x22).
   B630 (original): only the first 200 entries (0x1130 bytes) of the page's list are cleared although a page holds
   400; the fields a collector does not write (the missiles' click box) keep an older frame's values there.
   B631 (original, pinned): best_index stays unassigned when no undrawn entry is below the 0x7d00 bias (a projected
   distance of 0x7d00 or more, which view_project_point does not give).  The vertical offset (lift, the type's word
   at +0x27) is passed zero-extended, as the original reads it here. */
void view_draw_sprites(void)
{
    int saved_clip[4] = { 0 };
    int best_dist, rank, best_index, j, detect; struct draw_entry *entry; struct monster *monster;
    memset(g_view_draw_list[g_draw_page], 0, 200 * sizeof (struct draw_entry));     /* B630 */
    g_view_draw_count[g_draw_page] = 0;
    g_view_draw_count[g_draw_page] = view_collect_monsters(g_view_draw_count[g_draw_page]);
    g_view_draw_count[g_draw_page] = view_collect_fixtures(g_view_draw_count[g_draw_page]);
    g_view_draw_count[g_draw_page] = view_collect_floor_items(g_view_draw_count[g_draw_page]);
    g_view_draw_count[g_draw_page] = view_collect_missiles(g_view_draw_count[g_draw_page]);
    view_draw_walls();
    if (g_view_draw_count[g_draw_page] == 0) return;
    detect = g_detect_undead_count || g_detect_enemies_count;
    if (detect) {
        gfx_get_clip(saved_clip);
        gfx_set_clip(4, 0x20, 0x103, 0x11f);
    }
    for (rank = 0; rank < g_view_draw_count[g_draw_page]; rank++) {
        best_dist = DIST_DRAWN;
        for (j = 0; j < g_view_draw_count[g_draw_page]; j++) {
            if (g_view_draw_list[g_draw_page][j].distance < best_dist) {
                best_dist = g_view_draw_list[g_draw_page][j].distance;
                best_index = j;
            }
        }
        entry = &g_view_draw_list[g_draw_page][best_index];
        monster = &g_view_scene.monsters[entry->index];
        if (entry->kind == SPRITE_KIND_MONSTER && monster->type == 8) {
            view_draw_scaled_sprite(entry->col, entry->image + 0x12, (entry->distance * 0x78 + 0x6c) / 0xd8, entry->lift, 0x58, entry->distance);
            view_draw_scaled_sprite(entry->col, entry->image, (entry->distance * 0x78 + 0x6c) / 0xd8, entry->lift, 0, entry->distance);
        } else {
            if (entry->kind == SPRITE_KIND_FIXTURE && fixture_type_is_two_layer(g_view_scene.fixtures[entry->index].type))
                view_draw_scaled_sprite(entry->col, entry->image + 8, entry->distance, entry->lift, 0x58, entry->distance);
            if (entry->kind == SPRITE_KIND_FLOOR_ITEM && g_view_scene.floor_items[entry->index].flying)
                view_draw_scaled_sprite(entry->col, entry->image, entry->distance, entry->lift, 0x3c, entry->distance);
            else view_draw_scaled_sprite(entry->col, entry->image, entry->distance, entry->lift, 0, entry->distance);
        }
        if (entry->kind == SPRITE_KIND_MONSTER && (monster->flags & MONSTER_GLOW))
            view_draw_scaled_sprite(entry->col, g_view_sprite_base[SPRITE_KIND_MISSILE] + 0x41, entry->distance, entry->lift, 0, entry->distance);
        if (detect && entry->kind == SPRITE_KIND_MONSTER && monster->type < MON_TYPE_HOSTILE_BELOW
            && (g_detect_enemies_count || !((P32_GET(*g_view_scene.monster_types))[monster->type].flags_31 & MTYPE_NO_LABEL)))
            gfx_draw_res_clip(0, view_label_row(entry->distance), entry->col + 0x18, *g_view_scene.res_base_hud + 0x48, 0);
        entry->order = rank;
        entry->distance += DIST_DRAWN;
    }
    if (detect) gfx_set_clip(saved_clip[0], saved_clip[2], saved_clip[1], saved_clip[3]);
}
