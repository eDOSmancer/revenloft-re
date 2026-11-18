#include "farproc.h"
/* Module: level_init_neighbour_offsets, level_write_checked, level_save_work, story_possessed_speaks, level_set_monster_presence, level_enter */
/* names inside g_level_work_path (tools/dataview.py): views of the object the module defines */
#define g_level_work_digit_hundreds (*(char *)((char *)g_level_work_path + 0x8))
#define g_level_work_digit_tens (*(char *)((char *)g_level_work_path + 0x9))
#define g_level_work_digit_units (*(char *)((char *)g_level_work_path + 0xa))
/* ---- from build/var/mod/parts/p270ac.c */
/* level_init_neighbour_offsets @ 000270ac: fill the neighbour-offset tables for the current map width */
#include "world.h"
extern short g_cell_ring1[8], g_cell_ring2[16];
void level_init_neighbour_offsets(void)
{
    int w, w2;
    w = B00075618_b1.width;
    w2 = w * 2;
    g_cell_ring1[0] = -1;
    g_cell_ring1[1] = 1;
    g_cell_ring1[2] = -w;
    g_cell_ring1[3] = w;
    g_cell_ring1[4] = w - 1;
    g_cell_ring1[5] = w + 1;
    g_cell_ring1[6] = -1 - w;
    g_cell_ring1[7] = 1 - w;
    g_cell_ring2[0] = -2;
    g_cell_ring2[1] = 2;
    g_cell_ring2[2] = -w2;
    g_cell_ring2[3] = w2;
    g_cell_ring2[4] = w2 - 2;
    g_cell_ring2[5] = w2 + 2;
    g_cell_ring2[6] = -2 - w2;
    g_cell_ring2[7] = 2 - w2;
    g_cell_ring2[8] = -1 - w2;
    g_cell_ring2[9] = 1 - w2;
    g_cell_ring2[10] = w2 - 1;
    g_cell_ring2[11] = w2 + 1;
    g_cell_ring2[12] = w - 2;
    g_cell_ring2[13] = w + 2;
    g_cell_ring2[14] = -2 - w;
    g_cell_ring2[15] = 2 - w;
}

/* ---- from build/var/mod/parts/p271d0.c */
/* level_write_checked (write len bytes or report the error) and level_save_work: save the current level state to work\levNNN.dat: header, map rows, the two per-column object lists, monsters, items, doors, event table, map size, automap and the variable block, then the section offset table at offset 1 */
#include "world.h"
extern void pf_file_delete(char *), pf_file_close(int), sys_fatal(char *), automap_build_cells(void);
extern int pf_file_create(char *), pf_file_open_rw(char *), pf_file_seek(int, int, int), pf_file_write(void *, unsigned, int), automap_notes_size(void);
extern unsigned char g_level_save_inhibit, g_doors_moving, g_automap_cells[], g_automap_notes[];
extern char g_level_work_path[], *g_msg_no_work_space, *g_msg_work_open_error;


extern unsigned short g_level_map[];
extern unsigned char *g_level_col_wall_objects[], *g_level_col_doors[];
extern char g_monsters[], g_fixtures[2], g_floor_items[], *g_level_trigger_scripts;
void level_write_checked(void *p, int len, int fd)
{
    if (pf_file_write(p, len, fd) != len) sys_fatal(g_msg_no_work_space);
}

extern void pf_file_delete(char *), pf_file_close(int), sys_fatal(char *), automap_build_cells(void);
extern int pf_file_create(char *), pf_file_open_rw(char *), pf_file_seek(int, int, int), pf_file_write(void *, unsigned, int), automap_notes_size(void);
extern unsigned char g_level_save_inhibit, g_doors_moving, g_automap_cells[], g_automap_notes[];
extern char g_level_work_path[], *g_msg_no_work_space, *g_msg_work_open_error;
extern unsigned short g_level_map[];
extern unsigned char *g_level_col_wall_objects[], *g_level_col_doors[];
extern char g_monsters[], g_fixtures[2], g_floor_items[], *g_level_trigger_scripts;

