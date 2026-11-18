#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct RES g_res_header;
char g_numstr_buf[34];
unsigned char g_pagestack[10];
unsigned g_frame_mark_tick;
/* BSS end */
#include "c2ail.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2snd.h"
#include "c2text.h"
/* System services of the engine: the mouse state accessors, picture drawing helpers, the page stack, frame timing and
   waiting, number-to-string, the RESn resource manager (groups of resource files with a table of 9-byte entries; load
   on demand, lock, evict the least recently used), start-up and shutdown of the devices, the message box, fatal
   errors and the quit key.  Entry points: sys_init, res_load / res_get / res_release / res_lock, sys_wait_ticks,
   ui_msgbox, sys_fatal, sys_poll_quit.
   A resource group is one file RESn: struct RF = file handle, number of loaded entries, entry count, entry table.  A
   table entry (struct RE, 9 bytes) is: type (4 bits, 15 = not read yet), locked bit, state byte (0 not loaded, 1 loaded),
   last-use stamp (ticks / 32) and the data pointer. */
#define RES_ENTRY_SIZE  9
#define RES_GROUP_SIZE  16              /* sizeof(struct RF) */
#define RES_LOCK_BIT    0x10            /* in the first byte of an entry */
#define RES_MAGIC       0x4845          /* "EH", first word of a resource */
#define SYS_QUIT_REQUEST  1             /* bits of g_sys_flags */
#define SYS_QUIT_DISABLED 0x80
#define KEY_ESCAPE 0x1b

/* Returns nonzero if a mouse driver was found (first word of the mouse state record g_mouse_state). */
int mouse_present(void) { return *g_mouse_state; }

/* True when the mouse driver answered the "swift" probe (third word of the mouse state). */
int mouse_is_swift(void) { return g_mouse_state[2] == 1; }

/* Returns the number of mouse buttons (second word of the mouse state), 0 without a mouse. */
int mouse_button_count(void) { if (*g_mouse_state) return g_mouse_state[1]; return 0; }

/* Draws the outline of a w x h rectangle with its top-left corner at (x, y) in colour col (two vertical, two horizontal lines). */
void gfx_draw_frame(int x, int y, int w, int h, unsigned char colour)
{
    gfx_vline(x, y, h, colour);
    if (w > 2) gfx_hline(x + 1, y, w - 2, colour);
    if (w > 1) gfx_vline(x + w - 1, y, h, colour);
    if (w > 2 && h > 1) gfx_hline(x + 1, y + h - 1, w - 2, colour);
}

extern void gfx_remap_sprite(int, int, char *);
/* Remaps every image of the picture (sprite set) picture through remap table number remap (gfx_remap_sprite). */
void gfx_remap_picture(int remap, char *picture)
{
    int i;
    for (i = 0; i < *(unsigned short *)(picture + 2); i++) gfx_remap_sprite(i, remap, picture);
}

extern void gfx_draw_image_clipped(int, int, int, unsigned short *);
/* Draws strips first .. last - 1 of the picture img (last == -1: up to the end; otherwise last counts strips from first) with
   clipping, one below the other: y advances by the picture's width field after each strip. */
void gfx_draw_picture_part_clip(int y, int x, int first, int last, unsigned short *img)
{
    int strip, advance;
    if (last == -1) last = img[1];
    else last += first;
    strip = first;
    advance = img[2];
    for (; strip < last; strip++) {
        gfx_draw_image_clipped(strip, y, x, img);
        y += advance;
    }
}

extern void gfx_draw_picture_part_clip(int y, int x, int first, int last, unsigned short *img);
extern void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img);
#define gfx_draw_picture_part_clip ((void (*)(int, int, int, int, int))gfx_draw_picture_part_clip)
 
/* Draws the whole picture img at (x, y) with clipping (STANDIN: the macro casts the callee to take an int image pointer). */
void gfx_draw_picture_clip(int y, int x, int img) { gfx_draw_picture_part_clip(y, x, 0, -1, img); }

#undef gfx_draw_picture_part_clip
extern void gfx_draw_image(int, int, int, unsigned short *);
/* Like gfx_draw_picture_part_clip, but without clipping and drawing the masked images (gfx_draw_image). */
void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img)
{
    int strip, advance;
    if (last == -1) last = img[1];
    else last += first;
    strip = first;
    advance = img[2];
    for (; strip < last; strip++) {
        gfx_draw_image(strip, y, x, img);
        y += advance;
    }
}

