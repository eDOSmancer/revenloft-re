#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int B00062c10_h8;
/* BSS end */
/* Module: level_remove_story_door, cine_stream_pos, cine_read_u8, cine_read_u16, cine_read_u32, cine_read_bytes, cine_read_palette,
   cine_decode_rle_frame, cine_draw_delta_picture, cine_step_sequence, cine_run_command, cine_play_frames, cine_open_file, cine_begin,
   cine_end, cine_play */
/* ---- from build/var/mod/parts/p231dc.c */
/* level_remove_story_door @ 000231dc: remove the 0x3c door at (13, 31) from the door list.
   The door count is the third short of a block of list counts at 0x758a2 (entities, ?, doors; f271fc saves it
   with &DAT_000758a6). Declared as a plain global, -oa makes it
   a register candidate (OW cg conflict.c: N_MEMORY names get conflicts under RELAX_ALIAS) and it is cached in si
   for the whole function, which the original does not do; as a struct member it stays in memory (observed,
   2026-11-10). Matches with and without -oa. */
#include "world.h"
void *memmove(void *, const void *, unsigned);

#define g_fixture0_type (*(unsigned short *)((char *)&B00072238_dL + 14)) /* STANDIN: view, B00072238_dL + 0xe */
extern unsigned char B00072238_dL[];
#define g_fixture0_row (*(short *)((char *)&B00072238_dL + 2)) /* STANDIN: view, B00072238_dL + 0x2 */
#define g_fixture0_col (*(short *)((char *)&B00072238_dL + 6)) /* STANDIN: view, B00072238_dL + 0x6 */
   extern unsigned char B00072238_dL[];
#define DR_KIND(i) (*(unsigned short *)((char *)&g_fixture0_type + (i) * 0x16))
#define DR_X(i)    (*(short *)((char *)&g_fixture0_col + (i) * 0x16))
#define DR_Y(i)    (*(short *)((char *)&g_fixture0_row + (i) * 0x16))
void level_remove_story_door(void)
{
    int i;
    for (i = 0; i < B00075618_b1.ndoor; i++) {
        if (DR_Y(i) == 0x1f && DR_X(i) == 0xd && DR_KIND(i) == 0x3c) {
            memmove(B00072238_dL + i * 0x16, B00072238_dL + (i + 1) * 0x16, (B00075618_b1.ndoor - i - 1) * 0x16);
            B00075618_b1.ndoor--;
            return;
        }
    }
}

#undef DR_KIND
#undef DR_X
#undef DR_Y
/* ---- from build/var/mod/parts/p23248.c */
/* cine_stream_pos..cine_run_command: the cut-scene stream readers and the script step/command functions of module 0x231dc, in one
   file as in the module (recipe 26): cine_draw_delta_picture and cine_step_sequence expand the readers cine_read_u16/cine_read_u32, and
   cine_run_command expands cine_read_palette and cine_step_sequence. */
/* g_cine_seq: the picture sequence is running; DAT_00057f9c: frames left in it. As two members of one structure they are
   not -oa register candidates; as two plain globals cine_step_sequence's conflict list has two more memory nodes and the
   allocation tie (ShellSort of equal savings) puts the long read's address into the stream pointer's register (found with
   the 2002 instrument tools/ow1cc.sh, tie round 2026-11-11; confirmed with 10.0a). */
struct CSEQ { int on, left; };
extern struct CSEQ g_cine_seq;
/* cine_stream_pos @ 00023248: current read position in the resource file */
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
int cine_stream_pos(void) { return pf_file_seek(0, 1, g_cine_handle) - 0x1f400 + g_cine_pos; }

extern struct CSEQ g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_read_u8 @ 00023268 */
extern unsigned char *g_cine_buf;
extern int g_cine_pos;
unsigned char cine_read_u8(void) { int i = g_cine_pos++; return g_cine_buf[i]; }

extern struct CSEQ g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_read_u16, cine_read_u32: read a 16-bit / 32-bit value from the resource stream */
extern int g_cine_pos;
unsigned short cine_read_u16(void) { unsigned short *p = (unsigned short *)(g_cine_buf + g_cine_pos); g_cine_pos += 2; return *p; }

extern struct CSEQ g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


extern int g_cine_pos;

int cine_read_u32(void) { int *p = (int *)(g_cine_buf + g_cine_pos); g_cine_pos += 4; return *p; }

extern struct CSEQ g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_read_bytes @ 000232b4: copy n bytes from the resource stream */
/* cine_read_palette @ 000232dc: take the 768-byte palette from the resource stream. It calls cine_read_bytes, which is expanded here; where
   cine_read_palette itself is expanded (cine_run_command, case 0) the nested call stays a call: 10.0a expands one level only */
