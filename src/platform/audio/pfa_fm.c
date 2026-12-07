/* @host */
/* pfa_fm.c - the Ad Lib-class synthesizer model of the AIL FM drivers (lane 5.D): YAMAHA.INC of AIL 2.14 (public
   domain since 2000) as the game's A32ADLIB / A32SBFM (YM3812) and A32SP2FM (YMF262) drivers use it, written from
   its behaviour (see pfa_int.h).  What it decides, and so what the game's music sounds like:
   - a note gets a free virtual voice slot (16 on OPL2, 20 on OPL3) and a hardware voice by a circular search
     (CIRC_ASSIGN); when none is free, voices are re-assigned by priority (32767 per .BNK timbre, 0xffff with voice
     protection, minus the voices the channel already has): the lowest voiced slot loses its voice to the highest
     unvoiced one when that one is higher;
   - only MIDI channels 2..10 play (MIN_TRUE_CHAN, MAX_REC_CHAN); channel 10 is the rhythm channel: its timbre is
     bank 127, patch = key, and the key played is the timbre's transpose byte;
   - levels: volume x expression / 127 and velocity (through vel_graph, 16 steps) scale the carrier, and the
     modulator too when the timbre is additive (connection bit set);
   - pitch: the wheel spans +-12 semitones, 1/16-semitone steps through a 192-entry frequency table;
   - modulation >= 64 sets the vibrato bit; sustain holds notes until the pedal is released; OPL3 pan: <= 27 right
     only, >= 100 left only (SB Pro 2 channel bits), else both;
   - timbres live in a 3584-byte cache of at most 192 entries; a new one evicts the least recently used unprotected
     one (a note-on refreshes its timbre's age).
   Not modelled: the TVFX timbres (no driver of the game assembles them; such a note takes a slot and plays nothing,
   as in AIL), the dual-OPL2 stereo of the SB Pro 1 / PAS drivers (A32SP1FM, A32PASFM; listed in the report). */
#include <string.h>
#include "pfa_int.h"

enum { FREE = 0, KEYON = 1, KEYOFF = 2 };
enum { BNK_INST = 0, TV_INST = 1, TV_EFFECT = 2, OPL3_INST = 3 };
enum { U_ALL_REGS = 0xf9, U_AVEKM = 0x80, U_KSLTL = 0x40, U_ADSR = 0x20, U_WS = 0x10, U_FBC = 0x08, U_FREQ = 0x01 };
enum { R_PAN_THRESH = 27, L_PAN_THRESH = 100, LEFT_MASK = 0xdf, RIGHT_MASK = 0xef };   /* SBPRO2 / PASOPL */
enum { NUM_4OP_VOICES = 6, DEF_PITCH_RANGE = 12 };

/* the tables, as in YAMAHA.INC (and, byte for byte, in the game's A32*FM.DLL / A32ADLIB.DLL) */
static const uint16_t freq_table[192] = {
    0x02b2,0x02b4,0x02b7,0x02b9,0x02bc,0x02be,0x02c1,0x02c3,0x02c6,0x02c9,0x02cb,0x02ce,0x02d0,0x02d3,0x02d6,0x02d8,
    0x02db,0x02dd,0x02e0,0x02e3,0x02e5,0x02e8,0x02eb,0x02ed,0x02f0,0x02f3,0x02f6,0x02f8,0x02fb,0x02fe,0x0301,0x0303,
    0x0306,0x0309,0x030c,0x030f,0x0311,0x0314,0x0317,0x031a,0x031d,0x0320,0x0323,0x0326,0x0329,0x032b,0x032e,0x0331,
    0x0334,0x0337,0x033a,0x033d,0x0340,0x0343,0x0346,0x0349,0x034c,0x034f,0x0352,0x0356,0x0359,0x035c,0x035f,0x0362,
    0x0365,0x0368,0x036b,0x036f,0x0372,0x0375,0x0378,0x037b,0x037f,0x0382,0x0385,0x0388,0x038c,0x038f,0x0392,0x0395,
    0x0399,0x039c,0x039f,0x03a3,0x03a6,0x03a9,0x03ad,0x03b0,0x03b4,0x03b7,0x03bb,0x03be,0x03c1,0x03c5,0x03c8,0x03cc,
    0x03cf,0x03d3,0x03d7,0x03da,0x03de,0x03e1,0x03e5,0x03e8,0x03ec,0x03f0,0x03f3,0x03f7,0x03fb,0x03fe,0xfe01,0xfe03,
    0xfe05,0xfe07,0xfe08,0xfe0a,0xfe0c,0xfe0e,0xfe10,0xfe12,0xfe14,0xfe16,0xfe18,0xfe1a,0xfe1c,0xfe1e,0xfe20,0xfe21,
    0xfe23,0xfe25,0xfe27,0xfe29,0xfe2b,0xfe2d,0xfe2f,0xfe31,0xfe34,0xfe36,0xfe38,0xfe3a,0xfe3c,0xfe3e,0xfe40,0xfe42,
    0xfe44,0xfe46,0xfe48,0xfe4a,0xfe4c,0xfe4f,0xfe51,0xfe53,0xfe55,0xfe57,0xfe59,0xfe5c,0xfe5e,0xfe60,0xfe62,0xfe64,
    0xfe67,0xfe69,0xfe6b,0xfe6d,0xfe6f,0xfe72,0xfe74,0xfe76,0xfe79,0xfe7b,0xfe7d,0xfe7f,0xfe82,0xfe84,0xfe86,0xfe89,
    0xfe8b,0xfe8d,0xfe90,0xfe92,0xfe95,0xfe97,0xfe99,0xfe9c,0xfe9e,0xfea1,0xfea3,0xfea5,0xfea8,0xfeaa,0xfead,0xfeaf };
