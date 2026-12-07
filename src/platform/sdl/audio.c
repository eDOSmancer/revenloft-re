/* @host */
/* audio.c - the sound of the SDL3 program (lane 5.F): the portable audio engine (src/platform/audio, pfa_*; the
   owner's choice: an own XMIDI sequencer and VOC mixer with the ymfm OPL core in place of AIL) pulled by SDL's audio
   thread.  SDL calls back for more samples; the callback renders them with pfa_render under the lock the game's AIL
   calls take as well (ail.c: the game waits on a sequence's status in a busy loop, so the engine must advance while
   the game runs).  Music is FM only on this backend: OPL3 (the Sound Blaster Pro 2 driver's model) unless --opl2; the
   digital driver is the mono DAC of the Sound Blaster (A32SBDG); the VOC block type 9 of effect 64 stays silent, as
   every digital driver of the game skips it. */
#include <SDL3/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include "pfa.h"

extern void pfsdl_ail_bind(struct pfa *engine, pthread_mutex_t *lock);
extern void (*pfsdl_ail_trace)(const char *line);
static void trace_err(const char *line) { fprintf(stderr, "ail: %s\n", line); }
static struct pfa *engine;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static SDL_AudioStream *stream;

static void SDLCALL feed(void *user, SDL_AudioStream *s, int additional, int total)
{
    static int16_t buf[2 * 1024];
    (void)user; (void)total;
    while (additional > 0) {
        int frames = additional / 4; if (frames > 1024) frames = 1024; if (frames < 1) frames = 1;
        pthread_mutex_lock(&lock);
        pfa_render(engine, buf, (size_t)frames);
        pthread_mutex_unlock(&lock);
        SDL_PutAudioStreamData(s, buf, frames * 4);
        additional -= frames * 4;
    }
}

/* returns 1 with sound, 0 without (the AIL calls then answer as a driver that ends at once) */
int pfsdl_audio_init(int opl2)
{
    struct pfa_config cfg = { 44100, PFA_MUSIC_OPL3, 0, 0, 0 };
    SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, 44100 };
    if (opl2) cfg.music = PFA_MUSIC_OPL2;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) { fprintf(stderr, "no sound: %s\n", SDL_GetError()); return 0; }
    if (!(engine = pfa_create(&cfg))) { fprintf(stderr, "no sound: the audio engine\n"); return 0; }
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, 0);
    if (!stream) { fprintf(stderr, "no sound: %s\n", SDL_GetError()); pfa_destroy(engine); engine = 0; return 0; }
    pfsdl_ail_bind(engine, &lock);
    if (getenv("RAVENLOFT_AIL_TRACE")) pfsdl_ail_trace = trace_err;   /* the game's AIL calls on stderr */
    SDL_ResumeAudioStreamDevice(stream);
    return 1;
}
