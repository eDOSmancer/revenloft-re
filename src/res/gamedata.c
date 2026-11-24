/* @fragment CODE2:m26810:1 */
#include <string.h>
#include "c2state.h"
#include "c2world.h"
#include "c2pf.h"
#include "c2party.h"
#include "c2spbook.h"
#include "c2view.h"
#include "codes.h"
#include "records.h"
#include "world.h"
#include "res_host.h"
#include "res_fmt.h"
/* Loading of the static game data tables and start-up of a new party: monster types (NPCS.DAT), item types
   (OBJECTS.DAT), the tables read from the INIT file (fixture, missile and sky types and the base resource numbers of
   every resource family), the initial state of a new party, and loading of CHARS.  Entry points: res_load_game_data,
   party_load_chars, party_init_new. */
extern struct monster_type *g_monster_types;
extern int g_res_base_hud, g_snd_base_monster, g_snd_base_world;
/* the dialogue script base is defined int (dialogue.c); res_load_game_data stores only its low 16 bits, which leaves
   the high half as it was (test ldr1 sees it): declared short here until that store is decided */
extern short g_dialogue_script_base;
extern int res_file_open_read(const char *); extern void res_file_close(int);

/* Loads NPCS.DAT: a 32-bit count, then count monster type records of 0x45 bytes, into a new block (g_monster_types).
   NOTE (original behaviour, B070): the file is closed only when the count is not zero. */
void res_load_monster_types(void)
{
    int handle = pf_file_open_read("NPCS.DAT");
    pf_file_read(&g_monster_type_count, 4, handle);
    if (g_monster_type_count) {
        g_monster_types = mem_alloc(g_monster_type_count * 0x45);
        pf_file_read(g_monster_types, g_monster_type_count * 0x45, handle);
        pf_file_close(handle);
    }
}

/* Reads a table of fixture (door and wall object) types from the open file fd: a 16-bit count, then count 7-byte records
   (g_fixture_types).  res_load_missile_types does the same for the missile types. */
void res_load_fixture_types(int fd)
{
    pf_file_read(&g_fixture_type_count, 2, fd);
    if (g_fixture_type_count) {
        g_fixture_types = mem_alloc(g_fixture_type_count * 7);
        pf_file_read(g_fixture_types, g_fixture_type_count * 7, fd);
    }
}

/* Loads OBJECTS.DAT: a 32-bit count, then count item type records of 0x41 bytes (g_item_types).
   NOTE (original behaviour, B069): the file is closed only when the count is not zero. */
