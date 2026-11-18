#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int g_cine_timed_delay;
/* BSS end */
#include "c2cine.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2gfx.h"
#include "c2level.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2snd.h"
#include "c2story.h"
#include "c2world.h"
/* Cut scenes ("cinematics"): the animated sequences of the game (intro, prologue, story scenes, endings), played from
   the files CINEnn.ANM of the install directory, and the stream readers and decoders they use.  Main entry points:
   cine_play (play scene n and apply its story effect), cine_begin / cine_play_frames / cine_end (its three phases) and
   level_remove_story_door (the one level edit that follows scene 7).

   A scene file is a list of frames; a frame is a list of commands (type, length, data); each command is read into the
   chunk buffer g_cine_buf (CINE_BUF_SIZE bytes) and decoded from there with the cursor g_cine_pos.  The cursor is set
   to CINE_BUF_SIZE ("buffer used up") whenever the file position is changed. */
#include "world.h"
#include "records.h"
#include "codes.h"
void *memmove(void *, const void *, unsigned);

/* level_remove_story_door: story edit after scene 7: the fixture (door) of type 0x3c at row 31, column 13 is deleted
   from the fixture list (the later records move up, the count drops by one).  The count is a member of the level
   header; as a plain global -oa would cache it in a register, which the original does not. */
#define g_fixture0_type (*(unsigned short *)((char *)&g_fixtures + 14)) /* STANDIN: view, g_fixtures + 0xe */
extern unsigned char g_fixtures[];
#define g_fixture0_row (*(short *)((char *)&g_fixtures + 2)) /* STANDIN: view, g_fixtures + 0x2 */
#define g_fixture0_col (*(short *)((char *)&g_fixtures + 6)) /* STANDIN: view, g_fixtures + 0x6 */
   extern unsigned char g_fixtures[];
#define FIXTURE_RECORD_SIZE 0x16
#define STORY_DOOR_TYPE     0x3c
#define STORY_DOOR_ROW      0x1f
#define STORY_DOOR_COL      0xd
#define FIXTURE_TYPE(i) (*(unsigned short *)((char *)&g_fixture0_type + (i) * FIXTURE_RECORD_SIZE))
#define FIXTURE_COL(i)  (*(short *)((char *)&g_fixture0_col + (i) * FIXTURE_RECORD_SIZE))
#define FIXTURE_ROW(i)  (*(short *)((char *)&g_fixture0_row + (i) * FIXTURE_RECORD_SIZE))
void level_remove_story_door(void)
{
    int i;
    for (i = 0; i < B00075618_b1.n_fixtures; i++) {
        if (FIXTURE_ROW(i) == STORY_DOOR_ROW && FIXTURE_COL(i) == STORY_DOOR_COL && FIXTURE_TYPE(i) == STORY_DOOR_TYPE) {
            memmove(g_fixtures + i * FIXTURE_RECORD_SIZE, g_fixtures + (i + 1) * FIXTURE_RECORD_SIZE, (B00075618_b1.n_fixtures - i - 1) * FIXTURE_RECORD_SIZE);
            B00075618_b1.n_fixtures--;
            return;
        }
    }
}

#undef FIXTURE_TYPE
#undef FIXTURE_COL
#undef FIXTURE_ROW
/* Picture sequence state: running flag and number of frames left in it.  As two members of one structure (not two
   plain globals) they are not register candidates, which the original code generation of cine_step_sequence needs. */
struct cine_sequence { int active, frames_left; };
extern struct cine_sequence g_cine_seq;

/* Size of the chunk buffer g_cine_buf: one 320 x 400 picture of one byte per pixel. */
#define CINE_BUF_SIZE       0x1f400
#define PALETTE_BYTES       0x300       /* 256 colours x 3 */
#define PICTURE_ROWS        400
#define PICTURE_WIDTH       0x140       /* 320 pixels per row */
#define MUSIC_FADE_TIME     0x9c4       /* argument of snd_music_fade_out / snd_music_play_fade */
#define KEY_ESC             0x1b
#define CINE_SCENE_INTRO       0
#define CINE_SCENE_PROLOGUE    12       /* plays without touching the music state */
#define CINE_SCENE_ENDING      10
#define CINE_SCENE_ENDING_DEAD 11       /* ending variant when no living member is left */
#define CINE_CAPTION_STRING    0x324    /* resource string number of caption 0 (command 7 adds its index) */
#define MUSIC_KEEP_ALL         (-1)     /* scene leaves the music stopped (group value of cine_end) */
#define MUSIC_SCENE_OWN        (-2)     /* scene started its own music (group value of cine_end) */