static const uint8_t vel_graph[16] = { 82, 85, 88, 91, 94, 97, 100, 103, 106, 109, 112, 115, 118, 121, 124, 127 };
static const uint8_t op_0[18] = { 0, 1, 2, 6, 7, 8, 12, 13, 14, 18, 19, 20, 24, 25, 26, 30, 31, 32 };
static const uint8_t op_1[18] = { 3, 4, 5, 9, 10, 11, 15, 16, 17, 21, 22, 23, 27, 28, 29, 33, 34, 35 };
static const uint8_t op_index[18] = { 0, 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 16, 17, 18, 19, 20, 21 };   /* x2 */
static const uint8_t op4_base[18] = { 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0 };
static const int8_t alt_voice[18] = { 3, 4, 5, 0, 1, 2, -1, -1, -1, 12, 13, 14, 9, 10, 11, -1, -1, -1 };
static const int8_t alt_op_0[18] = { 6, 7, 8, 0, 1, 2, -1, -1, -1, 24, 25, 26, 18, 19, 20, -1, -1, -1 };
static const int8_t alt_op_1[18] = { 9, 10, 11, 3, 4, 5, -1, -1, -1, 27, 28, 29, 21, 22, 23, -1, -1, -1 };
static const uint8_t conn_sel[18] = { 1, 2, 4, 1, 2, 4, 0, 0, 0, 8, 16, 32, 8, 16, 32, 0, 0, 0 };
static const uint8_t op4_voice[NUM_4OP_VOICES] = { 0, 1, 2, 9, 10, 11 };
static const uint8_t carrier_01[4] = { 0, 1, 2, 1 }, carrier_23[4] = { 2, 2, 2, 3 };

static int note_octave(int n) { return n / 12 > 7 ? 7 : n / 12; }        /* the 96-entry tables of YAMAHA.INC */
static int note_halftone(int n) { return n % 12; }

/* ------------------------------------------------------------------ register writes */
static void opl_write(struct pfa *a, unsigned reg, unsigned val)
{
    val &= 0xff;
    if (a->traced && a->trace.opl_write) a->trace.opl_write(a->trace.user, reg, val);
    if (a->chip) pfa_opl_write(a->chip, reg, val);
}
static void write_register(struct pfa *a, int op, int base, int val)     /* operator cell 0..35 */
{
    opl_write(a, (unsigned)((op >= 18) << 8 | (op_index[op % 18] + base)), (unsigned)val);
}
static void send_byte(struct pfa *a, int voice, int base, int val)       /* voice 0..17 */
{
    opl_write(a, (unsigned)((voice >= 9) << 8 | (voice % 9 + base)), (unsigned)val);
}

static uint8_t array_init(int reg)                          /* array0_init / array1_init, registers 1..0xf5 */
{
    int lo = reg & 0xff, hi = reg >> 8;
    if (lo == 0x01) return hi ? 0 : 0x20;                   /* waveform select enable (OPL2 array) */
    if (lo == 0x04) return hi ? 0 : 0x60;                   /* timer masks */
    if (lo == 0x05) return hi ? 1 : 0;                      /* OPL3 NEW */
    if (lo >= 0x20 && lo <= 0x35) return 1;                 /* multiplier 1 */
    if (lo >= 0x40 && lo <= 0x55) return 63;                /* silent */
    if (lo >= 0x60 && lo <= 0x75) return 255;               /* fastest attack / decay */
    if (lo >= 0x80 && lo <= 0x95) return 15;                /* fastest release */
    if (lo == 0xbd) return hi ? 0 : 0xc0;                   /* DEF_AV_DEPTH */
    return 0;
}

