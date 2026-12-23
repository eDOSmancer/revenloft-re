/* t_audio.c - unit and integration tests of the portable audio engine src/platform/audio (lane 5.D; run by
   `make audio-test`, tests/audio/audio.mk).  Every input is made here, byte by byte: XMIDI files, timbres, a timbre
   library, Creative Voice Files.  The expected values are written by hand and the comment next to each says how
   it follows from the model (AIL 2's XMIDI.ASM / YAMAHA.INC / DMASOUND.ASM as described in src/platform/audio).
   The program prints one line per check and the PCM hashes; tests/audio/run.py runs it from four builds (gcc and
   clang, 32 and 64 bit), requires the four outputs to be identical and equal to tests/audio/expected/t_audio.txt. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pfa.h"

static int n_checks, n_failed;
static void check(int ok, const char *name, const char *detail)
{
    n_checks++;
    if (ok) printf("ok   %s\n", name);
    else { n_failed++; printf("FAIL %s%s%s\n", name, detail ? ": " : "", detail ? detail : ""); }
}
static void check_long(long got, long want, const char *name)
{
    char d[96];
    sprintf(d, "got %ld, expected %ld", got, want);
    check(got == want, name, got == want ? 0 : d);
}

/* ------------------------------------------------------------------ a log of trace lines, compared as text */
static char logbuf[1 << 16]; static size_t loglen;
static void log_reset(void) { loglen = 0; logbuf[0] = 0; }
static void logf_(const char *s) { size_t n = strlen(s); if (loglen + n < sizeof logbuf) { memcpy(logbuf + loglen, s, n + 1); loglen += n; } }
static void on_midi(void *u, uint32_t t, int st, int d1, int d2)
{
    char s[64]; (void)u; sprintf(s, "t=%lu %02x %02x %02x\n", (unsigned long)t, st, d1, d2); logf_(s);
}
static void on_event(void *u, uint32_t t, int h, const char *what, long v)
{
    char s[96]; (void)u; sprintf(s, "t=%lu h=%d %s %ld\n", (unsigned long)t, h, what, v); logf_(s);
}
static long n_writes;
static void on_opl(void *u, unsigned reg, unsigned val)
{
    char s[32]; (void)u; n_writes++; sprintf(s, "%03x=%02x\n", reg, val); logf_(s);
}
static void check_log(const char *want, const char *name)
{
    if (strcmp(logbuf, want) == 0) { check(1, name, 0); return; }
    check(0, name, "log differs");
    printf("---- expected\n%s---- got\n%s----\n", want, logbuf);
}

/* ------------------------------------------------------------------ fixture builders */
struct bytes { uint8_t d[8192]; size_t n; };
static void put(struct bytes *b, const void *p, size_t n) { memcpy(b->d + b->n, p, n); b->n += n; }
static void put8(struct bytes *b, int v) { b->d[b->n++] = (uint8_t)v; }
static void put_be32(struct bytes *b, uint32_t v) { put8(b, (int)(v >> 24)); put8(b, (int)(v >> 16 & 0xff)); put8(b, (int)(v >> 8 & 0xff)); put8(b, (int)(v & 0xff)); }
static void put_le16(struct bytes *b, unsigned v) { put8(b, (int)(v & 0xff)); put8(b, (int)(v >> 8)); }
static void put_le32(struct bytes *b, uint32_t v) { put_le16(b, v & 0xffff); put_le16(b, v >> 16); }
static void put_chunk(struct bytes *b, const char *id, const uint8_t *data, size_t n) { put(b, id, 4); put_be32(b, (uint32_t)n); put(b, data, n); }

struct seqdef { const uint8_t *timb; size_t timb_n; const uint8_t *rbrn; size_t rbrn_n; const uint8_t *evnt; size_t evnt_n; };
static void put_form_xmid(struct bytes *b, const struct seqdef *s)
{
    size_t at = b->n, len;
    put(b, "FORM", 4); put_be32(b, 0); put(b, "XMID", 4);
    if (s->timb) put_chunk(b, "TIMB", s->timb, s->timb_n);
    if (s->rbrn) put_chunk(b, "RBRN", s->rbrn, s->rbrn_n);
    put_chunk(b, "EVNT", s->evnt, s->evnt_n);
    len = b->n - at - 8;
    b->d[at + 4] = (uint8_t)(len >> 24); b->d[at + 5] = (uint8_t)(len >> 16); b->d[at + 6] = (uint8_t)(len >> 8); b->d[at + 7] = (uint8_t)len;
}
/* FORM XDIR (INFO: count) + CAT XMID of the sequences, as the game's music resources are laid out */
static void make_xmidi(struct bytes *b, const struct seqdef *s, int n)
{
    size_t cat, len; int k; uint8_t info[2];
    b->n = 0;
    info[0] = (uint8_t)n; info[1] = 0;
    put(b, "FORM", 4); put_be32(b, 14); put(b, "XDIR", 4); put_chunk(b, "INFO", info, 2);
    cat = b->n; put(b, "CAT ", 4); put_be32(b, 0); put(b, "XMID", 4);
    for (k = 0; k < n; k++) put_form_xmid(b, &s[k]);
    len = b->n - cat - 8;
    b->d[cat + 4] = (uint8_t)(len >> 24); b->d[cat + 5] = (uint8_t)(len >> 16); b->d[cat + 6] = (uint8_t)(len >> 8); b->d[cat + 7] = (uint8_t)len;
}
static struct pfa *make(int music, unsigned rate, const struct pfa_trace *tr)
{
    struct pfa_config c; struct pfa *a;
    memset(&c, 0, sizeof c); c.rate = rate; c.music = music; c.trace = tr;
    a = pfa_create(&c);
    if (!a) { printf("FAIL pfa_create\n"); exit(2); }
    return a;
}
static uint64_t fnv(uint64_t h, const int16_t *p, size_t n)
{
    size_t k;
    for (k = 0; k < n; k++) {
        h = (h ^ (uint8_t)(p[k] & 0xff)) * 0x100000001b3ull;
        h = (h ^ (uint8_t)((uint16_t)p[k] >> 8)) * 0x100000001b3ull;
    }
    return h;
}

