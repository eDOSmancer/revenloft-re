/* @host */
/* pfa_seq.c - the XMIDI driver shell (lane 5.D): what AIL 2's XMIDI.ASM does for every music driver.  Written from
   the behaviour of XMIDI.ASM (AIL 2.14, public domain since 2000; see pfa_int.h), procedure by procedure; the
   comments name the AIL procedure each part models.  Facts the model keeps, because the game's music depends on
   them:
   - time base: one service per 1/120 s; the tempo percentage is a DDA (tempo_error += tempo, one interval per 100);
   - a delay byte d (< 0x80) holds the sequence for max(d, 1) intervals; consecutive delay bytes add up;
   - a note-on carries its duration (variable-length number); the note queue (32 entries) turns it off d intervals
     later, at the start of that interval, before its events; a full queue overwrites entry 0 without a note-off;
   - end of track: the sequence's owned controls are given back and its status becomes DONE, but notes still in the
     queue are NOT turned off and the queue is not served any more (they sound until stolen or a stop elsewhere);
   - FOR (116) / NEXT (117) loops: 4 levels, count 0 = for ever, NEXT with a value < 64 is ignored ("break"),
     a branch (RBRN) cancels all loops;
   - volume and tempo ramps: a step every (10 * ms / delta) units of 100 us, 83 units per service;
   - the logged controllers (volume, modulation, pan, expression, sustain, bank select, channel lock / protect,
     voice protect) are re-sent on resume, sustain / locks / voice protection released on stop or end. */
#include <string.h>
#include "pfa_int.h"

static const uint8_t logged_ctrls[PFA_NUM_CONTROLS] = { CC_PART_VOLUME, CC_MODULATION, CC_PANPOT, CC_EXPRESSION,
    CC_SUSTAIN, CC_PATCH_BANK_SEL, CC_CHAN_LOCK, CC_CHAN_PROTECT, CC_VOICE_PROTECT };
static const uint8_t ctrl_default[PFA_NUM_CONTROLS] = { 127, 0, 64, 127, 0, 0, 0, 0, 0 };
static const int prg_default[9] = { 68, 48, 95, 78, 41, 3, 110, 122, -1 };     /* (Roland defaults) channels 2..10 */
enum { IDX_PV, IDX_MODUL, IDX_PAN, IDX_EXP, IDX_SUS, IDX_PBS, IDX_C_LOCK, IDX_C_PROT, IDX_V_PROT };
enum { MIN_TRUE_CHAN = 2, MAX_TRUE_CHAN = 9, MAX_REC_CHAN = 10 };  /* YAMAHA.INC: channels 2..9 lockable, 2..10 play */
#define QUANT_TIME 8333                                     /* us per interval */
#define QUANT_TIME_16 133333u                               /* 16,000,000 / 120 */

static int ctrl_index(int c)
{
    int k;
    for (k = 0; k < PFA_NUM_CONTROLS; k++) if (logged_ctrls[k] == c) return k;
    return -1;
}
static int sb(uint8_t v) { return (int)(signed char)v; }   /* AIL compares the logged bytes signed: 0xff = -1 */
static int valid(const struct pfa *a, int h) { return h >= 0 && h < PFA_NSEQS && a->seq[h].registered; }

