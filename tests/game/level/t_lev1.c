/* Class 3 unit test with an in-memory file system, CODE.2: level change and level work files, m270ac (unmodified object).
   The file wrappers (open / create / delete / read / write / seek / close) are a small in-memory file system in the driver
   (LEVELS.DAT of 32 synthetic levels in the original record format, work\levNNN.dat files written by the module itself
   and read back); pf_mem_alloc / pf_mem_free are an arena that logs; every other callee (quest flags from a table, music,
   shading, sky, party checks, speech, dice, the automap builders, sys_fatal) is a logging fake.  Game state is in data stubs.
   Per call "nothing else changed" is a CRC of all data stubs without the objects the call may write.
   level_init_neighbour_offsets  both ring tables for widths 0 .. 200 and a negative one
   story_possessed_speaks        every level 0..0x20 x quest flag 0x37 x party patterns (speech, flag changes, rand pinned)
   level_set_monster_presence    hidden bit and type changes of 86 monster types over levels, hours and quest flag sets
   level_write_checked           ok write and short write (fatal message)
   level_save_work               work file of synthetic levels: file image CRC, section offsets, file name digits, error paths
   level_enter                   same level, LEVELS.DAT -> level, work file round trip, every special level, the music / sky / fog tails
   level_save_work, level_write_checked, story_possessed_speaks and level_set_monster_presence are also reached by level_enter. */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* branch-review: story_possessed_speaks CODE2 (4.S13)
 *   source: src/game/level/load.c at phase3; case ids of tests/expected/code2/lev1.txt (possessed: levels 0..0x20 x flag 0x37
 *           x six member patterns 0x8000 0x100 0x140 0 0x8100 0x1100; the "all patterns" CRC lines have every level with each)
 *   loop#1  members 0..3: exit at the bound possessed (every call); no early exit (continue only skips the speech)
 *   if#1    !(status & GONE) && (status & POSSESSED): both operands possessed (level=0: status 0140 x 4); GONE set possessed
 *           (8100, 8000 untouched); not possessed possessed (0000 / 1100 without 0x100: level=21 flag37=1 member 3)
 *   if#2    quest flag 0x37: set possessed (flag37=1); clear possessed (flag37=0)
 *   if#3    flag 0x37 safe-level chain (9 operands): possessed (flag37=1 say calls per level: 0 at each listed level
 *           6 7 8 10 11 15 18 20 21; the others speak: level=0, 5; flag37=1 all patterns crc)
 *   if#4    the other chain (10 operands): possessed (flag37=0 level=5: no say; levels 5 8 10 11 12 15 18 20 21 24 stop
 *           it, the others speak: level=0; flag37=0 all patterns crc)
 *   mutate-branches: 23 of 23 killed (CONFIG=reference)
 */
/* branch-review: level_write_checked CODE2 (4.V1)
 *   source: src/game/level/load.c at phase3; case ids of tests/expected/code2/lev1.txt
 *   if#1    write != length: taken write_checked (mode=1: the short write, FATAL logged); not taken write_checked (mode=0)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: level_save_work CODE2 (4.V1)
 *   source: src/game/level/load.c at phase3; case ids of tests/expected/code2/lev1.txt (every line of the level_save_work cases starts "save")
 *   if#1    level_no == -1 || g_level_save_inhibit: level_no == -1 save (save level -1: nothing called); g_level_save_inhibit save (save inhibited); neither save (save level=3 as 0 ...)
 *   if#2    file == -1: taken save (save open fails: FATAL logged, the writes go on with the handle -1); not taken save (save level=3 as 0)
 *   loop#1  for col < width (wall object lists): body and exit at the bound save (save level=3 .. 27: every column)
 *   if#3    g_level_col_wall_objects[col]: taken save (the columns with a list: offsets / file CRC); not taken save (the empty columns)
 *   loop#2  while (kind || flags & 0x10): kind non-zero save (save level=3 ...); kind 0 with flag 0x10 save (the CRC of the column lists); exit at kind 0 without 0x10 save
 *   loop#3  for col < width (door lists): body and exit at the bound save (save level=3 .. 27)
 *   if#4    g_level_col_doors[col]: taken save (the columns with doors); not taken save (the others)
 *   loop#4  while (kind): body save (doors counted); exit at kind 0 save
 *   mutate-branches: 39 of 39 killed (CONFIG=reference; +0x191 je, +0x1c9 je killed by a hang: the column list count loops)
 */
