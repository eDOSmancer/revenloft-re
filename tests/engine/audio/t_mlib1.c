/* TWIN TEST (one executable, several parts: the CODE.1 test session of the runner has room for about twelve
   tests, so related parts share a program).  Small helpers of m3f960, m411e0, m38210, m37d20, m40700, m390d0.
   --   [mtxt]  small helpers of the level-file / text module m3f960 (CODE.1: m172d0): the file handle setter
   stream_set_file, image byte size sprite_set_size, string shift (obfuscation) str_shift_chars, text cursor setter / getters
   text_set_pos / text_get_row / text_get_col, text colour setter text_set_colour.  State: the module's own data
   (g_stream_fd file handle, g_text_row / g_text_col cursor, g_text_colour colour); everything else the
   module imports is a stub.
   --   [mfile]  three small functions of the DOS-service module m411e0 (CODE.1: m161c0): the BIOS tick counter
   pf_boot_ticks (value depends on time: properties only), the DOS "print string" pf_dos_print (its output goes to
   the console through int 21h AH=9; here the string is checked afterwards: '$' replaced by '*', the terminator
   restored; the characters it prints appear between out=< and > on the result line) and the attribute getter pf_find_attr for the find record.  The file functions of the module (class 4)
   are not driven.
   --   [msnd]  sound / music module accessors: m38210 (CODE.1: m1b060) directory lookup snd_music_find_timbre, music volume
   snd_music_volume_scaled, setters snd_music_set_res_type / snd_music_set_alt_offset and getters snd_music_get_song / 39050 / 39098 / 390a0; m37d20
   (CODE.1: m1c2d0) setter snd_sfx_set_res_type and the sound request queue snd_sfx_queue (+ the empty snd_sfx_queue_pan_stub).
   State: the modules' own data, set by name (directory pointer g_snd_timbre_bank, config block pointer g_cfg,
   volumes, the queue g_snd_sfx_q0_id of two {id, vol, prio} records and its enable flag g_snd_sfx_ready); the rest
   of the two modules is stubbed.  The lookup is driven with entry bytes above 127 on purpose (it compares
   signed chars with the unsigned argument).
   --   [mkbd]  the keyboard buffer helpers of the timer / keyboard module m40700 (CODE.1: m17f50): clear
   (pf_key_clear_held: the buffered-key flag g_kbd_held_count and the last key g_kbd_last_move_key become 0), accept
   (pf_key_restore_last: the key byte g_kbd_key takes the last key, the click flag g_kbd_space_flag is cleared) and the
   empty function pf_key_empty_stub.  State fixture: the module's data bytes 0x5f570 .. 0x5f575 and g_kbd_held_count set
   to a marker pattern per case; the printed bytes show what changed.
   --   [mvid]  the video-state helpers of m390d0 (CODE.1: m164b0) that do no drawing: random seeding rng_seed_from_ticks
   (a non-zero seed is returned and seeds rand; seed 0 takes the BIOS tick: only a property), page selectors
   gfx_set_draw_page / gfx_set_show_page (callees pf_video_set_draw_page / pf_video_show_page faked: they record the page), the clip window
   gfx_set_clip (clamped to the screen size, top and bottom rounded to rows of four) and its reader gfx_get_clip
   (copies the 16 bytes of the window).  The video state block is addressed by its base: CODE.1 VID_000323d4,
   CODE.2 g_gfx_mode (twins.csv pairs the other symbols of the block wrongly; offsets are the same in both:
   width at +3, height at +5, current page +0x11, second page +0x12, clip left / right / top / bottom at
   +0x19 / +0x1d / +0x21 / +0x25).
*/
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "vram.h"
#include <stdlib.h>
#include "p32.h"

/* covers: stream_set_file sprite_set_size str_shift_chars text_set_pos text_get_row text_get_col text_set_colour */
extern void stream_set_file(int);
extern unsigned short sprite_set_size(unsigned short *);
extern char *str_shift_chars(char *, char);
extern void text_set_pos(int, int);
extern int text_get_row(void), text_get_col(void);
extern void text_set_colour(int);
extern int g_text_row, g_text_col;
/* twins.csv pairs the handle and the colour of CODE.1 wrongly (DAT_00032904 with g_text_colour, DAT_00032908 unpaired,
   DAT_00032881 with g_stream_fd): by the code, handle = DAT_00032904 / g_stream_fd, colour = DAT_00032908 / g_text_colour */