/* ------------------------------------------------------------------ init_driver (the shell's part) */
void pfa_seq_init(struct pfa *a)
{
    int k, ch;
    a->service_active = 0; a->sequence_count = 0; a->current_handle = 0;
    memset(a->global_controls, 0xff, sizeof a->global_controls);
    memset(a->global_program, 0xff, sizeof a->global_program);
    memset(a->global_pitch_l, 0xff, sizeof a->global_pitch_l);
    memset(a->global_pitch_h, 0xff, sizeof a->global_pitch_h);
    memset(a->seq, 0, sizeof a->seq);
    memset(a->lock_status, 0, sizeof a->lock_status);
    memset(a->active_notes, 0, sizeof a->active_notes);
    pfa_fm_init(a);                                         /* reset_synth, init_synth */
    a->callback = 0; a->callback_user = 0;                  /* cancel_callback */
    for (k = 0; k < PFA_NUM_CONTROLS; k++)                  /* controllers to their defaults, channels 2..10 */
        for (ch = MIN_TRUE_CHAN - 1; ch <= MAX_REC_CHAN - 1; ch++) {
            a->global_controls[k][ch] = ctrl_default[k];
            pfa_midi_out(a, 0xb0 | ch, logged_ctrls[k], ctrl_default[k]);
        }
    for (ch = MIN_TRUE_CHAN - 1; ch <= MAX_REC_CHAN - 1; ch++) {     /* pitch wheels centred, default programs */
        a->global_pitch_l[ch] = 0x00; a->global_pitch_h[ch] = 0x40;
        pfa_midi_out(a, 0xe0 | ch, 0x00, 0x40);
        if (prg_default[ch - 1] >= 0) {
            a->global_program[ch] = (uint8_t)prg_default[ch - 1];
            pfa_midi_out(a, 0xc0 | ch, prg_default[ch - 1], 0);
        }
    }
}

/* ------------------------------------------------------------------ rewind_seq */
static void rewind_seq(struct pfa_seq_state *s)
{
    int k;
    for (k = 0; k < PFA_FOR_NEST; k++) s->for_cnt[k] = -1;
    for (k = 0; k < PFA_NCHANS; k++) {
        s->chan_map[k] = (uint8_t)k;
        s->chan_program[k] = s->chan_pitch_l[k] = s->chan_pitch_h[k] = s->chan_indirect[k] = 0xff;
    }
    memset(s->controls, 0xff, sizeof s->controls);
    memset(s->note_chan, 0xff, sizeof s->note_chan);
    s->cur_callback = -1;
    s->interval_cnt = 0; s->note_count = 0;
    s->vol_percent = s->vol_target = 100;                   /* DEF_SYNTH_VOL */
    s->tempo_percent = s->tempo_target = 100; s->tempo_error = 0;
    s->beat_count = 0; s->measure_count = -1;
    s->beat_fraction = 0; s->time_fraction = 0;
    s->time_numerator = 4;
    s->time_per_beat = 0x7a1200;                            /* 500000 us per beat * 16 (120 beats per minute) */
}

/* ------------------------------------------------------------------ note queue */
static void note_off_entry(struct pfa *a, struct pfa_seq_state *s, int k)
{
    int map = s->chan_map[s->note_chan[k]];
    s->note_chan[k] = 0xff;
    a->active_notes[map]--;
    pfa_midi_out(a, 0x80 | map, s->note_num[k], 0);
}

static void flush_channel_notes(struct pfa *a, int chan)   /* every sequence's notes of a logical channel */
{
    int h, k;
    for (h = 0; h < PFA_NSEQS; h++) {
        struct pfa_seq_state *s = &a->seq[h];
        if (!s->registered || s->note_count == 0) continue;
        for (k = 0; k < PFA_MAX_NOTES; k++)
            if (s->note_chan[k] == chan) { note_off_entry(a, s, k); s->note_count--; }
    }
}

static void flush_note_queue(struct pfa *a, struct pfa_seq_state *s)
{
    int k;
    for (k = 0; k < PFA_MAX_NOTES; k++) if (s->note_chan[k] != 0xff) note_off_entry(a, s, k);
    s->note_count = 0;
}

/* ------------------------------------------------------------------ channel locking */
static int lock_channel(struct pfa *a)                      /* 1-based channel, 0 = none */
{
    int mask = 0xc0, best, cl, ch;                          /* skip locked and lock-protected channels first */
    for (;;) {
        best = -1; cl = 0xff;
        for (ch = MAX_TRUE_CHAN - 1; ch >= MIN_TRUE_CHAN - 1; ch--) {   /* highest channel with the fewest notes */
            if (a->lock_status[ch] & mask) continue;
            if (a->active_notes[ch] >= cl) continue;
            cl = a->active_notes[ch]; best = ch;
        }
        if (best >= 0) break;
        if (mask == 0x80) return 0;
        mask = 0x80;                                        /* then ignore lock protection */
    }
    pfa_midi_out(a, 0xb0 | best, CC_SUSTAIN, 0);
    flush_channel_notes(a, best);
    a->active_notes[best] = 0;
    a->lock_status[best] |= 0x80;
    return best + 1;
}