extern void gfx_draw_picture_part_clip(int y, int x, int first, int last, unsigned short *img);
extern void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img);
#define gfx_draw_picture_part ((void (*)(int, int, int, int, int))gfx_draw_picture_part)
 

/* Draws the whole picture img at (x, y) (STANDIN: the macro casts the callee to take an int image pointer). */
void gfx_draw_picture(int y, int x, int img) { gfx_draw_picture_part(y, x, 0, -1, img); }

#undef gfx_draw_picture_part
extern void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img);
extern int *res_get(int a, int b);
#define gfx_draw_picture_part ((void (*)(int, int, int, int, int))gfx_draw_picture_part)
#define res_get ((int (*)(int, int))res_get)
 
/* Draws picture number index of resource group group (made resident by res_get) at (y, x).
   STANDIN: the macros cast res_get and gfx_draw_picture_part to int-typed prototypes. */
/* Returns the data of resource index of group group, loading it first if needed; 0 if its state is not 1. */
void gfx_draw_resource_picture(int y, int x, int index, int group) { int picture = res_get(index, group); gfx_draw_picture_part(y, x, 0, -1, picture); }

#undef gfx_draw_picture_part
#undef res_get
extern void gfx_mirror_sprite(int, char *);
/* Mirrors every image of the picture picture horizontally in place (gfx_mirror_sprite). */
void gfx_mirror_picture(char *picture)
{
    int i;
    for (i = 0; i < *(unsigned short *)(picture + 2); i++) gfx_mirror_sprite(i, picture);
}

/* Flips every image of the picture img (gfx_flip_sprite). */
void gfx_flip_picture(unsigned short *img) { int k; for (k = 0; k < img[1]; k++) gfx_flip_sprite(k, img); }

extern void sys_fatal(char *msg);

/* Selects page as the draw page, remembering the previous one on a 10-deep stack; "Page Stack Overflow" is fatal.
   (The post-increment form of the index compiles like the original under the module's -oa.) */
void pagestack_push(unsigned char page)
{
    if (g_pagestack_depth == 10) sys_fatal("Page Stack Overflow");
    g_pagestack[g_pagestack_depth++] = g_gfx_draw_page;
    gfx_set_draw_page(page);
}

extern void sys_fatal(char *msg);

/* Returns to the draw page that pagestack_push saved; "Page Stack Underflow" is fatal. */
void pagestack_pop(void)
{
    if (g_pagestack_depth == 0) sys_fatal("Page Stack Underflow");
    g_pagestack_depth--;
    gfx_set_draw_page(g_pagestack[g_pagestack_depth]);
}

extern unsigned pf_ticks(void); extern unsigned g_frame_mark_tick;
/* Remembers the current tick as the start of a frame: sys_wait_ticks measures its delay from here. */
void sys_frame_mark(void) { g_frame_mark_tick = pf_ticks(); }

#define pf_ticks ((int (*)(void))pf_ticks)
extern int pf_key_pending(void), pf_key_get(void); extern short *mouse_read_status(void); 

/* Waits until ticks ticks have passed since the last sys_frame_mark (or since now, if none) or until an input event
   asked for by flags (1 key, 2 mouse button; 4 return at once): returns the key code, 0x1f8 + button bits (after waiting for the
   release), 0x1f0 for "return at once", or 0 on timeout.  The frame mark is cleared.  Polls the quit key meanwhile.
   NOTE (original behaviour): flag 4 is cleared before the loop, so the "return at once" result 0x1f0 is never produced.
   STANDIN: the macro casts pf_ticks to return int. */
int sys_wait_ticks(unsigned ticks, int flags)
{
    unsigned deadline; int buttons; short *status;
    if (g_frame_mark_tick) deadline = g_frame_mark_tick + ticks;
    else deadline = ticks + pf_ticks();
    if (flags & 4) flags &= ~4;
    do {
        sys_poll_quit();
        if ((flags & 1) && pf_key_pending()) {
            g_frame_mark_tick = 0;
            return pf_key_get();
        }
        if ((flags & 2) && mouse_present()) {
            status = mouse_read_status();
            if (*status) {
                buttons = *status;
                while (*mouse_read_status()) ;
                g_frame_mark_tick = 0;
                return buttons + 0x1f8;
            }
        }
        if (flags & 4) {
            g_frame_mark_tick = 0;
            return 0x1f0;
        }
    } while (pf_ticks() < deadline);
    g_frame_mark_tick = 0;
    return 0;
}

