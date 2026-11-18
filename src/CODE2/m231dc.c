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

#define B00072246_dJ (*(unsigned short *)((char *)&B00072238_dL + 14)) /* STANDIN: view, B00072238_dL + 0xe */
extern unsigned char B00072238_dL[];
#define B0007223a_et (*(short *)((char *)&B00072238_dL + 2)) /* STANDIN: view, B00072238_dL + 0x2 */
#define B0007223e_dx (*(short *)((char *)&B00072238_dL + 6)) /* STANDIN: view, B00072238_dL + 0x6 */
   extern unsigned char B00072238_dL[];
#define DR_KIND(i) (*(unsigned short *)((char *)&B00072246_dJ + (i) * 0x16))
#define DR_X(i)    (*(short *)((char *)&B0007223e_dx + (i) * 0x16))
#define DR_Y(i)    (*(short *)((char *)&B0007223a_et + (i) * 0x16))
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
/* DAT_00057f98: the picture sequence is running; DAT_00057f9c: frames left in it. As two members of one structure they are
   not -oa register candidates; as two plain globals cine_step_sequence's conflict list has two more memory nodes and the
   allocation tie (ShellSort of equal savings) puts the long read's address into the stream pointer's register (found with
   the 2002 instrument tools/ow1cc.sh, tie round 2026-11-11; confirmed with 10.0a). */
struct CSEQ { int on, left; };
extern struct CSEQ DAT_00057f98;
/* cine_stream_pos @ 00023248: current read position in the resource file */
extern int pf_file_seek(int, int, int); extern int DAT_00057f7c, DAT_00057f88;
int cine_stream_pos(void) { return pf_file_seek(0, 1, DAT_00057f7c) - 0x1f400 + DAT_00057f88; }

extern struct CSEQ DAT_00057f98;
extern int pf_file_seek(int, int, int); extern int DAT_00057f7c, DAT_00057f88;


/* cine_read_u8 @ 00023268 */
extern unsigned char *DAT_00057f84;
extern int DAT_00057f88;
unsigned char cine_read_u8(void) { int i = DAT_00057f88++; return DAT_00057f84[i]; }

extern struct CSEQ DAT_00057f98;
extern int pf_file_seek(int, int, int); extern int DAT_00057f7c, DAT_00057f88;


/* cine_read_u16, cine_read_u32: read a 16-bit / 32-bit value from the resource stream */
extern int DAT_00057f88;
unsigned short cine_read_u16(void) { unsigned short *p = (unsigned short *)(DAT_00057f84 + DAT_00057f88); DAT_00057f88 += 2; return *p; }

extern struct CSEQ DAT_00057f98;
extern int pf_file_seek(int, int, int); extern int DAT_00057f7c, DAT_00057f88;


extern int DAT_00057f88;

int cine_read_u32(void) { int *p = (int *)(DAT_00057f84 + DAT_00057f88); DAT_00057f88 += 4; return *p; }

extern struct CSEQ DAT_00057f98;
extern int pf_file_seek(int, int, int); extern int DAT_00057f7c, DAT_00057f88;


/* cine_read_bytes @ 000232b4: copy n bytes from the resource stream */
/* cine_read_palette @ 000232dc: take the 768-byte palette from the resource stream. It calls cine_read_bytes, which is expanded here; where
   cine_read_palette itself is expanded (cine_run_command, case 0) the nested call stays a call: 10.0a expands one level only */
void *memmove(void *, const void *, unsigned);
extern unsigned char *DAT_00057f84, DAT_0005c355[], DAT_00057f8c; extern int DAT_00057f88;
void cine_read_bytes(void *dst, int n) { memmove(dst, DAT_00057f84 + DAT_00057f88, n); DAT_00057f88 += n; }

extern struct CSEQ DAT_00057f98;
extern int pf_file_seek(int, int, int); extern int DAT_00057f7c, DAT_00057f88;


extern unsigned char *DAT_00057f84, DAT_0005c355[], DAT_00057f8c; extern int DAT_00057f88;

void cine_read_palette(void)
{
    cine_read_bytes(DAT_0005c355, 0x300);
    DAT_00057f8c = 1;
}

extern struct CSEQ DAT_00057f98;
extern int pf_file_seek(int, int, int); extern int DAT_00057f7c, DAT_00057f88;