static void release_channel(struct pfa *a, int chan1)
{
    int ch = chan1 - 1, k;
    if (ch < 0 || ch >= PFA_NCHANS || !(a->lock_status[ch] & 0x80)) return;
    a->lock_status[ch] &= 0x7f;
    a->active_notes[ch] = 0;
    pfa_midi_out(a, 0xb0 | ch, CC_SUSTAIN, 0);
    pfa_midi_out(a, 0xb0 | ch, CC_ALL_NOTES_OFF, 0);
    for (k = 0; k < PFA_NUM_CONTROLS; k++)                  /* the channel's controllers as the other sequences left them */
        if (a->global_controls[k][ch] != 0xff) pfa_midi_out(a, 0xb0 | ch, logged_ctrls[k], a->global_controls[k][ch]);
    if (a->global_program[ch] != 0xff) pfa_midi_out(a, 0xc0 | ch, a->global_program[ch], 0);
    if (a->global_pitch_l[ch] != 0xff && a->global_pitch_h[ch] != 0xff)
        pfa_midi_out(a, 0xe0 | ch, a->global_pitch_l[ch], a->global_pitch_h[ch]);
}

/* ------------------------------------------------------------------ reset_sequence / restore_sequence */
static void reset_sequence(struct pfa *a, struct pfa_seq_state *s)
{
    int ch;
    for (ch = 0; ch < PFA_NCHANS; ch++) {
        if (sb(s->controls[IDX_SUS][ch]) >= 64) {
            a->global_controls[IDX_SUS][ch] = 0;
            pfa_midi_out(a, 0xb0 | ch, CC_SUSTAIN, 0);
        }
        if (sb(s->controls[IDX_C_LOCK][ch]) >= 64) {
            flush_channel_notes(a, ch);
            release_channel(a, s->chan_map[ch] + 1);
            s->chan_map[ch] = (uint8_t)ch;
        }
        if (sb(s->controls[IDX_C_PROT][ch]) >= 64) a->lock_status[ch] &= 0xbf;
        if (sb(s->controls[IDX_V_PROT][ch]) >= 64) pfa_midi_out(a, 0xb0 | ch, CC_VOICE_PROTECT, 0);
    }
}

static void xmidi_control(struct pfa *a, int h, int chan, int con, int val);

static void restore_sequence(struct pfa *a, int h)
{
    struct pfa_seq_state *s = &a->seq[h]; int ch, k, r;
    for (ch = 0; ch < PFA_NCHANS; ch++)                     /* re-lock the channels its CHAN_LOCK controllers held */
        if (s->controls[IDX_C_LOCK][ch] != 0xff && sb(s->controls[IDX_C_LOCK][ch]) >= 64) {
            r = lock_channel(a) - 1;
            s->chan_map[ch] = (uint8_t)(r == -1 ? ch : r);
        }
    for (k = 0; k < PFA_NUM_CONTROLS; k++) {
        if (logged_ctrls[k] == CC_CHAN_LOCK) continue;
        for (ch = 0; ch < PFA_NCHANS; ch++)
            if (s->controls[k][ch] != 0xff) xmidi_control(a, h, ch, logged_ctrls[k], s->controls[k][ch]);
    }
    for (ch = 0; ch < PFA_NCHANS; ch++) {
        if (s->chan_pitch_l[ch] != 0xff && s->chan_pitch_h[ch] != 0xff)
            pfa_midi_out(a, 0xe0 | s->chan_map[ch], s->chan_pitch_l[ch], s->chan_pitch_h[ch]);
        if (s->chan_program[ch] != 0xff) pfa_midi_out(a, 0xc0 | s->chan_map[ch], s->chan_program[ch], 0);
    }
}

/* ------------------------------------------------------------------ XMIDI_volume / XMIDI_control */
static void xmidi_volume(struct pfa *a, struct pfa_seq_state *s)
{
    int ch; long v;
    for (ch = 0; ch < PFA_NCHANS; ch++) {
        if (s->controls[IDX_PV][ch] == 0xff) continue;
        v = (long)s->controls[IDX_PV][ch] * s->vol_percent / 100;
        if (v >= 127) v = 127;
        a->global_controls[IDX_PV][ch] = (uint8_t)v;
        if (a->lock_status[ch] & 0x80) continue;
        pfa_midi_out(a, 0xb0 | s->chan_map[ch], CC_PART_VOLUME, (int)v);
    }
}

