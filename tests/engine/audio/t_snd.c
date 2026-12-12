/* Twin test (round 3): the same driver runs on CODE.1's pair m1c2d0 (effects) / m1b060 (music) - every one of the 41 functions behaves
   as in CODE.2, the whole output equals CODE.2's except the size of the sample buffer (the first dosmem_alloc of the effects
   init: 398000 bytes in CODE.1, 401000 in CODE.2).  Differences handled in the driver: CODE.1's sound library is another
   module with other symbols (macros below), its LX loader is FUN_0001f8c4 (pf_audio_load_driver), the effect queue is one array
   (DAT_00032f50) instead of six objects, and twins.csv does not pair five of the effect data objects (named by address).
   Original description:
   Class 3 unit test, CODE.2: the sound front ends, digital effects m37d20 and music m38210, from the unmodified objects
   build/CODE2/cc/M37D20.OBJ and M38210.OBJ (class 3 technique, docs/REFACTOR.md 5.5).  The sound library (ail_*), the platform
   (files, DOS memory), the heap, the resource lookup and the fatal-error exit are driver-side fakes that log their arguments
   (tests/include/lg.h) and return scripted values (file sizes, driver types, sequence status, ...); the sequence-status
   fake ends the wait loops of snd_music_stop / snd_music_wait_fade.  Per case the output is the whole state of both modules
   (every scalar, every array; pointers only as null / non-null) and the ordered call log.  The module state is restored from a
   snapshot of the initial data before each case.
   Found: snd_music_init, when the timbre-cache allocation fails, frees g_snd_state_buf_sel[i] with the never-assigned local i
   (looks like a bug: j was meant); that path is not run, the rest of snd_music_init is.  snd_sfx_play dereferences the
   resource pointer without testing it.  snd_music_stop leaves cur_song/handle -1 after the silent-sequence detour.
   covers: snd_sfx_init snd_sfx_shutdown snd_sfx_play snd_sfx_stop snd_sfx_read_block snd_sfx_free_block snd_sfx_set_enabled snd_sfx_set_res_type snd_sfx_is_playing snd_sfx_queue snd_sfx_flush_queue snd_music_load_timbres snd_music_init snd_music_shutdown snd_music_find_timbre snd_music_read_block snd_music_free_block snd_music_volume_scaled snd_music_load_song snd_music_release_song snd_music_release_all snd_music_set_res_type snd_music_set_alt_offset snd_music_start snd_music_start_fade_in snd_music_switch snd_music_play snd_music_stop snd_music_fade_out snd_music_fade_to_song snd_music_play_fade snd_music_wait_fade snd_music_set_volume snd_music_set_tempo snd_music_get_song snd_music_get_group snd_music_is_active snd_music_get_tempo snd_music_get_volume snd_music_set_enabled */
/* branch-review: snd_music_load_song CODE1 (4.S16)
 *   source: src/engine/audio/music.c at phase3 (the CODE.1 one-liner); case ids of tests/expected/code1/snd.txt
 *   if#1    g_snd_music_ready && !g_snd_song_loaded[k]: taken load_song (case 2 .. 11, with a real timbre table) load_song_refused:;
 *           not taken load_song (case 0: not ready; case 1: slot 3 already loaded)
 *   if#2    handle = pf_audio_register_sequence(...) != -1: taken load_song (case 2 ..); not taken load_song_refused: (handle -1)
 *   if#3    g_snd_timbres_loaded: taken load_song (case 3 ..); not taken load_song (case 2)
 *   loop#1  while timbre request != 0xffff: exit at the end marker load_song (case 3: first request 0xffff; with a real
 *           timbre table case 0 / 1: both timbres installed); early exit (return) see if#4
 *   if#4    !timbre: taken load_song (case 4 .. 11: 0x0102 not in the bank; with a real timbre table case 2: the second
 *           one missing); not taken load_song (with a real timbre table case 0 / 1: install_timbre logged)
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   cases added: load_song_refused (4.S16)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "lg.h"
#include "p32.h"
extern void snd_sfx_init(char *, int, int, int, int), snd_sfx_shutdown(void), snd_sfx_play(int), snd_sfx_stop(void);
extern void *snd_sfx_read_block(int, int); extern void snd_sfx_free_block(void *), snd_sfx_set_enabled(unsigned char), snd_sfx_set_res_type(int);
extern int snd_sfx_is_playing(void); extern void snd_sfx_queue(int, int, int, int), snd_sfx_flush_queue(void);
extern void snd_music_load_timbres(void), snd_music_init(char *, int, int, int, int), snd_music_shutdown(void);
extern char *snd_music_find_timbre(unsigned short, unsigned short); extern void *snd_music_read_block(int, int); extern void snd_music_free_block(void *);
extern int snd_music_volume_scaled(void); extern void snd_music_load_song(int), snd_music_release_song(int), snd_music_release_all(void);
extern void snd_music_set_res_type(int), snd_music_set_alt_offset(int), snd_music_start(int), snd_music_start_fade_in(int, int), snd_music_switch(int, int);
extern void snd_music_play(int, int), snd_music_stop(void), snd_music_fade_out(int), snd_music_fade_to_song(int, int), snd_music_play_fade(int, int, int);
extern void snd_music_wait_fade(void), snd_music_set_volume(int), snd_music_set_tempo(int), snd_music_set_enabled(int);
extern int snd_music_get_song(void), snd_music_get_group(void), snd_music_is_active(void), snd_music_get_tempo(void), snd_music_get_volume(void);

extern int g_snd_sfx_ready, g_snd_sfx_res_type;
#ifdef TEST_CODE1
/* twins.csv does not pair these five data objects of the digital effects (the layouts differ: CODE.1 has a 12-byte queue array
   and CODE.2 six objects in front of them), so the CODE.1 ones are named by their original addresses */