/* The 2-operator timbre T1 (.AD / .BNK layout): size 14, transpose 0, modulator 21 8f f2 74 01, feedback /
   connection 0a (feedback 5, FM), carrier 01 00 f4 56 00. */
static const uint8_t T1[14] = { 14, 0, 0, 0x21, 0x8f, 0xf2, 0x74, 0x01, 0x0a, 0x01, 0x00, 0xf4, 0x56, 0x00 };
/* T2: a rhythm timbre (bank 127): transpose byte 48 = the key it sounds at; additive (connection 1) */
static const uint8_t T2[14] = { 14, 0, 48, 0x01, 0x10, 0xf8, 0x77, 0x00, 0x01, 0x01, 0x00, 0xf8, 0x77, 0x00 };

/* the sequences of the tests below (XMIDI EVNT bytes; offsets in the comments) */
static const uint8_t E1[] = {           /* the parser / scan sequence */
    0xc1, 0x05, 0xb1, 0x07, 0x64, 0x91, 0x3c, 0x64, 0x03, 0x02, 0x91, 0x40, 0x5a, 0x81, 0x01,
    0x7f, 0x7f, 0x05, 0xff, 0x2f, 0x00 };
static const uint8_t E2[] = { 0xb2, 0x73, 0x00, 0x92, 0x32, 0x50, 0x0a, 0x05, 0xff, 0x2f, 0x00 };
static const uint8_t TIMB_A[] = { 2, 0, 5, 0, 36, 127 };    /* count 2: (patch 5, bank 0), (patch 36, bank 127) */
static const uint8_t S1[] = {           /* the sequencer test */
    0xc1, 0x05,                         /*  0 program 5 on channel 2 (index 1) */
    0xb1, 0x07, 0x64,                   /*  2 volume 100 */
    0x91, 0x3c, 0x64, 0x03,             /*  5 key 60, velocity 100, 3 intervals */
    0x02,                               /*  9 wait 2 */
    0x91, 0x40, 0x5a, 0x01,             /* 10 key 64, 1 interval */
    0xb1, 0x74, 0x02,                   /* 14 FOR, count 2 */
    0x91, 0x43, 0x50, 0x01,             /* 17 key 67, 1 interval */
    0x01,                               /* 21 wait 1 */
    0xb1, 0x75, 0x7f,                   /* 22 NEXT */
    0x03,                               /* 25 wait 3 */
    0xff, 0x2f, 0x00 };                 /* 26 end; 29 after it */

/* ------------------------------------------------------------------ parsers */
static void test_parsers(void)
{
    static struct bytes x, y; struct pfa_xmidi_seq s; struct pfa_xmidi_stats st;
    struct seqdef d[2] = { { TIMB_A, sizeof TIMB_A, 0, 0, E1, sizeof E1 }, { 0, 0, 0, 0, E2, sizeof E2 } };
    make_xmidi(&x, d, 2);
    check_long(pfa_xmidi_count(x.d, x.n), 2, "xmidi: XDIR + CAT with two sequences: count 2");
    check(pfa_xmidi_find(x.d, x.n, 0, &s) && s.timb && s.timb_size == 6 && s.timb[2] == 5 && s.evnt_size == sizeof E1
          && memcmp(s.evnt, E1, sizeof E1) == 0 && !s.rbrn, "xmidi: sequence 0: its TIMB and EVNT", 0);
    check(pfa_xmidi_find(x.d, x.n, 1, &s) && !s.timb && s.evnt_size == sizeof E2, "xmidi: sequence 1: EVNT only", 0);
    check(!pfa_xmidi_find(x.d, x.n, 2, &s) && !pfa_xmidi_find(x.d, x.n, -1, &s), "xmidi: no sequence 2, no -1", 0);
    check(!pfa_xmidi_find(x.d, x.n - 10, 1, &s), "xmidi: a truncated file: the last sequence is not found", 0);
    y.n = 0; put_form_xmid(&y, &d[1]);
    check(pfa_xmidi_count(y.d, y.n) == 1 && pfa_xmidi_find(y.d, y.n, 0, &s) && !pfa_xmidi_find(y.d, y.n, 1, &s),
          "xmidi: a lone FORM XMID is sequence 0 only (find_seq)", 0);
    check_long(pfa_xmidi_count("RIFF\0\0\0\0WAVEfmt ", 16), -1, "xmidi: not IFF: -1");
    /* chunk length 0xfffffff8: length + 8 wraps to 0 in 32 bits (in the CAT: len; at the top: a 32-bit size_t) and
       the walk stayed in place for ever; it does not fit the buffer: not found */
    check(pfa_xmidi_count("CAT \0\0\0\x10XMIDFORM\xff\xff\xff\xf8XDIR", 24) == -1
          && pfa_xmidi_count("FORM\xff\xff\xff\xf8XDIR\0\0\0\0\0\0\0\0\0\0\0\0", 24) == -1,
          "xmidi: a chunk length that wraps (0xfffffff8 + 8): -1", 0);

    /* E1: program, controller 7, two notes (durations 3 and 0x81 0x01 = 129), delays 2 + 127 + 127 + 5 = 261,
       the end at interval 261; key 60 ends at 3, key 64 (on at 2) at 131: nothing sounds past the end */
    pfa_xmidi_find(x.d, x.n, 0, &s);
    check(pfa_xmidi_scan(&s, &st), "scan E1", 0);
    check_long(st.events[PFA_EV_NOTE], 2, "scan E1: notes");
    check_long(st.events[PFA_EV_PROGRAM], 1, "scan E1: program changes");
    check_long(st.control[7], 1, "scan E1: controller 7");
    check_long(st.events[PFA_EV_DELAY], 4, "scan E1: delay bytes");
    check_long(st.intervals, 261, "scan E1: length in intervals");
    check_long(st.max_duration, 129, "scan E1: longest note");
    check_long(st.notes_past_end, 0, "scan E1: notes past the end");
    check(st.ended && st.meta[0x2f] == 1 && st.unsupported == 0 && st.timbres == 2, "scan E1: ended, 2 timbres, nothing unsupported", 0);
    /* E2: an indirect controller prefix (115: unsupported), key 50 for 10 intervals, the end after 5: one note past */
    pfa_xmidi_find(x.d, x.n, 1, &s);
    check(pfa_xmidi_scan(&s, &st) && st.unsupported == 1 && st.control[115] == 1 && st.notes_past_end == 1
          && st.intervals == 5, "scan E2: one unsupported controller, one note past the end", 0);
}