static void xmidi_control(struct pfa *a, int h, int chan, int con, int val)
{
    struct pfa_seq_state *s = &a->seq[h]; int k;
    chan &= 0x0f; con &= 0xff; val &= 0xff;
    if (s->chan_indirect[chan] != 0xff) {                   /* INDIRECT_C_PFX pending: AIL reads the value from the
                                                               caller's controller table; the game passes none, so the
                                                               value stays (unsupported; counted by pfa_xmidi_scan) */
        s->chan_indirect[chan] = 0xff;
    }
    k = ctrl_index(con);
    if (k >= 0) { a->global_controls[k][chan] = (uint8_t)val; s->controls[k][chan] = (uint8_t)val; }
    switch (con) {
    case CC_PART_VOLUME:
        if (s->vol_percent != 100) {
            long v = (long)val * s->vol_percent / 100;
            val = v >= 127 ? 127 : (int)v;
            a->global_controls[IDX_PV][chan] = (uint8_t)val;
        }
        break;
    case CC_INDIRECT: s->chan_indirect[chan] = (uint8_t)val; return;
    case CC_CLEAR_BEAT_BAR:
        s->beat_count = 0; s->measure_count = 0;
        s->beat_fraction = (int32_t)(0u - (uint32_t)s->time_fraction);
        return;
    case CC_CALLBACK:
        s->cur_callback = val;
        if (a->callback) a->callback(a->callback_user, h, val);
        return;
    case CC_FOR_LOOP:
        for (k = 0; k < PFA_FOR_NEST; k++)
            if (s->for_cnt[k] == -1) { s->for_cnt[k] = val; s->for_ptr[k] = s->ptr; break; }
        return;
    case CC_NEXT_LOOP:
        if (val < 64) return;                               /* a BREAK: ignored */
        for (k = PFA_FOR_NEST - 1; k >= 0 && s->for_cnt[k] == -1; k--) ;
        if (k < 0) return;
        if (s->for_cnt[k] != 0 && --s->for_cnt[k] == 0) { s->for_cnt[k] = -1; return; }
        s->ptr = s->for_ptr[k];                             /* back to the FOR event (the caller steps over it) */
        pfa_event(a, h, "loop", (long)s->ptr);
        return;
    case CC_CHAN_PROTECT:
        a->lock_status[chan] |= 0x40;
        if (val < 64) a->lock_status[chan] &= 0xbf;
        return;
    case CC_CHAN_LOCK:
        if (val >= 64) {
            int r = lock_channel(a) - 1;
            s->chan_map[chan] = (uint8_t)(r == -1 ? chan : r);
        } else {
            flush_channel_notes(a, chan);
            release_channel(a, s->chan_map[chan] + 1);
            s->chan_map[chan] = (uint8_t)chan;
        }
        return;
    default: break;
    }
    if (a->lock_status[chan] & 0x80) return;                /* the logical channel is locked */
    pfa_midi_out(a, 0xb0 | s->chan_map[chan], con, val);
}

/* ------------------------------------------------------------------ the event interpreter */
static int read_vln(const struct pfa_seq_state *s, size_t *p, uint32_t *v)
{
    uint32_t x = 0; int k;
    for (k = 0; k < 5 && *p < s->x.evnt_size; k++) {
        uint8_t b = s->x.evnt[(*p)++];
        x = x << 7 | (b & 0x7f);
        if (!(b & 0x80)) { *v = x; return 1; }
    }
    return 0;
}

static void end_sequence(struct pfa *a, int h, const char *why)
{
    struct pfa_seq_state *s = &a->seq[h];
    reset_sequence(a, s);
    s->status = PFA_SEQ_DONE;
    pfa_event(a, h, why, (long)s->ptr);
    if (s->post_release) { s->registered = 0; a->sequence_count--; pfa_event(a, h, "release", 0); }
}

