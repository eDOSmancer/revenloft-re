/* @modular CODE1 */
extern unsigned char g_pagestack[10];
extern int g_frame_mark_tick;
/* @fragment CODE1:m184d0:4 */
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
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
/* @modular CODE2 */
#include "farproc.h"
extern unsigned g_frame_mark_tick;
/* @fragment CODE2:m3e340:6 */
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
#include "keys.h"
/* @fragment CODE1:m184d0:5 CODE2:m3e340:7 */
#include "rescodes.h"
/* @fragment CODE1:m184d0:6 */
#define RES_GROUP_LOADED_OFFSET 4       /* offsets of the members of a group record */
#define RES_GROUP_COUNT_OFFSET 8
#define RES_GROUP_ENTRIES_OFFSET 12
#define RES_ENTRY_STATE_OFFSET 2        /* offsets inside an entry: first byte holds type and lock bit */
#define RES_FILE_COUNT 13               /* INFO.DAT: one flag character per resource file */
#define RES_INSTALL_PATH_SIZE 0x50
#define RES_STAMP_SHIFT 5               /* use stamps are ticks / 32 */
#define MSGBOX_ROWS 0xc
#define SCREEN_ROWS 0xc8                /* extent of the first coordinate (200) */
#define SCREEN_COLS 0x140               /* extent of the second coordinate (320) */
#define SCREEN_COLS_HALF 0xa0
#define SOUND_CFG_SIZE 0x3b             /* bytes read from sound.cfg */
#define CONFIG_LOADED_FLAG 0x64         /* config bytes set once sound.cfg has been read */
#define CONFIG_FLAG_66 0x66
#define MOUSE_X_MAX 0x27e
#define MOUSE_Y_MAX 0xc7
#define PAGE_STACK_SIZE 10
#include <i86.h>
#include <stdlib.h>
extern int FUN_0001d2ad(char *);   /* a platform routine that no code calls; declared here only so that the symbol database has a declaration for it */
/* Returns nonzero if a mouse driver was found (first word of the mouse state record g_mouse_state). */
int mouse_present(void) { return *g_mouse_state; }
/* @fragment CODE2:m3e340:8 */

/* Returns nonzero if a mouse driver was found (first word of the mouse state record g_mouse_state). */
int mouse_present(void) { return *g_mouse_state; }
/* @fragment CODE1:m184d0:7 CODE2:m3e340:9 */

/* True when the mouse driver answered the "swift" probe (third word of the mouse state). */
int mouse_is_swift(void) { return g_mouse_state[2] == 1; }

/* Returns the number of mouse buttons (second word of the mouse state), 0 without a mouse. */
int mouse_button_count(void) { if (*g_mouse_state) return g_mouse_state[1]; return 0; }
/* @modular CODE1 */
#include "records.h"
extern void sys_fatal(char *), gfx_set_draw_page(int); extern unsigned char g_pagestack_depth, g_pagestack[];
/* @fragment CODE1:m184d0:19 */

/* Remembers the current tick as the start of a frame: sys_wait_ticks measures its delay from here. */
extern unsigned clock_ticks(void); extern int g_frame_mark_tick;
void sys_frame_mark(void) { g_frame_mark_tick = clock_ticks(); }
/* @modular CODE2 */
extern void sys_fatal(char *msg);
extern void sys_fatal(char *msg);
/* @fragment CODE2:m3e340:21 */

extern unsigned clock_ticks(void); extern unsigned g_frame_mark_tick;
/* Remembers the current tick as the start of a frame: sys_wait_ticks measures its delay from here. */
void sys_frame_mark(void) { g_frame_mark_tick = clock_ticks(); }
/* @fragment CODE1:m184d0:20 */

/* Waits until `ticks` ticks have passed since the last sys_frame_mark (or since now, if none) or until an input event
   asked for by `flags` (WAIT_KEY, WAIT_MOUSE button; WAIT_RETURN return at once): returns the key code, 0x1f8 + button
   bits (after waiting for the release), 0x1f0 for "return at once", or 0 on timeout. The frame mark is cleared.
   Polls the quit key meanwhile.
   NOTE (original behaviour): WAIT_RETURN is cleared before the loop, so the "return at once" result 0x1f0 is never produced.
   STANDIN: the frame mark is an int that is read and cleared through unsigned views, as in the original. */
extern void sys_poll_quit(void); extern int pf_key_pending(void), pf_key_get(void), mouse_present(void); extern short *mouse_read_status(void);

