/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
char g_numstr_buf[34];
unsigned char g_pagestack[10];
int g_frame_mark_tick;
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
/* System services of the title / character creation program (the CODE.1 copy of the engine module that CODE.2
   has too): the mouse state accessors, picture drawing helpers, the page stack, frame timing and waiting,
   number-to-string, the RESn resource manager (groups of resource files with a table of 9-byte entries; load on
   demand, lock, evict the least recently used), start-up and shutdown of the devices, the message box, fatal
   errors and the quit key.
   Entry points: sys_init, res_load / res_get / res_release / res_lock, sys_wait_ticks, ui_msgbox, sys_fatal,
   sys_poll_quit.
   A resource group is one file RESn: struct res_group = file handle, number of loaded entries, entry count,
   entry table. A table entry (9 bytes) is: type (4 bits, 15 = not read yet), locked bit, state byte (0 not
   loaded, 1 loaded), last-use stamp (ticks / 32) and the data pointer. The functions below view the group table
   through their own structs of this layout (group_* / entry_*), because the original code generation depends on
   the exact member types they were written with. */
#include "vmode.h"
/* Views of the members of g_vmode (the object itself is the record). */
#define g_vmode_mode (g_vmode.mode)
#define g_vmode_msgbox_rows (g_vmode.msgbox_rows)      /* height of the message box strip in rows (MSGBOX_ROWS) */
#define g_vmode_rows (g_vmode.rows)
#define g_vmode_split_row (g_vmode.split_row)    /* split row (0xff: none) */
#define g_vmode_draw_page (g_vmode.draw_page)
#define g_vmode_show_page (g_vmode.show_page)
#define g_vmode_feb (g_vmode.unk_eb)    /* unknown, set to 0x182 at start-up */
#define g_vmode_f400 (g_vmode.unk_400)  /* unknown, set to 1 at start-up */
#define RES_ENTRY_SIZE 9                /* bytes per resource table entry */
#define RES_GROUP_SIZE 16               /* sizeof(struct res_group) */
#define RES_GROUP_LOADED_OFFSET 4       /* offsets of the members of a group record */
#define RES_GROUP_COUNT_OFFSET 8
#define RES_GROUP_ENTRIES_OFFSET 12
#define RES_ENTRY_STATE_OFFSET 2        /* offsets inside an entry: first byte holds type and lock bit */
#define RES_ENTRY_DATA_OFFSET 5
#define RES_LOCK_BIT 0x10               /* in the first byte of an entry */
#define RES_MAGIC 0x4845                /* "EH", first word of a resource */
#define RES_FILE_COUNT 13               /* INFO.DAT: one flag character per resource file */
#define RES_INSTALL_PATH_SIZE 0x50
#define RES_STAMP_SHIFT 5               /* use stamps are ticks / 32 */
#define RES_TYPE_SPRITE_SET 1           /* resource types, as read by res_load */
#define RES_TYPE_FONT 2
#define RES_TYPE_MUSIC 3
#define RES_TYPE_SFX 4
#define RES_TYPE_SOUND 5
#define RES_TYPE_BLOB6 6                /* packed blobs (two flavours) */
#define RES_TYPE_BLOB7 7
#define SYS_FLAG_QUIT 1                 /* bits of g_sys_flags: quit requested (Alt-Q) */
#define SYS_FLAG_ESC 2                  /* Esc pressed */
#define SYS_QUIT_DISABLED 0x80          /* quit key disabled */
#define WAIT_KEY 1                      /* flags of sys_wait_ticks */
#define WAIT_MOUSE 2
#define WAIT_RETURN 4
#define VMODE_TEXT 0xff                 /* g_vmode_mode value: text mode */
#define MSGBOX_ROWS 0xc
#define SCREEN_ROWS 0xc8                /* extent of the first coordinate (200) */
#define SCREEN_COLS 0x140               /* extent of the second coordinate (320) */
#define SCREEN_COLS_HALF 0xa0
#define CONFIG_SIZE 0x100               /* the configuration block (sound setup) */
#define SOUND_CFG_SIZE 0x3b             /* bytes read from sound.cfg */
#define CONFIG_LOADED_FLAG 0x64         /* config bytes set once sound.cfg has been read */
#define CONFIG_FLAG_66 0x66
#define CONFIG_NO_DEVICE 0x71           /* music device code: no sound hardware */
#define MOUSE_X_MAX 0x27e
#define MOUSE_Y_MAX 0xc7
#define PAGE_STACK_SIZE 10
#include <i86.h>
#include <stdlib.h>
extern int FUN_0001d2ad(char *);   /* a platform routine that no code calls; declared here only so that the symbol database has a declaration for it */
/* Returns nonzero if a mouse driver was found (first word of the mouse state record g_mouse_state). */
int mouse_present(void) { return *g_mouse_state; }