/* cine_decode_rle_frame @ 0002330c: decode the 400 run-length coded 320-pixel rows of the resource stream to the screen */
void *memmove(void *, const void *, unsigned); extern void gfx_put_linear_row(unsigned char *, int, int, int, int);
extern unsigned char *DAT_00057f84, DAT_0005759c[]; extern int DAT_00057f88, DAT_0005c050;
void cine_decode_rle_frame(void)
{
    int row, x, n; unsigned char c, *dst, v;
    for (row = 0; row < 400; row++) {
        dst = DAT_0005759c;
        x = 0;
        do {
            c = DAT_00057f84[DAT_00057f88++];
            if (c < 0x80) {
                n = c + 1;
                x += n;
                memmove(dst, DAT_00057f84 + DAT_00057f88, n);
                dst += n;
                DAT_00057f88 += n;
            } else if (c > 0x80) {
                n = 0x101 - c;
                x += n;
                v = DAT_00057f84[DAT_00057f88++];
                while (n) {
                    *dst++ = v;
                    n--;
                }
            }
        } while (x < 0x140);
        gfx_put_linear_row(DAT_0005759c, row, 0, 0x50, DAT_0005c050);
    }
}

extern struct CSEQ DAT_00057f98;
extern int pf_file_seek(int, int, int); extern int DAT_00057f7c, DAT_00057f88;


/* cine_draw_delta_picture @ 000233cc: draw a run-length encoded picture from the script data (-oa: the script read offset DAT_00057f88 is cached in ebp; words come through an inlined reader) */
extern void gfx_set_draw_page(unsigned char), pf_video_put_pixel(int, int, int); 
extern int DAT_00057f88;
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

extern struct CSEQ DAT_00057f98;
extern int pf_file_seek(int, int, int); extern int DAT_00057f7c, DAT_00057f88;


/* cine_step_sequence @ 00023488: step the scripted picture sequence (one frame per call) */
 extern int pf_file_seek(int, int, int);
extern int DAT_00057f88, DAT_00057fa0, DAT_00057fac, DAT_00057fb0, DAT_00057f7c, DAT_00057f94, DAT_0005c050;
void cine_step_sequence(void)
{
    if (DAT_00057f98.on) {
        if (--DAT_00057f98.left == 0) {
            pf_file_seek(DAT_00057fb0, 0, DAT_00057f7c);
            DAT_00057f88 = 0x1f400;
            DAT_00057f98.on = 0;
            DAT_00057f94 = 0;
            return;
        }
        DAT_00057f88 += 6;
        cine_draw_delta_picture(DAT_0005c050);
        pf_file_seek(DAT_00057fa0, 0, DAT_00057f7c);
        DAT_00057f88 = 0x1f400;
    } else {
        DAT_00057f98.left = cine_read_u16();
        DAT_00057fa0 = cine_read_u32() + DAT_00057fac;
        cine_draw_delta_picture(DAT_0005c050);
        DAT_00057fb0 = cine_stream_pos();
        pf_file_seek(DAT_00057fa0, 0, DAT_00057f7c);
        DAT_00057f88 = 0x1f400;
        DAT_00057f98.on = 1;
    }
}

extern struct CSEQ DAT_00057f98;
extern int pf_file_seek(int, int, int); extern int DAT_00057f7c, DAT_00057f88;


