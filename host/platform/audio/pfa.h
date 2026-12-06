/* pfa.h - the portable audio engine (phase 5, lane 5.D; docs/REFACTOR.md 6.6 "Status: 5.D").

   What the AIL/32 drivers of the game do, without DOS: an XMIDI sequencer at the AIL time base (120 intervals per
   second), the Ad Lib-class FM driver model (Miles AIL "YAMAHA.INC": voice slots, voice stealing by priority, the
   timbre cache with LRU replacement, the register arithmetic) driving an emulated OPL2 or OPL3 (ymfm), and the
   digital driver's Creative Voice File player (block chain, repeat loops, silence, markers), mixed into signed
   16-bit interleaved stereo PCM that the caller pulls.  A future modern backend (SDL3) puts this behind the
   platform interface; nothing here knows about SDL, files, threads or time.  It lives in host/, not src/: every
   C file under src/ is a fragment of one of the two DOS programs for the build tools (tools/fragments.py), and this
   code belongs to neither of them (yet).

   Every piece of state lives in the context (struct pfa); there are no globals.  Data handed to pfa_seq_register
   and pfa_voc_load is referenced, not copied (as AIL does): it must stay valid while the sequence is registered /
   the sample is loaded.  Timbres are copied into the context's timbre cache.

   Calls are named after the AIL driver functions they model (AIL 2.x function numbers in brackets); handles,
   channel numbers (1-based where AIL takes them 1-based), percentages and milliseconds as in AIL.  Where the
   original behaviour is undefined (a released handle, a timbre size the driver cannot play) the behaviour chosen
   here is written at the call. */
#ifndef PFA_H
#define PFA_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------ configuration */
struct pfa_trace;
enum { PFA_MUSIC_NONE = 0, PFA_MUSIC_OPL2 = 2, PFA_MUSIC_OPL3 = 3 };
struct pfa_config {
    unsigned rate;              /* output frames per second, 4000..192000 */
    int music;                  /* PFA_MUSIC_OPL2: Ad Lib / Sound Blaster FM (9 voices, mono; A32ADLIB, A32SBFM);
                                   PFA_MUSIC_OPL3: Sound Blaster Pro 2 FM (18 voices, AIL's pan thresholds; A32SP2FM);
                                   PFA_MUSIC_NONE: sequences run, nothing sounds */
    int digital_stereo;         /* 0: mono DAC as on a Sound Blaster 1.x/2.0 (A32SBDG): volume and pan have no effect;
                                   1: AIL's volume x pan law (DMASOUND set_volume) without the cards' 4-bit steps */
    int voc_block9;             /* 0: skip VOC block type 9 as every digital driver of the game does (verified in
                                   A32SBDG.DLL); 1: play it (8-bit mono PCM only) */
    const struct pfa_trace *trace;  /* optional: traced from the driver's initialisation on (pfa_set_trace below) */
};

struct pfa;                                                 /* the context */
struct pfa *pfa_create(const struct pfa_config *cfg);       /* 0 on a bad configuration or no memory */
void pfa_destroy(struct pfa *a);

/* Render `frames` stereo frames (L, R) into `out` (2 * frames values), advancing music and samples. */
void pfa_render(struct pfa *a, int16_t *out, size_t frames);

/* One 120 Hz driver service (what AIL's timer interrupt calls), without producing samples: for tests and tools. */
void pfa_service(struct pfa *a);
uint32_t pfa_service_count(const struct pfa *a);

/* ------------------------------------------------------------------ music: the XMIDI driver */
enum { PFA_SEQ_STOPPED = 0, PFA_SEQ_PLAYING = 1, PFA_SEQ_DONE = 2 };
#define PFA_NSEQS 8                                         /* sequence handles 0..7 (AIL: 8) */