void level_save_work(int lvl)
{
    int fd, c, n, o0, o1, o2, o3, o4, o5, o6;
    if (lvl == -1 || g_level_save_inhibit) return;
    g_level_work_digit_hundreds = lvl / 100 + '0';
    g_level_work_digit_units = lvl % 10 + '0';
    g_level_work_digit_tens = (lvl - lvl / 100 * 100) / 10 + '0';
    pf_file_delete(g_level_work_path);
    pf_file_close(pf_file_create(g_level_work_path));
    fd = pf_file_open_rw(g_level_work_path);
    if (fd == -1) sys_fatal(g_msg_work_open_error);
    o0 = 0x1d;
    pf_file_seek(0x1d, 0, fd);
    level_write_checked(((char *)&B00075618_b1), 0x2a4, fd);
    o1 = o0 + 0x2a4;
    for (n = 0; n < B00075618_b1.height; n++) {
        level_write_checked(&g_level_map[B00075618_b1.width * n], B00075618_b1.width * sizeof(short), fd);
        o1 += B00075618_b1.width * 2;
    }
    o2 = o1;
    for (c = 0; c < B00075618_b1.width; c++) {
        if (g_level_col_wall_objects[c]) {
            n = 0;
            while (g_level_col_wall_objects[c][n * 10] || *(int *)&g_level_col_wall_objects[c][n * 10 + 1] & 0x10) n++;
            level_write_checked(&n, 2, fd);
            o2 += 2;
            if (n) {
                level_write_checked(g_level_col_wall_objects[c], n * 10, fd);
                o2 += n * 10;
            }
        } else {
            n = 0;
            level_write_checked(&n, 2, fd);
            o2 += 2;
        }
    }
    level_write_checked(&g_doors_moving, 1, fd);
    o2++;
    for (c = 0; c < B00075618_b1.width; c++) {
        if (g_level_col_doors[c]) {
            n = 0;
            while (g_level_col_doors[c][n * 10]) n++;
            level_write_checked(&n, 2, fd);
            o2 += 2;
            if (n) {
                level_write_checked(g_level_col_doors[c], n * 10, fd);
                o2 += n * 10;
            }
        } else {
            n = 0;
            level_write_checked(&n, 2, fd);
            o2 += 2;
        }
    }
    level_write_checked(g_monsters, B00075618_b1.n_monsters * 0x16, fd);
    o3 = o2 + B00075618_b1.n_monsters * 0x16;
    level_write_checked(&B00075618_b1.n_fixtures, 2, fd);
    level_write_checked(g_fixtures, B00075618_b1.n_fixtures * 0x16, fd);
    o4 = o3 + B00075618_b1.n_fixtures * 0x16 + 2;
    level_write_checked(g_floor_items, B00075618_b1.n_floor_items * 0x16, fd);
    o5 = o4 + B00075618_b1.n_floor_items * 0x16;
    level_write_checked(g_level_trigger_scripts, 0x514, fd);
    o6 = o5 + 0x514;
    level_write_checked(&B00075618_b1.width, 2, fd);
    level_write_checked(&B00075618_b1.height, 2, fd);
    automap_build_cells();
    level_write_checked(g_automap_cells, B00075618_b1.width * B00075618_b1.height, fd);
    n = automap_notes_size();
    level_write_checked(&n, 4, fd);
    level_write_checked(g_automap_notes, n, fd);
    pf_file_seek(1, 0, fd);
    level_write_checked(&o0, 4, fd);
    level_write_checked(&o1, 4, fd);
    level_write_checked(&o2, 4, fd);
    level_write_checked(&o3, 4, fd);
    level_write_checked(&o4, 4, fd);
    level_write_checked(&o5, 4, fd);
    level_write_checked(&o6, 4, fd);
    pf_file_close(fd);
}