void res_load_item_types(void)
{
    int handle = pf_file_open_read("OBJECTS.DAT");
    pf_file_read(&g_item_type_count, 4, handle);
    if (g_item_type_count) {
        g_item_types = mem_alloc(g_item_type_count * 0x41);
        pf_file_read(g_item_types, g_item_type_count * 0x41, handle);
        pf_file_close(handle);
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
void res_load_sky_sets(int fd)
{
    short set_count; int k, object_count;
    pf_file_read(&set_count, 2, fd);
    if (set_count) {
        g_sky_sets = mem_alloc(set_count * 4);
        for (k = 0; k < set_count; k++) {
            g_sky_tile_base[k] = 0;
            object_count = 0;
            pf_file_read(&g_sky_tile_base[k], 2, fd);
            pf_file_read(&object_count, 2, fd);
            g_sky_sets[k] = mem_alloc(object_count * 8);
            pf_file_read(g_sky_sets[k], object_count * 8, fd);
        }
    }
}

/* Returns the 16-bit entry number k of the table at the start of the open INIT file f (the base resource numbers).
   The handle parameter is reused to receive the value. */
int res_init_read_entry(int index, int fd)
{
    int value;
    pf_file_seek(index * 2, 0, fd);
    pf_file_read(&fd, 2, fd);
    value = fd;
    return value;
}

/* Clears the starting spells of a new mage, member i: for each spell level row of g_newparty_mage_clear_spells the listed
   spell indices (4 per row, -1 = none) have both nibbles of their slot in the mage spell area cleared. */
void party_clear_start_spells(int member)
{
    int level_row, j, spell;
    for (level_row = 0; level_row < 5; level_row++)
        for (j = 0; j < 4; j++)
            if ((spell = g_newparty_mage_clear_spells[level_row][j]) != -1) {
                g->party[member].mage_spell[level_row][spell].memorised = 0;
                g->party[member].mage_spell[level_row][spell].left = 0;
            }
}

/* Initialises a new party after the character file was read: members 2 and 3 marked gone (status 0x8000), members 0 and 1
   present.  For every member the run-time part of the record and some work values are cleared and the spell areas filled
   with 0xff; for a present member the base armour class is set to 10, the THAC0 comes from advance_thac0, the caster bits
   are set from the classes (paladin 4, mage 2, priest 1) with the starting spellbooks (spellbook_init_paladin / _cleric),
   and a mage gets item 0xa6 (the spellbook) in the first inventory slot and the starting spells cleared
   (party_clear_start_spells).  The run-time part of members 0 and 1 is cleared up to the next member's record. */
void party_init_new(void)
{
    int member; struct party_member *m;
    g->party[0].status = 0;
    g->party[1].status = 0;
    g->party[2].status = 0x8000;
    g->party[3].status = 0x8000;
    memset(g->party[0].hand_cooldown, 0, (char *)&g->party[1] - (char *)g->party[0].hand_cooldown);
    memset(g->party[1].hand_cooldown, 0, (char *)&g->party[2] - (char *)g->party[1].hand_cooldown);
    for (member = 0; member < 4; member++) {
        m = &g->party[member];
        memset(m->mage_spell, 0xff, 0x50);
        memset(m->priest_spell, 0xff, 0x50);
        m->temp_hp = 0;
        m->armour_absorb = 0;
        m->hand_ready[0] = 0;
        m->hand_ready[1] = 0;
        m->hand_ready[2] = 0;
        m->identified = 0;
        if (m->status & 0x8000) continue;
        m->ac_base = 10;
        m->thac0 = advance_thac0(member);
        m->caster = 0;
        if (m->cls[0] == CLASS_PALADIN) {
            m->caster |= CASTER_PALADIN;
            spellbook_init_paladin(member, m->level[0]);
        }
        if (m->cls[0] == CLASS_MAGE || m->cls[1] == CLASS_MAGE || m->cls[2] == CLASS_MAGE) {
            m->inv[0] = 0xa6;
            m->caster |= CASTER_MAGE;
            party_clear_start_spells(member);
        }
        if (m->cls[0] == CLASS_CLERIC) {
            m->caster |= CASTER_PRIEST;
            spellbook_init_cleric(member, m->level[0]);
        }
        if (m->cls[1] == CLASS_CLERIC) {
            m->caster |= CASTER_PRIEST;
            spellbook_init_cleric(member, m->level[1]);
        }
        if (m->cls[2] == CLASS_CLERIC) {
            m->caster |= CASTER_PRIEST;
            spellbook_init_cleric(member, m->level[2]);
        }
    }
}

/* Reads the character file CHARS (the four member records, 0x920 bytes; res/record_fmt.c) into the party and
   initialises it (party_init_new). */
void party_load_chars(void)
{
    int handle = res_file_open_read("CHARS");
    chars_fmt_read(handle, g->party);
    res_file_close(handle);
    party_init_new();
}

/* Loads the static game data: monster and item types, then opens INIT and reads the base resource numbers of every
   resource family (HUD, item icons, portraits, the four sprite image bases, textures, the sound groups, view pictures,
   dialogue pictures and sounds, the dialogue script base), the fixture, missile and sky tables; then tells the sound
   system the resource types of its groups (effects 6, music 5) and the alternate music offset (entry 8), through the
   resource layer's host table (include/res_host.h, step 3.13). */
void res_load_game_data(void)
{
    int fd, alt_music_offset;
    res_load_monster_types();
    res_load_item_types();
    fd = pf_file_open_read("INIT");
    g_res_base_hud = res_init_read_entry(0, fd);
    g_res_base_item_icons[0] = res_init_read_entry(1, fd);
    g_res_base_portraits = res_init_read_entry(2, fd);
    g_view_sprite_base[0] = res_init_read_entry(3, fd);
    g_view_sprite_base[1] = res_init_read_entry(4, fd);
    g_view_sprite_base[2] = res_init_read_entry(5, fd);
    g_view_sprite_base[3] = res_init_read_entry(6, fd);
    g_res_base_textures = res_init_read_entry(7, fd);
    alt_music_offset = res_init_read_entry(8, fd);
    g_snd_base_ui = res_init_read_entry(9, fd);
    g_snd_base_monster = res_init_read_entry(10, fd);
    g_snd_base_world = res_init_read_entry(11, fd);
    g_snd_base_combat = res_init_read_entry(12, fd);
    g_snd_base_script = res_init_read_entry(13, fd);
    g_res_base_view_pics = res_init_read_entry(14, fd);
    g_res_base_dialogue = res_init_read_entry(15, fd);
    g_snd_base_dialogue = res_init_read_entry(16, fd);
    g_dialogue_script_base = res_init_read_entry(17, fd);
    res_load_fixture_types(fd);
    res_load_missile_types(fd);
    res_load_sky_sets(fd);
    pf_file_close(fd);
    res_host_sfx_set_res_type(6);
    res_host_music_set_res_type(5);
    res_host_music_set_alt_offset(alt_music_offset);
}

signed char g_newparty_mage_clear_spells[5][4] = { 0, 5, 6, 4, 0, 1, 2, -1, 2, 7, 4, -1, 0, 3, -1, -1, 1, -1, -1, -1 };
