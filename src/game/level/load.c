/* @fragment CODE2:m270ac:1 */
#include "c2state.h"
#include "c2lib.h"
#include "c2amap.h"
#include "c2clock.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2hud.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
#include "c2rules.h"
/* Level loading and saving.  Entry points: level_enter (switch to another level), level_save_work (write the
   live level to its work file), level_set_monster_presence (daily show/hide of monsters),
   story_possessed_speaks (Strahd speaks through a possessed member) and level_init_neighbour_offsets.
   A level exists in two forms: the pristine copy in levels.dat and, once the party has been there, the
   saved copy work\levNNN.dat.  The file starts with 0x1d bytes (a flag byte and the seven section offsets
   at offset 1), then the level header, the map and the object lists. */
#include "world.h"
/* sizes of the level file records */
#define LEVEL_FILE_HEADER_OFFSET 0x1d    /* where the level header starts in a level file */
#define LEVEL_HEADER_SIZE 0x2a4          /* bytes of struct level_header */
#include "codes.h"
#include "story.h"
#define LEVEL_FILE_RECORD_SIZE 0xb       /* one monster / fixture / floor item in levels.dat */
#define COLUMN_ENTRY_SIZE 10             /* one wall object or door in a column list */
#define MAX_MAP_WIDTH 0x80
#define MAP_BYTES 0x8000                 /* the map buffer: 128 x 128 words */
#define AUTOMAP_NOTES_SIZE 0x800
#define MEMBER_RECORD_SIZE 0x248         /* bytes of one party member record */
#ifndef MEMBER_POSSESSED
#define MEMBER_POSSESSED 0x0100          /* status bit: possessed by Strahd (as codes.h) */
#define MEMBER_GONE 0x8000               /* status bit: slot empty (as codes.h) */
#endif
#define MEMBER_STATE_0040 0x0040         /* status bit set by the possession speech (as codes.h) */
/* Fill the two neighbour offset tables for the current map width: g_cell_ring1 holds the 8 cell index
   offsets of the surrounding cells at distance 1 (west, east, north, south, then the diagonals), g_cell_ring2 the
   16 offsets at distance 2.  The map is stored row by row, so a row step is the map width. */
void level_init_neighbour_offsets(void)
{
    int map_width, map_width2;
    map_width = gd->level_header.width;
    map_width2 = map_width * 2;
    g_cell_ring1[0] = -1;
    g_cell_ring1[1] = 1;
    g_cell_ring1[2] = -map_width;
    g_cell_ring1[3] = map_width;
    g_cell_ring1[4] = map_width - 1;
    g_cell_ring1[5] = map_width + 1;
    g_cell_ring1[6] = -1 - map_width;
    g_cell_ring1[7] = 1 - map_width;
    g_cell_ring2[0] = -2;
    g_cell_ring2[1] = 2;
    g_cell_ring2[2] = -map_width2;
    g_cell_ring2[3] = map_width2;
    g_cell_ring2[4] = map_width2 - 2;
    g_cell_ring2[5] = map_width2 + 2;
    g_cell_ring2[6] = -2 - map_width2;
    g_cell_ring2[7] = 2 - map_width2;
    g_cell_ring2[8] = -1 - map_width2;
    g_cell_ring2[9] = 1 - map_width2;
    g_cell_ring2[10] = map_width2 - 1;
    g_cell_ring2[11] = map_width2 + 1;
    g_cell_ring2[12] = map_width - 2;
    g_cell_ring2[13] = map_width + 2;
    g_cell_ring2[14] = -2 - map_width;
    g_cell_ring2[15] = 2 - map_width;
}

#include "world.h"

#include "lev_fmt.h"
/* Write length bytes to the open file; a short write (disk full) is fatal. */
void level_write_checked(void *data, int length, int file)
{
    if (level_fmt_write(data, length, file) != length) sys_fatal(P32_GET(g_msg_no_work_space));
}