/* ---- from build/var/mod/parts/p27838.c */
/* story_possessed_speaks @ 00027838: per-day check: a party member who slept badly may fall ill unless the area is safe (branch 1: "{ r = 0; goto roll; }" keeps the original je continue; jmp roll, a bare goto would be folded into the test) */
/* story_possessed_speaks @ 00027838: per-day check: a party member who slept badly may fall ill unless the area is safe */
int rand(void);
extern int quest_flag_test(int); extern void hud_party_say(int, int);
extern unsigned char g_party[];
#define g_member0_flags (*(unsigned short *)((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */
 extern int g_level, g_speech_voice;
#define CH16(o) (*(unsigned short *)((char *)&g_member0_flags + (o)))
void story_possessed_speaks(void)
{
    int k, off, r;
    for (k = 0, off = 0; k < 4; k++, off += 0x248) {
        if (!(CH16(off) & 0x8000) && (CH16(off) & 0x100)) {
            CH16(off) &= 0xffbf;
            if (quest_flag_test(0x37)) {
                if (g_level != 0x15 && g_level != 0x14 && g_level != 10 && g_level != 0xb && g_level != 6 && g_level != 7 && g_level != 0x12 && g_level != 8 && g_level != 0xf) { r = 0; goto roll; }
            } else {
                if (g_level != 0x15 && g_level != 0x14 && g_level != 10 && g_level != 0xb && g_level != 0xc && g_level != 0x18 && g_level != 5 && g_level != 0x12 && g_level != 8 && g_level != 0xf) goto roll;
            }
            continue;
        roll:
            r = (unsigned)(rand() * 4) >> 15;
            g_speech_voice = r + 0x32;
            hud_party_say(k, r + 0x15f);
            CH16(off) |= 0x40;
        }
    }
}

#undef CH16
/* ---- from build/var/mod/parts/p27a68.c */
extern void story_possessed_speaks(void); /* module prototype */
/* level_set_monster_presence @ 00027a68: daily update, then decide for every monster whether it is hidden today (time of day, area, quest flags) */
#include "world.h"
#define M00064d80_ay ((struct O *)g_monsters)
struct O { int row; int col; int d8; unsigned short cell, type; short timer, hp; unsigned short st; };
  extern unsigned g_time_of_day; extern int g_level; extern unsigned char *g_monster_types;
 extern int mon_type_is_hostile(int), quest_flag_test(int), FUN_0002c328(int, int, int, int);