/* XMIDI_note_on: the event size, 0 if the event runs off the chunk */
static size_t note_on(struct pfa *a, struct pfa_seq_state *s)
{
    size_t p = s->ptr + 3; uint32_t dur; int chan, k;
    if (p > s->x.evnt_size || !read_vln(s, &p, &dur)) return 0;
    chan = s->x.evnt[s->ptr] & 0x0f;
    if (a->lock_status[chan] & 0x80) return p - s->ptr;
    for (k = 0; k < PFA_MAX_NOTES && s->note_chan[k] != 0xff; k++) ;
    if (k == PFA_MAX_NOTES) k = 0;                          /* queue full: entry 0 is overwritten */
    else s->note_count++;
    s->note_chan[k] = (uint8_t)chan;
    s->note_num[k] = s->x.evnt[s->ptr + 1];
    s->note_time[k] = (int32_t)(dur - 1);                   /* predecremented: the queue watches for < 0 */
    a->active_notes[s->chan_map[chan]]++;
    pfa_midi_out(a, 0x90 | s->chan_map[chan], s->x.evnt[s->ptr + 1], s->x.evnt[s->ptr + 2]);
    return p - s->ptr;
}

/* XMIDI_meta: the event size, 0 if malformed */
static size_t meta(struct pfa *a, int h)
{
    struct pfa_seq_state *s = &a->seq[h]; size_t p = s->ptr + 2; uint32_t len; const uint8_t *d; int type;
    if (p > s->x.evnt_size || !read_vln(s, &p, &len) || len > s->x.evnt_size - p) return 0;
    type = s->x.evnt[s->ptr + 1]; d = s->x.evnt + p;
    if (type == 0x2f) { s->ptr += p - s->ptr + len; end_sequence(a, h, "end"); return 0xffffffffu; }
    if (type == 0x58 && len >= 2) {                         /* time signature */
        int n = d[1] - 2; uint32_t f;
        s->time_numerator = d[0];
        if (n >= 0) { uint32_t times = (1u << (n & 31)) & 0xffff; f = (times ? times : 65536u) * QUANT_TIME_16; }
        else f = QUANT_TIME_16 >> -n;
        s->time_fraction = (int32_t)f;
        s->beat_fraction = (int32_t)(0u - f);
        s->beat_count = 0; s->measure_count++;
    } else if (type == 0x51 && len >= 3)                    /* tempo: us per quarter note, kept * 16 */
        s->time_per_beat = (int32_t)(((uint32_t)d[0] << 16 | (uint32_t)d[1] << 8 | d[2]) << 4);
    return p - s->ptr + len;
}

static size_t sysex(struct pfa_seq_state *s)                /* no FM driver sends system exclusive: skipped */
{
    size_t p = s->ptr + 1; uint32_t len;
    if (!read_vln(s, &p, &len) || len > s->x.evnt_size - p) return 0;
    return p - s->ptr + len;
}

/* AIL's 32-bit comparison of the beat counters: high words signed, then low words signed (jge) */
static int ail_ge(int32_t x, int32_t y)
{
    int16_t xh = (int16_t)((uint32_t)x >> 16), yh = (int16_t)((uint32_t)y >> 16);
    if (xh != yh) return xh > yh;
    return (int16_t)(x & 0xffff) >= (int16_t)(y & 0xffff);
}

