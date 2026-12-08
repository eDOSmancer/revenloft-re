/* @modular CODE1 */
extern int g_frame_mark_tick;
#include "c1ail.h"
#include "c1app.h"
#include "c1chgen.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1snd.h"
#include "c1text.h"
#include "vmode.h"
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "rescodes.h"
#define RES_FILE_COUNT 13               /* INFO.DAT: one flag character per resource file */
#define RES_INSTALL_PATH_SIZE 0x50
#define RES_STAMP_SHIFT 5               /* use stamps are ticks / 32 */
#include <stdlib.h>
#include <string.h>
#include "records.h"
extern void sys_fatal(char *); extern unsigned char g_pagestack_depth;
extern int g_frame_mark_tick;
/* step 3.13: the fatal errors go to the platform's pf_host_fatal (include/pf_host.h), the use stamps and the sound
   blocks to the resource layer's host table (include/res_host.h); the engine registers sys_fatal, clock_ticks and the
   sound system's block loaders and freers */
extern void pf_host_fatal(char *); extern unsigned res_host_ticks(void);
extern void *res_host_music_load(void *, int), *res_host_sfx_load(void *, int); extern void res_host_music_free(void *), res_host_sfx_free(void *);
extern int g_res_group_count;
char *str_int_to_dec(int value);
char *str_long_to_dec(int value);
/* @fragment CODE1:m184d0:26 */

/* Installs the hook that res_load calls with (index, group) before it loads a resource that is not resident.
   (The hook objects hold function addresses as ints.) */
extern unsigned char g_sys_flags; extern P32_FN(g_res_load_hook, void, (int, int), void_int_int); extern P32_FN(g_sys_idle_hook, void, (void), void);
void res_set_load_hook(void (*hook)(int, int)) { P32_SET(g_res_load_hook, hook); }
/* @modular CODE2 */
extern struct res_header g_res_header;
extern unsigned g_frame_mark_tick;
#include "c2ail.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2snd.h"
#include "c2text.h"
#include "keys.h"
#include "rescodes.h"
#include <string.h>
extern unsigned g_frame_mark_tick;
/* step 3.13: the fatal errors go to the platform's pf_host_fatal (include/pf_host.h), the use stamps and the sound
   blocks to the resource layer's host table (include/res_host.h); the engine registers sys_fatal, clock_ticks and the
   sound system's block loaders and freers */
extern void pf_host_fatal(char *); extern unsigned res_host_ticks(void);
extern void *res_host_music_load(void *, int), *res_host_sfx_load(void *, int); extern void res_host_music_free(void *), res_host_sfx_free(void *);
char *str_long_to_dec(int value);
/* @fragment CODE2:m3e340:30 */

/* Installs the hook that res_load calls with (index, group) before it loads a resource that is not resident. */
void res_set_load_hook(void (*hook)(int, int)) { P32_SET(g_res_load_hook, hook); }
/* @fragment CODE1:m184d0:29 */

/* Reads INFO.DAT (written by the installer): 13 flag characters ('0' / '1': whether resource file n is on the
   install path) and the install path string. A missing file is fatal. */
void res_read_info(void) { int handle, k; short path_len; handle = pf_file_open_read("INFO.DAT"); if (handle == -1) pf_host_fatal("Cannot Find INFO.DAT, rerun INSTALL.EXE"); pf_file_read(g_res_path_flags, RES_FILE_COUNT, handle); memset(g_res_install_path, 0, RES_INSTALL_PATH_SIZE); for (k = 0; k < RES_FILE_COUNT; k++) g_res_path_flags[k] -= 0x30; pf_file_read(&path_len, 2, handle); pf_file_read(g_res_install_path, path_len, handle); pf_file_close(handle); }
/* @fragment CODE2:m3e340:33 */

/* Reads INFO.DAT (written by the installer): 13 flag characters ('0' / '1': whether resource file n is on the
   install path) and the install path string.  A missing file is fatal. */