#pragma aux FUN_0002c328 modify [ebx ecx edx];
void level_set_monster_presence(void)
{
    int i, hide, h;
    story_possessed_speaks();
    for (i = 0; i < B00075618_b1.n_monsters; i++) {
        hide = 0;
        ((unsigned char *)&M00064d80_ay[i])[0xb] &= ~2;
        if (mon_type_is_hostile(M00064d80_ay[i].type) && M00064d80_ay[i].hp <= 0) hide = 1;
        h = g_time_of_day >> 16;
        switch (M00064d80_ay[i].type) {
        case 0: if ((g_level == 0x12 || g_level == 0x1f) && h > 4 && h < 0x15) hide = 1; break;
        case 6: if ((g_level == 0x19 || g_level == 0x1a) && h > 4 && h < 0x15) hide = 1; break;
        case 0x11: if (g_level == 0x12 && h > 4 && h < 0x15) hide = 1; break;
        case 0x15: case 0x50: if (g_level == 0x18 && h > 4 && h < 0x15) hide = 1; break;
        case 0x18: case 0x1a: if (g_level == 0xb && h > 4 && h < 0x15) hide = 1; break;
        case 8: if (!quest_flag_test(0x3a)) hide = 1; break;
        case 0xf: if (quest_flag_test(0x28) && quest_flag_test(0x29)) hide = 1; break;
        default:
            switch ((int)M00064d80_ay[i].type) {
            case 0x22: if (quest_flag_test(0x1d) == 1) hide = 1; break;
            case 0x24: if (quest_flag_test(0x1e) == 1) hide = 1; break;
            case 0x26: if (quest_flag_test(0x8) == 1 || quest_flag_test(0x13) == 1) hide = 1; break;
            case 0x27: if (quest_flag_test(0xe) == 1 || quest_flag_test(0xd) == 1 || quest_flag_test(0x18) == 1) hide = 1; break;
            case 0x28: if (!quest_flag_test(0xe) || quest_flag_test(0xd) == 1 || quest_flag_test(0x18) == 1) hide = 1; break;
            case 0x29: if (quest_flag_test(0x2c) == 1) hide = 1; break;
            case 0x2c: if (quest_flag_test(0x6) == 1 || quest_flag_test(0x11) == 1 || !quest_flag_test(0x30)) hide = 1; break;
            case 0x2d: if (quest_flag_test(0x4) == 1 || quest_flag_test(0xf) == 1 || quest_flag_test(0x19) == 1) hide = 1; break;
            case 0x2e: if (quest_flag_test(0x7) == 1 || quest_flag_test(0x12) == 1 || quest_flag_test(0x1b) == 1) hide = 1; break;
            case 0x2f: if (quest_flag_test(0x7) == 1 || quest_flag_test(0x12) == 1 || !quest_flag_test(0x1b)) hide = 1; break;
            case 0x30: if (quest_flag_test(0x9) == 1 || quest_flag_test(0x45) == 1 || quest_flag_test(0x14) == 1) hide = 1; break;
            case 0x31: if (quest_flag_test(0xa) == 1 || quest_flag_test(0x15) == 1 || quest_flag_test(0x23) == 1) hide = 1; break;
            case 0x33: if (quest_flag_test(0x2d) == 1) hide = 1; break;
            case 0x34: if (quest_flag_test(0x2f) == 1) hide = 1; break;
            case 0x35: if (quest_flag_test(0x2e) == 1) hide = 1; break;
            case 0x36: if (quest_flag_test(0x2f) == 1 || !quest_flag_test(0x39)) hide = 1; break;
            case 0x37: if (quest_flag_test(0x27) == 1) hide = 1; break;
            case 0x39: if (quest_flag_test(0x2c) == 1) hide = 1; break;
            case 0x2a: case 0x3a: if (!quest_flag_test(0x2c)) hide = 1; break;
            case 0x3d: if (quest_flag_test(0xc) == 1 || quest_flag_test(0x17) == 1) hide = 1; break;
            case 0x3f: if (quest_flag_test(0x5) == 1 || quest_flag_test(0x10) == 1 || quest_flag_test(0x1c) == 1) hide = 1; break;
            case 0x40: if (quest_flag_test(0xb) == 1 || quest_flag_test(0x16) == 1) hide = 1; break;
            case 0x42: if (!quest_flag_test(0x1e)) hide = 1; break;
            case 0x43: if (quest_flag_test(0x4) == 1 || quest_flag_test(0xf) == 1 || !quest_flag_test(0x19)) hide = 1; break;
            case 0x44: if (quest_flag_test(0xa) == 1 || quest_flag_test(0x15) == 1 || !quest_flag_test(0x23)) hide = 1; break;
            case 0x45: if (quest_flag_test(0x5) == 1 || quest_flag_test(0x10) == 1 || !quest_flag_test(0x1c)) hide = 1; break;
            case 0x46: if (!quest_flag_test(0x1d)) hide = 1; break;
            case 0x47: if (quest_flag_test(0x2f) == 1 || !quest_flag_test(0x39)) hide = 1; break;
            case 0x4e:
                if (quest_flag_test(0x25)) {
                    M00064d80_ay[i].type = 1;
                    M00064d80_ay[i].d8 = 0x10000000;
                    M00064d80_ay[i].hp = FUN_0002c328(g_monster_types[M00064d80_ay[i].type * 0x45 + 0x1d], 8, 0, 0);
                }
                break;
            case 0x52: if (quest_flag_test(0x14) == 1 || quest_flag_test(0x9) == 1) hide = 1; break;
            }
            break;
        }
        if (hide) ((unsigned char *)&M00064d80_ay[i])[0xb] |= 2;
    }
}

