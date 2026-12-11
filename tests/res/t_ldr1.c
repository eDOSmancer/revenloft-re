/* Class 3 unit test with an in-memory file system, CODE.2: the game data loader and the party initialisation of m26810
   (unmodified object).  The file wrappers (pf_file_open_read / read / seek / close) are driver-side fakes over
   synthetic files held in memory (NPCS.DAT, OBJECTS.DAT, INIT, CHARS: counts, record bytes and tables made from the
   seeded generator, with zero-count variants), pf_mem_alloc hands out blocks of a driver arena; all calls are logged.
   The sound resource-type setters and the party spell book initialisers are fakes that log their arguments.  The
   data the functions write (counts, table pointers, resource bases, the sky tables, g_party) are data stubs; pointers are
   printed as arena offsets.  Per call "nothing else changed" is a CRC of all data stubs without the objects the call may write.
   res_load_monster_types / res_load_item_types / res_load_fixture_types / res_load_missile_types / res_load_sky_sets /
   res_init_read_entry / res_load_game_data (the whole INIT sequence)
   party_clear_start_spells  the cleared bytes for each member (table g_newparty_mage_clear_spells)
   party_init_new            all 64 x 64 class combinations of members 0 and 1, the changed byte ranges for samples
   party_load_chars          read of CHARS and init */
/* branch-review: party_clear_start_spells CODE2 (4.S18)
 *   source: src/res/gamedata.c at phase3; case ids of tests/expected/code2/ldr1.txt
 *   loop#1  for (level_row < 5): exit at the bound clear_spells (members 0 .. 3: the cleared bytes of rows 0 .. 4); no early exit
 *   loop#2  for (j < 4): exit at the bound clear_spells (four table entries per row); no early exit
 *   if#1    table entry != -1: taken clear_spells (13 slots cleared per member); not taken clear_spells (the -1 entries of rows 1 .. 4: 7 of 20)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: party_init_new CODE2 (4.S18)
 *   source: src/res/gamedata.c at phase3; case ids of tests/expected/code2/ldr1.txt (init_new: samples with the changed ranges, then CRC lines over the 64 x 64 class combinations of members 0 and 1)
 *   loop#1  for (member < 4): exit at the bound init_new (every sample clears the tables of all four members); no early exit (continue only, if#1)
 *   if#1    status & 0x8000: taken init_new (members 2 and 3, status 8000 set by the function: no thac0 call for them in the log); not taken init_new (members 0 and 1: thac0(0), thac0(1))
 *   if#2    cls[0] == 1 (paladin): taken init_new (m0 classes 1,..: paladin(0,..) in the log); not taken init_new (m0 classes -1 / 3 / 4)
 *   if#3    cls[0] == 4 || cls[1] == 4 || cls[2] == 4 (mage): first init_new (m0 classes 4,..); second init_new (classes x,4,..); third init_new (classes x,y,4); none init_new (m0 classes -1,-1,-1 x 64)
 *   if#4    cls[0] == 3: taken init_new (m0 classes 3,..: cleric(0,..)); not taken init_new (classes 1,..)
 *   if#5    cls[1] == 3: taken init_new (classes x,3,..); not taken init_new (classes x,4,..)
 *   if#6    cls[2] == 3: taken init_new (classes x,y,3); not taken init_new (classes x,y,1)
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 *   4.X5: the two sizes of the cleared run-time parts of members 0 and 1 (hand_cooldown to the end of the record) as
 *          sizeof - offsetof, constants (were: differences of two record addresses); no branch is added or removed, the
 *          branches are those above; the cleared bytes are in the party CRC of every init_new line
 *   mutate-branches: 9 of 9 killed (CONFIG=modular, the code before 4.X5 = 4.S18's code)
 *   4.X5: today's code: mutate-branches: 9 of 9 killed (CONFIG=modular) - the constant size 0x13d in place of the two subtractions
 */