extern int DAT_00032f6c, DAT_00032f74; extern P32T(void) DAT_00032f68; extern unsigned short DAT_00032f70; extern char DAT_00032f78;
#define SFX_BUF DAT_00032f68
#define SFX_BUF_SEG DAT_00032f6c
#define SFX_BUF_SEL DAT_00032f70
#define SFX_DRIVER DAT_00032f74
#define SFX_ENABLED DAT_00032f78
#else
extern int g_snd_sfx_buf_seg, g_snd_sfx_driver; extern P32T(void) g_snd_sfx_buf; extern unsigned short g_snd_sfx_buf_sel; extern unsigned char g_snd_sfx_enabled;
#define SFX_BUF g_snd_sfx_buf
#define SFX_BUF_SEG g_snd_sfx_buf_seg
#define SFX_BUF_SEL g_snd_sfx_buf_sel
#define SFX_DRIVER g_snd_sfx_driver
#define SFX_ENABLED g_snd_sfx_enabled
#endif
#ifdef TEST_CODE1
/* CODE.1 keeps the two queue slots as one array of { sound, unk_04, priority } (DAT_00032f50, 12 bytes each); CODE.2 as six
   separate objects ({ id, vol[4], prio }); the views below give both the same names */
extern int DAT_00032f50[6];
#define SFX_Q0_ID DAT_00032f50[0]
#define SFX_Q0_VOL ((unsigned char *)&DAT_00032f50[1])
#define SFX_Q0_PRIO DAT_00032f50[2]
#define SFX_Q1_ID DAT_00032f50[3]
#define SFX_Q1_VOL ((unsigned char *)&DAT_00032f50[4])
#define SFX_Q1_PRIO DAT_00032f50[5]
#else
extern int g_snd_sfx_q0_id, g_snd_sfx_q0_prio, g_snd_sfx_q1_id, g_snd_sfx_q1_prio;
extern unsigned char g_snd_sfx_q0_vol[4], g_snd_sfx_q1_vol[4];
#define SFX_Q0_ID g_snd_sfx_q0_id
#define SFX_Q0_VOL g_snd_sfx_q0_vol
#define SFX_Q0_PRIO g_snd_sfx_q0_prio
#define SFX_Q1_ID g_snd_sfx_q1_id
#define SFX_Q1_VOL g_snd_sfx_q1_vol
#define SFX_Q1_PRIO g_snd_sfx_q1_prio
#endif
extern int g_snd_music_res_type, g_snd_music_ready, g_snd_music_alt_offset, g_snd_timbre_cache_size, g_snd_music_driver, g_snd_seq_buf_seg, g_snd_state_buf_seg[8];
extern unsigned char g_snd_timbres_loaded, g_snd_song_loaded[8], g_snd_music_enabled;
extern P32T(void) g_snd_timbre_bank; extern P32T(void) g_snd_seq_buf; extern P32T(void) g_snd_state_buf[8]; extern P32T(void) g_snd_timbre_cache; extern unsigned short g_snd_seq_buf_sel, g_snd_state_buf_sel[8], g_snd_timbre_cache_sel;
extern int g_snd_timbre_cache_seg, g_snd_state_size, g_snd_song_handle[8], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo;
extern P32T(char) g_snd_cfg; extern P32T(char) g_cfg;

/* ---- scripted values */
struct sc { int n, i, v[10]; };
static int nxt(struct sc *s) { int r = s->n ? s->v[s->i < s->n ? s->i : s->n - 1] : 0; s->i++; return r; }
static void setsc(struct sc *s, int n, int a, int b, int c, int d, int e, int f) { s->n = n; s->i = 0; s->v[0] = a; s->v[1] = b; s->v[2] = c; s->v[3] = d; s->v[4] = e; s->v[5] = f; }
static struct sc s_seq_status, s_seq_volume, s_timbre_req, s_dig_status;
static int f_size, f_open, f_blk_len, f_alloc_fail_at, f_mem_fail, f_lx, f_reg, f_type, f_detect, f_state_size, f_cache_size, f_find_zero, f_seq_fail;
static int n_alloc, n_mem;
static unsigned char pool[16][256], mpool[8][512]; static int dinfo[2];
static struct { int len; unsigned char b[40]; } resbuf[4]; static int res_none;
static int idx_pool(const void *p) { int k; for (k = 0; k < 16; k++) if (p == pool[k]) return k; for (k = 0; k < 8; k++) if (p == mpool[k]) return 100 + k; return p ? 999 : -1; }

#ifdef TEST_CODE1
/* The sound library of CODE.1 is a different assembler module (a1e3b4) than CODE.2's (a45680), with other symbols and no underscore
   aliases (CODE.1 calls it with the stack convention and a register-clobber pragma); the fakes below are written with CODE.2's names
   and renamed here (the database names translate to CODE.2's originals first). */