#undef M00064d80_ay
/* ---- from build/var/mod/parts/p281b4.c */
extern void level_init_neighbour_offsets(void); /* module prototype */
extern void level_save_work(int lvl); /* module prototype */
extern void level_set_monster_presence(void); /* module prototype */
/* Round 42 (module 0x270ac, real 10.0a, about 900 compiles incl. climbs): matched in module context. (1) `rec` declared in the `if (from == 1)` block (49 -> 12 instruction lines: the frame slots); (2) the count loop indexes the temporary list (`(tmp + j * 10)[5]`, recipe 125: the stepped pointer is the compiler's, initialised after the zero-trip test); (3) `for (j = 0, o = 0; ...)` in both copy loops (j's zero store is scheduled ahead of the memset call); (4) `(0x80 - b2) * g_opt_distancing` operand order (recipe 89); (5) the b4 compare value held in j, not t (one conflict node fewer: flips the p / j tie at savings 6522, tietrace class A); (6) declaration order from tools/declclimb.py. A hand-rotated count loop (`j = 0; if (j < cnt) { p = tmp; do ... }`) with t also matches; not kept (unnatural). */
/* NEAR MISS 3034/3032 under the module flags -ox -oe -ot (module 0x270ac; no -oa: the original reloads B00075618_b1.width, which is the non-oa behaviour). 2026-11-10 step 1: SHAPE 129/211 -> 24/84 by (1) the row size written `B00075618_b1.width * sizeof(short)` (unsigned multiply; gives the reload of B00075618_b1.width exactly) and (2) aggregates declared name, rec, it. Left: Q3 (allocation/slot order): the original frame has saved@0x38, tmp@0x34, old@0x30, fh@0x2c, k@0x28 = declaration order; ours old@0x38, saved@0x34, fh@0x30, tmp@0x2c = order of first use, so the slot sort input differs (c/temps.c AssignOtherLocals). Then the register rotation p/j/o in the two item-list loops (edi/ebx/ebp), likely the same allocation-order cause. In-context declaration climb (tools/modclimb.py, 87 compiles): 396 -> 389, no further. Q1 (clobbers): none (cdeclscan clean). Q2: no live-range difference found */
/* level_enter @ 000281b4: enter level lvl: save the old one, open work\levNNN.dat (or levels.dat), read the map, the chest/item lists, entities, objects and floor items, then the triggers and the level text */
#include <string.h>
#include "world.h"
#define g_level_trigger_scripts (*(unsigned char **)&g_level_trigger_scripts)
#define M00064d80_ay ((struct ENT *)g_monsters)
#define M00067618_e7 ((struct ENT *)g_floor_items)
#define M000698e0_b7 ((short *)g_level_map)
#define g_monster_types (*(char **)&g_monster_types)
#define M00072238_dL ((struct ENT *)g_fixtures)
#pragma pack(1)
struct REC { short kind, a, b, c, d; unsigned char dir; };
#pragma pack()
struct ENT { short d, c, b, a; int f8; short cell, kind, timer, hp; unsigned short a1 : 1, state : 2, dir : 3, frame : 3, d5 : 5, mode : 2; };
extern int g_level, g_pending_story_event, g_sky_last_hour, g_missile_count, g_palette_set, g_timed_script_phase, g_timed_script_mark; extern char g_level_work_path[], *g_msg_no_levels_dat;
extern unsigned char g_world_active, g_opt_step_movement, g_opt_distancing, g_view_fog_limit, g_level_env_table[], g_level_env_light[], g_level_env_param3[];
extern unsigned char g_doors_moving, g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_automap_cells[], g_automap_notes[];
extern short g_view_group_fixture[];
extern unsigned char *g_level_col_wall_objects[], *g_level_col_doors[];  
extern void quest_flag_set(int), clock_state_push(int), pf_file_seek(int, int, int), pf_file_read(void *, unsigned, int), sys_fatal(char *), snd_music_fade_out(int);
extern void mem_free(void *), mon_snap_to_grid(void), pf_file_close(int), shade_set_ambient(int), shade_set_boost(int), sky_hourly_update(void);
extern void clock_state_pop(void), snd_music_wait_fade(void), snd_music_play_fade(int, int, int), view_set_palette_set(int), story_possess_member(void), quest_flag_clear(int), script_open_door_fixture(int, int), party_check_all_down(void);
extern int pf_file_open_read(char *), snd_music_get_group(void), snd_music_get_song(void), FUN_0002c328(int, int, int, int), quest_flag_test(int), party_has_all_item_pieces(void); extern void *mem_alloc(int);
void level_enter(int lvl)
{
    int t; short n; unsigned char *tmp; int saved; int old; int fh; int k; int off; char name[11] = "levels.dat"; unsigned char it[10]; int j; int from; unsigned char *p; int cnt; int o;
    if (lvl == 0x1a) quest_flag_set(0x1d);
    if (lvl == 0xb) quest_flag_set(0x1e);
    old = g_level;
    if (old == lvl) return;
    level_save_work(old);
    clock_state_push(0);
    saved = g_world_active;
    g_level_work_path[8] = lvl / 100 + '0';
    g_level_work_path[10] = lvl % 10 + '0';
    g_level_work_path[9] = (lvl - lvl / 100 * 100) / 10 + '0';
    g_world_active = 0;
    fh = pf_file_open_read(g_level_work_path);
    if (fh != -1) {
        from = 0;
        pf_file_seek(0x1d, 0, fh);
    } else {
        fh = pf_file_open_read(name);
        if (fh == -1) sys_fatal(g_msg_no_levels_dat);
        pf_file_seek(lvl * 4 + 4, 0, fh);
        pf_file_read(&off, 4, fh);
        from = 1;
        pf_file_seek(off + 0x1d, 0, fh);
    }
    g_level = lvl;
    pf_file_read(((unsigned char *)&B00075618_b1), 0x2a4, fh);
    j = B00075618_b1.music;
    if (snd_music_get_group() != j || snd_music_get_song() != 1) snd_music_fade_out(0x9c4);
    level_init_neighbour_offsets();
    memset(M000698e0_b7, 0, 0x8000);
    for (k = 0; k < B00075618_b1.height; k++) pf_file_read(M000698e0_b7 + B00075618_b1.width * k, B00075618_b1.width * sizeof(short), fh);
    for (k = 0; k < 0x80; k++) {
        if (g_level_col_wall_objects[k]) {
            mem_free(g_level_col_wall_objects[k]);
            g_level_col_wall_objects[k] = 0;
        }
    }
    memset(g_level_col_wall_objects, 0, B00075618_b1.width * 4);
    for (k = 0; k < 0x80; k++) {
        if (g_level_col_doors[k]) {
            mem_free(g_level_col_doors[k]);
            g_level_col_doors[k] = 0;
        }
    }
    memset(g_level_col_doors, 0, B00075618_b1.width * 4);
    if (g_level_trigger_scripts) {
        mem_free(g_level_trigger_scripts);
        g_level_trigger_scripts = 0;
    }
    cnt = 0;
    if (from == 1) { struct REC rec;
        tmp = mem_alloc(0x2bc);
        for (k = cnt; k < B00075618_b1.width; k++) {
            pf_file_read(&n, 2, fh);
            if (n) {
                g_level_col_wall_objects[k] = mem_alloc((n + 1) * 10);
                memset(g_level_col_wall_objects[k], 0, (n + 1) * 10);
                p = tmp + cnt * 10;
                for (j = 0, o = 0; j < n; j++) {
                    pf_file_read(it, 10, fh);
                    if (it[0] == 1) {
                        cnt++;
                        memmove(p, it, 10);
                        p += 10;
                    } else {
                        memmove(g_level_col_wall_objects[k] + o, it, 10);
                        o += 10;
                    }
                }
            }
        }
        for (k = 0; k < B00075618_b1.width; k++) {
            n = 0;
            for (j = 0; j < cnt; j++) if ((tmp + j * 10)[5] == k) n++;
            if (n) {
                g_level_col_doors[k] = mem_alloc((n + 1) * 10);
                memset(g_level_col_doors[k], 0, (n + 1) * 10);
                for (j = 0, o = 0, p = tmp; j < n; p += 10) {
                    if (p[5] == k) {
                        j++;
                        memmove(g_level_col_doors[p[5]] + o, p, 10);
                        o += 10;
                    }
                }
            }
        }
        mem_free(tmp);
        for (k = 0; B00075618_b1.n_monsters > k; k++) {
            pf_file_read(&rec, 0xb, fh);
            M00064d80_ay[k].a = rec.a;
            M00064d80_ay[k].b = rec.b;
            M00064d80_ay[k].c = rec.c;
            M00064d80_ay[k].d = rec.d;
            M00064d80_ay[k].kind = rec.kind;
            M00064d80_ay[k].f8 = *(int *)(g_monster_types + rec.kind * 0x45 + 0x35);
            M00064d80_ay[k].dir = rec.dir;
            M00064d80_ay[k].timer = 0;
            M00064d80_ay[k].state = 0;
            M00064d80_ay[k].frame = 0;
            M00064d80_ay[k].mode = 0;
            M00064d80_ay[k].cell = M00064d80_ay[k].c * B00075618_b1.width + M00064d80_ay[k].a;
            if (M00064d80_ay[k].f8 & 0x30000000) M00064d80_ay[k].hp = FUN_0002c328((unsigned char)g_monster_types[(unsigned short)M00064d80_ay[k].kind * 0x45 + 0x1d], 8, 0, 0);
            else M00064d80_ay[k].hp = 0;
            if ((unsigned short)M00064d80_ay[k].kind == 8) M00064d80_ay[k].hp = 0x37;
        }
        for (k = 0; k < B00075618_b1.n_fixtures; k++) {
            pf_file_read(&rec, 0xb, fh);
            M00072238_dL[k].a = rec.a;
            M00072238_dL[k].b = rec.b;
            M00072238_dL[k].c = rec.c;
            M00072238_dL[k].d = rec.d;
            M00072238_dL[k].kind = rec.kind;
            M00072238_dL[k].timer = 0;
            M00072238_dL[k].dir = rec.dir;
            M00072238_dL[k].frame = 0;
            t = (rec.kind - 2) / 3;
            if (t >= 0 && t < 10) g_view_group_fixture[t] = k;
            M00072238_dL[k].cell = M00072238_dL[k].c * B00075618_b1.width + M00072238_dL[k].a;
        }
        for (k = 0; k < B00075618_b1.n_floor_items; k++) {
            pf_file_read(&rec, 0xb, fh);
            if (rec.kind == 0x54) rec.kind = 0x58;
            M00067618_e7[k].a = rec.a;
            M00067618_e7[k].b = rec.b;
            M00067618_e7[k].c = rec.c;
            M00067618_e7[k].d = rec.d;
            M00067618_e7[k].kind = rec.kind;
            M00067618_e7[k].timer = 0;
            M00067618_e7[k].dir = 0;
            M00067618_e7[k].frame = 0;
            M00067618_e7[k].cell = M00067618_e7[k].c * B00075618_b1.width + M00067618_e7[k].a;
        }
    } else {
        for (k = cnt; k < B00075618_b1.width; k++) {
            pf_file_read(&n, 2, fh);
            if (n) {
                g_level_col_wall_objects[k] = mem_alloc((n + 1) * 10);
                memset(g_level_col_wall_objects[k], 0, (n + 1) * 10);
                pf_file_read(g_level_col_wall_objects[k], n * 10, fh);
            }
        }
        pf_file_read(&g_doors_moving, 1, fh);
        for (k = 0; k < B00075618_b1.width; k++) {
            pf_file_read(&n, 2, fh);
            if (n) {
                g_level_col_doors[k] = mem_alloc((n + 1) * 10);
                memset(g_level_col_doors[k], 0, (n + 1) * 10);
                pf_file_read(g_level_col_doors[k], n * 10, fh);
            }
        }
        pf_file_read(M00064d80_ay, B00075618_b1.n_monsters * 0x16, fh);
        pf_file_read(&k, 2, fh);
        pf_file_read(M00072238_dL, B00075618_b1.n_fixtures * 0x16, fh);
        pf_file_read(M00067618_e7, B00075618_b1.n_floor_items * 0x16, fh);
    }
    level_set_monster_presence();
    if (g_opt_step_movement) mon_snap_to_grid();
    g_level_trigger_scripts = mem_alloc(0x514);
    pf_file_read(g_level_trigger_scripts, 0x514, fh);
    pf_file_seek(4, 1, fh);
    pf_file_read(g_automap_cells, B00075618_b1.width * B00075618_b1.height, fh);
    pf_file_read(&k, 4, fh);
    memset(g_automap_notes, 0, 0x800);
    if (k < 0x7ff) pf_file_read(g_automap_notes, k, fh);
    pf_file_close(fh);
    if (B00075618_b1.sky_set == 0xff) {
        shade_set_ambient(g_level_env_light[lvl * 3]);
        shade_set_boost(g_level_env_param3[lvl * 3]);
    }
    g_sky_last_hour = -1;
    sky_hourly_update();
    clock_state_pop();
    g_missile_count = 0;
    if (!B00075618_b1.fog_range) B00075618_b1.fog_range = 1;
    g_view_fog_limit = 0x80 - ((0x80 - B00075618_b1.fog_range) * g_opt_distancing + 0x40) / 0x80;
    j = B00075618_b1.music;
    if (snd_music_get_group() != j || snd_music_get_song() != 1) {
        snd_music_wait_fade();
        snd_music_play_fade(B00075618_b1.music, 1, 0x9c4);
    }
    if (!g_level_env_table[lvl * 3] && !g_palette_set) g_palette_set = -1;
    view_set_palette_set(g_level_env_table[lvl * 3]);
    if (lvl == 0x17) g_pending_story_event = 4;
    if (lvl == 0x15) g_pending_story_event = 0xc;
    if (lvl == 0xb) g_pending_story_event = 0x3d;
    g_world_active = saved;
    if (lvl == 8 && quest_flag_test(0x20)) {
        story_possess_member();
        quest_flag_clear(0x20);
    }
    if (6 == old) {
        if (lvl == 0xa) {
            quest_flag_set(0xc2);
            script_open_door_fixture(0x31, 0x5e);
        }
        if (party_has_all_item_pieces()) quest_flag_set(0xd1);
        else g_pending_story_event = 0x51;
    }
    if (lvl == 0xc) g_pending_story_event = 0xe;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    g_timed_script_phase = 0;
    g_timed_script_mark = 0;
    party_check_all_down();
}