#undef pf_ticks
extern int sys_wait_ticks(unsigned t, int flags);
void sound(unsigned); void nosound(void); 
/* Sounds the PC speaker at 0x416 Hz for 6 ticks. */
void sys_beep(void) { sound(0x416); sys_wait_ticks(6, 0); nosound(); }

extern char *itoa(int, char *, int);

/* Returns value as a decimal string in a shared buffer (g_numstr_buf, overwritten by the next call). */
char *str_int_to_dec(int value) { itoa(value, g_numstr_buf, 10); return g_numstr_buf; }

extern char *ltoa(long, char *, int);

/* Like str_int_to_dec for a long. */
char *str_long_to_dec(int value) { ltoa(value, g_numstr_buf, 10); return g_numstr_buf; }

/* Returns -1, 0 or 1 by the sign of value. */
int math_sign(int value)
{
    if (value < 0) return -1;
    if (value > 0) return 1;
    return 0;
}

/* Installs the hook that res_load calls with (index, group) before it loads a resource that is not resident. */
void res_set_load_hook(void (*hook)(int, int)) { g_res_load_hook = hook; }

/* Installs the idle / redraw hook that sys_idle and sys_poll_quit call. */
void sys_set_idle_hook(void (*hook)(void)) { g_sys_idle_hook = hook; }

/* Calls the idle hook if one is installed. */
void sys_idle(void) { if (g_sys_idle_hook) g_sys_idle_hook(); }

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
    if (handle == -1) sys_fatal("Cannot Find INFO.DAT, rerun INSTALL.EXE");
    pf_file_read(g_res_path_flags, 13, handle);
    memset(g_res_install_path, 0, 0x50);
    for (k = 0; k < 13; k++) g_res_path_flags[k] -= 0x30;
    pf_file_read(&path_len, 2, handle);
    pf_file_read(g_res_install_path, path_len, handle);
    pf_file_close(handle);
}

extern char *str_int_to_dec(int a);

extern void sys_fatal(char *msg);
#include <string.h>
#define g_res_install_path ((char *)g_res_install_path)
#pragma pack(1)
struct RE { unsigned short type : 4, locked : 1, unk_bits5 : 3, unk_byte1 : 8; unsigned char state; unsigned short last_used; int data; };
#pragma pack()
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
        if ((g_res_groups[i].fh = pf_file_open_read(path)) == -1) sys_fatal("Unable to open resource file");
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

#pragma pack()
#define g_res_groups ((char *)g_res_groups)

/* Returns the total number of resident resources over all groups. */
int res_loaded_count(void)
{
    int group, total = 0;
    for (group = 0; group < g_res_group_count; group++) total += *(int *)(g_res_groups + group * RES_GROUP_SIZE + 4);
    return total;
}

#undef g_res_groups
extern char *str_int_to_dec(int a);

extern void sys_fatal(char *msg);
#include <string.h>
#pragma pack(1)
struct RES { unsigned short magic; unsigned char type; short len; char *data; };
#pragma pack()
extern void pf_file_seek_entry(int, int); extern int pf_file_read(void *, unsigned, int);
extern char *mem_alloc(int);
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
        sys_fatal(buf);
    }
}

#pragma pack()
#define g_res_groups ((char *)g_res_groups)

/* Returns the file handle of resource group group. */
int res_group_file(int group) { return *(int *)(g_res_groups + group * RES_GROUP_SIZE); }

#undef g_res_groups
#define g_res_groups ((char *)g_res_groups)

/* Returns the number of resources in group group. */
int res_group_count(int group) { return *(int *)(g_res_groups + group * RES_GROUP_SIZE + 8); }

#undef g_res_groups
extern char *str_int_to_dec(int a);