#define pf_audio_load_driver FUN_0001f8c4
#define pf_audio_startup FUN_0001e680
#define pf_audio_shutdown FUN_0001e6ea
#define pf_audio_register_driver FUN_0001ea0b
#define pf_audio_describe_driver FUN_0001eac8
#define pf_audio_detect_device FUN_0001eae7
#define pf_audio_init_driver FUN_0001eaf1
#define pf_audio_state_table_size FUN_0001ec89
#define pf_audio_timbre_cache_size FUN_0001eca7
#define pf_audio_define_timbre_cache FUN_0001ecb1
#define pf_audio_release_driver FUN_0001ea9a
#define pf_audio_format_voc_file FUN_0001ec25
#define pf_audio_play_voc_file FUN_0001ec1b
#define pf_audio_start_digital FUN_0001ec39
#define pf_audio_digital_status FUN_0001ec2f
#define pf_audio_stop_digital FUN_0001ec43
#define pf_audio_register_sequence FUN_0001ec93
#define pf_audio_timbre_request FUN_0001ecbb
#define pf_audio_install_timbre FUN_0001ecc5
#define pf_audio_release_sequence FUN_0001ec9d
#define pf_audio_sequence_status FUN_0001ed0b
#define pf_audio_stop_sequence FUN_0001ecf7
#define pf_audio_start_sequence FUN_0001eced
#define pf_audio_resume_sequence FUN_0001ed01
#define pf_audio_set_sequence_volume FUN_0001ed29
#define pf_audio_set_sequence_tempo FUN_0001ed33
#define pf_audio_sequence_volume FUN_0001ed15
#endif
/* ---- fakes: platform, heap, resources */
int pf_dosmem_alloc(int size, int *seg, unsigned short *sel) { int k = n_alloc++; lg("dosmem_alloc", 2, size, k); if (k == f_alloc_fail_at) return 0; *seg = 0x100 + k; *sel = (unsigned short)(0x200 + k); return (int)pool[k & 15]; }
int pf_dosmem_free(int sel) { lg("dosmem_free", 1, sel); return 0; }
int pf_file_open_read(char *name) { lg_s("file_open", name); return f_open; }
int pf_file_size(char *name) { lg_s("file_size", name); return f_size; }
int pf_file_read(void *buf, unsigned n, int fd) { lg("file_read", 2, n, fd); if (n == 4) *(int *)buf = f_blk_len; else memset(buf, 0x5c, n); return n; }
void pf_file_close(int fd) { lg("file_close", 1, fd); }
void *pf_mem_alloc(int n) { int k = n_mem++; lg("mem_alloc", 1, n); if (f_mem_fail) return 0; return mpool[k & 7]; }
void pf_mem_free(void *p) { lg("mem_free", 1, idx_pool(p)); }
void sys_fatal(char *msg) { lg_s("fatal", msg); }
int *res_get(int a, int b) { lg("res_get", 2, a, b); return res_none ? 0 : &resbuf[a & 3].len; }
/* ---- fakes: the sound library (the underscore aliases of ten of them are in tests/fix/snd_alias.asm) */
int pf_audio_load_driver(void *buf, int a, int b) { lg("lx_load", 3, idx_pool(buf), a, b); return f_lx; }
void pf_audio_startup(void) { lg("startup", 0); }
void pf_audio_shutdown(int a) { lg("shutdown", 1, a); }
int pf_audio_register_driver(int h) { lg("register_driver", 1, h); return f_reg; }
int *pf_audio_describe_driver(int d) { lg("describe_driver", 1, d); dinfo[0] = 0; dinfo[1] = f_type; return dinfo; }
int pf_audio_detect_device(int d, int a, int b, int c, int e) { lg("detect_device", 5, d, a, b, c, e); return f_detect; }
void pf_audio_init_driver(int d, int a, int b, int c, int e) { lg("init_driver", 5, d, a, b, c, e); }
int pf_audio_state_table_size(int d) { lg("state_table_size", 1, d); return f_state_size; }
int pf_audio_timbre_cache_size(int d) { lg("cache_size", 1, d); return f_cache_size; }
void pf_audio_define_timbre_cache(int d, void *p, int n) { lg("define_cache", 3, d, p != 0, n); }
void pf_audio_release_driver(int d) { lg("release_driver", 1, d); }
void pf_audio_format_voc_file(int d, void __far *p, int x) { lg("format_voc", 3, d, p != 0, x); }
void pf_audio_play_voc_file(int d, void __far *p, int seg, int x) { lg("register_buffer", 4, d, p != 0, seg, x); }
void pf_audio_start_digital(int d) { lg("start_digital", 1, d); }
int pf_audio_digital_status(int d) { int v = nxt(&s_dig_status); lg("digital_status", 2, d, v); return v; }
void pf_audio_stop_digital(int d) { lg("stop_digital", 1, d); }
int pf_audio_register_sequence(int d, int seq, int k, int st, int z) { lg("register_sequence", 5, d, seq != 0, k, st != 0, z); return f_seq_fail ? -1 : 40 + k; }
int pf_audio_timbre_request(int d, int h) { int v = nxt(&s_timbre_req); lg("timbre_request", 3, d, h, v); return v; }
void pf_audio_install_timbre(int d, int hi, int lo, int p) { lg("install_timbre", 4, d, hi, lo, p != 0); }
void pf_audio_release_sequence(int d, int h) { lg("release_sequence", 2, d, h); }
int pf_audio_sequence_status(int d, int h) { int v = nxt(&s_seq_status); lg("seq_status", 3, d, h, v); return v; }
void pf_audio_stop_sequence(int d, int h) { lg("stop_sequence", 2, d, h); }
void pf_audio_start_sequence(int d, int h) { lg("start_sequence", 2, d, h); }
void pf_audio_resume_sequence(int d, int h) { lg("resume_sequence", 2, d, h); }
void pf_audio_set_sequence_volume(int d, int h, int v, int t) { lg("set_volume", 4, d, h, v, t); }
void pf_audio_set_sequence_tempo(int d, int h, int v, int t) { lg("set_tempo", 4, d, h, v, t); }
int pf_audio_sequence_volume(int d, int h) { int v = nxt(&s_seq_volume); lg("seq_volume", 3, d, h, v); return v; }