/* branch-review: level_enter CODE2 (4.V1)
 *   source: src/game/level/load.c at phase3; case ids of tests/expected/code2/lev1.txt (enter: the same level and 6 -> 0xa / 0xc; enter-dat: from
 *           LEVELS.DAT with old level -1, every level 0 .. 31 (full lines for 0-2, 8, 11, 12, 21, 23, 26, 31, state CRC lines for the others);
 *           trip: 3, 5 from LEVELS.DAT, then 3, 5 from their work files, 6, 3)
 *   if#1    level_no == 0x1a: taken enter (same level 1a: qset(1d)) enter-dat (level=26); not taken enter (same level 5)
 *   if#2    level_no == 0xb: taken enter (same level b: qset(1e)) enter-dat (level=11); not taken enter (same level 5)
 *   if#3    old_level == level_no: taken enter (same level 5: nothing else); not taken enter-dat trip
 *   if#4    file != -1 (the work file): taken trip (3 and 5 again: openr(work\lev003.dat)=10); not taken enter-dat trip (the first 3, 5, 6)
 *   if#5    file == -1 (LEVELS.DAT): not taken enter-dat; unreached: taken - a missing LEVELS.DAT is fatal in the game (the fake returns and the function goes on with an unassigned offset; the driver's note)
 *   if#6    snd_music_get_group() != j || snd_music_get_song() != 1 (fade out): group differs enter-dat (level=1: fadeout); group equal, song not 1 enter-dat (the CRC lines of the levels with group = music, song 2); neither enter-dat (level=0, level=12: no fadeout)
 *   loop#1  for k < height (the map rows): body and exit at the bound enter-dat trip
 *   loop#2  for k < MAX_MAP_WIDTH (the wall lists freed): body and exit at the bound enter-dat trip
 *   if#7    g_level_col_wall_objects[k]: taken trip (the lists of the level before freed); not taken enter-dat (level=0: none before)
 *   loop#3  for k < MAX_MAP_WIDTH (the door lists freed): body and exit at the bound enter-dat trip
 *   if#8    g_level_col_doors[k]: taken trip; not taken enter-dat (level=0)
 *   if#9    g_level_trigger_scripts: taken trip (freed); not taken enter-dat (level=0)
 *   if#10   from_levels_dat == 1: taken enter-dat; not taken trip (from the work file)
 *   loop#4  for k < width (the columns of LEVELS.DAT): body and exit at the bound enter-dat
 *   if#11   count (a column with objects): taken enter-dat (level=1: alloc(20)); not taken enter-dat (the empty columns)
 *   loop#5  for j < count: body and exit at the bound enter-dat
 *   if#12   entry[0] == 1 (a door, to the scratch list): taken enter-dat (doors crc); not taken enter-dat (walls crc)
 *   loop#6  for k < width (the door lists): body and exit at the bound enter-dat
 *   loop#7  for j < door_count: body and exit at the bound enter-dat
 *   if#13   scratch[5] == k: taken enter-dat (doors crc); not taken enter-dat
 *   if#14   count (a column with doors): taken enter-dat; not taken enter-dat
 *   loop#8  for j < count (cursor over the scratch list): body and exit at the bound enter-dat
 *   if#15   cursor[5] == k: taken enter-dat; not taken enter-dat (doors of other columns passed over)
 *   loop#9  for k < n_monsters: body enter-dat (level=1: mon=1); exit at the bound enter-dat (level=0: mon=0) and after the records
 *   if#16   flags & 0x30000000 (hit dice rolled): taken enter-dat (mon crc); not taken enter-dat
 *   if#17   type == 8 (hp 0x37): taken enter-dat (mon crc); not taken enter-dat
 *   loop#10 for k < n_fixtures: body and exit at the bound enter-dat
 *   if#18   fixture_group >= 0 && fixture_group < 10: both enter-dat (groupfix=0000.ffff.ffff); group < 0 enter-dat (types 0, 1); group >= 10 enter-dat (groupfix ffff)
 *   loop#11 for k < n_floor_items: body and exit at the bound enter-dat
 *   if#19   rec.type == 0x54 (made 0x58): taken enter-dat (items crc); not taken enter-dat
 *   loop#12 for k < width (the work file's wall lists): body and exit at the bound trip
 *   if#20   count: taken trip; not taken trip (empty columns)
 *   loop#13 for k < width (the work file's door lists): body and exit at the bound trip
 *   if#21   count: taken trip; not taken trip
 *   if#22   g_opt_step_movement (mon_snap_to_grid): taken enter-dat (levels 2, 3, 6, 7, ...); not taken enter-dat (level=0)
 *   if#23   notes length < 0x7ff: taken enter-dat trip (notes crc); not taken enter-dat (the CRC lines)
 *   if#24   g_level_header.sky_set == 0xff: taken enter-dat (level=0: sky=ff); not taken enter-dat (level=1)
 *   if#25   !g_level_header.fog_range: taken enter-dat (level=0: fog=1); not taken enter-dat (level=1: fog=41)
 *   if#26   snd_music_get_group() != j || snd_music_get_song() != 1 (start the music): as if#6 enter-dat
 *   if#27   !g_level_env_table[level_no * 3] && !g_palette_set: both enter-dat (level=29: palette=-1); the table non-zero enter-dat; g_palette_set non-zero enter-dat (level=0: palette=5)
 *   if#28   level_no == 0x17: taken enter-dat (level=23: pending=4); not taken enter-dat
 *   if#29   level_no == 0x15: taken enter-dat (level=21: pending=12); not taken enter-dat
 *   if#30   level_no == 0xb: taken enter-dat (level=11: pending=61); not taken enter-dat
 *   if#31   level_no == 8 && quest_flag_test(0x20): both enter-dat (level=8, flag 0x20 set); level_no not 8 enter-dat
 *   if#32   6 == old_level: taken enter (6 -> 0xa, 6 -> 0xc); not taken enter-dat
 *   if#33   level_no == 0xa: taken enter (6 -> 0xa: qset(c2)); not taken enter (6 -> 0xc)
 *   if#34   party_has_all_item_pieces(): taken enter (6 -> 0xa pieces=1: d1=1); not taken enter (pieces=0: pending=51)
 *   if#35   level_no == 0xc: taken enter (6 -> 0xc: pending=e) enter-dat (level=12: pending=14); not taken enter-dat
 *   mutate-branches: 54 of 54 killed (CONFIG=reference)
 *   4.U3: the split into ordered steps starts from the code 4.V1 left (the branches above are its branches): level_enter keeps
 *         if#3, the music (if#6, if#26), the shading (if#24), the palette (if#27) and the possession (if#31); the steps are
 *         level_entry_flags (if#1, if#2), level_open (if#4, if#5), level_read (loop#1-13, if#7-23 with the record rules
 *         level_place_monster / _fixture / _floor_item: if#16-19), level_settle (if#25), level_arrival_events (if#28-30),
 *         level_arrival_quests (if#32-35); every call stays in its place in the order the log shows
 *   mutate-branches: 54 of 54 killed (CONFIG=modular, rule 2a: the code 4.V1 left)
 *   4.A1c: no change of the function's code (the environment table it reads is one object, lenv->level[n].ambient /
 *         .boost / .palette_set: the same instructions, relocations only - gate b4's state-map rule); the driver's file memory starts defined (WORK_BYTE0), which stales the records:
 *         run again on today's code, which keeps if#3, if#6, if#24, if#26, if#27 and if#31 of the list above (4.U3)
 *   mutate-branches: 16 of 16 killed (CONFIG=modular: the code as lane 4.U3 left it)
 */
