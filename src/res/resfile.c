/* @modular CODE1 */
extern unsigned char g_pagestack[10];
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
#define RES_GROUP_COUNT_OFFSET 8
#define RES_GROUP_ENTRIES_OFFSET 12
#define RES_ENTRY_STATE_OFFSET 2        /* offsets inside an entry: first byte holds type and lock bit */
#define RES_FILE_COUNT 13               /* INFO.DAT: one flag character per resource file */
#define RES_INSTALL_PATH_SIZE 0x50
#define RES_STAMP_SHIFT 5               /* use stamps are ticks / 32 */
#include <i86.h>
#include <stdlib.h>
#include "records.h"
extern void sys_fatal(char *), gfx_set_draw_page(int); extern unsigned char g_pagestack_depth, g_pagestack[];
extern unsigned clock_ticks(void); extern int g_frame_mark_tick;
/* step 3.13: the fatal errors go to the platform's pf_host_fatal (include/pf_host.h), the use stamps and the sound
   blocks to the resource layer's host table (include/res_host.h); the engine registers sys_fatal, clock_ticks and the
   sound system's block loaders and freers */
extern void pf_host_fatal(char *); extern unsigned res_host_ticks(void);
extern void *res_host_music_load(void *, int), *res_host_sfx_load(void *, int); extern void res_host_music_free(void *), res_host_sfx_free(void *);
#include <i86.h>
struct res_group { int fh, loaded_count, count; void *entries; };
extern int g_res_group_count; extern struct res_group *g_res_groups;
char *str_int_to_dec(int value);
char *str_long_to_dec(int value);
/* @fragment CODE1:m184d0:26 */

/* Installs the hook that res_load calls with (index, group) before it loads a resource that is not resident.
   (The hook objects hold function addresses as ints.) */
extern unsigned char g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
void res_set_load_hook(int hook) { g_res_load_hook = hook; }
/* @modular CODE2 */
#include "farproc.h"
extern struct RES g_res_header;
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
extern int *res_get(int a, int b);
#define res_get ((int (*)(int, int))res_get)
#undef res_get
extern void sys_fatal(char *msg);
extern void sys_fatal(char *msg);
extern unsigned clock_ticks(void); extern unsigned g_frame_mark_tick;
/* step 3.13: the fatal errors go to the platform's pf_host_fatal (include/pf_host.h), the use stamps and the sound
   blocks to the resource layer's host table (include/res_host.h); the engine registers sys_fatal, clock_ticks and the
   sound system's block loaders and freers */
extern void pf_host_fatal(char *); extern unsigned res_host_ticks(void);
extern void *res_host_music_load(void *, int), *res_host_sfx_load(void *, int); extern void res_host_music_free(void *), res_host_sfx_free(void *);
#define pf_ticks ((int (*)(void))pf_ticks)
#undef pf_ticks
char *str_int_to_dec(int value);
char *str_long_to_dec(int value);
/* @fragment CODE2:m3e340:30 */

/* Installs the hook that res_load calls with (index, group) before it loads a resource that is not resident. */
void res_set_load_hook(void (*hook)(int, int)) { g_res_load_hook = hook; }
/* @fragment CODE1:m184d0:29 */

/* Reads INFO.DAT (written by the installer): 13 flag characters ('0' / '1': whether resource file n is on the
   install path) and the install path string. A missing file is fatal.
   STANDIN: path_len is volatile, only to reproduce the original code generation. */
void *memset(void *, int, unsigned); extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void sys_fatal(char *), pf_file_close(int); extern unsigned char g_res_path_flags[], g_res_install_path[];
void res_read_info(void) { int handle, k; volatile short path_len; handle = pf_file_open_read("INFO.DAT"); if (handle == -1) pf_host_fatal("Cannot Find INFO.DAT, rerun INSTALL.EXE"); pf_file_read(g_res_path_flags, RES_FILE_COUNT, handle); memset(g_res_install_path, 0, RES_INSTALL_PATH_SIZE); for (k = 0; k < RES_FILE_COUNT; k++) g_res_path_flags[k] -= 0x30; pf_file_read((void *)&path_len, 2, handle); pf_file_read(g_res_install_path, path_len, handle); pf_file_close(handle); }
/* @fragment CODE2:m3e340:33 */

extern void sys_fatal(char *msg);
void *memset(void *, int, unsigned);
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void pf_file_close(int);
 extern unsigned char g_res_path_flags[13], g_res_install_path[];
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
char *strcpy(char *, const char *);
char *strcat(char *, const char *);
/* @fragment CODE2:m3e340:34 */