/* Save the live state of level level_no to its work file work\levNNN.dat (created afresh).  Layout, in
   order: the level header, the map rows, for every map column the wall objects (count word + 10-byte entries),
   the moving-doors flag byte, for every column the doors, the monsters, the fixture count and fixtures, the
   floor items, the trigger scripts, map width and height, the automap cells and the automap notes (size + data).
   Finally the seven section offsets are written at file offset 1 so level_enter can find the sections again.
   The file format is res/level_fmt.c (docs/REFACTOR.md A.2); this function hands it the level's tables and the
   column list lengths (a wall object list ends at an entry of kind 0 without flag 0x10, a door list at kind 0), and
   builds the automap cells between the automap size and the cells, as the original did.  Every write goes through
   level_write_checked (a short write is fatal).
   Does nothing for level -1 (no level yet) or while saving is inhibited. */
void level_save_work(int level_no)
{
    int file, col, count; struct level_writer writer;
    if (level_no == -1 || g_level_save_inhibit) return;
    g_level_work_path[8] = level_no / 100 + '0';      /* the three digits of the level number in the file name */
    g_level_work_path[10] = level_no % 10 + '0';
    g_level_work_path[9] = (level_no - level_no / 100 * 100) / 10 + '0';
    file = level_fmt_create(g_level_work_path);
    if (file == -1) sys_fatal(P32_GET(g_msg_work_open_error));
    level_fmt_begin(&writer, file, level_write_checked);
    level_fmt_put_header(&writer, &gd->level_header);
    level_fmt_put_map(&writer, g->level_map, gd->level_header.width, gd->level_header.height);
    for (col = 0; col < gd->level_header.width; col++) {
        count = 0;
        if (P32_GET(g_level_col_wall_objects[col]))
            while (P32_GET(g_level_col_wall_objects[col])[count * COLUMN_ENTRY_SIZE] || *(int *)&P32_GET(g_level_col_wall_objects[col])[count * COLUMN_ENTRY_SIZE + 1] & 0x10) count++;
        level_fmt_put_cell_list(&writer, P32_GET(g_level_col_wall_objects[col]), count);
    }
    level_fmt_put_byte(&writer, &g_doors_moving);
    for (col = 0; col < gd->level_header.width; col++) {
        count = 0;
        if (P32_GET(g_level_col_doors[col]))
            while (P32_GET(g_level_col_doors[col])[count * COLUMN_ENTRY_SIZE]) count++;
        level_fmt_put_cell_list(&writer, P32_GET(g_level_col_doors[col]), count);
    }
    level_fmt_put_objects(&writer, LEVEL_SEC_MONSTERS, (struct placed_object *)gh->monsters, gd->level_header.n_monsters, 0);
    level_fmt_put_objects(&writer, LEVEL_SEC_FIXTURES, gw->fixtures, gd->level_header.n_fixtures, 1);
    level_fmt_put_objects(&writer, LEVEL_SEC_FLOOR_ITEMS, g->floor_items, gd->level_header.n_floor_items, 0);
    level_fmt_put_scripts(&writer, P32_GET(g_level_trigger_scripts));
    level_fmt_put_automap_size(&writer, gd->level_header.width, gd->level_header.height);
    automap_build_cells();
    level_fmt_put_automap_cells(&writer, g_automap_cells, gd->level_header.width * gd->level_header.height);
    count = automap_notes_size();
    level_fmt_put_notes(&writer, g_automap_notes, count);
    level_fmt_end(&writer);
    level_fmt_close(file);
}

/* Daily check, run from level_set_monster_presence: every living member that is possessed by Strahd (and
   not gone) loses the 0x40 status bit and, unless the party is in one of the listed safe levels (the list
   depends on quest flag 0x37), the possessed member speaks: a random one of four lines (message 0x15f + n,
   voice 0x32 + n) is said through hud_party_say and the 0x40 bit is set again. */