/* covers: level_init_neighbour_offsets level_write_checked level_save_work story_possessed_speaks level_set_monster_presence level_enter */
extern void level_init_neighbour_offsets(void), level_write_checked(void *, int, int), level_save_work(int), story_possessed_speaks(void), level_set_monster_presence(void), level_enter(int);
extern unsigned char g_level_header[676];
extern unsigned char g_party[4 * 0x248];
extern unsigned short g_level_map[128 * 128];
extern unsigned char g_automap_cells[16384], g_automap_notes[2048];
extern P32T(uchar) g_level_col_wall_objects[128]; extern P32T(uchar) g_level_col_doors[130]; extern P32T(uchar) g_level_trigger_scripts;
extern unsigned char g_monsters[2200], g_floor_items[6600], g_fixtures[9900];
extern P32T(char) g_monster_types;
extern short g_cell_ring1[16], g_cell_ring2[16], g_view_group_fixture[10];
extern unsigned char g_level_save_inhibit, g_world_active, g_opt_distancing, g_view_fog_limit, g_opt_step_movement, g_doors_moving, g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3;
extern int g_speech_voice, g_timed_script_phase, g_timed_script_mark, g_palette_set, g_missile_count, g_sky_last_hour;
extern unsigned g_level, g_pending_story_event, g_time_of_day;
extern char g_level_work_path[16];
extern P32T(char) g_msg_no_work_space; extern P32T(char) g_msg_work_open_error; extern P32T(char) g_msg_no_levels_dat;
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];

#define HW (*(short *)(g_level_header + 1))
#define HH (*(short *)(g_level_header + 3))
#define HNMON (*(short *)(g_level_header + 0x28a))
#define HNITEM (*(short *)(g_level_header + 0x28c))
#define HNFIX (*(short *)(g_level_header + 0x28e))
#define STATUS(k) (*(unsigned short *)(g_party + (k) * 0x248 + 0x10))

/* log ------------------------------------------------------------------------------------------------------------ */
static char lg[6000];
static void LOGF(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt); if (strlen(lg) < 5500) vsprintf(lg + strlen(lg), fmt, ap); va_end(ap);
}
static unsigned long qcrc; static int qn;

/* in-memory file system ---------------------------------------------------------------------------------------------- */
#define NF 6
#define FMAX 100000L
#define WORK_BYTE0 0x28   /* byte 0 of a work file, which the game never writes (main) */
static struct { char name[24]; unsigned char *data; long len; int exists; } fs[NF];
static struct { int f; long pos; int open; } hd[16];
static int fail_write_at = -1, nwrites, fail_open_rw;
static unsigned char *fbuf[NF];
static int find(const char *name, int create)
{
    int i;
    for (i = 0; i < NF; i++) if (fs[i].exists && !strcmp(fs[i].name, name)) return i;
    if (!create) return -1;
    for (i = 0; i < NF; i++) if (!fs[i].exists) { strcpy(fs[i].name, name); fs[i].exists = 1; fs[i].len = 0; fs[i].data = fbuf[i]; return i; }
    return -1;
}
static int newh(int f) { int h; for (h = 0; h < 16; h++) if (!hd[h].open) { hd[h].open = 1; hd[h].f = f; hd[h].pos = 0; return h + 10; } return -1; }
int pf_file_open_read(const char *name) { int f = find(name, 0), h = f < 0 ? -1 : newh(f); LOGF(" openr(%s)=%d", name, h); return h; }
int pf_file_open_rw(const char *name) { int f = find(name, 0), h = (f < 0 || fail_open_rw) ? -1 : newh(f); LOGF(" openrw(%s)=%d", name, h); return h; }
int pf_file_create(const char *name) { int f = find(name, 1); if (f >= 0) fs[f].len = 0; LOGF(" create(%s)", name); return f < 0 ? -1 : newh(f); }
void pf_file_delete(const char *name) { int f = find(name, 0); LOGF(" delete(%s)", name); if (f >= 0) fs[f].exists = 0; }
void pf_file_close(int h) { LOGF(" close(%d)", h); if (h >= 10 && h < 26) hd[h - 10].open = 0; }
int pf_file_read(void *buf, unsigned n, int h)
{
    long got; int i = h - 10;
    if (i < 0 || i > 15 || !hd[i].open) { LOGF(" read(%u,%d) BAD", n, h); return 0; }
    got = fs[hd[i].f].len - hd[i].pos; if (got < 0) got = 0; if (got > (long)n) got = (long)n;
    memcpy(buf, fs[hd[i].f].data + hd[i].pos, (unsigned)got); hd[i].pos += got;
    qn++; qcrc = t_crc_long(qcrc, (long)n); if (got != (long)n) LOGF(" SHORTREAD(%u,%ld)", n, got);
    return (int)got;
}
int pf_file_write(const void *buf, unsigned n, int h)
{
    int i = h - 10; long end;
    nwrites++;
    if (i < 0 || i > 15 || !hd[i].open) { LOGF(" write(%u,%d) BAD", n, h); return 0; }
    if (nwrites == fail_write_at) { LOGF(" write#%d(%u) FAILS", nwrites, n); return (int)n - 1; }
    end = hd[i].pos + (long)n; if (end > FMAX) return 0;
    /* lane 4.A1c (lane 4.V6's finding): a null source (level_save_work of the "enter 6 ->" cases, whose state has no
       trigger scripts: the original reads address 0, harmless under DOS/4GW, a fault natively) writes zeros - nothing
       reads those files back */
    if (buf) memcpy(fs[hd[i].f].data + hd[i].pos, buf, n); else memset(fs[hd[i].f].data + hd[i].pos, 0, n);
    hd[i].pos = end; if (end > fs[hd[i].f].len) fs[hd[i].f].len = end;
    return (int)n;
}
long pf_file_seek(long off, int whence, int h)
{
    int i = h - 10;
    if (i < 0 || i > 15 || !hd[i].open) { LOGF(" seek(%ld,%d,%d) BAD", off, whence, h); return -1; }
    hd[i].pos = whence == 0 ? off : whence == 1 ? hd[i].pos + off : fs[hd[i].f].len + off; LOGF(" seek(%ld,%d,%d)", off, whence, h);
    return hd[i].pos;
}
void sys_fatal(char *msg) { LOGF(" FATAL(%s)", msg); }

