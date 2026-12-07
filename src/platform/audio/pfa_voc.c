/* @host */
/* pfa_voc.c - the digital driver's Creative Voice File player (lane 5.D), from the behaviour of AIL 2's DMASOUND.ASM
   (VOC mode: play_VOC_file, start_d_pb, stop_d_pb, process_block, the end-of-block interrupt) as the game's
   A32SBDG / A32SBPDG / A32PASDG / A32ALGDG drivers dispatch the blocks (checked on their code: types 0..8, nothing
   else).  The player:
   - block 1 starts a voice block (time constant: 1,000,000 / (256 - tc) Hz; packing 0 = 8-bit unsigned PCM),
     block 2 continues at the same rate, block 3 is a silent period (the Sound Blaster drivers; PAS / Ad Lib Gold
     skip it), block 4 (marker) ends playback, blocks 6 / 7 repeat the blocks between them count + 1 times (0xffff:
     for ever), block 8 overrides the next voice block's rate / packing, any other type (5 text, 9 the VOC 1.20
     format) is skipped - unless the configuration asks to play type 9;
   - status: STOPPED after loading (or a stop), PLAYING after the start, DONE when the chain ends; a start is honoured
     only in STOPPED and restarts the current block from its beginning;
   - output: linear interpolation of the source samples at the output rate (the card's DAC holds each sample; the
     difference is a filter, not timing).  Packed (ADPCM) and stereo voice blocks are not played (none in the game). */
#include <string.h>
#include "pfa_int.h"

static const uint8_t pan_graph[128] = {
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60, 62,
    64, 66, 68, 70, 72, 74, 76, 78, 80, 82, 84, 86, 88, 90, 92, 94, 96, 98, 100, 102, 104, 106, 108, 110, 112, 114, 116, 118, 120, 122, 124, 127,
    127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127,
    127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };

#define D (&a->dac)                                         /* the digital channel of context a */

static unsigned le16(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }
static uint32_t len24(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16; }

void pfa_dac_init(struct pfa *a)
{
    memset(D, 0, sizeof *D);
    D->status = PFA_DAC_STOPPED;
    D->volume = 127; D->pan = 64;                           /* default_vol (Sound Blaster), default_pan */
}

static int block_ok(const struct pfa *a, size_t b, size_t need) { return D->file && b < D->size && D->size - b >= need; }

static void next_block(struct pfa *a)
{
    if (!block_ok(a, D->block, 4)) { D->block = D->size; return; }
    D->block += 4 + (size_t)len24(D->file + D->block + 1);
}

static void set_rate(struct pfa *a, uint32_t num, uint32_t den)
{
    if (den == 0) den = 1;
    D->rate_num = num; D->rate_den = den;
}

/* process_block: set up the output of the current block; 0 when the chain has ended */
static int process_block(struct pfa *a)
{
    for (;;) {
        const uint8_t *b; unsigned t; uint32_t len;
        if (!block_ok(a, D->block, 1) || D->file[D->block] == 0) return 0;     /* terminator (or the data's end) */
        b = D->file + D->block; t = b[0];
        if (!block_ok(a, D->block, 4)) return 0;
        len = len24(b + 1);
        if (len > D->size - D->block - 4) return 0;
        switch (t) {
        case 1: {
            int tc = len >= 1 ? b[4] : 0, pack = len >= 2 ? b[5] : 0;
            if (D->xblk_status) { tc = D->xblk_tc; pack = D->xblk_pack; D->xblk_status = 0; }
            set_rate(a, 1000000u, (uint32_t)(256 - tc));
            if (pack != 0 || len <= 2) break;               /* packed / stereo: not played; empty: next block */
            D->pcm = b + 6; D->pcm_len = len - 2; D->pcm_pos = 0;
            return 1;
        }
        case 2:
            if (len == 0) break;
            D->pcm = b + 4; D->pcm_len = len; D->pcm_pos = 0;
            return 1;
        case 3:
            if (len < 3) break;
            set_rate(a, 1000000u, (uint32_t)(256 - b[6]));
            D->pcm = 0; D->pcm_len = le16(b + 4) + 1u; D->pcm_pos = 0;
            return 1;
        case 4: return 0;                                   /* a marker ends the playback */
        case 6:
            D->loop_cnt = len >= 2 ? (int)le16(b + 4) : 0;
            next_block(a);
            D->loop_ptr = D->block;
            continue;
        case 7:
            if (D->loop_cnt == 0) break;
            D->block = D->loop_ptr;
            if (D->loop_cnt != 0xffff) D->loop_cnt--;
            continue;
        case 8:
            if (len >= 4) {
                D->xblk_tc = b[5];                          /* the high byte of the 16-bit time constant */
                D->xblk_pack = b[7] == 1 ? b[6] | 0x80 : b[6];
                D->xblk_status = 1;
            }
            break;
        case 9:
            if (a->cfg.voc_block9 && len > 12 && b[8] == 8 && b[9] == 1 && le16(b + 10) == 0) {
                set_rate(a, (uint32_t)(b[4] | (uint32_t)b[5] << 8 | (uint32_t)b[6] << 16 | (uint32_t)b[7] << 24), 1);
                D->pcm = b + 16; D->pcm_len = len - 12; D->pcm_pos = 0;
                return 1;
            }
            break;
        default: break;
        }
        next_block(a);                                      /* skip_block */
    }
}

