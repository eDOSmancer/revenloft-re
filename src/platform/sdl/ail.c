/* @host */
/* ail.c - the AIL/32 calls of the game on the portable audio engine (lane 5.F; src/platform/audio, pfa_*).  The game's
   music and sound-effect modules (src/engine/audio/music.c, sfx.c) call the AIL run-time's entry points; the SDL3
   program links these functions in their place (tools/port/sdlprog.py renames each program's AIL entry - its original
   name - to pfsdl_<new name>; no game source changes), each mapping one to one onto an engine call:

     pf_audio_startup / pf_audio_shutdown              -                       (the engine runs from the program's start)
     pf_audio_register_driver                     -                       a handle: the program's first registration is
                                                                     the digital driver when the configuration has
                                                                     one (sys_init initialises sound effects first),
                                                                     the next the music driver
     pf_audio_describe_driver                     -                       type 2 (digital) / 3 (XMIDI)
     pf_audio_detect_device / pf_audio_init_driver     -                       found / nothing to do
     pf_audio_release_driver               pfa_seq_stop / pfa_voc_stop of what plays on it
     pf_audio_state_table_size                    -                       0x100 (the game allocates it, the engine keeps
                                                                     its own state)
     pf_audio_timbre_cache_size           -                       3584 (AIL's DEF_TC_SIZE: the engine's cache)
     pf_audio_define_timbre_cache                 -
     pf_audio_register_sequence                   pfa_seq_register        the XMIDI file's size from its IFF chunks
     pf_audio_release_sequence             pfa_seq_release
     pf_audio_timbre_request / pf_audio_install_timbre pfa_timbre_request / pfa_timbre_install
     ail_start / stop / resume_sequence      pfa_seq_start / pfa_seq_stop / pfa_seq_resume
     pf_audio_sequence_status / pf_audio_sequence_volume  pfa_seq_status / pfa_seq_volume
     pf_audio_set_sequence_volume / _tempo        pfa_seq_set_volume / pfa_seq_set_tempo
     pf_audio_format_voc_file                     -                       (the engine reads the file as it is)
     pf_audio_play_voc_file               pfa_voc_load            AIL's play_VOC_file (driver function 7Bh); the
                                                                     file's extent: its DOS memory block
     ail_start / stop_digital_playback       pfa_voc_start / pfa_voc_stop
     pf_audio_digital_status             pfa_voc_status
     pf_audio_load_driver (CODE.2's driver loader)    -                       a stand-in image (nothing of the driver runs)

   The engine is pulled by the audio thread (audio.c: pfa_render under the lock); every call here takes the same lock,
   with the delivery of events held (pfm_hold: the interrupt flag cleared on the machine; lane 5.K) (an interrupt handler of the game that calls a sound function while the game's
   thread holds the lock would wait for itself).  Without an engine (no audio device) the calls answer as with a
   driver that plays nothing and ends at once.  A trace (pfsdl_ail_trace) gets one line per call. */
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include "pfa.h"
#include "machine.h"


struct ail_driver_info { int min_api_version, type; };
static struct pfa *A;
static pthread_mutex_t *L;
static int nreg, music_handle = -1, sfx_handle = -1;
static const unsigned char *config;         /* the program's configuration block (+0x14: a digital driver configured) */
static struct ail_driver_info info[2] = { { 0x200, 2 }, { 0x200, 3 } };
void (*pfsdl_ail_trace)(const char *line);

void pfsdl_ail_bind(struct pfa *engine, pthread_mutex_t *lock) { A = engine; L = lock; }

static unsigned long long held_at;           /* lane 5.G: how long a call of the game holds the lock */
static unsigned long long mono_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (unsigned long long)t.tv_sec * 1000000000ULL + (unsigned long long)t.tv_nsec; }
static unsigned enter(void) { unsigned f = pfm_hold(); if (L) { pthread_mutex_lock(L); held_at = mono_ns(); } return f; }
static void leave(unsigned f)
{
    if (L) { unsigned long long h = mono_ns() - held_at; if (h > pfm_stats.audio_hold_max_ns) pfm_stats.audio_hold_max_ns = h; pthread_mutex_unlock(L); }
    pfm_release(f);
}
static void tr(const char *fmt, long a, long b, long c, long d, long r)
{
    char buf[160];
    if (!pfsdl_ail_trace) return;
    snprintf(buf, sizeof buf, fmt, a, b, c, d, r);
    pfsdl_ail_trace(buf);
}