static void test_gtl(void)
{
    static struct bytes g; int bank, patch; const uint8_t *t;
    /* entries (patch 5, bank 0) at 14 and (patch 36, bank 127) at 28, then the end (bank 0xff) at 12 */
    g.n = 0;
    put8(&g, 5); put8(&g, 0); put_le32(&g, 14);
    put8(&g, 36); put8(&g, 127); put_le32(&g, 28);
    put8(&g, 0xff); put8(&g, 0xff);
    put(&g, T1, 14); put(&g, T2, 14);
    check_long(pfa_gtl_count(g.d, g.n), 2, "gtl: two entries");
    check(pfa_gtl_find(g.d, g.n, 0, 5) == g.d + 14 && pfa_gtl_find(g.d, g.n, 127, 36) == g.d + 28, "gtl: find both", 0);
    check(pfa_gtl_find(g.d, g.n, 0, 6) == 0 && pfa_gtl_find(g.d, g.n, 5, 0) == 0, "gtl: absent (bank / patch not swapped)", 0);
    check(pfa_gtl_entry(g.d, g.n, 1, &bank, &patch, &t) && bank == 127 && patch == 36 && t[2] == 48, "gtl: entry 1", 0);
    g.d[2] = 200;                                           /* an offset past the end */
    check_long(pfa_gtl_count(g.d, g.n), -1, "gtl: a bad offset: malformed");
}

/* VOC fixture V: header; block 1 (time constant 156 = 10000 Hz, PCM 138 148 98 128); repeat 1 { block 2: 192 64 };
   silence 3 samples; block 9 (10000 Hz, 8-bit mono: 200 56); marker 1; block 1 (255); terminator */
static void make_voc(struct bytes *v)
{
    static const uint8_t pcm1[] = { 138, 148, 98, 128 }, pcm2[] = { 192, 64 }, pcm9[] = { 200, 56 };
    v->n = 0;
    put(v, "Creative Voice File\x1a", 20); put_le16(v, 26); put_le16(v, 0x010a); put_le16(v, 0x1129);
    put8(v, 1); put8(v, 6); put8(v, 0); put8(v, 0); put8(v, 156); put8(v, 0); put(v, pcm1, 4);
    put8(v, 6); put8(v, 2); put8(v, 0); put8(v, 0); put_le16(v, 1);
    put8(v, 2); put8(v, 2); put8(v, 0); put8(v, 0); put(v, pcm2, 2);
    put8(v, 7); put8(v, 0); put8(v, 0); put8(v, 0);
    put8(v, 3); put8(v, 3); put8(v, 0); put8(v, 0); put_le16(v, 2); put8(v, 156);
    put8(v, 9); put8(v, 14); put8(v, 0); put8(v, 0); put_le32(v, 10000); put8(v, 8); put8(v, 1); put_le16(v, 0); put_le32(v, 0); put(v, pcm9, 2);
    put8(v, 4); put8(v, 2); put8(v, 0); put8(v, 0); put_le16(v, 1);
    put8(v, 1); put8(v, 3); put8(v, 0); put8(v, 0); put8(v, 156); put8(v, 0); put8(v, 255);
    put8(v, 0);
}

static void test_voc_scan(void)
{
    static struct bytes v; struct pfa_voc_stats st;
    make_voc(&v);
    check(pfa_voc_scan(v.d, v.n, &st), "voc scan", 0);
    check(st.blocks[0] == 1 && st.blocks[1] == 2 && st.blocks[2] == 1 && st.blocks[3] == 1 && st.blocks[4] == 1
          && st.blocks[6] == 1 && st.blocks[7] == 1 && st.blocks[9] == 1 && st.unknown_blocks == 0, "voc scan: block counts", 0);
    check_long(st.pcm_bytes, 4 + 2 + 2 + 1, "voc scan: PCM bytes (blocks 1, 2, 9)");
    check_long(st.silence_samples, 3, "voc scan: silence 2 + 1 samples");
    check(st.rate_count == 1 && st.rates[0] == 10000 && st.packed == 0 && st.terminated && st.tail_bytes == 0,
          "voc scan: one rate 10000 Hz, unpacked, terminated", 0);
    check(!pfa_voc_scan("Creative Voice Fil", 18, &st), "voc scan: not a VOC file", 0);
}

