/* Class 3 unit test (call-log fakes, a RAM file), CODE.2 (docs/REFACTOR.md 5.5, 6.4 step 3.5): SAVE.DAT files with every
   optional block present and absent and with missile records, through the save code of module m13a78 (harness of
   t_save1.c: the callees are the fakes of tests/game/ui/t_fk13a78.c, the file is one RAM file).
   save_write  missile counts 0, 1, 150 (the whole table): the writes (length, CRC), the file's size and CRC
   save_read   one file (3 missiles) cut at every block boundary of the tail (open container, each NPC template, the item
               charges), inside them, inside the mandatory blocks (quest flags, party, missiles, light boost) and empty:
               every object the reader writes, the path buffer it reads the charges through and the byte after the 14-byte
               charge table (the reader writes 15), over a state that differs from the file's in every object; for a cut
               inside the mandatory blocks only the objects read directly (the rest depends on uninitialised locals)
   round trip  the full file read and written again: the same bytes behind the slot name
   read.classes (lane 4.S12) the caster bits from class slots 1 and 2, a container type written without a slot list;
               read.step the same file with step movement on; read.noopen SAVE.DAT not opened */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "records.h"
#include "codes.h"
#include "t.h"
/* branch-review: save_read CODE2 (4.S12)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/svgame4.txt (read.N: the file of 3 missiles cut at size N, see the list in main)
 *   if#1    file == -1: taken read.noopen; not taken read.0
 *   if#2    g_opt_step_movement: taken read.step; not taken read.0
 *   cond#1  img->missile_count < 0 ? 0 : ...: unreached: true - the count comes from save_write's g_missile_count, never negative (a damaged file is outside the domain); false read.0
 *   cond#2  img->missile_count > SAVE_MISSILES_MAX ? SAVE_MISSILES_MAX : count: unreached: true - the game keeps at most 150 records; false read.0 roundtrip.2 (150)
 *   loop#1  for member < PARTY_SIZE: exit at the bound read.0; no early exit
 *   if#3    status & MEMBER_GONE (continue): taken roundtrip.1 (the file of a v=1 party: member 3 gone); not taken read.0
 *   if#4    cls[0] == CLASS_PALADIN: taken read.0 (member 0); not taken read.classes
 *   if#5    cls[0] == MAGE || cls[1] == MAGE || cls[2] == MAGE: cls[0] read.0 (member 3); cls[1] read.0 (member 1); cls[2] read.classes (member 0); none read.classes (member 3)
 *   if#6    cls[0] == CLERIC || cls[1] == CLERIC || cls[2] == CLERIC: cls[0] read.0 (member 2); cls[1] read.classes (member 1); cls[2] read.classes (member 2); none read.classes (member 3)
 *   loop#2  for t < CONTAINER_TYPE_COUNT: exit at the bound read.0; no early exit
 *   if#7    img->container_listed[t]: taken read.0; not taken read.classes (type 5 written without a slot list)
 *   loop#3  for i < g_container_types[t].capacity: exit at the bound read.0 (capacities 0..3); no early exit
 *   if#8    img->got_charges == SAVE_CHARGES_BYTES: taken read.0 read.6 (cut right behind the charges); not taken read.7 (cut in the charges) read.8 (none)
 *   loop#4  for t < SAVE_TEMPLATE_COUNT: exit at the bound read.0; no early exit
 *   if#9    img->got_template[t] == MEMBER_SIZE: taken read.0; not taken read.3 read.4 (cut in the templates)
 *   if#10   img->got_open == SAVE_OPEN_BYTES: taken read.0; not taken read.1 read.2 (cut in the open container)
 *   mutate-branches: 6 of 7 killed (CONFIG=modular: the phase 3 code, allow.txt 3.5; FUN_00017938 holds the start: the inline strcpy / strcat of the path and if#1); survivors: +0x5d jne (the copy loop of the inline strcat of "\\": the mutant runs on into the literal behind it, but the terminator it copied first stays the end the next strcat finds - equivalent)
 *   the body in the extent of save_update_fixture_flag (allow.txt 3.5): make mutate-branches F=save_update_fixture_flag T=svgame4 CONFIG=modular: 18 of 23 killed; survivors there: +0x24 je, +0x2c jne, +0x32 je, +0x38 je (save_update_fixture_flag's own test, reviewed in view: svgame4's fake level_find_cell_object returns 0), +0x1a6 jle (cond#2: copying 150 records instead of n copies the image's records behind the n read, which save_image_collect took from g_missiles itself - equivalent)
 *   cases added: read.classes read.step read.noopen (4.S12)
 *   4.V1: SAVE.DAT opened and closed by the codec (save_fmt_open / save_fmt_close, src/res/fmtfile.c: forwards to
 *           pf_file_open_read / pf_file_close without a branch); no branch added or removed: if#1 .. if#10, cond#1,
 *           cond#2 and loop#1 .. loop#4 are those above, taken and not taken by the same cases (reviewed after the
 *           change, on 2026-11-25: link/modular/transition-2a.txt)
 *   mutate-branches: 6 of 7 killed (CONFIG=modular, 4.V1's code); survivors: +0x5d jne (the copy loop of the inline
 *           strcat of "\\", as above - equivalent; lane 4.V1 saw the same jump as +0x5c on the reference, whose code
 *           differs there by a byte: the record and this line are those of the modular run); the extent of
 *           save_update_fixture_flag again (F=save_update_fixture_flag T=svgame4 CONFIG=modular): 18 of 23 killed,
 *           survivors +0x26 je, +0x2e jne, +0x34 je, +0x3a je, +0x1a8 jle - the sites +0x24, +0x2c, +0x32, +0x38,
 *           +0x1a6 above, the same instructions 2 bytes on, the same reasons
 *   4.A1: pnl->spellpanel_open[k], pnl->spellpanel_member[k]: members of g_panels (include/c2state.h; the original's
 *         g_spellpanel_open, _1, g_spellpanel_member, _1), no -oa memory nodes: other registers and addressing; the
 *         text is otherwise as the earlier lanes left it, the branches are those above (rule 2a)
 *   mutate-branches: 6 of 7 killed (CONFIG=modular); survivors: +0x5d jne (named above)
 *   4.X1: the four sheet modes are cleared as pnl->member_sheet_mode[0..3] (members of g_panels, include/c2state.h)
 *          instead of four globals of inventory_data.c: the same four stores of 0 at the same place, no branch
 *          changes - the branches are those above
 */
