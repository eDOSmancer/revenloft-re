/* @modular CODE2 */
#include "bssalign.h"
#include "records.h"
extern struct party_member g_party[4];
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
#include "c2pf.h"
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
#define g_member0_flags (*(unsigned char (*)[568])((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */
#include <stdlib.h>
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void text_draw_at(int, int, void *, int); extern void gfx_page_copy_region(int, int, int, int, int);
 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
#include "chars.h"
#define M000718e0_iO ((char *)&g_party)
extern void *mem_alloc(int); extern void gfx_page_show_back(void), gfx_set_draw_page(unsigned char), dialogue_expand_alternatives(unsigned char *, char *, int);
#undef M000718e0_iO
#include "chars.h"
#define M000718f0_hO (*(unsigned short *)((char *)&g_member0_flags)) /* STANDIN: the first bytes of the object */
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
#undef M000718e0_iO
#include "chars.h"
extern unsigned clock_game_ticks(void);
extern unsigned clock_game_ticks(void);
#include <string.h>
#define M000718e0_iO ((struct CHR *)&g_party)
struct CHR { char name[0x10]; unsigned short st; char p12[0x122]; unsigned char slow : 1, b1 : 7; char rest[0x113]; };
#undef M000718e0_iO
#define g_member0_hp (*(short *)((char *)&g_party + 28)) /* STANDIN: view, g_party + 0x1c */
#define g_member0_maxhp (*(short *)((char *)&g_party + 30)) /* STANDIN: view, g_party + 0x1e */
#define CH16(o) (*(unsigned short *)((char *)&M000718f0_hO + (o)))
#define HP(o) (*(short *)((char *)&g_member0_hp + (o)))
#define MAXHP(o) (*(short *)((char *)&g_member0_maxhp + (o)))
/* @fragment CODE2:m2c0c0:14 */

#undef CH16
#undef HP
#undef MAXHP
#include "world.h"
 extern unsigned char *g_level_col_wall_objects[], *g_level_col_doors[];
/* Finds the 10-byte wall object record of map cell (col,row) in the per-column object list, then in the door
   list; 0 when none. */
unsigned char *level_find_cell_object(int col, int row)
{
    unsigned char *entry, *door_list;
    if (col >= g_level_header.width || row >= g_level_header.height) return 0;
    entry = g_level_col_wall_objects[col];
    if (entry) {
        while (1) {
            if (*entry == 0 && !(*(int *)(entry + 1) & 0x10)) break;
            if (entry[4] == row) return entry;
            entry += 10;
        }
    }
    door_list = g_level_col_doors[col];
    if (door_list) {
        for (entry = door_list; *entry; entry += 10) if (entry[4] == row) return entry;
    }
    return 0;
}

#include "world.h"
 extern unsigned char *g_level_col_doors[];
/* Returns the open state of the door at map cell pos shifted left 12 bits (0x8000 when no door), 0 outside the
   map. */
unsigned short level_door_open_state(int pos)
{
    int w = g_level_header.width;
    int y = pos / w, x = pos % w;
    unsigned char *p, *q;
    if (x >= w) return 0;
    if (y >= g_level_header.height) return 0;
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

#include "world.h"
 extern unsigned char *g_level_col_wall_objects[];
/* Returns the low two bits of byte 1 of the wall object record of cell pos, 0 if none. */
unsigned short level_cell_object_facing(int pos)
{
    int w = g_level_header.width;
    int y = pos / w, x = pos % w;
    unsigned char *p;
    if (x < w && y < g_level_header.height && (p = g_level_col_wall_objects[x]) != 0) {
        while (1) {
            if (!(p[0] || (*(int *)(p + 1) & 0x10))) break;
            if (p[4] == y) return p[1] & 3;
            p += 10;
        }
    }
    return 0;
}
/* @modular CODE2 */
extern void gfx_draw_image(int, int, int, int); extern int res_get(int, int);
#include "world.h"
#define M000718e0_iO ((char *)&g_party)
#define clock_game_ticks ((int (*)(void))clock_game_ticks)
#define res_get ((unsigned char *(*)(int, int))res_get)
#define CH(i, o) (M000718e0_iO + (i) * MEMBER_SIZE + (o))
/* @fragment CODE2:m2c0c0:18 */

#undef M000718e0_iO
#undef clock_game_ticks
#undef res_get
#undef CH
/* level_animate_wall_textures: swap the level's wall textures through the replacement table, then step the animated ones */
#include "world.h"
struct REPL { unsigned short from, to; };
extern struct REPL g_wall_tex_swap[10];
/* Per frame, replaces wall texture ids through the swap table and cycles the animated wall textures
   0x242..0x244 and 0x245..0x247. */
void level_animate_wall_textures(void)
{
    int i, j, done0, done2, t;
    for (i = 0; i < 63; i++) {
        done0 = done2 = 0;
        for (j = 0; j < 10; j++) {
            if (g_level_header.wall_tex0[i] == g_wall_tex_swap[j].from && !done0) {
                g_level_header.wall_tex0[i] = g_wall_tex_swap[j].to;
                done0 = 1;
            }
            if (g_level_header.wall_tex2[i] == g_wall_tex_swap[j].from && !done2) {
                g_level_header.wall_tex2[i] = g_wall_tex_swap[j].to;
                done2 = 1;
            }
        }
        if (g_level_header.wall_tex0[i] >= 0x242 && g_level_header.wall_tex0[i] <= 0x244) {
            t = g_level_header.wall_tex0[i] + 1;
            if (t > 0x244) t = 0x242;
            g_level_header.wall_tex0[i] = t;
            g_level_header.wall_tex1[i] = t + 6;
        }
        if (g_level_header.wall_tex2[i] >= 0x242 && g_level_header.wall_tex2[i] <= 0x244) {
            t = g_level_header.wall_tex2[i] + 1;
            if (t > 0x244) t = 0x242;
            g_level_header.wall_tex2[i] = t;
            g_level_header.wall_tex3[i] = t + 6;
        }
        if (g_level_header.wall_tex0[i] >= 0x245 && g_level_header.wall_tex0[i] <= 0x247) {
            t = g_level_header.wall_tex0[i] + 1;
            if (t > 0x247) t = 0x245;
            g_level_header.wall_tex0[i] = t;
            g_level_header.wall_tex1[i] = t + 6;
        }
        if (g_level_header.wall_tex2[i] >= 0x245 && g_level_header.wall_tex2[i] <= 0x247) {
            t = g_level_header.wall_tex2[i] + 1;
            if (t > 0x247) t = 0x245;
            g_level_header.wall_tex2[i] = t;
            g_level_header.wall_tex3[i] = t + 6;
        }
    }
}
