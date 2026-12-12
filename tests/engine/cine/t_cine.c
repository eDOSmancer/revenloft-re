/* Class 3 characterisation test of the cut-scene module m231dc of CODE.2 (docs/REFACTOR.md, section 5.7): the story-door
   removal, the stream readers, the run-length frame decoder, the delta picture and sequence steppers, the command
   interpreter, the frame loop, the file opener and the begin / end / play functions, from the unmodified object
   build/CODE2/cc/M231DC.OBJ with the logging fakes of tests/unit/f_cine.c (drawing, sound, files, clock: no game logic).
   The scene file is a byte array that the driver fills; the drawing calls are logged with their arguments (the first 60 of a
   case, all counted and chained into a CRC).  The module's own data and bss are real.  Output per case: the result, the
   changed state, the log, and the property "nothing else changed" (CRC of all data stubs and of the module's data / bss,
   without the objects the function may write).
   Notes (not asserted):
   - cine_begin leaves its four audio outputs (*a .. *d) unset for scene 12 (uninitialised locals): not printed for that case;
   - cine_open_file continues after sys_fatal (which never returns in the game) with the handle -1: the log shows what it does;
   - the first byte of every cine_decode_rle_frame row code 0x80 is a no-op (neither a literal nor a run). */
/* branch-review: level_remove_story_door CODE2 (4.S10)
 *   source: src/game/story/cine_end.c at phase3; case ids of tests/expected/code2/cine.txt (`remove_story_door.N` lines)
 *   loop#1  fixtures 0 .. n - 1: bound reached remove_story_door.0 (n = 0) remove_story_door.4 (no record matches); early
 *           return remove_story_door.1 remove_story_door.2 remove_story_door.3
 *   if#1    row 0x1f && column 0xd && type 0x3c (three operands): removed remove_story_door.1 remove_story_door.6; each
 *           operand false alone remove_story_door.4 (row 0x1e, column 0xc, type 0x3d); only the first of two doors
 *           remove_story_door.5
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
/* branch-review: cine_play_frames CODE2 (4.V2)
 *   source: src/engine/cine/player.c at phase3; case ids of tests/expected/code2/cine.txt (`play_frames.N` lines)
 *   loop#1  for frame < frame_count: no pass play_frames.0 (0 frames); exit at the bound play_frames.1 (2 frames)
 *           play_frames.2 (3) play_frames.5 play_frames.6 play_frames.7; early exit (Esc break) play_frames.3
 *           (second frame) play_frames.4 (first frame)
 *   loop#2  for cmd_index < cmd_count: no pass play_frames.3 play_frames.4 (count 0) play_frames.2 (frame 2); exit
 *           at the bound after commands play_frames.1 (2, then 1) play_frames.5 (3) play_frames.7 (1)
 *   if#1    g_cine_caption_on: taken play_frames.2 (all three frames: fill + gfx_draw_text_wrapped); not taken
 *           play_frames.1 play_frames.6 (on at the start, turned off by command 7 of frame 0: no text drawn)
 *   if#2    g_cine_palette_dirty: taken play_frames.1 (frame 1: gfx_set_palette after snd_sfx_flush_queue); not taken
 *           play_frames.1 (frame 0) play_frames.3
 *   if#3    g_cine_timed (delay): taken play_frames.5 (clock_wait_ticks(6,0), header delay 0) play_frames.2 (frame 0:
 *           delta picture, 6 for delay 4); not taken play_frames.1 (clock_wait_ticks(7,0)) play_frames.2 (frames 1, 2: 4)
 *   if#4    pf_key_peek() == KEY_ESCAPE: taken play_frames.3 (peek 27 -> ret=1) play_frames.4; not taken
 *           play_frames.3 (peek 65 first: next frame) play_frames.1 (peek 0)
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 */
/* covers: level_remove_story_door cine_stream_pos cine_read_u8 cine_read_u16 cine_read_u32 cine_read_bytes cine_read_palette cine_decode_rle_frame cine_draw_delta_picture cine_step_sequence cine_run_command cine_play_frames cine_open_file cine_begin cine_end cine_play */
extern void level_remove_story_door(void), cine_read_bytes(void *, int), cine_read_palette(void), cine_decode_rle_frame(void), cine_draw_delta_picture(int),
    cine_step_sequence(void), cine_run_command(void), cine_end(int, int, int, int, int), cine_begin(int *, int *, int *, int *, int *);