void story_possessed_speaks(void)
{
    int member, voice, safe;
    struct party_member *m;
    for (member = 0; member < 4; member++) {
        m = &g->party[member];
        if (!(m->status & MEMBER_GONE) && (m->status & MEMBER_POSSESSED)) {
            m->status &= ~MEMBER_STATE_0040;
            if (quest_flag_test(0x37))
                safe = g_level == 0x15 || g_level == 0x14 || g_level == 10 || g_level == 0xb || g_level == 6 || g_level == 7 || g_level == 0x12 || g_level == 8 || g_level == 0xf;
            else
                safe = g_level == 0x15 || g_level == 0x14 || g_level == 10 || g_level == 0xb || g_level == 0xc || g_level == 0x18 || g_level == 5 || g_level == 0x12 || g_level == 8 || g_level == 0xf;
            if (!safe) {
                voice = (unsigned)(rng_next() * 4) >> 15;
                g_speech_voice = voice + 0x32;
                hud_party_say(member, voice + 0x15f);
                m->status |= MEMBER_STATE_0040;
            }
        }
    }
}

#include "world.h"
#define monster_table ((struct monster_view *)gh->monsters)
/* the monster record (struct monster in records.h) as this function needs it: flags word with MONSTER_ABSENT_0B in byte 3 */
#pragma pack(1)
struct monster_view { int row; int col; int flags; unsigned short cell, type; short timer, hp; unsigned short state; };
#pragma pack()

#pragma aux dice_roll modify [ebx ecx edx];
/* Run the daily possession check, then decide for every monster of the level whether it is present: the
   MONSTER_ABSENT_0B bit is cleared and set again when the monster is a dead hostile (hit points <= 0), when
   its type only shows up at certain hours (types 0, 6, 0x11, 0x15/0x50 and 0x18/0x1a are absent between
   05:00 and 20:59 in one level each) or when the story state, kept in quest flags, says the monster has
   moved on, been killed or not yet appeared (the type-specific cases below; "!flag" tests that a prerequisite
   flag is still missing).  Type 0x4e is special: once quest flag 0x25 is set it turns into a type-1
   monster with freshly rolled hit points. */