/* cine_run_command @ 000235c4: read and run one command of the cut-scene script: palette, clear, fades, sounds, music, text */
void *memset(void *, int, unsigned);
extern void pf_file_read(void *, unsigned, int), pf_video_fill_rect(int, int, int, int, int), gfx_set_palette(unsigned char *);
extern void cine_unpack_rle_frame(int), cine_apply_column_delta(int), cine_copy_planar_picture(int), snd_music_fade_out(int), snd_music_wait_fade(void), snd_music_set_tempo(int), snd_music_set_volume(int), snd_music_play_fade(int, int, int);
extern void snd_sfx_queue(int, int, int, int), snd_play_voice(int), res_string_get(void *, int);
extern int DAT_00057f7c, DAT_00057f88, DAT_00057f78, DAT_00057fa4, DAT_00057fa8, DAT_0005c050, B000758d0_jK;
extern unsigned char DAT_00057f80, DAT_00057f8c, DAT_0005c355[], DAT_0005759c[];
void cine_run_command(void)
{
    int len; unsigned short type; short b, a, x; short *q;
    pf_file_read(&type, 2, DAT_00057f7c);
    pf_file_read(&len, 4, DAT_00057f7c);
    pf_file_read(DAT_00057f84, len, DAT_00057f7c);
    DAT_00057f88 = 0;
    switch (type) {
    case 0: cine_read_palette(); break;
    case 1: pf_video_fill_rect(0, 0, 0x190, 0x140, 0); memset(DAT_0005c355, 0, 0x300); gfx_set_palette(DAT_0005c355); break;
    case 2: cine_unpack_rle_frame(DAT_0005c050); break;
    case 3: DAT_00057f80 = 1; cine_apply_column_delta(DAT_0005c050); break;
    case 4: cine_step_sequence(); break;
    case 8: DAT_00057f80 = 1; cine_copy_planar_picture(DAT_0005c050); break;
    case 5:
        q = (short *)DAT_00057f84;
        x = *q++;
        DAT_00057f88 = 4;
        b = *q;
        a = x;
        if (x == 0x15 && DAT_00057f78 == 0xb) a = 0x30;
        snd_music_fade_out(0x9c4);
        snd_music_wait_fade();
        snd_music_set_tempo(100);
        snd_music_set_volume(100);
        snd_music_play_fade(a, b + 1, 0x9c4);
        break;
    case 6:
        a = ((short *)DAT_00057f84)[0];
        DAT_00057f88 = 2;
        if (a == 3 || a == 0xf || a == 0x88) break;
        snd_sfx_queue(a + B000758d0_jK, 0xff, 0, 1);
        break;
    case 9:
        a = ((short *)DAT_00057f84)[0];
        DAT_00057f88 = 2;
        snd_play_voice(a);
        break;
    case 7:
        q = (short *)DAT_00057f84;
        a = *q++;
        x = *q;
        DAT_00057f88 = 4;
        DAT_00057fa8 = (unsigned short)x;
        if (!a) {
            pf_video_fill_rect(0x140, 0, 0x50, 0x140, 0);
            DAT_00057fa4 = 0;
        } else {
            res_string_get(DAT_0005759c, a + 0x324);
            DAT_00057fa4 = 1;
        }
        break;
    }
}

/* ---- from build/var/mod/parts/p23834.c */
extern void cine_run_command(void); /* module prototype */
#define DAT_0005759c ((char *)DAT_0005759c)
/* cine_play_frames @ 00023834: play the frames of the current cut scene from the script file; 1 when aborted with Esc (the frame source is an if/else of two calls: a ?: argument would force an ebp frame) */
extern void pf_file_read(void *, unsigned, int), gfx_set_draw_page(unsigned char), gfx_set_show_page(unsigned char), sys_frame_mark(void), pf_ticks(void), sys_poll_quit(void);
extern void pf_video_fill_rect(int, int, int, int, int), pf_video_copy_page(int), snd_sfx_flush_queue(void), gfx_set_palette(unsigned char *), sys_wait_ticks(unsigned, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, char *, int), pf_key_peek(void);
extern int DAT_00057f7c, DAT_00057f90, DAT_00057fa4, DAT_00057fa8, DAT_0005c050, B00062c10_h8, DAT_00057f94; extern unsigned char DAT_00057f80, DAT_00057f8c, DAT_0005c355[]; 
int cine_play_frames(void)
{
    unsigned short nfr, n, k, j; int r;
    r = 0;
    DAT_00057f90 = 0;
    pf_file_read(&nfr, 2, DAT_00057f7c);
    pf_file_read(&DAT_00057f90, 2, DAT_00057f7c);
    gfx_set_draw_page(DAT_0005c050);
    gfx_set_show_page(DAT_0005c050 ^ 1);
    for (k = 0; k < nfr; k++) {
        sys_frame_mark();
        pf_ticks();
        DAT_00057f80 = 0;
        pf_file_read(&n, 2, DAT_00057f7c);
        for (j = 0; j < n; j++) {
            cine_run_command();
            sys_poll_quit();
        }
        if (DAT_00057fa4) {
            pf_video_fill_rect(0x140, 0, 0x50, 0x140, 0);
            gfx_draw_text_wrapped(1, 0x140, 0, 0x10, 0x140, DAT_0005759c, DAT_00057fa8);
        }
        pf_video_copy_page(DAT_0005c050 ^ 1);
        snd_sfx_flush_queue();
        if (DAT_00057f8c) {
            gfx_set_palette(DAT_0005c355);
            DAT_00057f8c = 0;
        }
        if (DAT_00057f80) sys_wait_ticks(B00062c10_h8, 0); else sys_wait_ticks(DAT_00057f90, 0);
        sys_poll_quit();
        if (pf_key_peek() == 0x1b) {
            r = 1;
            break;
        }
        DAT_00057f94 = 1;
    }
    return r;
}