/* the events of one interval: up to the next delay byte; 0 when the sequence stopped */
static int run_events(struct pfa *a, int h)
{
    struct pfa_seq_state *s = &a->seq[h];
    for (;;) {
        const uint8_t *e = s->x.evnt; size_t size = 0, n = s->x.evnt_size; int b, st, ch, d1, d2;
        if (s->ptr >= n) { end_sequence(a, h, "overrun"); return 0; }
        b = e[s->ptr];
        if (b < 0x80) { s->ptr++; s->interval_cnt = b; return 1; }
        st = b & 0xf0; ch = b & 0x0f;
        d1 = s->ptr + 1 < n ? e[s->ptr + 1] : 0;
        d2 = s->ptr + 2 < n ? e[s->ptr + 2] : 0;
        if (st == 0xf0) {
            size = ch == 0x0f ? meta(a, h) : sysex(s);
            if (size == 0xffffffffu) return 0;              /* end of track */
        } else if (st == 0xb0) {
            if (s->ptr + 3 <= n) { xmidi_control(a, h, ch, d1, d2); size = 3; }
        } else if (st >= 0xc0 && st <= 0xe0) {
            size = st == 0xe0 ? 3 : 2;
            if (st == 0xe0) { s->chan_pitch_l[ch] = a->global_pitch_l[ch] = (uint8_t)d1;
                              s->chan_pitch_h[ch] = a->global_pitch_h[ch] = (uint8_t)d2; }
            if (st == 0xc0) s->chan_program[ch] = a->global_program[ch] = (uint8_t)d1;
            if (s->ptr + size > n) size = 0;
            else if (!(a->lock_status[ch] & 0x80)) pfa_midi_out(a, st | s->chan_map[ch], d1, size == 3 ? d2 : 0);
        } else if (st == 0xa0) {
            size = s->ptr + 3 <= n ? 3 : 0;
            if (size && !(a->lock_status[ch] & 0x80)) pfa_midi_out(a, st | s->chan_map[ch], d1, d2);
        } else size = note_on(a, s);
        if (size == 0) { end_sequence(a, h, "overrun"); return 0; }
        s->ptr += size;
        if (s->status != PFA_SEQ_PLAYING) return 0;
    }
}

/* a ramp step (the tempo and volume gradients of serve_driver); 1 if the value changed */
static int ramp(int *percent, int target, uint32_t *accum, uint32_t period)
{
    int below = *percent < target; int cx = 0; int32_t acc = (int32_t)(*accum + QUANT_TIME / 100);
    for (;;) {                                              /* cx = whole periods in the accumulator */
        *accum = (uint32_t)acc;
        acc -= (int32_t)period;
        if (acc < 0) break;
        cx++;
    }
    if (cx == 0) return 0;
    if (below) *percent = *percent + cx > target ? target : *percent + cx;
    else *percent = *percent - cx < target ? target : *percent - cx;
    return 1;
}

/* ------------------------------------------------------------------ serve_driver: one 1/120 s service */
void pfa_seq_serve(struct pfa *a)
{
    int h, k;
    if (a->service_active) return;
    a->service_active = 1;
    for (h = 0; h < PFA_NSEQS; h++) {
        struct pfa_seq_state *s = &a->seq[h];
        if (!s->registered || s->status != PFA_SEQ_PLAYING) continue;
        a->current_handle = h;
        s->tempo_error += s->tempo_percent;
        while (s->tempo_error - 100 >= 0) {                 /* one interval per 100 of the tempo DDA */
            int32_t f;
            s->tempo_error -= 100;
            for (k = 0; k < PFA_MAX_NOTES && s->note_count; k++)    /* expired notes off */
                if (s->note_chan[k] != 0xff && --s->note_time[k] < 0) { note_off_entry(a, s, k); s->note_count--; }
            if (--s->interval_cnt <= 0 && !run_events(a, h)) goto next_seq;     /* ended: no gradients */
            f = (int32_t)((uint32_t)s->beat_fraction + (uint32_t)s->time_fraction);
            if (ail_ge(f, s->time_per_beat)) {
                f = (int32_t)((uint32_t)f - (uint32_t)s->time_per_beat);
                if ((unsigned)++s->beat_count >= (unsigned)s->time_numerator) { s->beat_count = 0; s->measure_count++; }
            }
            s->beat_fraction = f;
        }
        if (s->tempo_percent != s->tempo_target)
            ramp(&s->tempo_percent, s->tempo_target, &s->tempo_accum, s->tempo_period);
        if (s->vol_percent != s->vol_target && ramp(&s->vol_percent, s->vol_target, &s->vol_accum, s->vol_period))
            xmidi_volume(a, s);
    next_seq:;
    }
    a->service_active = 0;
}