extern void res_read_entry(struct RES *r, int pos, int fh, int n);
extern void sys_fatal(char *msg);
#include <string.h>
#define g_res_groups ((struct GRP *)g_res_groups)
#define pf_ticks ((unsigned (*)(void))pf_ticks)
#pragma pack(1)
/* struct RES: defined above */
struct REC { unsigned short type : 4, locked : 1; unsigned char state; unsigned short last_used; void *data; };
#pragma pack()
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
        sys_fatal(buf);
    }
    if (!g_res_groups[grp].entries[idx].state) {
        if (g_res_load_hook) g_res_load_hook(idx, grp);
        res_read_entry(&g_res_header, idx, g_res_groups[grp].fh, grp);
        switch (g_res_header.type) {
        case 1: g_res_groups[grp].entries[idx].data = res_sprite_load(&g_res_header, g_res_groups[grp].fh); break;
        case 2: g_res_groups[grp].entries[idx].data = res_font_load(&g_res_header, g_res_groups[grp].fh); break;
        case 3: g_res_groups[grp].entries[idx].data = snd_music_read_block(&g_res_header, g_res_groups[grp].fh); break;
        case 4: g_res_groups[grp].entries[idx].data = snd_sfx_read_block(&g_res_header, g_res_groups[grp].fh); break;
        case 5: g_res_groups[grp].entries[idx].data = res_load_sound_block(&g_res_header, g_res_groups[grp].fh); break;
        case 6: g_res_groups[grp].entries[idx].data = res_load_packed_blob(&g_res_header, g_res_groups[grp].fh); break;
        case 7: g_res_groups[grp].entries[idx].data = g_res_load_packed_blob_alt(&g_res_header, g_res_groups[grp].fh); break;
        default: sys_fatal("Unknown resource type");
        }
        g_res_groups[grp].entries[idx].state = 1;
        g_res_groups[grp].entries[idx].type = g_res_header.type;
        g_res_groups[grp].entries[idx].locked = 0;
        if (g_res_header.data) mem_free(g_res_header.data);
        g_res_groups[grp].loaded_count++;
    }
    g_res_groups[grp].entries[idx].last_used = pf_ticks() >> 5;
}

#undef g_res_groups
#undef pf_ticks
#pragma pack()
#define g_res_groups ((struct S *)g_res_groups)
#pragma pack(1)
struct E { unsigned short type : 4, locked : 1, unk_bits5 : 11; unsigned char state; unsigned short last_used; int data; };
#pragma pack()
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
    case 3: snd_music_free_block(data); break;
    case 4: snd_sfx_free_block(data); break;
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

#undef g_res_groups
#pragma pack()

#pragma pack(1)
#pragma pack()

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

/* Unlocks resource index of group group if it is resident. */
void res_unlock(int index, int group)
{
    if (g_res_groups[group].entries[index].state) g_res_groups[group].entries[index].flags &= ~RES_LOCK_BIT;
}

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

#undef g_res_groups

#define g_res_groups ((struct S *)g_res_groups)

/* Releases all resources and reloads and locks the UI font (resource g_ui_font_index of group 0). */
void res_reload_ui_font(void)
{
    res_release_all();
    res_load(g_ui_font_index, 0);
    res_lock(g_ui_font_index, 0);
}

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

#undef g_res_groups

#include <dos.h>
#include <conio.h>
#include <string.h>
#include <stdlib.h>
#define res_open_files ((void (*)(int, int))res_open_files)
#define pf_file_read ((void (*)(void *, int, int))pf_file_read)
extern unsigned g_dos_error_code; extern short g_gfx_unknown_182; extern unsigned char g_gfx_msgbox_rows, g_gfx_flag68, g_gfx_mode; extern int g_ui_font_index; extern short *g_mouse_state; extern int _argc; extern char **_argv;
extern char *g_cfg;
extern unsigned short rng_seed_from_ticks(unsigned short); extern void irq_install(void), pf_file_close(int), snd_sfx_init(char *, int, int, int, int), snd_music_init(char *, int, int, int, int), mouse_set_range_x(int, int), mouse_set_range_y(int, int);
extern void *mem_alloc(int); extern int pf_file_open_read(char *); extern short *mouse_reset(void);
/* word at byte offset o of the configuration block (view used by sys_init) */
#define SW(o) (*(short *)(config + (o)))
/* DOS critical-error (_harderr) handler: remembers the error code in g_dos_error_code and ignores the error (returns 0). */
int __far sys_critical_error_handler(unsigned deverr, unsigned errcode, unsigned __far *devhdr)
{
    g_dos_error_code = errcode;
    return 0;
}