/* memory */
static unsigned char arena[60000]; static unsigned apos;
static int off_(const void *p) { return p ? (int)((const unsigned char *)p - arena) : -1; }
void *pf_mem_alloc(int n)
{
    unsigned char *p = arena + apos; LOGF(" alloc(%d)=%d", n, (int)apos); apos = (apos + (unsigned)n + 3) & ~3u;
    if (apos > sizeof arena) { LOGF(" ARENA FULL"); apos = 0; p = arena; }
    return p;
}
void pf_mem_free(void *p) { LOGF(" free(%d)", off_(p)); }

/* logging fakes */
static unsigned char qf[256]; static int music_group, music_song, have_pieces;
int quest_flag_test(int i) { qn++; qcrc = t_crc_long(qcrc, i); return qf[i & 255]; }
void quest_flag_set(int i) { LOGF(" qset(%x)", i); qf[i & 255] = 1; }
void quest_flag_clear(int i) { LOGF(" qclr(%x)", i); qf[i & 255] = 0; }
void hud_party_say(int i, int s) { LOGF(" say(%d,%x)", i, s); }
int mon_type_is_hostile(int t) { qn++; qcrc = t_crc_long(qcrc, 0x1000 + t); return t % 3 != 0; }
int dice_roll(int n, int d, int b, int bonus) { LOGF(" dice(%d,%d,%d,%d)", n, d, b, bonus); return n * 1000 + d * 10 + b + bonus; }
void clock_state_push(int v) { LOGF(" clkpush(%d)", v); }
void clock_state_pop(void) { LOGF(" clkpop"); }
int snd_music_get_group(void) { return music_group; }
int snd_music_get_song(void) { return music_song; }
void snd_music_fade_out(int a) { LOGF(" fadeout(%x)", a); }
void snd_music_wait_fade(void) { LOGF(" waitfade"); }
void snd_music_play_fade(int a, int b, int c) { LOGF(" playfade(%d,%d,%x)", a, b, c); }
void mon_snap_to_grid(void) { LOGF(" snap"); }
void shade_set_ambient(int v) { LOGF(" ambient(%d)", v); }
void shade_set_boost(int v) { LOGF(" boost(%d)", v); }
void sky_hourly_update(void) { LOGF(" sky(%d)", g_sky_last_hour); }
void view_set_palette_set(int m) { LOGF(" palset(%d)", m); }
void story_possess_member(void) { LOGF(" possess"); }
void script_open_door_fixture(int x, int y) { LOGF(" opendoor(%x,%x)", x, y); }
int party_has_all_item_pieces(void) { LOGF(" pieces=%d", have_pieces); return have_pieces; }
void party_check_all_down(void) { LOGF(" alldown"); }
static int nots = 37;
void automap_build_cells(void) { int i; LOGF(" buildcells"); for (i = 0; i < 16384; i++) g_automap_cells[i] = (unsigned char)(i * 7 + 3); }
int automap_notes_size(void) { LOGF(" notes_size=%d", nots); return nots; }

/* snapshot ----------------------------------------------------------------------------------------------------------- */
static unsigned char *dlo, *dhi;
static unsigned long snap(const t_span *ex, int n)
{
    return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n);
}
#define SP(o) { (const void *)&(o), sizeof(o) }
static t_span lev_ex[] = { SP(g_level_header), SP(g_automap_notes), SP(g_level_col_wall_objects), SP(g_level_col_doors), SP(g_level_trigger_scripts), SP(g_monsters),
    SP(g_floor_items), SP(g_fixtures), SP(g_cell_ring1), SP(g_cell_ring2), SP(g_view_group_fixture), SP(g_level), SP(g_pending_story_event), SP(g_palette_set), SP(g_missile_count), SP(g_world_active),
    SP(g_view_fog_limit), SP(g_sky_last_hour), SP(g_timed_script_phase), SP(g_timed_script_mark), SP(g_doors_moving), SP(g_portrait_dirty), SP(g_portrait_dirty_1), SP(g_portrait_dirty_2), SP(g_portrait_dirty_3), SP(g_level_work_path) };
#define NLEV (sizeof lev_ex / sizeof lev_ex[0])