/* cine_stream_pos: file position of the stream read cursor (file position now, minus the chunk buffer, plus the cursor). */
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
int cine_stream_pos(void) { return pf_file_seek(0, 1, g_cine_handle) - CINE_BUF_SIZE + g_cine_pos; }

extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_read_u8: next byte of the chunk buffer. */

unsigned char cine_read_u8(void) { int i = g_cine_pos++; return g_cine_buf[i]; }

extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_read_u16, cine_read_u32: next 16-bit / 32-bit little-endian value of the chunk buffer. */

unsigned short cine_read_u16(void) { unsigned short *ptr = (unsigned short *)(g_cine_buf + g_cine_pos); g_cine_pos += 2; return *ptr; }

extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;




int cine_read_u32(void) { int *ptr = (int *)(g_cine_buf + g_cine_pos); g_cine_pos += 4; return *ptr; }

extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_read_bytes: copy count bytes from the chunk buffer to dst and advance the cursor.
   cine_read_palette: take the 768-byte palette (256 x RGB) from the chunk buffer into the backup palette and mark it
   to be installed after the frame (g_cine_palette_dirty).
   The compiler expands cine_read_bytes into cine_read_palette, and cine_read_palette into cine_run_command (case 0),
   but only one level deep: the nested call stays a call. */
void *memmove(void *, const void *, unsigned);
extern unsigned char *g_cine_buf, g_palette_backup[], g_cine_palette_dirty; extern int g_cine_pos;
void cine_read_bytes(void *dst, int count) { memmove(dst, g_cine_buf + g_cine_pos, count); g_cine_pos += count; }

extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


extern unsigned char *g_cine_buf, g_palette_backup[], g_cine_palette_dirty; extern int g_cine_pos;

void cine_read_palette(void)
{
    cine_read_bytes(g_palette_backup, PALETTE_BYTES);
    g_cine_palette_dirty = 1;
}

extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_decode_rle_frame: decode a full picture (PICTURE_ROWS rows of PICTURE_WIDTH pixels, run-length coded) from the
   chunk buffer and put each row to the current draw page.  A control byte below 0x80 is followed by that many plus one
   literal bytes, a byte above 0x80 by one byte repeated 0x101 minus the control byte times; 0x80 itself is skipped. */
void *memmove(void *, const void *, unsigned); extern void gfx_put_linear_row(unsigned char *, int, int, int, int);
extern unsigned char *g_cine_buf, g_text_buf[]; extern int g_cine_pos, g_draw_page;
void cine_decode_rle_frame(void)
{
    int row, filled, count; unsigned char ctrl, *dst, value;
    for (row = 0; row < PICTURE_ROWS; row++) {
        dst = g_text_buf;
        filled = 0;
        do {
            ctrl = g_cine_buf[g_cine_pos++];
            if (ctrl < 0x80) {
                count = ctrl + 1;
                filled += count;
                memmove(dst, g_cine_buf + g_cine_pos, count);
                dst += count;
                g_cine_pos += count;
            } else if (ctrl > 0x80) {
                count = 0x101 - ctrl;
                filled += count;
                value = g_cine_buf[g_cine_pos++];
                while (count) {
                    *dst++ = value;
                    count--;
                }
            }
        } while (filled < PICTURE_WIDTH);
        gfx_put_linear_row(g_text_buf, row, 0, 0x50, g_draw_page);
    }
}

extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_draw_delta_picture: draw a sparse picture (the changes against the previous one) from the chunk buffer onto the
   given page.  Data: column count; per column the column step, a run count and per run a row step, a pixel count and
   that many colour bytes, plotted down the column one pixel at a time.
   (-oa: the cursor g_cine_pos is cached in ebp; the words come through the inlined reader.) */


void cine_draw_delta_picture(int page)
{
    int cols_left, runs_left, count, col, row;
    gfx_set_draw_page(page);
    cols_left = cine_read_u16();
    col = 0;
    for (; cols_left != 0; cols_left--) {
        col += cine_read_u16();
        runs_left = cine_read_u16();
        row = 0;
        for (; runs_left != 0; runs_left--) {
            row += cine_read_u16();
            count = cine_read_u16();
            while (count--) pf_video_put_pixel(row++, col, cine_read_u8());
        }
    }
}

extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_step_sequence: advance the picture sequence of the scene by one frame per call.  The first call reads the frame
   count and the file offset of the sequence data from the chunk, draws the first delta picture, remembers where the
   command stream goes on and jumps to the sequence data; each later call skips the 6-byte frame header, draws the next
   delta picture and, after the last frame, returns to the saved command stream position. */
 extern int pf_file_seek(int, int, int);

void cine_step_sequence(void)
{
    if (g_cine_seq.active) {
        if (--g_cine_seq.frames_left == 0) {
            pf_file_seek(g_cine_resume_pos, 0, g_cine_handle);
            g_cine_pos = CINE_BUF_SIZE;
            g_cine_seq.active = 0;
            g_cine_flag_f94 = 0;
            return;
        }
        g_cine_pos += 6;
        cine_draw_delta_picture(g_draw_page);
        pf_file_seek(g_cine_seq_next, 0, g_cine_handle);
        g_cine_pos = CINE_BUF_SIZE;
    } else {
        g_cine_seq.frames_left = cine_read_u16();
        g_cine_seq_next = cine_read_u32() + g_cine_data_start;
        cine_draw_delta_picture(g_draw_page);
        g_cine_resume_pos = cine_stream_pos();
        pf_file_seek(g_cine_seq_next, 0, g_cine_handle);
        g_cine_pos = CINE_BUF_SIZE;
        g_cine_seq.active = 1;
    }
}

extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_run_command: read one command (type word, length, data) of the scene file into the chunk buffer and run it.
   Types: 0 palette, 1 clear screen and palette to black, 2 full picture (run-length coded), 3 delta picture by columns,
   4 picture sequence step, 8 planar picture copy, 5 start music (group, song), 6 sound effect, 9 voice, 7 caption text
   (index 0 = clear the caption band).  Types 3 and 8 make the frame use the "timed" delay. */
void *memset(void *, int, unsigned);
extern void pf_file_read(void *, unsigned, int), gfx_set_palette(unsigned char *);

extern void snd_sfx_queue(int, int, int, int), res_string_get(void *, int);
extern int g_snd_base_ui;
extern unsigned char g_palette_backup[], g_text_buf[];
void cine_run_command(void)
{
    int data_len; unsigned short cmd; short word1, param, word0; short *words;
    pf_file_read(&cmd, 2, g_cine_handle);
    pf_file_read(&data_len, 4, g_cine_handle);
    pf_file_read(g_cine_buf, data_len, g_cine_handle);
    g_cine_pos = 0;
    switch (cmd) {
    case 0: cine_read_palette(); break;
    case 1: pf_video_fill_rect(0, 0, 0x190, 0x140, 0); memset(g_palette_backup, 0, PALETTE_BYTES); gfx_set_palette(g_palette_backup); break;
    case 2: cine_unpack_rle_frame(g_draw_page); break;
    case 3: g_cine_timed = 1; cine_apply_column_delta(g_draw_page); break;
    case 4: cine_step_sequence(); break;
    case 8: g_cine_timed = 1; cine_copy_planar_picture(g_draw_page); break;
    case 5:
        /* data: music group, song number (played as song + 1); in the "no survivors" ending scene group 0x15 becomes 0x30 */
        words = (short *)g_cine_buf;
        word0 = *words++;
        g_cine_pos = 4;
        word1 = *words;
        param = word0;
        if (word0 == 0x15 && g_cine_scene == CINE_SCENE_ENDING_DEAD) param = 0x30;
        snd_music_fade_out(MUSIC_FADE_TIME);
        snd_music_wait_fade();
        snd_music_set_tempo(100);
        snd_music_set_volume(100);
        snd_music_play_fade(param, word1 + 1, MUSIC_FADE_TIME);
        break;
    case 6:
        /* data: sound effect number (relative to the UI sound base); three effects are suppressed */
        param = ((short *)g_cine_buf)[0];
        g_cine_pos = 2;
        if (param == 3 || param == 0xf || param == 0x88) break;
        snd_sfx_queue(param + g_snd_base_ui, 0xff, 0, 1);
        break;
    case 9:
        param = ((short *)g_cine_buf)[0];
        g_cine_pos = 2;
        snd_play_voice(param);
        break;
    case 7:
        /* data: caption index (0 = none), font number */
        words = (short *)g_cine_buf;
        param = *words++;
        word0 = *words;
        g_cine_pos = 4;
        g_cine_caption_font = (unsigned short)word0;
        if (!param) {
            pf_video_fill_rect(0x140, 0, 0x50, 0x140, 0);
            g_cine_caption_on = 0;
        } else {
            res_string_get(g_text_buf, param + CINE_CAPTION_STRING);
            g_cine_caption_on = 1;
        }
        break;
    }
}