void *memmove(void *, const void *, unsigned);
extern unsigned char *g_cine_buf, g_palette_backup[], g_cine_palette_dirty; extern int g_cine_pos;
void cine_read_bytes(void *dst, int n) { memmove(dst, g_cine_buf + g_cine_pos, n); g_cine_pos += n; }

extern struct CSEQ g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


extern unsigned char *g_cine_buf, g_palette_backup[], g_cine_palette_dirty; extern int g_cine_pos;

void cine_read_palette(void)
{
    cine_read_bytes(g_palette_backup, 0x300);
    g_cine_palette_dirty = 1;
}

extern struct CSEQ g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_decode_rle_frame @ 0002330c: decode the 400 run-length coded 320-pixel rows of the resource stream to the screen */
void *memmove(void *, const void *, unsigned); extern void gfx_put_linear_row(unsigned char *, int, int, int, int);
extern unsigned char *g_cine_buf, g_text_buf[]; extern int g_cine_pos, g_draw_page;
void cine_decode_rle_frame(void)
{
    int row, x, n; unsigned char c, *dst, v;
    for (row = 0; row < 400; row++) {
        dst = g_text_buf;
        x = 0;
        do {
            c = g_cine_buf[g_cine_pos++];
            if (c < 0x80) {
                n = c + 1;
                x += n;
                memmove(dst, g_cine_buf + g_cine_pos, n);
                dst += n;
                g_cine_pos += n;
            } else if (c > 0x80) {
                n = 0x101 - c;
                x += n;
                v = g_cine_buf[g_cine_pos++];
                while (n) {
                    *dst++ = v;
                    n--;
                }
            }
        } while (x < 0x140);
        gfx_put_linear_row(g_text_buf, row, 0, 0x50, g_draw_page);
    }
}

extern struct CSEQ g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_draw_delta_picture @ 000233cc: draw a run-length encoded picture from the script data (-oa: the script read offset g_cine_pos is cached in ebp; words come through an inlined reader) */
extern void gfx_set_draw_page(unsigned char), pf_video_put_pixel(int, int, int); 
extern int g_cine_pos;
void cine_draw_delta_picture(int c)
{
    int n, m, cnt, x, y;
    gfx_set_draw_page(c);
    n = cine_read_u16();
    x = 0;
    for (; n != 0; n--) {
        x += cine_read_u16();
        m = cine_read_u16();
        y = 0;
        for (; m != 0; m--) {
            y += cine_read_u16();
            cnt = cine_read_u16();
            while (cnt--) pf_video_put_pixel(y++, x, cine_read_u8());
        }
    }
}

extern struct CSEQ g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_step_sequence @ 00023488: step the scripted picture sequence (one frame per call) */
 extern int pf_file_seek(int, int, int);
extern int g_cine_pos, g_cine_seq_next, g_cine_data_start, g_cine_resume_pos, g_cine_handle, g_cine_flag_f94, g_draw_page;
void cine_step_sequence(void)
{
    if (g_cine_seq.on) {
        if (--g_cine_seq.left == 0) {
            pf_file_seek(g_cine_resume_pos, 0, g_cine_handle);
            g_cine_pos = 0x1f400;
            g_cine_seq.on = 0;
            g_cine_flag_f94 = 0;
            return;
        }
        g_cine_pos += 6;
        cine_draw_delta_picture(g_draw_page);
        pf_file_seek(g_cine_seq_next, 0, g_cine_handle);
        g_cine_pos = 0x1f400;
    } else {
        g_cine_seq.left = cine_read_u16();
        g_cine_seq_next = cine_read_u32() + g_cine_data_start;
        cine_draw_delta_picture(g_draw_page);
        g_cine_resume_pos = cine_stream_pos();
        pf_file_seek(g_cine_seq_next, 0, g_cine_handle);
        g_cine_pos = 0x1f400;
        g_cine_seq.on = 1;
    }
}

extern struct CSEQ g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;