static void reset_synth(struct pfa *a)
{
    int reg;
    if (a->fm.opl3) { opl_write(a, 0x105, 1); opl_write(a, 0x104, 0); a->fm.conn_shadow = 0; }
    for (reg = 0x01; reg <= 0xf5; reg++) opl_write(a, (unsigned)reg, array_init(reg));
    if (a->fm.opl3) for (reg = 0x101; reg <= 0x1f5; reg++) opl_write(a, (unsigned)reg, array_init(reg));
}

/* ------------------------------------------------------------------ init_synth */
void pfa_fm_init(struct pfa *a)
{
    struct pfa_fm *f = &a->fm;
    memset(f, 0, sizeof *f);
    f->opl3 = a->cfg.music == PFA_MUSIC_OPL3;
    f->nvoices = f->opl3 ? 18 : 9;
    f->nslots = f->opl3 ? 20 : 16;
    f->cache_size = PFA_CACHE_SIZE; f->cache_end = 0;
    if (a->cfg.music != PFA_MUSIC_NONE) reset_synth(a);
    f->note_event = 0;
    memset(f->MIDI_timbre, 0xff, sizeof f->MIDI_timbre);
    memset(f->MIDI_program, 0xff, sizeof f->MIDI_program);
    memset(f->V_channel, 0xff, sizeof f->V_channel);
    memset(f->RBS_timbres, 0xff, sizeof f->RBS_timbres);
    memset(f->S_voice, 0xff, sizeof f->S_voice);
    f->rover_2op = -1; f->rover_4op = -1;
}

/* ------------------------------------------------------------------ timbre cache */
int pfa_fm_index_timbre(const struct pfa *a, int bank, int num)
{
    int k;
    for (k = 0; k < PFA_MAX_TIMBS; k++)
        if ((a->fm.timb_attribs[k] & 0x80) && a->fm.timb_bank[k] == (uint8_t)bank && a->fm.timb_num[k] == (uint8_t)num)
            return k;
    return -1;
}

static unsigned timbre_size(const uint8_t *t) { return t[0] | (unsigned)t[1] << 8; }
static void release_voice(struct pfa *a, int slot);

static int delete_lru(struct pfa *a)                        /* 1 if a timbre was deleted */
{
    struct pfa_fm *f = &a->fm; int k, index = -1; uint32_t best = 0xffffffffu; unsigned toff, tsize;
    for (k = 0; k < PFA_MAX_TIMBS; k++) {
        if (!(f->timb_attribs[k] & 0x80) || (f->timb_attribs[k] & 0x40)) continue;
        if (f->timb_hist[k] <= best) { best = f->timb_hist[k]; index = k; }
    }
    if (index < 0) return 0;
    toff = f->timb_offsets[index]; tsize = timbre_size(f->cache + toff);
    memmove(f->cache + toff, f->cache + toff + tsize, f->cache_end - (toff + tsize));
    f->timb_attribs[index] = 0;
    f->cache_end -= tsize;
    for (k = 0; k < PFA_NCHANS; k++) if (f->MIDI_timbre[k] == index) f->MIDI_timbre[k] = 0xff;
    for (k = 0; k < 128; k++) if (f->RBS_timbres[k] == index) f->RBS_timbres[k] = 0xff;
    for (k = 0; k < PFA_MAX_TIMBS; k++)
        if ((f->timb_attribs[k] & 0x80) && f->timb_offsets[k] > toff) f->timb_offsets[k] = (uint16_t)(f->timb_offsets[k] - tsize);
    for (k = 0; k < f->nslots; k++) {                       /* slots playing the deleted timbre lose their voice */
        if (f->S_status[k] == FREE || f->S_timbre[k] < (int)toff) continue;
        if (f->S_timbre[k] == (int)toff) { release_voice(a, k); f->S_status[k] = FREE; }
        else f->S_timbre[k] -= (int)tsize;
    }
    return 1;
}