void level_set_monster_presence(void)
{
    int i, absent, hour;
    story_possessed_speaks();
    for (i = 0; i < gd->level_header.n_monsters; i++) {
        absent = 0;
        ((unsigned char *)&monster_table[i])[0xb] &= ~MONSTER_ABSENT_0B;
        if (mon_type_is_hostile(monster_table[i].type) && monster_table[i].hp <= 0) absent = 1;
        hour = gvr->time_of_day >> 16;
        switch (monster_table[i].type) {
        case 0: if ((g_level == 0x12 || g_level == 0x1f) && hour > 4 && hour < 0x15) absent = 1; break;
        case 6: if ((g_level == 0x19 || g_level == 0x1a) && hour > 4 && hour < 0x15) absent = 1; break;
        case 0x11: if (g_level == 0x12 && hour > 4 && hour < 0x15) absent = 1; break;
        case 0x15: case 0x50: if (g_level == 0x18 && hour > 4 && hour < 0x15) absent = 1; break;
        case 0x18: case 0x1a: if (g_level == 0xb && hour > 4 && hour < 0x15) absent = 1; break;
        case 8: if (!quest_flag_test(0x3a)) absent = 1; break;
        case 0xf: if (quest_flag_test(0x28) && quest_flag_test(0x29)) absent = 1; break;
        default:
            switch ((int)monster_table[i].type) {
            case 0x22: if (quest_flag_test(0x1d) == 1) absent = 1; break;
            case 0x24: if (quest_flag_test(0x1e) == 1) absent = 1; break;
            case 0x26: if (quest_flag_test(0x8) == 1 || quest_flag_test(0x13) == 1) absent = 1; break;
            case 0x27: if (quest_flag_test(0xe) == 1 || quest_flag_test(0xd) == 1 || quest_flag_test(0x18) == 1) absent = 1; break;
            case 0x28: if (!quest_flag_test(0xe) || quest_flag_test(0xd) == 1 || quest_flag_test(0x18) == 1) absent = 1; break;
            case 0x29: if (quest_flag_test(0x2c) == 1) absent = 1; break;
            case 0x2c: if (quest_flag_test(0x6) == 1 || quest_flag_test(0x11) == 1 || !quest_flag_test(0x30)) absent = 1; break;
            case 0x2d: if (quest_flag_test(0x4) == 1 || quest_flag_test(0xf) == 1 || quest_flag_test(0x19) == 1) absent = 1; break;
            case 0x2e: if (quest_flag_test(0x7) == 1 || quest_flag_test(0x12) == 1 || quest_flag_test(0x1b) == 1) absent = 1; break;
            case 0x2f: if (quest_flag_test(0x7) == 1 || quest_flag_test(0x12) == 1 || !quest_flag_test(0x1b)) absent = 1; break;
            case 0x30: if (quest_flag_test(0x9) == 1 || quest_flag_test(0x45) == 1 || quest_flag_test(0x14) == 1) absent = 1; break;
            case 0x31: if (quest_flag_test(0xa) == 1 || quest_flag_test(0x15) == 1 || quest_flag_test(0x23) == 1) absent = 1; break;
            case 0x33: if (quest_flag_test(0x2d) == 1) absent = 1; break;
            case 0x34: if (quest_flag_test(0x2f) == 1) absent = 1; break;
            case 0x35: if (quest_flag_test(0x2e) == 1) absent = 1; break;
            case 0x36: if (quest_flag_test(0x2f) == 1 || !quest_flag_test(0x39)) absent = 1; break;
            case 0x37: if (quest_flag_test(0x27) == 1) absent = 1; break;
            case 0x39: if (quest_flag_test(0x2c) == 1) absent = 1; break;
            case 0x2a: case 0x3a: if (!quest_flag_test(0x2c)) absent = 1; break;
            case 0x3d: if (quest_flag_test(0xc) == 1 || quest_flag_test(0x17) == 1) absent = 1; break;
            case 0x3f: if (quest_flag_test(0x5) == 1 || quest_flag_test(0x10) == 1 || quest_flag_test(0x1c) == 1) absent = 1; break;
            case 0x40: if (quest_flag_test(0xb) == 1 || quest_flag_test(0x16) == 1) absent = 1; break;
            case 0x42: if (!quest_flag_test(0x1e)) absent = 1; break;
            case 0x43: if (quest_flag_test(0x4) == 1 || quest_flag_test(0xf) == 1 || !quest_flag_test(0x19)) absent = 1; break;
            case 0x44: if (quest_flag_test(0xa) == 1 || quest_flag_test(0x15) == 1 || !quest_flag_test(0x23)) absent = 1; break;
            case 0x45: if (quest_flag_test(0x5) == 1 || quest_flag_test(0x10) == 1 || !quest_flag_test(0x1c)) absent = 1; break;
            case 0x46: if (!quest_flag_test(0x1d)) absent = 1; break;
            case 0x47: if (quest_flag_test(0x2f) == 1 || !quest_flag_test(0x39)) absent = 1; break;
            case 0x4e:
                if (quest_flag_test(0x25)) {
                    monster_table[i].type = 1;
                    monster_table[i].flags = 0x10000000;
                    monster_table[i].hp = dice_roll(P32_GET(gw->monster_types)[monster_table[i].type].hit_dice, 8, 0, 0);
                }
                break;
            case 0x52: if (quest_flag_test(0x14) == 1 || quest_flag_test(0x9) == 1) absent = 1; break;
            }
            break;
        }
        if (absent) ((unsigned char *)&monster_table[i])[0xb] |= MONSTER_ABSENT_0B;
    }
}

#undef monster_table
/* Switch to level level_no (nothing happens when it is already the current level).
   The old level is saved with level_save_work and the game clock is pushed; then the level is loaded
   from its work file when the party has been there, else from levels.dat (through the offset table at
   offset 4 + 4 * level).  Both file forms hold the header, the map, the wall-object and door lists per column
   and the monsters, fixtures and floor items; the pristine form stores 11-byte records that are expanded
   here (doors that sit in the wall-object lists are moved to the per-column door lists, monsters get
   their flags and rolled hit points, fixtures register in g_view_group_fixture).  Afterwards the
   monster presence is decided, the trigger scripts and the automap are read, the sky, shading,
   fog distance, music and palette set of the level are set, and the story events and quest flags that
   belong to arriving in certain levels are applied. */