/* a new program (src/app/sdl/main.c): nothing of the last one plays, the drivers are registered again */
void pfsdl_ail_program_start(const unsigned char *cfg)
{
    unsigned f = enter(); int h;
    if (A) { for (h = 0; h < PFA_NSEQS; h++) { pfa_seq_stop(A, h); pfa_seq_release(A, h); } pfa_voc_stop(A); }
    nreg = 0; config = cfg; music_handle = sfx_handle = -1;
    leave(f);
}
/* a program ended (src/platform/sdl/prog.c, lane 5.G): nothing plays from its memory, which is freed next */
void pfsdl_ail_program_end(void) { pfsdl_ail_program_start(config); }

void pfsdl_ail_startup(void) { tr("ail_startup", 0, 0, 0, 0, 0); }
void pfsdl_ail_shutdown(int msg) { tr("ail_shutdown %ld", msg, 0, 0, 0, 0); }
int pfsdl_ail_register_driver(void *image)
{
    int h = nreg++;
    (void)image;
    if (h == 0 && config && (config[0x14] | config[0x15])) sfx_handle = h; else music_handle = h;
    tr(h == sfx_handle ? "ail_register_driver -> %ld (digital)" : "ail_register_driver -> %ld (music)", h, 0, 0, 0, 0);
    return h;
}
struct ail_driver_info *pfsdl_ail_describe_driver(int h) { return &info[h == sfx_handle ? 0 : 1]; }
int pfsdl_ail_detect_device(int h, int io, int irq, int dma, int drq) { (void)h; (void)io; (void)irq; (void)dma; (void)drq; return 1; }
void pfsdl_ail_init_driver(int h, int io, int irq, int dma, int drq) { (void)io; (void)irq; (void)dma; (void)drq; tr("ail_init_driver %ld", h, 0, 0, 0, 0); }
void pfsdl_ail_release_driver_handle(int h)
{
    unsigned f = enter(); int k;
    if (A && h == music_handle) for (k = 0; k < PFA_NSEQS; k++) pfa_seq_stop(A, k);
    if (A && h == sfx_handle) pfa_voc_stop(A);
    leave(f);
    tr("ail_release_driver_handle %ld", h, 0, 0, 0, 0);
}
int pfsdl_ail_state_table_size(int h) { (void)h; return 0x100; }
int pfsdl_ail_default_timbre_cache_size(int h) { (void)h; return 3584; }
void pfsdl_ail_define_timbre_cache(int h, void *cache, int size) { (void)h; (void)cache; (void)size; }
void *pfsdl_ail_lx_load(void *image, int flags, int x) { static int stand_in[4]; (void)image; (void)flags; (void)x; return stand_in; }

static unsigned long be32(const unsigned char *p) { return (unsigned long)p[0] << 24 | (unsigned long)p[1] << 16 | (unsigned long)p[2] << 8 | p[3]; }
/* the XMIDI file's extent: its top-level IFF chunks (FORM XDIR, CAT XMID, ...) up to the first that is none, within the
   DOS block that holds it */
unsigned long pfsdl_iff_size(const void *data, unsigned long limit)
{
    const unsigned char *p = data; unsigned long at = 0, len;
    while (at + 8 <= limit && (!memcmp(p + at, "FORM", 4) || !memcmp(p + at, "CAT ", 4) || !memcmp(p + at, "LIST", 4))) {
        len = be32(p + at + 4);
        if (len > limit - at - 8) return limit;
        at += 8 + len + (len & 1);
    }
    return at < limit ? at : limit;
}
static unsigned long extent(const void *p)
{
    unsigned long n = pfm_dos_block_size(p);
    return n ? n : 0x100000UL;
}
int pfsdl_ail_register_sequence(int drv, void *xmidi, int seq_num, void *state, int ctrl)
{
    unsigned f = enter(); int h = -1;
    (void)state; (void)ctrl;
    if (A) h = pfa_seq_register(A, xmidi, pfsdl_iff_size(xmidi, extent(xmidi)), seq_num);
    leave(f);
    tr("ail_register_sequence %ld %ld -> pfa_seq_register = %ld", drv, seq_num, h, 0, 0);
    return h;
}
#define SEQ_CALL(name, call, what) \
    void pfsdl_ail_##name(int drv, int h) { unsigned f = enter(); if (A) call(A, h); leave(f); tr("ail_" #name " %ld %ld -> " what, drv, h, 0, 0, 0); }