/* ---- snapshot, reset, state */
static unsigned char *r1lo, *r1hi, *r2lo, *r2hi, *r3lo, *r3hi, snap1[512], snap2[512], snap3[16]; static unsigned n1, n2, n3;
static char cfg[0x40];
static void reset(void)
{
    memcpy(r1lo, snap1, n1); memcpy(r2lo, snap2, n2); memcpy(r3lo, snap3, n3);
    lg_reset(); n_alloc = n_mem = 0; f_alloc_fail_at = -1; f_mem_fail = 0; f_size = 1000; f_open = 7; f_blk_len = 6; f_lx = 0x4000; f_reg = 3; f_type = 2; f_detect = 1; f_state_size = 0; f_cache_size = 0; f_seq_fail = 0;
    res_none = 0; memset(cfg, 0, sizeof cfg); P32_SET(g_cfg, cfg);
    setsc(&s_seq_status, 0, 0, 0, 0, 0, 0, 0); setsc(&s_seq_volume, 0, 0, 0, 0, 0, 0, 0); setsc(&s_timbre_req, 1, 0xffff, 0, 0, 0, 0, 0); setsc(&s_dig_status, 0, 0, 0, 0, 0, 0, 0);
    memset(pool, 0, sizeof pool);
}
static void show(const char *id)
{
    int k; char sg[80], sl[16];
    for (k = 0, sg[0] = 0; k < 8; k++) sprintf(sg + strlen(sg), "%d,", g_snd_song_handle[k]);
    for (k = 0; k < 8; k++) sl[k] = (char)('0' + g_snd_song_loaded[k]); sl[8] = 0;
    t_line("%s: sfx ready=%d res=%d en=%d drv=%d q0=%d/%d q1=%d/%d buf=%d seg=%d sel=%d v=%02x%02x%02x%02x,%02x%02x%02x%02x | mus ready=%d en=%d drv=%d res=%d alt=%d cache=%d,%d,%d,%d tl=%d bank=%d seq=%d,%d,%d st=%d cur=%d/%d grp=%d vol=%d tmp=%d songs=%s loaded=%s",
           id, g_snd_sfx_ready, g_snd_sfx_res_type, SFX_ENABLED, SFX_DRIVER, SFX_Q0_ID, SFX_Q0_PRIO, SFX_Q1_ID, SFX_Q1_PRIO, P32_GET(SFX_BUF) != 0, SFX_BUF_SEG, SFX_BUF_SEL,
           SFX_Q0_VOL[0], SFX_Q0_VOL[1], SFX_Q0_VOL[2], SFX_Q0_VOL[3], SFX_Q1_VOL[0], SFX_Q1_VOL[1], SFX_Q1_VOL[2], SFX_Q1_VOL[3],
           g_snd_music_ready, g_snd_music_enabled, g_snd_music_driver, g_snd_music_res_type, g_snd_music_alt_offset, g_snd_timbre_cache_size, P32_GET(g_snd_timbre_cache) != 0, g_snd_timbre_cache_seg, g_snd_timbre_cache_sel,
           g_snd_timbres_loaded, P32_GET(g_snd_timbre_bank) != 0, P32_GET(g_snd_seq_buf) != 0, g_snd_seq_buf_seg, g_snd_seq_buf_sel, g_snd_state_size, g_snd_cur_song, g_snd_cur_handle, g_snd_cur_group, g_snd_music_volume, g_snd_music_tempo, sg, sl);
    for (k = 0, sg[0] = 0; k < 8; k++) sprintf(sg + strlen(sg), "%d/%d/%d ", P32_GET(g_snd_state_buf[k]) != 0, g_snd_state_buf_seg[k], g_snd_state_buf_sel[k]);
    if (P32_GET(g_snd_state_buf[0]) || g_snd_state_size) t_line("   state buffers %s cfg=%d", sg, P32_GET(g_snd_cfg) == cfg);
    else t_line("   cfg=%d", P32_GET(g_snd_cfg) == cfg);
    lg_dump("   log");
}

static void mode(int m) { *(short *)(cfg + 0x32) = (short)m; }