#include <string.h>
#include "world.h"
#define monster_table ((struct level_entity *)gh->monsters)
#define floor_item_table ((struct level_entity *)g->floor_items)
#define level_map_words ((short *)g->level_map)
#define fixture_table ((struct level_entity *)gw->fixtures)
/* a record of levels.dat: struct level_file_record (lev_fmt.h) */
/* the 22-byte live record of a monster, fixture or floor item (struct placed_object in records.h, with the
   position as four halves: fraction and cell of the row, then of the column) */
#pragma pack(1)
struct level_entity { short row_frac, row_cell, col_frac, col_cell; int flags; short cell, type, timer, hp; unsigned short unused_bit0 : 1, state : 2, facing : 3, frame : 3, unused_5 : 5, mode : 2; };
#pragma pack()
extern int g_sky_last_hour, g_palette_set, g_timed_script_phase, g_timed_script_mark; extern P32T(char) g_msg_no_levels_dat;


extern int snd_music_get_group(void), snd_music_get_song(void), dice_roll(int, int, int, int), quest_flag_test(int), party_has_all_item_pieces(void);
#include "fixes.h"
#if FIX_B1130 && !defined(__WATCOMC__)
extern unsigned g_view_pose_cuts;
#endif
void level_enter(int level_no)
{
    int saved_world_active; int old_level; int file; int from_levels_dat;
#if FIX_B1130 && !defined(__WATCOMC__)
    g_view_pose_cuts++;         /* FIX_B1130 (src/game/world/frame.c): the view's camera jumps, not interpolated */
#endif
    level_entry_flags(level_no);
    old_level = g_level;
    if (old_level == level_no) return;
    level_save_work(old_level);
    clock_state_push(0);
    saved_world_active = g_world_active;
    file = level_open(level_no, &from_levels_dat);
    if (snd_music_get_group() != gd->level_header.music || snd_music_get_song() != 1) snd_music_fade_out(MUSIC_FADE_TIME);
    level_read(file, from_levels_dat);
    if (gd->level_header.sky_set == 0xff) {
        shade_set_ambient(lenv->level[level_no].ambient);
        shade_set_boost(lenv->level[level_no].boost);
    }
    g_sky_last_hour = -1;
    sky_hourly_update();
    level_settle();
    if (snd_music_get_group() != gd->level_header.music || snd_music_get_song() != 1) {
        snd_music_wait_fade();
        snd_music_play_fade(gd->level_header.music, 1, MUSIC_FADE_TIME);
    }
    if (!lenv->level[level_no].palette_set && !g_palette_set) g_palette_set = -1;
    view_set_palette_set(lenv->level[level_no].palette_set);
    level_arrival_events(level_no);
    g_world_active = saved_world_active;
    if (level_no == 8 && quest_flag_test(0x20)) {
        story_possess_member();
        quest_flag_clear(0x20);
    }
    level_arrival_quests(level_no, old_level);
    pnl->portrait_dirty[0] = 1;
    pnl->portrait_dirty[1] = 1;
    pnl->portrait_dirty[2] = 1;
    pnl->portrait_dirty[3] = 1;
    g_timed_script_phase = 0;
    g_timed_script_mark = 0;
    party_check_all_down();
}
/* @modular CODE2 */
/* The steps of level_enter (lane 4.U3): level_enter keeps the order, what is played or shown (the music, the shading
   and sky of the level, the palette set), the possession of level 8 and the end of the game when the party is down;
   the file is read through the level codec of the res layer (lev_fmt.h) by level_open / level_read, and the state the
   level starts with is set up by the rules below.  Made in phase 4: no original, no row in the symbol database. */

/* level_entry_flags: the quest flags set by entering level level_no (also when it is the current one). */
void level_entry_flags(int level_no)
{
    if (level_no == 0x1a) quest_flag_set(0x1d);
    if (level_no == 0xb) quest_flag_set(0x1e);
}