/* ------------------------------------------------------------------ the mixer: exact samples */
static void render_frames(struct pfa *a, int16_t *out, int n) { pfa_render(a, out, (size_t)n); }

static void test_mixer(void)
{
    static struct bytes v; struct pfa_config c; struct pfa *a; int16_t out[2 * 64]; int k, ok;
    /* the source at 10000 Hz, the output at 20000 Hz: frame 2k = sample k, frame 2k + 1 = the mean of samples k,
       k + 1 (toward zero).  Samples x 256: block 1: 10 20 -30 0; the repeat body twice (count 1 = two passes):
       64 -64 64 -64; the silence: 0 0 0; block 9 skipped; the marker ends.  The last sample is held, then DONE. */
    static const int16_t want[23] = { 2560, 3840, 5120, -1280, -7680, -3840, 0, 8192, 16384, 0, -16384, 0, 16384,
                                      0, -16384, -8192, 0, 0, 0, 0, 0, 0, 0 };
    make_voc(&v);
    memset(&c, 0, sizeof c); c.rate = 20000; c.music = PFA_MUSIC_NONE;
    a = pfa_create(&c);
    check(pfa_voc_load(a, v.d, v.n, -1) == 1 && pfa_voc_status(a) == PFA_DAC_STOPPED, "mixer: loaded, STOPPED", 0);
    pfa_voc_start(a);
    check_long(pfa_voc_status(a), PFA_DAC_PLAYING, "mixer: started: PLAYING");
    render_frames(a, out, 22);
    for (ok = 1, k = 0; k < 22; k++) if (out[2 * k] != want[k] || out[2 * k + 1] != want[k]) { ok = 0; printf("  frame %d: %d %d, expected %d\n", k, out[2 * k], out[2 * k + 1], want[k]); }
    check(ok, "mixer: 22 frames exact, left = right (mono DAC)", 0);
    check_long(pfa_voc_status(a), PFA_DAC_PLAYING, "mixer: still PLAYING after the last sample's frames");
    render_frames(a, out, 1);
    check(out[0] == 0 && pfa_voc_status(a) == PFA_DAC_DONE, "mixer: then DONE", 0);
    pfa_voc_start(a);
    check_long(pfa_voc_status(a), PFA_DAC_DONE, "mixer: start ignored when DONE");

    /* stop after 3 frames, start again: the current block (block 1) from its beginning */
    pfa_voc_load(a, v.d, v.n, -1); pfa_voc_start(a); render_frames(a, out, 3);
    pfa_voc_stop(a);
    render_frames(a, out, 2);
    check(pfa_voc_status(a) == PFA_DAC_STOPPED && out[0] == 0 && out[2] == 0, "mixer: stopped: STOPPED, silent", 0);
    pfa_voc_start(a); render_frames(a, out, 2);
    check(out[0] == 2560 && out[2] == 3840, "mixer: start after stop restarts the block", 0);

    /* from marker 1: block 1 (255 -> 127 x 256), held one frame, DONE; marker 7: not found, DONE */
    check(pfa_voc_load(a, v.d, v.n, 1) == 1, "mixer: load from marker 1", 0);
    pfa_voc_start(a); render_frames(a, out, 3);
    check(out[0] == 32512 && out[2] == 32512 && out[4] == 0 && pfa_voc_status(a) == PFA_DAC_DONE, "mixer: marker 1: one sample", 0);
    check(pfa_voc_load(a, v.d, v.n, 7) == 0 && pfa_voc_status(a) == PFA_DAC_DONE, "mixer: marker 7 absent: DONE", 0);
    pfa_destroy(a);

    /* block 9 played when configured: after the silence 200 56 -> 18432 -18432 */
    c.voc_block9 = 1; a = pfa_create(&c);
    pfa_voc_load(a, v.d, v.n, -1); pfa_voc_start(a); render_frames(a, out, 26);
    check(out[2 * 22] == 18432 && out[2 * 23] == 0 && out[2 * 24] == -18432 && pfa_voc_status(a) == PFA_DAC_PLAYING,
          "mixer: block 9 when configured", 0);
    pfa_destroy(a);

    /* stereo law (DMASOUND set_volume): left = v * pan_graph[pan] * vol / 16129, right with pan_graph[127 - pan]
       (pan_graph: 0, 2, ..., 124 for 0..62, then 127): pan 64: 127 and 127, both 2560; pan 40: left
       2560 * 80 * 127 / 16129 = 1612, right 2560; pan 127: left only; volume 64: 2560 * 127 * 64 / 16129 = 1290 */
    c.voc_block9 = 0; c.digital_stereo = 1; a = pfa_create(&c);
    pfa_voc_load(a, v.d, v.n, -1); pfa_voc_start(a); render_frames(a, out, 1);
    check(out[0] == 2560 && out[1] == 2560, "mixer: stereo, default pan 64: 2560 / 2560", 0);
    pfa_voc_set_pan(a, 40); pfa_voc_load(a, v.d, v.n, -1); pfa_voc_start(a); render_frames(a, out, 1);
    check(out[0] == 1612 && out[1] == 2560, "mixer: pan 40: 1612 / 2560", 0);
    pfa_voc_set_pan(a, 127); pfa_voc_load(a, v.d, v.n, -1); pfa_voc_start(a); render_frames(a, out, 1);
    check(out[0] == 2560 && out[1] == 0, "mixer: pan 127: left only (AIL's direction)", 0);
    pfa_voc_set_volume(a, 64); pfa_voc_load(a, v.d, v.n, -1); pfa_voc_start(a); render_frames(a, out, 1);
    check(out[0] == 1290 && out[1] == 0, "mixer: volume 64: 1290", 0);
    pfa_destroy(a);
}