int main(void)
{
    int i, j, k, m, r; void *p; unsigned long crc;
    t_check("region m37d20.data", t_region("m37d20.data", &r1lo, &r1hi), 1);
    t_check("region m38210.data", t_region("m38210.data", &r2lo, &r2hi), 1);
    if (!t_region("m38210.bss", &r3lo, &r3hi)) r3lo = r3hi = 0;
    n1 = (unsigned)(r1hi - r1lo); n2 = (unsigned)(r2hi - r2lo); n3 = (unsigned)(r3hi - r3lo);
    t_check("region sizes fit the snapshot", n1 <= 512 && n2 <= 512 && n3 <= 16, 1);
    memcpy(snap1, r1lo, n1); memcpy(snap2, r2lo, n2); memcpy(snap3, r3lo, n3);
    for (i = 0; i < 4; i++) { resbuf[i].len = 12 + i; for (k = 0; k < 40; k++) resbuf[i].b[k] = (unsigned char)(i * 16 + k); }

    /* ================= digital effects ================= */
    /* init: every exit */
    for (i = 0; i < 10; i++) {
        reset(); if (i == 0) g_snd_sfx_ready = 1;
        if (i == 1) f_alloc_fail_at = 0; if (i == 2) f_open = -1; if (i == 3) f_mem_fail = 1; if (i == 4) f_lx = 0; if (i == 5) f_reg = -1;
        if (i == 6) f_type = 3; if (i == 7) f_detect = 0;
        snd_sfx_init("SFX.DRV", 1, 2, 3, 4 + i); show(i == 8 ? "sfx_init success" : i == 9 ? "sfx_init success again" : "sfx_init fail");
        if (i == 9) { lg_reset(); snd_sfx_init("SFX2.DRV", 9, 9, 9, 9); show("sfx_init when ready"); }
    }
    /* play / stop / enabled / playing / shutdown / blocks */
    for (i = 0; i < 4; i++) for (m = 0; m < 3; m++) {
        reset(); g_snd_sfx_ready = i & 1; SFX_ENABLED = (unsigned char)(i >> 1); g_snd_sfx_res_type = 5; SFX_DRIVER = 9; P32_SET(SFX_BUF, pool[0]); SFX_BUF_SEG = 77; SFX_BUF_SEL = 78;
        setsc(&s_dig_status, 1, m == 1 ? 2 : 0, 0, 0, 0, 0, 0); snd_sfx_play(2 + m); show("sfx_play");
        t_line("   copied=%08lx", t_crc(0, pool[0], 64));
    }
    for (i = 0; i < 3; i++) for (m = 0; m < 2; m++) { reset(); g_snd_sfx_ready = m; SFX_DRIVER = 9; setsc(&s_dig_status, 1, i + 1, 0, 0, 0, 0, 0); snd_sfx_stop(); show("sfx_stop");
        lg_reset(); r = snd_sfx_is_playing(); t_line("  is_playing -> %d", r); show("sfx_is_playing"); }
    for (i = 0; i < 4; i++) { reset(); g_snd_sfx_ready = i & 1; SFX_DRIVER = 9; SFX_ENABLED = 7; setsc(&s_dig_status, 1, i == 3 ? 2 : 1, 0, 0, 0, 0, 0);
        snd_sfx_set_enabled((unsigned char)(i == 0 ? 0x100 : (i >> 1) ? 0 : 5)); show("sfx_set_enabled"); }
    reset(); g_snd_sfx_ready = 1; SFX_ENABLED = 1; snd_sfx_set_enabled(1); show("sfx_set_enabled(1) with ready");
    for (i = 0; i < 4; i++) { reset(); g_snd_sfx_ready = i & 1; SFX_DRIVER = 9; SFX_BUF_SEL = 55; setsc(&s_dig_status, 1, i >> 1 ? 2 : 0, 0, 0, 0, 0, 0); snd_sfx_shutdown(); show("sfx_shutdown"); }
    reset(); snd_sfx_set_res_type(-3); show("sfx_set_res_type");
    for (i = 0; i < 2; i++) { reset(); g_snd_sfx_ready = i; f_blk_len = 20; p = snd_sfx_read_block(1, 8); t_line("  read_block -> %d len=%d data=%02x%02x", idx_pool(p), p ? *(int *)p : -1, p ? ((unsigned char *)p)[4] : 0, p ? ((unsigned char *)p)[23] : 0); show("sfx_read_block"); }
    for (i = 0; i < 4; i++) { reset(); g_snd_sfx_ready = i & 1; snd_sfx_free_block((i >> 1) ? mpool[3] : 0); show("sfx_free_block"); }
    /* queue: channel 0 / 1, priorities, an occupied slot */
    for (i = 0; i < 2; i++) for (m = 0; m < 2; m++) {
        static const int prio[] = { 1, 5, 9 }; int a, b;
        for (a = 0; a < 3; a++) for (b = 0; b < 3; b++) { char id[40];
            reset(); g_snd_sfx_ready = 1; snd_sfx_queue(100 + a, 50, m, prio[a]);
            if (i) snd_sfx_queue(200 + b, 60 + b, m, prio[b]);
            sprintf(id, "sfx_queue ch%d %s p%d p%d", m, i ? "twice" : "once", prio[a], i ? prio[b] : 0); show(id); } }
    reset(); snd_sfx_queue(1, 2, 0, 3); show("sfx_queue not ready");
    /* flush: all combinations of two slots */
    { static const int idv[] = { -1, 11, 12 }; static const int pv[] = { 3, 3, 4 }; int a, b, c, d, rd;
      for (a = 0; a < 3; a++) for (b = 0; b < 3; b++) for (c = 0; c < 2; c++) for (d = 0; d < 3; d++) for (rd = 0; rd < 2; rd++) { char id[60];
        if (rd == 0 && (a || b || c || d)) continue;
        reset(); g_snd_sfx_ready = rd; SFX_ENABLED = 1; SFX_Q0_ID = idv[a]; SFX_Q1_ID = idv[b]; SFX_Q0_PRIO = pv[c ? 2 : 0] + d; SFX_Q1_PRIO = pv[d % 3] + (c ? 1 : 0);
        g_snd_sfx_res_type = 2; SFX_DRIVER = 9; P32_SET(SFX_BUF, pool[0]); setsc(&s_dig_status, 1, 0, 0, 0, 0, 0, 0);
        snd_sfx_flush_queue(); sprintf(id, "flush q0=%d q1=%d c%d d%d rd%d", idv[a], idv[b], c, d, rd); show(id); } }

    /* ================= music ================= */
    /* load_timbres: file there / missing */
    for (i = 0; i < 2; i++) { reset(); f_open = i ? -1 : 5; f_size = 300; snd_music_load_timbres(); show(i ? "load_timbres missing file" : "load_timbres"); }
    /* init: the exits, then the full path with the state buffers and the cache */
    for (i = 0; i < 24; i++) {
        reset(); f_state_size = 0; f_cache_size = 0; mode(0);
        if (i == 0) g_snd_music_ready = 1; if (i == 1) f_alloc_fail_at = 0; if (i == 2) f_open = -1; if (i == 3) f_mem_fail = 1; if (i == 4) f_lx = 0;
        if (i >= 5 && i <= 7) { f_reg = -1; g_snd_sfx_ready = i & 1; if (i == 7) g_snd_sfx_ready = 0; }
        if (i >= 8 && i <= 9) { f_type = i == 8 ? 2 : 1; g_snd_sfx_ready = i & 1; } else if (i >= 10) f_type = 3;
        if (i == 10) f_detect = 0; if (i == 11) { f_detect = 0; g_snd_sfx_ready = 1; }
        if (i >= 12) { f_detect = 1; f_state_size = 0x200 * (i > 12); }
        if (i == 13) { f_alloc_fail_at = 2 + 0; } if (i == 14) f_alloc_fail_at = 4; if (i == 15) { f_alloc_fail_at = 8; g_snd_sfx_ready = 1; }
        if (i == 16) { f_state_size = 0x200; } if (i >= 17) { f_state_size = i & 1 ? 0 : 0x100; f_cache_size = 0x300; mode(i - 17); }
        if (i == 23) { f_cache_size = 0x300; f_state_size = 0x100; mode(1); g_snd_sfx_ready = 1; }
        if (i == 22) { mode(3); }
        snd_music_init("MUS.DRV", 1, 2, 3, i); { char id[40]; sprintf(id, "music_init case %d", i); show(id); }
    }
    for (m = 0; m < 5; m++) { reset(); f_state_size = 0; f_cache_size = 0; mode(m); f_size = 300; snd_music_init("M2.DRV", 5, 6, 7, 8); { char id[40]; sprintf(id, "music_init cfg mode %d", m); show(id); } }
    /* shutdown */
    for (i = 0; i < 16; i++) { reset(); g_snd_music_ready = i & 1; g_snd_music_driver = 4; g_snd_timbre_cache_size = (i >> 1) & 1 ? 8 : 0; g_snd_timbre_cache_sel = 31; g_snd_state_size = (i >> 2) & 1 ? 8 : 0;
        for (k = 0; k < 8; k++) g_snd_state_buf_sel[k] = (unsigned short)(60 + k); g_snd_seq_buf_sel = 70; g_snd_timbres_loaded = (unsigned char)((i >> 3) & 1); P32_SET(g_snd_timbre_bank, mpool[5]); g_snd_cur_song = -1;
        snd_music_shutdown(); { char id[40]; sprintf(id, "music_shutdown %d", i); show(id); } }
    reset(); g_snd_music_ready = 1; g_snd_cur_song = 2; g_snd_cur_handle = 42; setsc(&s_seq_status, 2, 1, 2, 2, 2, 2, 2); g_snd_song_loaded[1] = g_snd_song_loaded[5] = 1; g_snd_song_handle[1] = 41; g_snd_song_handle[5] = 45;
    snd_music_shutdown(); show("music_shutdown while playing");
    /* find_timbre: a table of six-byte entries (bank, patch, offset) ended by patch -1 */
    { static unsigned char tbl[40]; int a, b; crc = 0;
      memset(tbl, 0, sizeof tbl); tbl[0] = 3; tbl[1] = 1; *(int *)(tbl + 2) = 0x100; tbl[6] = 4; tbl[7] = 1; *(int *)(tbl + 8) = 0x200; tbl[12] = 4; tbl[13] = 2; *(int *)(tbl + 14) = 0x300; tbl[18] = 9; tbl[19] = (unsigned char)-1;
      reset(); P32_SET(g_snd_timbre_bank, tbl);
      for (a = 0; a < 5; a++) for (b = 0; b < 10; b++) { char *q = snd_music_find_timbre((unsigned short)a, (unsigned short)b); if (q) t_line("find_timbre a=%d b=%d -> offset %d", a, b, (int)(q - (char *)tbl)); crc = t_crc_long(crc, q ? q - (char *)tbl : -1); }
      t_line("find_timbre sweep crc=%08lx", crc); show("find_timbre"); }
    for (i = 0; i < 2; i++) { reset(); g_snd_music_ready = i; f_blk_len = 24; p = snd_music_read_block(1, 8); t_line("  read_block -> %d len=%d data=%02x", idx_pool(p), p ? *(int *)p : -1, p ? ((unsigned char *)p)[27] : 0); show("music_read_block"); }
    for (i = 0; i < 4; i++) { reset(); g_snd_music_ready = i & 1; snd_music_free_block((i >> 1) ? mpool[2] : 0); show("music_free_block"); }
    /* volume_scaled: driver type 3 scales by 90% (rounded) */
    { static const int vols[] = { 0, 1, 10, 55, 100, 127, -4 };
      for (i = 0; i < 7; i++) for (m = 2; m <= 4; m += 1) { reset(); mode(m); g_snd_music_volume = vols[i]; r = snd_music_volume_scaled(); t_line("volume_scaled vol=%d mode=%d -> %d cfg=%d", vols[i], m, r, P32_GET(g_snd_cfg) == cfg); } }
    /* load_song: ready, loaded, handle result, timbre requests; with the timbres loaded, a bank whose directory is empty (lane 5.E:
       before, the bank pointer stayed 0 and snd_music_find_timbre scanned the directory at address 0 - what lay there under
       DOS/4GW, the real-mode interrupt table) */
    for (i = 0; i < 12; i++) { char id[60]; static signed char nodir[6] = { 0, -1 };
        reset(); g_snd_music_ready = i != 0; g_snd_music_driver = 4; P32_SET(g_snd_seq_buf, pool[1]); P32_SET(g_snd_state_buf[3], pool[2]); g_snd_timbres_loaded = (unsigned char)(i >= 3); g_snd_song_loaded[3] = (unsigned char)(i == 1);
        if (i >= 3) P32_SET(g_snd_timbre_bank, nodir);
        if (i >= 4) setsc(&s_timbre_req, 3, 0x0102, 0x0304, 0xffff, 0, 0, 0); if (i == 5) setsc(&s_timbre_req, 2, 0x0102, 0xffff, 0, 0, 0, 0);
        if (i == 2) { /* status unused: handle -1 impossible via the fake: set below */ }
        snd_music_load_song(3); sprintf(id, "load_song case %d", i); show(id); }
    { static unsigned char tbl[40]; memset(tbl, 0, sizeof tbl); tbl[0] = 2; tbl[1] = 1; *(int *)(tbl + 2) = 0x10; tbl[6] = 4; tbl[7] = 3; *(int *)(tbl + 8) = 0x20; tbl[12] = 0; tbl[13] = (unsigned char)-1;
      for (i = 0; i < 3; i++) { char id[60]; reset(); g_snd_music_ready = 1; g_snd_music_driver = 4; P32_SET(g_snd_seq_buf, pool[1]); P32_SET(g_snd_state_buf[0], pool[2]); g_snd_timbres_loaded = 1; P32_SET(g_snd_timbre_bank, tbl);
        setsc(&s_timbre_req, 4, 0x0201, i == 2 ? 0x0305 : 0x0403, 0xffff, 0, 0, 0); snd_music_load_song(0); sprintf(id, "load_song with a real timbre table case %d", i); show(id); } }
    /* load_song: the driver refuses the sequence (handle -1): the slot stays unloaded, no timbre is asked for (4.S16) */
    reset(); g_snd_music_ready = 1; g_snd_music_driver = 4; P32_SET(g_snd_seq_buf, pool[1]); P32_SET(g_snd_state_buf[3], pool[2]); g_snd_timbres_loaded = 1; f_seq_fail = 1;
    snd_music_load_song(3); show("load_song_refused");
    for (i = 0; i < 2; i++) { reset(); g_snd_music_ready = i; g_snd_music_driver = 4; g_snd_song_handle[2] = 42; snd_music_release_song(2); show("release_song"); }
    for (i = 0; i < 6; i++) { reset(); g_snd_music_ready = i != 0; g_snd_music_driver = 4; for (k = 0; k < 8; k++) { g_snd_song_handle[k] = 30 + k; g_snd_song_loaded[k] = (unsigned char)(k & 1 || i == 5); }
        setsc(&s_seq_status, 4, 0, 1, 2, 3, 0, 0); if (i == 2) setsc(&s_seq_status, 1, 1, 0, 0, 0, 0, 0); if (i == 3) setsc(&s_seq_status, 1, 2, 0, 0, 0, 0, 0); if (i == 4) setsc(&s_seq_status, 1, 3, 0, 0, 0, 0, 0);
        snd_music_release_all(); show("release_all"); }
    reset(); snd_music_set_res_type(-9); snd_music_set_alt_offset(321); show("set_res_type, set_alt_offset");

    /* start / start_fade_in / switch: ready, enabled, same song, the handle, the config mode */
    for (i = 0; i < 40; i++) { char id[60]; int k2 = (i & 8) ? -1 : 2;
        reset(); g_snd_music_ready = (i & 1) == 0 || i > 3; g_snd_music_enabled = (unsigned char)((i & 2) ? 0 : 1); if (i < 4) { g_snd_music_ready = (i & 1) == 0; }
        g_snd_music_driver = 4; P32_SET(g_snd_seq_buf, pool[1]); for (k = 0; k < 8; k++) P32_SET(g_snd_state_buf[k], pool[3]); g_snd_music_ready = i > 1 ? 1 : (i & 1) == 0; g_snd_music_enabled = (unsigned char)(i == 1 ? 0 : 1);
        g_snd_cur_song = (i & 4) ? 2 : -1; g_snd_cur_handle = 42; mode((i >> 4) ? 3 : 2 + (i & 1)); g_snd_music_volume = 77 + (i & 3); g_snd_music_tempo = 91; g_snd_timbres_loaded = 0;
        setsc(&s_seq_status, 3, 1, 2, 2, 2, 2, 2); g_snd_song_loaded[2] = (unsigned char)((i >> 2) & 1);
        snd_music_start(k2); sprintf(id, "music_start case %d song %d", i, k2); show(id); }
    for (i = 0; i < 16; i++) { char id[60]; int k2 = (i & 8) ? -1 : 3;
        reset(); g_snd_music_ready = i & 1 || i > 5; g_snd_music_enabled = (unsigned char)(i != 2); g_snd_music_driver = 4; P32_SET(g_snd_seq_buf, pool[1]); for (k = 0; k < 8; k++) P32_SET(g_snd_state_buf[k], pool[3]);
        g_snd_cur_song = (i & 4) ? 3 : 1; g_snd_cur_handle = 42; mode(i & 3); g_snd_music_volume = 70; g_snd_music_tempo = 92; setsc(&s_seq_status, 2, 0, 2, 0, 0, 0, 0);
        snd_music_start_fade_in(k2, 25); sprintf(id, "start_fade_in case %d song %d", i, k2); show(id); }
    for (i = 0; i < 32; i++) { char id[60]; int k2 = (i & 16) ? 4 : -1; int t = (i & 2) ? 13 : 0;
        reset(); g_snd_music_ready = i != 0 && i != 1; g_snd_music_enabled = (unsigned char)(i != 2 && i != 3); g_snd_music_driver = 4; P32_SET(g_snd_seq_buf, pool[1]); for (k = 0; k < 8; k++) P32_SET(g_snd_state_buf[k], pool[3]);
        g_snd_cur_song = (i & 4) ? 4 : 1; g_snd_cur_handle = 42; g_snd_song_handle[4] = (i & 8) ? -1 : 44; mode((i & 1) ? 3 : 2); g_snd_song_loaded[4] = (unsigned char)(i & 1 ? 1 : (i >> 1) & 1); g_snd_music_volume = 66; g_snd_music_tempo = 93;
        setsc(&s_seq_status, 2, 1, 2, 2, 2, 2, 2); snd_music_switch(k2, t); sprintf(id, "music_switch case %d song %d t %d", i, k2, t); show(id); }
    /* play / play_fade: group change, driver types, resource missing not handled */
    for (i = 0; i < 16; i++) { char id[60];
        reset(); g_snd_music_ready = i != 0; g_snd_music_enabled = (unsigned char)(i != 1); g_snd_music_driver = 4; P32_SET(g_snd_seq_buf, pool[1]); for (k = 0; k < 8; k++) P32_SET(g_snd_state_buf[k], pool[3]);
        g_snd_cur_group = (i & 2) ? 2 : 1; g_snd_music_alt_offset = 10; g_snd_music_res_type = 7; mode((i >> 2) % 5); g_snd_cur_song = -1; g_snd_song_handle[5] = 45; setsc(&s_seq_status, 2, 1, 2, 2, 2, 2, 2);
        for (k = 0; k < 8; k++) g_snd_song_loaded[k] = (unsigned char)(k == 5);
        snd_music_play(2, 5); sprintf(id, "music_play case %d", i); show(id); t_line("   seq buffer %08lx", t_crc(0, pool[1], 64)); }
    for (i = 0; i < 16; i++) { char id[60];
        reset(); g_snd_music_ready = i != 0; g_snd_music_enabled = (unsigned char)(i != 1); g_snd_music_driver = 4; P32_SET(g_snd_seq_buf, pool[1]); for (k = 0; k < 8; k++) P32_SET(g_snd_state_buf[k], pool[3]);
        g_snd_cur_group = (i & 2) ? 2 : 1; g_snd_music_alt_offset = 10; g_snd_music_res_type = 7; mode((i >> 2) % 5); g_snd_cur_song = -1; g_snd_song_handle[5] = 45; setsc(&s_seq_status, 2, 1, 2, 2, 2, 2, 2);
        snd_music_play_fade(2, 5, 17); sprintf(id, "play_fade case %d", i); show(id); t_line("   seq buffer %08lx", t_crc(0, pool[1], 64)); }
    /* stop: the paths of the status, the silent sequence detour and the wait for it */
    for (i = 0; i < 14; i++) { char id[60];
        reset(); g_snd_music_ready = i != 0; g_snd_cur_song = i == 1 ? -1 : 6; g_snd_cur_handle = 46; g_snd_music_driver = 4; P32_SET(g_snd_seq_buf, pool[1]); P32_SET(g_snd_state_buf[0], pool[2]); g_snd_music_tempo = 88;
        g_snd_song_handle[0] = i == 5 ? -1 : 40; g_snd_song_loaded[0] = (unsigned char)(i == 6 || i == 5 ? 1 : 0);
        if (i == 5) g_snd_song_loaded[0] = 1;
        setsc(&s_seq_status, 4, i % 4, 1, 1 + (i & 1), 2, 2, 2);
        if (i >= 8) setsc(&s_seq_status, 5, 0, 1, 0, 1, 2, 0);
        snd_music_stop(); sprintf(id, "music_stop case %d", i); show(id); }
    /* fade_out / fade_to_song / wait_fade */
    for (i = 0; i < 8; i++) { char id[60]; reset(); g_snd_music_ready = i != 0; g_snd_cur_song = i == 1 ? -1 : 3; g_snd_cur_handle = 43; g_snd_music_driver = 4; setsc(&s_seq_status, 1, i & 3, 0, 0, 0, 0, 0); snd_music_fade_out(30 + i); sprintf(id, "fade_out case %d", i); show(id); }
    for (i = 0; i < 4; i++) { char id[60]; reset(); g_snd_music_ready = i & 1; g_snd_music_enabled = (unsigned char)(i >> 1); g_snd_music_driver = 4; P32_SET(g_snd_seq_buf, pool[1]); P32_SET(g_snd_state_buf[0], pool[2]); P32_SET(g_snd_state_buf[3], pool[2]); g_snd_cur_song = 1; g_snd_cur_handle = 41; g_snd_song_handle[1] = 41; g_snd_song_loaded[1] = 1;
        setsc(&s_seq_status, 2, 1, 2, 2, 2, 2, 2); snd_music_fade_to_song(3, 9); sprintf(id, "fade_to_song case %d", i); show(id); }
    for (i = 0; i < 6; i++) { char id[60]; reset(); g_snd_music_ready = i != 0; g_snd_cur_song = i == 1 ? -1 : 3; g_snd_cur_handle = 43; g_snd_music_driver = 4; P32_SET(g_snd_seq_buf, pool[1]); P32_SET(g_snd_state_buf[0], pool[2]);
        setsc(&s_seq_status, 3, i >= 4 ? 0 : 1, 1, 2, 2, 2, 2); if (i == 3) setsc(&s_seq_status, 1, 2, 0, 0, 0, 0, 0); setsc(&s_seq_volume, 3, 6, 3, 0, 0, 0, 0);
        if (i == 2) { setsc(&s_seq_status, 5, 1, 1, 2, 2, 2, 2); }
        snd_music_wait_fade(); sprintf(id, "wait_fade case %d", i); show(id); }
    /* volume / tempo / queries */
    for (i = 0; i < 16; i++) { char id[60]; reset(); g_snd_music_ready = i & 1; g_snd_cur_song = (i & 2) ? 3 : -1; g_snd_cur_handle = 43; g_snd_music_driver = 4; mode((i & 4) ? 3 : 1);
        setsc(&s_seq_volume, 1, (i & 8) ? 0x64 : 0x32, 0, 0, 0, 0, 0); g_snd_music_volume = (i == 15) ? 80 : 80; snd_music_set_volume(i == 15 ? 80 : 50 + i); sprintf(id, "set_volume case %d", i); show(id); }
    for (i = 0; i < 6; i++) { char id[60]; reset(); g_snd_music_ready = i & 1; g_snd_cur_song = (i & 2) ? 3 : -1; g_snd_cur_handle = 43; g_snd_music_driver = 4; snd_music_set_tempo(i == 4 ? 100 : 120 + i); sprintf(id, "set_tempo case %d", i); show(id); }
    for (i = 0; i < 8; i++) { char id[60]; reset(); g_snd_music_ready = i & 1; g_snd_cur_song = (i & 2) ? 3 : -1; g_snd_cur_handle = 43; g_snd_music_driver = 4; g_snd_cur_group = 9 + i; g_snd_music_tempo = 5 + i; g_snd_music_volume = 15 + i;
        setsc(&s_seq_status, 1, i >> 2 ? 1 : 0, 0, 0, 0, 0, 0); if (i == 7) setsc(&s_seq_status, 1, 2, 0, 0, 0, 0, 0);
        t_line("case %d: song=%d group=%d tempo=%d volume=%d active=%d", i, snd_music_get_song(), snd_music_get_group(), snd_music_get_tempo(), snd_music_get_volume(), snd_music_is_active()); lg_dump("   log"); }
    for (i = 0; i < 8; i++) { char id[60]; reset(); g_snd_music_ready = i & 1; g_snd_music_enabled = 9; g_snd_cur_song = (i & 2) ? 3 : -1; g_snd_cur_handle = 43; g_snd_music_driver = 4; g_snd_song_handle[0] = 40; setsc(&s_seq_status, 2, 1, 2, 2, 2, 2, 2);
        snd_music_set_enabled(i & 4 ? 0 : (i == 1 ? 0x100 : 3)); sprintf(id, "set_enabled case %d", i); show(id); }
    return t_done();
}
