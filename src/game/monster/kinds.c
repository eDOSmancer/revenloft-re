/* @modular CODE2 */
/* Monster and fixture kinds (docs/REFACTOR.md 4.6, game/monster/kinds.c): the type predicates of the click, AI and
   sound code, what the pointer is over in the 3D view and the distance to the nearest hostile monster.  Moved here
   from src/engine/view/sprites.c by lane 4.M1 (phase 4; they were game code in an engine file, docs/refactor/
   reclass.csv), in their order there and compiled with that file's options: WCC386 (-oe) expands
   fixture_type_is_clickable and mon_type_is_hostile in line into view_target_at_cursor and mon_nearest_hostile_dist,
   so the predicates stay ahead of them in one file (view_target_at_cursor would be game/ui/target.c otherwise). */
#include "c2state.h"
#include "c2lib.h"
#include "farproc.h"
#include "records.h"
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
#include "world.h"
#include "codes.h"
#define DIST_DRAWN           0x7d00     /* added to a draw list entry's distance once drawn (src/engine/view/sprites.c) */
#define MON_TYPE_HOSTILE_BELOW 0x22     /* monster types below this number are hostile (see mon_type_is_hostile) */
extern int g_draw_page;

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

struct DE2 { short column; unsigned short dist; unsigned short image, idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
#pragma pack(1)
struct SO2 { int row, col; unsigned char unk_8, unk_9, unk_a, fb; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
#pragma pack()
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
            if (mon_type_is_hostile(g->monsters[entry[i].idx].type)) {
                if ((int)(entry[i].dist - DIST_DRAWN) >> 3 < 0x39) continue;
            }
        }
        if ((entry[i].box_x0 <= x && entry[i].box_x1 >= x) && (entry[i].box_y0 <= y && entry[i].box_y1 >= y)) {
            if (entry[i].kind == 0) {
                type = g->monsters[entry[i].idx].type;
                if (mon_type_is_talk_target(type) || mon_type_is_bystander(type)) return 2;
                if (mon_type_is_hostile(type)) return 1;
            } else if (entry[i].kind == 1) {
                type = gw->fixtures[entry[i].idx].type;
                if (fixture_type_is_clickable(type)) return 2;
            }
        }
    }
    return 0;
}

/* Returns the distance in cells (rounded, at most 15) to the nearest living hostile monster (type 8 excluded): the larger
   of the row and column differences to the party. */
int mon_nearest_hostile_dist(void)
{
    {
        int i, nearest, dist;
        nearest = 0xf;
        for (i = 0; i < gd->level_header.n_monsters; i++) {
            if (g->monsters[i].absent) continue;
            if (g->monsters[i].type == 8) continue;
            if (mon_type_is_hostile(g->monsters[i].type)) {
                dist = math_abs(g->monsters[i].col - gw->party_x) > math_abs(g->monsters[i].row - gw->party_y) ? math_abs(g->monsters[i].col - gw->party_x) : math_abs(g->monsters[i].row - gw->party_y);
                dist += 0x8000;
                dist >>= 16;
                if (dist < nearest) nearest = dist;
            }
        }
        return nearest;
    }
}