void pfa_timbre_install(struct pfa *a, int bank, int patch, const void *timbre)
{
    struct pfa_fm *f = &a->fm; int index = pfa_fm_index_timbre(a, bank, patch), k;
    if (index < 0) {
        const uint8_t *t = timbre; unsigned size;
        if (!t) return;
        size = timbre_size(t);
        if (size < 2 || size > f->cache_size) return;       /* AIL would loop for ever on a timbre bigger than the cache */
        for (;;) {
            for (index = 0; index < PFA_MAX_TIMBS && (f->timb_attribs[index] & 0x80); index++) ;
            if (index < PFA_MAX_TIMBS && f->cache_end + size <= f->cache_size) break;
            if (!delete_lru(a)) return;                     /* everything protected: AIL loops for ever here */
        }
        f->timb_num[index] = (uint8_t)patch; f->timb_bank[index] = (uint8_t)bank; f->timb_attribs[index] = 0x80;
        f->timb_hist[index] = f->note_event++;
        f->timb_offsets[index] = (uint16_t)f->cache_end;
        memcpy(f->cache + f->cache_end, t, size);
        f->cache_end += size;
    }
    for (k = 0; k < PFA_NCHANS; k++)                        /* channels that asked for it get it */
        if (f->MIDI_program[k] == (uint8_t)patch && f->MIDI_bank[k] == (uint8_t)bank) f->MIDI_timbre[k] = (uint8_t)index;
}

int pfa_timbre_status(struct pfa *a, int bank, int patch)
{
    int k = pfa_fm_index_timbre(a, bank, patch);
    return k < 0 ? 0 : a->fm.timb_offsets[k] + 1;
}

void pfa_timbre_protect(struct pfa *a, int bank, int patch, int on)
{
    int k;
    if ((bank & 0xff) == 0xff && (patch & 0xff) == 0xff) {
        for (k = 0; k < PFA_MAX_TIMBS; k++) a->fm.timb_attribs[k] = (uint8_t)(on ? a->fm.timb_attribs[k] | 0x40 : a->fm.timb_attribs[k] & 0xbf);
        return;
    }
    k = pfa_fm_index_timbre(a, bank, patch);
    if (k >= 0) a->fm.timb_attribs[k] = (uint8_t)(on ? a->fm.timb_attribs[k] | 0x40 : a->fm.timb_attribs[k] & 0xbf);
}

/* ------------------------------------------------------------------ update_voice */
static int round_hi(unsigned ax) { int al = (int)((ax << 1) >> 8 & 0xff); return al ? al + 1 > 255 ? 0 : al + 1 : 0; }