void res_read_info(void)
{
    int k; short path_len;
    int handle = pf_file_open_read("INFO.DAT");
    if (handle == -1) pf_host_fatal("Cannot Find INFO.DAT, rerun INSTALL.EXE");
    pf_file_read(g_res_path_flags, 13, handle);
    memset(g_res_install_path, 0, 0x50);
    for (k = 0; k < 13; k++) g_res_path_flags[k] -= 0x30;
    pf_file_read(&path_len, 2, handle);
    pf_file_read(g_res_install_path, path_len, handle);
    pf_file_close(handle);
}
/* @fragment CODE1:m184d0:30 */

/* Opens the group_count resource files base0 .. base(group_count-1) (the install path is put in front for those
   flagged in g_res_path_flags), reads each file's entry count and allocates its entry table of 9-byte entries, all
   marked "not read yet" (type 15, state 0, unlocked). Reads INFO.DAT first. An unopenable file is fatal. */
/* @fragment CODE2:m3e340:34 */


/* @fragment CODE1:m184d0:31 CODE2:m3e340:35 */
#pragma pack(1)
/* @fragment CODE1:m184d0:32 */
/* @fragment CODE2:m3e340:36 */
/* struct RE: struct res_entry (records.h, included below) */
/* @fragment CODE1:m184d0:33 CODE2:m3e340:37 */
#pragma pack()
/* @fragment CODE1:m184d0:34 */
void res_open_files(char *base, int group_count)
{
    char path[RES_INSTALL_PATH_SIZE];
    int k, j;
    res_read_info();
    P32_SET(g_res_groups, pf_mem_alloc(group_count * sizeof(struct res_group)));
    g_res_group_count = group_count;
    for (k = 0; k < group_count; k++) {
        if (g_res_path_flags[k]) {
            strcpy(path, (char *)g_res_install_path);
            strcat(path, "\\");
            strcat(path, base);
        } else strcpy(path, base);
        strcat(path, str_int_to_dec(k));
        if ((P32_GET(g_res_groups)[k].fh = pf_file_open_read(path)) == -1) pf_host_fatal("Unable to open resource file");
        pf_file_read(&P32_GET(g_res_groups)[k].count, 4, P32_GET(g_res_groups)[k].fh);
        P32_GET(g_res_groups)[k].loaded_count = 0;
        P32_SET(P32_GET(g_res_groups)[k].entries, pf_mem_alloc(P32_GET(g_res_groups)[k].count * RES_ENTRY_SIZE));
        for (j = 0; j < P32_GET(g_res_groups)[k].count; j++) {
            P32_GET(P32_GET(g_res_groups)[k].entries)[j].type = -1;
            P32_GET(P32_GET(g_res_groups)[k].entries)[j].locked = 0;
            P32_GET(P32_GET(g_res_groups)[k].entries)[j].state = 0;
            P32_GET(P32_GET(g_res_groups)[k].entries)[j].last_used = 0;
            P32_SET(P32_GET(P32_GET(g_res_groups)[k].entries)[j].data, 0);
        }
    }
}
/* @fragment CODE2:m3e340:38 */
#include "records.h"
extern int g_res_group_count;
/* Opens the group_count resource files name0 .. name(group_count-1) (the install path is put in front for those flagged in
   g_res_path_flags), reads each file's entry count and allocates its entry table of 9-byte entries, all marked "not read
   yet" (type 15, state 0, unlocked).  Reads INFO.DAT first.  An unopenable file is fatal. */
void res_open_files(char *name, int group_count)
{
    char path[80]; int i, k;
    res_read_info();
    P32_SET(g_res_groups, pf_mem_alloc(group_count * sizeof(struct res_group)));
    g_res_group_count = group_count;
    for (i = 0; i < group_count; i++) {
        if (g_res_path_flags[i]) {
            strcpy(path, (char *)g_res_install_path);
            strcat(path, "\\");
            strcat(path, name);
        } else strcpy(path, name);
        strcat(path, str_int_to_dec(i));
        if ((P32_GET(g_res_groups)[i].fh = pf_file_open_read(path)) == -1) pf_host_fatal("Unable to open resource file");
        pf_file_read(&P32_GET(g_res_groups)[i].count, 4, P32_GET(g_res_groups)[i].fh);
        P32_GET(g_res_groups)[i].loaded_count = 0;
        P32_SET(P32_GET(g_res_groups)[i].entries, pf_mem_alloc(P32_GET(g_res_groups)[i].count * RES_ENTRY_SIZE));
        for (k = 0; k < P32_GET(g_res_groups)[i].count; k++) {
            P32_GET(P32_GET(g_res_groups)[i].entries)[k].type = -1;
            P32_GET(P32_GET(g_res_groups)[i].entries)[k].locked = 0;
            P32_GET(P32_GET(g_res_groups)[i].entries)[k].state = 0;
            P32_GET(P32_GET(g_res_groups)[i].entries)[k].last_used = 0;
            P32_SET(P32_GET(P32_GET(g_res_groups)[i].entries)[k].data, 0);
        }
    }
}
/* @fragment CODE1:m184d0:35 */