#undef DAT_0005759c
/* ---- from build/var/mod/parts/p239ac.c */
/* cine_open_file @ 000239ac: open cutscene file n (path\CINEnn.ANM); if it is missing restore the palette and abort with "<path>...Cannot Find"; returns the handle, rewound */
#include <string.h>
#define DAT_0005759c ((char *)DAT_0005759c)
extern char DAT_0005f061[], *DAT_00057f74; extern unsigned char DAT_0005c054[];
extern int pf_file_open_read(char *); extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), sys_fatal(char *), pf_file_seek(int, int, int);
int cine_open_file(int n)
{
    char name[11] = "CINE00.ANM"; int fh;
    name[4] = n / 10 + '0';
    name[5] = n % 10 + '0';
    strcpy(DAT_0005759c, DAT_0005f061);
    strcat(DAT_0005759c, "\\");
    strcat(DAT_0005759c, name);
    fh = pf_file_open_read(DAT_0005759c);
    if (fh == -1) {
        pal_load(DAT_0005c054, 0, 0, "COLORS", 0x100);
        gfx_set_palette(DAT_0005c054);
        strcat(DAT_0005759c, DAT_00057f74);
        sys_fatal(DAT_0005759c);
    }
    pf_file_seek(0, 0, fh);
    return fh;
}

#undef DAT_0005759c
/* ---- from build/var/mod/parts/p23ad8.c */
extern int cine_open_file(int n); /* module prototype */
#define pf_file_seek ((int (*)(int, int, int))pf_file_seek)
/* cine_begin @ 00023ad8: set up scene *mode: save the audio state (except mode 12), adjust the mode to the party, open its data stream */
extern void clock_state_push(int), snd_music_fade_out(int), cursor_hide(void); extern int snd_music_get_song(void), snd_music_get_group(void), snd_music_get_tempo(void), snd_music_get_volume(void); extern void *mem_alloc(int);
extern unsigned char B000718e0_iO[];
#define B000718f0_hO ((char *)((char *)&B000718e0_iO + 16)) /* STANDIN: view, B000718e0_iO + 0x10 */
 extern int B00062c10_h8, DAT_00057f78, DAT_00057f88, DAT_00057f94, DAT_00057fa4, DAT_00057fa0, DAT_00057fb0, DAT_00057f7c, DAT_00057fac;
extern unsigned char DAT_00057f8c;
/* struct CSEQ: defined above */   /* DAT_00057f98, DAT_00057f9c: see f23248.c */
extern struct CSEQ DAT_00057f98;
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
        for (k = 0; k < 4; k++) if (!(*(unsigned short *)(B000718f0_hO + k * 0x248) & 0x8000)) n++;
        mode += n - 1;
    }
    if (mode == 10) {
        n = 0;
        for (k = 0; k < 4; k++)
            if (*(unsigned short *)(B000718f0_hO + k * 0x248) < 0x4000 && !(*(unsigned short *)(B000718f0_hO + k * 0x248) & 0x80)) n++;
        if (!n) mode = 0xb;
    }
    DAT_00057f78 = mode;
    fd = cine_open_file(mode);
    DAT_00057f88 = 0x1f400;
    DAT_00057f8c = 0;
    DAT_00057f94 = 1;
    DAT_00057f98.on = 0;
    DAT_00057fa4 = 0;
    DAT_00057f98.left = 0;
    DAT_00057fa0 = 0;
    DAT_00057fb0 = 0;
    DAT_00057f7c = fd;
    DAT_00057fac = pf_file_seek(0, 1, fd);
    DAT_00057f84 = mem_alloc(0x1f400);
    *pmode = mode;
    *a = v2;
    *b = v1;
    *c = v3;
    *d = v4;
}

