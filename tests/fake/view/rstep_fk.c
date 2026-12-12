/* Helpers of the render-step test (tests/integ/rstep1.txt, docs/REFACTOR.md 6.4 step 3.6), linked into that relinked
   program only.  They count the world steps a call of a rule function makes: every redraw of the 3D view
   (world_step_and_render) runs the world step once, between the decal and the sprite pass.
     fk_rs_mark       appends two counter records behind the level's lists, both on map cell 0x3fff (row and column
                      127.5: outside every level, so no ray crosses it, nothing draws it, no rule finds it there):
                        a monster with flags 0 and timer 30000 - the world step only decrements its timer, and only
                        while g_world_active is set ("active steps");
                        a fixture of the level's fixture type with the most animation frames (not 0x54, the door) - the
                        world step advances its frame on every call, active or not ("all steps", modulo that frame
                        count; the frame is a 3-bit field, so modulo 8 at most)
     fk_rs_count      DUMP.TXT: "steps active N all M mod P", then removes the two records again (when they are still
                      the last ones) and restores the list counts
     fk_rs_flame      spell_flame_strike on the first monster of the level that is present (not the counter)
     fk_rs_ray_fan    spell_ray_fan with the arguments of the 7-cell fan (-60..60 degrees, kind 8, 0x2100) from the party
     fk_rs_missile D  missile_launch(1, D, member 0, party row, party column)
     fk_rs_mirror S   story_mirror_touch(S) with wall texture slot S set to the mirror texture 0x242 for the call (the
                      slot and the pending story event are restored afterwards)
     fk_rs_redraw, fk_rs_eye, fk_rs_strahd     view_redraw_screen, spell_wizard_eye, story_strahd_returns
   Every function returns 0, so the log shows no stray eax of a void game function. */
#include "script.h"
#include "p32.h"
struct fk_rec22 { int row, col; int flags; unsigned short cell, type; short timer, count; unsigned short bits; };
struct fk_lev { unsigned char unk_0; short width, height, scenery_right, scenery_left; unsigned char wall_height;
                short wall_tex0[64], wall_tex1[64], wall_tex2[64], wall_tex3[64]; unsigned char unk_20a[0x80];
                short n_monsters, n_floor_items, n_fixtures; };
extern struct fk_lev g_level_header;
extern struct fk_rec22 g_monsters[100], g_fixtures[450];
extern P32T(uchar) g_fixture_types;
extern int g_party_x, g_party_y, g_pending_story_event;
extern void spell_flame_strike(int), spell_ray_fan(int, int, int, int, int, int, int, int, int, int), missile_launch(int, int, int, int, int);
extern int story_mirror_touch(int);
extern void view_redraw_screen(void), spell_wizard_eye(void), story_strahd_returns(void);

#define FK_CELL 0x3fff
#define FK_POS 0x7f8000
static int mon_at = -1, fix_at = -1, fix_period;
int fk_rs_mark(void)
{
    int i, t, best = -1, p = 0; struct fk_rec22 *r;
    mon_at = fix_at = -1; fix_period = 0;
    if (g_level_header.n_monsters < 100 && g_level_header.n_monsters > 0) {
        mon_at = g_level_header.n_monsters++; r = &g_monsters[mon_at];
        r->type = g_monsters[0].type;
        r->row = r->col = FK_POS; r->flags = 0; r->cell = FK_CELL; r->timer = 30000; r->count = 0; r->bits = 0;
    }
    for (i = 0; i < g_level_header.n_fixtures; i++) {
        t = g_fixtures[i].type;
        if (t != 0x54 && P32_GET(g_fixture_types)[t * 7 + 5] > p) { p = P32_GET(g_fixture_types)[t * 7 + 5]; best = t; }
    }
    if (best >= 0 && p >= 2 && g_level_header.n_fixtures < 450) {
        fix_at = g_level_header.n_fixtures++; r = &g_fixtures[fix_at];
        r->type = best; fix_period = p > 8 ? 8 : p;
        r->row = r->col = FK_POS; r->flags = 0; r->cell = FK_CELL; r->timer = 0; r->count = 0; r->bits = 0;
    }
    return 0;
}
int fk_rs_count(void)
{
    int active = -1, all = -1;
    if (mon_at >= 0) active = 30000 - g_monsters[mon_at].timer;
    if (fix_at >= 0) all = (g_fixtures[fix_at].bits >> 6) & 7;
    fk_out("  steps active %d all %d mod %d", active, all, fix_period);
    if (mon_at >= 0 && g_level_header.n_monsters == mon_at + 1) g_level_header.n_monsters--;
    if (fix_at >= 0 && g_level_header.n_fixtures == fix_at + 1) g_level_header.n_fixtures--;
    mon_at = fix_at = -1;
    return 0;
}
int fk_rs_flame(void)
{
    int i;
    for (i = 0; i < g_level_header.n_monsters; i++)
        if (i != mon_at && !(g_monsters[i].flags & 0x2000000)) { fk_out("  flame strike on monster %d", i); spell_flame_strike(i); return 0; }
    fk_out("  flame strike: no monster");
    return 0;
}
int fk_rs_ray_fan(void) { spell_ray_fan(-0x3c, 0x3c, 7, 5, 0x2100, 1, 8, 7, g_party_x, g_party_y); return 0; }
int fk_rs_missile(int dir) { missile_launch(1, dir, 0, g_party_y, g_party_x); return 0; }
int fk_rs_mirror(int slot)
{
    short old = g_level_header.wall_tex0[slot]; int ev = g_pending_story_event, r;
    g_level_header.wall_tex0[slot] = 0x242;
    r = story_mirror_touch(slot);
    g_level_header.wall_tex0[slot] = old;
    fk_out("  mirror touch %d returned %d, story event %d", slot, r, g_pending_story_event);
    g_pending_story_event = ev;
    return 0;
}
int fk_rs_redraw(void) { view_redraw_screen(); return 0; }
int fk_rs_eye(void) { spell_wizard_eye(); return 0; }
int fk_rs_strahd(void) { story_strahd_returns(); return 0; }