#pragma pack()
/* Unlocks and releases every resource of every group (res_unlock, res_release). */
extern void res_unlock(int, int), res_release(int, int);
void res_release_all(void) { int index, group; for (group = 0; group < g_res_group_count; group++) for (index = 0; index < P32_GET(g_res_groups)[group].count; index++) { res_unlock(index, group); res_release(index, group); } }
/* @fragment CODE2:m3e340:39 */

#pragma pack()

/* Releases every resident resource of every group (res_release), first clearing the lock bit of the loaded ones. */
void res_release_all(void)
{
    int group, index;
    for (group = 0; group < g_res_group_count; group++) {
        for (index = 0; index < P32_GET(g_res_groups)[group].count; index++) {
            if (P32_GET(P32_GET(g_res_groups)[group].entries)[index].state) P32_GET(P32_GET(g_res_groups)[group].entries)[index].locked = 0;
            res_release(index, group);
        }
    }
}
/* @fragment CODE1:m184d0:36 */

/* Sets the last-use stamp of every loaded resource to stamp / 32 (so that the aging of the cache restarts). */
void res_stamp_loaded(unsigned stamp) { int group, index; stamp >>= RES_STAMP_SHIFT; for (group = 0; group < g_res_group_count; group++) for (index = 0; index < P32_GET(g_res_groups)[group].count; index++) if (P32_GET(P32_GET(g_res_groups)[group].entries)[index].state) P32_GET(P32_GET(g_res_groups)[group].entries)[index].last_used = stamp; }
/* @fragment CODE2:m3e340:40 */

/* Sets the last-use stamp of every loaded resource to stamp / 32 (so that the aging of the cache restarts). */
void res_stamp_loaded(unsigned stamp)
{
    int index, group;
    stamp >>= 5;
    for (group = 0; group < g_res_group_count; group++) {
        for (index = 0; index < P32_GET(g_res_groups)[group].count; index++) {
            if (P32_GET(P32_GET(g_res_groups)[group].entries)[index].state) P32_GET(P32_GET(g_res_groups)[group].entries)[index].last_used = stamp;
        }
    }
}
/* @fragment CODE1:m184d0:37 */

#pragma pack()
/* Releases all resources, closes the resource files and frees the group and entry tables. */
extern void res_release_all(void);
void res_close_files(void) { int group; res_release_all(); for (group = 0; group < g_res_group_count; group++) { if (P32_GET(g_res_groups)[group].fh) { pf_file_close(P32_GET(g_res_groups)[group].fh); P32_GET(g_res_groups)[group].fh = 0; P32_GET(g_res_groups)[group].count = 0; } if (P32_GET(P32_GET(g_res_groups)[group].entries)) { pf_mem_free(P32_GET(P32_GET(g_res_groups)[group].entries)); P32_SET(P32_GET(g_res_groups)[group].entries, 0); } } pf_mem_free(P32_GET(g_res_groups)); P32_SET(g_res_groups, 0); }
/* @fragment CODE2:m3e340:41 */