/* level_open: open the file of level level_no - its work file when the party has been there (*from_levels_dat 0), else
   levels.dat at the level's entry (1; a missing levels.dat is fatal) - with the world inactive, make it the current
   level and read its header.  Returns the file. */
int level_open(int level_no, int *from_levels_dat)
{
    int file; char levels_file_name[11] = "levels.dat";
    g_level_work_path[8] = level_no / 100 + '0';
    g_level_work_path[10] = level_no % 10 + '0';
    g_level_work_path[9] = (level_no - level_no / 100 * 100) / 10 + '0';
    g_world_active = 0;
    file = level_fmt_open(g_level_work_path);
    if (file != -1) {
        *from_levels_dat = 0;
        level_fmt_seek_work(file);
    } else {
        file = level_fmt_open(levels_file_name);
        if (file == -1) sys_fatal(P32_GET(g_msg_no_levels_dat));
        level_fmt_seek_pristine(file, level_no);
        *from_levels_dat = 1;
    }
    g_level = level_no;
    level_fmt_get_header(file, &gd->level_header);
    return file;
}

/* level_read: read the rest of the level from file (from levels.dat when from_levels_dat is 1, else its work file):
   the map, the wall-object and door lists per column, the monsters, fixtures and floor items, the trigger scripts,
   the automap and its notes, then close the file.  The records of levels.dat are expanded by level_place_monster /
   _fixture / _floor_item; the monster presence is decided (and the monsters are snapped to the grid in step
   movement). */