/* branch-review: res_load_game_data CODE2 (4.S18)
 *   source: src/res/gamedata.c at phase3; case ids of tests/expected/code2/ldr1.txt (game_data: three INIT variants, the log of every call and every base read)
 *   none:   straight-line code (the copy chains of phase 3 leave no branch; the called loaders' branches are their own)
 *   mutate-branches: 0 of 0 killed (no conditional jump: the run records none) (CONFIG=reference)
 *   4.G3: g_res_base_dialogue, g_res_base_hud, g_res_base_item_icons, g_res_base_portraits, g_res_base_textures,
 *         g_res_base_view_pics, g_snd_base_combat, g_snd_base_dialogue, g_snd_base_monster, g_snd_base_script,
 *         g_snd_base_ui and g_snd_base_world are members of g_world_data (gd->res_base_dialogue, gd->res_base_hud,
 *         gd->res_base_item_icons, gd->res_base_portraits, gd->res_base_textures, gd->res_base_view_pics,
 *         gd->snd_base_combat, gd->snd_base_dialogue, gd->snd_base_monster, gd->snd_base_script, gd->snd_base_ui,
 *         gd->snd_base_world; include/c2state.h): no -oa memory nodes, other registers and addressing; the text is
 *         otherwise as lane 4.S18 left it, the branches are those above (rule 2a)
 *   mutate-branches: 0 of 0 killed (CONFIG=modular)
 *   4.A1: no text of the function changes: the declarations of g_spellpanel_open / g_spellpanel_open_1 leave
 *         include/c2world.h ahead of it (members of g_panels; kept there for the test drivers only), and its code
 *         follows the declarations ahead of it, as lanes 4.S18 and 4.G3 found (another register); the branches are
 *         those above (rule 2a)
 *   mutate-branches: 0 of 0 killed (CONFIG=modular)
 *   4.A1c: the text is not changed: the declarations ahead of the function are (include/c2world.h loses the externs of
 *           the tables that became members of g_switch_tables, include/c2state.h gains the table objects), and WCC386
 *           places one store of the function two instructions earlier (the function's code follows the headers ahead
 *           of it: lane 4.S18's entry); straight-line code as above (rule 2a)
 *   mutate-branches: 0 of 0 killed (CONFIG=modular, rule 2a: the code as lane 4.G3 left it, before the 4.A1c change)
 *   merge of the passes 4.A1b and 4.A1c: with the declarations of both passes ahead of it the function's code is that of
 *           pass 4.A1b's build (compared through the state maps: no difference; pass 4.A1c's moved store is back at
 *           its place), so the line of 4.A1.txt stands for it and the line of 4.A1c.txt left with the merge (two
 *           entries on parallel lines of history cannot both stand, rule 2a point 3); straight-line code as above
 *   mutate-branches: 0 of 0 killed (CONFIG=modular: the merged code)
 *   4.A1d: no text of the function changes: the declarations ahead of it do (the rule tables of combat and advancement
 *          become members of g_combat_tables: include/c2state.h and records.h gain their types, the game headers keep
 *          the old names for the test drivers only), and the function's code follows the declarations ahead of it, as
 *          the lanes before found; straight-line code as above (rule 2a)
 *   mutate-branches: 0 of 0 killed (CONFIG=modular, rule 2a: the code as lane 4.A1 left it, before the 4.A1d change)
 */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* branch-review: party_load_chars CODE2 (4.V1)
 *   source: src/game/party/newparty.c at phase3; case ids of tests/expected/code2/ldr1.txt
 *   none:   straight-line code (load_chars: open, read of the four records, close, party_init_new)
 *   mutate-branches: 0 of 0 killed (CONFIG=reference)
 */
/* covers: res_load_monster_types res_load_fixture_types res_load_item_types res_load_missile_types res_load_sky_sets res_init_read_entry party_clear_start_spells party_init_new party_load_chars res_load_game_data */
extern void res_load_monster_types(void), res_load_item_types(void), res_load_fixture_types(int), res_load_missile_types(int), res_load_sky_sets(int),
            party_clear_start_spells(int), party_init_new(void), party_load_chars(void), res_load_game_data(void);
