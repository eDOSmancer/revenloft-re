/* Loading of the static game data tables and start-up of a new party: monster types (NPCS.DAT), item types
   (OBJECTS.DAT), the tables read from the INIT file (fixture, missile and sky types and the base resource numbers of
   every resource family), the initial state of a new party, and loading of CHARS.  Entry points: res_load_game_data,
   party_load_chars, party_init_new.
   STANDIN (res_load_game_data): the copy chains t0 = ...; t1 = t0; ... leave no code; they exist only to move the
   compiler's internal instruction numbering, which decides where the scheduler cuts the long block of inlined
   res_init_read_entry calls.  The result also depends on never-written fields of recycled compiler chunks, so it is
   reproduced only by the original compiler as run under DOSBox-X.  Keep the file-name strings as literals and the
   chain lengths (2 and 14) as they are. */
/* Loads NPCS.DAT: a 32-bit count, then count monster type records of 0x45 bytes, into a new block (g_monster_types).
   NOTE (original behaviour): the file is closed only when the count is not zero. */
extern int pf_file_open_read(const char *); extern int pf_file_read(void *, unsigned, int); extern void pf_file_close(int); extern void *mem_alloc(int);
 extern int g_monster_type_count; extern void *g_monster_types;
void res_load_monster_types(void)
{
    int h = pf_file_open_read("NPCS.DAT");
    pf_file_read(&g_monster_type_count, 4, h);
    if (g_monster_type_count) {
        g_monster_types = mem_alloc(g_monster_type_count * 0x45);
        pf_file_read(g_monster_types, g_monster_type_count * 0x45, h);
        pf_file_close(h);
    }
}

/* Reads a table of fixture (door and wall object) types from the open file fd: a 16-bit count, then count 7-byte records
   (g_fixture_types).  res_load_missile_types does the same for the missile types. */
#include "world.h"
extern int pf_file_read(void *, unsigned, int); extern void *mem_alloc(int);
extern int g_fixture_type_count, g_missile_type_count; extern void *g_missile_types;
void res_load_fixture_types(int fd)
{
    pf_file_read(&g_fixture_type_count, 2, fd);
    if (g_fixture_type_count) {
        g_fixture_types = mem_alloc(g_fixture_type_count * 7);
        pf_file_read(g_fixture_types, g_fixture_type_count * 7, fd);
    }
}

/* Loads OBJECTS.DAT: a 32-bit count, then count item type records of 0x41 bytes (g_item_types).
   NOTE (original behaviour): the file is closed only when the count is not zero. */
#include "world.h"
extern int pf_file_open_read(char *); extern int pf_file_read(void *, unsigned, int); extern void *mem_alloc(int); extern void pf_file_close(int);
 extern int g_item_type_count;
void res_load_item_types(void)
{
    int h = pf_file_open_read("OBJECTS.DAT");
    pf_file_read(&g_item_type_count, 4, h);
    if (g_item_type_count) {
        g_item_types = (struct IT *)mem_alloc(g_item_type_count * 0x41);
        pf_file_read(g_item_types, g_item_type_count * 0x41, h);
        pf_file_close(h);
    }
}

/* Reads the missile type table from the open file fd: a 16-bit count, then count 7-byte records (g_missile_types). */
void res_load_missile_types(int fd)
{
    pf_file_read(&g_missile_type_count, 2, fd);
    if (g_missile_type_count) {
        g_missile_types = mem_alloc(g_missile_type_count * 7);
        pf_file_read(g_missile_types, g_missile_type_count * 7, fd);
    }
}

/* Reads the sky sets from the open file h: a 16-bit set count, then per set a tile base (16 bits, g_sky_tile_base), an object
   count and that many 8-byte sky object records (g_sky_sets[k], used by view_draw_sky). */
extern int pf_file_read(void *, unsigned, int); extern void *mem_alloc(int);
extern unsigned short g_sky_tile_base[]; extern void **g_sky_sets;
void res_load_sky_sets(int h)
{
    short n; int k, cnt;
    pf_file_read(&n, 2, h);
    if (n) {
        g_sky_sets = mem_alloc(n * 4);
        for (k = 0; k < n; k++) {
            g_sky_tile_base[k] = 0;
            cnt = 0;
            pf_file_read(&g_sky_tile_base[k], 2, h);
            pf_file_read(&cnt, 2, h);
            g_sky_sets[k] = mem_alloc(cnt * 8);
            pf_file_read(g_sky_sets[k], cnt * 8, h);
        }
    }
}

/* Returns the 16-bit entry number k of the table at the start of the open INIT file f (the base resource numbers).
   The handle parameter is reused to receive the value. */