/* ------------------------------------------------------------------ the sequencer: the messages it sends */
static void test_sequencer(void)
{
    static struct bytes x; struct seqdef d = { 0, 0, 0, 0, S1, sizeof S1 };
    struct pfa_trace tr; struct pfa *a; int h, k;
    memset(&tr, 0, sizeof tr); tr.midi = on_midi; tr.seq_event = on_event;
    make_xmidi(&x, &d, 1);
    a = make(PFA_MUSIC_NONE, 44100, 0);
    h = pfa_seq_register(a, x.d, x.n, 0);
    check_long(h, 0, "seq: the first handle is 0");
    check_long(pfa_seq_status(a, h), PFA_SEQ_STOPPED, "seq: registered: STOPPED");
    pfa_set_trace(a, &tr); log_reset();
    pfa_seq_start(a, h);
    for (k = 0; k < 10; k++) pfa_service(a);
    /* service 1: the first interval: program, volume, key 60 (queue entry 0, off 3 intervals later) and the delay 2;
       services 2, 3 count it down; service 3: key 64 (entry 1), FOR (count 2, at offset 14), key 67 (entry 2), delay 1;
       service 4: the queue first: 60 (3 intervals), 64 and 67 (1 interval) off; then NEXT: count 2 -> 1, back to the
       FOR: key 67 again (entry 0), delay 1; service 5: 67 off; NEXT: 1 -> 0, the loop ends; delay 3;
       service 8: the end event (offset 26, 29 after it) */
    check_log("t=1 c1 05 00\nt=1 b1 07 64\nt=1 91 3c 64\nt=3 91 40 5a\nt=3 91 43 50\nt=4 81 3c 00\nt=4 81 40 00\n"
              "t=4 81 43 00\nt=4 h=0 loop 14\nt=4 91 43 50\nt=5 81 43 00\nt=8 h=0 end 29\n", "seq: S1 message log");
    check_long(pfa_seq_status(a, h), PFA_SEQ_DONE, "seq: S1 DONE after the end event");

    /* tempo 50 %: the DDA gives one interval every second service: interval i at service 2i, the end (interval 8) at 16 */
    log_reset(); pfa_seq_start(a, h); pfa_seq_set_tempo(a, h, 50, 0);
    for (k = 0; k < 20; k++) pfa_service(a);
    check(strncmp(logbuf, "t=12 c1 05 00\n", 14) == 0 && strstr(logbuf, "t=26 h=0 end 29\n") != 0,
          "seq: tempo 50 %: first interval at service 10 + 2, the end at 10 + 16", 0);
    if (!(strncmp(logbuf, "t=12 c1 05 00\n", 14) == 0)) printf("%s", logbuf);
    check_long(pfa_seq_tempo(a, h), 50, "seq: tempo reads 50");

    /* release while playing: deferred to the end, then the handle is free again */
    pfa_seq_start(a, h); pfa_seq_release(a, h);
    check_long(pfa_seq_status(a, h), PFA_SEQ_PLAYING, "seq: released while playing: still PLAYING");
    for (k = 0; k < 10; k++) pfa_service(a);
    check(pfa_seq_status(a, h) == PFA_SEQ_STOPPED && pfa_seq_volume(a, h) == -1 && pfa_seq_register(a, x.d, x.n, 0) == 0,
          "seq: released at the end: handle 0 free (status STOPPED, volume -1), registered again", 0);
    pfa_destroy(a);
}

static void test_volume_ramp(void)
{
    static struct bytes x;
    static const uint8_t S3[] = { 0xb1, 0x07, 0x64, 0x7f, 0x7f, 0x7f, 0xff, 0x2f, 0x00 };
    struct seqdef d = { 0, 0, 0, 0, S3, sizeof S3 }; struct pfa_trace tr; struct pfa *a; int h, k;
    memset(&tr, 0, sizeof tr); tr.midi = on_midi;
    make_xmidi(&x, &d, 1);
    a = make(PFA_MUSIC_NONE, 44100, &tr);
    h = pfa_seq_register(a, x.d, x.n, 0);
    log_reset();
    pfa_seq_start(a, h); pfa_service(a);
    pfa_seq_set_volume(a, h, 50, 0);                        /* at once: 100 x 50 % = 50 (0x32) */
    pfa_seq_set_volume(a, h, 100, 1000);                    /* a ramp: period 10 x 1000 / 50 = 200 units of 100 us,
                                                               83 per service: steps at services 4 (249), 6 (215),
                                                               9 (264): 51, 52, 53 percent of 100 */
    for (k = 2; k <= 9; k++) pfa_service(a);
    check_log("t=1 b1 07 64\nt=1 b1 07 32\nt=4 b1 07 33\nt=6 b1 07 34\nt=9 b1 07 35\n", "ramp: volume 50 -> 100 over 1 s");
    check_long(pfa_seq_volume(a, h), 53, "ramp: 53 % after 9 services");
    for (k = 0; k < 120; k++) pfa_service(a);               /* 50 steps of 200 / 83 services: 121 services in all */
    check_long(pfa_seq_volume(a, h), 100, "ramp: 100 % after 1 s more");
    pfa_destroy(a);
}

