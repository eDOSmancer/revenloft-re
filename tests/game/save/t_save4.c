/* Class 3 unit test (call-log fakes, a RAM file), CODE.2 (docs/REFACTOR.md 5.5, 6.4 step 3.5): SAVE.DAT files with every
   optional block present and absent and with missile records, through the save code of module m13a78 (harness of
   t_save1.c: the callees are the fakes of tests/game/ui/t_fk13a78.c, the file is one RAM file).
   save_write  missile counts 0, 1, 150 (the whole table): the writes (length, CRC), the file's size and CRC
   save_read   one file (3 missiles) cut at every block boundary of the tail (open container, each NPC template, the item
               charges), inside them, inside the mandatory blocks (quest flags, party, missiles, light boost) and empty:
               every object the reader writes, the path buffer it reads the charges through and the data stubs (the byte
               after the 14-byte charge table), over a state that differs from the file's in every object; for a cut
               inside the mandatory blocks only the objects read directly (the rest depends on uninitialised locals)
   round trip  the full file read and written again: the same bytes behind the slot name */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "records.h"
#include "codes.h"
#include "t.h"
/* covers: save_write save_read */
extern struct party_member g_party[4]; extern struct container_type g_container_types[62];
extern int save_write(int slot), save_read(void);
extern int g_level, g_party_x, g_party_y, g_party_facing, g_time_of_day, g_game_clock, g_missile_count, g_ambient_level, g_light_boost, g_spellpanel_member[2], g_pending_story_event;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, g_held_item; extern unsigned char g_held_item_flag, g_item_charges[14], g_open_container[16], g_spellpanel_open, g_spellpanel_open_1,
           g_opt_step_movement, g_quest_flags[0x20], g_missiles[150 * 0x16], g_npc_member_templates[5840], g_dir_work[5], g_see_illusions_count[8];
extern char g_save_slot_names[551], g_save_path[160];
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_pf_file_open_read)(int, int, int, int, int, int), (*fk_fn_pf_file_open_rw)(int, int, int, int, int, int), (*fk_fn_pf_file_create)(int, int, int, int, int, int),
           (*fk_fn_pf_file_write)(int, int, int, int, int, int), (*fk_fn_pf_file_read)(int, int, int, int, int, int), (*fk_fn_pf_file_seek)(int, int, int, int, int, int),
           (*fk_fn_pf_ticks)(int, int, int, int, int, int), (*fk_fn_mem_alloc)(int, int, int, int, int, int);

/* the RAM file */
static unsigned char file[0x8000]; static long fsize, rpos; static int nwrites;
static int h_open(int s, int b, int c, int d, int e, int f) { rpos = 0; return 5; }
static int h_create(int s, int b, int c, int d, int e, int f) { fsize = 0; return 6; }
static int h_write(int p, int n, int fd, int d, int e, int f)
{
    nwrites++; if (n > 0 && fsize + n <= (long)sizeof file) memcpy(file + fsize, (void *)p, (unsigned)n);
    fsize += n > 0 ? n : 0; return n;
}
static int h_read(int p, int n, int fd, int d, int e, int f)
{
    long left = fsize - rpos; int r = n < left ? n : (int)left; if (r < 0) r = 0;
    if (r > 0) memcpy((void *)p, file + rpos, (unsigned)r); rpos += r; return r;
}
static int h_seek(int off, int whence, int fd, int d, int e, int f) { rpos = off; return off; }
static int h_ticks(int a, int b, int c, int d, int e, int f) { return 0x12345; }
static unsigned char pool[0x248 + 16];
static int h_alloc(int n, int b, int c, int d, int e, int f) { return (int)pool; }