extern int cine_stream_pos(void), cine_play_frames(void), cine_open_file(int), cine_play(int);
extern unsigned char cine_read_u8(void); extern unsigned short cine_read_u16(void); extern int cine_read_u32(void);

extern struct party_member g_party[4];
extern unsigned char g_fixtures[450 * 0x16], g_palette_backup[771], g_palette[769], g_res_install_path[80];
extern unsigned char g_cine_timed, g_cine_palette_dirty; extern P32T(uchar) g_cine_buf;
extern int g_cine_pos, g_cine_handle, g_cine_scene, g_cine_frame_delay, g_cine_flag_f94, g_cine_seq_next, g_cine_caption_on, g_cine_caption_font, g_cine_data_start,
    g_cine_resume_pos, g_cine_timed_delay, g_draw_page, g_palette_set, g_party_x, g_party_y, g_party_facing, g_snd_base_ui;
extern struct { int on, left; } g_cine_seq;
extern char g_text_buf[1024];
extern unsigned char t_stubdata_lo, t_stubdata_hi;
/* fakes' controls (f_cine.c) */
extern int fk_log, fk_maxlines, fk_ncalls, fk_fpos, fk_fsize, fk_open_ret, fk_flags_set[256], fk_group, fk_song, fk_tempo, fk_volume, fk_keys[16], fk_nkeys, fk_ikey,
    fk_seek_extra, fk_ticks;
extern unsigned long fk_crc; extern unsigned char fk_file[70000], fk_alloc[0x1f400];

static unsigned char *dlo, *dhi, *blo, *bhi;
static t_span ex[24]; static int nex, bad;
#define EX(ptr, len) do { ex[nex].p = (ptr); ex[nex].n = (len); nex++; } while (0)
static unsigned long snap(void)
{
    return t_crc_except(&t_stubdata_lo, &t_stubdata_hi, ex, nex) ^ (t_crc_except(blo, bhi, ex, nex) * 3) ^ (t_crc_except(dlo, dhi, ex, nex) * 5) ^
           (t_crc_except(g_text_buf, g_text_buf + 1024, ex, nex) * 7) ^ (t_crc_except(fk_alloc, fk_alloc + 8192, ex, nex) * 11);
}
#define RUN(label, stmt) do { unsigned long b_ = snap(); stmt; if (snap() != b_) { bad++; t_line("  !! %s wrote outside its declared set", label); } } while (0)
static void logreset(void) { fk_ncalls = 0; fk_crc = 0; }
static void calls(void) { t_line("  calls=%d crc=%08lx", fk_ncalls, fk_crc); }

/* the module's data, which every function may write in part */
static void ex_cine(void)
{
    EX(&g_cine_pos, 4); EX(&g_cine_handle, 4); EX(&g_cine_scene, 4); EX(&g_cine_timed, 1); EX(&g_cine_buf, 4); EX(&g_cine_palette_dirty, 1); EX(&g_cine_frame_delay, 4);
    EX(&g_cine_flag_f94, 4); EX(&g_cine_seq, 8); EX(&g_cine_seq_next, 4); EX(&g_cine_caption_on, 4); EX(&g_cine_caption_font, 4); EX(&g_cine_data_start, 4);
    EX(&g_cine_resume_pos, 4); EX(&g_cine_timed_delay, 4);
}

/* scene file builder */
static int fp;
static void w8(int v) { fk_file[fp++] = (unsigned char)v; }
static void w16(int v) { w8(v); w8(v >> 8); }
static void w32(long v) { w16((int)v); w16((int)(v >> 16)); }
static void cmd(int type, int len) { int i; w16(type); w32(len); for (i = 0; i < len; i++) w8(i * 5 + type); }
/* data buffer builder (the stream in g_cine_buf) */
static int bp;
static void b8(int v) { fk_alloc[bp++] = (unsigned char)v; }
static void b16(int v) { b8(v); b8(v >> 8); }
static void b32(long v) { b16((int)v); b16((int)(v >> 16)); }