/* True when the mouse driver answered the "swift" probe (third word of the mouse state). */
int mouse_is_swift(void) { return g_mouse_state[2] == 1; }

/* Returns the number of mouse buttons (second word of the mouse state), 0 without a mouse. */
int mouse_button_count(void) { if (*g_mouse_state) return g_mouse_state[1]; return 0; }

/* Draws the outline of a w x h rectangle with its top-left corner at (x, y) in colour col (two vertical, two horizontal lines). */
#include "records.h"

extern void gfx_vline(int, int, int, int), gfx_hline(int, int, int, int);
void gfx_draw_frame(int x, int y, int w, int h, unsigned char col) { gfx_vline(x, y, h, col); if (w > 2) gfx_hline(x + 1, y, w - 2, col); if (w > 1) gfx_vline(x + w - 1, y, h, col); if (w > 2 && h > 1) gfx_hline(x + 1, y + h - 1, w - 2, col); }

/* Header of a picture (sprite set): total size, number of images, advance between images. */
struct picture_header { short size; unsigned short count; };
extern void gfx_mirror_sprite(int, struct picture_header *), gfx_flip_sprite(int, struct picture_header *), gfx_remap_sprite(int, int, struct picture_header *);
/* Remaps every image of the picture through remap table number `remap` (gfx_remap_sprite). */
void gfx_remap_picture(int remap, struct picture_header *picture) { int i; for (i = 0; i < picture->count; i++) gfx_remap_sprite(i, remap, picture); }

/* Draws images first .. first + count - 1 of the picture img with clipping (count == -1: up to the end), one after
   the other: the first coordinate advances by the picture's width field after each image. */
extern void gfx_draw_image_clipped(int, int, int, unsigned short *);
void gfx_draw_picture_part_clip(int y, int x, int first, int count, unsigned short *img)
{
    int k, advance;
    if (count == -1) count = img[1];
    else count += first;
    k = first;
    advance = img[2];
    for (; k < count; k++, y += advance) gfx_draw_image_clipped(k, y, x, img);
}

/* Draws the whole picture img at (y, x) with clipping. STANDIN: img is declared int, as the original passes it. */
void gfx_draw_picture_clip(int y, int x, int img) { gfx_draw_picture_part_clip(y, x, 0, -1, img); }

/* Like gfx_draw_picture_part_clip, but without clipping (gfx_draw_image). */
void gfx_draw_picture_part(int y, int x, int first, int count, unsigned short *img) { int k, advance; if (count == -1) count = img[1]; else count += first; for (k = first, advance = img[2]; k < count; k++, y += advance) gfx_draw_image(k, y, x, (int)img); }

/* Draws the whole picture img at (y, x). STANDIN: img is declared int, as the original passes it. */
void gfx_draw_picture(int y, int x, int img) { gfx_draw_picture_part(y, x, 0, -1, img); }

/* Draws picture `index` of resource group `group` (made resident by res_get) at (y, x). */
void gfx_draw_resource_picture(int y, int x, int index, int group) { gfx_draw_picture_part(y, x, 0, -1, res_get(index, group)); }

/* Mirrors every image of the picture horizontally in place (gfx_mirror_sprite). */
void gfx_mirror_picture(struct picture_header *picture) { int i; for (i = 0; i < picture->count; i++) gfx_mirror_sprite(i, picture); }

/* Flips every image of the picture (gfx_flip_sprite). */
void gfx_flip_picture(struct picture_header *picture) { int i; for (i = 0; i < picture->count; i++) gfx_flip_sprite(i, picture); }

/* Selects `page` as the draw page, remembering the previous one on a 10-deep stack; "Page Stack Overflow" is fatal. */
extern void sys_fatal(char *), gfx_set_draw_page(int); extern unsigned char g_pagestack_depth, g_pagestack[];
void pagestack_push(unsigned char page) { if (g_pagestack_depth == PAGE_STACK_SIZE) sys_fatal("Page Stack Overflow"); g_pagestack[g_pagestack_depth++] = g_vmode_draw_page; gfx_set_draw_page(page); }

