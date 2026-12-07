/* @host */
/* pfa_int.h - the context of the audio engine and the calls between its parts (lane 5.D).
   Sources the models follow: the AIL 2.14 release of John Miles (public domain since 26 May 2000; the copy read
   was the mirror github.com/Tronix286/AIL2): XMIDI.ASM (the XMIDI driver shell: sequencer, controllers, ramps),
   YAMAHA.INC (the YM3812 / YMF262 synthesizer model) and DMASOUND.ASM (the digital driver).  The code here is
   written from the behaviour those files describe, not translated from them; the game's own AIL/32 drivers
   (A32ADLIB.DLL ... A32SP2FM.DLL) carry the same tables (frequency, octave, velocity, operator maps, controller
   defaults) and the digital drivers the same VOC block dispatch, checked byte for byte on a local copy of the game.
   Names of the fields follow the AIL source where one exists, so that a reader can put them side by side. */
#ifndef PFA_INT_H
#define PFA_INT_H
#include "pfa.h"
#include "pfa_opl.h"

#define PFA_NCHANS 16
#define PFA_MAX_NOTES 32
#define PFA_FOR_NEST 4
#define PFA_NUM_CONTROLS 9          /* logged controllers: volume, modulation, pan, expression, sustain, bank select,
                                       channel lock, channel protect, voice protect */
#define PFA_MAX_TIMBS 192
#define PFA_CACHE_SIZE 3584         /* AIL DEF_TC_SIZE: what the game asks of the driver and gives it */
#define PFA_MAX_SLOTS 20            /* OPL2 16, OPL3 20 */
#define PFA_MAX_VOICES 18           /* OPL2 9, OPL3 18 */

/* XMIDI controller numbers AIL interprets (AIL.INC) */
enum { CC_MODULATION = 1, CC_PART_VOLUME = 7, CC_PANPOT = 10, CC_EXPRESSION = 11, CC_SUSTAIN = 64,
       CC_CHAN_LOCK = 110, CC_CHAN_PROTECT = 111, CC_VOICE_PROTECT = 112, CC_TIMBRE_PROTECT = 113,
       CC_PATCH_BANK_SEL = 114, CC_INDIRECT = 115, CC_FOR_LOOP = 116, CC_NEXT_LOOP = 117, CC_CLEAR_BEAT_BAR = 118,
       CC_CALLBACK = 119, CC_SEQ_INDEX = 120, CC_RESET_ALL = 121, CC_ALL_NOTES_OFF = 123 };

struct pfa_seq_state {              /* XMIDI.ASM state_table */
    int registered;
    struct pfa_xmidi_seq x;
    size_t ptr;                     /* EVNT_ptr: offset into x.evnt */
    int cur_callback;
    int seq_started, status, post_release;
    int interval_cnt, note_count;
    int vol_percent, vol_target; uint32_t vol_accum, vol_period;
    int tempo_error, tempo_percent, tempo_target; uint32_t tempo_accum, tempo_period;
    int beat_count, measure_count, time_numerator;
    int32_t time_fraction, beat_fraction, time_per_beat;
    size_t for_ptr[PFA_FOR_NEST]; int for_cnt[PFA_FOR_NEST];
    uint8_t chan_map[PFA_NCHANS], chan_program[PFA_NCHANS], chan_pitch_l[PFA_NCHANS], chan_pitch_h[PFA_NCHANS];
    uint8_t chan_indirect[PFA_NCHANS];
    uint8_t controls[PFA_NUM_CONTROLS][PFA_NCHANS];         /* 0xff: never set */
    uint8_t note_chan[PFA_MAX_NOTES], note_num[PFA_MAX_NOTES];
    int32_t note_time[PFA_MAX_NOTES];
};

