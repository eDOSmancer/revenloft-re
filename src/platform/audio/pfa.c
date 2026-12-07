/* @host */
/* pfa.c - the audio engine's context and render loop (lane 5.D; the parts: pfa_seq.c the XMIDI driver shell,
   pfa_fm.c the FM synthesizer model, pfa_opl.cpp the ymfm chip, pfa_voc.c the digital channel, pfa_parse.c the
   formats).  Timing, all in integers and so the same on every compiler and word size:
   - the driver service runs 120 times per second of output: per output frame svc_acc += 120, a service when it
     reaches the output rate (at 44100 Hz alternately after 367 and 368 frames);
   - the chip runs at its own rate (clock / 72, 49716 Hz) and is resampled by linear interpolation: one chip sample
     is chip_div * rate units, one output frame chip_clock units;
   - the digital channel resamples its source the same way (pfa_voc.c);
   - mixing: FM + digital, saturated to 16 bits.  No filter and no gain staging: the relative level of the FM chip
     and the DAC was the sound card's mixer, which a backend may set. */
#include <stdlib.h>
#include <string.h>
#include "pfa_int.h"

struct pfa *pfa_create(const struct pfa_config *cfg)
{
    struct pfa *a;
    if (!cfg || cfg->rate < 4000 || cfg->rate > 192000) return 0;
    if (cfg->music != PFA_MUSIC_NONE && cfg->music != PFA_MUSIC_OPL2 && cfg->music != PFA_MUSIC_OPL3) return 0;
    a = calloc(1, sizeof *a);
    if (!a) return 0;
    a->cfg = *cfg;
    if (cfg->music != PFA_MUSIC_NONE) {
        a->chip = pfa_opl_create(cfg->music == PFA_MUSIC_OPL3);
        if (!a->chip) { free(a); return 0; }
        a->chip_clock = pfa_opl_clock(cfg->music == PFA_MUSIC_OPL3);
        a->chip_div = pfa_opl_divider(cfg->music == PFA_MUSIC_OPL3);
    }
    if (cfg->trace) pfa_set_trace(a, cfg->trace);
    pfa_seq_init(a);                                        /* init_driver: reset_synth, init_synth, the defaults */
    pfa_dac_init(a);
    if (a->chip) {                                          /* the first two chip samples to interpolate between */
        pfa_opl_sample(a->chip, &a->fm_l0, &a->fm_r0);
        pfa_opl_sample(a->chip, &a->fm_l1, &a->fm_r1);
    }
    return a;
}

void pfa_destroy(struct pfa *a)
{
    if (!a) return;
    pfa_opl_destroy(a->chip);
    free(a);
}

void pfa_set_trace(struct pfa *a, const struct pfa_trace *t)
{
    if (t) { a->trace = *t; a->traced = 1; }
    else { memset(&a->trace, 0, sizeof a->trace); a->traced = 0; }
}

void pfa_midi_out(struct pfa *a, int status, int d1, int d2)
{
    if (a->traced && a->trace.midi) a->trace.midi(a->trace.user, a->services, status & 0xff, d1 & 0xff, d2 & 0xff);
    if (a->cfg.music != PFA_MUSIC_NONE) pfa_fm_midi(a, status, d1, d2);
}

void pfa_event(struct pfa *a, int h, const char *what, long value)
{
    if (a->traced && a->trace.seq_event) a->trace.seq_event(a->trace.user, a->services, h, what, value);
}

void pfa_send_cv(struct pfa *a, int status, int d1, int d2) { pfa_midi_out(a, status, d1, d2); }

void pfa_service(struct pfa *a)
{
    a->services++;
    pfa_seq_serve(a);
}

uint32_t pfa_service_count(const struct pfa *a) { return a->services; }

static int16_t sat16(int32_t v) { return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }

void pfa_render(struct pfa *a, int16_t *out, size_t frames)
{
    size_t k;
    uint64_t chip_sample = (uint64_t)a->chip_div * a->cfg.rate;
    for (k = 0; k < frames; k++) {
        int32_t l = 0, r = 0, dl, dr;
        a->svc_acc += 120;
        if (a->svc_acc >= a->cfg.rate) { a->svc_acc -= a->cfg.rate; pfa_service(a); }
        if (a->chip) {
            int64_t f;
            while (a->fm_pos >= chip_sample) {
                a->fm_pos -= chip_sample;
                a->fm_l0 = a->fm_l1; a->fm_r0 = a->fm_r1;
                pfa_opl_sample(a->chip, &a->fm_l1, &a->fm_r1);
            }
            f = (int64_t)a->fm_pos;
            l = a->fm_l0 + (int32_t)((int64_t)(a->fm_l1 - a->fm_l0) * f / (int64_t)chip_sample);
            r = a->fm_r0 + (int32_t)((int64_t)(a->fm_r1 - a->fm_r0) * f / (int64_t)chip_sample);
            a->fm_pos += a->chip_clock;
        }
        pfa_dac_frame(a, &dl, &dr);
        out[2 * k] = sat16(l + dl);
        out[2 * k + 1] = sat16(r + dr);
    }
}