extern int res_init_read_entry(int, int);
extern unsigned char g_party[4 * 0x248];
extern int g_monster_type_count, g_item_type_count, g_fixture_type_count, g_missile_type_count;
extern P32T(char) g_monster_types; extern P32T(char) g_item_types; extern P32T(char) g_fixture_types; extern P32T(char) g_missile_types;
extern short g_sky_tile_base[10]; extern P32SP(SKY) g_sky_sets;
extern int g_res_base_hud, g_res_base_item_icons, g_res_base_portraits, g_res_base_textures, g_snd_base_ui, g_snd_base_monster, g_snd_base_world,
           g_snd_base_combat, g_snd_base_script, g_res_base_view_pics, g_res_base_dialogue, g_snd_base_dialogue, g_dialogue_script_base;
extern short g_view_sprite_base[4];
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];

/* in-memory files and the log --------------------------------------------------------------------------------- */
static char lg[3000];
static void LOGF(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt); if (strlen(lg) < 2500) vsprintf(lg + strlen(lg), fmt, ap); va_end(ap);
}
static unsigned char fdata[4][12000]; static unsigned flen[4], fpos[8]; static const char *const fname[4] = { "NPCS.DAT", "OBJECTS.DAT", "INIT", "CHARS" };
static int hfile[8], nopen, nopen_fail;
static unsigned char arena[20000]; static unsigned apos;
int pf_file_open_read(const char *name)
{
    int k, h;
    for (k = 0; k < 4; k++) if (!strcmp(name, fname[k])) break;
    if (k == 4 || nopen >= 8) { LOGF(" open(%s)=-1", name); nopen_fail++; return -1; }
    h = 5 + nopen; hfile[nopen] = k; fpos[nopen] = 0; nopen++;
    LOGF(" open(%s)=%d", name, h); return h;
}
int pf_file_read(void *buf, unsigned n, int h)
{
    int i = (h & 0xff) - 5; unsigned got;
    if (i < 0 || i >= nopen) { LOGF(" read(%u,%x) BAD HANDLE", n, h); return 0; }
    got = flen[hfile[i]] - fpos[i]; if (got > n) got = n;
    memcpy(buf, fdata[hfile[i]] + fpos[i], got); fpos[i] += got;
    LOGF(" read(%u,%x)", n, h); if (got != n) LOGF("=%u", got);
    return (int)got;
}
long pf_file_seek(long off, int whence, int h)
{
    int i = (h & 0xff) - 5;
    LOGF(" seek(%ld,%d,%x)", off, whence, h);
    if (i >= 0 && i < nopen) fpos[i] = (unsigned)off;
    return off;
}
void pf_file_close(int h) { LOGF(" close(%d)", h); }
void *pf_mem_alloc(int n)
{
    unsigned char *p = arena + apos; LOGF(" alloc(%d)", n); apos = (apos + (unsigned)n + 3) & ~3u;
    if (apos > sizeof arena) { LOGF(" ARENA FULL"); apos = 0; p = arena; }
    return p;
}
void snd_sfx_set_res_type(int a) { LOGF(" sfx_type(%d)", a); }
void snd_music_set_res_type(int a) { LOGF(" music_type(%d)", a); }
void snd_music_set_alt_offset(int a) { LOGF(" music_alt(%d)", a); }
#ifdef TEST_MODULAR
#include "res_host.h"                      /* step 3.13: the sound type setters registered with res (as sys_register_hooks does) */
#endif
int advance_thac0(int k) { LOGF(" thac0(%d)", k); return 0x30 + k; }
void spellbook_init_paladin(int k, int lv) { LOGF(" paladin(%d,%d)", k, lv); }
void spellbook_init_cleric(int k, int lv) { LOGF(" cleric(%d,%d)", k, lv); }

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{
    return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n);
}
#define SP(o) { (const void *)&(o), sizeof(o) }
static t_span all_loader[] = {
    SP(g_monster_type_count), SP(g_item_type_count), SP(g_fixture_type_count), SP(g_missile_type_count), SP(g_monster_types), SP(g_item_types), SP(g_fixture_types), SP(g_missile_types),
    SP(g_sky_tile_base), SP(g_sky_sets), SP(g_res_base_hud), SP(g_res_base_item_icons), SP(g_res_base_portraits), SP(g_res_base_textures), SP(g_snd_base_ui), SP(g_snd_base_monster),
    SP(g_snd_base_world), SP(g_snd_base_combat), SP(g_snd_base_script), SP(g_res_base_view_pics), SP(g_res_base_dialogue), SP(g_snd_base_dialogue), SP(g_dialogue_script_base), SP(g_view_sprite_base) };