/* synthetic LEVELS.DAT -------------------------------------------------------------------------------------------------- */
static char types[48 * 0x45];
static void p16(unsigned char *b, long at, unsigned v) { b[at] = (unsigned char)v; b[at + 1] = (unsigned char)(v >> 8); }
static void p32(unsigned char *b, long at, unsigned long v) { p16(b, at, (unsigned)v); p16(b, at + 2, (unsigned)(v >> 16)); }
static void make_levels(void)
{
    unsigned char *b = fbuf[0]; int lvl, k, j, w, h; long at;
    memset(b, 0x6b, 0x30000); fs[0].exists = 1; strcpy(fs[0].name, "levels.dat"); fs[0].data = b; fs[0].len = 0x30000;
    for (lvl = 0; lvl < 32; lvl++) {
        long off = 0x400 + (long)lvl * 0x1400; int ncol = 0, ncells;
        p32(b, 4 + lvl * 4, (unsigned long)off); at = off + 0x1d; t_seed(1000 + lvl);
        w = 4 + lvl % 5; h = 3 + lvl % 3;
        for (j = 0; j < 0x2a4; j++) b[at + j] = (unsigned char)t_rand();
        b[at + 1] = (unsigned char)w; b[at + 2] = 0; b[at + 3] = (unsigned char)h; b[at + 4] = 0;
        p16(b, at + 0x28a, (unsigned)(lvl % 4)); p16(b, at + 0x28c, (unsigned)(1 + lvl % 3)); p16(b, at + 0x28e, (unsigned)(2 + lvl % 2));
        b[at + 0x290] = (unsigned char)(lvl % 4 == 0 ? 0xff : lvl % 4); b[at + 0x29a] = (unsigned char)(lvl % 3 == 0 ? 0 : 40 + lvl); b[at + 0x29b] = 0; b[at + 0x29c] = (unsigned char)(lvl % 6 + 1);
        at += 0x2a4;
        for (k = 0; k < w * h; k++) { p16(b, at, t_rand() & 0xffff); at += 2; }
        for (k = 0; k < w; k++) {
            int n = (int)t_rand_n(4); p16(b, at, (unsigned)n); at += 2;
            for (j = 0; j < n; j++) {
                int q; for (q = 0; q < 10; q++) b[at + q] = (unsigned char)t_rand();
                b[at] = (unsigned char)(t_rand_n(3) == 0 ? 1 : 2 + t_rand_n(5)); b[at + 5] = (unsigned char)t_rand_n((unsigned)w + 1); at += 10;
            }
        }
        for (k = 0; k < (lvl % 4) + (1 + lvl % 3) + (2 + lvl % 2); k++) {
            int kind, ismon = k < lvl % 4, isitem = k >= (lvl % 4) + (2 + lvl % 2);
            kind = ismon ? (int)t_rand_n(48) : (isitem ? (t_rand_n(3) == 0 ? 0x54 : (int)t_rand_n(40)) : (int)t_rand_n(33));
            p16(b, at, (unsigned)kind); p16(b, at + 2, t_rand_n((unsigned)w)); p16(b, at + 4, t_rand_n(16)); p16(b, at + 6, t_rand_n((unsigned)h)); p16(b, at + 8, t_rand_n(100)); b[at + 10] = (unsigned char)t_rand_n(8); at += 11;
        }
        for (j = 0; j < 0x514; j++) b[at + j] = (unsigned char)(t_rand() >> 3); at += 0x514 + 4;
        ncells = w * h; for (j = 0; j < ncells; j++) b[at + j] = (unsigned char)t_rand(); at += ncells;
        k = lvl % 5 == 0 ? 0x7ff : 10 + lvl; p32(b, at, (unsigned long)k); at += 4; for (j = 0; j < (k < 0x7ff ? k : 0x7ff); j++) b[at + j] = (unsigned char)t_rand(); at += k < 0x7ff ? k : 0;
        (void)ncol;
        if (at - off > 0x1400) { t_line("LEVEL %d TOO BIG", lvl); }
    }
}

/* state dump ---------------------------------------------------------------------------------------------------------------- */
static unsigned long crc_cols(P32T(uchar) *t, int w, int walls)
{
    unsigned long c = 0; int k, n;
    for (k = 0; k < w; k++) {
        if (!P32_GET(t[k])) { c = t_crc_long(c, -1); continue; }
        n = 0; while (n < 40 && (P32_GET(t[k])[n * 10] || (walls && (*(int *)&P32_GET(t[k])[n * 10 + 1] & 0x10)))) n++;
        c = t_crc_long(c, n); c = t_crc(c, P32_GET(t[k]), (unsigned)(n + 1) * 10);
    }
    return c;
}
static void dump(const char *tag)
{
    int w = HW, h = HH;
    t_line("%s level=%u w=%d h=%d mon=%d items=%d fix=%d music=%d sky=%02x fog=%d", tag, g_level, w, h, HNMON, HNITEM, HNFIX, g_level_header[0x29c], g_level_header[0x290], *(short *)(g_level_header + 0x29a));
    t_line("%s  crc header=%08lx map=%08lx walls=%08lx doors=%08lx mon=%08lx fix=%08lx items=%08lx trig=%08lx cells=%08lx notes=%08lx", tag, t_crc(0, g_level_header, 676), t_crc(0, g_level_map, (unsigned)(w * h * 2)),
           crc_cols(g_level_col_wall_objects, w, 1), crc_cols(g_level_col_doors, w, 0), t_crc(0, g_monsters, (unsigned)HNMON * 22), t_crc(0, g_fixtures, (unsigned)HNFIX * 22), t_crc(0, g_floor_items, (unsigned)HNITEM * 22),
           P32_GET(g_level_trigger_scripts) ? t_crc(0, P32_GET(g_level_trigger_scripts), 0x514) : 0, t_crc(0, g_automap_cells, (unsigned)(w * h)), t_crc(0, g_automap_notes, 0x800));
    t_line("%s  state pending=%u palette=%d missiles=%d world=%d fog_limit=%d sky_hour=%d phase=%d mark=%d portraits=%d%d%d%d doors_moving=%d groupfix=%04x.%04x.%04x ring1=%d,%d ring2=%d,%d", tag,
           g_pending_story_event, g_palette_set, g_missile_count, g_world_active, g_view_fog_limit, g_sky_last_hour, g_timed_script_phase, g_timed_script_mark, g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2,
           g_portrait_dirty_3, g_doors_moving, g_view_group_fixture[0] & 0xffff, g_view_group_fixture[4] & 0xffff, g_view_group_fixture[9] & 0xffff, g_cell_ring1[3], g_cell_ring1[7], g_cell_ring2[3], g_cell_ring2[15]);
    t_line("%s  log:%s", tag, lg);
}
static void reset_level_state(void)
{
    int k; apos = 0; memset(arena, 0xaa, sizeof arena);
    for (k = 0; k < 128; k++) P32_SET(g_level_col_wall_objects[k], 0); for (k = 0; k < 130; k++) P32_SET(g_level_col_doors[k], 0); P32_SET(g_level_trigger_scripts, 0);
    memset(g_level_header, 0, sizeof g_level_header); memset(g_level_map, 0, sizeof g_level_map); memset(g_monsters, 0, sizeof g_monsters); memset(g_fixtures, 0, 22 * 40); memset(g_floor_items, 0, 22 * 40);
    memset(g_view_group_fixture, 0xff, sizeof g_view_group_fixture); memset(g_automap_cells, 0, 64); memset(g_automap_notes, 0xcd, 0x800); g_level = (unsigned)-1;
}