/* Returns to the draw page that pagestack_push saved; "Page Stack Underflow" is fatal. */
void pagestack_pop(void) { if (!g_pagestack_depth) sys_fatal("Page Stack Underflow"); g_pagestack_depth--; gfx_set_draw_page(g_pagestack[g_pagestack_depth]); }

/* Remembers the current tick as the start of a frame: sys_wait_ticks measures its delay from here. */
extern unsigned pf_ticks(void); extern int g_frame_mark_tick;
void sys_frame_mark(void) { g_frame_mark_tick = pf_ticks(); }

/* Waits until `ticks` ticks have passed since the last sys_frame_mark (or since now, if none) or until an input event
   asked for by `flags` (WAIT_KEY, WAIT_MOUSE button; WAIT_RETURN return at once): returns the key code, 0x1f8 + button
   bits (after waiting for the release), 0x1f0 for "return at once", or 0 on timeout. The frame mark is cleared.
   Polls the quit key meanwhile.
   NOTE (original behaviour): WAIT_RETURN is cleared before the loop, so the "return at once" result 0x1f0 is never produced.
   STANDIN: the frame mark is an int that is read and cleared through unsigned views, as in the original. */
extern void sys_poll_quit(void); extern int pf_key_pending(void), pf_key_get(void), mouse_present(void); extern short *mouse_read_status(void);

int sys_wait_ticks(int ticks, int flags) { unsigned deadline; short *status; int buttons; if (((unsigned)g_frame_mark_tick)) deadline = ((unsigned)g_frame_mark_tick) + ticks; else deadline = ticks + pf_ticks(); if (flags & WAIT_RETURN) flags &= ~WAIT_RETURN; do { sys_poll_quit(); if ((flags & WAIT_KEY) && pf_key_pending()) { (*(unsigned *)&g_frame_mark_tick) = 0; return pf_key_get(); } if ((flags & WAIT_MOUSE) && mouse_present() && *(status = mouse_read_status())) { buttons = *status; while (*mouse_read_status()) ; (*(unsigned *)&g_frame_mark_tick) = 0; return buttons + 0x1f8; } if (flags & WAIT_RETURN) { (*(unsigned *)&g_frame_mark_tick) = 0; return 0x1f0; } } while (pf_ticks() < deadline); (*(unsigned *)&g_frame_mark_tick) = 0; return 0; }

#include <i86.h>
struct res_group { int fh, loaded_count, count; void *entries; };
extern int g_res_group_count; extern struct res_group *g_res_groups;
/* Sounds the PC speaker at 0x416 Hz for 6 ticks. */
void sys_beep(void) { sound(0x416); sys_wait_ticks(6, 0); nosound(); }

/* Returns value as a decimal string in a shared buffer (g_numstr_buf, overwritten by the next call). */
char *str_int_to_dec(int value) { itoa(value, g_numstr_buf, 10); return g_numstr_buf; }

/* Like str_int_to_dec for a long. */
char *str_long_to_dec(int value) { ltoa(value, g_numstr_buf, 10); return g_numstr_buf; }

/* Returns -1, 0 or 1 by the sign of value. */
int math_sign(int value) { if (value < 0) return -1; if (value > 0) return 1; return 0; }

/* Installs the hook that res_load calls with (index, group) before it loads a resource that is not resident.
   (The hook objects hold function addresses as ints.) */
extern unsigned char g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
void res_set_load_hook(int hook) { g_res_load_hook = hook; }

/* Installs the idle / redraw hook that sys_idle and sys_poll_quit call. */
void sys_set_idle_hook(int hook) { g_sys_idle_hook = hook; }

/* Calls the idle hook if one is installed. */
void sys_idle(void) { if (((void (*)(void))g_sys_idle_hook)) (*((void (*)(void))g_sys_idle_hook))(); }

/* Reads INFO.DAT (written by the installer): 13 flag characters ('0' / '1': whether resource file n is on the
   install path) and the install path string. A missing file is fatal.
   STANDIN: path_len is volatile, only to reproduce the original code generation. */
void *memset(void *, int, unsigned); extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void sys_fatal(char *), pf_file_close(int); extern unsigned char g_res_path_flags[], g_res_install_path[];
void res_read_info(void) { int handle, k; volatile short path_len; handle = pf_file_open_read("INFO.DAT"); if (handle == -1) sys_fatal("Cannot Find INFO.DAT, rerun INSTALL.EXE"); pf_file_read(g_res_path_flags, RES_FILE_COUNT, handle); memset(g_res_install_path, 0, RES_INSTALL_PATH_SIZE); for (k = 0; k < RES_FILE_COUNT; k++) g_res_path_flags[k] -= 0x30; pf_file_read((void *)&path_len, 2, handle); pf_file_read(g_res_install_path, path_len, handle); pf_file_close(handle); }