#define g_text_buf ((char *)g_text_buf)   /* STANDIN: cast view of the scratch text buffer (char *) that reproduces the original argument types */
/* cine_play_frames: play all frames of the scene file.  Per frame: run its commands, draw the caption if one is set,
   show the page, flush the queued sound effects, install a new palette if one was read, wait (the timed delay of the
   scene if a delta / planar picture was drawn, else the frame delay from the file header) and poll for Esc.
   Returns 1 if the player aborted with Esc, else 0.
   (The delay is an if/else of two calls: a ?: argument would force an ebp frame.) */
extern void pf_file_read(void *, unsigned, int), pf_ticks(void);
extern void pf_video_copy_page(int), gfx_set_palette(unsigned char *), sys_wait_ticks(unsigned, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, char *, int);
extern int g_cine_handle, g_cine_frame_delay, g_cine_caption_on, g_cine_caption_font, g_draw_page, g_cine_timed_delay, g_cine_flag_f94; extern unsigned char g_cine_timed, g_cine_palette_dirty, g_palette_backup[]; 
int cine_play_frames(void)
{
    unsigned short frame_count, cmd_count, frame, cmd_index; int aborted;
    aborted = 0;
    g_cine_frame_delay = 0;
    pf_file_read(&frame_count, 2, g_cine_handle);
    pf_file_read(&g_cine_frame_delay, 2, g_cine_handle);
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    for (frame = 0; frame < frame_count; frame++) {
        sys_frame_mark();
        pf_ticks();
        g_cine_timed = 0;
        pf_file_read(&cmd_count, 2, g_cine_handle);
        for (cmd_index = 0; cmd_index < cmd_count; cmd_index++) {
            cine_run_command();
            sys_poll_quit();
        }
        if (g_cine_caption_on) {
            pf_video_fill_rect(0x140, 0, 0x50, 0x140, 0);
            gfx_draw_text_wrapped(1, 0x140, 0, 0x10, 0x140, g_text_buf, g_cine_caption_font);
        }
        pf_video_copy_page(g_draw_page ^ 1);
        snd_sfx_flush_queue();
        if (g_cine_palette_dirty) {
            gfx_set_palette(g_palette_backup);
            g_cine_palette_dirty = 0;
        }
        if (g_cine_timed) sys_wait_ticks(g_cine_timed_delay, 0); else sys_wait_ticks(g_cine_frame_delay, 0);
        sys_poll_quit();
        if (pf_key_peek() == KEY_ESC) {
            aborted = 1;
            break;
        }
        g_cine_flag_f94 = 1;
    }
    return aborted;
}

#undef g_text_buf
/* cine_open_file: open scene file n (install path\CINEnn.ANM) and return the handle, rewound to the start.  If the
   file is missing: reload the standard palette and abort the program with "<path>...Cannot Find". */
#include <string.h>
#define g_text_buf ((char *)g_text_buf)   /* STANDIN: cast view of the scratch text buffer (char *), as above */
extern char g_res_install_path[], *g_cannot_find; extern unsigned char g_palette[];
extern int pf_file_open_read(char *); extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), sys_fatal(char *), pf_file_seek(int, int, int);
int cine_open_file(int scene)
{
    char name[11] = "CINE00.ANM"; int fh;
    name[4] = scene / 10 + '0';
    name[5] = scene % 10 + '0';
    strcpy(g_text_buf, g_res_install_path);
    strcat(g_text_buf, "\\");
    strcat(g_text_buf, name);
    fh = pf_file_open_read(g_text_buf);
    if (fh == -1) {
        pal_load(g_palette, 0, 0, "COLORS", 0x100);
        gfx_set_palette(g_palette);
        strcat(g_text_buf, g_cannot_find);
        sys_fatal(g_text_buf);
    }
    pf_file_seek(0, 0, fh);
    return fh;
}