static short slots_a[300];
/* the state: v selects one of two patterns that differ in every saved object */
static void world(int v, int missiles)
{
    int k, i; memset(g_party, 0, sizeof g_party);
    for (k = 0; k < 4; k++) { g_party[k].cls[0] = (signed char)(1 + (k + v) % 4); g_party[k].cls[1] = (signed char)(k == 1 ? 4 : -1); g_party[k].cls[2] = -1; g_party[k].hp = (short)(10 + k + v); g_party[k].name[0] = (char)('A' + k + v); g_party[k].effect_timer[3] = 77 * k + v; }
    for (i = 0; i < 0x20; i++) g_quest_flags[i] = (unsigned char)(i * 7 + v * 3);
    g_level = 5 + v; g_party_x = 0x30000 + v; g_party_y = 0x40000 + v; g_party_facing = 90 + v; g_detect_undead_count = (short)(3 + v); g_detect_enemies_count = (short)(4 + v); g_detect_magic_count = (short)(5 + v); memset(g_see_illusions_count, 6 + v, 8);
    g_time_of_day = 0x1234 + v; g_game_clock = 777 + v; g_held_item = (short)(12 + v); g_held_item_flag = (unsigned char)(1 + v); g_missile_count = missiles;
    for (i = 0; i < 150 * 0x16; i++) g_missiles[i] = (unsigned char)(i * 3 + v);
    g_spellpanel_member[0] = 1 + v; g_spellpanel_member[1] = 2 + v; g_ambient_level = 9 + v; g_light_boost = 4 + v; for (i = 0; i < 14; i++) g_item_charges[i] = (unsigned char)(i + 16 * v);
    for (i = 0; i < 5840; i++) g_npc_member_templates[i] = (unsigned char)(i * 5 + v); for (i = 0; i < 16; i++) g_open_container[i] = (unsigned char)(i + 1 + v);
    for (i = 0; i < 300; i++) slots_a[i] = (short)(i * 11 + v);
    for (i = 0; i < 62; i++) { g_container_types[i].capacity = (unsigned char)(i % 4); g_container_types[i].slots = slots_a + i * 4; g_container_types[i].id_mask = (unsigned char)(i * 3 + v); }
    strcpy((char *)g_dir_work, "WORK"); for (k = 0; k < 11; k++) sprintf(g_save_slot_names + k * 0x32, "NAME%d", k);
    memset(g_save_path, 'p' + v, sizeof g_save_path);
    g_opt_step_movement = 0;
}
static unsigned long stubs(void)    /* the data stubs without the container table (it holds pointers into this driver) */
{
    t_span ex[1]; ex[0].p = g_container_types; ex[0].n = sizeof g_container_types;
    return t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, 1);
}
static void state(const char *tag)
{
    t_line("%s level=%d pos=%x,%x tod=%x held=%d/%d clock=%d missiles=%d counts=%d,%d,%d,%02x panels=%d,%d light=%d,%d", tag, g_level, g_party_x, g_party_y, g_time_of_day, g_held_item, g_held_item_flag, g_game_clock, g_missile_count,
           g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, g_see_illusions_count[0], g_spellpanel_member[0], g_spellpanel_member[1], g_ambient_level, g_light_boost);
    t_line("  crc flags=%08lx party=%08lx missiles=%08lx slots=%08lx charges=%08lx templates=%08lx open=%08lx path=%08lx stubs=%08lx", t_crc(0, g_quest_flags, 0x20), t_crc(0, g_party, sizeof g_party),
           t_crc(0, g_missiles, sizeof g_missiles), t_crc(0, slots_a, sizeof slots_a), t_crc(0, g_item_charges, 14), t_crc(0, g_npc_member_templates, 5840), t_crc(0, g_open_container, 16),
           t_crc(0, g_save_path, sizeof g_save_path), stubs());
}