int sys_wait_ticks(int ticks, int flags) { unsigned deadline; short *status; int buttons; if (((unsigned)g_frame_mark_tick)) deadline = ((unsigned)g_frame_mark_tick) + ticks; else deadline = ticks + clock_ticks(); if (flags & WAIT_RETURN) flags &= ~WAIT_RETURN; do { sys_poll_quit(); if ((flags & WAIT_KEY) && pf_key_pending()) { (*(unsigned *)&g_frame_mark_tick) = 0; return pf_key_get(); } if ((flags & WAIT_MOUSE) && mouse_present() && *(status = mouse_read_status())) { buttons = *status; while (*mouse_read_status()) ; (*(unsigned *)&g_frame_mark_tick) = 0; return buttons + 0x1f8; } if (flags & WAIT_RETURN) { (*(unsigned *)&g_frame_mark_tick) = 0; return 0x1f0; } } while (clock_ticks() < deadline); (*(unsigned *)&g_frame_mark_tick) = 0; return 0; }
/* @fragment CODE2:m3e340:22 */

#define clock_ticks ((int (*)(void))clock_ticks)
extern int pf_key_pending(void), pf_key_get(void); extern short *mouse_read_status(void); 

/* Waits until ticks ticks have passed since the last sys_frame_mark (or since now, if none) or until an input event
   asked for by flags (1 key, 2 mouse button; 4 return at once): returns the key code, 0x1f8 + button bits (after waiting for the
   release), 0x1f0 for "return at once", or 0 on timeout.  The frame mark is cleared.  Polls the quit key meanwhile.
   NOTE (original behaviour): flag 4 is cleared before the loop, so the "return at once" result 0x1f0 is never produced.
   STANDIN: the macro casts clock_ticks to return int. */
int sys_wait_ticks(unsigned ticks, int flags)
{
    unsigned deadline; int buttons; short *status;
    if (g_frame_mark_tick) deadline = g_frame_mark_tick + ticks;
    else deadline = ticks + clock_ticks();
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
    } while (clock_ticks() < deadline);
    g_frame_mark_tick = 0;
    return 0;
}
/* @fragment CODE1:m184d0:21 */

#include <i86.h>
struct res_group { int fh, loaded_count, count; void *entries; };
extern int g_res_group_count; extern struct res_group *g_res_groups;
/* @fragment CODE2:m3e340:23 */

#undef clock_ticks
extern int sys_wait_ticks(unsigned t, int flags);
void sound(unsigned); void nosound(void); 
/* @fragment CODE1:m184d0:22 CODE2:m3e340:24 */
/* Sounds the PC speaker at 0x416 Hz for 6 ticks. */
#include "pf_audio.h"
void sys_beep(void) { pf_speaker_on(0x416); sys_wait_ticks(6, 0); pf_speaker_off(); }
/* @modular CODE1 */
extern unsigned char g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
/* @fragment CODE1:m184d0:27 */

/* Installs the idle / redraw hook that sys_idle and sys_poll_quit call. */
void sys_set_idle_hook(int hook) { g_sys_idle_hook = hook; }
/* @fragment CODE2:m3e340:31 */

/* Installs the idle / redraw hook that sys_idle and sys_poll_quit call. */
void sys_set_idle_hook(void (*hook)(void)) { g_sys_idle_hook = hook; }
/* @fragment CODE1:m184d0:28 */

/* Calls the idle hook if one is installed. */
void sys_idle(void) { if (((void (*)(void))g_sys_idle_hook)) (*((void (*)(void))g_sys_idle_hook))(); }
/* @fragment CODE2:m3e340:32 */