extern unsigned g_dos_error_code; extern short g_gfx_unknown_182; extern unsigned char g_gfx_msgbox_rows, g_gfx_flag68, g_gfx_mode; extern int g_ui_font_index; extern short *g_mouse_state; extern int _argc; extern char **_argv;
extern char *g_cfg;
extern unsigned short rng_seed_from_ticks(unsigned short); extern void irq_install(void), pf_file_close(int), snd_sfx_init(char *, int, int, int, int), snd_music_init(char *, int, int, int, int), mouse_set_range_x(int, int), mouse_set_range_y(int, int);
extern void *mem_alloc(int); extern int pf_file_open_read(char *); extern short *mouse_reset(void);

/* Game start-up: sets the screen defaults, installs the critical-error handler and the keyboard / timer interrupts,
   seeds the random generator, finds the configuration block (a block passed by the launcher as a decimal address on the
   command line, else an empty 0x100-byte block; the sound configuration is read from sound.cfg when the launcher
   gave none), resets the mouse (range 0 .. 0x27e by 0 .. 0xc7), initialises the music and sound-effect drivers unless
   the device code at +8 is 0x71 (none), and opens the resource files res_name0.. (res_count of them) when res_name is not 0. */
void sys_init(int res_name, int res_count)
{
    char *config; int handle;
    g_gfx_unknown_182 = 0x182;
    g_gfx_msgbox_rows = 0xc;
    g_gfx_flag68 = 1;
    g_gfx_mode = 0xff;
    g_ui_font_index = -1;
    _harderr(sys_critical_error_handler);
    irq_install();
    rng_seed_from_ticks(0);
    if (_argc != 2) {
        g_cfg = mem_alloc(0x100);
        memset(g_cfg, 0, 0x100);
    } else g_cfg = (char *)atoi(_argv[1]);
    if (!g_cfg[0x64]) {
        handle = pf_file_open_read("sound.cfg");
        pf_file_read(g_cfg, 0x3b, handle);
        pf_file_close(handle);
        g_cfg[0x64] = 1;
        g_cfg[0x66] = 1;
    }
    g_mouse_state = mouse_reset();
    config = g_cfg;
    if (SW(8) != 0x71) {
        if (SW(8) == 0x79) {
            outp(SW(0xa) + 4, 0x83);
            outp(SW(0xa) + 5, 0xb);
        }
        if (SW(0x14)) snd_sfx_init(config + 0x24, SW(0xa), SW(0xc), SW(0xe), SW(0x10));
        snd_music_init(config + 0x16, SW(0), SW(2), SW(4), SW(6));
    }
    mouse_set_range_x(0, 0x27e);
    mouse_set_range_y(0, 0xc7);
    if (res_name) res_open_files(res_name, res_count);
}

#undef res_open_files
#undef pf_file_read
#undef SW

#pragma pack(1)
#pragma pack()

extern int g_ui_font_index; extern char *g_game_title; extern struct RF *g_res_groups; extern unsigned char g_msgbox_colour;
/* Selects the UI font (resource font_index of group 0, locked while in use; the previous one is unlocked), the game title
   shown in the quit prompt and the colour of message boxes. */
void ui_set_msgbox_style(char *title, int font_index, char colour)
{
    if (g_ui_font_index != -1) { if (g_res_groups->entries[g_ui_font_index].state) g_res_groups->entries[g_ui_font_index].locked = 0; }
    g_ui_font_index = font_index;
    res_load(font_index, 0);
    if (g_res_groups->entries[g_ui_font_index].state) g_res_groups->entries[g_ui_font_index].locked = 1;
    g_game_title = title;
    g_msgbox_colour = colour;
}

#pragma pack()

