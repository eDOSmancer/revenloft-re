/* pfaudio.h - what the sound interface's implementation (pfaudio.c, compiled once per program) shares with the rest of
   the SDL program (pfaudio_core.c, linked once; lane 5.N).  Not a header of the game. */
#ifndef PFAUDIO_H
#define PFAUDIO_H
#include <stddef.h>
#include <pthread.h>

struct pfa;
struct pfsdl_audio {
    struct pfa *engine;                     /* 0: no audio device */
    pthread_mutex_t *lock;                  /* the lock the audio thread renders under */
    const unsigned char *config;            /* the running program's configuration block (+0x14: a digital driver) */
    int nreg, music_handle, sfx_handle;     /* the drivers the running program registered */
};
extern struct pfsdl_audio pfsdl_audio;
extern void (*pfsdl_audio_trace)(const char *line);          /* one line per call, 0: off */

void pfsdl_audio_bind(struct pfa *engine, pthread_mutex_t *lock);     /* audio.c: the engine and its lock */
void pfsdl_audio_program_start(const unsigned char *config);         /* main.c: a program starts (nothing plays) */
void pfsdl_audio_program_end(void);                                  /* prog.c: a program ended */
unsigned pfsdl_audio_enter(void);           /* the engine's lock taken, the event delivery held (pfm_hold) */
void pfsdl_audio_leave(unsigned held);      /* released: an entry point of the delivery (pfm_release) */
void pfsdl_audio_tr(const char *fmt, long a, long b, long c, long d, long r);
unsigned long pfsdl_iff_size(const void *data, unsigned long limit); /* an XMIDI file's extent: its IFF chunks */
unsigned long pfsdl_audio_extent(const void *p);                     /* the DOS block that holds p, else 1 MB */
#endif