/* Releases all resources, closes the resource files and frees the group and entry tables. */
void res_close_files(void)
{
    int group;
    res_release_all();
    for (group = 0; group < g_res_group_count; group++) {
        if (P32_GET(g_res_groups)[group].fh) {
            pf_file_close(P32_GET(g_res_groups)[group].fh);
            P32_GET(g_res_groups)[group].fh = 0;
            P32_GET(g_res_groups)[group].count = 0;
        }
        if (P32_GET(P32_GET(g_res_groups)[group].entries)) {
            pf_mem_free(P32_GET(P32_GET(g_res_groups)[group].entries));
            P32_SET(P32_GET(g_res_groups)[group].entries, 0);
        }
    }
    pf_mem_free(P32_GET(g_res_groups));
    P32_SET(g_res_groups, 0);
}
/* @fragment CODE1:m184d0:38 */

/* Returns the total number of resident resources over all groups. */
int res_loaded_count(void) { int group, total; for (group = 0, total = 0; group < g_res_group_count; group++) total += P32_GET(g_res_groups)[group].loaded_count; return total; }
/* @fragment CODE2:m3e340:42 */

#pragma pack()

/* Returns the total number of resident resources over all groups. */
int res_loaded_count(void)
{
    int group, total = 0;
    for (group = 0; group < g_res_group_count; group++) total += P32_GET(g_res_groups)[group].loaded_count;
    return total;
}
/* @fragment CODE1:m184d0:39 */

/* Reads resource number `index` of group `group` (file handle fd) into res: seeks to its offset-table entry, reads
   the 5-byte header (magic "EH", type, length) and the data into a new buffer (res->data, 0 when empty). A wrong
   magic is fatal: "Attempt to load non-resource file: <index>/<group>". */
/* @fragment CODE2:m3e340:43 */

/* @fragment CODE1:m184d0:40 CODE2:m3e340:44 */
#pragma pack(1)
/* @fragment CODE1:m184d0:41 */
/* @fragment CODE2:m3e340:45 */
/* @fragment CODE1:m184d0:42 CODE2:m3e340:46 */
#pragma pack()
/* @fragment CODE1:m184d0:43 */
extern void pf_file_seek_entry(int, int);
/* @fragment CODE2:m3e340:47 */
extern void pf_file_seek_entry(int, int);
/* @fragment CODE1:m184d0:44 CODE2:m3e340:48 */
/* @fragment CODE1:m184d0:45 */
void res_read_entry(struct res_header *res, int index, int fd, int group)
{
    char buf[80];
    pf_file_seek_entry(index, fd);
    pf_file_read(res, 5, fd);
    if (res->len) {
        P32_SET(res->data, pf_mem_alloc(res->len));
        pf_file_read(P32_GET(res->data), res->len, fd);
    } else P32_SET(res->data, 0);
    if (res->magic != RES_MAGIC) {
        strcpy(buf, "Attempt to load non-resource file: ");
        strcat(buf, str_int_to_dec(index));
        strcat(buf, "/");
        strcat(buf, str_long_to_dec(group));
        pf_host_fatal(buf);
    }
}
/* @fragment CODE2:m3e340:49 */
/* Reads resource number index of group group (file handle fd) into res: seeks to its offset-table entry, reads the 5-byte
   header (magic "EH", type, length) and the data into a new buffer (res->data, 0 when empty).  A wrong magic is fatal:
   "Attempt to load non-resource file: <index>/<group>". */
void res_read_entry(struct res_header *res, int index, int fd, int group)
{
    char buf[80];
    pf_file_seek_entry(index, fd);
    pf_file_read(res, 5, fd);
    if (res->len) {
        P32_SET(res->data, pf_mem_alloc(res->len));
        pf_file_read(P32_GET(res->data), res->len, fd);
    } else P32_SET(res->data, 0);
    if (res->magic != RES_MAGIC) {
        strcpy(buf, "Attempt to load non-resource file: ");
        strcat(buf, str_int_to_dec(index));
        strcat(buf, "/");
        strcat(buf, str_long_to_dec(group));
        pf_host_fatal(buf);
    }
}
/* @fragment CODE1:m184d0:46 CODE2:m3e340:50 */

#pragma pack()
/* @fragment CODE1:m184d0:47 */
/* Returns the file handle of resource group `group`. */
int res_group_file(int group) { return P32_GET(g_res_groups)[group].fh; }
/* @fragment CODE2:m3e340:51 */