int  pfa_seq_register(struct pfa *a, const void *xmidi, size_t size, int seq_num);  /* [151] handle, -1 */
void pfa_seq_release(struct pfa *a, int h);                 /* [152] deferred to the end while playing */
unsigned pfa_timbre_request(struct pfa *a, int h);          /* [155] bank << 8 | patch still missing, 0xffff none */
void pfa_timbre_install(struct pfa *a, int bank, int patch, const void *timbre);    /* [156] copied; its first word is its size */
int  pfa_timbre_status(struct pfa *a, int bank, int patch); /* [159] 0 = not resident, else cache offset + 1 */
void pfa_timbre_protect(struct pfa *a, int bank, int patch, int on);    /* [157] / [158]; bank = patch = 0xff: all */
void pfa_seq_start(struct pfa *a, int h);                   /* [170] from the beginning */
void pfa_seq_stop(struct pfa *a, int h);                    /* [171] notes off, owned controls given back */
void pfa_seq_resume(struct pfa *a, int h);                  /* [173] after a stop, controls re-asserted */
int  pfa_seq_status(struct pfa *a, int h);                  /* [174] PFA_SEQ_*; a handle not registered: STOPPED */
int  pfa_seq_volume(struct pfa *a, int h);                  /* [175] percent */
int  pfa_seq_tempo(struct pfa *a, int h);                   /* [176] percent */
void pfa_seq_set_volume(struct pfa *a, int h, int percent, int ms);     /* [177] ms = 0: at once, else a ramp */
void pfa_seq_set_tempo(struct pfa *a, int h, int percent, int ms);      /* [178] */
int  pfa_seq_beat(struct pfa *a, int h);                    /* [179] */
int  pfa_seq_bar(struct pfa *a, int h);                     /* [180] */
void pfa_seq_branch(struct pfa *a, int h, int marker);      /* [181] jump to an RBRN branch point */
int  pfa_seq_control(struct pfa *a, int h, int chan, int control);          /* [182] chan 1..16 */
void pfa_seq_set_control(struct pfa *a, int h, int chan, int control, int value);   /* [183] */
int  pfa_seq_chan_notes(struct pfa *a, int h, int chan);    /* [185] */
void pfa_seq_map_channel(struct pfa *a, int h, int seq_chan, int phys_chan);    /* [192] 1-based */
int  pfa_seq_true_channel(struct pfa *a, int h, int seq_chan);              /* 1-based */
int  pfa_lock_channel(struct pfa *a);                       /* [191] 1-based, 0 = none free */
void pfa_release_channel(struct pfa *a, int chan);          /* 1-based */
void pfa_send_cv(struct pfa *a, int status, int d1, int d2);                /* [186] a MIDI channel voice message */
/* the XMIDI callback controller (119): fn(user, handle, value) from inside pfa_render / pfa_service */
void pfa_set_callback(struct pfa *a, void (*fn)(void *user, int h, int value), void *user);

/* ------------------------------------------------------------------ digital: the VOC player */
enum { PFA_DAC_STOPPED = 0, PFA_DAC_PAUSED = 1, PFA_DAC_PLAYING = 2, PFA_DAC_DONE = 3 };
int  pfa_voc_load(struct pfa *a, const void *voc, size_t size, int block);  /* [123] play_VOC_file: block -1 = the
                                                               first; 1 ready (STOPPED), 0 marker not found (DONE) */
void pfa_voc_start(struct pfa *a);                          /* [125] */
void pfa_voc_stop(struct pfa *a);                           /* [126] */
int  pfa_voc_status(const struct pfa *a);                   /* [124] PFA_DAC_* */
void pfa_voc_set_volume(struct pfa *a, int volume);         /* [129] 0..127, default 127 */
void pfa_voc_set_pan(struct pfa *a, int pan);               /* [131] 0..127, default 64 (AIL: 127 = left) */

/* ------------------------------------------------------------------ hooks for tests and tools */
struct pfa_trace {
    void *user;
    void (*opl_write)(void *user, unsigned reg, unsigned value);        /* every register write of the FM model */
    void (*midi)(void *user, uint32_t service, int status, int d1, int d2);  /* every message the sequencer sends */
    void (*seq_event)(void *user, uint32_t service, int h, const char *what, long value);   /* note-offs from the
                                                               queue, loops, branch, end of sequence */
};
void pfa_set_trace(struct pfa *a, const struct pfa_trace *trace);   /* 0: off */