/* the next source sample, 16-bit; 0 at the end of the chain */
static int fetch(struct pfa *a, int32_t *v)
{
    for (;;) {
        if (D->pcm_pos < D->pcm_len) {
            *v = D->pcm ? ((int32_t)D->pcm[D->pcm_pos] - 128) * 256 : 0;
            D->pcm_pos++;
            return 1;
        }
        if (D->pcm_len) next_block(a);                      /* the block is done: the end-of-block interrupt */
        D->pcm_len = 0; D->pcm_pos = 0;
        if (!process_block(a)) return 0;
    }
}

int pfa_voc_load(struct pfa *a, const void *voc, size_t size, int block)
{
    pfa_voc_stop(a);
    D->xblk_status = 0;
    D->file = voc; D->size = size;
    D->status = PFA_DAC_DONE;
    if (!voc || size < 0x16) { D->file = 0; return 0; }
    D->block = le16(D->file + 0x14);
    if (block != -1) {
        for (;;) {                                          /* to the block after marker `block` */
            int marker = -1;
            if (!block_ok(a, D->block, 1) || D->file[D->block] == 0) return 0;
            if (D->file[D->block] == 8 && block_ok(a, D->block, 8)) {
                D->xblk_tc = D->file[D->block + 5];
                D->xblk_pack = D->file[D->block + 7] == 1 ? D->file[D->block + 6] | 0x80 : D->file[D->block + 6];
                D->xblk_status = 1;
            }
            if (D->file[D->block] == 4 && block_ok(a, D->block, 6)) marker = (int)le16(D->file + D->block + 4);
            next_block(a);
            if (marker == (block & 0xffff)) break;
        }
    }
    D->status = PFA_DAC_STOPPED;
    return 1;
}

void pfa_voc_start(struct pfa *a)
{
    if (D->status != PFA_DAC_STOPPED || !D->file) return;
    D->status = PFA_DAC_PLAYING;
    D->pcm_len = 0; D->pcm_pos = 0;                         /* process_block of the current block */
    D->phase = 0;
    if (!fetch(a, &D->s0)) { D->status = PFA_DAC_DONE; return; }
    D->v1 = fetch(a, &D->s1);
    if (!D->v1) D->s1 = D->s0;
}

void pfa_voc_stop(struct pfa *a)
{
    D->status = PFA_DAC_STOPPED;
    D->pcm_len = 0; D->pcm_pos = 0;                         /* a start re-processes the current block */
}

int pfa_voc_status(const struct pfa *a) { return D->status; }
void pfa_voc_set_volume(struct pfa *a, int volume) { D->volume = volume < 0 ? 0 : volume > 127 ? 127 : volume; }
void pfa_voc_set_pan(struct pfa *a, int pan) { D->pan = pan < 0 ? 0 : pan > 127 ? 127 : pan; }

void pfa_dac_frame(struct pfa *a, int32_t *l, int32_t *r)
{
    int32_t v;
    *l = *r = 0;
    if (D->status != PFA_DAC_PLAYING) return;
    while (D->phase >= (uint64_t)1 << 32) {                 /* step to the next source sample */
        D->phase -= (uint64_t)1 << 32;
        if (!D->v1) { D->status = PFA_DAC_DONE; D->pcm_len = 0; D->pcm_pos = 0; return; }   /* s0 was the last */
        D->s0 = D->s1;
        D->v1 = fetch(a, &D->s1);
        if (!D->v1) D->s1 = D->s0;
    }
    v = D->s0 + (int32_t)((int64_t)(D->s1 - D->s0) * (int64_t)D->phase / ((int64_t)1 << 32));
    D->phase += ((uint64_t)D->rate_num << 32) / ((uint64_t)D->rate_den * a->cfg.rate);
    if (!a->cfg.digital_stereo) { *l = *r = v; return; }
    *l = (int32_t)((int64_t)v * pan_graph[D->pan] * D->volume / 16129);
    *r = (int32_t)((int64_t)v * pan_graph[127 - D->pan] * D->volume / 16129);
}