/* branch-review: save_image_collect CODE2 (4.A1)
 *   source: src/game/save/save.c at phase3 (made in phase 3, step 3.5: the copy of the game state into the image of SAVE.DAT; static,
 *   called by save_write and save_read); case ids of tests/expected/code2/svgame4.txt
 *   loop#1  for t < SAVE_CONTAINER_TYPES: exit at the bound write.0; no early exit
 *   loop#2  for i < g_container_types[t].capacity: no pass write.0 (the types of capacity 0); exit at the bound write.0 (capacities 1..3)
 *   cond#1  g_container_types[t].slots ? slots[i] : 0: true write.0 (every type has its list); false read.classes (type 5, capacity 1,
 *           written without a slot list: its slot is 0 in the file, container_listed 0)
 *   the copies of the scalars and tables are straight-line: write.0 .. write.2 give the file's CRC (v = 0 state: held item 12,
 *   flag 1), roundtrip.* the same bytes from the other state
 *   mutate-branches: 3 of 3 killed (CONFIG=modular)
 *   4.A1d: g_party_facing and g_missile_count are members of g_vars (gvr->party_facing, gvr->missile_count;
 *          include/c2state.h): the copies of the scalars are the same stores from other addresses, in other
 *          registers; the text is otherwise as pass 4.A1b left it (with the time of day of pass 4.A1c, gvr->time_of_day),
 *          the branches are those above (rule 2a)
 *   mutate-branches: 3 of 3 killed (CONFIG=modular, rule 2a: the code as lane 4.A1 left it, before the 4.A1d change)
 *   4.A1d, after the change: with the facing and the missile count as members the function's code is that of the phase
 *          3 build again (gate b4: equivalent) - its lines left the lists 4.A1.txt and 4.A1d.txt
 */
