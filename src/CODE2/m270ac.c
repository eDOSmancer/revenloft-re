#include "farproc.h"
#include "c2amap.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2hud.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
/* Level loading and saving.  Entry points: level_enter (switch to another level), level_save_work (write the
   live level to its work file), level_set_monster_presence (daily show/hide of monsters),
   story_possessed_speaks (Strahd speaks through a possessed member) and level_init_neighbour_offsets.
   A level exists in two forms: the pristine copy in levels.dat and, once the party has been there, the
   saved copy work\levNNN.dat.  The file starts with 0x1d bytes (a flag byte and the seven section offsets
   at offset 1), then the level header, the map and the object lists. */
/* The three digits of the level number inside the work file name. */
#define g_level_work_digit_hundreds (*(char *)((char *)g_level_work_path + 0x8))
#define g_level_work_digit_tens (*(char *)((char *)g_level_work_path + 0x9))
#define g_level_work_digit_units (*(char *)((char *)g_level_work_path + 0xa))
#include "world.h"
/* sizes of the level file records */
#define LEVEL_FILE_HEADER_OFFSET 0x1d    /* where the level header starts in a level file */
#define LEVEL_HEADER_SIZE 0x2a4          /* bytes of struct level_header */
#define LEVEL_RECORD_SIZE 0x16           /* one monster / fixture / floor item record */
#define LEVEL_FILE_RECORD_SIZE 0xb       /* one monster / fixture / floor item in levels.dat */
#define COLUMN_ENTRY_SIZE 10             /* one wall object or door in a column list */
#define TRIGGER_SCRIPTS_SIZE 0x514       /* the trigger script table (50 scripts of 26 bytes) */
#define MAX_MAP_WIDTH 0x80
#define MAP_BYTES 0x8000                 /* the map buffer: 128 x 128 words */
#define AUTOMAP_NOTES_SIZE 0x800
#define MUSIC_FADE_TIME 0x9c4            /* fade-out / fade-in time of a music change */
#define MEMBER_RECORD_SIZE 0x248         /* bytes of one party member record */
#ifndef MEMBER_POSSESSED
#define MEMBER_POSSESSED 0x0100          /* status bit: possessed by Strahd (as codes.h) */
#define MEMBER_GONE 0x8000               /* status bit: slot empty (as codes.h) */
#endif
#define MEMBER_STATE_0040 0x0040         /* status bit set by the possession speech (as codes.h) */
#define MONSTER_ABSENT 2                 /* bit of the monster record's byte 0xb: not present (dead, or hidden today) */
/* Fill the two neighbour offset tables for the current map width: g_cell_ring1 holds the 8 cell index
   offsets of the surrounding cells at distance 1 (west, east, north, south, then the diagonals), g_cell_ring2 the
   16 offsets at distance 2.  The map is stored row by row, so a row step is the map width. */
