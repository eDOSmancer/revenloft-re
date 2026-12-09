/* @fragment CODE2:m26810:1 */
#include <string.h>
#include "c2state.h"
#include "c2svc.h"
#include "c2world.h"
#include "c2pf.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2res.h"
#include "c2script.h"
#include "c2snd.h"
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

/* Loads NPCS.DAT: a 32-bit count, then count monster type records of 0x45 bytes, into a new block (g_monster_types).
   NOTE (original behaviour, B070): the file is closed only when the count is not zero. */
void res_load_monster_types(void)
{
    int handle = pf_file_open_read("NPCS.DAT");
    pf_file_read(&gd->monster_type_count, 4, handle);
    if (gd->monster_type_count) {
        P32_SET(gw->monster_types, pf_mem_alloc(gd->monster_type_count * 0x45));
        pf_file_read(P32_GET(gw->monster_types), gd->monster_type_count * 0x45, handle);
        pf_file_close(handle);
    }
}

/* Reads a table of fixture (door and wall object) types from the open file fd: a 16-bit count, then count 7-byte records
   (g_fixture_types).  res_load_missile_types does the same for the missile types. */
void res_load_fixture_types(int fd)
{
    pf_file_read(&gd->fixture_type_count, 2, fd);
    if (gd->fixture_type_count) {
        P32_SET(gw->fixture_types, pf_mem_alloc(gd->fixture_type_count * 7));
        pf_file_read(P32_GET(gw->fixture_types), gd->fixture_type_count * 7, fd);
    }
}

/* Loads OBJECTS.DAT: a 32-bit count, then count item type records of 0x41 bytes (g_item_types).
   NOTE (original behaviour, B069): the file is closed only when the count is not zero. */
void res_load_item_types(void)
{
    int handle = pf_file_open_read("OBJECTS.DAT");
    pf_file_read(&gd->item_type_count, 4, handle);
    if (gd->item_type_count) {
        P32_SET(gw->item_types, pf_mem_alloc(gd->item_type_count * 0x41));
        pf_file_read(P32_GET(gw->item_types), gd->item_type_count * 0x41, handle);
        pf_file_close(handle);
    }
}

/* Reads the missile type table from the open file fd: a 16-bit count, then count 7-byte records (g_missile_types). */
void res_load_missile_types(int fd)
{
    pf_file_read(&gd->missile_type_count, 2, fd);
    if (gd->missile_type_count) {
        P32_SET(gw->missile_types, pf_mem_alloc(gd->missile_type_count * 7));
        pf_file_read(P32_GET(gw->missile_types), gd->missile_type_count * 7, fd);
    }
}

/* Reads the sky sets from the open file h: a 16-bit set count, then per set a tile base (16 bits, g_sky_tile_base), an object
   count and that many 8-byte sky object records (g_sky_sets[k], used by view_draw_sky). */
void res_load_sky_sets(int fd)
{
    short set_count; int k, object_count;
    pf_file_read(&set_count, 2, fd);
    if (set_count) {
        P32_SET(g_sky_sets, pf_mem_alloc(set_count * 4));
        for (k = 0; k < set_count; k++) {
            g_sky_tile_base[k] = 0;
            object_count = 0;
            pf_file_read(&g_sky_tile_base[k], 2, fd);
            pf_file_read(&object_count, 2, fd);
            P32_SET(P32_GET(g_sky_sets)[k], pf_mem_alloc(object_count * 8));   /* a stored pointer (lane 5.X: a slot in 64 bits) */
            pf_file_read(P32_GET(P32_GET(g_sky_sets)[k]), object_count * 8, fd);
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

/* party_clear_start_spells, party_init_new, party_load_chars: src/game/party/newparty.c (lane 4.M1) */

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
    gd->res_base_hud = res_init_read_entry(0, fd);
    gd->res_base_item_icons = res_init_read_entry(1, fd);
    gd->res_base_portraits = res_init_read_entry(2, fd);
    g_view_sprite_base[0] = res_init_read_entry(3, fd);
    g_view_sprite_base[1] = res_init_read_entry(4, fd);
    g_view_sprite_base[2] = res_init_read_entry(5, fd);
    g_view_sprite_base[3] = res_init_read_entry(6, fd);
    gd->res_base_textures = res_init_read_entry(7, fd);
    alt_music_offset = res_init_read_entry(8, fd);
    gd->snd_base_ui = res_init_read_entry(9, fd);
    gd->snd_base_monster = res_init_read_entry(10, fd);
    gd->snd_base_world = res_init_read_entry(11, fd);
    gd->snd_base_combat = res_init_read_entry(12, fd);
    gd->snd_base_script = res_init_read_entry(13, fd);
    gd->res_base_view_pics = res_init_read_entry(14, fd);
    gd->res_base_dialogue = res_init_read_entry(15, fd);
    gd->snd_base_dialogue = res_init_read_entry(16, fd);
    *(short *)&g_dialogue_script_base = res_init_read_entry(17, fd);   /* B700: only the low 16 bits (the high half stays) */
    res_load_fixture_types(fd);
    res_load_missile_types(fd);
    res_load_sky_sets(fd);
    pf_file_close(fd);
    res_host_sfx_set_res_type(6);
    res_host_music_set_res_type(5);
    res_host_music_set_alt_offset(alt_music_offset);
}

signed char g_newparty_mage_clear_spells[5][4] = { 0, 5, 6, 4, 0, 1, 2, -1, 2, 7, 4, -1, 0, 3, -1, -1, 1, -1, -1, -1 };
