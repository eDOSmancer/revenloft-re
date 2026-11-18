/* Module 0x26810 (res_load_monster_types .. res_load_game_data), module-context file, -3s -ox -oe -oa -ot -w0, functions in address order
   (round 71 lane BT; res_load_missile_types after res_load_item_types).
   res_load_game_data matches with STANDIN copy chains at reads 0 (3 temps) and 13 (14 temps since the BSS round: refitted when the party-record members became views; round 76: 2 and 2, with the file-name strings as literals: before, with the strings extern, 5 and 15). They leave no code; they move the
   instruction ids and the instruction-chunk reuse that decide where BlkTooBig cuts the long block of inlined res_init_read_entry
   calls for the scheduler. The cut also depends on never-written ins->id fields of recycled chunks (ALLOCATOR.md, stale
   instruction id), whose values differ between DOSBox-X (the build route) and the Unicorn emulator for this file: this form
   matches under DOSBox (tools/match.py); the emulated 10.0a (tools/realcc.py) reports res_load_game_data DIFF. */
/* res_load_monster_types @ 00026810: load NPCS.DAT */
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

/* res_load_fixture_types, res_load_missile_types: load a counted table of 7-byte records */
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

/* res_load_item_types @ 000268c8: load OBJECTS.DAT (monster table, 0x41-byte records) */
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

void res_load_missile_types(int fd)
{
    pf_file_read(&g_missile_type_count, 2, fd);
    if (g_missile_type_count) {
        g_missile_types = mem_alloc(g_missile_type_count * 7);
        pf_file_read(g_missile_types, g_missile_type_count * 7, fd);
    }
}

/* res_load_sky_sets @ 00026990: load the counted list of 8-byte record tables */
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

/* res_init_read_entry @ 00026a58: read the 16-bit entry k of the open table file f */
extern void pf_file_seek(int, int, int);
int res_init_read_entry(int k, int f)
{
    int r;
    pf_file_seek(k * 2, 0, f);
    pf_file_read(&f, 2, f);
    r = f;
    return r;
}

/* party_clear_start_spells: matched 2026-11-10 (the two nibbles are cleared by two statements, not one chained assignment: with the chain the loaded slot was allocated before the table index) */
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

/* party_init_new @ 00026adc: initialise a new party: members 2 and 3 absent, clear the tables, give each present member class equipment and spells */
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

/* party_load_chars @ 00026cd0 */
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

/* ---- module data _DATA 0005817c-00058190 (docs/data/dataown.CODE2.csv: inferred), generated by tools/data2c.py */
signed char g_newparty_mage_clear_spells[5][4] = { 0, 5, 6, 4, 0, 1, 2, -1, 2, 7, 4, -1, 0, 3, -1, -1, 1, -1, -1, -1 };
/* ---- end of module data _DATA */