static void update_voice(struct pfa *a, int si)
{
    struct pfa_fm *f = &a->fm; int vol = 0, array, pass, ch = f->S_channel[si] & 0x0f;
    uint8_t update_save = 0;
    if (f->S_voice[si] == 0xff) return;
    if (f->S_update[si] & U_KSLTL) {                        /* composite level: (vol * expr) and velocity, /127 rounded up */
        vol = round_hi((unsigned)f->MIDI_vol[ch] * f->MIDI_express[ch]);
        vol = round_hi((unsigned)vol * f->S_velocity[si]);
    }
    array = f->S_type[si] == OPL3_INST;
    if (f->opl3) {                                          /* the OPL3 connection select register */
        int v = f->S_voice[si]; uint8_t cl = f->conn_shadow;
        if (array) cl |= conn_sel[v]; else cl &= (uint8_t)~conn_sel[v];
        if (cl != f->conn_shadow) {
            f->conn_shadow = cl;
            opl_write(a, 0x104, cl);
            if (!array) {                                   /* silence the other half of the old 4-operator voice */
                write_register(a, alt_op_0[v], 0x80, 0x0f);
                write_register(a, alt_op_1[v], 0x80, 0x0f);
                send_byte(a, alt_voice[v], 0xb0, 0);
            }
        }
    }
    for (pass = array; pass >= 0; pass--) {                 /* the second operator pair first */
        int voice = f->S_voice[si] + (pass ? 3 : 0), voice0 = op_0[voice], voice1 = op_1[voice];
        int i0 = pass ? 2 : 0, i1 = pass ? 3 : 1;
        unsigned fb_val = pass ? 0 : f->S_fb_val[si], ws_val = f->S_ws_val[pass][si];
        int FBC = pass ? f->S_FBC[si] >> 1 : f->S_FBC[si], scale = pass ? f->S_scale_23[si] : f->S_scale_01[si];
        if (pass) update_save = f->S_update[si];
        else if (array) f->S_update[si] = update_save;
        if (f->S_update[si] & U_AVEKM) {
            int vib = f->MIDI_mod[ch] >= 64 ? 0x40 : 0;
            write_register(a, voice0, 0x20, ((f->S_m_val[i0][si] >> 12) & 0xff) | vib | f->S_AVEKM[i0][si]);
            write_register(a, voice1, 0x20, ((f->S_m_val[i1][si] >> 12) & 0xff) | vib | f->S_AVEKM[i1][si]);
            f->S_update[si] &= (uint8_t)~U_AVEKM;
        }
        if (f->S_update[si] & U_KSLTL) {
            int x = f->S_v_val[i0][si] >> 10 & 0xff;
            if (scale & 1) x = x * vol / 127;
            write_register(a, voice0, 0x40, (~x & 0x3f) | f->S_KSLTL[i0][si]);
            x = f->S_v_val[i1][si] >> 10 & 0xff;
            if (scale & 2) x = x * vol / 127;
            write_register(a, voice1, 0x40, (~x & 0x3f) | f->S_KSLTL[i1][si]);
            f->S_update[si] &= (uint8_t)~U_KSLTL;
        }
        if (f->S_update[si] & U_ADSR) {
            write_register(a, voice0, 0x60, f->S_AD[i0][si]);
            write_register(a, voice1, 0x60, f->S_AD[i1][si]);
            write_register(a, voice0, 0x80, f->S_SR[i0][si]);
            write_register(a, voice1, 0x80, f->S_SR[i1][si]);
            f->S_update[si] &= (uint8_t)~U_ADSR;
        }
        if (f->S_update[si] & U_WS) {
            write_register(a, voice1, 0xe0, ws_val & 0xff);
            write_register(a, voice0, 0xe0, ws_val >> 8);
            f->S_update[si] &= (uint8_t)~U_WS;
        }
        if (f->S_update[si] & U_FBC) {
            int v = ((fb_val >> 4) >> 8 & 0x0e) | (FBC & 1);
            if (f->opl3) {
                v |= 0x30;
                if (f->MIDI_pan[ch] <= R_PAN_THRESH) v &= RIGHT_MASK;
                else if (f->MIDI_pan[ch] >= L_PAN_THRESH) v &= LEFT_MASK;
            }
            send_byte(a, voice, 0xc0, v);
            f->S_update[si] &= (uint8_t)~U_FBC;
        }
        if (f->S_update[si] & U_FREQ) {
            if (!pass) {
                if (!(f->S_BLOCK[si] & 0x20)) send_byte(a, voice, 0xb0, f->S_KBF_shadow[si] & 0xdf);
                else {
                    int16_t ax; int bx, di, bl, fnum;
                    ax = (int16_t)(((f->MIDI_pitch_h[ch] << 7) | f->MIDI_pitch_l[ch]) - 0x2000);
                    ax = (int16_t)(ax >> 5);                /* -0x100 .. +0xff */
                    ax = (int16_t)(ax * DEF_PITCH_RANGE);
                    bx = f->S_note[si] + (signed char)f->S_transpose[si] - 24;
                    do bx += 12; while (bx < 0);
                    bx += 12;
                    do bx -= 12; while (bx > 95);
                    ax = (int16_t)((ax & 0xff) | (((ax >> 8) + bx) & 0xff) << 8);    /* add ah, bl */
                    ax = (int16_t)(ax + 8);
                    ax = (int16_t)(ax >> 4);                /* 1/16 semitones */
                    ax = (int16_t)(ax - 192);
                    do ax = (int16_t)(ax + 192); while (ax < 0);
                    ax = (int16_t)(ax + 192);
                    do ax = (int16_t)(ax - 192); while (ax > 96 * 16 - 1);
                    di = ax >> 4;
                    fnum = (int16_t)freq_table[note_halftone(di) * 16 + (ax & 15)];
                    bl = note_octave(di) - 1;
                    if (fnum < 0) bl++;
                    if (bl < 0) { bl++; fnum >>= 1; }
                    fnum = (fnum & 0xff) | ((((fnum >> 8) & 3) | bl << 2) & 0xff) << 8;
                    send_byte(a, voice, 0xa0, fnum & 0xff);
                    f->S_KBF_shadow[si] = (uint8_t)((fnum >> 8) | f->S_BLOCK[si]);
                    send_byte(a, voice, 0xb0, f->S_KBF_shadow[si]);
                }
            }
            f->S_update[si] &= (uint8_t)~U_FREQ;
        }
    }
}

/* ------------------------------------------------------------------ voices */
static void update_priority(struct pfa *a);