extern char *str_int_to_dec(int a);

extern void sys_fatal(char *msg);
#include <string.h>
#define g_res_install_path ((char *)g_res_install_path)
/* @fragment CODE1:m184d0:31 CODE2:m3e340:35 */
#pragma pack(1)
/* @fragment CODE1:m184d0:32 */
struct entry_open { unsigned short type:4, locked:1, unk_bits5:3, unk_byte1:8; unsigned char state; short last_used; int data; };
/* @fragment CODE2:m3e340:36 */
struct RE { unsigned short type : 4, locked : 1, unk_bits5 : 3, unk_byte1 : 8; unsigned char state; unsigned short last_used; int data; };
/* @fragment CODE1:m184d0:33 CODE2:m3e340:37 */
#pragma pack()
/* @fragment CODE1:m184d0:34 */
struct group_open { int fh; int loaded_count; int count; struct entry_open *entries; };
#define GROUPS ((struct group_open *)g_res_groups)

extern void *mem_alloc(int);
extern int pf_file_read(void *, unsigned, int);

extern unsigned char g_res_path_flags[];
extern char g_res_install_path[];
void res_open_files(char *base, int group_count)
{
    char path[RES_INSTALL_PATH_SIZE];
    int k, j;
    res_read_info();
    g_res_groups = mem_alloc(group_count << 4);   /* 16 bytes per group */
    g_res_group_count = group_count;
    for (k = 0; k < group_count; k++) {
        if (g_res_path_flags[k]) {
            strcpy(path, g_res_install_path);
            strcat(path, "\\");
            strcat(path, base);
        } else strcpy(path, base);
        strcat(path, str_int_to_dec(k));
        if ((GROUPS[k].fh = pf_file_open_read(path)) == -1) pf_host_fatal("Unable to open resource file");
        pf_file_read(&GROUPS[k].count, 4, GROUPS[k].fh);
        GROUPS[k].loaded_count = 0;
        GROUPS[k].entries = mem_alloc(GROUPS[k].count * RES_ENTRY_SIZE);
        for (j = 0; j < GROUPS[k].count; j++) {
            GROUPS[k].entries[j].type = -1;
            GROUPS[k].entries[j].locked = 0;
            GROUPS[k].entries[j].state = 0;
            GROUPS[k].entries[j].last_used = 0;
            GROUPS[k].entries[j].data = 0;
        }
    }
}
/* @fragment CODE2:m3e340:38 */
struct RF { int fh, loaded_count, count; struct RE *entries; };
extern struct RF *g_res_groups; extern int g_res_group_count; extern unsigned char g_res_path_flags[]; 
 extern void *mem_alloc(int);  extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int);
/* Opens the group_count resource files name0 .. name(group_count-1) (the install path is put in front for those flagged in
   g_res_path_flags), reads each file's entry count and allocates its entry table of 9-byte entries, all marked "not read
   yet" (type 15, state 0, unlocked).  Reads INFO.DAT first.  An unopenable file is fatal. */
void res_open_files(char *name, int group_count)
{
    char path[80]; int i, k, entry_off; struct RF *group;
    res_read_info();
    g_res_groups = mem_alloc(group_count << 4);
    g_res_group_count = group_count;
    for (i = 0; i < group_count; i++) {
        if (g_res_path_flags[i]) {
            strcpy(path, g_res_install_path);
            strcat(path, "\\");
            strcat(path, name);
        } else strcpy(path, name);
        strcat(path, str_int_to_dec(i));
        if ((g_res_groups[i].fh = pf_file_open_read(path)) == -1) pf_host_fatal("Unable to open resource file");
        pf_file_read(&g_res_groups[i].count, 4, g_res_groups[i].fh);
        g_res_groups[i].loaded_count = 0;
        entry_off = 0;
        g_res_groups[i].entries = mem_alloc(g_res_groups[i].count * RES_ENTRY_SIZE);
        for (k = 0; k < (group = &g_res_groups[i])->count; k++, entry_off += RES_ENTRY_SIZE) {
            ((struct RE *)((char *)group->entries + entry_off))->type = -1;
            ((struct RE *)((char *)group->entries + entry_off))->locked = 0;
            ((struct RE *)((char *)group->entries + entry_off))->state = 0;
            ((struct RE *)((char *)group->entries + entry_off))->last_used = 0;
            ((struct RE *)((char *)group->entries + entry_off))->data = 0;
        }
    }
}
/* @fragment CODE1:m184d0:35 */
#undef GROUPS