#ifdef TEST_CODE1
extern int DAT_00032904, DAT_00032908;
#define HANDLE DAT_00032904
#define COLOUR DAT_00032908
#else
extern int g_stream_fd, g_text_colour;
#define HANDLE g_stream_fd
#define COLOUR g_text_colour
#endif

static void part_mtxt(void)
{
    static const int vals[] = { 0, 1, -1, 7, 255, 256, 32767, -32768, 0x12345678, -0x12345678 };
    static const unsigned short dims[][2] = { {0,0},{1,1},{8,8},{320,200},{640,480},{255,255},{256,256},{65535,1},{65535,65535},{300,0} };
    int i, j; unsigned short img[8]; unsigned long c;
    char buf[64], *r; static const char *strs[] = { "", "A", "Hello, World", "x\x7f\x80\xff", "$$$" }; static const char ks[] = { 0, 1, -1, 5, 127, -128 };
    for (i = 0; i < 10; i++) {
        stream_set_file(vals[i]); t_line("handle.%d got=%d", i, HANDLE);
        text_set_colour(vals[i]); t_line("colour.%d got=%d", i, COLOUR);
        text_set_pos(vals[i], vals[9 - i]); t_line("cursor.%d x=%d y=%d vars=%d,%d", i, text_get_row(), text_get_col(), g_text_row, g_text_col);
    }
    /* image size: w*h + 8, +1 when bit 7 of byte 7 (high byte of word 3) is set */
    for (i = 0; i < 10; i++) for (j = 0; j < 4; j++) {
        memset(img, 0, sizeof img); img[0] = dims[i][0]; img[1] = dims[i][1];
        img[3] = (unsigned short)(j == 0 ? 0 : j == 1 ? 0x8000 : j == 2 ? 0x7fff : 0xff00);
        t_line("imgsize.%d.%d w=%u h=%u hi=%02x size=%u", i, j, img[0], img[1], img[3] >> 8, sprite_set_size(img));
    }
    for (i = 0; i < 5; i++) for (j = 0; j < 6; j++) {
        strcpy(buf, strs[i]); r = str_shift_chars(buf, ks[j]);
        c = t_crc(0, buf, strlen(strs[i]) + 1);
        t_line("shift.%d.%d k=%d ret=%s len=%d crc=%08lx", i, j, ks[j], r == buf ? "same" : "OTHER", (int)strlen(buf), c);
    }
    t_check("shift of a null pointer returns it", (long)str_shift_chars(0, 3), 0);
    strcpy(buf, "Round trip"); str_shift_chars(buf, 9); str_shift_chars(buf, -9); t_check("shift +k -k is identity", strcmp(buf, "Round trip"), 0);
    return;
}


/* branch-review: pf_dos_print CODE1 (4.A1c)
 *   source: src/platform/dos/file.c at phase3; case ids of tests/expected/code1/mlib1.txt (the six lines print.0 ..
 *           print.5 begin with the text DOS printed, `out=<..>`: the case id of all six is `out`)
 *   loop#1  while (*end): exit at once out (the line out=<>, print.0: the empty string); body and exit at the end out (out=<A>, print.1)
 *   if#1    *end == '$': taken out (the lines out=<a*b**c>, out=<*>, out=<****>: written '*', also in the caller's string, after=); not taken out (out=<A>)
 *   device: one DOS call, INT 21h function 9, between the store of the '$' terminator over the string's zero and the
 *           store of the zero again (len= and tail= show the string as it was, out=<..> that DOS saw the terminator) -
 *           the order of the three is unchanged; the string's address goes to the call in edx as before
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 */
/* branch-review: pf_dos_print CODE2 (4.A1c)
 *   source: src/platform/dos/file.c at phase3; case ids of tests/expected/code2/mlib1.txt (the six lines print.0 ..
 *           print.5 begin with the text DOS printed, `out=<..>`: the case id of all six is `out`)
 *   loop#1  while (*s): exit at once out (the line out=<>, print.0: the empty string); body and exit at the end out (out=<A>, print.1)
 *   if#1    *s == '$': taken out (the lines out=<a*b**c>, out=<*>, out=<****>: written '*', also in the caller's string, after=); not taken out (out=<A>)
 *   device: one DOS call, INT 21h function 9, between the store of the '$' terminator over the string's zero and the
 *           store of the zero again (len= and tail= show the string as it was, out=<..> that DOS saw the terminator) -
 *           the order of the three is unchanged; the string's address goes to the call in edx as before
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* covers: pf_boot_ticks pf_dos_print pf_find_attr */
extern int pf_boot_ticks(void);
extern void pf_dos_print(signed char *);
extern char pf_find_attr(void);
/* the find record: CODE.1 B00038904_eu, CODE.2 g_dos_find_buf (twins.csv has no pair); the attribute is byte 0x15 */
#ifdef TEST_CODE1
extern unsigned char B00038904_eu[43];
#define REC B00038904_eu
#else
extern unsigned char g_dos_find_buf[43];
#define REC g_dos_find_buf
#endif