/* Opens the group_count resource files base0 .. base(group_count-1) (the install path is put in front for those
   flagged in g_res_path_flags), reads each file's entry count and allocates its entry table of 9-byte entries, all
   marked "not read yet" (type 15, state 0, unlocked). Reads INFO.DAT first. An unopenable file is fatal. */
char *strcpy(char *, const char *);
char *strcat(char *, const char *);
#pragma pack(1)
struct entry_open { unsigned short type:4, locked:1, unk_bits5:3, unk_byte1:8; unsigned char state; short last_used; int data; };
#pragma pack()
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
        if ((GROUPS[k].fh = pf_file_open_read(path)) == -1) sys_fatal("Unable to open resource file");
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
#undef GROUPS

#pragma pack()
/* Unlocks and releases every resource of every group (res_unlock, res_release). */
extern void res_unlock(int, int), res_release(int, int); extern int g_res_group_count;
void res_release_all(void) { int index, group; for (group = 0; group < g_res_group_count; group++) for (index = 0; index < *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_COUNT_OFFSET); index++) { res_unlock(index, group); res_release(index, group); } }

/* Sets the last-use stamp of every loaded resource to stamp / 32 (so that the aging of the cache restarts). */
#pragma pack(1)
struct entry_stamp { unsigned char type_bits, unk_1, state; unsigned short last_used; int data; };
#pragma pack()
struct group_stamp { int fh, loaded_count, count; struct entry_stamp *entries; };
void res_stamp_loaded(unsigned stamp) { int group, index; stamp >>= RES_STAMP_SHIFT; for (group = 0; group < g_res_group_count; group++) for (index = 0; index < ((struct group_stamp *)g_res_groups)[group].count; index++) if (((struct group_stamp *)g_res_groups)[group].entries[index].state) ((struct group_stamp *)g_res_groups)[group].entries[index].last_used = stamp; }

#pragma pack()
/* Releases all resources, closes the resource files and frees the group and entry tables. */
extern void res_release_all(void), pf_file_close(int), mem_free(void *); extern int g_res_group_count;
void res_close_files(void) { int group; res_release_all(); for (group = 0; group < g_res_group_count; group++) { if (*(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE)) { pf_file_close(*(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE)); *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE) = 0; *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_COUNT_OFFSET) = 0; } if (*(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET)) { mem_free(*(void **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET)); *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET) = 0; } } mem_free(((char *)g_res_groups)); g_res_groups = 0; }

#include <i86.h>
/* Returns the total number of resident resources over all groups. */
int res_loaded_count(void) { int group, total; for (group = 0, total = 0; group < g_res_group_count; group++) total += g_res_groups[group].loaded_count; return total; }

/* Reads resource number `index` of group `group` (file handle fd) into res: seeks to its offset-table entry, reads
   the 5-byte header (magic "EH", type, length) and the data into a new buffer (res->data, 0 when empty). A wrong
   magic is fatal: "Attempt to load non-resource file: <index>/<group>".
   STANDIN: the data is read through the data pointer fetched at its raw offset (+5), as the original does. */
#include <string.h>
#pragma pack(1)
struct res_header { unsigned short magic; unsigned char type; short len; char *data; };
#pragma pack()
extern void pf_file_seek_entry(int, int), sys_fatal(char *); extern int pf_file_read(void *, unsigned, int);
extern char *mem_alloc(int);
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
        sys_fatal(buf);
    }
}

#pragma pack()
/* Returns the file handle of resource group `group`. */
int res_group_file(int group) { return *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE); }

/* Returns the number of resources in group `group`. */
struct group_count_view { int fh, loaded_count, count; unsigned char *entries; };

int res_group_count(int group) { return ((struct group_count_view *)((char *)g_res_groups))[group].count; }

/* Makes resource `index` of group `group` resident (no-op when it is): calls the load hook, reads the entry, builds
   the object by type (1 sprite set, 2 font, 3 music block, 4 sound-effect block, 5 sound block, 6 / 7 packed blob),
   records its type, marks it loaded and unlocked and frees the raw data. The use stamp (ticks / 32) is updated in
   every case. An index out of range or an unknown type is fatal. */