/* Calls the idle hook if one is installed. */
void sys_idle(void) { if (g_sys_idle_hook) g_sys_idle_hook(); }
/* @modular CODE1 */
void *memset(void *, int, unsigned); extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void sys_fatal(char *), pf_file_close(int); extern unsigned char g_res_path_flags[], g_res_install_path[];
char *strcpy(char *, const char *);
char *strcat(char *, const char *);
#pragma pack(1)
#pragma pack()
extern void *mem_alloc(int);
extern int pf_file_read(void *, unsigned, int);
extern unsigned char g_res_path_flags[];
extern char g_res_install_path[];
void res_open_files(char *base, int group_count);
#pragma pack()
extern void res_unlock(int, int), res_release(int, int); extern int g_res_group_count;
void res_release_all(void);
#pragma pack(1)
#pragma pack()
#pragma pack()
extern void res_release_all(void), pf_file_close(int), mem_free(void *); extern int g_res_group_count;
void res_close_files(void);
#include <i86.h>
#include <string.h>
#pragma pack(1)
struct res_header { unsigned short magic; unsigned char type; short len; char *data; };
#pragma pack()
extern void pf_file_seek_entry(int, int), sys_fatal(char *); extern int pf_file_read(void *, unsigned, int);
extern char *mem_alloc(int);
void res_read_entry(struct res_header *res, int index, int fd, int group);
#pragma pack()
#include <string.h>
#pragma pack(1)
#pragma pack()
extern void res_read_entry(struct res_header *, int, int, int), mem_free(void *);
void res_load(int index, int group);
#pragma pack()
#pragma pack(1)
#pragma pack()
void res_release(int index, int group);
#pragma pack()
#pragma pack(1)
#pragma pack()
#pragma pack()
void res_lock(int index, int group);
void res_unlock(int index, int group);
extern void res_unlock(int, int); extern int g_res_group_count, g_ui_font_index;
extern void res_release_all(void), res_load(int, int), res_lock(int, int); extern int g_ui_font_index;
/* @fragment CODE1:m184d0:69 */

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
/* @modular CODE2 */
extern void sys_fatal(char *msg);
void *memset(void *, int, unsigned);
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void pf_file_close(int);
 extern unsigned char g_res_path_flags[13], g_res_install_path[];
extern void sys_fatal(char *msg);
#include <string.h>
#define g_res_install_path ((char *)g_res_install_path)
#pragma pack(1)
struct RE { unsigned short type : 4, locked : 1, unk_bits5 : 3, unk_byte1 : 8; unsigned char state; unsigned short last_used; int data; };
#pragma pack()
struct RF { int fh, loaded_count, count; struct RE *entries; };
extern struct RF *g_res_groups; extern int g_res_group_count; extern unsigned char g_res_path_flags[]; 
 extern void *mem_alloc(int);  extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int);
void res_open_files(char *name, int group_count);
#undef g_res_install_path
#pragma pack()
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#pragma pack(1)
#pragma pack()
extern int g_res_group_count; extern struct RF *g_res_groups;
void res_close_files(void);
#pragma pack()
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
extern void sys_fatal(char *msg);
#include <string.h>
#pragma pack(1)
#pragma pack()
extern void pf_file_seek_entry(int, int); extern int pf_file_read(void *, unsigned, int);
extern char *mem_alloc(int);
#pragma pack()
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
extern void sys_fatal(char *msg);
#include <string.h>
#define g_res_groups ((struct GRP *)g_res_groups)
#define pf_ticks ((unsigned (*)(void))pf_ticks)
#pragma pack(1)
struct REC { unsigned short type : 4, locked : 1; unsigned char state; unsigned short last_used; void *data; };
#pragma pack()
struct GRP { int fh, loaded_count, count; struct REC *entries; };
#undef g_res_groups
#undef pf_ticks
#pragma pack()
#define g_res_groups ((struct S *)g_res_groups)
#pragma pack(1)
struct E { unsigned short type : 4, locked : 1, unk_bits5 : 11; unsigned char state; unsigned short last_used; int data; };
#pragma pack()
struct S { int fh, loaded_count, count; struct E *entries; };
#undef g_res_groups
#pragma pack()
#pragma pack(1)
#pragma pack()
extern int g_res_group_count; extern struct RF *g_res_groups;
#pragma pack()
#define E T35_E
#define S T35_S
#define g_res_groups ((struct S *)g_res_groups)
struct E { unsigned char flags, unk_01, state, unk_03[6]; };
struct S { int fh, loaded_count, count; struct E *entries; };
#undef g_res_groups
#undef E
#undef S
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#define g_res_groups ((struct S *)g_res_groups)
#undef g_res_groups
#define g_res_groups ((char *)g_res_groups)
/* @fragment CODE2:m3e340:73 */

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
/* @fragment CODE1:m184d0:70 */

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
/* @fragment CODE2:m3e340:74 */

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
        if (SW(8) == 0x79) pf_mixer_write(SW(0xa), 0x83, 0xb);
        if (SW(0x14)) snd_sfx_init(config + 0x24, SW(0xa), SW(0xc), SW(0xe), SW(0x10));
        snd_music_init(config + 0x16, SW(0), SW(2), SW(4), SW(6));
    }
    mouse_set_range_x(0, 0x27e);
    mouse_set_range_y(0, 0xc7);
    if (res_name) res_open_files(res_name, res_count);
}
/* @modular CODE1 */
extern void res_unlock(int, int), res_load(int, int), res_lock(int, int); extern int g_ui_font_index, g_game_title; extern unsigned char g_msgbox_colour;
/* @fragment CODE1:m184d0:72 */