static void part_mfile(void)
{
    int a, b, i; char s[32]; static const char *strs[] = { "", "A", "no dollars", "a$b$$c", "$", "$$$$" };
    t_stub_counting = 1;
    t_line("== mfile");
    a = pf_boot_ticks(); b = pf_boot_ticks();
    t_prop("tick counter is non-decreasing (no midnight wrap in the run)", (unsigned)b >= (unsigned)a || (unsigned)a > 0x1800b0u - 100);
    for (i = 0; i < 6; i++) {
        strcpy(s, strs[i]); s[strlen(strs[i]) + 1] = 'Z';
        printf("out=<"); fflush(stdout);
        pf_dos_print((signed char *)s);
        t_line(">  print.%d len=%d tail=%02x after=%s", i, (int)strlen(s), (unsigned char)s[strlen(strs[i]) + 1], s);
    }
    memset(REC, 0xcc, 43);
    for (i = 0; i < 256; i += 15) { REC[0x15] = (unsigned char)i; t_line("attr.%d got=%d", i, (int)(unsigned char)pf_find_attr()); }
    return;
}


/* covers: snd_music_find_timbre snd_music_volume_scaled snd_music_set_res_type snd_music_set_alt_offset snd_music_get_song snd_music_get_group snd_music_get_tempo snd_music_get_volume snd_sfx_set_res_type snd_sfx_queue snd_sfx_queue_pan_stub */
extern char *snd_music_find_timbre(unsigned short a, unsigned short b);
extern int snd_music_volume_scaled(void), snd_music_get_song(void), snd_music_get_group(void), snd_music_get_tempo(void), snd_music_get_volume(void);
extern void snd_music_set_res_type(int), snd_music_set_alt_offset(int), snd_sfx_set_res_type(int), snd_sfx_queue(int id, int vol, int ch, int prio), snd_sfx_queue_pan_stub(int, int, unsigned char);
extern P32T(char) g_snd_timbre_bank; extern P32T(char) g_cfg;
extern int g_snd_music_res_type, g_snd_music_alt_offset, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_sfx_ready, g_snd_sfx_res_type;
extern int g_snd_sfx_q0_id;