int main(void)
{
    int bad = 0, i, j, k, v, lv; unsigned long before, after, crc; t_span ex[NLEV + 4];
    static const int widths[] = { 0, 1, 2, 3, 64, 127, 128, 200, -3 };
    t_check("m270ac.data", t_region("m270ac.data", &dlo, &dhi), 1);
    for (i = 0; i < NF; i++) {
        fbuf[i] = (unsigned char *)malloc(i == 0 ? 0x30000 : 0x4000 + 0x30000 / 2); if (!fbuf[i]) { t_line("no memory"); return 1; }
        /* lane 4.A1c (lane 4.V6's finding): the files' memory starts defined.  level_save_work never writes byte 0 of a
           work file (it seeks past it), so the "save level=" CRCs took that byte as the allocator left it: WORK_BYTE0
           under DOS when the goldens were taken, and that value is kept (the reference gives the same lines with it) */
        memset(fbuf[i], 0, i == 0 ? 0x30000 : 0x4000 + 0x30000 / 2); if (i) fbuf[i][0] = WORK_BYTE0;
    }
    memcpy(ex, lev_ex, sizeof lev_ex);

    /* level_init_neighbour_offsets ------------------------------------------------------------------------------------------- */
    for (i = 0; i < (int)(sizeof widths / sizeof widths[0]); i++) {
        char w1[200], w2[300]; w1[0] = w2[0] = 0;
        memset(g_cell_ring1, 0x55, sizeof g_cell_ring1); memset(g_cell_ring2, 0x55, sizeof g_cell_ring2); HW = (short)widths[i];
        ex[0].p = g_cell_ring1; ex[0].n = sizeof g_cell_ring1; ex[1].p = g_cell_ring2; ex[1].n = sizeof g_cell_ring2;
        before = snap(ex, 2); level_init_neighbour_offsets(); after = snap(ex, 2); if (before != after) bad++;
        for (j = 0; j < 8; j++) sprintf(w1 + strlen(w1), " %d", g_cell_ring1[j]); for (j = 0; j < 16; j++) sprintf(w2 + strlen(w2), " %d", g_cell_ring2[j]);
        t_line("neighbours w=%d ring1:%s ring2:%s untouched=%04x,%04x", widths[i], w1, w2, g_cell_ring1[8] & 0xffff, g_cell_ring2[15 + 0] & 0xffff);
    }

    /* level_write_checked: the write is complete / one byte short at the second call ---------------------------------------------- */
    for (i = 0; i < 2; i++) {
        unsigned char data[20]; int f; memset(data, 0x42, sizeof data);
        fs[1].exists = 0; f = find("t.dat", 1); (void)f; lg[0] = 0; nwrites = 0; fail_write_at = i ? 1 : -1; v = pf_file_create("t.dat");
        level_write_checked(data, 20, v); level_write_checked(data, 0, v); level_write_checked(data, 7, v);
        t_line("write_checked mode=%d log:%s file len=%ld", i, lg, fs[find("t.dat", 0)].len); pf_file_close(v); pf_file_delete("t.dat"); fail_write_at = -1;
    }

    /* story_possessed_speaks ----------------------------------------------------------------------------------------------------------- */
    {
        static const unsigned short pat[6] = { 0x8000, 0x100, 0x140, 0x0, 0x8100, 0x1100 };
        for (v = 0; v < 2; v++) {
            char w[400]; w[0] = 0; crc = 0; memset(qf, 0, sizeof qf); qf[0x37] = (unsigned char)v;
            for (lv = 0; lv <= 0x20; lv++) {
                int calls = 0; char *s;
                t_seed(40 + lv); srand(lv * 3 + v);
                for (k = 0; k < 4; k++) STATUS(k) = pat[t_rand_n(6)];
                if (lv == 0) for (k = 0; k < 4; k++) STATUS(k) = 0x140;
                g_level = (unsigned)lv; g_speech_voice = -1; lg[0] = 0; ex[0].p = g_party; ex[0].n = sizeof g_party; ex[1].p = &g_speech_voice; ex[1].n = 4;
                before = snap(ex, 2); story_possessed_speaks(); after = snap(ex, 2); if (before != after) bad++;
                for (s = lg; (s = strstr(s, "say(")) != 0; s++) calls++;
                crc = t_crc(crc, lg, strlen(lg)); crc = t_crc(crc, g_party, sizeof g_party); crc = t_crc_long(crc, g_speech_voice);
                sprintf(w + strlen(w), " %d", calls);
                if (lv == 0 || lv == 5 || lv == 0x15) t_line("possessed flag37=%d level=%d status=%04x %04x %04x %04x voice=%d log:%s", v, lv, STATUS(0), STATUS(1), STATUS(2), STATUS(3), g_speech_voice, lg);
            }
            t_line("possessed flag37=%d say calls per level 0..0x20:%s crc=%08lx", v, w, crc);
        }
        /* every member state and every level on its own: the 2 x 33 x 4 outcomes, with all four members possessed */
        for (v = 0; v < 2; v++) {
            crc = 0; qf[0x37] = (unsigned char)v;
            for (lv = 0; lv <= 0x20; lv++) for (i = 0; i < 6; i++) {
                srand(i * 100 + lv); for (k = 0; k < 4; k++) STATUS(k) = pat[(i + k) % 6]; g_level = (unsigned)lv; lg[0] = 0; story_possessed_speaks();
                crc = t_crc(crc, lg, strlen(lg)); crc = t_crc(crc, g_party, sizeof g_party);
            }
            t_line("possessed flag37=%d all patterns crc=%08lx", v, crc);
        }
        for (k = 0; k < 4; k++) STATUS(k) = 0;
    }

    /* level_set_monster_presence ------------------------------------------------------------------------------------------------------------ */
    {
        static const int levels[] = { 3, 0x12, 0x1f, 0x19, 0x1a, 0xb, 0x18 }, hours[] = { 0, 4, 5, 12, 20, 21, 23 };
        memset(types, 0, sizeof types); for (i = 0; i < 48; i++) types[i * 0x45 + 0x1d] = (char)(2 + i % 3); P32_SET(g_monster_types, types);
        for (i = 0; i < 4; i++) STATUS(i) = 0;
        for (i = 0; i < 7; i++) {
            crc = 0; qn = 0; qcrc = 0;
            for (j = 0; j < 7; j++) for (k = 0; k < 6; k++) {
                int m; memset(qf, 0, sizeof qf);
                t_seed(300 + (unsigned)(i * 100 + j * 10 + k));
                if (k) for (m = 0; m < 256; m++) qf[m] = (unsigned char)(t_rand_n((unsigned)k + 1) == 0);
                HNMON = 90; for (m = 0; m < 90; m++) { unsigned char *r = g_monsters + m * 22; int tp = m < 86 ? m : (m % 7) * 11; memset(r, 0, 22); *(unsigned short *)(r + 14) = (unsigned short)tp; *(short *)(r + 18) = (short)((m % 3) - 1); r[0xb] = (unsigned char)((m & 1) ? 0xff : 0); }
                g_level = (unsigned)levels[i]; g_time_of_day = (unsigned)hours[j] << 16; lg[0] = 0;
                ex[0].p = g_monsters; ex[0].n = sizeof g_monsters;
                before = snap(ex, 1); level_set_monster_presence(); after = snap(ex, 1); if (before != after) bad++;
                crc = t_crc(crc, g_monsters, 90 * 22); crc = t_crc(crc, lg, strlen(lg)); crc = t_crc_long(crc, qn);
                if (k == 3 && (j == 3 || j == 0)) {
                    char w[400]; w[0] = 0; for (m = 0; m < 86; m++) strcat(w, (g_monsters[m * 22 + 0xb] & 2) ? "1" : "0");
                    t_line("presence level=%x hour=%d flags=%d hidden types 0..85: %s", levels[i], hours[j], k, w);
                    t_line("presence  retyped: type[0x4e..] %d %d log:%s", *(unsigned short *)(g_monsters + 0x4e * 22 + 14), *(short *)(g_monsters + 0x4e * 22 + 18), lg);
                }
            }
            t_line("presence level=%x 7 hours x 6 flag sets crc=%08lx queries=%d qcrc=%08lx", levels[i], crc, qn, qcrc);
        }
        /* a monster of type 0x4e whose flag is set: becomes type 1 with the rolled hit points (here the fake's number) */
        memset(qf, 0, sizeof qf); qf[0x25] = 1; HNMON = 1; memset(g_monsters, 0, 22); *(unsigned short *)(g_monsters + 14) = 0x4e; g_level = 3; lg[0] = 0; level_set_monster_presence();
        t_line("presence type 0x4e: type=%d d8=%08x hp=%d log:%s", *(unsigned short *)(g_monsters + 14), *(int *)(g_monsters + 8), *(short *)(g_monsters + 18), lg);
        HNMON = 0;
    }

    /* the synthetic levels file; the monster type table the loader reads --------------------------------------------------------------------- */
    memset(types, 0, sizeof types);
    t_seed(55); for (i = 0; i < 48; i++) { *(unsigned *)(types + i * 0x45 + 0x35) = (t_rand_n(2) ? 0x10000000u : 0) | (t_rand_n(3) ? 0 : 0x20000000u) | t_rand_n(256); types[i * 0x45 + 0x1d] = (char)(1 + i % 6); }
    P32_SET(g_monster_types, types); make_levels();

    /* level_save_work: states of levels 3, 4, 8, 15 loaded from the file, saved under different numbers ------------------------------------------------------ */
    {
        static const int src[5] = { 3, 4, 8, 15, 27 }, num[5] = { 0, 7, 42, 123, 255 };
        for (i = 0; i < 5; i++) {
            long len; unsigned long fc; int fi; char nm[24]; unsigned char *img;
            reset_level_state(); memset(qf, 0, sizeof qf); lg[0] = 0; g_level_save_inhibit = 0; level_enter(src[i]); lg[0] = 0; nots = i * 311 + 13;
            sprintf(nm, "work\\lev%03d.dat", num[i]); for (j = 0; j < NF; j++) if (fs[j].exists && j) fs[j].exists = 0;
            nwrites = 0; fail_write_at = -1; ex[0].p = g_level_work_path; ex[0].n = sizeof g_level_work_path;
            before = snap(ex, 1); level_save_work(num[i]); after = snap(ex, 1); if (before != after) bad++;
            fi = find(nm, 0); img = fi >= 0 ? fs[fi].data : 0; len = fi >= 0 ? fs[fi].len : -1; fc = fi >= 0 ? t_crc(0, img, (unsigned)len) : 0;
            t_line("save level=%d as %d -> '%s' %s len=%ld crc=%08lx nwrites=%d path=%s", src[i], num[i], nm, fi >= 0 ? "created" : "MISSING", len, fc, nwrites, g_level_work_path);
            if (fi >= 0) { t_line("save  offsets: %08lx %08lx %08lx %08lx %08lx %08lx %08lx first=%02x%02x%02x%02x", *(unsigned long *)(img + 1), *(unsigned long *)(img + 5), *(unsigned long *)(img + 9), *(unsigned long *)(img + 13),
                                  *(unsigned long *)(img + 17), *(unsigned long *)(img + 21), *(unsigned long *)(img + 25), img[0x1d], img[0x1e], img[0x1f], img[0x20]);
                           t_check("header image", memcmp(img + 0x1d, g_level_header, 676), 0); }
            t_line("save  log:%s", lg);
        }
        /* not saved: level -1, the inhibit flag */
        lg[0] = 0; level_save_work(-1); t_line("save level -1 -> log:%s", lg);
        g_level_save_inhibit = 1; level_save_work(5); t_line("save inhibited -> log:%s", lg); g_level_save_inhibit = 0;
        /* errors: a write that comes up short at write number 1, 5, 12, 40; the work file cannot be reopened */
        { static const int fa[5] = { 1, 5, 12, 40, 99 };
          for (i = 0; i < 5; i++) { nwrites = 0; fail_write_at = fa[i]; lg[0] = 0; level_save_work(9); t_line("save write #%d short: log tail:%s", fa[i], lg + (strlen(lg) > 200 ? strlen(lg) - 200 : 0)); }
          fail_write_at = -1; fail_open_rw = 1; lg[0] = 0; level_save_work(9); t_line("save open fails: log:%s", lg); fail_open_rw = 0; }
    }

    /* level_enter ----------------------------------------------------------------------------------------------------------------------------------- */
    {
        /* the same level again: nothing, except the quest flags of two levels */
        for (i = 0; i < 3; i++) {
            static const int lv3[3] = { 5, 0x1a, 0xb };
            reset_level_state(); memset(qf, 0, sizeof qf); g_level = (unsigned)lv3[i]; lg[0] = 0; level_enter(lv3[i]);
            t_line("enter same level %x -> flags 1d=%d 1e=%d log:%s", lv3[i], qf[0x1d], qf[0x1e], lg);
        }
        /* from LEVELS.DAT with old level -1: every level 0..31 once (state CRC lines for all; full lines for chosen ones) */
        for (lv = 0; lv < 32; lv++) {
            reset_level_state(); memset(qf, 0, sizeof qf); lg[0] = 0; g_world_active = (unsigned char)(lv & 1); g_opt_step_movement = (unsigned char)((lv >> 1) & 1); g_opt_distancing = (unsigned char)(lv * 5);
            music_group = lv % 6 + 1; music_song = lv % 3 == 0 ? 1 : 2; g_palette_set = lv % 4 ? 0 : 5; g_pending_story_event = 0; have_pieces = lv & 1; g_sky_last_hour = 7;
            for (i = 0; i < 4; i++) { g_portrait_dirty = g_portrait_dirty_1 = g_portrait_dirty_2 = g_portrait_dirty_3 = 0; }
            if (lv == 8) qf[0x20] = 1;
            memcpy(ex, lev_ex, sizeof lev_ex);
            before = snap(ex, NLEV); level_enter(lv); after = snap(ex, NLEV); if (before != after) bad++;
            if (lv < 3 || lv == 8 || lv == 0xb || lv == 0xc || lv == 0x15 || lv == 0x17 || lv == 0x1a || lv == 31) dump("enter-dat");
            else t_line("enter-dat level=%d crc state=%08lx pending=%u fog=%d palette=%d log=%08lx", lv, t_crc(0, g_level_header, 676) ^ t_crc(0, g_monsters, 22 * 4) ^ t_crc(0, g_fixtures, 22 * 4) ^ t_crc(0, g_floor_items, 22 * 4) ^ crc_cols(g_level_col_wall_objects, HW, 1) ^ crc_cols(g_level_col_doors, HW, 0), g_pending_story_event, g_view_fog_limit, g_palette_set, t_crc(0, lg, strlen(lg)));
        }
        /* the round trip: 3 from LEVELS.DAT, 5 from LEVELS.DAT (3 saved), 3 again from the work file (5 saved), 5 from its work file */
        reset_level_state(); for (j = 1; j < NF; j++) fs[j].exists = 0; memset(qf, 0, sizeof qf); g_world_active = 1; g_opt_step_movement = 0; music_group = 1; music_song = 1; nots = 100;
        { static const int seq[6] = { 3, 5, 3, 5, 6, 3 };
          for (i = 0; i < 6; i++) { lg[0] = 0; level_enter(seq[i]); dump("trip"); } }
        /* level 6 -> 0xa: the item pieces */
        for (v = 0; v < 2; v++) {
            reset_level_state(); for (j = 1; j < NF; j++) fs[j].exists = 0; memset(qf, 0, sizeof qf); have_pieces = v; g_level = 6; lg[0] = 0; g_pending_story_event = 0;
            level_enter(0xa); t_line("enter 6 -> 0xa pieces=%d flags c2=%d d1=%d pending=%x log:%s", v, qf[0xc2], qf[0xd1], g_pending_story_event, lg);
            reset_level_state(); for (j = 1; j < NF; j++) fs[j].exists = 0; have_pieces = v; g_level = 6; lg[0] = 0; g_pending_story_event = 0;
            level_enter(0xc); t_line("enter 6 -> 0xc pieces=%d pending=%x", v, g_pending_story_event);
        }
        /* not tested: a missing LEVELS.DAT (sys_fatal does not return in the game; the fake does, and the function goes on with an uninitialised offset) */
        (void)crc;
    }
    t_check("property failures", bad, 0);
    return t_done();
}