extern short g_cell_ring1[8];
void level_init_neighbour_offsets(void)
{
    int map_width, map_width2;
    map_width = B00075618_b1.width;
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
extern void pf_file_delete(char *), sys_fatal(char *);
extern int pf_file_create(char *), pf_file_open_rw(char *), pf_file_seek(int, int, int), pf_file_write(void *, unsigned, int);
extern unsigned char g_automap_cells[], g_automap_notes[];
extern char g_level_work_path[];


extern unsigned short g_level_map[];
extern unsigned char *g_level_col_wall_objects[], *g_level_col_doors[];
extern char g_monsters[], g_fixtures[2], g_floor_items[], *g_level_trigger_scripts;
/* Write length bytes to the open file; a short write (disk full) is fatal. */
void level_write_checked(void *data, int length, int file)
{
    if (pf_file_write(data, length, file) != length) sys_fatal(g_msg_no_work_space);
}

extern void pf_file_delete(char *), sys_fatal(char *);
extern int pf_file_create(char *), pf_file_open_rw(char *), pf_file_seek(int, int, int), pf_file_write(void *, unsigned, int);
extern unsigned char g_automap_cells[], g_automap_notes[];
extern char g_level_work_path[];
extern unsigned short g_level_map[];
extern unsigned char *g_level_col_wall_objects[], *g_level_col_doors[];
extern char g_monsters[], g_fixtures[2], g_floor_items[], *g_level_trigger_scripts;

/* Save the live state of level level_no to its work file work\levNNN.dat (created afresh).  Layout, in
   order: the level header, the map rows, for every map column the wall objects (count word + 10-byte entries),
   the moving-doors flag byte, for every column the doors, the monsters, the fixture count and fixtures, the
   floor items, the trigger scripts, map width and height, the automap cells and the automap notes (size + data).
   Finally the seven section offsets are written at file offset 1 so level_enter can find the sections again.
   Does nothing for level -1 (no level yet) or while saving is inhibited. */
void level_save_work(int level_no)
{
    int file, col, count, off_header, off_columns, off_monsters, off_fixtures, off_floor_items, off_triggers, off_automap;
    if (level_no == -1 || g_level_save_inhibit) return;
    g_level_work_digit_hundreds = level_no / 100 + '0';
    g_level_work_digit_units = level_no % 10 + '0';
    g_level_work_digit_tens = (level_no - level_no / 100 * 100) / 10 + '0';
    pf_file_delete(g_level_work_path);
    pf_file_close(pf_file_create(g_level_work_path));
    file = pf_file_open_rw(g_level_work_path);
    if (file == -1) sys_fatal(g_msg_work_open_error);
    off_header = LEVEL_FILE_HEADER_OFFSET;
    pf_file_seek(LEVEL_FILE_HEADER_OFFSET, 0, file);
    level_write_checked(((char *)&B00075618_b1), LEVEL_HEADER_SIZE, file);
    off_columns = off_header + LEVEL_HEADER_SIZE;
    for (count = 0; count < B00075618_b1.height; count++) {
        level_write_checked(&g_level_map[B00075618_b1.width * count], B00075618_b1.width * sizeof(short), file);
        off_columns += B00075618_b1.width * 2;
    }
    off_monsters = off_columns;
    for (col = 0; col < B00075618_b1.width; col++) {
        if (g_level_col_wall_objects[col]) {
            count = 0;
            while (g_level_col_wall_objects[col][count * COLUMN_ENTRY_SIZE] || *(int *)&g_level_col_wall_objects[col][count * COLUMN_ENTRY_SIZE + 1] & 0x10) count++;
            level_write_checked(&count, 2, file);
            off_monsters += 2;
            if (count) {
                level_write_checked(g_level_col_wall_objects[col], count * COLUMN_ENTRY_SIZE, file);
                off_monsters += count * COLUMN_ENTRY_SIZE;
            }
        } else {
            count = 0;
            level_write_checked(&count, 2, file);
            off_monsters += 2;
        }
    }
    level_write_checked(&g_doors_moving, 1, file);
    off_monsters++;
    for (col = 0; col < B00075618_b1.width; col++) {
        if (g_level_col_doors[col]) {
            count = 0;
            while (g_level_col_doors[col][count * COLUMN_ENTRY_SIZE]) count++;
            level_write_checked(&count, 2, file);
            off_monsters += 2;
            if (count) {
                level_write_checked(g_level_col_doors[col], count * COLUMN_ENTRY_SIZE, file);
                off_monsters += count * COLUMN_ENTRY_SIZE;
            }
        } else {
            count = 0;
            level_write_checked(&count, 2, file);
            off_monsters += 2;
        }
    }
    level_write_checked(g_monsters, B00075618_b1.n_monsters * LEVEL_RECORD_SIZE, file);
    off_fixtures = off_monsters + B00075618_b1.n_monsters * LEVEL_RECORD_SIZE;
    level_write_checked(&B00075618_b1.n_fixtures, 2, file);
    level_write_checked(g_fixtures, B00075618_b1.n_fixtures * LEVEL_RECORD_SIZE, file);
    off_floor_items = off_fixtures + B00075618_b1.n_fixtures * LEVEL_RECORD_SIZE + 2;
    level_write_checked(g_floor_items, B00075618_b1.n_floor_items * LEVEL_RECORD_SIZE, file);
    off_triggers = off_floor_items + B00075618_b1.n_floor_items * LEVEL_RECORD_SIZE;
    level_write_checked(g_level_trigger_scripts, TRIGGER_SCRIPTS_SIZE, file);
    off_automap = off_triggers + TRIGGER_SCRIPTS_SIZE;
    level_write_checked(&B00075618_b1.width, 2, file);
    level_write_checked(&B00075618_b1.height, 2, file);
    automap_build_cells();
    level_write_checked(g_automap_cells, B00075618_b1.width * B00075618_b1.height, file);
    count = automap_notes_size();
    level_write_checked(&count, 4, file);
    level_write_checked(g_automap_notes, count, file);
    pf_file_seek(1, 0, file);
    level_write_checked(&off_header, 4, file);
    level_write_checked(&off_columns, 4, file);
    level_write_checked(&off_monsters, 4, file);
    level_write_checked(&off_fixtures, 4, file);
    level_write_checked(&off_floor_items, 4, file);
    level_write_checked(&off_triggers, 4, file);
    level_write_checked(&off_automap, 4, file);
    pf_file_close(file);
}

/* Daily check, run from level_set_monster_presence: every living member that is possessed by Strahd (and
   not gone) loses the 0x40 status bit and, unless the party is in one of the listed safe levels (the list
   depends on quest flag 0x37), the possessed member speaks: a random one of four lines (message 0x15f + n,
   voice 0x32 + n) is said through hud_party_say and the 0x40 bit is set again.
   STANDIN: "{ r = 0; goto roll; }" in the first branch keeps the original je/jmp pair; a bare goto would be
   folded into the test. */
int rand(void);
extern int quest_flag_test(int); extern void hud_party_say(int, int);
extern unsigned char g_party[];
#define g_member0_flags (*(unsigned short *)((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */
 extern int g_level;
#define MEMBER_FLAGS_AT(o) (*(unsigned short *)((char *)&g_member0_flags + (o)))
void story_possessed_speaks(void)
{
    int member, member_off, voice;
    for (member = 0, member_off = 0; member < 4; member++, member_off += MEMBER_RECORD_SIZE) {
        if (!(MEMBER_FLAGS_AT(member_off) & MEMBER_GONE) && (MEMBER_FLAGS_AT(member_off) & MEMBER_POSSESSED)) {
            MEMBER_FLAGS_AT(member_off) &= 0xffbf;
            if (quest_flag_test(0x37)) {
                if (g_level != 0x15 && g_level != 0x14 && g_level != 10 && g_level != 0xb && g_level != 6 && g_level != 7 && g_level != 0x12 && g_level != 8 && g_level != 0xf) { voice = 0; goto roll; }
            } else {
                if (g_level != 0x15 && g_level != 0x14 && g_level != 10 && g_level != 0xb && g_level != 0xc && g_level != 0x18 && g_level != 5 && g_level != 0x12 && g_level != 8 && g_level != 0xf) goto roll;
            }
            continue;
        roll:
            voice = (unsigned)(rand() * 4) >> 15;
            g_speech_voice = voice + 0x32;
            hud_party_say(member, voice + 0x15f);
            MEMBER_FLAGS_AT(member_off) |= MEMBER_STATE_0040;
        }
    }
}

#undef MEMBER_FLAGS_AT
#include "world.h"
#define monster_table ((struct monster_view *)g_monsters)
/* the monster record (struct monster in records.h) as this function needs it: flags word with MONSTER_ABSENT in byte 3 */
struct monster_view { int row; int col; int flags; unsigned short cell, type; short timer, hp; unsigned short state; };
  extern unsigned g_time_of_day; extern int g_level; extern unsigned char *g_monster_types;

#pragma aux FUN_0002c328 modify [ebx ecx edx];
/* Run the daily possession check, then decide for every monster of the level whether it is present: the
   MONSTER_ABSENT bit is cleared and set again when the monster is a dead hostile (hit points <= 0), when
   its type only shows up at certain hours (types 0, 6, 0x11, 0x15/0x50 and 0x18/0x1a are absent between
   05:00 and 20:59 in one level each) or when the story state, kept in quest flags, says the monster has
   moved on, been killed or not yet appeared (the type-specific cases below; "!flag" tests that a prerequisite
   flag is still missing).  Type 0x4e is special: once quest flag 0x25 is set it turns into a type-1
   monster with freshly rolled hit points. */
void level_set_monster_presence(void)
{
    int i, absent, hour;
    story_possessed_speaks();
    for (i = 0; i < B00075618_b1.n_monsters; i++) {
        absent = 0;
        ((unsigned char *)&monster_table[i])[0xb] &= ~MONSTER_ABSENT;
        if (mon_type_is_hostile(monster_table[i].type) && monster_table[i].hp <= 0) absent = 1;
        hour = g_time_of_day >> 16;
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
                    monster_table[i].hp = FUN_0002c328(g_monster_types[monster_table[i].type * 0x45 + 0x1d], 8, 0, 0);
                }
                break;
            case 0x52: if (quest_flag_test(0x14) == 1 || quest_flag_test(0x9) == 1) absent = 1; break;
            }
            break;
        }
        if (absent) ((unsigned char *)&monster_table[i])[0xb] |= MONSTER_ABSENT;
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
#define g_level_trigger_scripts (*(unsigned char **)&g_level_trigger_scripts)
#define monster_table ((struct level_entity *)g_monsters)
#define floor_item_table ((struct level_entity *)g_floor_items)
#define level_map_words ((short *)g_level_map)
#define g_monster_types (*(char **)&g_monster_types)
#define fixture_table ((struct level_entity *)g_fixtures)
/* a record of levels.dat: type, position (cell and fraction per axis) and facing; 11 bytes */
#pragma pack(1)
struct level_record { short type, col_cell, col_frac, row_cell, row_frac; unsigned char facing; };
#pragma pack()
/* the 22-byte live record of a monster, fixture or floor item (struct placed_object in records.h, with the
   position as four halves: fraction and cell of the row, then of the column) */