#pragma pack()
/* Unlocks and releases every resource of every group (res_unlock, res_release). */
extern void res_unlock(int, int), res_release(int, int); extern int g_res_group_count;
void res_release_all(void) { int index, group; for (group = 0; group < g_res_group_count; group++) for (index = 0; index < *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_COUNT_OFFSET); index++) { res_unlock(index, group); res_release(index, group); } }
/* @fragment CODE2:m3e340:39 */

#undef g_res_install_path
#pragma pack()

#define g_res_groups ((char *)g_res_groups)

/* Releases every resident resource of every group (res_release), first clearing the lock bit of the loaded ones. */
void res_release_all(void)
{
    int group, index;
    for (group = 0; group < g_res_group_count; group++) {
        for (index = 0; index < *(int *)(g_res_groups + group * RES_GROUP_SIZE + 8); index++) {
            unsigned char *entry = *(unsigned char **)(g_res_groups + group * RES_GROUP_SIZE + 12) + index * RES_ENTRY_SIZE;
            if (entry[2]) *entry &= ~RES_LOCK_BIT;
            res_release(index, group);
        }
    }
}
/* @fragment CODE1:m184d0:36 */

/* Sets the last-use stamp of every loaded resource to stamp / 32 (so that the aging of the cache restarts). */
#pragma pack(1)
struct entry_stamp { unsigned char type_bits, unk_1, state; unsigned short last_used; int data; };
#pragma pack()
struct group_stamp { int fh, loaded_count, count; struct entry_stamp *entries; };
void res_stamp_loaded(unsigned stamp) { int group, index; stamp >>= RES_STAMP_SHIFT; for (group = 0; group < g_res_group_count; group++) for (index = 0; index < ((struct group_stamp *)g_res_groups)[group].count; index++) if (((struct group_stamp *)g_res_groups)[group].entries[index].state) ((struct group_stamp *)g_res_groups)[group].entries[index].last_used = stamp; }
/* @fragment CODE2:m3e340:40 */

#undef g_res_groups
#define g_res_groups ((char *)g_res_groups)

/* Sets the last-use stamp of every loaded resource to stamp / 32 (so that the aging of the cache restarts). */
void res_stamp_loaded(unsigned stamp)
{
    int index, group; unsigned char *entry;
    stamp >>= 5;
    for (group = 0; group < g_res_group_count; group++) {
        for (index = 0; index < *(int *)(g_res_groups + group * RES_GROUP_SIZE + 8); index++) {
            entry = *(unsigned char **)(g_res_groups + group * RES_GROUP_SIZE + 12) + index * RES_ENTRY_SIZE;
            if (entry[2]) *(short *)(entry + 3) = stamp;
        }
    }
}
/* @fragment CODE1:m184d0:37 */

#pragma pack()
/* Releases all resources, closes the resource files and frees the group and entry tables. */
extern void res_release_all(void), pf_file_close(int), mem_free(void *); extern int g_res_group_count;
void res_close_files(void) { int group; res_release_all(); for (group = 0; group < g_res_group_count; group++) { if (*(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE)) { pf_file_close(*(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE)); *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE) = 0; *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_COUNT_OFFSET) = 0; } if (*(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET)) { mem_free(*(void **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET)); *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET) = 0; } } mem_free(((char *)g_res_groups)); g_res_groups = 0; }
/* @fragment CODE2:m3e340:41 */

#undef g_res_groups

#pragma pack(1)
#pragma pack()

extern int g_res_group_count; extern struct RF *g_res_groups;
/* Releases all resources, closes the resource files and frees the group and entry tables. */
void res_close_files(void)
{
    int group;
    res_release_all();
    for (group = 0; group < g_res_group_count; group++) {
        if (g_res_groups[group].fh) {
            pf_file_close(g_res_groups[group].fh);
            g_res_groups[group].fh = 0;
            g_res_groups[group].count = 0;
        }
        if (g_res_groups[group].entries) {
            mem_free(g_res_groups[group].entries);
            g_res_groups[group].entries = 0;
        }
    }
    mem_free(g_res_groups);
    g_res_groups = 0;
}
/* @fragment CODE1:m184d0:38 */

#include <i86.h>
/* Returns the total number of resident resources over all groups. */
int res_loaded_count(void) { int group, total; for (group = 0, total = 0; group < g_res_group_count; group++) total += g_res_groups[group].loaded_count; return total; }
/* @fragment CODE2:m3e340:42 */