/* covers: save_write save_read save_update_fixture_flag save_image_collect */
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
static int h_open_fail(int s, int b, int c, int d, int e, int f) { return -1; }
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
    for (i = 0; i < 62; i++) { g_container_types[i].capacity = (unsigned char)(i % 4); P32_SET(g_container_types[i].slots, slots_a + i * 4); g_container_types[i].id_mask = (unsigned char)(i * 3 + v); }
    strcpy((char *)g_dir_work, "WORK"); for (k = 0; k < 11; k++) sprintf(g_save_slot_names + k * 0x32, "NAME%d", k);
    memset(g_save_path, 'p' + v, sizeof g_save_path);
    g_opt_step_movement = 0;
}
static void state(const char *tag)
{
    t_line("%s level=%d pos=%x,%x tod=%x held=%d/%d clock=%d missiles=%d counts=%d,%d,%d,%02x panels=%d,%d light=%d,%d", tag, g_level, g_party_x, g_party_y, g_time_of_day, g_held_item, g_held_item_flag, g_game_clock, g_missile_count,
           g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, g_see_illusions_count[0], g_spellpanel_member[0], g_spellpanel_member[1], g_ambient_level, g_light_boost);
    t_line("  crc flags=%08lx party=%08lx missiles=%08lx slots=%08lx charges=%08lx templates=%08lx open=%08lx path=%08lx after charges=%02x", t_crc(0, g_quest_flags, 0x20), t_crc(0, g_party, sizeof g_party),
           t_crc(0, g_missiles, sizeof g_missiles), t_crc(0, slots_a, sizeof slots_a), t_crc(0, g_item_charges, 14), t_crc(0, g_npc_member_templates, 5840), t_crc(0, g_open_container, 16),
           t_crc(0, g_save_path, sizeof g_save_path), ((unsigned char *)g_item_charges)[14]);
}

int main(void)
{
    static const int counts[3] = { 0, 1, 150 };
    static unsigned char full[0x8000]; long nfull, tail, cut[16]; int k, ncut, r;
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)   /* lane 4.A1d: the charge table and the constitution table behind it (span=) are a member of g_combat_tables in the product, with its
       content; a zero data stub in the reference's and the phase 3 build's run of this test - the same start here */
    { extern unsigned char g_item_charges[]; memset(g_item_charges, 0, 53); }
#endif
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
    /* ---- (lane 4.S12) the casters by class slots 1 and 2, a container type without a slot list when written */
    world(0, 3);
    { static const signed char cl[4][3] = { { 0, 5, 4 }, { 0, 3, -1 }, { 0, 5, 3 }, { 0, -1, -1 } }; int m;
      for (m = 0; m < 4; m++) { g_party[m].cls[0] = cl[m][0]; g_party[m].cls[1] = cl[m][1]; g_party[m].cls[2] = cl[m][2]; g_party[m].caster = 0; } }
    P32_SET(g_container_types[5].slots, 0); fsize = 0; save_write(2);
    world(1, 7); rpos = 0; fk_reset(); r = save_read();
    t_line("read.classes returned %d casters=%d,%d,%d,%d slots crc=%08lx type 5 slot=%d log crc=%08lx calls=%d", r, g_party[0].caster, g_party[1].caster, g_party[2].caster, g_party[3].caster,
           t_crc(0, slots_a, sizeof slots_a), slots_a[5 * 4], fk_crc, fk_calls);
    world(1, 7); g_opt_step_movement = 1; rpos = 0; fk_reset(); r = save_read();     /* the same file, step movement on: the party centred in its cell */
    t_line("read.step returned %d pos=%x,%x log crc=%08lx calls=%d", r, g_party_x, g_party_y, fk_crc, fk_calls); g_opt_step_movement = 0;
    fk_fn_pf_file_open_read = h_open_fail; world(1, 7); fk_reset(); r = save_read();   /* SAVE.DAT cannot be opened: 1, nothing read */
    t_line("read.noopen returned %d calls=%d level=%d panels=%d,%d", r, fk_calls, g_level, g_spellpanel_open, g_spellpanel_open_1); fk_fn_pf_file_open_read = h_open;
    t_stub_report();
    return t_done();
}
