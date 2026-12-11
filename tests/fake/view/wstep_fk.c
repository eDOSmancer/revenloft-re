/* Helpers of the step-without-a-frame test (tests/integ/wstep1.txt; lane 6.E, stage E1: docs/REFACTOR.md 6.7), linked
   into that relinked program only.  They compare one world step made inside a frame with one made without a frame
   from the same state (same position, facing, level tables, pinned generator):
     fk_ws_save       remembers the state the paths start from: the map, the level header, monsters, fixtures,
                      missiles and their count, floor items, the party records, the per-column records, the crossed
                      cells of the cast and the two draw lists with their counts
     fk_ws_frame      the step inside a frame: world_step_and_render (with FIX_B1125 the main loop's frame,
                      world_step_frame: there world_step_and_render is the redraw without the step)
     fk_ws_keep       DUMP.TXT: the CRCs of the world's tables after the path just run (map, header, monsters, fixtures,
                      missiles, floor items, party, per-column records without their shade, crossed cells) and of the
                      columns' shade, kept as the frame's; then the saved state is put back (fk_ws_restore)
     fk_ws_sleeper I DC DR  monster I made an ambient sleeper at the party's cell + (DC, DR)
     fk_ws_unrendered the step without a frame: world_step_unrendered
     fk_ws_unstepped  the frame without the step: world_render_unstepped
     fk_ws_same       DUMP.TXT: the same CRCs after the path just run and, per table, "same" or "differs" against the
                      frame's (fk_ws_keep), "draw lists untouched" or "draw lists changed" against the saved state; then
                      the saved state is put back
     fk_ws_unchanged  DUMP.TXT: per world table, "unchanged" or "changed" against the saved state (a frame without the
                      step must leave monsters, fixtures, missiles and floor items as they were); then put back
   Every function returns 0, so the log shows no stray eax of a void game function. */
#include <string.h>
#include "script.h"
#include "fixes.h"
extern void world_step_and_render(void), world_step_unrendered(void), world_render_unstepped(void);
#if FIX_B1125
extern void world_step_frame(void);
#endif
extern unsigned short g_level_map[128 * 128];
extern unsigned char g_level_header[0x2a4], g_monsters[2200], g_fixtures[9900], g_missiles[3300], g_floor_items[6600];
extern unsigned char g_party[0x920], g_view_columns[7168], g_view_cast_cells[2048], g_view_draw_list[17600];
extern int g_missile_count;
extern unsigned short g_view_draw_count[2];

#define NT 10
static const struct { const char *name; void *p; unsigned n; } tb[NT] = {
    { "map", g_level_map, sizeof g_level_map }, { "header", g_level_header, 0x2a4 }, { "monsters", g_monsters, 2200 },
    { "fixtures", g_fixtures, 9900 }, { "missiles", g_missiles, 3300 }, { "items", g_floor_items, 6600 },
    { "nmissiles", &g_missile_count, 4 }, { "party", g_party, 0x920 }, { "columns", g_view_columns, 7168 },
    { "cells", g_view_cast_cells, 2048 },
};
#define COLUMNS 8                           /* tb[COLUMNS]: compared without the shade member (crc below) */
/* the CRC of table k; the column records without their shade (+0x18: the sprite pass adds the light sources' strength
   to it while it draws, view_add_light_source - drawing's, read by no rule) */
static unsigned long crc(int k)
{
    unsigned long c = 0; int i;
    if (k != COLUMNS) return fk_crc(0, tb[k].p, tb[k].n);
    for (i = 0; i < 256; i++) c = fk_crc(c, g_view_columns + i * 28, 24);
    return c;
}
static unsigned long shade_crc(void) { unsigned long c = 0; int i; for (i = 0; i < 256; i++) c = fk_crc(c, g_view_columns + i * 28 + 24, 4); return c; }
static unsigned long kept_shade;
#define SAVED_BYTES (32768L + 0x2a4 + 2200 + 9900 + 3300 + 6600 + 4 + 0x920 + 7168 + 2048)
static unsigned char saved[SAVED_BYTES], saved_list[17600]; static unsigned short saved_count[2];
static unsigned long kept[NT];