/* cine_run_command @ 000235c4: read and run one command of the cut-scene script: palette, clear, fades, sounds, music, text */
void *memset(void *, int, unsigned);
extern void pf_file_read(void *, unsigned, int), pf_video_fill_rect(int, int, int, int, int), gfx_set_palette(unsigned char *);
extern void cine_unpack_rle_frame(int), cine_apply_column_delta(int), cine_copy_planar_picture(int), snd_music_fade_out(int), snd_music_wait_fade(void), snd_music_set_tempo(int), snd_music_set_volume(int), snd_music_play_fade(int, int, int);
extern void snd_sfx_queue(int, int, int, int), snd_play_voice(int), res_string_get(void *, int);
extern int g_cine_handle, g_cine_pos, g_cine_scene, g_cine_caption_on, g_cine_caption_font, g_draw_page, B000758d0_jK;
extern unsigned char g_cine_timed, g_cine_palette_dirty, g_palette_backup[], g_text_buf[];
void cine_run_command(void)
{
    int len; unsigned short type; short b, a, x; short *q;
    pf_file_read(&type, 2, g_cine_handle);
    pf_file_read(&len, 4, g_cine_handle);
    pf_file_read(g_cine_buf, len, g_cine_handle);
    g_cine_pos = 0;
    switch (type) {
    case 0: cine_read_palette(); break;
    case 1: pf_video_fill_rect(0, 0, 0x190, 0x140, 0); memset(g_palette_backup, 0, 0x300); gfx_set_palette(g_palette_backup); break;
    case 2: cine_unpack_rle_frame(g_draw_page); break;
    case 3: g_cine_timed = 1; cine_apply_column_delta(g_draw_page); break;
    case 4: cine_step_sequence(); break;
    case 8: g_cine_timed = 1; cine_copy_planar_picture(g_draw_page); break;
    case 5:
        q = (short *)g_cine_buf;
        x = *q++;
        g_cine_pos = 4;
        b = *q;
        a = x;
        if (x == 0x15 && g_cine_scene == 0xb) a = 0x30;
        snd_music_fade_out(0x9c4);
        snd_music_wait_fade();
        snd_music_set_tempo(100);
        snd_music_set_volume(100);
        snd_music_play_fade(a, b + 1, 0x9c4);
        break;
    case 6:
        a = ((short *)g_cine_buf)[0];
        g_cine_pos = 2;
        if (a == 3 || a == 0xf || a == 0x88) break;
        snd_sfx_queue(a + B000758d0_jK, 0xff, 0, 1);
        break;
    case 9:
        a = ((short *)g_cine_buf)[0];
        g_cine_pos = 2;
        snd_play_voice(a);
        break;
    case 7:
        q = (short *)g_cine_buf;
        a = *q++;
        x = *q;
        g_cine_pos = 4;
        g_cine_caption_font = (unsigned short)x;
        if (!a) {
            pf_video_fill_rect(0x140, 0, 0x50, 0x140, 0);
            g_cine_caption_on = 0;
        } else {
            res_string_get(g_text_buf, a + 0x324);
            g_cine_caption_on = 1;
        }
        break;
    }
}