/* Shuts the devices down: mouse driver reset, music, sound effects and the AIL system (unless the sound device code is
   0x71), closes the resource files and restores the interrupts. */
extern void mouse_reset(void), snd_music_shutdown(void), snd_sfx_shutdown(void), ail_shutdown(int), res_close_files(void), irq_restore(void); extern char *g_cfg; extern int g_snd_music_ready, g_snd_sfx_ready;
void sys_shutdown_devices(void) { char *config; int sound_active; mouse_reset(); config = g_cfg; sound_active = g_snd_music_ready | g_snd_sfx_ready; if (*(short *)(config + 8) != CONFIG_NO_DEVICE) { snd_music_shutdown(); if (*(short *)(config + 0x14)) snd_sfx_shutdown(); if (sound_active) ail_shutdown(0); } if (((int)g_res_groups)) res_close_files(); irq_restore(); }
/* @modular CODE2 */
#undef res_open_files
#undef pf_file_read
#undef SW
#pragma pack(1)
#pragma pack()
extern int g_ui_font_index; extern char *g_game_title; extern struct RF *g_res_groups; extern unsigned char g_msgbox_colour;
/* @fragment CODE2:m3e340:76 */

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
/* @fragment CODE1:m184d0:73 */

/* Calls the application exit hook and exits with `code`. */
void sys_exit(int code)
{
    app_exit_hook();
    exit(code);
}
/* @fragment CODE2:m3e340:77 */

extern int ui_msgbox(char *msg, int mode);
#include <string.h>
extern void app_exit_hook(void); void exit(int);

extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;

/* Calls the application exit hook and exits with code. */
void sys_exit(int code) { app_exit_hook(); exit(code); }
/* @fragment CODE1:m184d0:74 */

/* Switches the display back to text mode and shuts the devices down; with `quit` set also exits with code 1. */
void sys_shutdown(int quit) { gfx_set_mode(VMODE_TEXT); sys_shutdown_devices(); if (quit) sys_exit(1); }
/* @fragment CODE2:m3e340:78 */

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
/* @fragment CODE1:m184d0:75 */

/* Fatal error: shows msg in the game's own message box when the UI font is available and the quit key is enabled
   (a key 'T' after the box also prints it in text mode), else restores text mode, shuts the devices down, prints msg in
   DOS text; then exits with code 1.
   STANDIN: the goto skips the text-mode print, as in the original. */
extern int ui_msgbox(char *, int); extern void pf_dos_print(char *); extern int g_ui_font_index; extern unsigned char g_sys_flags;
void sys_fatal(char *msg) { int key; if (g_ui_font_index != -1 && !(g_sys_flags & SYS_QUIT_DISABLED)) { key = ui_msgbox(msg, 0); sys_shutdown(0); if (key != 0x54) goto out; } else sys_shutdown(0); pf_dos_print(msg); out: sys_exit(1); }
/* @fragment CODE2:m3e340:79 */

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
/* @modular CODE2 */
extern int sys_wait_ticks(unsigned t, int flags);
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
extern void pf_dos_print(char *), gfx_get_block(void *, int, int, int, int), text_draw_string(char *, int), gfx_put_block(void *, int, int, int, int);
extern int text_get_row(void), text_get_col(void), text_width(char *, int), pf_key_get(void); extern void *mem_alloc(int);
extern unsigned char g_gfx_mode, g_gfx_draw_page, g_gfx_show_page, g_gfx_msgbox_rows, g_msgbox_colour; extern int g_ui_font_index; extern short g_gfx_split_row;
int ui_msgbox(char *msg, int mode);
/* @fragment CODE2:m3e340:81 */

#undef gfx_set_draw_page
/* @modular CODE1 */
extern int text_width(char *, int), pf_key_get(void);
extern void gfx_set_draw_page(int), gfx_get_block(void *, int, int, int, int), text_draw_string(char *, int), gfx_put_block(void *, int, int, int, int), mem_free(void *), pf_dos_print(char *);
extern void *mem_alloc(int);
int ui_msgbox(char *msg, int mode);
/* @fragment CODE1:m184d0:77 CODE2:m3e340:82 */

/* Disables the quit key (bit 7 of g_sys_flags). */
void sys_quit_disable(void) { g_sys_flags |= SYS_QUIT_DISABLED; }
/* @fragment CODE1:m184d0:78 */