#undef g_level_trigger_scripts
#undef M00064d80_ay
#undef M00067618_e7
#undef M000698e0_b7
#undef g_monster_types
#undef M00072238_dL
#pragma pack()

/* ---- module data _DATA 00058190-00058210 (docs/data/dataown.CODE2.csv: inferred (ref; some shared)), generated by tools/data2c.py */
char *g_msg_no_work_space = "No Space Available For Temporary Work Area";
char *g_msg_work_open_error = "Error trying to open level temp file.";
char *g_msg_no_levels_dat = "Cannot find file levels.dat";
char g_level_work_path[16] = "work\\lev???.dat";   /* the level number is written into 0x581a4..0x581a6 */
unsigned char g_level_env_table[1] = { 4 };
unsigned char g_level_env_light[1] = { 10 };
unsigned char g_level_env_param3[98] = {
    3, 4, 10, 3, 4, 10, 3, 2, 10, 3, 2, 10, 3, 3, 10, 3,
    3, 10, 3, 2, 10, 3, 4, 0, 0, 2, 10, 3, 3, 10, 3, 3,
    0, 0, 2, 10, 3, 2, 10, 3, 2, 10, 3, 4, 10, 3, 4, 0,
    0, 4, 0, 0, 3, 0, 0, 4, 10, 3, 3, 10, 3, 3, 10, 3,
    4, 0, 0, 3, 0, 0, 3, 0, 0, 4, 0, 0, 4, 0, 0, 3,
    10, 3, 2, 10, 3, 0, 10, 3, 3, 10, 3, 4, 0, 0, 4, 10,
    3
};
/* ---- end of module data _DATA */