static void part_msnd(void)
{
    static const int vals[] = { 0, 1, -1, 99, 100, 101, 12345, -12345, 0x7fffffff };
    static unsigned char dir[6 * 8 + 6 + 64], cfg[0x40];
    static const unsigned char ent[][2] = { {1,2}, {3,4}, {127,5}, {0,0}, {9,9} };   /* (b, a) pairs; a is entry byte 1 */
    static const unsigned qa[] = { 0, 1, 2, 4, 5, 9, 127, 128, 255, 256 };
    int i, j, k, ch, id, *q = &g_snd_sfx_q0_id, base; char *r;
    t_stub_counting = 1;
    t_line("== msnd");
    /* directory: entries {b, a, offset(4)}; terminator has a == 0xff */
    memset(dir, 0, sizeof dir);
    for (i = 0; i < 5; i++) { dir[i * 6] = ent[i][0]; dir[i * 6 + 1] = ent[i][1]; *(int *)(dir + i * 6 + 2) = 100 + i * 7; }
    dir[30 + 1] = 0xff; P32_SET(g_snd_timbre_bank, (char *)dir);
    for (i = 0; i < 10; i++) for (j = 0; j < 10; j++) {
        r = snd_music_find_timbre((unsigned short)qa[i], (unsigned short)qa[j]);
        t_line("find.a%u.b%u off=%d", qa[i], qa[j], r ? (int)(r - (char *)dir) : -1);
    }
    dir[0 * 6 + 1] = 0xff; t_line("find terminated first: %d", snd_music_find_timbre(2, 1) != 0);
    dir[0 * 6 + 1] = 0x80; t_line("find a=0x80 entry: a=128 -> %d, a=-128 -> %d", snd_music_find_timbre(128, 1) != 0, snd_music_find_timbre(0xff80, 1) != 0);
    dir[0 * 6 + 1] = 0xfe; t_line("find a=0xfe entry: a=254 -> %d, a=0xfffe -> %d", snd_music_find_timbre(254, 1) != 0, snd_music_find_timbre(0xfffe, 1) != 0);
    /* volume */
    P32_SET(g_cfg, (char *)cfg); memset(cfg, 0, sizeof cfg);
    for (i = 0; i < 9; i++) for (k = 0; k < 3; k++) {
        g_snd_music_volume = vals[i]; *(short *)(cfg + 0x32) = (short)(k == 0 ? 0 : k == 1 ? 3 : 4);
        t_line("volume.v%d.t%d got=%d", i, k, snd_music_volume_scaled());
    }
    for (i = 0; i < 9; i++) {
        snd_music_set_res_type(vals[i]); snd_music_set_alt_offset(vals[8 - i]);
        g_snd_cur_song = vals[i] + 1; g_snd_cur_group = vals[i] + 2; g_snd_music_tempo = vals[i] + 3;
        t_line("set.%d ee74=%d ee7c=%d get=%d,%d,%d,%d", i, g_snd_music_res_type, g_snd_music_alt_offset, snd_music_get_song(), snd_music_get_group(), snd_music_get_tempo(), snd_music_get_volume());
        snd_sfx_set_res_type(vals[i]); t_check("setter 380dc", g_snd_sfx_res_type, vals[i]);
    }
    /* queue: channel records {id, vol, prio} at ch * 12; empty means id == -1 */
    for (k = 0; k < 2; k++) {
        static const int pri[] = { 0, 1, 5, 9 };
        for (ch = 0; ch < 2; ch++) for (id = -1; id <= 4; id += 5) for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) {
            g_snd_sfx_ready = k; for (base = 0; base < 6; base++) q[base] = 0x5a5a + base;
            q[ch * 3] = id; q[ch * 3 + 1] = 111; q[ch * 3 + 2] = pri[i];
            snd_sfx_queue(77, 88, ch, pri[j]);
            t_line("queue.en%d.ch%d.id%d.p%d.n%d rec=%d,%d,%d other=%d,%d,%d", k, ch, id, pri[i], pri[j], q[ch * 3], q[ch * 3 + 1], q[ch * 3 + 2],
                   q[(1 - ch) * 3], q[(1 - ch) * 3 + 1], q[(1 - ch) * 3 + 2]);
        }
    }
    snd_sfx_queue_pan_stub(1, 2, 3); t_line("empty stub returns");
    t_line("stubs hit total=%d", t_stub_report());
    return;
}


/* covers: pf_key_clear_held pf_key_restore_last pf_key_empty_stub */
extern void pf_key_clear_held(void), pf_key_restore_last(void), pf_key_empty_stub(void);
extern volatile unsigned char g_kbd_port61, g_kbd_last_move_key, g_kbd_key, g_kbd_shift, g_kbd_space_flag, g_irq_installed, g_kbd_held_count;