static void reset(void)
{
    memset(fk_file, 0, sizeof fk_file); fp = 0; fk_fpos = 0; fk_fsize = 70000; fk_open_ret = 5; memset(fk_flags_set, 0, sizeof fk_flags_set);
    fk_group = 3; fk_song = 4; fk_tempo = 5; fk_volume = 6; fk_nkeys = 0; fk_ikey = 0; fk_seek_extra = 0; fk_ticks = 100; fk_log = 1; fk_maxlines = 60;
    memset(fk_alloc, 0, 8192); bp = 0; memset(g_text_buf, 0, sizeof g_text_buf);
    P32_SET(g_cine_buf, fk_alloc); g_cine_pos = 0x1f400; g_cine_handle = 7; g_cine_scene = 0; g_cine_timed = 0; g_cine_palette_dirty = 0; g_cine_frame_delay = 0; g_cine_flag_f94 = 1;
    g_cine_seq.on = 0; g_cine_seq.left = 0; g_cine_seq_next = 0; g_cine_caption_on = 0; g_cine_caption_font = 0; g_cine_data_start = 0; g_cine_resume_pos = 0; g_cine_timed_delay = 6;
    g_draw_page = 0; g_palette_set = 3; g_party_x = 0x12345678; g_party_y = 0x23456789; g_party_facing = 99; g_snd_base_ui = 1000;
    memset(g_party, 0, sizeof g_party); memset(g_fixtures, 0, 22 * 8); g_level_header.n_fixtures = 0; memset(g_palette_backup, 0, 771); memset(g_palette, 0x55, 769);
    strcpy((char *)g_res_install_path, "C:\\RAV");
}
static void state(void)
{
    t_line("  pos=%d handle=%d scene=%d timed=%d dirty=%d delay=%d f94=%d seq=%d/%d next=%d caption=%d/%d start=%d resume=%d tdelay=%d page=%d", g_cine_pos, g_cine_handle,
           g_cine_scene, g_cine_timed, g_cine_palette_dirty, g_cine_frame_delay, g_cine_flag_f94, g_cine_seq.on, g_cine_seq.left, g_cine_seq_next, g_cine_caption_on,
           g_cine_caption_font, g_cine_data_start, g_cine_resume_pos, g_cine_timed_delay, g_draw_page);
}

extern void cine_story_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    int i, j, k, r, mode, o1, o2, o3, o4;
#ifdef TEST_MODULAR
    cine_story_register();   /* step 3.9z: the game registers its hooks with the engine at start-up (the reference has them built in) */
