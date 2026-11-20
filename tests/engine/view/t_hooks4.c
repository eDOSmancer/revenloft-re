/* Unit test, CODE.2, modular-only (docs/REFACTOR.md 6.4 step 3.13): the two questions of the ray caster in the engine's
   scene hooks (src/engine/view/scenehk.c): view_scene_door_state and view_scene_object_facing, which the hit routines
   of view_cast (raycast.asm) call where the original called level_door_open_state / level_cell_object_facing by
   name.  Unregistered: no cell holds a door (0x8000, what level_door_open_state returns for a cell without one) or a
   faced wall object (0); registered: the calls reach the registered functions with the cell and return their result
   (all 16 bits).  The game's functions are certified by mapq, the cast through the hooks by cast (registered there),
   view1 and rstep1 (game_init registers them).  Hand-written expectations: properties. */
/* covers: view_scene_door_state view_scene_object_facing view_set_scene_ops */
#include <stdio.h>
#include <string.h>
#include "t.h"
struct view_scene_ops {
    unsigned char *(*cell_object)(int col, int row); int (*fixture_has_box)(int type);
    unsigned short (*door_state)(int cell); unsigned short (*object_facing)(int cell);
};
extern void view_set_scene_ops(const struct view_scene_ops *);
extern unsigned short view_scene_door_state(int cell), view_scene_object_facing(int cell);
static char lg[200], b[40];
static unsigned short f_door(int c) { sprintf(b, " door(%d)", c); strcat(lg, b); return (unsigned short)(0x3000 + c); }
static unsigned short f_face(int c) { sprintf(b, " face(%d)", c); strcat(lg, b); return (unsigned short)(0xfff0 | (c & 3)); }
int main(void)
{
    int c, n;
    for (c = 0, n = 0; c < 0x4000; c += 7) n += view_scene_door_state(c) == 0x8000;
    t_check("unregistered: no door in any cell (of 2341)", n, 2341);
    for (c = 0, n = 0; c < 0x4000; c += 7) n += view_scene_object_facing(c) == 0;
    t_check("unregistered: no faced wall object in any cell (of 2341)", n, 2341);
    { struct view_scene_ops v; memset(&v, 0, sizeof v); v.door_state = f_door; v.object_facing = f_face; view_set_scene_ops(&v); memset(&v, 0, sizeof v); }
    t_check("registered: door_state(5)", view_scene_door_state(5), 0x3005);
    t_check("registered: object_facing(6)", view_scene_object_facing(6), 0xfff2);
    t_check("registered: door_state(16383)", view_scene_door_state(16383), (0x3000 + 16383) & 0xffff);
    t_line("registered: calls%s", lg);
    t_check("registered: the order of the calls", strcmp(lg, " door(5) face(6) door(16383)"), 0);
    return t_done();
}
