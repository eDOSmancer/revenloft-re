/* @host */
/* pfaudio_core.c - the state the sound interface's implementation (pfaudio.c, one copy per program) shares, linked
   once into the SDL program (lanes 5.F, 5.G, 5.K, 5.N): the audio engine and the lock its audio thread renders under
   (audio.c binds them), the drivers the running program registered (reset at each program's start and end: main.c,
   prog.c), the lock with the event delivery held around every call that touches the engine, and the trace. */
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include "pfa.h"
#include "machine.h"
#include "pfaudio.h"

struct pfsdl_audio pfsdl_audio = { 0, 0, 0, 0, -1, -1 };
void (*pfsdl_audio_trace)(const char *line);

void pfsdl_audio_bind(struct pfa *engine, pthread_mutex_t *lock) { pfsdl_audio.engine = engine; pfsdl_audio.lock = lock; }

static unsigned long long held_at;           /* lane 5.G: how long a call of the game holds the lock */
static unsigned long long mono_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (unsigned long long)t.tv_sec * 1000000000ULL + (unsigned long long)t.tv_nsec; }
/* the engine's lock with the delivery of events held (pfm_hold: the interrupt flag cleared on the machine; on the direct
   backend a held section, lane 5.K) - an interrupt handler of the game that called a sound function while the game's
   thread held the lock would wait for itself - and the release, an entry point of the delivery */
unsigned pfsdl_audio_enter(void) { unsigned f = pfm_hold(); if (pfsdl_audio.lock) { pthread_mutex_lock(pfsdl_audio.lock); held_at = mono_ns(); } return f; }
void pfsdl_audio_leave(unsigned f)
{
    if (pfsdl_audio.lock) { unsigned long long h = mono_ns() - held_at; if (h > pfm_stats.audio_hold_max_ns) pfm_stats.audio_hold_max_ns = h; pthread_mutex_unlock(pfsdl_audio.lock); }
    pfm_release(f);
}
void pfsdl_audio_tr(const char *fmt, long a, long b, long c, long d, long r)
{
    char buf[160];
    if (!pfsdl_audio_trace) return;
    snprintf(buf, sizeof buf, fmt, a, b, c, d, r);
    pfsdl_audio_trace(buf);
}

/* a new program (src/app/sdl/main.c): nothing of the last one plays, the drivers are registered again */
void pfsdl_audio_program_start(const unsigned char *cfg)
{
    unsigned f = pfsdl_audio_enter(); int h;
    if (pfsdl_audio.engine) { for (h = 0; h < PFA_NSEQS; h++) { pfa_seq_stop(pfsdl_audio.engine, h); pfa_seq_release(pfsdl_audio.engine, h); } pfa_voc_stop(pfsdl_audio.engine); }
    pfsdl_audio.nreg = 0; pfsdl_audio.config = cfg; pfsdl_audio.music_handle = pfsdl_audio.sfx_handle = -1;
    pfsdl_audio_leave(f);
}
/* a program ended (src/platform/sdl/prog.c, lane 5.G): nothing plays from its memory, which is freed next */
void pfsdl_audio_program_end(void) { pfsdl_audio_program_start(pfsdl_audio.config); }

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
unsigned long pfsdl_audio_extent(const void *p)
{
    unsigned long n = pfm_dos_block_size(p);
    return n ? n : 0x100000UL;
}