SEQ_CALL(release_sequence_handle, pfa_seq_release, "pfa_seq_release")
SEQ_CALL(start_sequence, pfa_seq_start, "pfa_seq_start")
SEQ_CALL(stop_sequence, pfa_seq_stop, "pfa_seq_stop")
SEQ_CALL(resume_sequence, pfa_seq_resume, "pfa_seq_resume")
int pfsdl_ail_sequence_status(int drv, int h)
{
    unsigned f = enter(); int r = PFA_SEQ_DONE;
    if (A) r = pfa_seq_status(A, h);
    leave(f);
    tr("ail_sequence_status %ld %ld -> pfa_seq_status = %ld", drv, h, r, 0, 0);
    return r;
}
int pfsdl_ail_sequence_volume(int drv, int h)
{
    unsigned f = enter(); int r = 0;
    if (A) r = pfa_seq_volume(A, h);
    leave(f);
    tr("ail_sequence_volume %ld %ld -> pfa_seq_volume = %ld", drv, h, r, 0, 0);
    return r;
}
void pfsdl_ail_set_sequence_volume(int drv, int h, int vol, int ms)
{
    unsigned f = enter();
    if (A) pfa_seq_set_volume(A, h, vol, ms);
    leave(f);
    tr("ail_set_sequence_volume %ld %ld %ld %ld -> pfa_seq_set_volume", drv, h, vol, ms, 0);
}
void pfsdl_ail_set_sequence_tempo(int drv, int h, int pct, int ms)
{
    unsigned f = enter();
    if (A) pfa_seq_set_tempo(A, h, pct, ms);
    leave(f);
    tr("ail_set_sequence_tempo %ld %ld %ld %ld -> pfa_seq_set_tempo", drv, h, pct, ms, 0);
}
int pfsdl_ail_timbre_request(int drv, int h)
{
    unsigned f = enter(); unsigned r = 0xffff;
    if (A) r = pfa_timbre_request(A, h);
    leave(f);
    tr("ail_timbre_request %ld %ld -> pfa_timbre_request = %04lx", drv, h, (long)r, 0, 0);
    return (int)r;
}
void pfsdl_ail_install_timbre(int drv, int bank, int patch, void *timbre)
{
    unsigned f = enter();
    if (A) pfa_timbre_install(A, bank, patch, timbre);
    leave(f);
    tr("ail_install_timbre %ld %ld %ld -> pfa_timbre_install", drv, bank, patch, 0, 0);
}
void pfsdl_ail_format_voc_file(int drv, void *voc, int block) { (void)voc; tr("ail_format_voc_file %ld %ld", drv, block, 0, 0, 0); }
void pfsdl_ail_register_sound_buffer(int drv, void *voc, int seg, int block)
{
    unsigned f = enter(); int r = 0;
    (void)seg;
    if (A) r = pfa_voc_load(A, voc, extent(voc), block);
    leave(f);
    tr("ail_register_sound_buffer %ld %ld -> pfa_voc_load = %ld", drv, block, r, 0, 0);
}
void pfsdl_ail_start_digital_playback(int drv) { unsigned f = enter(); if (A) pfa_voc_start(A); leave(f); tr("ail_start_digital_playback %ld -> pfa_voc_start", drv, 0, 0, 0, 0); }
void pfsdl_ail_stop_digital_playback(int drv) { unsigned f = enter(); if (A) pfa_voc_stop(A); leave(f); tr("ail_stop_digital_playback %ld -> pfa_voc_stop", drv, 0, 0, 0, 0); }
int pfsdl_ail_digital_playback_status(int drv)
{
    unsigned f = enter(); int r = PFA_DAC_DONE;
    if (A) r = pfa_voc_status(A);
    leave(f);
    tr("ail_digital_playback_status %ld -> pfa_voc_status = %ld", drv, r, 0, 0, 0);
    return r;
}