/* Returns the file handle of resource group group. */
int res_group_file(int group) { return P32_GET(g_res_groups)[group].fh; }
/* @fragment CODE1:m184d0:48 */

/* Returns the number of resources in group `group`. */
int res_group_count(int group) { return P32_GET(g_res_groups)[group].count; }
/* @fragment CODE2:m3e340:52 */

/* Returns the number of resources in group group. */
int res_group_count(int group) { return P32_GET(g_res_groups)[group].count; }
/* @fragment CODE1:m184d0:49 */

/* Makes resource `index` of group `group` resident (no-op when it is): calls the load hook, reads the entry, builds
   the object by type (1 sprite set, 2 font, 3 music block, 4 sound-effect block, 5 sound block, 6 / 7 packed blob),
   records its type, marks it loaded and unlocked and frees the raw data. The use stamp (ticks / 32) is updated in
   every case. An index out of range or an unknown type is fatal. */
/* @fragment CODE2:m3e340:53 */

extern void res_read_entry(struct res_header *r, int pos, int fh, int n);
/* @fragment CODE1:m184d0:50 CODE2:m3e340:54 */
#pragma pack(1)
/* @fragment CODE1:m184d0:51 */
/* @fragment CODE2:m3e340:55 */
/* @fragment CODE1:m184d0:52 CODE2:m3e340:56 */
#pragma pack()
/* @fragment CODE1:m184d0:53 */
extern void res_read_entry(struct res_header *, int, int, int);

void res_load(int index, int group)
{
    char buf[80]; struct res_header header;
    if (index < 0 || index >= P32_GET(g_res_groups)[group].count) {
        strcpy(buf, "Attempt to load out-of-range: ");
        strcat(buf, str_int_to_dec(index));
        strcat(buf, "/");
        strcat(buf, str_long_to_dec(group));
        pf_host_fatal(buf);
    }
    if (!P32_GET(P32_GET(g_res_groups)[group].entries)[index].state) {
        if (P32_GET(g_res_load_hook)) P32_GET(g_res_load_hook)(index, group);
        res_read_entry(&header, index, P32_GET(g_res_groups)[group].fh, group);
        switch (header.type) {
        case RES_TYPE_SPRITE_SET: P32_SET(P32_GET(P32_GET(g_res_groups)[group].entries)[index].data, res_sprite_load(&header, P32_GET(g_res_groups)[group].fh)); break;
        case RES_TYPE_FONT: P32_SET(P32_GET(P32_GET(g_res_groups)[group].entries)[index].data, res_font_load(&header, P32_GET(g_res_groups)[group].fh)); break;
        case RES_TYPE_MUSIC: P32_SET(P32_GET(P32_GET(g_res_groups)[group].entries)[index].data, res_host_music_load(&header, P32_GET(g_res_groups)[group].fh)); break;
        case RES_TYPE_SFX: P32_SET(P32_GET(P32_GET(g_res_groups)[group].entries)[index].data, res_host_sfx_load(&header, P32_GET(g_res_groups)[group].fh)); break;
        case RES_TYPE_SOUND: P32_SET(P32_GET(P32_GET(g_res_groups)[group].entries)[index].data, res_load_sound_block(&header, P32_GET(g_res_groups)[group].fh)); break;
        case RES_TYPE_BLOB6: P32_SET(P32_GET(P32_GET(g_res_groups)[group].entries)[index].data, res_load_packed_blob(&header, P32_GET(g_res_groups)[group].fh)); break;
        case RES_TYPE_BLOB7: P32_SET(P32_GET(P32_GET(g_res_groups)[group].entries)[index].data, res_load_packed_blob_t7(&header, P32_GET(g_res_groups)[group].fh)); break;
        default: pf_host_fatal("Unknown resource type");
        }
        P32_GET(P32_GET(g_res_groups)[group].entries)[index].state = 1;
        P32_GET(P32_GET(g_res_groups)[group].entries)[index].type = header.type;
        P32_GET(P32_GET(g_res_groups)[group].entries)[index].locked = 0;
        if (P32_GET(header.data)) pf_mem_free(P32_GET(header.data));
        P32_GET(g_res_groups)[group].loaded_count++;
    }
    P32_GET(P32_GET(g_res_groups)[group].entries)[index].last_used = res_host_ticks() >> RES_STAMP_SHIFT;
}
/* @fragment CODE2:m3e340:57 */
extern P32_FN(g_res_load_hook, void, (int, int), void_int_int); extern struct res_header g_res_header;