/* ------------------------------------------------------------------ parsers (no context; for the engine, tests, tools) */
/* XMIDI: IFF "FORM XDIR" + "CAT XMID" of "FORM XMID" (or one "FORM XMID"); sequence num as AIL's find_seq counts. */
struct pfa_xmidi_seq {
    const uint8_t *timb; size_t timb_size;                  /* TIMB chunk data (count, then patch/bank pairs) or 0 */
    const uint8_t *rbrn; size_t rbrn_size;                  /* RBRN chunk data or 0 */
    const uint8_t *evnt; size_t evnt_size;                  /* EVNT chunk data */
};
int pfa_xmidi_count(const void *data, size_t size);         /* sequences in the file, -1 not XMIDI */
int pfa_xmidi_find(const void *data, size_t size, int num, struct pfa_xmidi_seq *out);   /* 1 found */

/* What a sequence holds, by a static walk of its EVNT chunk up to the end-of-track event (FOR/NEXT not followed). */
enum { PFA_EV_DELAY, PFA_EV_NOTE, PFA_EV_PRESSURE, PFA_EV_CONTROL, PFA_EV_PROGRAM, PFA_EV_CHANPRESS, PFA_EV_PITCH,
       PFA_EV_SYSEX, PFA_EV_META, PFA_EV_KINDS };
struct pfa_xmidi_stats {
    long events[PFA_EV_KINDS];
    long control[128];                                      /* controller numbers */
    long meta[128];                                         /* meta event types (0x7f: types >= 0x7f) */
    long timbres;                                           /* TIMB entries */
    long intervals;                                         /* sum of the delays up to the end event */
    long max_duration;                                      /* longest note, intervals */
    long notes_past_end;                                    /* notes still sounding at the end event (AIL leaves them on) */
    long notes_chan[16];                                    /* notes per MIDI channel (index 0 = channel 1) */
    int ended;                                              /* 1: end-of-track reached inside the chunk */
    long unsupported;                                       /* events this engine does not model (see pfa_xmidi_unsupported) */
};
int pfa_xmidi_scan(const struct pfa_xmidi_seq *seq, struct pfa_xmidi_stats *st);    /* 1 ok, 0 malformed */
/* 1 if the controller's effect on an AIL FM driver is not modelled here: only the indirect controller prefix (115),
   whose value comes from a controller table the caller registers with the sequence (the game registers none, so
   AIL would read through a null pointer).  Everything else the AIL FM drivers ignore (sysex, pressure, the MT-32
   controllers, reverb / chorus / portamento, channels 1 and 11..16) is ignored here the same way. */
int pfa_xmidi_unsupported_control(int control);

/* Global timbre library (SAMPLE.AD / .OPL): 6-byte entries patch, bank, u32 offset; ended by bank 0xff.  Each timbre
   starts with its u16 size: 14 = 2-operator (.AD / .BNK style), 25 = 4-operator OPL3. */
int pfa_gtl_count(const void *lib, size_t size);            /* entries, -1 malformed */
const uint8_t *pfa_gtl_find(const void *lib, size_t size, int bank, int patch);     /* 0 if absent */
int pfa_gtl_entry(const void *lib, size_t size, int index, int *bank, int *patch, const uint8_t **timbre);

/* Creative Voice File: what a file holds (block types 0..9, rates, packing), walking the chain once. */
struct pfa_voc_stats {
    long blocks[10];                                        /* block types 0..9 */
    long unknown_blocks;                                    /* types above 9 */
    long pcm_bytes;                                         /* sample bytes of blocks 1, 2 (and 9) */
    long silence_samples;
    long rates[4]; long rate_count;                         /* distinct sample rates in Hz (first four) */
    long packed;                                            /* blocks with packing != 0 (ADPCM) or stereo */
    long tail_bytes;                                        /* bytes after the terminator */
    int terminated;                                         /* 1: a terminator block inside the data */
};
int pfa_voc_scan(const void *voc, size_t size, struct pfa_voc_stats *st);   /* 1 ok, 0 not a VOC file */

#ifdef __cplusplus
}
#endif
#endif