#endif
    t_check("region m231dc.bss known", t_region("m231dc.bss", &blo, &bhi), 1);
    t_check("region m231dc.data known", t_region("m231dc.data", &dlo, &dhi), 1);

    /* ================= level_remove_story_door ================= */
    {
        /* each record: row, col, kind of the fixture (22 bytes each at +2 / +6 / +0xe); the door is row 0x1f, column 0xd, kind 0x3c */
        static const int T[8][4][3] = {
            { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } },                                      /* n = 0 */
            { { 5, 5, 5 }, { 0x1f, 0xd, 0x3c }, { 6, 6, 6 }, { 0, 0, 0 } },                              /* middle */
            { { 0x1f, 0xd, 0x3c }, { 6, 6, 6 }, { 0, 0, 0 }, { 0, 0, 0 } },                              /* first of two */
            { { 5, 5, 5 }, { 6, 6, 6 }, { 0x1f, 0xd, 0x3c }, { 0, 0, 0 } },                              /* last */
            { { 0x1e, 0xd, 0x3c }, { 0x1f, 0xc, 0x3c }, { 0x1f, 0xd, 0x3d }, { 0x20, 0xd, 0x3c } },      /* every field off by one: none */
            { { 5, 5, 5 }, { 0x1f, 0xd, 0x3c }, { 0x1f, 0xd, 0x3c }, { 9, 9, 9 } },                      /* two doors: only the first goes */
            { { 0x1f, 0xd, 0x3c }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } },                              /* the only one */
            { { 0x1f, 0xd, 0x3c }, { 0x1f, 0xd, 0x3c }, { 0x1f, 0xd, 0x3c }, { 0x1f, 0xd, 0x3c } } };    /* all four */
        static const int N[8] = { 0, 3, 2, 3, 4, 4, 1, 4 };
        for (i = 0; i < 8; i++) {
            reset(); memset(g_fixtures, 0, 22 * 6);
            for (j = 0; j < 4; j++) {
                memset(g_fixtures + j * 22, 0x10 + j, 22);
                *(short *)(g_fixtures + j * 22 + 2) = (short)T[i][j][0]; *(short *)(g_fixtures + j * 22 + 6) = (short)T[i][j][1]; *(short *)(g_fixtures + j * 22 + 0xe) = (short)T[i][j][2];
            }
            g_level_header.n_fixtures = (short)N[i];
            nex = 0; EX(g_fixtures, 22 * 6); EX(&g_level_header.n_fixtures, 2); logreset();
            t_line("remove_story_door.%d n=%d", i, N[i]); RUN("level_remove_story_door", level_remove_story_door());
            t_line("  n=%d records: %02x %02x %02x %02x %02x %02x crc=%08lx", g_level_header.n_fixtures, g_fixtures[0], g_fixtures[22], g_fixtures[44], g_fixtures[66], g_fixtures[88], g_fixtures[110],
                   t_crc(0, g_fixtures, 22 * 6));
        }
    }

    /* ================= cine_stream_pos ================= */
    {
        static const int F[] = { 0x1f400, 0x1f400 + 1000, 0x2f400, 100, 0, 0x1f3ff };
        static const int P[] = { 0x1f400, 0x1f400, 10, 0, 0x1f400, 1 };
        for (i = 0; i < 6; i++) {
            reset(); fk_fpos = F[i]; g_cine_pos = P[i]; g_cine_handle = 20 + i; nex = 0; logreset();
            t_line("stream_pos.%d file=%d pos=%d", i, F[i], P[i]); RUN("cine_stream_pos", r = cine_stream_pos()); t_line("  ret=%d file=%d", r, fk_fpos); calls();
        }
    }

    /* ================= cine_read_u8 / u16 / u32 / bytes / palette ================= */
    {
        reset(); t_seed(31); for (i = 0; i < 1024; i++) fk_alloc[i] = (unsigned char)t_rand();
        fk_alloc[10] = 0xff; fk_alloc[11] = 0xff; fk_alloc[12] = 0xff; fk_alloc[13] = 0xff; fk_alloc[20] = 0x80; fk_alloc[21] = 0; fk_alloc[22] = 0; fk_alloc[23] = 0x80;
        for (i = 0; i < 12; i++) {
            static const int PO[12] = { 0, 1, 2, 3, 10, 11, 20, 21, 33, 63, 100, 500 };
            g_cine_pos = PO[i]; nex = 0; EX(&g_cine_pos, 4); logreset();
            RUN("cine_read_u8", r = cine_read_u8()); t_line("read_u8 at %d -> %d pos=%d", PO[i], r, g_cine_pos);
            g_cine_pos = PO[i]; RUN("cine_read_u16", r = cine_read_u16()); t_line("read_u16 at %d -> %d pos=%d", PO[i], r, g_cine_pos);
            g_cine_pos = PO[i]; RUN("cine_read_u32", r = cine_read_u32()); t_line("read_u32 at %d -> %d (%08x) pos=%d", PO[i], r, r, g_cine_pos);
        }
        for (i = 0; i < 5; i++) {
            static const int PO[5] = { 0, 3, 100, 7, 600 }, NB[5] = { 0, 1, 5, 40, 300 };
            memset(g_text_buf, 0xaa, 400); g_cine_pos = PO[i]; nex = 0; EX(&g_cine_pos, 4); EX(g_text_buf, 400);
            RUN("cine_read_bytes", cine_read_bytes(g_text_buf, NB[i]));
            t_line("read_bytes at %d n=%d pos=%d crc=%08lx tail=%02x", PO[i], NB[i], g_cine_pos, t_crc(0, g_text_buf, 400), (unsigned char)g_text_buf[NB[i]]);
        }
        for (i = 0; i < 2; i++) {
            memset(g_palette_backup, 0x11, 771); g_cine_palette_dirty = 0; g_cine_pos = i * 0x20; nex = 0; EX(&g_cine_pos, 4); EX(g_palette_backup, 768); EX(&g_cine_palette_dirty, 1);
            RUN("cine_read_palette", cine_read_palette());
            t_line("read_palette.%d pos=%d dirty=%d crc=%08lx tail=%02x%02x%02x", i, g_cine_pos, g_cine_palette_dirty, t_crc(0, g_palette_backup, 768), g_palette_backup[768], g_palette_backup[769],
                   g_palette_backup[770]);
        }
    }

    /* ================= cine_decode_rle_frame: 400 rows of random runs ================= */
    for (k = 0; k < 3; k++) {
        reset(); t_seed(100 + k); g_draw_page = k & 1; bp = 0;
        for (i = 0; i < 400; i++) {
            int x = 0;
            do {
                int t = (int)t_rand_n(10), n;
                if (k == 2 && i % 3 == 0) { b8(127); for (j = 0; j < 128; j++) b8(i + j); b8(127); for (j = 0; j < 128; j++) b8(j * 3); b8(63); for (j = 0; j < 64; j++) b8(j); x = 320; }
                else if (t < 4) { n = 1 + (int)t_rand_n(64); b8(n - 1); for (j = 0; j < n; j++) b8((int)t_rand()); x += n; }
                else if (t < 9) { n = 2 + (int)t_rand_n(127); b8(0x101 - n); b8((int)t_rand()); x += n; }
                else b8(0x80);                                                    /* code 0x80: nothing */
            } while (x < 320);
        }
        g_cine_pos = 0; nex = 0; EX(&g_cine_pos, 4); EX(g_text_buf, 1024); logreset(); fk_maxlines = 6;
        t_line("decode_rle_frame.%d stream %d bytes page %d", k, bp, g_draw_page); RUN("cine_decode_rle_frame", cine_decode_rle_frame());
        t_line("  pos=%d textbuf crc=%08lx", g_cine_pos, t_crc(0, g_text_buf, 1024)); calls();
    }

    /* ================= cine_draw_delta_picture ================= */
    for (i = 0; i < 5; i++) {
        reset(); bp = 0;
        switch (i) {
        case 0: b16(0); break;                                                                    /* no columns */
        case 1: b16(1); b16(3); b16(1); b16(2); b16(2); b8(11); b8(12); break;                       /* one column, one run */
        case 2: b16(2); b16(3); b16(2); b16(1); b16(2); b8(21); b8(22); b16(4); b16(1); b8(31); b16(10); b16(1); b16(0); b16(3); b8(41); b8(42); b8(43); break;
        case 3: b16(1); b16(0xffff); b16(1); b16(0xfffe); b16(3); b8(0xf0); b8(0xf1); b8(0xf2); break;  /* deltas of 16 bits wrap into large values */
        case 4: b16(1); b16(9); b16(2); b16(0); b16(0); b16(1); b16(7); b16(1); b8(99); break;       /* cnt 0, then 1 */
        }
        g_cine_pos = 0; nex = 0; EX(&g_cine_pos, 4); logreset(); t_line("draw_delta_picture.%d page %d", i, i & 1); RUN("cine_draw_delta_picture", cine_draw_delta_picture(i & 1));
        t_line("  pos=%d", g_cine_pos); calls();
    }

    /* ================= cine_step_sequence ================= */
    for (i = 0; i < 5; i++) {
        reset(); bp = 0; g_cine_handle = 9; g_cine_data_start = 0x100; g_draw_page = 1; g_cine_seq_next = 0x500; g_cine_resume_pos = 0x600; fk_fpos = 0x1f400 + 0x300;
        switch (i) {
        case 0: b16(3); b32(0x1234); b16(1); b16(2); b16(1); b16(3); b16(2); b8(61); b8(62); g_cine_pos = 0; break;   /* start: on = 0 */
        case 1: g_cine_seq.on = 1; g_cine_seq.left = 3; b16(0); b32(0); b16(1); b16(1); b16(1); b16(1); b16(1); b8(71); g_cine_pos = 0; break;   /* step */
        case 2: g_cine_seq.on = 1; g_cine_seq.left = 2; b16(0); b32(0); b16(0); g_cine_pos = 0; g_cine_flag_f94 = 1; break;                        /* step to one */
        case 3: g_cine_seq.on = 1; g_cine_seq.left = 1; g_cine_pos = 0; g_cine_flag_f94 = 1; break;                                               /* end: back to the resume position */
        case 4: b16(1); b32(0); b16(0); g_cine_pos = 0; fk_seek_extra = 7; break;                                                              /* start with an empty picture */
        }
        nex = 0; ex_cine(); logreset(); t_line("step_sequence.%d on=%d left=%d", i, g_cine_seq.on, g_cine_seq.left); RUN("cine_step_sequence", cine_step_sequence()); state(); calls();
    }

    /* ================= cine_run_command: every type ================= */
    for (i = 0; i < 20; i++) {
        /* type, length, then the data of the command (the file bytes of cmd() unless set below) */
        static const int TY[20] = { 0, 1, 2, 3, 4, 8, 5, 5, 5, 6, 6, 6, 6, 9, 7, 7, 10, 7, 4, 0xffff };
        static const int LE[20] = { 0x300, 0, 3, 4, 14, 2, 4, 4, 4, 2, 2, 2, 2, 2, 4, 4, 3, 4, 2, 5 };
        reset(); g_draw_page = i & 1; g_cine_scene = (i == 6 ? 0xb : 0xa); g_cine_pos = 9999; g_cine_caption_on = 5; g_cine_caption_font = 77; g_cine_seq_next = 0x400; g_cine_handle = 3; g_cine_data_start = 0x10;
        cmd(TY[i], LE[i]);
        { unsigned char *d = fk_file + 6;
          switch (i) {
          case 4: d[0] = 2; d[1] = 0; d[2] = 0x40; d[3] = 0; d[4] = 0; d[5] = 0; d[6] = 0; d[7] = 0; break;                                            /* sequence start: left 2, next 0x40, empty picture */
          case 6: d[0] = 0x15; d[1] = 0; d[2] = 2; d[3] = 0; break;                                                                                     /* music 0x15 in scene 0xb: song 0x30 */
          case 7: d[0] = 0x15; d[1] = 0; d[2] = 4; d[3] = 0; g_cine_scene = 0xa; break;                                                                 /* music 0x15 elsewhere */
          case 8: d[0] = 9; d[1] = 0; d[2] = 0xff; d[3] = 0xff; break;                                                                                  /* music 9, song -1 + 1 */
          case 9: d[0] = 3; d[1] = 0; break;                                                                                                            /* sfx 3: none */
          case 10: d[0] = 0xf; d[1] = 0; break;                                                                                                         /* 0xf: none */
          case 11: d[0] = 0x88; d[1] = 0; break;                                                                                                        /* 0x88: none */
          case 12: d[0] = 5; d[1] = 0; break;                                                                                                           /* sfx 5 */
          case 13: d[0] = 0x34; d[1] = 0x12; break;                                                                                                     /* voice 0x1234 */
          case 14: d[0] = 0; d[1] = 0; d[2] = 3; d[3] = 0; break;                                                                                       /* caption off, font 3 */
          case 15: d[0] = 5; d[1] = 0; d[2] = 0xff; d[3] = 0xff; break;                                                                                 /* caption 5, font 0xffff */
          case 17: d[0] = 0xc8; d[1] = 0; d[2] = 1; d[3] = 0; break;                                                                                    /* caption 200 */
          case 18: d[0] = 0; d[1] = 0; break;
          }
          if (i == 4 || i == 18) { g_cine_seq.on = i == 18; g_cine_seq.left = 2; } }
        nex = 0; ex_cine(); EX(g_palette_backup, 768); EX(g_text_buf, 1024); EX(fk_alloc, 8192); logreset();
        t_line("run_command.%d type %d len %d scene %d page %d", i, TY[i], LE[i], g_cine_scene, g_draw_page); RUN("cine_run_command", cine_run_command());
        t_line("  palette crc=%08lx", t_crc(0, g_palette_backup, 771)); state(); calls();
    }

    /* ================= cine_play_frames ================= */
    for (i = 0; i < 8; i++) {
        reset(); g_cine_handle = 4; g_draw_page = i & 1; g_cine_timed_delay = 6; g_cine_pos = 0; g_cine_flag_f94 = 0; g_cine_caption_on = (i == 2 || i == 6); g_cine_caption_font = 9;
        strcpy(g_text_buf, "caption text");
        switch (i) {
        case 0: w16(0); w16(8); break;                                                                          /* no frames */
        case 1: w16(2); w16(7); w16(2); cmd(1, 0); cmd(6, 2); w16(1); cmd(0, 0x300); break;                       /* clear + sfx, then a palette: dirty -> set_palette */
        case 2: w16(3); w16(4); w16(1); cmd(3, 4); w16(1); cmd(7, 4); w16(0); break;                              /* timed frame; caption on frame 1; empty frame 2 */
        case 3: w16(3); w16(5); w16(0); w16(0); w16(0); fk_keys[0] = 0x41; fk_keys[1] = 0x1b; fk_nkeys = 2; break;   /* a key, then Esc: stops after frame 2 */
        case 4: w16(2); w16(5); w16(0); w16(0); fk_keys[0] = 0x1b; fk_nkeys = 1; break;                           /* Esc at once */
        case 5: w16(1); w16(0); w16(3); cmd(8, 2); cmd(2, 1); cmd(9, 2); break;                                   /* delay 0; three commands: timed copy, unpack, voice */
        case 6: w16(2); w16(3); w16(1); cmd(7, 4); fk_file[fp - 4] = 0; fk_file[fp - 3] = 0; w16(0); break;      /* caption switched off by command, then none */
        case 7: w16(1); w16(2); w16(1); cmd(5, 4); break;                                                         /* music command */
        }
        if (i == 5) { /* make the 3 commands' data benign: voice id */ }
        nex = 0; ex_cine(); EX(g_palette_backup, 768); EX(g_text_buf, 1024); EX(fk_alloc, 8192); logreset();
        t_line("play_frames.%d", i); RUN("cine_play_frames", r = cine_play_frames()); t_line("  ret=%d keys=%d", r, fk_ikey); state(); calls();
    }

    /* ================= cine_open_file ================= */
    for (i = 0; i < 6; i++) {
        static const int NN[6] = { 0, 7, 10, 42, 99, 3 };
        reset(); fk_open_ret = i == 5 ? -1 : 11 + i; nex = 0; EX(g_text_buf, 1024); logreset();
        t_line("open_file.%d n=%d open returns %d", i, NN[i], fk_open_ret); RUN("cine_open_file", r = cine_open_file(NN[i]));
        t_line("  ret=%d textbuf=\"%s\" filepos=%d", r, g_text_buf, fk_fpos); calls();
    }

    /* ================= cine_begin ================= */
    for (i = 0; i < 12; i++) {
        static const int MD[12] = { 0, 12, 2, 2, 2, 10, 10, 10, 4, 12, 2, 7 };
        static const unsigned short ST[12][4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0x8000, 0, 0x8000, 0 }, { 0x8000, 0x8000, 0x8000, 0x8000 }, { 0, 0, 0, 0 },
            { 0x4000, 0x80, 0x4001, 0x80 }, { 0x4000, 0, 0x80, 0x4000 }, { 0x8000, 0, 0, 0 }, { 0x4000, 0x4000, 0x8000, 0 }, { 0x7fff, 0xffff, 0x4000, 0x3fff }, { 0, 0, 0, 0 } };
        reset(); for (j = 0; j < 4; j++) g_party[j].status = ST[i][j];
        g_cine_seq.on = 1; g_cine_seq.left = 9; g_cine_seq_next = 7; g_cine_resume_pos = 8; g_cine_caption_on = 1; g_cine_palette_dirty = 1; g_cine_flag_f94 = 0; g_cine_pos = 3;
        fk_fpos = 0x40; fk_seek_extra = 2; fk_open_ret = 21 + i; fk_song = 40 + i; fk_group = 50 + i; fk_tempo = 60 + i; fk_volume = 70 + i;
        mode = MD[i]; o1 = o2 = o3 = o4 = -77; nex = 0; ex_cine(); EX(g_text_buf, 1024); EX(&mode, 4); EX(&o1, 4); EX(&o2, 4); EX(&o3, 4); EX(&o4, 4); logreset();
        t_line("begin.%d mode %d status %04x %04x %04x %04x", i, mode, ST[i][0], ST[i][1], ST[i][2], ST[i][3]); RUN("cine_begin", cine_begin(&mode, &o1, &o2, &o3, &o4));
        t_line("  mode=%d buf=%s", mode, P32_GET(g_cine_buf) == fk_alloc ? "alloc" : "?");
        if (MD[i] != 12) t_line("  outputs a=%d b=%d c=%d d=%d", o1, o2, o3, o4); else t_line("  outputs not set (scene 12)");
        state(); calls();
    }

    /* ================= cine_end ================= */
    for (i = 0; i < 24; i++) {
        /* scene, song, vol(v), f, p; group is the current music group */
        static const int SC[24] = { 0, 0, 12, 12, 1, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 8, 8, 8, 6, 2, 7, 9, 3, 10 };
        static const int SS[24] = { 5, 5, 5, 5, 5, -1, 5, -2, 5, 5, 5, 5, 5, 6, 7, 5, -1, -2, -1, 9, 4, 3, 8, -1 };
        static const int GR[24] = { 1, -1, 1, -1, 1, 1, 1, 1, -1, 1, 1, -1, 1, 1, -1, 1, 1, 1, 1, 1, 1, -1, 1, 1 };
        reset(); fk_group = GR[i]; P32_SET(g_cine_buf, fk_alloc); g_cine_handle = 12; g_cine_scene = SC[i];
        if (SC[i] == 7) { g_level_header.n_fixtures = 3; memset(g_fixtures, 0, 22 * 3); for (j = 0; j < 3; j++) { *(short *)(g_fixtures + j * 22) = (short)(j + 1); }
            *(short *)(g_fixtures + 22 + 2) = 0x1f; *(short *)(g_fixtures + 22 + 6) = 0xd; *(short *)(g_fixtures + 22 + 0xe) = 0x3c; }
        nex = 0; EX(&g_party_x, 4); EX(&g_party_y, 4); EX(&g_party_facing, 4); EX(g_palette, 768); EX(g_fixtures, 22 * 6); EX(&g_level_header.n_fixtures, 2); EX(&g_cine_pos, 4);
        logreset(); t_line("end.%d scene %d song %d vol 11 fade 12 pan 13 group %d", i, SC[i], SS[i], GR[i]);
        RUN("cine_end", cine_end(SC[i], SS[i], 11, 12, 13));
        t_line("  x=%08x y=%08x facing=%d palette crc=%08lx fixtures=%d quest0x25=%d quest0x2b=%d", g_party_x, g_party_y, g_party_facing, t_crc(0, g_palette, 769), g_level_header.n_fixtures,
               fk_flags_set[0x25], fk_flags_set[0x2b]); calls();
    }

    /* ================= cine_play ================= */
    for (i = 0; i < 7; i++) {
        static const int SCN[7] = { 7, 7, 3, 2, 12, 10, 1 };
        reset(); g_cine_pos = 0; fk_open_ret = 8; fk_fpos = 0;
        if (i == 0) fk_flags_set[0x25] = 1;
        for (j = 0; j < 4; j++) g_party[j].status = (unsigned short)(i == 3 ? (j < 2 ? 0x8000 : 0) : i == 5 ? 0x4000 : 0);
        switch (i) {
        case 2: w16(0); w16(0); break;                                              /* no frames */
        case 3: w16(1); w16(9); w16(1); cmd(1, 0); fk_keys[0] = 0x1b; fk_nkeys = 1; break;   /* Esc during the first frame: returns 1 */
        case 4: w16(2); w16(3); w16(0); w16(1); cmd(6, 2); break;
        default: w16(1); w16(4); w16(0); break;
        }
        nex = 0; ex_cine(); EX(&g_party_x, 4); EX(&g_party_y, 4); EX(&g_party_facing, 4); EX(g_palette, 768); EX(g_palette_backup, 768); EX(g_text_buf, 1024); EX(fk_alloc, 8192); EX(g_fixtures, 22 * 6);
        EX(&g_level_header.n_fixtures, 2); logreset(); fk_maxlines = 100;
        t_line("play.%d scene %d quest 0x25 = %d", i, SCN[i], fk_flags_set[0x25]); RUN("cine_play", r = cine_play(SCN[i]));
        t_line("  ret=%d x=%08x y=%08x facing=%d", r, g_party_x, g_party_y, g_party_facing); state(); calls();
    }
    t_check("writes outside the declared sets", bad, 0);
    return t_done();
}