/* Makes resource idx of group grp resident (no-op when it is): calls the load hook, reads the entry, builds the object
   by type (1 sprite set, 2 font, 3 music block, 4 sound-effect block, 5 sound block, 6 / 7 packed blob), records
   its type, marks it loaded and unlocked and frees the raw data.  The use stamp (ticks / 32) is updated in every case.
   An index out of range or an unknown type is fatal. */
void res_load(int idx, int grp)
{
    char buf[80];
    if (idx < 0 || idx >= P32_GET(g_res_groups)[grp].count) {
        strcpy(buf, "Attempt to load out-of-range: ");
        strcat(buf, str_int_to_dec(idx));
        strcat(buf, "/");
        strcat(buf, str_long_to_dec(grp));
        pf_host_fatal(buf);
    }
    if (!P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].state) {
        if (P32_GET(g_res_load_hook)) P32_GET(g_res_load_hook)(idx, grp);
        res_read_entry(&g_res_header, idx, P32_GET(g_res_groups)[grp].fh, grp);
        switch (g_res_header.type) {
        case 1: P32_SET(P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].data, res_sprite_load(&g_res_header, P32_GET(g_res_groups)[grp].fh)); break;
        case 2: P32_SET(P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].data, res_font_load(&g_res_header, P32_GET(g_res_groups)[grp].fh)); break;
        case 3: P32_SET(P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].data, res_host_music_load(&g_res_header, P32_GET(g_res_groups)[grp].fh)); break;
        case 4: P32_SET(P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].data, res_host_sfx_load(&g_res_header, P32_GET(g_res_groups)[grp].fh)); break;
        case 5: P32_SET(P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].data, res_load_sound_block(&g_res_header, P32_GET(g_res_groups)[grp].fh)); break;
        case 6: P32_SET(P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].data, res_load_packed_blob(&g_res_header, P32_GET(g_res_groups)[grp].fh)); break;
        case 7: P32_SET(P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].data, res_load_packed_blob(&g_res_header, P32_GET(g_res_groups)[grp].fh)); break;
        default: pf_host_fatal("Unknown resource type");
        }
        P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].state = 1;
        P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].type = g_res_header.type;
        P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].locked = 0;
        if (P32_GET(g_res_header.data)) pf_mem_free(P32_GET(g_res_header.data));
        P32_GET(g_res_groups)[grp].loaded_count++;
    }
    P32_GET(P32_GET(g_res_groups)[grp].entries)[idx].last_used = res_host_ticks() >> 5;
}
/* @fragment CODE1:m184d0:54 */

/* @fragment CODE2:m3e340:58 */

/* @fragment CODE1:m184d0:55 CODE2:m3e340:59 */
#pragma pack()
/* @fragment CODE1:m184d0:56 */
/* Releases resource `index` of group `group`: unless it is locked or not resident, frees what it holds according to
   its type (types 1, 6 and 7 only when the state is 1), clears the entry and counts it out of the group.  (The free
   routines of types 5, 6 and 7 take the block as an int: c1res.h.) */