struct pfa_fm {                     /* YAMAHA.INC */
    int opl3, nvoices, nslots;
    uint32_t note_event;
    uint32_t timb_hist[PFA_MAX_TIMBS];
    uint16_t timb_offsets[PFA_MAX_TIMBS];
    uint8_t timb_bank[PFA_MAX_TIMBS], timb_num[PFA_MAX_TIMBS], timb_attribs[PFA_MAX_TIMBS];
    uint8_t cache[PFA_CACHE_SIZE];
    unsigned cache_size, cache_end;
    int rover_2op, rover_4op;
    uint8_t conn_shadow;
    /* slots (virtual voices) */
    int S_timbre[PFA_MAX_SLOTS];    /* offset of the slot's timbre in the cache, -1 none */
    int S_duration[PFA_MAX_SLOTS];
    uint8_t S_status[PFA_MAX_SLOTS], S_type[PFA_MAX_SLOTS], S_voice[PFA_MAX_SLOTS], S_channel[PFA_MAX_SLOTS];
    uint8_t S_note[PFA_MAX_SLOTS], S_keynum[PFA_MAX_SLOTS], S_transpose[PFA_MAX_SLOTS], S_velocity[PFA_MAX_SLOTS];
    uint8_t S_sustain[PFA_MAX_SLOTS], S_update[PFA_MAX_SLOTS], S_KBF_shadow[PFA_MAX_SLOTS], S_BLOCK[PFA_MAX_SLOTS];
    uint8_t S_FBC[PFA_MAX_SLOTS], S_scale_01[PFA_MAX_SLOTS], S_scale_23[PFA_MAX_SLOTS];
    uint8_t S_KSLTL[4][PFA_MAX_SLOTS], S_AVEKM[4][PFA_MAX_SLOTS], S_AD[4][PFA_MAX_SLOTS], S_SR[4][PFA_MAX_SLOTS];
    uint16_t S_ws_val[2][PFA_MAX_SLOTS], S_m_val[4][PFA_MAX_SLOTS], S_v_val[4][PFA_MAX_SLOTS];
    uint16_t S_fb_val[PFA_MAX_SLOTS], S_p_val[PFA_MAX_SLOTS];
    uint16_t S_V_priority[PFA_MAX_SLOTS];
    /* MIDI channels */
    uint8_t MIDI_vol[PFA_NCHANS], MIDI_pan[PFA_NCHANS], MIDI_pitch_l[PFA_NCHANS], MIDI_pitch_h[PFA_NCHANS];
    uint8_t MIDI_express[PFA_NCHANS], MIDI_mod[PFA_NCHANS], MIDI_sus[PFA_NCHANS], MIDI_vprot[PFA_NCHANS];
    uint8_t MIDI_timbre[PFA_NCHANS], MIDI_bank[PFA_NCHANS], MIDI_program[PFA_NCHANS], MIDI_voices[PFA_NCHANS];
    uint8_t RBS_timbres[128];
    uint8_t V_channel[PFA_MAX_VOICES];
};

struct pfa_dac {                    /* DMASOUND.ASM, VOC mode */
    const uint8_t *file; size_t size;
    size_t block;                   /* block_ptr: offset of the current block */
    int status;
    int loop_cnt; size_t loop_ptr;
    int xblk_status, xblk_tc, xblk_pack;
    int volume, pan;
    /* the output of the block being played */
    const uint8_t *pcm; size_t pcm_len, pcm_pos;            /* pcm 0 and pcm_len > 0: silence */
    uint32_t rate_num, rate_den;    /* samples per second = rate_num / rate_den */
    uint64_t phase;                 /* position between s0 and s1, 32-bit fraction (above: step on) */
    int32_t s0, s1;                 /* the two samples interpolated between */
    int v1;                         /* s1 is a sample of the chain (else the chain ended after s0) */
};

struct pfa {
    struct pfa_config cfg;
    struct pfa_trace trace; int traced;
    uint32_t services;
    /* XMIDI driver shell */
    struct pfa_seq_state seq[PFA_NSEQS];
    int sequence_count, current_handle, service_active;
    void (*callback)(void *, int, int); void *callback_user;
    uint8_t global_controls[PFA_NUM_CONTROLS][PFA_NCHANS];
    uint8_t global_program[PFA_NCHANS], global_pitch_l[PFA_NCHANS], global_pitch_h[PFA_NCHANS];
    uint8_t active_notes[PFA_NCHANS], lock_status[PFA_NCHANS];
    /* synthesizer */
    struct pfa_fm fm;
    struct pfa_opl *chip;
    /* digital */
    struct pfa_dac dac;
    /* timing: the 120 Hz service and the native chip rate in units of the output rate (all integers) */
    uint32_t svc_acc;               /* per output frame += 120; a service when it reaches the output rate */
    uint32_t chip_clock, chip_div;
    uint64_t fm_pos;                /* chip resampling phase: one chip sample = chip_div * rate units */
    int32_t fm_l0, fm_r0, fm_l1, fm_r1;
};

/* pfa_seq.c */
void pfa_seq_init(struct pfa *a);
void pfa_seq_serve(struct pfa *a);
/* pfa_fm.c: the synthesizer model behind send_MIDI_message */
void pfa_fm_init(struct pfa *a);    /* reset_synth + init_synth */
void pfa_fm_midi(struct pfa *a, int status, int d1, int d2);
int pfa_fm_index_timbre(const struct pfa *a, int bank, int num);
/* pfa_voc.c */
void pfa_dac_init(struct pfa *a);
void pfa_dac_frame(struct pfa *a, int32_t *l, int32_t *r);  /* the next output frame of the digital channel */
/* pfa.c */
void pfa_midi_out(struct pfa *a, int status, int d1, int d2);   /* the driver shell's send_MIDI_message */
void pfa_event(struct pfa *a, int h, const char *what, long value);

#endif