#undef g_text_buf
#define pf_file_seek ((int (*)(int, int, int))pf_file_seek)   /* STANDIN: cast view of the seek function (int result) that reproduces the original call code */
/* cine_begin: set up scene *scene_io: push the clock state; unless it is the prologue, remember the music state
   (group, song, tempo, volume: returned through the four output pointers for cine_end) and fade the music out.
   The scene variant is chosen here: scene 2 becomes 2..5 by the number of members still in the party, scene 10
   becomes 11 if no living non-guest member remains.  Opens the scene file, resets the stream and sequence state and
   allocates the chunk buffer.  The scene actually played is stored back in *scene_io. */
extern void clock_state_push(int), snd_music_fade_out(int), cursor_hide(void); extern int snd_music_get_song(void), snd_music_get_group(void), snd_music_get_tempo(void), snd_music_get_volume(void); extern void *mem_alloc(int);
extern unsigned char g_party[];
#define g_member0_flags ((char *)((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 (status word of member 0) */
extern struct cine_sequence g_cine_seq;
void cine_begin(int *scene_io, int *out_group, int *out_song, int *out_tempo, int *out_volume)
{
    int volume, group, song, tempo, mode, n, k, fd;
    mode = *scene_io;
    clock_state_push(0);
    if (mode != CINE_SCENE_PROLOGUE) {
        song = snd_music_get_song();
        group = snd_music_get_group();
        tempo = snd_music_get_tempo();
        volume = snd_music_get_volume();
        snd_music_fade_out(MUSIC_FADE_TIME);
        g_cine_timed_delay = 6;
    } else {
        g_cine_timed_delay = 2;
    }
    cursor_hide();
    if (mode == 2) {
        n = 0;
        for (k = 0; k < PARTY_SIZE; k++) if (!(*(unsigned short *)(g_member0_flags + k * MEMBER_SIZE) & MEMBER_GONE)) n++;
        mode += n - 1;
    }
    if (mode == CINE_SCENE_ENDING) {
        n = 0;
        for (k = 0; k < PARTY_SIZE; k++)
            if (*(unsigned short *)(g_member0_flags + k * MEMBER_SIZE) < MEMBER_DEAD && !(*(unsigned short *)(g_member0_flags + k * MEMBER_SIZE) & MEMBER_GUEST)) n++;
        if (!n) mode = CINE_SCENE_ENDING_DEAD;
    }
    g_cine_scene = mode;
    fd = cine_open_file(mode);
    g_cine_pos = CINE_BUF_SIZE;
    g_cine_palette_dirty = 0;
    g_cine_flag_f94 = 1;
    g_cine_seq.active = 0;
    g_cine_caption_on = 0;
    g_cine_seq.frames_left = 0;
    g_cine_seq_next = 0;
    g_cine_resume_pos = 0;
    g_cine_handle = fd;
    g_cine_data_start = pf_file_seek(0, 1, fd);
    g_cine_buf = mem_alloc(CINE_BUF_SIZE);
    *scene_io = mode;
    *out_group = group;
    *out_song = song;
    *out_tempo = tempo;
    *out_volume = volume;
}

#undef pf_file_seek
#define g_cine_buf ((void *)g_cine_buf)   /* STANDIN: cast view of the chunk buffer pointer (void *) that reproduces the original call code of mem_free */
/* cine_end: end scene `scene`: free the chunk buffer, close the file, play the credits after the endings, clear the
   screen and apply the story effect of the scene (scene 1 sets quest flag 0x2b; scenes 2-6 put the party on level 12
   at a fixed cell; scene 7 enters level 11, sets quest flag 0x25, gives item type 0x6e and removes the story door;
   scene 9 places and turns the party).  Then reload the game palette, restore the music saved by cine_begin (group,
   song, tempo, volume), redraw the game screen and pop the clock state.  The intro and the prologue only fade out
   music that is playing.  group may be MUSIC_KEEP_ALL (leave the music stopped) or MUSIC_SCENE_OWN (the scene
   started its own music). */
void *memset(void *, int, unsigned);
extern void gfx_set_palette(unsigned char *);
extern void pal_load(unsigned char *, int, int, char *, int);