/* Enables the quit key again (clears bit 7 of g_sys_flags). */
void sys_quit_enable(void) { g_sys_flags &= 0x7f; }
/* @fragment CODE2:m3e340:83 */

/* Enables the quit key again (clears bit 7 of g_sys_flags; 0x7f is the complement of SYS_QUIT_DISABLED). */
void sys_quit_enable(void) { g_sys_flags &= 0x7f; }
/* @fragment CODE1:m184d0:79 CODE2:m3e340:84 */

/* True while the quit key is enabled. */
int sys_quit_enabled(void) { return (g_sys_flags & SYS_QUIT_DISABLED) == 0; }
/* @fragment CODE1:m184d0:80 */

/* Polls the keyboard hooks (runs the idle hook first): an Esc request (bit 2 of g_sys_flags) runs the application's
   Esc action g_sys_esc_hook(10) (chargen_finish_and_exit, step 3.12); a quit request (bit 1, Alt-Q or sys_request_quit) asks "Quit <title> (Y/N) ?" in a
   message box and shuts down and exits on Y. Neither is acted on while the quit key is disabled or while a prompt is
   already open (g_sys_quit_prompt_busy).  The requests of the keyboard handler are applied (input_drain, step 3.2b)
   right before each test of g_sys_flags and before it is cleared after the prompt. */
#include <string.h>

extern void sys_idle(void), sys_shutdown(int); extern int ui_msgbox(char *, int);
extern void input_drain(void);
extern void (*g_sys_esc_hook)(int code);   /* step 3.12: the application's Esc action (src/game/chargen/esc_hook.c) */
void sys_poll_quit(void)
{
    char buf[80];
    sys_idle();
    input_drain();
    if ((g_sys_flags & SYS_FLAG_ESC) && !(g_sys_flags & SYS_QUIT_DISABLED) && !g_sys_quit_prompt_busy) {
        g_sys_quit_prompt_busy = 1;
        g_sys_flags = 0;
        g_sys_esc_hook(10);
    }
    input_drain();
    if (g_sys_flags && !(g_sys_flags & SYS_QUIT_DISABLED) && !g_sys_quit_prompt_busy) {
        g_sys_quit_prompt_busy = 1;
        g_sys_flags = 0;
        strcpy(buf, "Quit ");
        if (((char *)g_game_title)) strcat(buf, ((char *)g_game_title));
        strcat(buf, " (Y/N) ?");
        if (ui_msgbox(buf, 1) == 'Y') sys_shutdown(1);
        g_sys_quit_prompt_busy = 0;
        input_drain();
        g_sys_flags = 0;
    }
}

/* Requests the quit prompt (sets bit 1 of g_sys_flags) and polls the keyboard hooks at once. */
void sys_request_quit(void) { g_sys_flags |= SYS_FLAG_QUIT; sys_poll_quit(); }
/* @fragment CODE2:m3e340:85 */

extern int ui_msgbox(char *msg, int mode);
extern void app_exit_hook(void); void exit(int);

extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;

void sys_poll_quit(void);
/* Requests quitting (as the Alt+Q hot key does) and polls at once. */
void sys_request_quit(void) { g_sys_flags |= SYS_FLAG_QUIT; sys_poll_quit(); }

extern void app_exit_hook(void); void exit(int);

extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;

/* Polls the system: runs the idle hook and, when a quit request is pending, not disabled and no prompt is open, asks
   "Quit <game title> (Y/N) ?" in a message box; on Y shuts down and exits.  Called from every wait loop.  The quit
   request of the keyboard handler is applied (input_drain, step 3.2b) right before g_sys_flags is read and before it
   is cleared after the prompt. */
extern void input_drain(void);
void sys_poll_quit(void)
{
    char buf[80];
    if (g_sys_idle_hook) g_sys_idle_hook();
    input_drain();
    if (g_sys_flags && !(g_sys_flags & SYS_QUIT_DISABLED) && !g_sys_quit_prompt_busy) {
        g_sys_quit_prompt_busy = 1;
        g_sys_flags = 0;
        strcpy(buf, "Quit ");
        if (g_game_title) strcat(buf, g_game_title);
        strcat(buf, " (Y/N) ?");
        if (ui_msgbox(buf, 1) == 'Y') sys_shutdown(1);
        g_sys_quit_prompt_busy = 0;
        input_drain();
        g_sys_flags = 0;
    }
}