/* @fragment CODE2:m3e340:60 */
/* @fragment CODE1:m184d0:57 CODE2:m3e340:61 */
#pragma pack()
/* @fragment CODE1:m184d0:58 */
void res_release(int index, int group)
{
    struct res_entry *entry = &P32_GET(P32_GET(g_res_groups)[group].entries)[index];
    void *data;
    if (entry->locked || !entry->state) return;
    data = P32_GET(entry->data);
    switch (entry->type) {
    case RES_TYPE_SPRITE_SET: if (entry->state == 1) res_sprite_free(data); break;
    case RES_TYPE_FONT: res_font_free(data); break;
    case RES_TYPE_MUSIC: res_host_music_free(data); break;
    case RES_TYPE_SFX: res_host_sfx_free(data); break;
    case RES_TYPE_SOUND: res_free_sound_block(data); break;
    case RES_TYPE_BLOB6: if (entry->state == 1) res_free_packed_blob_t6(data); break;
    case RES_TYPE_BLOB7: if (entry->state == 1) res_free_packed_blob(data); break;
    }
    entry->state = 0;
    entry->last_used = 0;
    P32_SET(entry->data, 0);
    P32_GET(g_res_groups)[group].loaded_count--;
}
/* @fragment CODE2:m3e340:62 */
/* Releases resource a of group b: unless it is locked or not resident, frees what it holds according to its type
   (types 1, 6 and 7 only when the state is 1), clears the entry and counts it out of the group. */
void res_release(int index, int group)
{
    struct res_entry *entry = &P32_GET(P32_GET(g_res_groups)[group].entries)[index];
    void *data;
    if (entry->locked || !entry->state) return;
    data = P32_GET(entry->data);
    switch (entry->type) {
    case 1: if (entry->state == 1) res_sprite_free(data); break;
    case 2: res_font_free(data); break;
    case 3: res_host_music_free(data); break;
    case 4: res_host_sfx_free(data); break;
    case 5: res_free_sound_block(data); break;
    case 6: if (entry->state == 1) res_free_packed_blob(data); break;
    case 7: if (entry->state == 1) res_free_packed_blob(data); break;
    }
    entry->state = 0;
    entry->last_used = 0;
    P32_SET(entry->data, 0);
    P32_GET(g_res_groups)[group].loaded_count--;
}
/* @fragment CODE1:m184d0:59 */

/* @fragment CODE2:m3e340:63 */

/* @fragment CODE1:m184d0:60 CODE2:m3e340:64 */
#pragma pack()
/* @fragment CODE1:m184d0:61 */
/* Releases the resident resource with state `state` that is not locked and has the oldest use stamp, searching the
   groups that have loaded entries; returns 1 if one was released, 0 if there was none. Used to make room when
   memory runs short. */
/* @fragment CODE2:m3e340:65 */

/* @fragment CODE1:m184d0:62 CODE2:m3e340:66 */
#pragma pack()
/* @fragment CODE1:m184d0:63 */
int res_evict_lru(int state)
{
    unsigned oldest = 0; int best_group, best_index = -1, index, group;
    for (group = 0; group < g_res_group_count; group++) {
        if (P32_GET(g_res_groups)[group].loaded_count) {
            for (index = 0; index < P32_GET(g_res_groups)[group].count; index++) {
                if (P32_GET(P32_GET(g_res_groups)[group].entries)[index].state == state && !P32_GET(P32_GET(g_res_groups)[group].entries)[index].locked && (best_index == -1 || P32_GET(P32_GET(g_res_groups)[group].entries)[index].last_used < oldest)) {
                    oldest = P32_GET(P32_GET(g_res_groups)[group].entries)[index].last_used;
                    best_index = index;
                    best_group = group;
                }
            }
        }
    }
    if (best_index == -1) return 0;
    res_release(best_index, best_group);
    return 1;
}
/* @fragment CODE2:m3e340:67 */

/* Releases the resident resource with state state that is not locked and has the oldest use stamp, searching the
   groups that have loaded entries; returns 1 if one was released, 0 if there was none.  Used by pf_mem_alloc to make room. */
int res_evict_lru(int state)
{
    unsigned oldest = 0; int group, index, victim = -1, victim_group;
    for (group = 0; group < g_res_group_count; group++) {
        if (P32_GET(g_res_groups)[group].loaded_count) {
            for (index = 0; index < P32_GET(g_res_groups)[group].count; index++) {
                if (P32_GET(P32_GET(g_res_groups)[group].entries)[index].state == state && !P32_GET(P32_GET(g_res_groups)[group].entries)[index].locked && (victim == -1 || P32_GET(P32_GET(g_res_groups)[group].entries)[index].last_used < oldest)) {
                    oldest = P32_GET(P32_GET(g_res_groups)[group].entries)[index].last_used;
                    victim = index;
                    victim_group = group;
                }
            }
        }
    }
    if (victim == -1) return 0;
    res_release(victim, victim_group);
    return 1;
}
/* @fragment CODE1:m184d0:64 */