int main(void)
{
    static const int counts[3] = { 0, 1, 150 };
    static unsigned char full[0x8000]; long nfull, tail, cut[16]; int k, ncut, r;
    fk_fn_pf_file_open_read = h_open; fk_fn_pf_file_open_rw = h_open; fk_fn_pf_file_create = h_create; fk_fn_pf_file_write = h_write;
    fk_fn_pf_file_read = h_read; fk_fn_pf_file_seek = h_seek; fk_fn_pf_ticks = h_ticks; fk_fn_mem_alloc = h_alloc;
    t_stub_counting = 1;

    /* ---- save_write: missile counts */
    for (k = 0; k < 3; k++) {
        world(0, counts[k]); fsize = 0; nwrites = 0; fk_reset(); r = save_write(k + 1);
        t_line("write.%d missiles=%d returned %d writes=%d size=%ld file crc=%08lx log crc=%08lx calls=%d", k, counts[k], r, nwrites, fsize, t_crc(0, file, (unsigned)fsize), fk_crc, fk_calls);
    }
    /* ---- save_read: the file with 3 missiles, cut */
    world(0, 3); fsize = 0; save_write(2); nfull = fsize; memcpy(full, file, (unsigned)nfull);
    tail = nfull - 16 - 10 * 0x248 - 15;              /* the end of the mandatory blocks (the light boost) */
    t_line("file size=%ld crc=%08lx mandatory=%ld", nfull, t_crc(0, full, (unsigned)nfull), tail);
    ncut = 0;
    cut[ncut++] = nfull; cut[ncut++] = nfull - 1; cut[ncut++] = nfull - 16; cut[ncut++] = nfull - 16 - 0x248; cut[ncut++] = nfull - 16 - 0x248 * 9 - 100;
    cut[ncut++] = tail + 15 + 0x248; cut[ncut++] = tail + 15; cut[ncut++] = tail + 7; cut[ncut++] = tail; cut[ncut++] = tail - 2;
    cut[ncut++] = 0x99b + 30; cut[ncut++] = 0x77 + 0x100; cut[ncut++] = 0x40; cut[ncut++] = 0;
    for (k = 0; k < ncut; k++) {
        world(1, 7); memcpy(file, full, (unsigned)nfull); fsize = cut[k]; memset(pool, 0xee, sizeof pool);
        fk_reset(); r = save_read();
        if (cut[k] >= tail) {
            t_line("read.%d size=%ld returned %d log crc=%08lx calls=%d pool crc=%08lx", k, cut[k], r, fk_crc, fk_calls, t_crc(0, pool, sizeof pool));
            state("  ");
        } else      /* cut inside the mandatory blocks: the original reads level, facing, ticks, held item, missile count,
                       clock, light into uninitialised locals and passes them on (the calls, g_missile_count): only the
                       objects it reads into directly are defined */
            t_line("read.%d size=%ld returned %d crc flags=%08lx party=%08lx missiles=%08lx slots=%08lx charges=%08lx templates=%08lx open=%08lx path=%08lx pos=%x,%x tod=%x", k, cut[k], r,
                   t_crc(0, g_quest_flags, 0x20), t_crc(0, g_party, sizeof g_party), t_crc(0, g_missiles, sizeof g_missiles), t_crc(0, slots_a, sizeof slots_a), t_crc(0, g_item_charges, 14),
                   t_crc(0, g_npc_member_templates, 5840), t_crc(0, g_open_container, 16), t_crc(0, g_save_path, sizeof g_save_path), g_party_x, g_party_y, g_time_of_day);
    }
    /* ---- round trip: written, read over another state and written again (the reader sets the caster bits of the
       classes, so the first file can differ there); once more: the second and third file are the same */
    for (k = 0; k < 3; k++) {
        static unsigned char second[0x8000]; long n2; int same12;
        world(k == 1, counts[k]); fsize = 0; save_write(3); nfull = fsize; memcpy(full, file, (unsigned)nfull);
        world(1 - (k == 1), 9); rpos = 0; save_read();
        fsize = 0; save_write(3); n2 = fsize; memcpy(second, file, (unsigned)n2);
        same12 = n2 == nfull && memcmp(second + 0x32, full + 0x32, (unsigned)nfull - 0x32) == 0;
        world(1 - (k == 1), 5); rpos = 0; save_read();
        fsize = 0; save_write(3);
        t_line("roundtrip.%d missiles=%d sizes %ld %ld %ld crc %08lx %08lx %08lx first = second %d", k, counts[k], nfull, n2, fsize, t_crc(0, full + 0x32, (unsigned)nfull - 0x32),
               t_crc(0, second + 0x32, (unsigned)n2 - 0x32), t_crc(0, file + 0x32, (unsigned)fsize - 0x32), same12);
        t_prop("round trip: the second and third file are the same behind the slot name", fsize == n2 && memcmp(file + 0x32, second + 0x32, (unsigned)n2 - 0x32) == 0);
    }
    t_stub_report();
    return t_done();
}