static void assign_voice(struct pfa *a, int si)
{
    struct pfa_fm *f = &a->fm; int dx, bx;
    if (f->opl3 && f->S_type[si] == OPL3_INST) {
        for (dx = 0, bx = f->rover_4op; dx < NUM_4OP_VOICES; dx++) {
            int v;
            if (++bx == NUM_4OP_VOICES) bx = 0;
            f->rover_4op = bx;
            v = op4_voice[bx];
            if (f->V_channel[v] != 0xff || f->V_channel[v + 3] != 0xff) continue;
            f->S_voice[si] = (uint8_t)v;
            f->MIDI_voices[f->S_channel[si]]++;
            f->V_channel[v] = f->V_channel[v + 3] = f->S_channel[si];
            f->S_update[si] = U_ALL_REGS; update_voice(a, si);
            return;
        }
        update_priority(a);
        return;
    }
    for (dx = 0, bx = f->rover_2op; dx < f->nvoices; dx++) {
        if (++bx == f->nvoices) bx = 0;
        f->rover_2op = bx;
        if (f->V_channel[bx] != 0xff) continue;
        f->S_voice[si] = (uint8_t)bx;
        f->MIDI_voices[f->S_channel[si]]++;
        f->V_channel[bx] = f->S_channel[si];
        f->S_update[si] = U_ALL_REGS; update_voice(a, si);
        return;
    }
    update_priority(a);                                     /* more active slots than voices */
}

static void release_voice(struct pfa *a, int si)
{
    struct pfa_fm *f = &a->fm; int v;
    if (f->S_voice[si] == 0xff) return;
    f->S_BLOCK[si] &= 0xdf;                                 /* KON = 0 */
    f->S_update[si] |= U_FREQ;
    update_voice(a, si);
    f->MIDI_voices[f->S_channel[si]]--;
    v = f->S_voice[si];
    if (f->S_type[si] == OPL3_INST) f->V_channel[v + 3] = 0xff;
    f->V_channel[v] = 0xff;
    f->S_voice[si] = 0xff;
    if (f->S_type[si] == OPL3_INST || f->S_type[si] == BNK_INST) f->S_status[si] = FREE;
}

static void update_priority(struct pfa *a)
{
    struct pfa_fm *f = &a->fm; int slot_cnt = 0, si, high_p = 0, low_p = 0, low_4_p = 0;
    for (si = 0; si < f->nslots; si++) {
        unsigned p; int ch;
        if (f->S_status[si] == FREE) continue;
        slot_cnt++;
        ch = f->S_channel[si] & 0x0f;
        p = (signed char)f->MIDI_vprot[ch] >= 64 ? 0xffffu : f->S_p_val[si];
        p = p >= f->MIDI_voices[ch] ? p - f->MIDI_voices[ch] : 0;
        f->S_V_priority[si] = (uint16_t)p;
    }
    while (slot_cnt) {
        unsigned ax = 0, dx = 0xffff, cx = 0xffff; int bl, ch;
        for (si = 0; si < f->nslots; si++) {
            unsigned di;
            if (f->S_status[si] == FREE) continue;
            di = f->S_V_priority[si];
            if (f->S_voice[si] == 0xff) {                   /* highest-priority unvoiced slot */
                if (di < ax) continue;
                ax = di; high_p = si;
                continue;
            }
            if (op4_base[f->S_voice[si]] && di <= cx) { cx = di; low_4_p = si; }
            if (di <= dx) { dx = di; low_p = si; }          /* lowest-priority voiced slot */
        }
        if (ax < dx || ax == 0) return;
        si = low_p;
        if (f->opl3 && f->S_type[high_p] == OPL3_INST) {
            si = low_4_p;
            if (f->S_type[si] != OPL3_INST) {               /* a 4-op voice seizes two 2-op voices; AIL indexes
                                                               alt_voice by the slot number here (kept) */
                int alt = alt_voice[si % 18], di;
                for (di = 0; di < f->nslots; di++)
                    if (f->S_status[di] != FREE && f->S_voice[di] == (uint8_t)alt) { release_voice(a, di); break; }
            }
        }
        bl = f->S_voice[si];
        release_voice(a, si);
        si = high_p;
        ch = f->S_channel[si];
        f->S_voice[si] = (uint8_t)bl;
        f->MIDI_voices[ch]++;
        f->V_channel[bl] = (uint8_t)ch;
        if (f->S_type[si] == OPL3_INST) f->V_channel[bl + 3] = (uint8_t)ch;
        f->S_update[si] = U_ALL_REGS; update_voice(a, si);
        slot_cnt--;
    }
}