#undef pf_file_seek
/* ---- from build/var/mod/parts/p23c88.c */
extern void level_remove_story_door(void); /* module prototype */
#define DAT_00057f84 ((void *)DAT_00057f84)
/* cine_end @ 00023c88: end the cut scene: close its file, restore the game screen, place the party where the scene leads, restart the music s (vol v, pan p, fade f) */
void *memset(void *, int, unsigned);
extern void mem_free(void *), pf_file_close(int), FUN_0001ec1c(void), snd_sfx_stop(void), snd_music_fade_out(int), gfx_clear_both_pages(void), gfx_set_palette(unsigned char *), cursor_show(void);
extern void quest_flag_set(int), snd_music_wait_fade(void), snd_music_stop(void), level_enter(int), party_give_item(int), pal_load(unsigned char *, int, int, char *, int);
extern void snd_music_set_tempo(int), snd_music_set_volume(int), snd_music_play_fade(int, int, int), view_redraw_screen(void), clock_state_pop(void);
extern int snd_music_get_group(void);
 extern int DAT_00057f7c, DAT_0005c658, DAT_0005c034;
extern short B000755d0_ao;
#define B000755d2_ai (*(short *)((char *)&B000755d0_ao + 2)) /* STANDIN: view, B000755d0_ao + 0x2 */
extern short B000755d4_ak;
#define B000755d6_ae (*(short *)((char *)&B000755d4_ak + 2)) /* STANDIN: view, B000755d4_ak + 0x2 */
extern short B000755d0_ao, B000755d4_ak;
extern unsigned char DAT_0005c054[];
void cine_end(int sc, int s, int v, int f, int p)
{
    mem_free(DAT_00057f84);
    pf_file_close(DAT_00057f7c);
    if (sc == 10 || sc == 11) FUN_0001ec1c();
    snd_sfx_stop();
    snd_music_fade_out(0x9c4);
    gfx_clear_both_pages();
    memset(DAT_0005c054, 0, 0x300);
    gfx_set_palette(DAT_0005c054);
    cursor_show();
    switch (sc) {
    case 1: quest_flag_set(0x2b); break;
    case 2: case 3: case 4: case 5:
        B000755d2_ai = 0x16; B000755d6_ae = 0xd; B000755d4_ak = 0x8000; B000755d0_ao = 0x8000; DAT_0005c658 = 0;
        snd_music_wait_fade(); snd_music_stop(); s = -2; level_enter(0xc);
        break;
    case 6:
        B000755d2_ai = 0x17; B000755d6_ae = 0x17; B000755d4_ak = 0x8000; B000755d0_ao = 0x8000; DAT_0005c658 = 0x10e;
        snd_music_wait_fade(); snd_music_stop(); s = -2; level_enter(0xc);
        break;
    case 7:
        B000755d2_ai = 2; B000755d6_ae = 0x41; B000755d4_ak = 0x8000; B000755d0_ao = 0x8000; DAT_0005c658 = 0x10e;
        snd_music_wait_fade(); snd_music_stop(); level_enter(0xb); quest_flag_set(0x25); party_give_item(0x6e); s = -2; level_remove_story_door();
        break;
    case 9:
        B000755d2_ai = 0x15; B000755d6_ae = 0x2b; DAT_0005c658 = 0xb4;
        break;
    }
    if (sc != 0 && sc != 12) {
        pal_load(DAT_0005c054, 0, DAT_0005c034, "COLORS", 0x100);
        gfx_set_palette(DAT_0005c054);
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

#undef DAT_00057f84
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
char *DAT_00057f74 = "...Cannot Find";
int DAT_00057f78 = 0;
int DAT_00057f7c = 0;
unsigned char DAT_00057f80 = 0;
unsigned char DAT_00057f81[3] = { 0x79, 0x70, 0x65 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
unsigned char *DAT_00057f84 = 0;
int DAT_00057f88 = 0x1f400;
unsigned char DAT_00057f8c = 0;
unsigned char DAT_00057f8d[3] = { 0x2c, 0x20, 0x69 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int DAT_00057f90 = 0;
int DAT_00057f94 = 1;
struct CSEQ DAT_00057f98 = { 0 };
int DAT_00057fa0 = 0;
int DAT_00057fa4 = 0;
int DAT_00057fa8 = 0;
int DAT_00057fac = 0;
int DAT_00057fb0 = 0;
/* ---- end of module data _DATA */