#define NALL (sizeof all_loader / sizeof all_loader[0])
static int off_(const void *p) { return p ? (int)((const unsigned char *)p - arena) : -1; }

/* synthetic files */
static void put16(int f, unsigned at, unsigned v) { fdata[f][at] = (unsigned char)v; fdata[f][at + 1] = (unsigned char)(v >> 8); }
static void put32(int f, unsigned at, unsigned long v) { put16(f, at, (unsigned)v); put16(f, at + 2, (unsigned)(v >> 16)); }
static void fill(int f, unsigned at, unsigned n, unsigned long seed) { unsigned i; t_seed(seed); for (i = 0; i < n; i++) fdata[f][at + i] = (unsigned char)t_rand(); }
static void reset(void) { nopen = 0; nopen_fail = 0; apos = 0; memset(arena, 0xaa, sizeof arena); lg[0] = 0; }
static void make_init(int v)
{
    unsigned at = 36, k, n, c, nsets = (unsigned)(v == 1 ? 0 : v == 2 ? 3 : 2);
    memset(fdata[2], 0x77, sizeof fdata[2]);
    for (k = 0; k < 18; k++) put16(2, k * 2, k == 8 ? 0x8123 : 0x100 + k * 0x11 + (unsigned)v);          /* entry 8: high bit set: no sign extension in the caller */
    n = v == 1 ? 0 : 3 + (unsigned)v; put16(2, at, n); at += 2; fill(2, at, n * 7, 50 + v); at += n * 7;                                  /* fixture types */
    n = v == 1 ? 0 : 5 - (unsigned)v; put16(2, at, n); at += 2; fill(2, at, n * 7, 60 + v); at += n * 7;                                  /* missile types */
    put16(2, at, nsets); at += 2;
    for (k = 0; k < nsets; k++) { c = (v == 2 && k == 1) ? 0 : 2 + k; put16(2, at, 0x300 + k); put16(2, at + 2, c); at += 4; fill(2, at, c * 8, 70 + k + 10 * (unsigned)v); at += c * 8; }
    flen[2] = at;
}
static void make_counted(int f, unsigned recsz, unsigned count, unsigned long seed)
{
    put32(f, 0, count); fill(f, 4, count * recsz, seed); flen[f] = 4 + count * recsz;
}
/* the CRC of the arena with the pointers into it (the sky set table holds them) as offsets: the arena's address moves
   with the size of the test program's code */
static unsigned long arena_crc(void)
{
    static unsigned char copy[sizeof arena]; unsigned k; unsigned long v;
    memcpy(copy, arena, apos);
    for (k = 0; k + 4 <= apos; k += 4) { v = *(unsigned long *)(copy + k); if (v >= (unsigned long)arena && v < (unsigned long)(arena + sizeof arena)) *(unsigned long *)(copy + k) = v - (unsigned long)arena; }
    return t_crc(0, copy, apos);
}
static void report(const char *tag)
{
    int i;
    t_line("%s counts mon=%d item=%d fix=%d mis=%d ptr mon=%d item=%d fix=%d mis=%d sky=%d arena_used=%u crc=%08lx", tag, g_monster_type_count, g_item_type_count, g_fixture_type_count, g_missile_type_count,
           off_(P32_GET(g_monster_types)), off_(P32_GET(g_item_types)), off_(P32_GET(g_fixture_types)), off_(P32_GET(g_missile_types)), off_(P32_GET(g_sky_sets)), apos, arena_crc());
    t_line("%s  log:%s", tag, lg);
    for (i = 0; i < 10; i++) if (g_sky_tile_base[i]) { t_line("%s  sky_base[%d]=%04x set=%d", tag, i, P32_GET(g_sky_sets) ? (unsigned short)g_sky_tile_base[i] : 0, P32_GET(g_sky_sets) ? off_(P32_GET(P32_GET(g_sky_sets)[i])) : -1); }
}
static void clear_loader(void)
{
    g_monster_type_count = g_item_type_count = g_fixture_type_count = g_missile_type_count = 0; P32_SET(g_monster_types, P32_SET(g_item_types, P32_SET(g_fixture_types, P32_SET(g_missile_types, 0)))); P32_SET(g_sky_sets, 0);
    memset(g_sky_tile_base, 0, sizeof g_sky_tile_base);
}