/* ------------------------------------------------------------------ BNK_phase / OPL_phase */
static void bnk_phase(struct pfa *a, int si)
{
    struct pfa_fm *f = &a->fm; const uint8_t *t = f->cache + f->S_timbre[si];
    f->S_BLOCK[si] = 0x20; f->S_type[si] = BNK_INST; f->S_duration[si] = -1; f->S_p_val[si] = 32767;
    f->S_FBC[si] = t[8] & 1; f->S_fb_val[si] = (uint16_t)(t[8] << 12);
    f->S_KSLTL[0][si] = t[4] & 0xc0; f->S_v_val[0][si] = (uint16_t)((~t[4] & 0x3f) << 10);
    f->S_KSLTL[1][si] = t[10] & 0xc0; f->S_v_val[1][si] = (uint16_t)((~t[10] & 0x3f) << 10);
    f->S_AVEKM[0][si] = t[3] & 0xf0; f->S_m_val[0][si] = (uint16_t)(t[3] << 12);
    f->S_AVEKM[1][si] = t[9] & 0xf0; f->S_m_val[1][si] = (uint16_t)(t[9] << 12);
    f->S_AD[0][si] = t[5]; f->S_SR[0][si] = t[6]; f->S_AD[1][si] = t[11]; f->S_SR[1][si] = t[12];
    f->S_ws_val[0][si] = (uint16_t)(t[13] | t[7] << 8);
    f->S_scale_01[si] = (uint8_t)(f->S_FBC[si] | 2);       /* carrier always scaled, modulator when additive */
    f->S_update[si] = U_ALL_REGS;
}

static void opl_phase(struct pfa *a, int si)
{
    struct pfa_fm *f = &a->fm; const uint8_t *t;
    bnk_phase(a, si);
    t = f->cache + f->S_timbre[si];
    f->S_type[si] = OPL3_INST;
    f->S_FBC[si] |= (t[8] & 0x80) >> 6;                     /* the second connection bit */
    f->S_scale_01[si] = carrier_01[f->S_FBC[si] & 3]; f->S_scale_23[si] = carrier_23[f->S_FBC[si] & 3];
    f->S_KSLTL[2][si] = t[15] & 0xc0; f->S_v_val[2][si] = (uint16_t)((~t[15] & 0x3f) << 10);
    f->S_KSLTL[3][si] = t[21] & 0xc0; f->S_v_val[3][si] = (uint16_t)((~t[21] & 0x3f) << 10);
    f->S_AVEKM[2][si] = t[14] & 0xf0; f->S_m_val[2][si] = (uint16_t)(t[14] << 12);
    f->S_AVEKM[3][si] = t[20] & 0xf0; f->S_m_val[3][si] = (uint16_t)(t[20] << 12);
    f->S_AD[2][si] = t[16]; f->S_SR[2][si] = t[17]; f->S_AD[3][si] = t[22]; f->S_SR[3][si] = t[23];
    f->S_ws_val[1][si] = (uint16_t)(t[24] | t[18] << 8);
}

/* ------------------------------------------------------------------ note_off / note_on */
static void note_off(struct pfa *a, int chan, int note)
{
    struct pfa_fm *f = &a->fm; int si;
    for (si = 0; si < f->nslots; si++) {
        if (f->S_status[si] != KEYON || f->S_keynum[si] != (uint8_t)note || f->S_channel[si] != (uint8_t)chan) continue;
        if ((signed char)f->MIDI_sus[chan] >= 64) { f->S_sustain[si] = 1; continue; }
        if (f->S_type[si] == OPL3_INST || f->S_type[si] == BNK_INST) { release_voice(a, si); f->S_status[si] = FREE; }
        else f->S_duration[si] = 1;
    }
}

static void note_on(struct pfa *a, int chan, int note, int velocity)
{
    struct pfa_fm *f = &a->fm; int bl = f->MIDI_timbre[chan], si; const uint8_t *t; unsigned size;
    if (chan == 9) {                                        /* rhythm: bank 127, patch = key */
        bl = f->RBS_timbres[note & 0x7f];
        if (bl == 0xff) { bl = pfa_fm_index_timbre(a, 127, note) & 0xff; f->RBS_timbres[note & 0x7f] = (uint8_t)bl; }
    }
    if (bl == 0xff) return;                                 /* timbre not loaded */
    f->timb_hist[bl] = ++f->note_event;
    for (si = 0; si < f->nslots && f->S_status[si] != FREE; si++) ;
    if (si == f->nslots) return;                            /* no virtual voice */
    t = f->cache + f->timb_offsets[bl];
    f->S_channel[si] = (uint8_t)chan;
    f->S_keynum[si] = (uint8_t)note;
    if (chan == 9) { f->S_note[si] = t[2]; f->S_transpose[si] = 0; }
    else { f->S_note[si] = (uint8_t)note; f->S_transpose[si] = t[2]; }
    f->S_velocity[si] = vel_graph[(velocity & 0xff) >> 3 & 15];
    f->S_timbre[si] = f->timb_offsets[bl];
    f->S_status[si] = KEYON;
    f->S_sustain[si] = 0;
    size = timbre_size(t);
    if (size == 25 && f->opl3) opl_phase(a, si);
    else if (size == 14 || size == 25) bnk_phase(a, si);   /* (a 4-op timbre on an OPL2: AIL leaves the slot's old
                                                               parameters; its 2-op half is used here) */
    else { f->S_type[si] = TV_INST; f->S_voice[si] = 0xff; return; }    /* TVFX: the slot is held, nothing sounds */
    f->S_voice[si] = 0xff;
    assign_voice(a, si);
}