void level_read(int file, int from_levels_dat)
{
    short count; unsigned char *door_scratch; int k; unsigned char entry[COLUMN_ENTRY_SIZE]; int j; unsigned char *cursor; int door_count; int out_off;
    level_init_neighbour_offsets();
    memset(level_map_words, 0, MAP_BYTES);
    for (k = 0; k < gd->level_header.height; k++) level_fmt_get_map_row(file, (unsigned short *)level_map_words + gd->level_header.width * k, gd->level_header.width);
    for (k = 0; k < MAX_MAP_WIDTH; k++) {
        if (P32_GET(g_level_col_wall_objects[k])) {
            eng_mem_free(P32_GET(g_level_col_wall_objects[k]));
            P32_SET(g_level_col_wall_objects[k], 0);
        }
    }
    memset(g_level_col_wall_objects, 0, gd->level_header.width * 4);
    for (k = 0; k < MAX_MAP_WIDTH; k++) {
        if (P32_GET(g_level_col_doors[k])) {
            eng_mem_free(P32_GET(g_level_col_doors[k]));
            P32_SET(g_level_col_doors[k], 0);
        }
    }
    memset(g_level_col_doors, 0, gd->level_header.width * 4);
    if (P32_GET(g_level_trigger_scripts)) {
        eng_mem_free(P32_GET(g_level_trigger_scripts));
        P32_SET(g_level_trigger_scripts, 0);
    }
    door_count = 0;
    if (from_levels_dat == 1) { struct level_file_record rec;
        door_scratch = eng_mem_alloc(0x2bc);
        for (k = door_count; k < gd->level_header.width; k++) {
            level_fmt_get_count(file, &count);
            if (count) {
                P32_SET(g_level_col_wall_objects[k], eng_mem_alloc((count + 1) * COLUMN_ENTRY_SIZE));
                memset(P32_GET(g_level_col_wall_objects[k]), 0, (count + 1) * COLUMN_ENTRY_SIZE);
                cursor = door_scratch + door_count * COLUMN_ENTRY_SIZE;
                for (j = 0, out_off = 0; j < count; j++) {
                    level_fmt_get_cell_objects(file, entry, 1);
                    if (entry[0] == 1) {
                        door_count++;
                        memmove(cursor, entry, COLUMN_ENTRY_SIZE);
                        cursor += 10;
                    } else {
                        memmove(P32_GET(g_level_col_wall_objects[k]) + out_off, entry, COLUMN_ENTRY_SIZE);
                        out_off += 10;
                    }
                }
            }
        }
        for (k = 0; k < gd->level_header.width; k++) {
            count = 0;
            for (j = 0; j < door_count; j++) if ((door_scratch + j * COLUMN_ENTRY_SIZE)[5] == k) count++;
            if (count) {
                P32_SET(g_level_col_doors[k], eng_mem_alloc((count + 1) * COLUMN_ENTRY_SIZE));
                memset(P32_GET(g_level_col_doors[k]), 0, (count + 1) * COLUMN_ENTRY_SIZE);
                for (j = 0, out_off = 0, cursor = door_scratch; j < count; cursor += 10) {
                    if (cursor[5] == k) {
                        j++;
                        memmove(P32_GET(g_level_col_doors[cursor[5]]) + out_off, cursor, COLUMN_ENTRY_SIZE);
                        out_off += 10;
                    }
                }
            }
        }
        eng_mem_free(door_scratch);
        for (k = 0; gd->level_header.n_monsters > k; k++) {
            level_fmt_get_record(file, &rec);
            level_place_monster(k, &rec);
        }
        for (k = 0; k < gd->level_header.n_fixtures; k++) {
            level_fmt_get_record(file, &rec);
            level_place_fixture(k, &rec);
        }
        for (k = 0; k < gd->level_header.n_floor_items; k++) {
            level_fmt_get_record(file, &rec);
            level_place_floor_item(k, &rec);
        }
    } else {
        for (k = door_count; k < gd->level_header.width; k++) {
            level_fmt_get_count(file, &count);
            if (count) {
                P32_SET(g_level_col_wall_objects[k], eng_mem_alloc((count + 1) * COLUMN_ENTRY_SIZE));
                memset(P32_GET(g_level_col_wall_objects[k]), 0, (count + 1) * COLUMN_ENTRY_SIZE);
                level_fmt_get_cell_objects(file, P32_GET(g_level_col_wall_objects[k]), count);
            }
        }
        level_fmt_get_byte(file, &g_doors_moving);
        for (k = 0; k < gd->level_header.width; k++) {
            level_fmt_get_count(file, &count);
            if (count) {
                P32_SET(g_level_col_doors[k], eng_mem_alloc((count + 1) * COLUMN_ENTRY_SIZE));
                memset(P32_GET(g_level_col_doors[k]), 0, (count + 1) * COLUMN_ENTRY_SIZE);
                level_fmt_get_cell_objects(file, P32_GET(g_level_col_doors[k]), count);
            }
        }
        level_fmt_get_objects(file, (struct placed_object *)monster_table, gd->level_header.n_monsters);
        level_fmt_get_count(file, &count);      /* the fixture count again (the header's is used) */
        level_fmt_get_objects(file, (struct placed_object *)fixture_table, gd->level_header.n_fixtures);
        level_fmt_get_objects(file, (struct placed_object *)floor_item_table, gd->level_header.n_floor_items);
    }
    level_set_monster_presence();
    if (g_opt_step_movement) mon_snap_to_grid();
    P32_SET(g_level_trigger_scripts, eng_mem_alloc(TRIGGER_SCRIPTS_SIZE));
    level_fmt_get_scripts(file, P32_GET(g_level_trigger_scripts));
    level_fmt_skip_automap_size(file);
    level_fmt_get_automap_cells(file, g_automap_cells, gd->level_header.width * gd->level_header.height);
    level_fmt_get_notes_length(file, &k);
    memset(g_automap_notes, 0, AUTOMAP_NOTES_SIZE);
    if (k < 0x7ff) level_fmt_get_notes(file, g_automap_notes, k);
    level_fmt_close(file);
}

/* level_place_monster: monster k of a level read from levels.dat, from its record: position, type, the type's flags
   and facing, its cell; hit points rolled (hit dice of the type, d8) when the flags say so, 0x37 for type 8. */