struct level_entity { short row_frac, row_cell, col_frac, col_cell; int flags; short cell, type, timer, hp; unsigned short unused_bit0 : 1, state : 2, facing : 3, frame : 3, unused_5 : 5, mode : 2; };
extern int g_level, g_pending_story_event, g_sky_last_hour, g_missile_count, g_palette_set, g_timed_script_phase, g_timed_script_mark; extern char g_level_work_path[], *g_msg_no_levels_dat;
extern unsigned char g_level_env_table[], g_level_env_light[], g_level_env_param3[];
extern unsigned char g_portrait_dirty, g_portrait_dirty_1, g_automap_cells[], g_automap_notes[];
extern short g_view_group_fixture[];
extern unsigned char *g_level_col_wall_objects[], *g_level_col_doors[];  
extern void pf_file_seek(int, int, int), pf_file_read(void *, unsigned, int), sys_fatal(char *);


extern int pf_file_open_read(char *), snd_music_get_group(void), snd_music_get_song(void), FUN_0002c328(int, int, int, int), quest_flag_test(int), party_has_all_item_pieces(void); extern void *mem_alloc(int);
void level_enter(int level_no)
{
    int fixture_group; short count; unsigned char *door_scratch; int saved_world_active; int old_level; int file; int k; int file_offset; char levels_file_name[11] = "levels.dat"; unsigned char entry[COLUMN_ENTRY_SIZE]; int j; int from_levels_dat; unsigned char *cursor; int door_count; int out_off;
    if (level_no == 0x1a) quest_flag_set(0x1d);
    if (level_no == 0xb) quest_flag_set(0x1e);
    old_level = g_level;
    if (old_level == level_no) return;
    level_save_work(old_level);
    clock_state_push(0);
    saved_world_active = g_world_active;
    g_level_work_path[8] = level_no / 100 + '0';
    g_level_work_path[10] = level_no % 10 + '0';
    g_level_work_path[9] = (level_no - level_no / 100 * 100) / 10 + '0';
    g_world_active = 0;
    file = pf_file_open_read(g_level_work_path);
    if (file != -1) {
        from_levels_dat = 0;
        pf_file_seek(LEVEL_FILE_HEADER_OFFSET, 0, file);
    } else {
        file = pf_file_open_read(levels_file_name);
        if (file == -1) sys_fatal(g_msg_no_levels_dat);
        pf_file_seek(level_no * 4 + 4, 0, file);
        pf_file_read(&file_offset, 4, file);
        from_levels_dat = 1;
        pf_file_seek(file_offset + LEVEL_FILE_HEADER_OFFSET, 0, file);
    }
    g_level = level_no;
    pf_file_read(((unsigned char *)&B00075618_b1), LEVEL_HEADER_SIZE, file);
    j = B00075618_b1.music;
    if (snd_music_get_group() != j || snd_music_get_song() != 1) snd_music_fade_out(MUSIC_FADE_TIME);
    level_init_neighbour_offsets();
    memset(level_map_words, 0, MAP_BYTES);
    for (k = 0; k < B00075618_b1.height; k++) pf_file_read(level_map_words + B00075618_b1.width * k, B00075618_b1.width * sizeof(short), file);
    for (k = 0; k < MAX_MAP_WIDTH; k++) {
        if (g_level_col_wall_objects[k]) {
            mem_free(g_level_col_wall_objects[k]);
            g_level_col_wall_objects[k] = 0;
        }
    }
    memset(g_level_col_wall_objects, 0, B00075618_b1.width * 4);
    for (k = 0; k < MAX_MAP_WIDTH; k++) {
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
    door_count = 0;
    if (from_levels_dat == 1) { struct level_record rec;
        door_scratch = mem_alloc(0x2bc);
        for (k = door_count; k < B00075618_b1.width; k++) {
            pf_file_read(&count, 2, file);
            if (count) {
                g_level_col_wall_objects[k] = mem_alloc((count + 1) * COLUMN_ENTRY_SIZE);
                memset(g_level_col_wall_objects[k], 0, (count + 1) * COLUMN_ENTRY_SIZE);
                cursor = door_scratch + door_count * COLUMN_ENTRY_SIZE;
                for (j = 0, out_off = 0; j < count; j++) {
                    pf_file_read(entry, COLUMN_ENTRY_SIZE, file);
                    if (entry[0] == 1) {
                        door_count++;
                        memmove(cursor, entry, COLUMN_ENTRY_SIZE);
                        cursor += 10;
                    } else {
                        memmove(g_level_col_wall_objects[k] + out_off, entry, COLUMN_ENTRY_SIZE);
                        out_off += 10;
                    }
                }
            }
        }
        for (k = 0; k < B00075618_b1.width; k++) {
            count = 0;
            for (j = 0; j < door_count; j++) if ((door_scratch + j * COLUMN_ENTRY_SIZE)[5] == k) count++;
            if (count) {
                g_level_col_doors[k] = mem_alloc((count + 1) * COLUMN_ENTRY_SIZE);
                memset(g_level_col_doors[k], 0, (count + 1) * COLUMN_ENTRY_SIZE);
                for (j = 0, out_off = 0, cursor = door_scratch; j < count; cursor += 10) {
                    if (cursor[5] == k) {
                        j++;
                        memmove(g_level_col_doors[cursor[5]] + out_off, cursor, COLUMN_ENTRY_SIZE);
                        out_off += 10;
                    }
                }
            }
        }
        mem_free(door_scratch);
        for (k = 0; B00075618_b1.n_monsters > k; k++) {
            pf_file_read(&rec, LEVEL_FILE_RECORD_SIZE, file);
            monster_table[k].col_cell = rec.col_cell;
            monster_table[k].col_frac = rec.col_frac;
            monster_table[k].row_cell = rec.row_cell;
            monster_table[k].row_frac = rec.row_frac;
            monster_table[k].type = rec.type;
            monster_table[k].flags = *(int *)(g_monster_types + rec.type * 0x45 + 0x35);
            monster_table[k].facing = rec.facing;
            monster_table[k].timer = 0;
            monster_table[k].state = 0;
            monster_table[k].frame = 0;
            monster_table[k].mode = 0;
            monster_table[k].cell = monster_table[k].row_cell * B00075618_b1.width + monster_table[k].col_cell;
            if (monster_table[k].flags & 0x30000000) monster_table[k].hp = FUN_0002c328((unsigned char)g_monster_types[(unsigned short)monster_table[k].type * 0x45 + 0x1d], 8, 0, 0);
            else monster_table[k].hp = 0;
            if ((unsigned short)monster_table[k].type == 8) monster_table[k].hp = 0x37;
        }
        for (k = 0; k < B00075618_b1.n_fixtures; k++) {
            pf_file_read(&rec, LEVEL_FILE_RECORD_SIZE, file);
            fixture_table[k].col_cell = rec.col_cell;
            fixture_table[k].col_frac = rec.col_frac;
            fixture_table[k].row_cell = rec.row_cell;
            fixture_table[k].row_frac = rec.row_frac;
            fixture_table[k].type = rec.type;
            fixture_table[k].timer = 0;
            fixture_table[k].facing = rec.facing;
            fixture_table[k].frame = 0;
            fixture_group = (rec.type - 2) / 3;
            if (fixture_group >= 0 && fixture_group < 10) g_view_group_fixture[fixture_group] = k;
            fixture_table[k].cell = fixture_table[k].row_cell * B00075618_b1.width + fixture_table[k].col_cell;
        }
        for (k = 0; k < B00075618_b1.n_floor_items; k++) {
            pf_file_read(&rec, LEVEL_FILE_RECORD_SIZE, file);
            if (rec.type == 0x54) rec.type = 0x58;
            floor_item_table[k].col_cell = rec.col_cell;
            floor_item_table[k].col_frac = rec.col_frac;
            floor_item_table[k].row_cell = rec.row_cell;
            floor_item_table[k].row_frac = rec.row_frac;
            floor_item_table[k].type = rec.type;
            floor_item_table[k].timer = 0;
            floor_item_table[k].facing = 0;
            floor_item_table[k].frame = 0;
            floor_item_table[k].cell = floor_item_table[k].row_cell * B00075618_b1.width + floor_item_table[k].col_cell;
        }
    } else {
        for (k = door_count; k < B00075618_b1.width; k++) {
            pf_file_read(&count, 2, file);
            if (count) {
                g_level_col_wall_objects[k] = mem_alloc((count + 1) * COLUMN_ENTRY_SIZE);
                memset(g_level_col_wall_objects[k], 0, (count + 1) * COLUMN_ENTRY_SIZE);
                pf_file_read(g_level_col_wall_objects[k], count * COLUMN_ENTRY_SIZE, file);
            }
        }
        pf_file_read(&g_doors_moving, 1, file);
        for (k = 0; k < B00075618_b1.width; k++) {
            pf_file_read(&count, 2, file);
            if (count) {
                g_level_col_doors[k] = mem_alloc((count + 1) * COLUMN_ENTRY_SIZE);
                memset(g_level_col_doors[k], 0, (count + 1) * COLUMN_ENTRY_SIZE);
                pf_file_read(g_level_col_doors[k], count * COLUMN_ENTRY_SIZE, file);
            }
        }
        pf_file_read(monster_table, B00075618_b1.n_monsters * LEVEL_RECORD_SIZE, file);
        pf_file_read(&k, 2, file);
        pf_file_read(fixture_table, B00075618_b1.n_fixtures * LEVEL_RECORD_SIZE, file);
        pf_file_read(floor_item_table, B00075618_b1.n_floor_items * LEVEL_RECORD_SIZE, file);
    }
    level_set_monster_presence();
    if (g_opt_step_movement) mon_snap_to_grid();
    g_level_trigger_scripts = mem_alloc(TRIGGER_SCRIPTS_SIZE);
    pf_file_read(g_level_trigger_scripts, TRIGGER_SCRIPTS_SIZE, file);
    pf_file_seek(4, 1, file);
    pf_file_read(g_automap_cells, B00075618_b1.width * B00075618_b1.height, file);
    pf_file_read(&k, 4, file);
    memset(g_automap_notes, 0, AUTOMAP_NOTES_SIZE);
    if (k < 0x7ff) pf_file_read(g_automap_notes, k, file);
    pf_file_close(file);
    if (B00075618_b1.sky_set == 0xff) {
        shade_set_ambient(g_level_env_light[level_no * 3]);
        shade_set_boost(g_level_env_param3[level_no * 3]);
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
        snd_music_play_fade(B00075618_b1.music, 1, MUSIC_FADE_TIME);
    }
    if (!g_level_env_table[level_no * 3] && !g_palette_set) g_palette_set = -1;
    view_set_palette_set(g_level_env_table[level_no * 3]);
    if (level_no == 0x17) g_pending_story_event = 4;
    if (level_no == 0x15) g_pending_story_event = 0xc;
    if (level_no == 0xb) g_pending_story_event = 0x3d;
    g_world_active = saved_world_active;
    if (level_no == 8 && quest_flag_test(0x20)) {
        story_possess_member();
        quest_flag_clear(0x20);
    }
    if (6 == old_level) {
        if (level_no == 0xa) {
            quest_flag_set(0xc2);
            script_open_door_fixture(0x31, 0x5e);
        }
        if (party_has_all_item_pieces()) quest_flag_set(0xd1);
        else g_pending_story_event = 0x51;
    }
    if (level_no == 0xc) g_pending_story_event = 0xe;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    g_timed_script_phase = 0;
    g_timed_script_mark = 0;
    party_check_all_down();
}

#undef g_level_trigger_scripts
#undef monster_table
#undef floor_item_table
#undef level_map_words
#undef g_monster_types
#undef fixture_table
#pragma pack()

/* Module data: messages, the work file name and the per-level environment table */
char *g_msg_no_work_space = "No Space Available For Temporary Work Area";
char *g_msg_work_open_error = "Error trying to open level temp file.";
char *g_msg_no_levels_dat = "Cannot find file levels.dat";
char g_level_work_path[16] = "work\\lev???.dat";   /* the level number is written into the ??? */
/* three bytes per level (indexed level * 3 through the three symbols, which overlay one table): palette set,
   ambient shade, shade boost */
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