static void restore(void)
{
    int k; unsigned char *s = saved;
    for (k = 0; k < NT; k++) { memcpy(tb[k].p, s, tb[k].n); s += tb[k].n; }
    memcpy(g_view_draw_list, saved_list, sizeof saved_list); memcpy(g_view_draw_count, saved_count, sizeof saved_count);
}
int fk_ws_save(void)
{
    int k; unsigned char *s = saved;
    for (k = 0; k < NT; k++) { memcpy(s, tb[k].p, tb[k].n); s += tb[k].n; }
    memcpy(saved_list, g_view_draw_list, sizeof saved_list); memcpy(saved_count, g_view_draw_count, sizeof saved_count);
    return 0;
}
#if FIX_B1125
int fk_ws_frame(void) { world_step_frame(); return 0; }
#else
int fk_ws_frame(void) { world_step_and_render(); return 0; }
#endif
/* fk_ws_sleeper I DC DR: monster I made an ambient sleeper at the party's cell + (DC, DR), as fk_v_wake (view_fk.c) does
   without its frame: the world step wakes it when its cell is in view (bit 6) and the party is within 4 cells */
struct fk_mon { long row, col; unsigned long flags; unsigned short cell, type; short timer, count; unsigned short bits; };
int fk_ws_sleeper(int i, int dcol, int drow)
{
    extern long g_party_x, g_party_y; struct fk_mon *m = &((struct fk_mon *)g_monsters)[i];
    int col = (int)(g_party_x >> 16) + dcol, row = (int)(g_party_y >> 16) + drow;
    m->row = ((long)row << 16) | 0x8000; m->col = ((long)col << 16) | 0x8000; m->flags = 0x4000000UL;
    m->cell = (unsigned short)(row * *(unsigned short *)(g_level_header + 1) + col); m->timer = 0; m->bits = 0;
    return 0;
}
int fk_ws_unrendered(void) { world_step_unrendered(); return 0; }
int fk_ws_unstepped(void) { world_render_unstepped(); return 0; }
int fk_ws_keep(void)
{
    int k;
    for (k = 0; k < NT; k++) { kept[k] = crc(k); fk_out("  frame %s crc %08lx", tb[k].name, kept[k]); }
    kept_shade = shade_crc(); fk_out("  frame columns' shade crc %08lx", kept_shade);
    restore();
    return 0;
}
int fk_ws_same(void)
{
    int k, all = 1; unsigned long c;
    for (k = 0; k < NT; k++) {
        c = crc(k);
        fk_out("  unrendered %s crc %08lx: %s", tb[k].name, c, c == kept[k] ? "same" : "differs");
        if (c != kept[k]) all = 0;
    }
    c = shade_crc();
    fk_out("  unrendered columns' shade crc %08lx: %s", c, c == kept_shade ? "the same (no light source lit a column)" : "the cast's (the frame's sprite pass lit columns)");
    k = !memcmp(g_view_draw_list, saved_list, sizeof saved_list) && !memcmp(g_view_draw_count, saved_count, sizeof saved_count);
    fk_out("  step without a frame: %s as inside the frame; draw lists %s", all ? "the same tables" : "OTHER TABLES", k ? "untouched" : "CHANGED");
    restore();
    return 0;
}
int fk_ws_unchanged(void)
{
    int k; unsigned char *s = saved;
    for (k = 0; k < NT; k++) {
        if (k >= 2 && k <= 6) fk_out("  unstepped %s: %s", tb[k].name, memcmp(tb[k].p, s, tb[k].n) ? "CHANGED" : "unchanged");
        s += tb[k].n;
    }
    restore();
    return 0;
}