/* ------------------------------------------------------------------ the API calls */
int pfa_seq_register(struct pfa *a, const void *xmidi, size_t size, int seq_num)
{
    int h; struct pfa_seq_state *s; struct pfa_xmidi_seq x;
    for (h = 0; h < PFA_NSEQS && a->seq[h].registered; h++) ;
    if (h == PFA_NSEQS) return -1;
    if (!xmidi || !pfa_xmidi_find(xmidi, size, seq_num, &x)) return -1;
    s = &a->seq[h];
    memset(s, 0, sizeof *s);
    s->x = x; s->registered = 1; s->post_release = 0; s->seq_started = 0; s->status = PFA_SEQ_STOPPED;
    a->sequence_count++;
    rewind_seq(s);
    return h;
}

void pfa_seq_release(struct pfa *a, int h)
{
    if (!valid(a, h)) return;
    if (a->seq[h].status == PFA_SEQ_PLAYING) { a->seq[h].post_release = 1; return; }
    a->seq[h].registered = 0; a->sequence_count--;
}

void pfa_seq_stop(struct pfa *a, int h)
{
    struct pfa_seq_state *s;
    if (!valid(a, h) || a->seq[h].status != PFA_SEQ_PLAYING) return;
    s = &a->seq[h];
    flush_note_queue(a, s);
    reset_sequence(a, s);
    s->status = PFA_SEQ_STOPPED;
}

void pfa_seq_start(struct pfa *a, int h)
{
    struct pfa_seq_state *s;
    if (!valid(a, h)) return;                               /* AIL writes through a stale state pointer here */
    s = &a->seq[h];
    if (s->status == PFA_SEQ_PLAYING) pfa_seq_stop(a, h);
    rewind_seq(s);
    s->ptr = 0;
    s->status = PFA_SEQ_PLAYING; s->seq_started = 1;
}

void pfa_seq_resume(struct pfa *a, int h)
{
    if (!valid(a, h) || a->seq[h].status != PFA_SEQ_STOPPED || !a->seq[h].seq_started) return;
    restore_sequence(a, h);
    a->seq[h].status = PFA_SEQ_PLAYING;
}

int pfa_seq_status(struct pfa *a, int h)
{
    if (h < 0 || h >= PFA_NSEQS) return -1;
    return a->seq[h].registered ? a->seq[h].status : PFA_SEQ_STOPPED;
}
int pfa_seq_volume(struct pfa *a, int h) { return valid(a, h) ? a->seq[h].vol_percent : -1; }
int pfa_seq_tempo(struct pfa *a, int h) { return valid(a, h) ? a->seq[h].tempo_percent : -1; }

static void set_ramp(int *percent, int *target, uint32_t *accum, uint32_t *period, int value, int ms)
{
    int delta;
    *target = value;
    if (ms == 0) { *percent = value; return; }
    delta = *target - *percent;
    if (delta == 0) return;
    if (delta < 0) delta = -delta;
    *period = (uint32_t)(10u * (uint32_t)ms) / (uint32_t)delta;     /* 100 us units per step */
    if (*period == 0) *period = 1;
    *accum = 0;
}

void pfa_seq_set_tempo(struct pfa *a, int h, int percent, int ms)
{
    struct pfa_seq_state *s;
    if (!valid(a, h)) return;
    s = &a->seq[h];
    set_ramp(&s->tempo_percent, &s->tempo_target, &s->tempo_accum, &s->tempo_period, percent, ms);
}

void pfa_seq_set_volume(struct pfa *a, int h, int percent, int ms)
{
    struct pfa_seq_state *s;
    if (!valid(a, h)) return;
    s = &a->seq[h];
    set_ramp(&s->vol_percent, &s->vol_target, &s->vol_accum, &s->vol_period, percent, ms);
    if (ms == 0) xmidi_volume(a, s);
}

static void advance_count(const struct pfa_seq_state *s, int *beat, int *bar)    /* QUANT_ADVANCE = 1 */
{
    int ax = s->beat_count, dx = s->measure_count;
    int32_t f = (int32_t)((uint32_t)s->beat_fraction + (uint32_t)s->time_fraction);
    if (ail_ge(f, s->time_per_beat) && (unsigned)++ax >= (unsigned)s->time_numerator) { ax = 0; dx++; }
    *beat = ax; *bar = dx < 0 ? 0 : dx;
}
int pfa_seq_beat(struct pfa *a, int h) { int b, m; if (!valid(a, h)) return -1; advance_count(&a->seq[h], &b, &m); return b; }
int pfa_seq_bar(struct pfa *a, int h) { int b, m; if (!valid(a, h)) return -1; advance_count(&a->seq[h], &b, &m); return m; }