#pragma pack()
/* Locks resource `index` of group `group` (it is not released by res_unlock_all_but_font) if it is resident. */
void res_lock(int index, int group) { if (P32_GET(P32_GET(g_res_groups)[group].entries)[index].state) P32_GET(P32_GET(g_res_groups)[group].entries)[index].locked = 1; }
/* @fragment CODE2:m3e340:68 */

#pragma pack()


/* Locks resource index of group group (it is not released by res_unlock_all_but_font / res_evict_lru) if it is resident. */
void res_lock(int index, int group)
{
    if (P32_GET(P32_GET(g_res_groups)[group].entries)[index].state) P32_GET(P32_GET(g_res_groups)[group].entries)[index].locked = 1;
}
/* @fragment CODE1:m184d0:65 */

/* Unlocks resource `index` of group `group` if it is resident. */
void res_unlock(int index, int group) { if (P32_GET(P32_GET(g_res_groups)[group].entries)[index].state) P32_GET(P32_GET(g_res_groups)[group].entries)[index].locked = 0; }
/* @fragment CODE2:m3e340:69 */

/* Unlocks resource index of group group if it is resident. */
void res_unlock(int index, int group)
{
    if (P32_GET(P32_GET(g_res_groups)[group].entries)[index].state) P32_GET(P32_GET(g_res_groups)[group].entries)[index].locked = 0;
}
/* @fragment CODE1:m184d0:66 */

/* Unlocks every resident resource of every group except the UI font (resource g_ui_font_index in each group). */
extern void res_unlock(int, int); extern int g_ui_font_index;
void res_unlock_all_but_font(void) { int group, index; for (group = 0; group < g_res_group_count; group++) for (index = 0; index < P32_GET(g_res_groups)[group].count; index++) if (index != g_ui_font_index) res_unlock(index, group); }
/* @fragment CODE2:m3e340:70 */

/* Unlocks every resident resource of every group except the UI font (resource g_ui_font_index in each group). */
void res_unlock_all_but_font(void)
{
    int index, group;
    for (group = 0; group < g_res_group_count; group++) {
        for (index = 0; index < P32_GET(g_res_groups)[group].count; index++) {
            if (index != g_ui_font_index && P32_GET(P32_GET(g_res_groups)[group].entries)[index].state) P32_GET(P32_GET(g_res_groups)[group].entries)[index].locked = 0;
        }
    }
}
/* @fragment CODE1:m184d0:67 */

/* Releases all resources and reloads and locks the UI font (resource g_ui_font_index of group 0). */
extern void res_release_all(void), res_load(int, int), res_lock(int, int); extern int g_ui_font_index;
void res_reload_ui_font(void) { res_release_all(); res_load(g_ui_font_index, 0); res_lock(g_ui_font_index, 0); }
/* @fragment CODE2:m3e340:71 */

/* Releases all resources and reloads and locks the UI font (resource g_ui_font_index of group 0). */
void res_reload_ui_font(void)
{
    res_release_all();
    res_load(g_ui_font_index, 0);
    res_lock(g_ui_font_index, 0);
}
/* @fragment CODE1:m184d0:68 */

/* Returns the data of resource `index` of group `group`, loading it first if needed; 0 if its state is not 1. */
void *res_get(int index, int group) { res_load(index, group); if (P32_GET(P32_GET(g_res_groups)[group].entries)[index].state == 1) return P32_GET(P32_GET(P32_GET(g_res_groups)[group].entries)[index].data); return 0; }
/* @fragment CODE2:m3e340:72 */

/* Returns the data of resource index of group group, loading it first if needed; 0 if its state is not 1. */
void *res_get(int index, int group)
{
    res_load(index, group);
    if (P32_GET(P32_GET(g_res_groups)[group].entries)[index].state == 1) return P32_GET(P32_GET(P32_GET(g_res_groups)[group].entries)[index].data);
    return 0;
}