int main(void)
{
    int bad = 0, i, j, k, v, r; unsigned long before, after, crc; t_span ex[NALL + 2];
#ifdef TEST_MODULAR
    { struct res_host_ops h; memset(&h, 0, sizeof h); h.sfx_set_res_type = snd_sfx_set_res_type; h.music_set_res_type = snd_music_set_res_type;
      h.music_set_alt_offset = snd_music_set_alt_offset; res_set_host_ops(&h); }
#endif
    t_check("m26810.data", t_region("m26810.data", &dlo, &dhi), 1);
    blo = bhi = dlo;     /* the module has no bss of its own */
    memcpy(ex, all_loader, sizeof all_loader);

    /* the small loaders, one at a time, with counts 0 / 1 / 5 / 40 ---------------------------------------------- */
    for (v = 0; v < 4; v++) {
        static const unsigned cnt[4] = { 0, 1, 5, 40 };
        int h;
        make_counted(0, 0x45, cnt[v], 100 + v); make_counted(1, 0x41, cnt[v], 200 + v);
        clear_loader(); reset(); before = snap(ex, NALL); res_load_monster_types(); after = snap(ex, NALL); if (before != after) bad++;
        report("monsters"); if (cnt[v]) t_check("monster record bytes", memcmp(P32_GET(g_monster_types), fdata[0] + 4, cnt[v] * 0x45), 0);
        clear_loader(); reset(); before = snap(ex, NALL); res_load_item_types(); after = snap(ex, NALL); if (before != after) bad++;
        report("items");
        /* counted tables of 7-byte records through an open handle (the count is the first u16 of the file at the handle position) */
        fdata[2][0] = (unsigned char)cnt[v]; fdata[2][1] = 0; fill(2, 2, 300, 300 + v); flen[2] = 2 + cnt[v] * 7;
        clear_loader(); reset(); nopen = 1; hfile[0] = 2; fpos[0] = 0; h = 5;
        before = snap(ex, NALL); res_load_fixture_types(h); after = snap(ex, NALL); if (before != after) bad++;
        report("fixtures");
        clear_loader(); reset(); nopen = 1; hfile[0] = 2; fpos[0] = 0;
        before = snap(ex, NALL); res_load_missile_types(h); after = snap(ex, NALL); if (before != after) bad++;
        report("missiles");
        if (cnt[v]) { t_check("missile record bytes", memcmp(P32_GET(g_missile_types), fdata[2] + 2, cnt[v] * 7), 0); }
    }
    /* a file with fewer bytes than the count says: the reads are short and the result is as found */
    make_counted(0, 0x45, 6, 9); flen[0] = 4 + 2 * 0x45; clear_loader(); reset(); res_load_monster_types(); report("monsters short file");

    /* res_load_sky_sets: n = 0, 1, 3, 10 sets, one with an empty list ------------------------------------------- */
    for (v = 0; v < 4; v++) {
        static const unsigned nn[4] = { 0, 1, 3, 10 }; unsigned at = 2, c;
        put16(2, 0, nn[v]);
        for (k = 0; k < (int)nn[v]; k++) { c = (unsigned)(k == 1 ? 0 : 1 + k % 3); put16(2, at, 0x400 + (unsigned)k); put16(2, at + 2, c); at += 4; fill(2, at, c * 8, 400 + (unsigned)k); at += c * 8; }
        flen[2] = at; clear_loader(); reset(); nopen = 1; hfile[0] = 2; fpos[0] = 0;
        before = snap(ex, NALL); res_load_sky_sets(5); after = snap(ex, NALL); if (before != after) bad++;
        report("sky");
    }

    /* res_init_read_entry: the entry k of the file; the handle's high bytes survive (the 2-byte read replaces the low word of f) -- */
    make_init(0);
    for (k = 0; k < 18; k += 5) {
        reset(); nopen = 1; hfile[0] = 2; fpos[0] = 0; r = res_init_read_entry(k, 5);
        t_line("read_entry k=%d -> %x log:%s", k, r, lg);
    }
    reset(); nopen = 1; hfile[0] = 2; fpos[0] = 0; r = res_init_read_entry(8, 5); t_line("read_entry k=8 -> %x (high bit of the entry)", r);
    reset(); nopen = 1; hfile[0] = 2; fpos[0] = 0; r = res_init_read_entry(3, 5 + 0x70000); t_line("read_entry high handle bytes: -> %x log:%s", r, lg);

    /* res_load_game_data: three INIT variants, with and without NPCS.DAT / OBJECTS.DAT counts --------------------- */
    for (v = 0; v < 3; v++) {
        make_init(v); make_counted(0, 0x45, (unsigned)(v == 1 ? 0 : 3 + v), 700 + v); make_counted(1, 0x41, (unsigned)(v == 1 ? 0 : 4 + v), 800 + v);
        clear_loader(); reset();
        g_res_base_hud = g_res_base_item_icons = g_res_base_portraits = g_res_base_textures = g_snd_base_ui = g_snd_base_monster = g_snd_base_world = g_snd_base_combat = g_snd_base_script = -7;
        g_res_base_view_pics = g_res_base_dialogue = g_snd_base_dialogue = g_dialogue_script_base = -7; memset(g_view_sprite_base, 0xff, sizeof g_view_sprite_base);
        before = snap(ex, NALL); res_load_game_data(); after = snap(ex, NALL); if (before != after) bad++;
        report("game_data");
        t_line("game_data v=%d bases hud=%x icons=%x port=%x sprites=%x,%x,%x,%x tex=%x ui=%x mon=%x world=%x combat=%x script=%x views=%x dlg=%x sdlg=%x dscript=%x", v, g_res_base_hud, g_res_base_item_icons,
               g_res_base_portraits, g_view_sprite_base[0] & 0xffff, g_view_sprite_base[1] & 0xffff, g_view_sprite_base[2] & 0xffff, g_view_sprite_base[3] & 0xffff, g_res_base_textures, g_snd_base_ui,
               g_snd_base_monster, g_snd_base_world, g_snd_base_combat, g_snd_base_script, g_res_base_view_pics, g_res_base_dialogue, g_snd_base_dialogue, g_dialogue_script_base);
    }

    /* party_clear_start_spells: the bytes cleared in member i of a 0xee-filled party ----------------------------------- */
    for (i = 0; i < 4; i++) {
        char w[400]; int n = 0; w[0] = 0;
        memset(g_party, 0xee, sizeof g_party); party_clear_start_spells(i);
        for (j = 0; j < (int)sizeof g_party; j++) if (g_party[j] != 0xee) { n++; sprintf(w + strlen(w), " %x=%02x", j - i * 0x248, g_party[j]); }
        t_line("clear_spells member %d: %d bytes changed:%s", i, n, w);
    }
    memset(g_party, 0x5c, sizeof g_party); party_clear_start_spells(2);
    { int n = 0, nz = 0; for (j = 0; j < (int)sizeof g_party; j++) if (g_party[j] != 0x5c) { n++; if (g_party[j] != 0) nz++; } t_line("clear_spells over 0x5c: %d bytes, non-zero among them: %d", n, nz); }

    /* party_init_new: changed ranges for samples, then every class combination of members 0 and 1 ----------------------- */
    {
        static const signed char cl[4] = { -1, 1, 3, 4 };
        unsigned char before_[sizeof g_party];
        for (v = 0; v < 6; v++) {
            char w[1200]; int a = -1, rs; w[0] = 0;
            t_seed(5000 + v); for (j = 0; j < (int)sizeof g_party; j++) g_party[j] = (unsigned char)t_rand();
            for (k = 0; k < 4; k++) { g_party[k * 0x248 + 0x15] = (unsigned char)cl[(v + k) & 3]; g_party[k * 0x248 + 0x16] = (unsigned char)cl[(v * 3 + k) & 3]; g_party[k * 0x248 + 0x17] = (unsigned char)cl[(v + 2 * k + 1) & 3]; }
            g_party[2 * 0x248 + 0x11] = 0; g_party[3 * 0x248 + 0x11] = 0;
            memcpy(before_, g_party, sizeof g_party); lg[0] = 0; party_init_new();
            for (j = 0; j <= (int)sizeof g_party; j++) {
                int ch = j < (int)sizeof g_party && g_party[j] != before_[j];
                if (ch && a < 0) a = j;
                if (!ch && a >= 0) { rs = j - 1; sprintf(w + strlen(w), " %d:%x", a / 0x248, a % 0x248); if (rs != a) sprintf(w + strlen(w), "-%x", rs % 0x248); a = -1; }
            }
            t_line("init_new sample %d classes m0=%d,%d,%d m1=%d,%d,%d status=%04x %04x %04x %04x log:%s", v, (signed char)before_[0x15], (signed char)before_[0x16], (signed char)before_[0x17],
                   (signed char)before_[0x248 + 0x15], (signed char)before_[0x248 + 0x16], (signed char)before_[0x248 + 0x17], *(unsigned short *)(g_party + 0x10), *(unsigned short *)(g_party + 0x248 + 0x10),
                   *(unsigned short *)(g_party + 0x490 + 0x10), *(unsigned short *)(g_party + 0x6d8 + 0x10), lg);
            t_line("init_new sample %d changed (member:offset):%s", v, w);
        }
        for (i = 0; i < 64; i++) {
            crc = 0;
            for (j = 0; j < 64; j++) {
                t_seed(9000 + (unsigned)(i * 64 + j)); for (k = 0; k < (int)sizeof g_party; k++) g_party[k] = (unsigned char)t_rand();
                g_party[0x15] = (unsigned char)cl[i & 3]; g_party[0x16] = (unsigned char)cl[(i >> 2) & 3]; g_party[0x17] = (unsigned char)cl[i >> 4];
                g_party[0x248 + 0x15] = (unsigned char)cl[j & 3]; g_party[0x248 + 0x16] = (unsigned char)cl[(j >> 2) & 3]; g_party[0x248 + 0x17] = (unsigned char)cl[j >> 4];
                for (k = 2; k < 4; k++) { g_party[k * 0x248 + 0x15] = 3; g_party[k * 0x248 + 0x16] = 4; g_party[k * 0x248 + 0x17] = 1; }
                g_party[2 * 0x248 + 0x11] = 0x80; g_party[3 * 0x248 + 0x11] = 0x00; lg[0] = 0; party_init_new();
                crc = t_crc(crc, g_party, sizeof g_party); crc = t_crc(crc, lg, strlen(lg));
            }
            t_line("init_new m0 classes %d,%d,%d x 64 m1 combos crc=%08lx", cl[i & 3], cl[(i >> 2) & 3], cl[i >> 4], crc);
        }
        /* member 2 and 3 with flag 0x8000 already: the pass skips them but still clears their tables; member 3 without the flag too */
        t_seed(77); for (k = 0; k < (int)sizeof g_party; k++) g_party[k] = (unsigned char)t_rand(); lg[0] = 0; party_init_new();
        t_line("init_new random party crc=%08lx log:%s", t_crc(0, g_party, sizeof g_party), lg);
    }

    /* party_load_chars ------------------------------------------------------------------------------------------------ */
    fill(3, 0, 0x920, 31); flen[3] = 0x920; reset(); memset(g_party, 0, sizeof g_party);
    party_load_chars();
    t_line("load_chars crc=%08lx status=%04x %04x %04x %04x log:%s", t_crc(0, g_party, sizeof g_party), *(unsigned short *)(g_party + 0x10), *(unsigned short *)(g_party + 0x258),
           *(unsigned short *)(g_party + 0x4a0), *(unsigned short *)(g_party + 0x6e8), lg);
    t_check("property failures", bad, 0);
    return t_done();
}