void pfa_seq_branch(struct pfa *a, int h, int marker)
{
    struct pfa_seq_state *s; unsigned cnt, k;
    if (!valid(a, h)) return;
    s = &a->seq[h];
    if (!s->x.rbrn || s->x.rbrn_size < 2) return;
    cnt = s->x.rbrn[0] | (unsigned)s->x.rbrn[1] << 8;
    for (k = 0; k < cnt && 2 + 6 * (size_t)k + 6 <= s->x.rbrn_size; k++) {
        const uint8_t *e = s->x.rbrn + 2 + 6 * k;
        if (e[0] != (uint8_t)marker) continue;
        s->ptr = (size_t)(e[2] | (uint32_t)e[3] << 8 | (uint32_t)e[4] << 16 | (uint32_t)e[5] << 24);
        s->interval_cnt = 0;
        flush_note_queue(a, s);
        for (k = 0; k < PFA_FOR_NEST; k++) s->for_cnt[k] = -1;     /* BRANCH_EXIT */
        pfa_event(a, h, "branch", (long)s->ptr);
        return;
    }
}

int pfa_seq_control(struct pfa *a, int h, int chan, int control)
{
    int k;
    if (!valid(a, h)) return -1;
    if (control == CC_CALLBACK) return a->seq[h].cur_callback;
    k = ctrl_index(control);
    if (k < 0 || chan < 1 || chan > PFA_NCHANS) return -1;
    return sb(a->seq[h].controls[k][chan - 1]);
}

void pfa_seq_set_control(struct pfa *a, int h, int chan, int control, int value)
{
    if (!valid(a, h) || chan < 1 || chan > PFA_NCHANS) return;
    xmidi_control(a, h, chan - 1, control, value);
}

int pfa_seq_chan_notes(struct pfa *a, int h, int chan)
{
    int k, n = 0;
    if (!valid(a, h)) return -1;
    for (k = 0; k < PFA_MAX_NOTES; k++) if (a->seq[h].note_chan[k] == (uint8_t)(chan - 1)) n++;
    return n;
}

void pfa_seq_map_channel(struct pfa *a, int h, int seq_chan, int phys_chan)
{
    if (!valid(a, h) || seq_chan < 1 || seq_chan > PFA_NCHANS || phys_chan < 1 || phys_chan > PFA_NCHANS) return;
    a->seq[h].chan_map[seq_chan - 1] = (uint8_t)(phys_chan - 1);
}

int pfa_seq_true_channel(struct pfa *a, int h, int seq_chan)
{
    if (!valid(a, h) || seq_chan < 1 || seq_chan > PFA_NCHANS) return -1;
    return a->seq[h].chan_map[seq_chan - 1] + 1;
}

int pfa_lock_channel(struct pfa *a) { return lock_channel(a); }
void pfa_release_channel(struct pfa *a, int chan) { release_channel(a, chan); }
void pfa_set_callback(struct pfa *a, void (*fn)(void *, int, int), void *user) { a->callback = fn; a->callback_user = user; }

/* get_request (YAMAHA.INC): the first TIMB entry not in the timbre cache */
unsigned pfa_timbre_request(struct pfa *a, int h)
{
    const struct pfa_seq_state *s; unsigned cnt, k;
    if (!valid(a, h)) return 0xffff;
    s = &a->seq[h];
    if (!s->x.timb || s->x.timb_size < 2) return 0xffff;
    cnt = s->x.timb[0] | (unsigned)s->x.timb[1] << 8;
    for (k = 0; k < cnt && 2 + 2 * (size_t)k + 2 <= s->x.timb_size; k++) {
        int num = s->x.timb[2 + 2 * k], bank = s->x.timb[3 + 2 * k];
        if (pfa_fm_index_timbre(a, bank, num) < 0) return (unsigned)(bank << 8 | num);
    }
    return 0xffff;
}