/* ---- from build/var/mod/parts/p23834.c */
extern void cine_run_command(void); /* module prototype */
#define g_text_buf ((char *)g_text_buf)
/* cine_play_frames @ 00023834: play the frames of the current cut scene from the script file; 1 when aborted with Esc (the frame source is an if/else of two calls: a ?: argument would force an ebp frame) */
extern void pf_file_read(void *, unsigned, int), gfx_set_draw_page(unsigned char), gfx_set_show_page(unsigned char), sys_frame_mark(void), pf_ticks(void), sys_poll_quit(void);
extern void pf_video_fill_rect(int, int, int, int, int), pf_video_copy_page(int), snd_sfx_flush_queue(void), gfx_set_palette(unsigned char *), sys_wait_ticks(unsigned, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, char *, int), pf_key_peek(void);
extern int g_cine_handle, g_cine_frame_delay, g_cine_caption_on, g_cine_caption_font, g_draw_page, B00062c10_h8, g_cine_flag_f94; extern unsigned char g_cine_timed, g_cine_palette_dirty, g_palette_backup[]; 
int cine_play_frames(void)
{
    unsigned short nfr, n, k, j; int r;
    r = 0;
    g_cine_frame_delay = 0;
    pf_file_read(&nfr, 2, g_cine_handle);
    pf_file_read(&g_cine_frame_delay, 2, g_cine_handle);
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    for (k = 0; k < nfr; k++) {
        sys_frame_mark();
        pf_ticks();
        g_cine_timed = 0;
        pf_file_read(&n, 2, g_cine_handle);
        for (j = 0; j < n; j++) {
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
        if (g_cine_timed) sys_wait_ticks(B00062c10_h8, 0); else sys_wait_ticks(g_cine_frame_delay, 0);
        sys_poll_quit();
        if (pf_key_peek() == 0x1b) {
            r = 1;
            break;
        }
        g_cine_flag_f94 = 1;
    }
    return r;
}

#undef g_text_buf
/* ---- from build/var/mod/parts/p239ac.c */
/* cine_open_file @ 000239ac: open cutscene file n (path\CINEnn.ANM); if it is missing restore the palette and abort with "<path>...Cannot Find"; returns the handle, rewound */
#include <string.h>
#define g_text_buf ((char *)g_text_buf)
extern char g_res_install_path[], *g_cannot_find; extern unsigned char g_palette[];
extern int pf_file_open_read(char *); extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), sys_fatal(char *), pf_file_seek(int, int, int);
int cine_open_file(int n)
{
    char name[11] = "CINE00.ANM"; int fh;
    name[4] = n / 10 + '0';
    name[5] = n % 10 + '0';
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
/* ---- from build/var/mod/parts/p23ad8.c */
extern int cine_open_file(int n); /* module prototype */
#define pf_file_seek ((int (*)(int, int, int))pf_file_seek)
/* cine_begin @ 00023ad8: set up scene *mode: save the audio state (except mode 12), adjust the mode to the party, open its data stream */
extern void clock_state_push(int), snd_music_fade_out(int), cursor_hide(void); extern int snd_music_get_song(void), snd_music_get_group(void), snd_music_get_tempo(void), snd_music_get_volume(void); extern void *mem_alloc(int);
extern unsigned char B000718e0_iO[];
#define g_member0_flags ((char *)((char *)&B000718e0_iO + 16)) /* STANDIN: view, B000718e0_iO + 0x10 */
 extern int B00062c10_h8, g_cine_scene, g_cine_pos, g_cine_flag_f94, g_cine_caption_on, g_cine_seq_next, g_cine_resume_pos, g_cine_handle, g_cine_data_start;
extern unsigned char g_cine_palette_dirty;
/* struct CSEQ: defined above */   /* g_cine_seq, DAT_00057f9c: see f23248.c */
extern struct CSEQ g_cine_seq;
void cine_begin(int *pmode, int *a, int *b, int *c, int *d)
{
    int v4, v2, v1, v3, mode, n, k, fd;
    mode = *pmode;
    clock_state_push(0);
    if (mode != 0xc) {
        v1 = snd_music_get_song();
        v2 = snd_music_get_group();
        v3 = snd_music_get_tempo();
        v4 = snd_music_get_volume();
        snd_music_fade_out(0x9c4);
        B00062c10_h8 = 6;
    } else {
        B00062c10_h8 = 2;
    }
    cursor_hide();
    if (mode == 2) {
        n = 0;
        for (k = 0; k < 4; k++) if (!(*(unsigned short *)(g_member0_flags + k * 0x248) & 0x8000)) n++;
        mode += n - 1;
    }
    if (mode == 10) {
        n = 0;
        for (k = 0; k < 4; k++)
            if (*(unsigned short *)(g_member0_flags + k * 0x248) < 0x4000 && !(*(unsigned short *)(g_member0_flags + k * 0x248) & 0x80)) n++;
        if (!n) mode = 0xb;
    }
    g_cine_scene = mode;
    fd = cine_open_file(mode);
    g_cine_pos = 0x1f400;
    g_cine_palette_dirty = 0;
    g_cine_flag_f94 = 1;
    g_cine_seq.on = 0;
    g_cine_caption_on = 0;
    g_cine_seq.left = 0;
    g_cine_seq_next = 0;
    g_cine_resume_pos = 0;
    g_cine_handle = fd;
    g_cine_data_start = pf_file_seek(0, 1, fd);
    g_cine_buf = mem_alloc(0x1f400);
    *pmode = mode;
    *a = v2;
    *b = v1;
    *c = v3;
    *d = v4;
}

#undef pf_file_seek
/* ---- from build/var/mod/parts/p23c88.c */
extern void level_remove_story_door(void); /* module prototype */
#define g_cine_buf ((void *)g_cine_buf)
/* cine_end @ 00023c88: end the cut scene: close its file, restore the game screen, place the party where the scene leads, restart the music s (vol v, pan p, fade f) */
void *memset(void *, int, unsigned);
extern void mem_free(void *), pf_file_close(int), credits_run(void), snd_sfx_stop(void), snd_music_fade_out(int), gfx_clear_both_pages(void), gfx_set_palette(unsigned char *), cursor_show(void);
extern void quest_flag_set(int), snd_music_wait_fade(void), snd_music_stop(void), level_enter(int), party_give_item(int), pal_load(unsigned char *, int, int, char *, int);
extern void snd_music_set_tempo(int), snd_music_set_volume(int), snd_music_play_fade(int, int, int), view_redraw_screen(void), clock_state_pop(void);
extern int snd_music_get_group(void);
 extern int g_cine_handle, g_party_facing, g_palette_set;
extern short B000755d0_ao;
#define g_party_col (*(short *)((char *)&B000755d0_ao + 2)) /* STANDIN: view, B000755d0_ao + 0x2 */
extern short B000755d4_ak;
#define g_party_row (*(short *)((char *)&B000755d4_ak + 2)) /* STANDIN: view, B000755d4_ak + 0x2 */
extern short B000755d0_ao, B000755d4_ak;
extern unsigned char g_palette[];
void cine_end(int sc, int s, int v, int f, int p)
{
    mem_free(g_cine_buf);
    pf_file_close(g_cine_handle);
    if (sc == 10 || sc == 11) credits_run();
    snd_sfx_stop();
    snd_music_fade_out(0x9c4);
    gfx_clear_both_pages();
    memset(g_palette, 0, 0x300);
    gfx_set_palette(g_palette);
    cursor_show();
    switch (sc) {
    case 1: quest_flag_set(0x2b); break;
    case 2: case 3: case 4: case 5:
        g_party_col = 0x16; g_party_row = 0xd; B000755d4_ak = 0x8000; B000755d0_ao = 0x8000; g_party_facing = 0;
        snd_music_wait_fade(); snd_music_stop(); s = -2; level_enter(0xc);
        break;
    case 6:
        g_party_col = 0x17; g_party_row = 0x17; B000755d4_ak = 0x8000; B000755d0_ao = 0x8000; g_party_facing = 0x10e;
        snd_music_wait_fade(); snd_music_stop(); s = -2; level_enter(0xc);
        break;
    case 7:
        g_party_col = 2; g_party_row = 0x41; B000755d4_ak = 0x8000; B000755d0_ao = 0x8000; g_party_facing = 0x10e;
        snd_music_wait_fade(); snd_music_stop(); level_enter(0xb); quest_flag_set(0x25); party_give_item(0x6e); s = -2; level_remove_story_door();
        break;
    case 9:
        g_party_col = 0x15; g_party_row = 0x2b; g_party_facing = 0xb4;
        break;
    }
    if (sc != 0 && sc != 12) {
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
        if (s != -2) {
            if (snd_music_get_group() != -1) { snd_music_fade_out(0x9c4); snd_music_wait_fade(); }
            if (s != -1) {
                snd_music_stop();
                snd_music_set_tempo(f);
                snd_music_set_volume(p);
                snd_music_play_fade(s, v, 0x9c4);
            }
        }
        view_redraw_screen();
        clock_state_pop();
    } else {
        if (snd_music_get_group() != -1) { snd_music_fade_out(0x9c4); snd_music_wait_fade(); }
        clock_state_pop();
    }
}

#undef g_cine_buf
/* ---- from build/var/mod/parts/p23ef8.c */
extern int cine_play_frames(void); /* module prototype */
extern void cine_begin(int *pmode, int *a, int *b, int *c, int *d); /* module prototype */
extern void cine_end(int sc, int s, int v, int f, int p); /* module prototype */
/* cine_play @ 00023ef8 */
extern int quest_flag_test(int);   
int cine_play(int a)
{
    int l0, l1, l2, l3, r;
    if (a == 7) { if (quest_flag_test(0x25) == 1) return 0; }
    cine_begin(&a, &l0, &l1, &l2, &l3);
    r = cine_play_frames();
    cine_end(a, l0, l1, l2, l3);
    return r;
}

/* ---- module data _DATA 00057f74-00057fb4 (docs/data/dataown.CODE2.csv: certain (ref; some shared)), generated by tools/data2c.py */
char *g_cannot_find = "...Cannot Find";
int g_cine_scene = 0;
int g_cine_handle = 0;
unsigned char g_cine_timed = 0;
unsigned char g_pad_00057f81[3] = { 0x79, 0x70, 0x65 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
unsigned char *g_cine_buf = 0;
int g_cine_pos = 0x1f400;
unsigned char g_cine_palette_dirty = 0;
unsigned char g_pad_00057f8d[3] = { 0x2c, 0x20, 0x69 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int g_cine_frame_delay = 0;
int g_cine_flag_f94 = 1;
struct CSEQ g_cine_seq = { 0 };
int g_cine_seq_next = 0;
int g_cine_caption_on = 0;
int g_cine_caption_font = 0;
int g_cine_data_start = 0;
int g_cine_resume_pos = 0;
/* ---- end of module data _DATA */