#include "snd.h"
extern short *mouse_reset(void); extern void snd_music_shutdown(void), snd_sfx_shutdown(void), irq_restore(void);
extern int g_snd_music_ready, g_snd_sfx_ready; extern struct RF *g_res_groups; extern char *g_cfg;
/* Shuts the devices down: mouse driver reset, music, sound effects and the AIL system (unless the sound device code is 0x71), closes the resource files and restores the interrupts. */
void sys_shutdown_devices(void)
{
    int sound_active; char *config;
    mouse_reset();
    config = g_cfg;
    sound_active = g_snd_music_ready | g_snd_sfx_ready;
    if (*(short *)(config + 8) != 0x71) {
        snd_music_shutdown();
        if (*(short *)(config + 0x14)) snd_sfx_shutdown();
        if (sound_active) ail_shutdown(0);
    }
    if (g_res_groups) res_close_files();
    irq_restore();
}

extern int ui_msgbox(char *msg, int mode);
#include <string.h>
extern void app_exit_hook(void); void exit(int);

extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;

/* Calls the application exit hook and exits with code. */
void sys_exit(int code) { app_exit_hook(); exit(code); }

extern void app_exit_hook(void); void exit(int);

extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;

/* Switches the display back to text mode and shuts the devices down; with quit set also exits with code 1.
   (sys_poll_quit calls this with quit = 1; the compiler expands sys_exit inside it.) */
void sys_shutdown(int quit)
{
    gfx_set_mode(0xff);
    sys_shutdown_devices();
    if (quit) sys_exit(1);
}

extern int ui_msgbox(char *msg, int mode);
 extern void gfx_set_mode(int), pf_dos_print(char *), app_exit_hook(void); void exit(int);
extern int g_ui_font_index; extern unsigned char g_sys_flags;
/* Fatal error: shows msg in the game's own message box when the UI font is available and the quit key is enabled, else
   restores text mode, shuts the devices down, prints msg in DOS text and exits with code 1 (after the box a key 'T' also prints it). */
void sys_fatal(char *msg)
{
    int key;
    if (g_ui_font_index != -1 && !(g_sys_flags & SYS_QUIT_DISABLED)) {
        key = ui_msgbox(msg, 0);
        gfx_set_mode(0xff);
        sys_shutdown_devices();
        if (key == 0x54) pf_dos_print(msg);
    } else {
        gfx_set_mode(0xff);
        sys_shutdown_devices();
        pf_dos_print(msg);
    }
    app_exit_hook();
    exit(1);
}

extern int sys_wait_ticks(unsigned t, int flags);
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
extern void pf_dos_print(char *), gfx_get_block(void *, int, int, int, int), text_draw_string(char *, int), gfx_put_block(void *, int, int, int, int);
extern int text_get_row(void), text_get_col(void), text_width(char *, int), pf_key_get(void); extern void *mem_alloc(int);
extern unsigned char g_gfx_mode, g_gfx_draw_page, g_gfx_show_page, g_gfx_msgbox_rows, g_msgbox_colour; extern int g_ui_font_index; extern short g_gfx_split_row;
/* Message box: saves the top strip of the screen (g_gfx_msgbox_rows rows), draws msg centred in a shaded band in the UI
   font, then waits according to mode: more than 1 = that many ticks; 1 = a Y / N answer (S counts as Y); 0 = space or
   T.  Restores the strip, the draw page, the text position and the split row, and returns the key (0 for a timed box).  Without graphics
   (video mode 0xff) prints msg in text mode and returns 0.
   STANDIN: the declaration order of the locals was fitted to the original frame slots under -oa. */