static void test_stop_resume(void)
{
    static struct bytes x;
    static const uint8_t S4[] = { 0xc1, 0x05, 0xb1, 0x07, 0x64, 0xb1, 0x40, 0x7f, 0x91, 0x3c, 0x64, 0x81, 0x00, 0x10, 0xff, 0x2f, 0x00 };
    struct seqdef d = { 0, 0, 0, 0, S4, sizeof S4 }; struct pfa_trace tr; struct pfa *a; int h, k;
    memset(&tr, 0, sizeof tr); tr.midi = on_midi;
    make_xmidi(&x, &d, 1);
    a = make(PFA_MUSIC_NONE, 44100, &tr);
    h = pfa_seq_register(a, x.d, x.n, 0);
    log_reset();
    pfa_seq_start(a, h); pfa_service(a);                    /* program, volume, sustain on, key 60 for 128 intervals */
    pfa_seq_stop(a, h);                                     /* the queue: key 60 off; reset_sequence: sustain (logged
                                                               127 >= 64) off on the logical channel */
    pfa_seq_resume(a, h);                                   /* restore_sequence: the logged controllers in AIL's order
                                                               (volume, ..., sustain), then the program */
    check_log("t=1 c1 05 00\nt=1 b1 07 64\nt=1 b1 40 7f\nt=1 91 3c 64\nt=1 81 3c 00\nt=1 b1 40 00\nt=1 b1 07 64\n"
              "t=1 b1 40 7f\nt=1 c1 05 00\n", "stop / resume log");
    check_long(pfa_seq_status(a, h), PFA_SEQ_PLAYING, "resumed: PLAYING");
    log_reset();
    for (k = 2; k <= 17; k++) pfa_service(a);               /* the delay 16 counted from service 1: the end at 17,
                                                               and sustain off again (reset_sequence) */
    check_log("t=17 b1 40 00\n", "the end after resume: sustain off");
    check_long(pfa_seq_status(a, h), PFA_SEQ_DONE, "DONE at service 17");
    pfa_destroy(a);
}

static void test_branch(void)
{
    static struct bytes x;
    static const uint8_t S6[] = { 0x91, 0x30, 0x64, 0x05, 0x7f, 0x91, 0x50, 0x64, 0x02, 0x7f, 0xff, 0x2f, 0x00 };
    static const uint8_t R6[] = { 1, 0, 7, 0, 5, 0, 0, 0 };    /* one branch point: marker 7 -> offset 5 */
    struct seqdef d = { 0, 0, R6, sizeof R6, S6, sizeof S6 }; struct pfa_trace tr; struct pfa *a; int h;
    memset(&tr, 0, sizeof tr); tr.midi = on_midi; tr.seq_event = on_event;
    make_xmidi(&x, &d, 1);
    a = make(PFA_MUSIC_NONE, 44100, &tr);
    h = pfa_seq_register(a, x.d, x.n, 0);
    log_reset();
    pfa_seq_start(a, h); pfa_service(a);                    /* key 48, then a delay of 127 */
    pfa_seq_branch(a, h, 3);                                /* no marker 3: nothing */
    pfa_seq_branch(a, h, 7);                                /* the queue flushed, the events from offset 5 */
    pfa_service(a);
    check_log("t=1 91 30 64\nt=1 81 30 00\nt=1 h=0 branch 5\nt=2 91 50 64\n", "branch to marker 7");
    pfa_destroy(a);
}

static void test_lock(void)
{
    struct pfa_trace tr; struct pfa *a;
    memset(&tr, 0, sizeof tr); tr.midi = on_midi;
    a = make(PFA_MUSIC_NONE, 44100, 0);
    pfa_set_trace(a, &tr); log_reset();
    /* lock_channel: the highest channel of 2..9 with the fewest notes: 9 (index 8), then 8; each gets sustain off */
    check_long(pfa_lock_channel(a), 9, "lock: first channel 9");
    check_long(pfa_lock_channel(a), 8, "lock: then 8");
    /* release_channel 9: sustain off, all notes off, then the controllers and program / pitch as init_driver left
       them for channel index 8: volume 127, modulation 0, pan 64, expression 127, sustain 0, bank 0, lock 0,
       protect 0, voice protect 0, program 122 (prg_default), pitch 0x4000 */
    pfa_release_channel(a, 9);
    check_log("t=0 b8 40 00\nt=0 b7 40 00\nt=0 b8 40 00\nt=0 b8 7b 00\nt=0 b8 07 7f\nt=0 b8 01 00\nt=0 b8 0a 40\n"
              "t=0 b8 0b 7f\nt=0 b8 40 00\nt=0 b8 72 00\nt=0 b8 6e 00\nt=0 b8 6f 00\nt=0 b8 70 00\nt=0 c8 7a 00\n"
              "t=0 e8 00 40\n", "lock / release log");
    pfa_destroy(a);
}