void level_place_monster(int k, const struct level_file_record *rec)
{
    monster_table[k].col_cell = rec->col_cell;
    monster_table[k].col_frac = rec->col_frac;
    monster_table[k].row_cell = rec->row_cell;
    monster_table[k].row_frac = rec->row_frac;
    monster_table[k].type = rec->type;
    monster_table[k].flags = MTYPE_MONSTER_FLAGS(&P32_GET(gw->monster_types)[rec->type]);
    monster_table[k].facing = rec->facing;
    monster_table[k].timer = 0;
    monster_table[k].state = 0;
    monster_table[k].frame = 0;
    monster_table[k].mode = 0;
    monster_table[k].cell = monster_table[k].row_cell * gd->level_header.width + monster_table[k].col_cell;
    if (monster_table[k].flags & 0x30000000) monster_table[k].hp = dice_roll(P32_GET(gw->monster_types)[(unsigned short)monster_table[k].type].hit_dice, 8, 0, 0);
    else monster_table[k].hp = 0;
    if ((unsigned short)monster_table[k].type == 8) monster_table[k].hp = 0x37;
}

/* level_place_fixture: fixture k of a level read from levels.dat, from its record; a fixture of types 2 .. 31
   registers in g_view_group_fixture (its group (type - 2) / 3). */
void level_place_fixture(int k, const struct level_file_record *rec)
{
    int fixture_group;
    fixture_table[k].col_cell = rec->col_cell;
    fixture_table[k].col_frac = rec->col_frac;
    fixture_table[k].row_cell = rec->row_cell;
    fixture_table[k].row_frac = rec->row_frac;
    fixture_table[k].type = rec->type;
    fixture_table[k].timer = 0;
    fixture_table[k].facing = rec->facing;
    fixture_table[k].frame = 0;
    fixture_group = (rec->type - 2) / 3;
    if (fixture_group >= 0 && fixture_group < 10) g_view_group_fixture[fixture_group] = k;
    fixture_table[k].cell = fixture_table[k].row_cell * gd->level_header.width + fixture_table[k].col_cell;
}

/* level_place_floor_item: floor item k of a level read from levels.dat, from its record (type 0x54 becomes 0x58). */
void level_place_floor_item(int k, const struct level_file_record *rec)
{
    short type = rec->type;
    if (rec->type == 0x54) type = 0x58;
    floor_item_table[k].col_cell = rec->col_cell;
    floor_item_table[k].col_frac = rec->col_frac;
    floor_item_table[k].row_cell = rec->row_cell;
    floor_item_table[k].row_frac = rec->row_frac;
    floor_item_table[k].type = type;
    floor_item_table[k].timer = 0;
    floor_item_table[k].facing = 0;
    floor_item_table[k].frame = 0;
    floor_item_table[k].cell = floor_item_table[k].row_cell * gd->level_header.width + floor_item_table[k].col_cell;
}

/* level_settle: after the level is read: the game clock popped, no missiles, the fog distance from the header's fog
   range (at least 1) and the distance option. */
void level_settle(void)
{
    clock_state_pop();
    gvr->missile_count = 0;
    if (!gd->level_header.fog_range) gd->level_header.fog_range = 1;
    g_view_fog_limit = 0x80 - ((0x80 - gd->level_header.fog_range) * g_opt_distancing + 0x40) / 0x80;
}

/* level_arrival_events: the story event pending on arrival in levels 0x17, 0x15 and 0xb. */
void level_arrival_events(int level_no)
{
    if (level_no == 0x17) g_pending_story_event = 4;
    if (level_no == 0x15) g_pending_story_event = 0xc;
    if (level_no == 0xb) g_pending_story_event = 0x3d;
}

/* level_arrival_quests: leaving level 6: for level 0xa quest flag 0xc2 and the door fixture at 0x31, 0x5e opened;
   flag 0xd1 with all fifteen pieces of item 0x75, else story event 0x51.  Arriving in level 0xc: story event 0xe. */
void level_arrival_quests(int level_no, int old_level)
{
    if (6 == old_level) {
        if (level_no == 0xa) {
            quest_flag_set(0xc2);
            script_open_door_fixture(0x31, 0x5e);
        }
        if (party_has_all_item_pieces()) quest_flag_set(0xd1);
        else g_pending_story_event = 0x51;
    }
    if (level_no == 0xc) g_pending_story_event = 0xe;
}