int ui_msgbox(char *msg, int mode)
{
    int saved_col; unsigned char saved_page; int saved_row; int key, width, row, max_split_row; unsigned char saved_split_row; void *saved_pixels;
    if (g_gfx_mode != 0xff) {
    saved_split_row = 0xff;
    saved_page = g_gfx_draw_page;
    saved_row = text_get_row();
    saved_col = text_get_col();
    width = 0x140;
    if (g_gfx_mode != 5 && g_gfx_draw_page != g_gfx_show_page) gfx_set_draw_page(g_gfx_show_page);
    else if (g_gfx_mode == 5) {
        gfx_set_draw_page(0);
        width -= 8;
    }
    saved_pixels = mem_alloc(g_gfx_msgbox_rows * 0x140);
    width--;
    gfx_get_block(saved_pixels, 0, 0, g_gfx_msgbox_rows, 0x140);
    for (row = 0; row < g_gfx_msgbox_rows; row++) pf_video_draw_line(row, 0, row, width, g_msgbox_colour - row);
    if (g_ui_font_index != -1 && msg) {
        text_set_pos(0, 0xa0 - text_width(msg, g_ui_font_index) / 2);
        text_draw_string(msg, g_ui_font_index);
    }
    if (g_gfx_mode == 5 && g_gfx_show_page) {
        saved_split_row = g_gfx_split_row;
        max_split_row = 0xc8 - g_gfx_msgbox_rows;
        if (g_gfx_split_row > max_split_row) pf_video_set_split_row(max_split_row);
    }
    if (mode > 1) sys_wait_ticks(mode, 0);
    else if (mode == 1) {
        do key = pf_key_get(); while (key != 0x4e && key != 0x59 && key != 0x53);
        if (key == 0x53) key = 0x59;
    } else {
        do key = pf_key_get(); while (key != 0x20 && key != 0x54);
    }
    gfx_put_block(saved_pixels, 0, 0, g_gfx_msgbox_rows, 0x140);
    mem_free(saved_pixels);
    gfx_set_draw_page(saved_page);
    text_set_pos(saved_row, saved_col);
    if (g_gfx_mode == 5 && saved_split_row != 0xff && g_gfx_show_page) pf_video_set_split_row(saved_split_row);
    return key;
    }
    pf_dos_print(msg);
    return 0;
}

#undef gfx_set_draw_page

/* Disables the quit key (bit 7 of g_sys_flags). */
void sys_quit_disable(void) { g_sys_flags |= SYS_QUIT_DISABLED; }

/* Enables the quit key again (clears bit 7 of g_sys_flags; 0x7f is the complement of SYS_QUIT_DISABLED). */
void sys_quit_enable(void) { g_sys_flags &= 0x7f; }

/* True while the quit key is enabled. */
int sys_quit_enabled(void) { return (g_sys_flags & SYS_QUIT_DISABLED) == 0; }

extern int ui_msgbox(char *msg, int mode);
extern void app_exit_hook(void); void exit(int);

extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;

void sys_poll_quit(void);
/* Requests quitting (as the Alt+Q hot key does) and polls at once. */
void sys_request_quit(void) { g_sys_flags |= SYS_QUIT_REQUEST; sys_poll_quit(); }

extern void app_exit_hook(void); void exit(int);

extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;

/* Polls the system: runs the idle hook and, when a quit request is pending, not disabled and no prompt is open, asks
   "Quit <game title> (Y/N) ?" in a message box; on Y shuts down and exits.  Called from every wait loop. */
void sys_poll_quit(void)
{
    char buf[80];
    if (g_sys_idle_hook) g_sys_idle_hook();
    if (g_sys_flags && !(g_sys_flags & SYS_QUIT_DISABLED) && !g_sys_quit_prompt_busy) {
        g_sys_quit_prompt_busy = 1;
        g_sys_flags = 0;
        strcpy(buf, "Quit ");
        if (g_game_title) strcat(buf, g_game_title);
        strcat(buf, " (Y/N) ?");
        if (ui_msgbox(buf, 1) == 'Y') sys_shutdown(1);
        g_sys_quit_prompt_busy = 0;
        g_sys_flags = 0;
    }
}

short *g_mouse_state = 0;
char *g_cfg = 0;
unsigned char g_res_path_flags[13] = { 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 1 };
unsigned char g_res_install_path[80] = { 0 };
unsigned char g_sys_flags = 0;
unsigned char g_sys_quit_prompt_busy = 0;
unsigned char g_sys_pad_f0b3[1] = { 0 };   /* bytes before the next name STANDIN: filler bytes that exist only to reproduce the data image */
int g_res_group_count = 0;
struct RF *g_res_groups = 0;
char *g_game_title = 0;
int g_ui_font_index = -1;
unsigned char g_msgbox_colour = 0;
unsigned char g_sys_pad_f0c5[3] = { 0, 0, 0x5f };   /* bytes before the next name STANDIN: filler bytes that exist only to reproduce the data image */
void (*g_sys_idle_hook)(void) = 0;
void (*g_res_load_hook)(int, int) = 0;
unsigned char g_pagestack_depth = 0;