static void release_sustain(struct pfa *a, int chan)
{
    struct pfa_fm *f = &a->fm; int si;
    for (si = 0; si < f->nslots; si++)                      /* (AIL passes S_note, not the key: on the rhythm
                                                               channel a sustained note is not found again - kept) */
        if (f->S_status[si] != FREE && f->S_channel[si] == (uint8_t)chan && f->S_sustain[si]) note_off(a, chan, f->S_note[si]);
}

static void flag_updates(struct pfa *a, int chan, int flags)
{
    struct pfa_fm *f = &a->fm; int si;
    for (si = 0; si < f->nslots; si++)
        if (f->S_status[si] != FREE && f->S_channel[si] == (uint8_t)chan) { f->S_update[si] |= (uint8_t)flags; update_voice(a, si); }
}

/* ------------------------------------------------------------------ send_MIDI_message */
void pfa_fm_midi(struct pfa *a, int status, int d1, int d2)
{
    struct pfa_fm *f = &a->fm; int ch = status & 0x0f, st = status & 0xf0, si;
    d1 &= 0xff; d2 &= 0xff;
    switch (st) {
    case 0x90:
        if (ch < 1 || ch > 9) return;                       /* MIN_TRUE_CHAN - 1 .. MAX_REC_CHAN - 1 */
        if (d2 == 0) note_off(a, ch, d1); else note_on(a, ch, d1, d2);
        return;
    case 0x80: note_off(a, ch, d1); return;
    case 0xc0:
        f->MIDI_program[ch] = (uint8_t)d1;
        f->MIDI_timbre[ch] = (uint8_t)(pfa_fm_index_timbre(a, f->MIDI_bank[ch], d1) & 0xff);
        return;
    case 0xe0:
        f->MIDI_pitch_l[ch] = (uint8_t)d1; f->MIDI_pitch_h[ch] = (uint8_t)d2;
        flag_updates(a, ch, U_FREQ);
        return;
    case 0xb0: break;
    default: return;                                        /* polyphonic / channel pressure: ignored */
    }
    switch (d1) {
    case CC_PATCH_BANK_SEL: f->MIDI_bank[ch] = (uint8_t)d2; return;
    case CC_VOICE_PROTECT: f->MIDI_vprot[ch] = (uint8_t)d2; return;
    case CC_TIMBRE_PROTECT:
        if (f->MIDI_timbre[ch] == 0xff) return;
        f->timb_attribs[f->MIDI_timbre[ch]] = (uint8_t)((f->timb_attribs[f->MIDI_timbre[ch]] & 0xbf) | ((signed char)d2 >= 64 ? 0x40 : 0));
        return;
    case CC_MODULATION: f->MIDI_mod[ch] = (uint8_t)d2; flag_updates(a, ch, U_AVEKM); return;
    case CC_PART_VOLUME: f->MIDI_vol[ch] = (uint8_t)d2; flag_updates(a, ch, U_KSLTL); return;
    case CC_EXPRESSION: f->MIDI_express[ch] = (uint8_t)d2; flag_updates(a, ch, U_KSLTL); return;
    case CC_PANPOT: f->MIDI_pan[ch] = (uint8_t)d2; flag_updates(a, ch, f->opl3 ? U_FBC : U_KSLTL); return;
    case CC_SUSTAIN:
        f->MIDI_sus[ch] = (uint8_t)d2;
        if ((signed char)d2 < 64) release_sustain(a, ch);
        return;
    case CC_ALL_NOTES_OFF:
        for (si = 0; si < f->nslots; si++)
            if (f->S_status[si] == KEYON && f->S_channel[si] == (uint8_t)ch) note_off(a, ch, f->S_note[si]);
        return;
    case CC_RESET_ALL:
        f->MIDI_sus[ch] = 0;
        release_sustain(a, ch);
        f->MIDI_mod[ch] = 0; f->MIDI_express[ch] = 127; f->MIDI_pitch_l[ch] = 0x00; f->MIDI_pitch_h[ch] = 0x40;
        flag_updates(a, ch, U_AVEKM | U_KSLTL | U_FREQ);
        return;
    default: return;                                        /* every other controller: ignored */
    }
}