extern short g_party_x;
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
extern short g_party_y;
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */
extern short g_party_x, g_party_y;
extern unsigned char g_palette[];
void cine_end(int scene, int group, int song, int tempo, int volume)
{
    mem_free(g_cine_buf);
    pf_file_close(g_cine_handle);
    if (scene == CINE_SCENE_ENDING || scene == CINE_SCENE_ENDING_DEAD) credits_run();
    snd_sfx_stop();
    snd_music_fade_out(MUSIC_FADE_TIME);
    gfx_clear_both_pages();
    memset(g_palette, 0, PALETTE_BYTES);
    gfx_set_palette(g_palette);
    cursor_show();
    switch (scene) {
    case 1: quest_flag_set(0x2b); break;
    case 2: case 3: case 4: case 5:
        g_party_col = 0x16; g_party_row = 0xd; g_party_y = 0x8000; g_party_x = 0x8000; g_party_facing = 0;
        snd_music_wait_fade(); snd_music_stop(); group = MUSIC_SCENE_OWN; level_enter(0xc);
        break;
    case 6:
        g_party_col = 0x17; g_party_row = 0x17; g_party_y = 0x8000; g_party_x = 0x8000; g_party_facing = 0x10e;
        snd_music_wait_fade(); snd_music_stop(); group = MUSIC_SCENE_OWN; level_enter(0xc);
        break;
    case 7:
        g_party_col = 2; g_party_row = 0x41; g_party_y = 0x8000; g_party_x = 0x8000; g_party_facing = 0x10e;
        snd_music_wait_fade(); snd_music_stop(); level_enter(0xb); quest_flag_set(0x25); party_give_item(0x6e); group = MUSIC_SCENE_OWN; level_remove_story_door();
        break;
    case 9:
        g_party_col = 0x15; g_party_row = 0x2b; g_party_facing = 0xb4;
        break;
    }
    if (scene != CINE_SCENE_INTRO && scene != CINE_SCENE_PROLOGUE) {
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
        if (group != MUSIC_SCENE_OWN) {
            if (snd_music_get_group() != -1) { snd_music_fade_out(MUSIC_FADE_TIME); snd_music_wait_fade(); }
            if (group != MUSIC_KEEP_ALL) {
                snd_music_stop();
                snd_music_set_tempo(tempo);
                snd_music_set_volume(volume);
                snd_music_play_fade(group, song, MUSIC_FADE_TIME);
            }
        }
        view_redraw_screen();
        clock_state_pop();
    } else {
        if (snd_music_get_group() != -1) { snd_music_fade_out(MUSIC_FADE_TIME); snd_music_wait_fade(); }
        clock_state_pop();
    }
}

#undef g_cine_buf
/* cine_play: play cut scene `scene` (begin, frames, end).  Scene 7 plays only once (quest flag 0x25, set by its end
   effect).  Returns 1 if the player skipped it with Esc, else 0. */
int cine_play(int scene)
{
    int group, song, tempo, volume, aborted;
    if (scene == 7) { if (quest_flag_test(0x25) == 1) return 0; }
    cine_begin(&scene, &group, &song, &tempo, &volume);
    aborted = cine_play_frames();
    cine_end(scene, group, song, tempo, volume);
    return aborted;
}

/* Initialised data of the module. */
char *g_cannot_find = "...Cannot Find";
int g_cine_scene = 0;
int g_cine_handle = 0;
unsigned char g_cine_timed = 0;
unsigned char g_pad_00057f81[3] = { 0x79, 0x70, 0x65 };   /* filler bytes before the next name (alignment in the original: compiler buffer contents); STANDIN: exists only to reproduce the original data layout */
unsigned char *g_cine_buf = 0;
int g_cine_pos = CINE_BUF_SIZE;
unsigned char g_cine_palette_dirty = 0;
unsigned char g_pad_00057f8d[3] = { 0x2c, 0x20, 0x69 };   /* filler bytes before the next name (alignment in the original: compiler buffer contents); STANDIN: exists only to reproduce the original data layout */
int g_cine_frame_delay = 0;
int g_cine_flag_f94 = 1;
struct cine_sequence g_cine_seq = { 0 };
int g_cine_seq_next = 0;
int g_cine_caption_on = 0;
int g_cine_caption_font = 0;
int g_cine_data_start = 0;
int g_cine_resume_pos = 0;