extern void pf_file_seek(int, int, int);
int res_init_read_entry(int k, int f)
{
    int r;
    pf_file_seek(k * 2, 0, f);
    pf_file_read(&f, 2, f);
    r = f;
    return r;
}

/* Clears the starting spells of a new mage, member i: for each spell level row of g_newparty_mage_clear_spells the listed
   spell indices (4 per row, -1 = none) have both nibbles of their slot in the mage spell area cleared.
   (The two nibbles are cleared by two statements, not one chained assignment, to reproduce the register allocation.) */
#include "chars.h"
struct NB { unsigned char lo : 4, hi : 4; };

#define g_member0_mage_spells (*(unsigned char *)((char *)&g_party + 106)) /* STANDIN: view, g_party + 0x6a */
extern signed char g_newparty_mage_clear_spells[][4]; 
void party_clear_start_spells(int i)
{
    int r, j;
    for (r = 0; r < 5; r++)
        for (j = 0; j < 4; j++)
            if (g_newparty_mage_clear_spells[r][j] != -1) { ((struct NB *)&g_member0_mage_spells)[i * 0x248 + r * 10 + g_newparty_mage_clear_spells[r][j]].lo = 0; ((struct NB *)&g_member0_mage_spells)[i * 0x248 + r * 10 + g_newparty_mage_clear_spells[r][j]].hi = 0; }
}

/* Initialises a new party after the character file was read: members 2 and 3 marked gone (status 0x8000), members 0 and 1
   present.  For every member the run-time part of the record and some work values are cleared and the spell areas filled
   with 0xff; for a present member byte +0x1b is set to 10, the THAC0 byte comes from advance_thac0, the caster bits are set from
   the classes (paladin 4, mage 2, priest 1) with the starting spellbooks (spellbook_init_paladin / _cleric), and a mage
   gets item 0xa6 (the spellbook) in the first inventory slot and the starting spells cleared (party_clear_start_spells). */
void *memset(void *, int, unsigned);
extern int advance_thac0(int); extern void spellbook_init_paladin(int, int), party_clear_start_spells(int), spellbook_init_cleric(int, int);
#define g_member0_runtime ((char *)((char *)&g_party + 267)) /* STANDIN: view, g_party + 0x10b */
#define g_member1_runtime ((char *)((char *)&g_party + 851)) /* STANDIN: view, g_party + 0x353 */
#define g_member0_flags (g_party[0].status)
#define g_member1_flags (g_party[1].status)
#define g_member2_flags (g_party[2].status)
#define g_member3_flags (g_party[3].status)
#define g_member1_name (g_party[1].name)
#define g_member2_name (g_party[2].name)
 
#define M000718e0_iO ((char *)&g_party)
#define C8(k, o) (*(signed char *)(M000718e0_iO + (k) * 0x248 + (o)))
#define CB(k, o) (*(unsigned char *)(M000718e0_iO + (k) * 0x248 + (o)))
#define CS(k, o) (*(short *)(M000718e0_iO + (k) * 0x248 + (o)))
#define CI(k, o) (*(int *)(M000718e0_iO + (k) * 0x248 + (o)))
void party_init_new(void)
{
    int k;
    g_member0_flags = 0;
    g_member1_flags = 0;
    g_member2_flags = 0x8000;
    g_member3_flags = 0x8000;
    memset(g_member0_runtime, 0, g_member1_name - g_member0_runtime);
    memset(g_member1_runtime, 0, g_member2_name - g_member1_runtime);
    for (k = 0; k < 4; k++) {
        memset(M000718e0_iO + k * 0x248 + 0x6a, 0xff, 0x50);
        memset(M000718e0_iO + k * 0x248 + 0xba, 0xff, 0x50);
        CI(k, 0x113) = 0;
        CI(k, 0x117) = 0;
        CI(k, 0x19e) = 0;
        CI(k, 0x1a2) = 0;
        CI(k, 0x1a6) = 0;
        CI(k, 0x12b) = 0;
        if (*(unsigned short *)(M000718e0_iO + k * 0x248 + 0x10) & 0x8000) continue;
        CB(k, 0x1b) = 10;
        CB(k, 0x10a) = advance_thac0(k);
        CB(k, 0x131) = 0;
        if (C8(k, 0x15) == 1) {
            CB(k, 0x131) |= 4;
            spellbook_init_paladin(k, CS(k, 0x20));
        }
        if (C8(k, 0x15) == 4 || C8(k, 0x16) == 4 || C8(k, 0x17) == 4) {
            CS(k, 0x40) = 0xa6;
            CB(k, 0x131) |= 2;
            party_clear_start_spells(k);
        }
        if (C8(k, 0x15) == 3) {
            CB(k, 0x131) |= 1;
            spellbook_init_cleric(k, CS(k, 0x20));
        }
        if (C8(k, 0x16) == 3) {
            CB(k, 0x131) |= 1;
            spellbook_init_cleric(k, CS(k, 0x22));
        }
        if (C8(k, 0x17) == 3) {
            CB(k, 0x131) |= 1;
            spellbook_init_cleric(k, CS(k, 0x24));
        }
    }
}