#pragma pack()
#define g_res_groups ((char *)g_res_groups)

/* Returns the total number of resident resources over all groups. */
int res_loaded_count(void)
{
    int group, total = 0;
    for (group = 0; group < g_res_group_count; group++) total += *(int *)(g_res_groups + group * RES_GROUP_SIZE + 4);
    return total;
}
/* @fragment CODE1:m184d0:39 */

/* Reads resource number `index` of group `group` (file handle fd) into res: seeks to its offset-table entry, reads
   the 5-byte header (magic "EH", type, length) and the data into a new buffer (res->data, 0 when empty). A wrong
   magic is fatal: "Attempt to load non-resource file: <index>/<group>".
   STANDIN: the data is read through the data pointer fetched at its raw offset (+5), as the original does. */
#include <string.h>
/* @fragment CODE2:m3e340:43 */

#undef g_res_groups
extern char *str_int_to_dec(int a);

extern void sys_fatal(char *msg);
#include <string.h>
/* @fragment CODE1:m184d0:40 CODE2:m3e340:44 */
#pragma pack(1)
/* @fragment CODE1:m184d0:41 */
struct res_header { unsigned short magic; unsigned char type; short len; char *data; };
/* @fragment CODE2:m3e340:45 */
struct RES { unsigned short magic; unsigned char type; short len; char *data; };
/* @fragment CODE1:m184d0:42 CODE2:m3e340:46 */
#pragma pack()
/* @fragment CODE1:m184d0:43 */
extern void pf_file_seek_entry(int, int), sys_fatal(char *); extern int pf_file_read(void *, unsigned, int);
/* @fragment CODE2:m3e340:47 */
extern void pf_file_seek_entry(int, int); extern int pf_file_read(void *, unsigned, int);
/* @fragment CODE1:m184d0:44 CODE2:m3e340:48 */
extern char *mem_alloc(int);
/* @fragment CODE1:m184d0:45 */
void res_read_entry(struct res_header *res, int index, int fd, int group)
{
    char buf[80];
    pf_file_seek_entry(index, fd);
    pf_file_read((char *)res, 5, fd);
    if (res->len) {
        res->data = mem_alloc(res->len);
        pf_file_read(*(char **)((char *)res + 5), res->len, fd);
    } else res->data = 0;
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
void res_read_entry(struct RES *res, int index, int fd, int group)
{
    char buf[80];
    pf_file_seek_entry(index, fd);
    pf_file_read(res, 5, fd);
    if (res->len) {
        res->data = mem_alloc(res->len);
        pf_file_read(res->data, res->len, fd);
    } else res->data = 0;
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
int res_group_file(int group) { return *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE); }
/* @fragment CODE2:m3e340:51 */
#define g_res_groups ((char *)g_res_groups)

/* Returns the file handle of resource group group. */
int res_group_file(int group) { return *(int *)(g_res_groups + group * RES_GROUP_SIZE); }
/* @fragment CODE1:m184d0:48 */

/* Returns the number of resources in group `group`. */
struct group_count_view { int fh, loaded_count, count; unsigned char *entries; };

int res_group_count(int group) { return ((struct group_count_view *)((char *)g_res_groups))[group].count; }
/* @fragment CODE2:m3e340:52 */

#undef g_res_groups
#define g_res_groups ((char *)g_res_groups)

/* Returns the number of resources in group group. */
int res_group_count(int group) { return *(int *)(g_res_groups + group * RES_GROUP_SIZE + 8); }
/* @fragment CODE1:m184d0:49 */

/* Makes resource `index` of group `group` resident (no-op when it is): calls the load hook, reads the entry, builds
   the object by type (1 sprite set, 2 font, 3 music block, 4 sound-effect block, 5 sound block, 6 / 7 packed blob),
   records its type, marks it loaded and unlocked and frees the raw data. The use stamp (ticks / 32) is updated in
   every case. An index out of range or an unknown type is fatal. */
#include <string.h>
/* @fragment CODE2:m3e340:53 */

#undef g_res_groups
extern char *str_int_to_dec(int a);

extern void res_read_entry(struct RES *r, int pos, int fh, int n);
extern void sys_fatal(char *msg);
#include <string.h>
#define g_res_groups ((struct GRP *)g_res_groups)
/* @fragment CODE1:m184d0:50 CODE2:m3e340:54 */
#pragma pack(1)
/* @fragment CODE1:m184d0:51 */
struct entry_load { unsigned short type : 4, locked : 1; unsigned char state; unsigned short last_used; void *data; };
/* @fragment CODE2:m3e340:55 */
/* struct RES: defined above */
struct REC { unsigned short type : 4, locked : 1; unsigned char state; unsigned short last_used; void *data; };
/* @fragment CODE1:m184d0:52 CODE2:m3e340:56 */
#pragma pack()
/* @fragment CODE1:m184d0:53 */
struct group_load { int fh, loaded_count, count; struct entry_load *entries; };
#define LOAD_GROUP(g) (((struct group_load *)g_res_groups)[g])
#define LOAD_ENTRY(g, i) (LOAD_GROUP(g).entries[i])

extern void res_read_entry(struct res_header *, int, int, int), mem_free(void *);

extern void *res_sprite_load(struct res_header *, int), *res_font_load(struct res_header *, int), *snd_music_read_block(struct res_header *, int), *snd_sfx_read_block(struct res_header *, int), *res_load_sound_block(struct res_header *, int), *res_load_packed_blob(struct res_header *, int), *res_load_packed_blob_t7(struct res_header *, int);
void res_load(int index, int group)
{
    char buf[80]; struct res_header header;
    if (index < 0 || index >= LOAD_GROUP(group).count) {
        strcpy(buf, "Attempt to load out-of-range: ");
        strcat(buf, str_int_to_dec(index));
        strcat(buf, "/");
        strcat(buf, str_long_to_dec(group));
        pf_host_fatal(buf);
    }
    if (!LOAD_ENTRY(group, index).state) {
        if (((void (*)(int, int))g_res_load_hook)) ((void (*)(int, int))g_res_load_hook)(index, group);
        res_read_entry(&header, index, LOAD_GROUP(group).fh, group);
        switch (header.type) {
        case RES_TYPE_SPRITE_SET: LOAD_ENTRY(group, index).data = res_sprite_load(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_FONT: LOAD_ENTRY(group, index).data = res_font_load(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_MUSIC: LOAD_ENTRY(group, index).data = res_host_music_load(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_SFX: LOAD_ENTRY(group, index).data = res_host_sfx_load(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_SOUND: LOAD_ENTRY(group, index).data = res_load_sound_block(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_BLOB6: LOAD_ENTRY(group, index).data = res_load_packed_blob(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_BLOB7: LOAD_ENTRY(group, index).data = res_load_packed_blob_t7(&header, LOAD_GROUP(group).fh); break;
        default: pf_host_fatal("Unknown resource type");
        }
        LOAD_ENTRY(group, index).state = 1;
        LOAD_ENTRY(group, index).type = header.type;
        LOAD_ENTRY(group, index).locked = 0;
        if (header.data) mem_free(header.data);
        LOAD_GROUP(group).loaded_count++;
    }
    LOAD_ENTRY(group, index).last_used = res_host_ticks() >> RES_STAMP_SHIFT;
}
/* @fragment CODE2:m3e340:57 */
struct GRP { int fh, loaded_count, count; struct REC *entries; };
 extern void (*g_res_load_hook)(int, int); extern struct RES g_res_header;

 
extern void *res_sprite_load(struct RES *, int), *res_font_load(struct RES *, int), *snd_music_read_block(struct RES *, int), *snd_sfx_read_block(struct RES *, int), *res_load_sound_block(struct RES *, int), *res_load_packed_blob(struct RES *, int), *g_res_load_packed_blob_alt(struct RES *, int);
#pragma aux g_res_load_packed_blob_alt "res_load_packed_blob";
/* Makes resource idx of group grp resident (no-op when it is): calls the load hook, reads the entry, builds the object
   by type (1 sprite set, 2 font, 3 music block, 4 sound-effect block, 5 sound block, 6 / 7 packed blob), records
   its type, marks it loaded and unlocked and frees the raw data.  The use stamp (ticks / 32) is updated in every case.
   An index out of range or an unknown type is fatal.
   STANDIN: types 6 and 7 call the same address under two names (g_res_load_packed_blob_alt, an object-level alias set by
   #pragma aux), so that the compiler keeps the two cases apart as the original does. */
void res_load(int idx, int grp)
{
    char buf[80];
    if (idx < 0 || idx >= g_res_groups[grp].count) {
        strcpy(buf, "Attempt to load out-of-range: ");
        strcat(buf, str_int_to_dec(idx));
        strcat(buf, "/");
        strcat(buf, str_long_to_dec(grp));
        pf_host_fatal(buf);
    }
    if (!g_res_groups[grp].entries[idx].state) {
        if (g_res_load_hook) g_res_load_hook(idx, grp);
        res_read_entry(&g_res_header, idx, g_res_groups[grp].fh, grp);
        switch (g_res_header.type) {
        case 1: g_res_groups[grp].entries[idx].data = res_sprite_load(&g_res_header, g_res_groups[grp].fh); break;
        case 2: g_res_groups[grp].entries[idx].data = res_font_load(&g_res_header, g_res_groups[grp].fh); break;
        case 3: g_res_groups[grp].entries[idx].data = res_host_music_load(&g_res_header, g_res_groups[grp].fh); break;
        case 4: g_res_groups[grp].entries[idx].data = res_host_sfx_load(&g_res_header, g_res_groups[grp].fh); break;
        case 5: g_res_groups[grp].entries[idx].data = res_load_sound_block(&g_res_header, g_res_groups[grp].fh); break;
        case 6: g_res_groups[grp].entries[idx].data = res_load_packed_blob(&g_res_header, g_res_groups[grp].fh); break;
        case 7: g_res_groups[grp].entries[idx].data = g_res_load_packed_blob_alt(&g_res_header, g_res_groups[grp].fh); break;
        default: pf_host_fatal("Unknown resource type");
        }
        g_res_groups[grp].entries[idx].state = 1;
        g_res_groups[grp].entries[idx].type = g_res_header.type;
        g_res_groups[grp].entries[idx].locked = 0;
        if (g_res_header.data) mem_free(g_res_header.data);
        g_res_groups[grp].loaded_count++;
    }
    g_res_groups[grp].entries[idx].last_used = res_host_ticks() >> 5;
}
/* @fragment CODE1:m184d0:54 */

#undef LOAD_GROUP
#undef LOAD_ENTRY
/* @fragment CODE2:m3e340:58 */

#undef g_res_groups
/* @fragment CODE1:m184d0:55 CODE2:m3e340:59 */
#pragma pack()
/* @fragment CODE1:m184d0:56 */
/* Releases resource `index` of group `group`: unless it is locked or not resident, frees what it holds according to
   its type (types 1, 6 and 7 only when the state is 1), clears the entry and counts it out of the group. */
#pragma pack(1)
struct entry_release { unsigned short type : 4, locked : 1, unk_bits5 : 11; unsigned char state; unsigned short last_used; int data; };
/* @fragment CODE2:m3e340:60 */
#define g_res_groups ((struct S *)g_res_groups)
#pragma pack(1)
struct E { unsigned short type : 4, locked : 1, unk_bits5 : 11; unsigned char state; unsigned short last_used; int data; };
/* @fragment CODE1:m184d0:57 CODE2:m3e340:61 */
#pragma pack()
/* @fragment CODE1:m184d0:58 */
struct group_release { int fh, loaded_count, count; struct entry_release *entries; };
#define REL_ENTRY(g, i) (((struct group_release *)g_res_groups)[g].entries[i])

extern void res_sprite_free(int), res_font_free(int);
void res_release(int index, int group)
{
    int data;
    if (REL_ENTRY(group, index).locked || !REL_ENTRY(group, index).state) return;
    data = REL_ENTRY(group, index).data;
    switch (REL_ENTRY(group, index).type) {
    case RES_TYPE_SPRITE_SET: if (REL_ENTRY(group, index).state == 1) res_sprite_free(data); break;
    case RES_TYPE_FONT: res_font_free(data); break;
    case RES_TYPE_MUSIC: res_host_music_free((void *)data); break;
    case RES_TYPE_SFX: res_host_sfx_free((void *)data); break;
    case RES_TYPE_SOUND: res_free_sound_block(data); break;
    case RES_TYPE_BLOB6: if (REL_ENTRY(group, index).state == 1) res_free_packed_blob_t6(data); break;
    case RES_TYPE_BLOB7: if (REL_ENTRY(group, index).state == 1) res_free_packed_blob(data); break;
    }
    REL_ENTRY(group, index).state = 0;
    REL_ENTRY(group, index).last_used = 0;
    REL_ENTRY(group, index).data = 0;
    ((struct group_release *)g_res_groups)[group].loaded_count--;
}
/* @fragment CODE2:m3e340:62 */
struct S { int fh, loaded_count, count; struct E *entries; };

extern void res_sprite_free(int), res_font_free(int), snd_music_free_block(int), snd_sfx_free_block(int), res_free_sound_block(int), res_free_packed_blob(int), g_res_free_packed_blob_alt(int);
#pragma aux g_res_free_packed_blob_alt "res_free_packed_blob";
/* Releases resource a of group b: unless it is locked or not resident, frees what it holds according to its type
   (types 1, 6 and 7 only when the state is 1), clears the entry and counts it out of the group.
   STANDIN: type 7 frees through g_res_free_packed_blob_alt, an alias of res_free_packed_blob, and the data
   variable is declared in an inner block after the first test, as in the original. */
void res_release(int index, int group)
{
    if (g_res_groups[group].entries[index].locked || !g_res_groups[group].entries[index].state) return;
    {
    int data;
    data = g_res_groups[group].entries[index].data;
    switch (g_res_groups[group].entries[index].type) {
    case 1: if (g_res_groups[group].entries[index].state == 1) res_sprite_free(data); break;
    case 2: res_font_free(data); break;
    case 3: res_host_music_free((void *)data); break;
    case 4: res_host_sfx_free((void *)data); break;
    case 5: res_free_sound_block(data); break;
    case 6: if (g_res_groups[group].entries[index].state == 1) res_free_packed_blob(data); break;
    case 7: if (g_res_groups[group].entries[index].state == 1) g_res_free_packed_blob_alt(data); break;
    }
    }
    g_res_groups[group].entries[index].state = 0;
    g_res_groups[group].entries[index].last_used = 0;
    g_res_groups[group].entries[index].data = 0;
    g_res_groups[group].loaded_count--;
}
/* @fragment CODE1:m184d0:59 */

#undef REL_ENTRY
/* @fragment CODE2:m3e340:63 */

#undef g_res_groups
/* @fragment CODE1:m184d0:60 CODE2:m3e340:64 */
#pragma pack()
/* @fragment CODE1:m184d0:61 */
/* Releases the resident resource with state `state` that is not locked and has the oldest use stamp, searching the
   groups that have loaded entries; returns 1 if one was released, 0 if there was none. Used to make room when
   memory runs short. */
#pragma pack(1)
struct entry_evict { unsigned short type:4, locked:1, unk_bits5:3, unk_byte1:8; unsigned char state; unsigned short last_used; int data; };
/* @fragment CODE2:m3e340:65 */

#pragma pack(1)
/* @fragment CODE1:m184d0:62 CODE2:m3e340:66 */
#pragma pack()
/* @fragment CODE1:m184d0:63 */
struct group_evict { int fh; int loaded_count; int count; struct entry_evict *entries; };
#define EV_GROUP(g) (((struct group_evict *)g_res_groups)[g])

int res_evict_lru(int state)
{
    unsigned oldest = 0; int best_group, best_index = -1, index, group;
    for (group = 0; group < g_res_group_count; group++) {
        if (EV_GROUP(group).loaded_count) {
            for (index = 0; index < EV_GROUP(group).count; index++) {
                if (EV_GROUP(group).entries[index].state == state && !EV_GROUP(group).entries[index].locked && (best_index == -1 || EV_GROUP(group).entries[index].last_used < oldest)) {
                    oldest = EV_GROUP(group).entries[index].last_used;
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

extern int g_res_group_count; extern struct RF *g_res_groups;
/* Releases the resident resource with state state that is not locked and has the oldest use stamp, searching the
   groups that have loaded entries; returns 1 if one was released, 0 if there was none.  Used by mem_alloc to make room. */
int res_evict_lru(int state)
{
    unsigned oldest = 0; int group, index, victim = -1, victim_group;
    for (group = 0; group < g_res_group_count; group++) {
        if (g_res_groups[group].loaded_count) {
            for (index = 0; index < g_res_groups[group].count; index++) {
                if (g_res_groups[group].entries[index].state == state && !g_res_groups[group].entries[index].locked && (victim == -1 || g_res_groups[group].entries[index].last_used < oldest)) {
                    oldest = g_res_groups[group].entries[index].last_used;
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

#undef EV_GROUP
#pragma pack()
/* Locks resource `index` of group `group` (it is not released by res_unlock_all_but_font) if it is resident. */
void res_lock(int index, int group) { if ((*(unsigned char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET))[index * RES_ENTRY_SIZE + RES_ENTRY_STATE_OFFSET]) (*(unsigned char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET))[index * RES_ENTRY_SIZE] |= RES_LOCK_BIT; }
/* @fragment CODE2:m3e340:68 */

#pragma pack()

#define E T35_E
#define S T35_S
#define g_res_groups ((struct S *)g_res_groups)
/* res_lock, res_unlock, res_reload_ui_font: set/clear the highlight bit of glyph a in font b, highlight the current glyph (one -oa module: -oe inlines res_lock into res_reload_ui_font) */
struct E { unsigned char flags, unk_01, state, unk_03[6]; };
struct S { int fh, loaded_count, count; struct E *entries; };

/* Locks resource index of group group (it is not released by res_unlock_all_but_font / res_evict_lru) if it is resident. */
void res_lock(int index, int group)
{
    if (g_res_groups[group].entries[index].state) g_res_groups[group].entries[index].flags |= RES_LOCK_BIT;
}
/* @fragment CODE1:m184d0:65 */

/* Unlocks resource `index` of group `group` if it is resident. */
void res_unlock(int index, int group) { if ((*(unsigned char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET))[index * RES_ENTRY_SIZE + RES_ENTRY_STATE_OFFSET]) (*(unsigned char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET))[index * RES_ENTRY_SIZE] &= ~RES_LOCK_BIT; }
/* @fragment CODE2:m3e340:69 */

/* Unlocks resource index of group group if it is resident. */
void res_unlock(int index, int group)
{
    if (g_res_groups[group].entries[index].state) g_res_groups[group].entries[index].flags &= ~RES_LOCK_BIT;
}
/* @fragment CODE1:m184d0:66 */

/* Unlocks every resident resource of every group except the UI font (resource g_ui_font_index in each group). */
extern void res_unlock(int, int); extern int g_res_group_count, g_ui_font_index;
void res_unlock_all_but_font(void) { int group, index; for (group = 0; group < g_res_group_count; group++) for (index = 0; index < *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_COUNT_OFFSET); index++) if (index != g_ui_font_index) res_unlock(index, group); }
/* @fragment CODE2:m3e340:70 */

#undef g_res_groups
#undef E
#undef S
#define g_res_groups ((char *)g_res_groups)

/* Unlocks every resident resource of every group except the UI font (resource g_ui_font_index in each group).
   (-oa module: the two globals are cached in registers and written back at the end.) */
void res_unlock_all_but_font(void)
{
    int index, group;
    for (group = 0; group < g_res_group_count; group++) {
        for (index = 0; index < *(int *)(g_res_groups + group * RES_GROUP_SIZE + 8); index++) {
            if (index != g_ui_font_index) {
                unsigned char *entry = *(unsigned char **)(g_res_groups + group * RES_GROUP_SIZE + 0xc) + index * RES_ENTRY_SIZE;
                if (entry[2]) *entry &= ~RES_LOCK_BIT;
            }
        }
    }
}
/* @fragment CODE1:m184d0:67 */

/* Releases all resources and reloads and locks the UI font (resource g_ui_font_index of group 0). */
extern void res_release_all(void), res_load(int, int), res_lock(int, int); extern int g_ui_font_index;
void res_reload_ui_font(void) { res_release_all(); res_load(g_ui_font_index, 0); res_lock(g_ui_font_index, 0); }
/* @fragment CODE2:m3e340:71 */

#undef g_res_groups

#define g_res_groups ((struct S *)g_res_groups)

/* Releases all resources and reloads and locks the UI font (resource g_ui_font_index of group 0). */
void res_reload_ui_font(void)
{
    res_release_all();
    res_load(g_ui_font_index, 0);
    res_lock(g_ui_font_index, 0);
}
/* @fragment CODE1:m184d0:68 */

/* Returns the data of resource `index` of group `group`, loading it first if needed; 0 if its state is not 1. */
int res_get(int index, int group) { res_load(index, group); if ((*(unsigned char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET))[index * RES_ENTRY_SIZE + RES_ENTRY_STATE_OFFSET] == 1) return *(int *)(*(char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET) + index * RES_ENTRY_SIZE + RES_ENTRY_DATA_OFFSET); return 0; }
/* @fragment CODE2:m3e340:72 */

#undef g_res_groups

#define g_res_groups ((char *)g_res_groups)
 
int *res_get(int a, int b)
{
    unsigned char *p;
    res_load(a, b);
    p = *(unsigned char **)(g_res_groups + b * RES_GROUP_SIZE + 12) + a * RES_ENTRY_SIZE;
    if (p[2] == 1) return *(int **)(p + 5);
    return 0;
}
