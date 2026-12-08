/* Fix test (phase 6, docs/fixes.md FIX_B139, FIX_B144), CODE.2: two functions of src/game/world/interact.c, one case per
   switch, chosen by the argument:
     b139  interact_click_switch with a wall texture that is no switch texture: the original's end test compares the
           zero-extended word with 0xffffffff and never ends the scan at the table's terminator, so the texture is looked
           up in the tables behind it (texture 0x195 is found in the door sound table and "hit" at row 0, column 0x10;
           B900: a texture matching nothing runs through the address space); with FIX_B139 the scan ends at the
           terminator 0xffff and the click is a miss.  A texture of the table is still hit (entry 0, the centre of its
           rectangle), and the terminator's own words 0xfffe / 0xffff are no switch.
     b144  floor_item_drop with the list full (300 items): the original drops the oldest entry, writes the new one at
           299 and still counts up to 301 (the next drop writes record 301, behind the table); with FIX_B144 the count
           stays at 300.  A drop into a list of 299 is unchanged (count 300).
   Expected values written by hand (tests/expected-fix/). */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "records.h"
#include "world.h"
#include "t.h"
extern int interact_click_switch(int tex_row, int tex_col, unsigned wall_tex, unsigned char *sw);
extern void floor_item_drop(int screen_col, int item, int ident, int ocol, int orow, int thrown, int redraw);
extern struct placed_object g_floor_items[300];
extern unsigned short g_level_map[128 * 128];
extern unsigned char g_opt_step_movement;

static int sounds, scripts;
void snd_sfx_queue(int a, int b, int c, int d) { sounds++; (void)a; (void)b; (void)c; (void)d; }
void script_run_trigger(int n) { scripts++; (void)n; }
short move_can_stand_at(int r, int c, int k) { (void)r; (void)c; (void)k; return 1; }
void cursor_set_held_item(int a, int b) { (void)a; (void)b; }

static int click(int row, int col, unsigned tex)
{
    unsigned char sw[10]; int r;
    memset(sw, 0, sizeof sw); sw[1] = 0x04; sw[4] = 5; sw[5] = 7;      /* enabled, position 0; the cell (5, 7) */
    sounds = scripts = 0;
    r = interact_click_switch(row, col, tex, sw);
    t_line("switch tex=%04x row=%x col=%x -> %d sounds=%d scripts=%d position=%d", tex, row, col, r, sounds, scripts, sw[1] & 3);
    return r;
}

int main(int argc, char **argv)
{
    const char *c = argc > 1 ? argv[1] : "";
    if (!strcmp(c, "b139")) {
        unsigned char *tab; unsigned tex;
        { extern unsigned short g_switch_hit_table; tab = (unsigned char *)&g_switch_hit_table; }
        t_check("fix.B139 switch on", FIX_B139, 1);
        memset(&g_level_header, 0, sizeof g_level_header); g_level_header.width = 40; g_level_header.height = 40;
        tex = tab[0] | tab[1] << 8;
        t_check("entry 0 centre is hit", click((tab[3] + tab[5]) / 2, (tab[2] + tab[4]) / 2, tex), 1);
        t_check("texture 0x195 (door sound table) is no switch", click(0, 0x10, 0x195), 0);
        t_check("texture 0x196 is no switch", click(0, 0x0e, 0x196), 0);
        t_check("texture 0xfffe is no switch", click(0xff, 0xff, 0xfffe), 0);
        t_check("texture 0xffff is no switch", click(0xff, 0xff, 0xffff), 0);
    } else if (!strcmp(c, "b144")) {
        int k;
        t_check("fix.B144 switch on", FIX_B144, 1);
        memset(&g_level_header, 0, sizeof g_level_header); g_level_header.width = 40; g_level_header.height = 40;
        memset(g_floor_items, 0, sizeof g_floor_items); g_opt_step_movement = 0;
        for (k = 0; k < 300; k++) g_floor_items[k].type = (unsigned short)(k + 1);
        g_level_header.n_floor_items = 299;
        floor_item_drop(0x80, 0x51, 1, 5 << 16 | 0x1234, 7 << 16 | 0x4321, 0, 0);
        t_check("drop into 299: count", g_level_header.n_floor_items, 300);
        t_check("drop into 299: record 299's type", g_floor_items[299].type, 0x51);
        floor_item_drop(0x80, 0x52, 0, 6 << 16 | 0x1234, 8 << 16 | 0x4321, 0, 0);
        t_check("drop into 300: count", g_level_header.n_floor_items, 300);
        t_check("drop into 300: record 0's type (the oldest dropped)", g_floor_items[0].type, 2);
        t_check("drop into 300: record 298's type", g_floor_items[298].type, 0x51);
        t_check("drop into 300: record 299's type", g_floor_items[299].type, 0x52);
        t_check("drop into 300: record 299's cell", g_floor_items[299].cell, 8 * 40 + 6);
        floor_item_drop(0x80, 0x53, 0, 6 << 16 | 0x1234, 8 << 16 | 0x4321, 0, 0);
        t_check("drop again: count", g_level_header.n_floor_items, 300);
        t_check("drop again: record 299's type", g_floor_items[299].type, 0x53);
    } else t_line("unknown case %s", c);
    return t_done();
}