static void test_timbres(void)
{
    static struct bytes x; struct seqdef d = { TIMB_A, sizeof TIMB_A, 0, 0, E1, sizeof E1 };
    struct pfa *a; int h, k; uint8_t t[14];
    make_xmidi(&x, &d, 1);
    a = make(PFA_MUSIC_OPL2, 44100, 0);
    h = pfa_seq_register(a, x.d, x.n, 0);
    check_long((long)pfa_timbre_request(a, h), 0x0005, "timbres: first request bank 0 patch 5");
    pfa_timbre_install(a, 0, 5, T1);
    check_long((long)pfa_timbre_request(a, h), 0x7f24, "timbres: then bank 127 patch 36");
    pfa_timbre_install(a, 127, 36, T2);
    check_long((long)pfa_timbre_request(a, h), 0xffff, "timbres: then none");
    check(pfa_timbre_status(a, 0, 5) == 1 && pfa_timbre_status(a, 127, 36) == 15 && pfa_timbre_status(a, 1, 1) == 0,
          "timbres: cache offsets + 1: 1 and 15", 0);
    pfa_destroy(a);
    /* the cache holds 192 timbres: the 193rd evicts the least recently used unprotected one */
    a = make(PFA_MUSIC_OPL2, 44100, 0);
    memcpy(t, T1, 14);
    for (k = 0; k < 192; k++) pfa_timbre_install(a, 2, k, t);
    check(pfa_timbre_status(a, 2, 0) == 1 && pfa_timbre_status(a, 2, 191) == 191 * 14 + 1, "timbres: 192 resident", 0);
    pfa_timbre_protect(a, 2, 1, 1);
    pfa_timbre_install(a, 3, 0, t);                         /* evicts (2, 0): the oldest */
    pfa_timbre_install(a, 3, 1, t);                         /* (2, 1) protected: evicts (2, 2) */
    check(pfa_timbre_status(a, 2, 0) == 0 && pfa_timbre_status(a, 2, 1) != 0 && pfa_timbre_status(a, 2, 2) == 0
          && pfa_timbre_status(a, 3, 0) != 0 && pfa_timbre_status(a, 3, 1) != 0, "timbres: LRU eviction, protection", 0);
    check_long(pfa_timbre_status(a, 2, 1), 1, "timbres: (2, 1) moved down to offset 0 when (2, 0) left");
    pfa_destroy(a);
}

/* ------------------------------------------------------------------ the FM model: register writes */
static void test_opl_writes(void)
{
    struct pfa_trace tr; struct pfa *a; const char *p;
    memset(&tr, 0, sizeof tr); tr.opl_write = on_opl;
    log_reset(); n_writes = 0;
    a = make(PFA_MUSIC_OPL2, 44100, &tr);
    /* reset_synth: registers 01..f5 once each (array0_init); init_driver's defaults touch no voice */
    check_long(n_writes, 245, "opl2 init: 245 register writes");
    check(strncmp(logbuf, "001=20\n002=00\n003=00\n004=60\n", 28) == 0 && strstr(logbuf, "020=01\n") && strstr(logbuf, "040=3f\n")
          && strstr(logbuf, "060=ff\n") && strstr(logbuf, "080=0f\n") && strstr(logbuf, "0bd=c0\n") && strstr(logbuf, "0f5=00\n"),
          "opl2 init: wave select on, timers masked, multiplier 1, silent, fast envelopes, AM / vibrato depth", 0);
    pfa_timbre_install(a, 0, 5, T1);
    pfa_send_cv(a, 0xc1, 5, 0);                             /* channel 2: program 5 = T1 */
    log_reset();
    pfa_send_cv(a, 0x91, 60, 127);
    /* slot 0, voice 0 (operators 0 and 3); velocity 127 -> vel_graph 127; level (127 x 127) -> 127:
       20: multiplier 1 | AM/VIB/EG/KSR 0x20 = 21; 23: 01;  40: modulator not scaled (FM): ~48 & 3f = 0f | KSL 80 = 8f;
       43: carrier 63 x 127 / 127 = 63 -> 00;  60/63/80/83: the envelopes;  e3 carrier wave 00, e0 modulator 01;
       c0: feedback 5, FM: 0a;  key 60 - 12 = 48: octave 4, half-tone 0: F-number 0x2b2 (261.7 Hz) block 3 + KON:
       a0 = b2, b0 = 0e | 20 = 2e */
    check_log("020=21\n023=01\n040=8f\n043=00\n060=f2\n063=f4\n080=74\n083=56\n0e3=00\n0e0=01\n0c0=0a\n0a0=b2\n0b0=2e\n",
              "opl2: note on, key 60, T1");
    log_reset();
    pfa_send_cv(a, 0x81, 60, 0);                            /* key off: b0 with KON cleared */
    check_log("0b0=0e\n", "opl2: note off");
    pfa_send_cv(a, 0xe1, 0x00, 0x60);                       /* pitch wheel 0x3000: +0x1000 = +6 semitones */
    log_reset();
    pfa_send_cv(a, 0x91, 60, 64);
    /* circular voice assignment: voice 1 (operators 1, 4); velocity 64 -> vel_graph[8] = 106: level 106, carrier
       63 x 106 / 127 = 52 -> 0b; key 60 + 6: half-tone 6 of octave 4: F-number 0x3cf (369.8 Hz) block 3 */
    check_log("021=21\n024=01\n041=8f\n044=0b\n061=f2\n064=f4\n081=74\n084=56\n0e4=00\n0e1=01\n0c1=0a\n0a1=cf\n0b1=2f\n",
              "opl2: second note: voice 1, pitch wheel +6, velocity 64");
    log_reset();
    pfa_send_cv(a, 0xb1, 7, 64);                            /* volume 64 on the channel: the playing slot's levels */
    /* level: 64 x 127 x 2 >> 8 = 63 -> 64; 64 x 106 x 2 >> 8 = 53 -> 54; carrier 63 x 54 / 127 = 26 -> 3f - 26 = 25 */
    check_log("041=8f\n044=25\n", "opl2: volume 64 rescales the carrier");
    pfa_destroy(a);

    log_reset(); n_writes = 0;
    a = make(PFA_MUSIC_OPL3, 44100, &tr);
    p = logbuf;
    check(n_writes == 2 + 245 + 245 && strncmp(p, "105=01\n104=00\n001=20\n", 21) == 0 && strstr(p, "105=01\n") == p
          && strstr(p, "1bd=00\n") && strstr(p, "0bd=c0\n"), "opl3 init: NEW on, 2-op mode, both arrays", 0);
    pfa_timbre_install(a, 0, 5, T1);
    pfa_send_cv(a, 0xc1, 5, 0);
    pfa_send_cv(a, 0xb1, 10, 20);                           /* pan 20 <= 27: right only (C0 bit 5) */
    log_reset();
    pfa_send_cv(a, 0x91, 60, 127);
    check(strstr(logbuf, "0c0=2a\n") != 0, "opl3: pan 20: c0 = 0a | 30 & ef = 2a (right)", 0);
    pfa_send_cv(a, 0xb1, 10, 110);                          /* >= 100: left only (bit 4): c0 = 1a */
    check(strstr(logbuf, "0c0=1a\n") != 0, "opl3: pan 110: c0 = 1a (left)", 0);
    pfa_destroy(a);
}

