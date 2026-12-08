/* @modular CODE2 */
#include "c2state.h"
#include "records.h"
#include "codes.h"
#include "c2clock.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
/* @fragment CODE2:m2c0c0:14 */

#include "world.h"
/* Finds the 10-byte wall object record of map cell (col,row) in the per-column object list, then in the door
   list; 0 when none. */
unsigned char *level_find_cell_object(int col, int row)
{
    unsigned char *entry, *door_list;
    if (col >= gd->level_header.width || row >= gd->level_header.height) return 0;
    entry = P32_GET(g_level_col_wall_objects[col]);
    if (entry) {
        while (1) {
            if (*entry == 0 && !(*(int *)(entry + 1) & 0x10)) break;
            if (entry[4] == row) return entry;
            entry += 10;
        }
    }
    door_list = P32_GET(g_level_col_doors[col]);
    if (door_list) {
        for (entry = door_list; *entry; entry += 10) if (entry[4] == row) return entry;
    }
    return 0;
}

#include "world.h"
/* Returns the open state of the door at map cell pos shifted left 12 bits (0x8000 when no door), 0 outside the
   map. */
unsigned short level_door_open_state(int pos)
{
    int w = gd->level_header.width;
    int y = pos / w, x = pos % w;
    unsigned char *p, *q;
    if (x >= w) return 0;
    if (y >= gd->level_header.height) return 0;
    q = P32_GET(g_level_col_doors[x]);
    if (q) {
        p = q;
        if (*q) do {
            if (p[4] == y) return p[6] << 12;
            p += 10;
        } while (*p);
    }
    return 0x8000;
}

#include "world.h"
/* Returns the low two bits of byte 1 of the wall object record of cell pos, 0 if none. */
unsigned short level_cell_object_facing(int pos)
{
    int w = gd->level_header.width;
    int y = pos / w, x = pos % w;
    unsigned char *p;
    if (x < w && y < gd->level_header.height && (p = P32_GET(g_level_col_wall_objects[x])) != 0) {
        while (1) {
            if (!(p[0] || (*(int *)(p + 1) & 0x10))) break;
            if (p[4] == y) return p[1] & 3;
            p += 10;
        }
    }
    return 0;
}
/* @modular CODE2 */

/* @fragment CODE2:m2c0c0:18 */

/* level_animate_wall_textures: swap the level's wall textures through the replacement table, then step the animated ones */
#include "world.h"
/* Per frame, replaces wall texture ids through the swap table and cycles the animated wall textures
   0x242..0x244 and 0x245..0x247. */
void level_animate_wall_textures(void)
{
    int i, j, done0, done2, t;
    for (i = 0; i < 63; i++) {
        done0 = done2 = 0;
        for (j = 0; j < 10; j++) {
            if (gd->level_header.wall_tex0[i] == g_wall_tex_swap[j].from && !done0) {
                gd->level_header.wall_tex0[i] = g_wall_tex_swap[j].to;
                done0 = 1;
            }
            if (gd->level_header.wall_tex2[i] == g_wall_tex_swap[j].from && !done2) {
                gd->level_header.wall_tex2[i] = g_wall_tex_swap[j].to;
                done2 = 1;
            }
        }
        if (gd->level_header.wall_tex0[i] >= 0x242 && gd->level_header.wall_tex0[i] <= 0x244) {
            t = gd->level_header.wall_tex0[i] + 1;
            if (t > 0x244) t = 0x242;
            gd->level_header.wall_tex0[i] = t;
            gd->level_header.wall_tex1[i] = t + 6;
        }
        if (gd->level_header.wall_tex2[i] >= 0x242 && gd->level_header.wall_tex2[i] <= 0x244) {
            t = gd->level_header.wall_tex2[i] + 1;
            if (t > 0x244) t = 0x242;
            gd->level_header.wall_tex2[i] = t;
            gd->level_header.wall_tex3[i] = t + 6;
        }
        if (gd->level_header.wall_tex0[i] >= 0x245 && gd->level_header.wall_tex0[i] <= 0x247) {
            t = gd->level_header.wall_tex0[i] + 1;
            if (t > 0x247) t = 0x245;
            gd->level_header.wall_tex0[i] = t;
            gd->level_header.wall_tex1[i] = t + 6;
        }
        if (gd->level_header.wall_tex2[i] >= 0x245 && gd->level_header.wall_tex2[i] <= 0x247) {
            t = gd->level_header.wall_tex2[i] + 1;
            if (t > 0x247) t = 0x245;
            gd->level_header.wall_tex2[i] = t;
            gd->level_header.wall_tex3[i] = t + 6;
        }
    }
}