static void set(int m)
{
    g_kbd_port61 = (unsigned char)(0x10 + m); g_kbd_last_move_key = (unsigned char)(0x20 + m); g_kbd_key = (unsigned char)(0x30 + m);
    g_kbd_shift = (unsigned char)(0x40 + m); g_kbd_space_flag = (unsigned char)(0x50 + m); g_irq_installed = (unsigned char)(0x60 + m);
    g_kbd_held_count = (unsigned char)(0x70 + m);
}
static void dump(const char *tag, int m)
{
    t_line("%s.%d bytes=%02x %02x %02x %02x %02x %02x flag=%02x", tag, m, g_kbd_port61, g_kbd_last_move_key, g_kbd_key, g_kbd_shift, g_kbd_space_flag, g_irq_installed, g_kbd_held_count);
}
static void part_mkbd(void)
{
    int m;
    t_stub_counting = 1;
    t_line("== mkbd");
    for (m = 0; m < 3; m++) { set(m); pf_key_clear_held(); dump("clear", m); set(m); pf_key_restore_last(); dump("accept", m); set(m); pf_key_empty_stub(); dump("empty", m); }
    set(0xff - 0x70); g_kbd_last_move_key = 0; pf_key_restore_last(); dump("accept0", 0);
    t_line("stubs hit total=%d", t_stub_report());
    return;
}


/* covers: rng_seed_from_ticks gfx_set_draw_page gfx_set_show_page gfx_set_clip gfx_get_clip */
extern unsigned short rng_seed_from_ticks(unsigned short);
extern void gfx_set_draw_page(unsigned char), gfx_set_show_page(unsigned char), gfx_set_clip(int, int, int, int), gfx_get_clip(void *);
#ifdef TEST_CODE1
extern unsigned char VID_000323d4[];
#define VID VID_000323d4
#else
extern unsigned char g_gfx_mode[];
#define VID g_gfx_mode
#endif
static int fa, fb, na, nb;
void pf_video_set_draw_page(int p) { fa = p; na++; }
void pf_video_show_page(int p) { fb = p; nb++; }

static void part_mvid(void)
{
    static const unsigned seeds[] = { 1, 2, 255, 256, 12345, 65535 };
    static const int v[] = { -5, -1, 0, 1, 3, 4, 5, 100, 199, 200, 319, 320, 1000 };
    int i, j, k, l, n = 0; unsigned short r; unsigned long c; unsigned char w[16], pg;
    t_stub_counting = 1;
    t_line("== mvid");
    for (i = 0; i < 6; i++) {
        r = rng_seed_from_ticks((unsigned short)seeds[i]); c = 0; for (k = 0; k < 8; k++) c = t_crc_long(c, rand());
        t_line("seed.%u ret=%u rand-crc=%08lx", seeds[i], r, c);
    }
    r = rng_seed_from_ticks(0); t_prop("seed 0 returns the BIOS tick (low word, within 2 ticks)", (unsigned short)((unsigned short)BIOS_INT(0x6c) - r) <= 2);   /* the low word of the BIOS tick (vram.h) */
    for (i = 0; i < 6; i++) {
        pg = (unsigned char)(i * 51); gfx_set_draw_page(pg); gfx_set_show_page((unsigned char)(255 - pg));
        t_line("page.%d a=%d(%d) b=%d(%d) bytes=%d,%d", i, fa, na, fb, nb, VID[0x11], VID[0x12]);
    }
    VID[3] = 0x40; VID[4] = 0x01; VID[5] = 200; VID[6] = 0;       /* 320 x 200 */
    for (i = 0; i < 13; i++) for (j = 0; j < 13; j += 3) for (k = 0; k < 13; k += 4) for (l = 0; l < 13; l += 3) {
        gfx_set_clip(v[i], v[j], v[k], v[l]); gfx_get_clip(w);
        c = t_crc(0, w, 16); n++;
        if (n % 5 == 0 || (i == 12 && j == 12)) t_line("clip.%d,%d,%d,%d left,right,top,bottom=%d,%d,%d,%d crc=%08lx", v[i], v[j], v[k], v[l],
            *(int *)(VID + 0x19), *(int *)(VID + 0x1d), *(int *)(VID + 0x21), *(int *)(VID + 0x25), c);
    }
    t_line("clip cases=%d", n);
    VID[3] = 0; VID[4] = 0; VID[5] = 0; VID[6] = 0; gfx_set_clip(0, 0, 0, 0); t_line("zero screen: %d,%d,%d,%d", *(int *)(VID + 0x19), *(int *)(VID + 0x1d), *(int *)(VID + 0x21), *(int *)(VID + 0x25));
    return;
}

int main(void)
{
    part_mtxt();
    part_mfile();
    part_msnd();
    part_mkbd();
    part_mvid();
    return t_done();
}