/* Reads the character file CHARS (the four member records, 0x920 bytes) into the party and initialises it (party_init_new). */
extern int pf_file_open_read(const char *); extern int pf_file_read(void *, unsigned, int); extern void pf_file_close(int); extern void party_init_new(void);

void party_load_chars(void)
{
    int h = pf_file_open_read("CHARS");
    pf_file_read(M000718e0_iO, 0x920, h);
    pf_file_close(h);
    party_init_new();
}


extern int pf_file_open_read(const char *); extern void pf_file_close(int);
extern void res_load_monster_types(void), res_load_item_types(void), res_load_fixture_types(int), res_load_missile_types(int), res_load_sky_sets(int);
extern void snd_sfx_set_res_type(int), snd_music_set_res_type(int), snd_music_set_alt_offset(int);
extern int g_res_base_hud, g_res_base_item_icons, g_res_base_portraits, g_res_base_textures, g_snd_base_ui, g_snd_base_monster, g_snd_base_world;
extern int g_snd_base_combat, g_snd_base_script, g_res_base_view_pics, g_res_base_dialogue, g_snd_base_dialogue;
extern short g_view_sprite_base[], g_dialogue_script_base;

/* Loads the static game data: monster and item types, then opens INIT and reads the base resource numbers of every
   resource family (HUD, item icons, portraits, the four sprite image bases, textures, the sound groups, view pictures,
   dialogue pictures and sounds, the dialogue script base), the fixture, missile and sky tables; then tells the sound
   system the resource types of its groups (effects 6, music 5) and the alternate music offset (entry 8). */
void res_load_game_data(void)
{
    int f, m;
    res_load_monster_types();
    res_load_item_types();
    f = pf_file_open_read("INIT");
    { /* STANDIN: copy chain (2 block-local temps, propagated away; they advance the instruction-id counter that places the BlkTooBig block cuts) */
        int t0 = res_init_read_entry(0, f); /* STANDIN */
        int t1 = t0; /* STANDIN */
        g_res_base_hud = t1; /* STANDIN */
    }
    g_res_base_item_icons = res_init_read_entry(1, f);
    g_res_base_portraits = res_init_read_entry(2, f);
    g_view_sprite_base[0] = res_init_read_entry(3, f);
    g_view_sprite_base[1] = res_init_read_entry(4, f);
    g_view_sprite_base[2] = res_init_read_entry(5, f);
    g_view_sprite_base[3] = res_init_read_entry(6, f);
    g_res_base_textures = res_init_read_entry(7, f);
    m = res_init_read_entry(8, f);
    g_snd_base_ui = res_init_read_entry(9, f);
    g_snd_base_monster = res_init_read_entry(10, f);
    g_snd_base_world = res_init_read_entry(11, f);
    g_snd_base_combat = res_init_read_entry(12, f);
    { /* STANDIN: copy chain (14 block-local temps, propagated away; they advance the instruction-id counter that places the BlkTooBig block cuts) */
        int t0 = res_init_read_entry(13, f); /* STANDIN */
        int t1 = t0; /* STANDIN */
        int t2 = t1; /* STANDIN */
        int t3 = t2; /* STANDIN */
        int t4 = t3; /* STANDIN */
        int t5 = t4; /* STANDIN */
        int t6 = t5; /* STANDIN */
        int t7 = t6; /* STANDIN */
        int t8 = t7; /* STANDIN */
        int t9 = t8; /* STANDIN */
        int t10 = t9; /* STANDIN */
        int t11 = t10; /* STANDIN */
        int t12 = t11; /* STANDIN */
        int t13 = t12; /* STANDIN */
        g_snd_base_script = t13; /* STANDIN */
    }
    g_res_base_view_pics = res_init_read_entry(14, f);
    g_res_base_dialogue = res_init_read_entry(15, f);
    g_snd_base_dialogue = res_init_read_entry(16, f);
    g_dialogue_script_base = res_init_read_entry(17, f);
    res_load_fixture_types(f);
    res_load_missile_types(f);
    res_load_sky_sets(f);
    pf_file_close(f);
    snd_sfx_set_res_type(6);
    snd_music_set_res_type(5);
    snd_music_set_alt_offset(m);
}

signed char g_newparty_mage_clear_spells[5][4] = { 0, 5, 6, 4, 0, 1, 2, -1, 2, 7, 4, -1, 0, 3, -1, -1, 1, -1, -1, -1 };