#include <string.h>
#pragma pack(1)
struct entry_load { unsigned short type : 4, locked : 1; unsigned char state; unsigned short last_used; void *data; };
#pragma pack()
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
        sys_fatal(buf);
    }
    if (!LOAD_ENTRY(group, index).state) {
        if (((void (*)(int, int))g_res_load_hook)) ((void (*)(int, int))g_res_load_hook)(index, group);
        res_read_entry(&header, index, LOAD_GROUP(group).fh, group);
        switch (header.type) {
        case RES_TYPE_SPRITE_SET: LOAD_ENTRY(group, index).data = res_sprite_load(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_FONT: LOAD_ENTRY(group, index).data = res_font_load(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_MUSIC: LOAD_ENTRY(group, index).data = snd_music_read_block(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_SFX: LOAD_ENTRY(group, index).data = snd_sfx_read_block(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_SOUND: LOAD_ENTRY(group, index).data = res_load_sound_block(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_BLOB6: LOAD_ENTRY(group, index).data = res_load_packed_blob(&header, LOAD_GROUP(group).fh); break;
        case RES_TYPE_BLOB7: LOAD_ENTRY(group, index).data = res_load_packed_blob_t7(&header, LOAD_GROUP(group).fh); break;
        default: sys_fatal("Unknown resource type");
        }
        LOAD_ENTRY(group, index).state = 1;
        LOAD_ENTRY(group, index).type = header.type;
        LOAD_ENTRY(group, index).locked = 0;
        if (header.data) mem_free(header.data);
        LOAD_GROUP(group).loaded_count++;
    }
    LOAD_ENTRY(group, index).last_used = pf_ticks() >> RES_STAMP_SHIFT;
}

#undef LOAD_GROUP
#undef LOAD_ENTRY
#pragma pack()
/* Releases resource `index` of group `group`: unless it is locked or not resident, frees what it holds according to
   its type (types 1, 6 and 7 only when the state is 1), clears the entry and counts it out of the group. */
#pragma pack(1)
struct entry_release { unsigned short type : 4, locked : 1, unk_bits5 : 11; unsigned char state; unsigned short last_used; int data; };
#pragma pack()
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
    case RES_TYPE_MUSIC: snd_music_free_block(data); break;
    case RES_TYPE_SFX: snd_sfx_free_block(data); break;
    case RES_TYPE_SOUND: res_free_sound_block(data); break;
    case RES_TYPE_BLOB6: if (REL_ENTRY(group, index).state == 1) res_free_packed_blob_t6(data); break;
    case RES_TYPE_BLOB7: if (REL_ENTRY(group, index).state == 1) res_free_packed_blob(data); break;
    }
    REL_ENTRY(group, index).state = 0;
    REL_ENTRY(group, index).last_used = 0;
    REL_ENTRY(group, index).data = 0;
    ((struct group_release *)g_res_groups)[group].loaded_count--;
}

#undef REL_ENTRY
#pragma pack()
/* Releases the resident resource with state `state` that is not locked and has the oldest use stamp, searching the
   groups that have loaded entries; returns 1 if one was released, 0 if there was none. Used to make room when
   memory runs short. */
#pragma pack(1)
struct entry_evict { unsigned short type:4, locked:1, unk_bits5:3, unk_byte1:8; unsigned char state; unsigned short last_used; int data; };
#pragma pack()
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

#undef EV_GROUP
#pragma pack()
/* Locks resource `index` of group `group` (it is not released by res_unlock_all_but_font) if it is resident. */
void res_lock(int index, int group) { if ((*(unsigned char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET))[index * RES_ENTRY_SIZE + RES_ENTRY_STATE_OFFSET]) (*(unsigned char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET))[index * RES_ENTRY_SIZE] |= RES_LOCK_BIT; }

/* Unlocks resource `index` of group `group` if it is resident. */
void res_unlock(int index, int group) { if ((*(unsigned char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET))[index * RES_ENTRY_SIZE + RES_ENTRY_STATE_OFFSET]) (*(unsigned char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET))[index * RES_ENTRY_SIZE] &= ~RES_LOCK_BIT; }

/* Unlocks every resident resource of every group except the UI font (resource g_ui_font_index in each group). */
extern void res_unlock(int, int); extern int g_res_group_count, g_ui_font_index;
void res_unlock_all_but_font(void) { int group, index; for (group = 0; group < g_res_group_count; group++) for (index = 0; index < *(int *)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_COUNT_OFFSET); index++) if (index != g_ui_font_index) res_unlock(index, group); }

/* Releases all resources and reloads and locks the UI font (resource g_ui_font_index of group 0). */
extern void res_release_all(void), res_load(int, int), res_lock(int, int); extern int g_ui_font_index;
void res_reload_ui_font(void) { res_release_all(); res_load(g_ui_font_index, 0); res_lock(g_ui_font_index, 0); }

/* Returns the data of resource `index` of group `group`, loading it first if needed; 0 if its state is not 1. */
int res_get(int index, int group) { res_load(index, group); if ((*(unsigned char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET))[index * RES_ENTRY_SIZE + RES_ENTRY_STATE_OFFSET] == 1) return *(int *)(*(char **)(((char *)g_res_groups) + group * RES_GROUP_SIZE + RES_GROUP_ENTRIES_OFFSET) + index * RES_ENTRY_SIZE + RES_ENTRY_DATA_OFFSET); return 0; }

/* DOS critical-error (_harderr) handler: remembers the error code in g_dos_error_code (the database name of the 4 byte
   object in front of g_vmode; it is the DOS error code) and ignores the error (returns 0). */
#include <dos.h>
void *memset(void *, int, unsigned);
int atoi(const char *);

extern int _argc; extern char **_argv;
extern unsigned char *g_cfg;
extern void rng_seed_from_ticks(int), snd_sfx_init(void *, int, int, int, int), snd_music_init(void *, int, int, int, int);
extern void *mem_alloc(int);
extern int pf_file_read(void *, unsigned, int), mouse_reset(void);
int __far sys_critical_error_handler(unsigned deverr, unsigned errcode, unsigned __far *devhdr)
{
    g_dos_error_code = errcode;
    return 0;
}

/* Start-up: sets the screen defaults, installs the critical-error handler and the keyboard / timer interrupts, seeds
   the random generator, finds the configuration block (a block passed by the launcher as a decimal address on the
   command line, else an empty 0x100-byte block; the sound configuration is read from sound.cfg when the launcher
   gave none), resets the mouse (range 0 .. 0x27e by 0 .. 0xc7), initialises the music and sound-effect drivers
   unless the device code at +8 is 0x71 (none), and opens the resource files res_name0.. (res_count of them) when
   res_name is not 0.
   Configuration words used: +0 .. +6 music io / irq / dma / drq, +8 music device code, +0x0a .. +0x10 sound-effect
   io / irq / dma / drq, +0x14 sound-effect driver present, +0x16 music driver file name, +0x24 sound-effect driver
   file name; bytes +0x64 / +0x66 are set after sound.cfg was read.
   STANDIN: res_name is declared int (it is a file name pointer) and passed as is. */
void sys_init(int res_name, int res_count)
{
    int fd;
    short *words;
    g_vmode_feb = 0x182;
    g_vmode_msgbox_rows = MSGBOX_ROWS;
    g_vmode_f400 = 1;
    g_vmode_mode = VMODE_TEXT;
    g_ui_font_index = -1;
    _harderr(sys_critical_error_handler);
    irq_install();
    rng_seed_from_ticks(0);
    if (_argc != 2) {
        g_cfg = mem_alloc(CONFIG_SIZE);
        memset(g_cfg, 0, CONFIG_SIZE);
    } else g_cfg = (unsigned char *)atoi(_argv[1]);
    if (!g_cfg[CONFIG_LOADED_FLAG]) {
        fd = pf_file_open_read("sound.cfg");
        pf_file_read(g_cfg, SOUND_CFG_SIZE, fd);
        pf_file_close(fd);
        g_cfg[CONFIG_LOADED_FLAG] = 1;
        g_cfg[CONFIG_FLAG_66] = 1;
    }
    g_mouse_state = mouse_reset();
    words = (short *)g_cfg;
    if (words[4] != CONFIG_NO_DEVICE) {
        if (words[10]) snd_sfx_init(words + 0x12, words[5], words[6], words[7], words[8]);
        snd_music_init((char *)words + 0x16, words[0], words[1], words[2], words[3]);
    }
    mouse_set_range_x(0, MOUSE_X_MAX);
    mouse_set_range_y(0, MOUSE_Y_MAX);
    if (res_name) res_open_files(res_name, res_count);
}

/* Selects the UI font (resource `font_index` of group 0, locked while in use; the previous one is unlocked), the game
   title shown in the quit prompt and the colour of message boxes. */
extern void res_unlock(int, int), res_load(int, int), res_lock(int, int); extern int g_ui_font_index, g_game_title; extern unsigned char g_msgbox_colour;
void ui_set_msgbox_style(int title, int font_index, unsigned char colour) { if (g_ui_font_index != -1) res_unlock(g_ui_font_index, 0); g_ui_font_index = font_index; res_load(g_ui_font_index, 0); res_lock(g_ui_font_index, 0); g_game_title = title; g_msgbox_colour = colour; }

/* Shuts the devices down: mouse driver reset, music, sound effects and the AIL system (unless the sound device code is
   0x71), closes the resource files and restores the interrupts. */
extern void mouse_reset(void), snd_music_shutdown(void), snd_sfx_shutdown(void), ail_shutdown(int), res_close_files(void), irq_restore(void); extern char *g_cfg; extern int g_snd_music_ready, g_snd_sfx_ready;
void sys_shutdown_devices(void) { char *config; int sound_active; mouse_reset(); config = g_cfg; sound_active = g_snd_music_ready | g_snd_sfx_ready; if (*(short *)(config + 8) != CONFIG_NO_DEVICE) { snd_music_shutdown(); if (*(short *)(config + 0x14)) snd_sfx_shutdown(); if (sound_active) ail_shutdown(0); } if (((int)g_res_groups)) res_close_files(); irq_restore(); }

/* Calls the application exit hook and exits with `code`. */
void sys_exit(int code)
{
    app_exit_hook();
    exit(code);
}

/* Switches the display back to text mode and shuts the devices down; with `quit` set also exits with code 1. */
void sys_shutdown(int quit) { gfx_set_mode(VMODE_TEXT); sys_shutdown_devices(); if (quit) sys_exit(1); }

/* Fatal error: shows msg in the game's own message box when the UI font is available and the quit key is enabled
   (a key 'T' after the box also prints it in text mode), else restores text mode, shuts the devices down, prints msg in
   DOS text; then exits with code 1.
   STANDIN: the goto skips the text-mode print, as in the original. */
extern int ui_msgbox(char *, int); extern void pf_dos_print(char *); extern int g_ui_font_index; extern unsigned char g_sys_flags;
void sys_fatal(char *msg) { int key; if (g_ui_font_index != -1 && !(g_sys_flags & SYS_QUIT_DISABLED)) { key = ui_msgbox(msg, 0); sys_shutdown(0); if (key != 0x54) goto out; } else sys_shutdown(0); pf_dos_print(msg); out: sys_exit(1); }

/* Message box: saves the top strip of the screen (MSGBOX_ROWS rows), draws msg centred in a shaded band in the UI
   font, then waits according to mode: more than 1 = that many ticks; 1 = a Y / N answer (S counts as Y); 0 = space or
   T. Restores the strip, the draw page, the text position and the split row, and returns the key (0 for a timed
   box). Without graphics (video mode 0xff) prints msg in text mode and returns 0. */
extern int text_width(char *, int), pf_key_get(void);
extern void gfx_set_draw_page(int), gfx_get_block(void *, int, int, int, int), text_draw_string(char *, int), gfx_put_block(void *, int, int, int, int), mem_free(void *), pf_dos_print(char *);
extern void *mem_alloc(int);

int ui_msgbox(char *msg, int mode)
{
    unsigned char saved_split_row; int saved_col; int k; void *saved_pixels; int saved_row; int width; unsigned char saved_page; int key;
    if (g_vmode_mode != VMODE_TEXT) {
        saved_split_row = 0xff;
        width = SCREEN_COLS;
        saved_page = g_vmode_draw_page;
        saved_row = text_get_row();
        saved_col = text_get_col();
        if (g_vmode_mode != 5 && g_vmode_draw_page != g_vmode_show_page) gfx_set_draw_page(g_vmode_show_page);
        else if (g_vmode_mode == 5) {
            gfx_set_draw_page(0);
            width -= 8;
        }
        saved_pixels = mem_alloc(g_vmode_msgbox_rows * SCREEN_COLS);
        gfx_get_block(saved_pixels, 0, 0, g_vmode_msgbox_rows, SCREEN_COLS);
        for (k = 0; k < g_vmode_msgbox_rows; k++) pf_video_draw_line(k, 0, k, width - 1, g_msgbox_colour - k);
        if (g_ui_font_index != -1 && msg) {
            text_set_pos(0, SCREEN_COLS_HALF - text_width(msg, g_ui_font_index) / 2);
            text_draw_string(msg, g_ui_font_index);
        }
        if (g_vmode_mode == 5 && g_vmode_show_page) {
            saved_split_row = *(unsigned char *)&g_vmode_split_row;
            if (g_vmode_split_row > SCREEN_ROWS - g_vmode_msgbox_rows) pf_video_set_split_row(SCREEN_ROWS - g_vmode_msgbox_rows);
        }
        if (mode > 1) sys_wait_ticks(mode, 0);
        else if (mode == 1) {
            do key = pf_key_get(); while (key != 'N' && key != 'Y' && key != 'S');
            if (key == 'S') key = 'Y';
        } else {
            do key = pf_key_get(); while (key != ' ' && key != 'T');
        }
        gfx_put_block(saved_pixels, 0, 0, g_vmode_msgbox_rows, SCREEN_COLS);
        mem_free(saved_pixels);
        gfx_set_draw_page(saved_page);
        text_set_pos(saved_row, saved_col);
        if (g_vmode_mode == 5 && saved_split_row != 0xff && g_vmode_show_page) pf_video_set_split_row(saved_split_row);
        return key;
    }
    pf_dos_print(msg);
    return 0;
}

/* Disables the quit key (bit 7 of g_sys_flags). */
void sys_quit_disable(void) { g_sys_flags |= SYS_QUIT_DISABLED; }

/* Enables the quit key again (clears bit 7 of g_sys_flags). */
void sys_quit_enable(void) { g_sys_flags &= 0x7f; }

/* True while the quit key is enabled. */
int sys_quit_enabled(void) { return (g_sys_flags & SYS_QUIT_DISABLED) == 0; }

/* Polls the keyboard hooks (runs the idle hook first): an Esc request (bit 2 of g_sys_flags) runs
   chargen_finish_and_exit(10); a quit request (bit 1, Alt-Q or sys_request_quit) asks "Quit <title> (Y/N) ?" in a
   message box and shuts down and exits on Y. Neither is acted on while the quit key is disabled or while a prompt is
   already open (g_sys_quit_prompt_busy). */
#include <string.h>

extern void sys_idle(void), chargen_finish_and_exit(int), sys_shutdown(int); extern int ui_msgbox(char *, int);
void sys_poll_quit(void)
{
    char buf[80];
    sys_idle();
    if ((g_sys_flags & SYS_FLAG_ESC) && !(g_sys_flags & SYS_QUIT_DISABLED) && !g_sys_quit_prompt_busy) {
        g_sys_quit_prompt_busy = 1;
        g_sys_flags = 0;
        chargen_finish_and_exit(10);
    }
    if (g_sys_flags && !(g_sys_flags & SYS_QUIT_DISABLED) && !g_sys_quit_prompt_busy) {
        g_sys_quit_prompt_busy = 1;
        g_sys_flags = 0;
        strcpy(buf, "Quit ");
        if (((char *)g_game_title)) strcat(buf, ((char *)g_game_title));
        strcat(buf, " (Y/N) ?");
        if (ui_msgbox(buf, 1) == 'Y') sys_shutdown(1);
        g_sys_quit_prompt_busy = 0;
        g_sys_flags = 0;
    }
}

/* Requests the quit prompt (sets bit 1 of g_sys_flags) and polls the keyboard hooks at once. */
void sys_request_quit(void) { g_sys_flags |= SYS_FLAG_QUIT; sys_poll_quit(); }

/* Module data. g_mouse_state: the mouse state record (see mouse_present); g_cfg: the configuration block (sound
   setup, see sys_init); g_res_path_flags / g_res_install_path: contents of INFO.DAT; g_sys_flags: quit request bits;
   g_game_title: char * of the title shown in the quit prompt; g_msgbox_colour: base colour of the message box
   gradient; the two hook objects hold function addresses. */
short *g_mouse_state = 0;
unsigned char *g_cfg = 0;
unsigned char g_res_path_flags[13] = { 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 1 };
unsigned char g_res_install_path[80] = { 0 };
unsigned char g_sys_flags = 0;
unsigned char g_sys_quit_prompt_busy = 0;
unsigned char g_pad_00032b03[1] = { 0 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
int g_res_group_count = 0;
struct res_group *g_res_groups = 0;
int g_game_title = 0;
int g_ui_font_index = -1;
unsigned char g_msgbox_colour = 0;
unsigned char g_pad_00032b15[3] = { 0, 0, 0x66 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
int g_sys_idle_hook = 0;
int g_res_load_hook = 0;
unsigned char g_pagestack_depth = 0;
unsigned char g_pad_00032b21[7] = { 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