/* voice stealing: 9 notes of channel 2 hold the 9 voices of an OPL2; a note of channel 3 gets a slot without a voice;
   update_priority: its priority 32767 - 0 (voices of its channel) is above the voiced slots' 32767 - 9, so the
   lowest voiced slot (the last of equals: slot 8, voice 8) is released (key off, b8) and its voice re-assigned */
static void test_stealing(void)
{
    struct pfa_trace tr; struct pfa *a; int k; long before;
    memset(&tr, 0, sizeof tr); tr.opl_write = on_opl;
    a = make(PFA_MUSIC_OPL2, 44100, 0);
    pfa_timbre_install(a, 0, 5, T1);
    pfa_send_cv(a, 0xc1, 5, 0); pfa_send_cv(a, 0xc2, 5, 0);
    for (k = 0; k < 9; k++) pfa_send_cv(a, 0x91, 40 + k, 100);
    pfa_set_trace(a, &tr); log_reset(); n_writes = 0;
    pfa_send_cv(a, 0x92, 70, 100);
    before = n_writes;
    check(before > 0 && strstr(logbuf, "0b8=") != 0, "stealing: a note of an emptier channel takes voice 8", 0);
    if (!(before > 0)) printf("%s", logbuf);
    pfa_destroy(a);
}

/* ------------------------------------------------------------------ PCM: determinism and rates */
static uint64_t render_song(int music, unsigned rate, double seconds, double *rms, uint32_t *services)
{
    static struct bytes x; static int16_t buf[2 * 4800];
    struct seqdef d = { TIMB_A, sizeof TIMB_A, 0, 0, S1, sizeof S1 };
    struct pfa *a; int h; uint64_t hash = 0xcbf29ce484222325ull; size_t left = (size_t)(seconds * rate); double e = 0; size_t n0 = left;
    make_xmidi(&x, &d, 1);
    a = make(music, rate, 0);
    h = pfa_seq_register(a, x.d, x.n, 0);
    pfa_timbre_install(a, 0, 5, T1); pfa_timbre_install(a, 127, 36, T2);
    pfa_seq_set_tempo(a, h, 25, 0);                         /* slow: S1 lasts 32 services = 0.27 s */
    pfa_seq_start(a, h);
    while (left) {
        size_t n = left < 4800 ? left : 4800, k;
        pfa_render(a, buf, n);
        hash = fnv(hash, buf, 2 * n);
        for (k = 0; k < 2 * n; k++) e += (double)buf[k] * buf[k];
        left -= n;
    }
    *rms = e / (2.0 * (double)n0);
    *services = pfa_service_count(a);
    pfa_destroy(a);
    return hash;
}

static void test_pcm(void)
{
    double e1, e2, e3, e4; uint32_t s1, s2, s3, s4; uint64_t h1, h2, h3, h4;
    h1 = render_song(PFA_MUSIC_OPL2, 44100, 1.0, &e1, &s1);
    h2 = render_song(PFA_MUSIC_OPL2, 44100, 1.0, &e2, &s2);
    check(h1 == h2 && e1 > 1e4, "pcm: OPL2 44100 Hz twice: the same hash, not silent", 0);
    printf("hash opl2 44100 %016llx\n", (unsigned long long)h1);
    h3 = render_song(PFA_MUSIC_OPL2, 22050, 1.0, &e3, &s3);
    h4 = render_song(PFA_MUSIC_OPL2, 48000, 1.0, &e4, &s4);
    check(s1 == 120 && s3 == 120 && s4 == 120, "pcm: 1 s = 120 services at 44100, 22050, 48000 Hz", 0);
    check(e3 > e1 * 0.8 && e3 < e1 * 1.25 && e4 > e1 * 0.8 && e4 < e1 * 1.25, "pcm: the same energy (+-25 %) at 22050 and 48000 Hz", 0);
    printf("hash opl2 22050 %016llx\nhash opl2 48000 %016llx\n", (unsigned long long)h3, (unsigned long long)h4);
    h2 = render_song(PFA_MUSIC_OPL3, 44100, 1.0, &e2, &s2);
    check(e2 > e1 * 0.5 && e2 < e1 * 2.0, "pcm: OPL3 about as loud as OPL2 (factor 2 in energy)", 0);
    printf("hash opl3 44100 %016llx\n", (unsigned long long)h2);
    h2 = render_song(PFA_MUSIC_NONE, 44100, 1.0, &e2, &s2);
    check(e2 == 0 && s2 == 120, "pcm: no music device: silence, the sequence still runs", 0);
}

int main(void)
{
    test_parsers();
    test_gtl();
    test_voc_scan();
    test_mixer();
    test_sequencer();
    test_volume_ramp();
    test_stop_resume();
    test_branch();
    test_lock();
    test_timbres();
    test_opl_writes();
    test_stealing();
    test_pcm();
    printf("t_audio: %d checks, %d failed\n", n_checks, n_failed);
    return n_failed ? 1 : 0;
}
