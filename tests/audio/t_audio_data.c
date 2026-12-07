/* t_audio_data.c - the game-data test of the portable audio engine (lane 5.D): every music sequence and every sample
   the game ships, through the parsers, the sequencer, the FM model and the digital channel.  Run by tests/audio/run.py
   only when the game data is there (GAMEDIR; RES10, the speech, from the CD image GAMEISO, read in place):
     t_audio_data GAMEDIR [ISO OFFSET SIZE]
   Inputs (read-only, never copied): RES5 (type 3 resources: u32 length + XMIDI; entries below INIT's alternative
   music offset are the FM songs, the rest the MT-32 / General MIDI ones), SAMPLE.AD (the timbre library), RES6
   (effects) and RES10 (speech) (type 4: u32 length + VOC), INIT (the offset).
   The intrinsic checks (exit status 1, a FAIL line): every file parses; every sequence has its end event, holds no
   unsupported event, reaches its end or an endless loop within 30 minutes, finds its timbres (FM songs); the FM
   songs render 6 s on OPL2 and OPL3 with no saturated sample; every sample's chain is terminated, has no unknown /
   packed block, and plays to DONE in the number of frames its blocks give.  The report (counts, lengths, hashes)
   is compared by run.py with the local golden tests/expected-local/audio/gamedata.txt, never committed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pfa.h"

static int failed;
static void fail(const char *what, int e, int s) { failed++; printf("FAIL %s (entry %d, %d)\n", what, e, s); }

static unsigned char *slurp(const char *path, long off, long *n)
{
    FILE *f = fopen(path, "rb"); unsigned char *b;
    if (!f) { printf("FAIL cannot open %s\n", path); exit(2); }
    if (off < 0) { fseek(f, 0, SEEK_END); *n = ftell(f); off = 0; }
    fseek(f, off, SEEK_SET);
    b = malloc((size_t)*n + 1);
    if (!b || fread(b, 1, (size_t)*n, f) != (size_t)*n) { printf("FAIL cannot read %s\n", path); exit(2); }
    fclose(f);
    return b;
}
static uint32_t le32(const unsigned char *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

/* resource n of a RES file (A.4: "EH", type, u16 header length, header, then u32 length + data): the data */
static int res_entry(const unsigned char *r, long size, int n, int type, const unsigned char **data, long *len)
{
    uint32_t count = le32(r), o, hl;
    if ((uint32_t)n >= count) return 0;
    o = le32(r + 4 + 4 * n);
    if (o + 9 > (uint32_t)size || r[o] != 'E' || r[o + 1] != 'H' || r[o + 2] != type) return 0;
    hl = r[o + 3] | (uint32_t)r[o + 4] << 8;
    *len = (long)le32(r + o + 5 + hl);
    *data = r + o + 9 + hl;
    return *len >= 0 && o + 9 + hl + (uint32_t)*len <= (uint32_t)size;
}

static uint64_t fnv(uint64_t h, const int16_t *p, size_t n)
{
    size_t k;
    for (k = 0; k < n; k++) { h = (h ^ (uint8_t)(p[k] & 0xff)) * 0x100000001b3ull; h = (h ^ (uint8_t)((uint16_t)p[k] >> 8)) * 0x100000001b3ull; }
    return h;
}

/* the sequencer to its end or an endless loop: the "loop" events name the FOR event jumped to; count 0 = for ever */
struct run { const struct pfa_xmidi_seq *x; int endless, ended; };
static void on_event(void *u, uint32_t t, int h, const char *what, long v)
{
    struct run *r = u; (void)t; (void)h;
    if (strcmp(what, "end") == 0) r->ended = 1;
    else if (strcmp(what, "overrun") == 0) r->ended = 2;
    else if (strcmp(what, "loop") == 0 && (size_t)v + 2 < r->x->evnt_size && r->x->evnt[v + 2] == 0) r->endless = 1;
}

static long tot_ev[PFA_EV_KINDS], tot_ctl[128], tot_meta[128], tot_chan[16], tot_unsup, tot_past, max_dur, n_seq;
static long n_end, n_loop, n_ignored;

static int load_timbres(struct pfa *a, int h, const unsigned char *lib, long libn, int *missing)
{
    unsigned q; int n = 0;
    *missing = 0;
    while ((q = pfa_timbre_request(a, h)) != 0xffff) {      /* snd_music_load_song: stops at the first missing one */
        const uint8_t *t = pfa_gtl_find(lib, (size_t)libn, (int)(q >> 8), (int)(q & 0xff));
        if (!t) { *missing = 1; break; }
        pfa_timbre_install(a, (int)(q >> 8), (int)(q & 0xff), t);
        n++;
    }
    return n;
}

static uint64_t render(int music, const unsigned char *x, long xn, int s, const unsigned char *lib, long libn,
                       int *peak, long *sat)
{
    enum { RATE = 22050, SECONDS = 6 };
    static int16_t buf[2 * RATE];
    struct pfa_config c; struct pfa *a; int h, k, miss; uint64_t hash = 0xcbf29ce484222325ull; size_t i;
    memset(&c, 0, sizeof c); c.rate = RATE; c.music = music;
    a = pfa_create(&c);
    h = pfa_seq_register(a, x, (size_t)xn, s);
    load_timbres(a, h, lib, libn, &miss);
    pfa_seq_set_volume(a, h, 100, 0); pfa_seq_set_tempo(a, h, 100, 0); pfa_seq_start(a, h);
    *peak = 0; *sat = 0;
    for (k = 0; k < SECONDS; k++) {
        pfa_render(a, buf, RATE);
        hash = fnv(hash, buf, 2 * RATE);
        for (i = 0; i < 2 * RATE; i++) {
            int v = buf[i] < 0 ? -buf[i] : buf[i];
            if (v > *peak) *peak = v;
            if (buf[i] == 32767 || buf[i] == -32768) (*sat)++;
        }
    }
    pfa_destroy(a);
    return hash;
}

static void music(const unsigned char *r, long rn, const unsigned char *lib, long libn, int alt)
{
    int e, s, count = (int)le32(r);
    for (e = 0; e < count; e++) {
        const unsigned char *x; long xn; int n;
        if (!res_entry(r, rn, e, 3, &x, &xn)) { fail("music resource unreadable", e, 0); continue; }
        n = pfa_xmidi_count(x, (size_t)xn);
        if (n <= 0) { fail("not XMIDI", e, 0); continue; }
        for (s = 0; s < n; s++) {
            struct pfa_xmidi_seq q; struct pfa_xmidi_stats st; struct run rr; struct pfa_trace tr; struct pfa_config c;
            struct pfa *a; int h, k, ninst = 0, miss = 0, fm = e < alt, peak2 = 0, peak3 = 0; long sat2 = 0, sat3 = 0;
            uint64_t h2 = 0, h3 = 0; uint32_t svc; long ignored;
            n_seq++;
            if (!pfa_xmidi_find(x, (size_t)xn, s, &q) || !pfa_xmidi_scan(&q, &st)) { fail("sequence malformed", e, s); continue; }
            if (!st.ended) fail("no end event", e, s);
            if (st.unsupported) fail("unsupported events", e, s);
            for (k = 0; k < PFA_EV_KINDS; k++) tot_ev[k] += st.events[k];
            for (k = 0; k < 128; k++) { tot_ctl[k] += st.control[k]; tot_meta[k] += st.meta[k]; }
            for (k = 0; k < 16; k++) tot_chan[k] += st.notes_chan[k];
            tot_unsup += st.unsupported; tot_past += st.notes_past_end;
            if (st.max_duration > max_dur) max_dur = st.max_duration;
            /* what an AIL FM driver drops: pressure, sysex, notes outside channels 2..10, the controllers it
               neither logs nor interprets, meta events other than end / tempo / time signature */
            ignored = st.events[PFA_EV_PRESSURE] + st.events[PFA_EV_CHANPRESS] + st.events[PFA_EV_SYSEX] + st.notes_chan[0];
            for (k = 10; k < 16; k++) ignored += st.notes_chan[k];
            for (k = 0; k < 128; k++) {
                if (k != 1 && k != 7 && k != 10 && k != 11 && k != 64 && (k < 110 || k > 121) && k != 123) ignored += st.control[k];
                if (k != 0x2f && k != 0x51 && k != 0x58) ignored += st.meta[k];
            }
            n_ignored += ignored;
            /* the sequencer alone, to the end or the endless loop */
            memset(&rr, 0, sizeof rr); rr.x = &q;
            memset(&tr, 0, sizeof tr); tr.user = &rr; tr.seq_event = on_event;
            memset(&c, 0, sizeof c); c.rate = 44100; c.music = PFA_MUSIC_NONE; c.trace = &tr;
            a = pfa_create(&c);
            h = pfa_seq_register(a, x, (size_t)xn, s);
            if (fm) ninst = load_timbres(a, h, lib, libn, &miss);
            pfa_seq_start(a, h);
            while (!rr.ended && !rr.endless && pfa_service_count(a) < 120u * 1800u) pfa_service(a);
            svc = pfa_service_count(a);
            pfa_destroy(a);
            if (rr.ended == 2) fail("ran off its events", e, s);
            if (!rr.ended && !rr.endless) fail("neither end nor loop in 30 minutes", e, s);
            if (rr.ended) n_end++; else n_loop++;
            if (fm && miss) fail("a timbre missing from SAMPLE.AD", e, s);
            if (fm) {
                h2 = render(PFA_MUSIC_OPL2, x, xn, s, lib, libn, &peak2, &sat2);
                h3 = render(PFA_MUSIC_OPL3, x, xn, s, lib, libn, &peak3, &sat3);
                if (sat2 || sat3) fail("saturated samples", e, s);
            }
            printf("music %2d.%d %s notes %5ld ctl %5ld prg %3ld pitch %4ld press %5ld meta %3ld ignored %5ld intervals %6ld "
                   "longest %5ld past-end %ld %s at %6lu timbres %2d", e, s, fm ? "fm " : "alt", st.events[PFA_EV_NOTE],
                   st.events[PFA_EV_CONTROL], st.events[PFA_EV_PROGRAM], st.events[PFA_EV_PITCH],
                   st.events[PFA_EV_CHANPRESS] + st.events[PFA_EV_PRESSURE], st.events[PFA_EV_META], ignored, st.intervals,
                   st.max_duration, st.notes_past_end, rr.ended ? "end " : "loop", (unsigned long)svc, ninst);
            if (fm) printf(" opl2 %016llx peak %5d opl3 %016llx peak %5d", (unsigned long long)h2, peak2, (unsigned long long)h3, peak3);
            printf("\n");
        }
    }
}

static long voc_blocks[10], voc_n, voc_pcm, voc_frames, voc_tail, voc_rates[8], voc_rate_hz[8], voc_nrates;

static void samples(const char *name, const unsigned char *r, long rn)
{
    enum { RATE = 22050, CHUNK = 256 };
    int e, k, count = (int)le32(r);
    static int16_t buf[2 * CHUNK];
    for (e = 0; e < count; e++) {
        const unsigned char *v; long vn, frames = 0, want, src; struct pfa_voc_stats st; struct pfa_config c; struct pfa *a;
        uint64_t hash = 0xcbf29ce484222325ull; int peak = 0;
        if (!res_entry(r, rn, e, 4, &v, &vn)) { fail("sample resource unreadable", e, 0); continue; }
        voc_n++;
        if (!pfa_voc_scan(v, (size_t)vn, &st)) { fail("not a VOC file", e, 0); continue; }
        if (!st.terminated) fail("VOC chain not terminated", e, 0);
        if (st.unknown_blocks || st.packed || st.blocks[6] || st.blocks[7] || st.blocks[8] || st.rate_count > 1)
            fail("VOC: unknown, packed, repeat or extended blocks, or two rates (not checked here)", e, 0);
        for (k = 0; k < 10; k++) voc_blocks[k] += st.blocks[k];
        voc_pcm += st.pcm_bytes; voc_tail += st.tail_bytes;
        for (k = 0; k < st.rate_count && k < 4; k++) {
            int j;
            for (j = 0; j < voc_nrates && voc_rate_hz[j] != st.rates[k]; j++) ;
            if (j == voc_nrates && voc_nrates < 8) voc_rate_hz[voc_nrates++] = st.rates[k];
            if (j < 8) voc_rates[j]++;
        }
        memset(&c, 0, sizeof c); c.rate = RATE; c.music = PFA_MUSIC_NONE;
        a = pfa_create(&c);
        if (pfa_voc_load(a, v, (size_t)vn, -1) != 1) fail("VOC load", e, 0);
        pfa_voc_start(a);
        while (pfa_voc_status(a) == PFA_DAC_PLAYING && frames < (long)RATE * 600) {
            int i;
            pfa_render(a, buf, CHUNK);
            for (i = 0; i < 2 * CHUNK; i++) { int x = buf[i] < 0 ? -buf[i] : buf[i]; if (x > peak) peak = x; }
            hash = fnv(hash, buf, 2 * CHUNK);
            frames += CHUNK;
        }
        pfa_destroy(a);
        /* the source samples the drivers play: blocks 1 and 2 and the silences; a block 9 is skipped (its file
           plays nothing); at one rate, the frames at 22050 Hz are src x 22050 x (256 - tc) / 10^6, DONE within the
           chunk after them */
        src = st.blocks[9] ? st.silence_samples : st.pcm_bytes + st.silence_samples;
        {                                                   /* the exact rate: the first voice block's time constant */
            unsigned at = v[20] | (unsigned)v[21] << 8;
            int tc = at + 5 < (unsigned long)vn && v[at] == 1 ? v[at + 4] : -1;
            want = tc >= 0 ? (long)((double)src * RATE * (256 - tc) / 1e6) : 0;
            if (tc < 0 && src) fail("VOC: no voice block first", e, 0);
        }
        if (frames < want || frames > want + CHUNK + 2) { printf("  frames %ld, expected %ld\n", frames, want); fail("VOC playing time", e, 0); }
        voc_frames += want;
        printf("%s %3d bytes %7ld blocks", name, e, vn);
        for (k = 0; k < 10; k++) if (st.blocks[k]) printf(" %d:%ld", k, st.blocks[k]);
        printf(" rate %5ld pcm %7ld tail %ld frames %8ld peak %5d hash %016llx\n", st.rate_count ? st.rates[0] : 0,
               st.pcm_bytes, st.tail_bytes, want, peak, (unsigned long long)hash);
    }
}

int main(int argc, char **argv)
{
    char path[4096]; long rn, tn, in; unsigned char *r, *lib, *init; int alt, k;
    if (argc != 2 && argc != 5) { fprintf(stderr, "usage: t_audio_data GAMEDIR [ISO OFFSET SIZE]\n"); return 2; }
    sprintf(path, "%.4000s/INIT", argv[1]); init = slurp(path, -1, &in);
    alt = in >= 18 ? init[16] | init[17] << 8 : 0;         /* INIT entry 8: the first alternative (MT-32 / GM) song */
    sprintf(path, "%.4000s/SAMPLE.AD", argv[1]); lib = slurp(path, -1, &tn);
    printf("timbre library: %d timbres\n", pfa_gtl_count(lib, (size_t)tn));
    if (pfa_gtl_count(lib, (size_t)tn) <= 0) fail("SAMPLE.AD malformed", 0, 0);
    sprintf(path, "%.4000s/RES5", argv[1]); r = slurp(path, -1, &rn);
    printf("music: RES5, %u resources, FM songs below %d\n", (unsigned)le32(r), alt);
    music(r, rn, lib, tn, alt);
    free(r);
    sprintf(path, "%.4000s/RES6", argv[1]); r = slurp(path, -1, &rn);
    samples("effect", r, rn);
    free(r);
    if (argc == 5) {
        rn = atol(argv[4]);
        r = slurp(argv[2], atol(argv[3]), &rn);
        samples("speech", r, rn);
        free(r);
    }
    printf("inventory: %ld sequences (%ld end, %ld endless loop): notes %ld controllers %ld programs %ld pitch %ld "
           "poly-pressure %ld channel-pressure %ld sysex %ld meta %ld delays %ld; ignored by the FM drivers %ld; "
           "unsupported %ld; notes past the end %ld; longest note %ld intervals\n", n_seq, n_end, n_loop,
           tot_ev[PFA_EV_NOTE], tot_ev[PFA_EV_CONTROL], tot_ev[PFA_EV_PROGRAM], tot_ev[PFA_EV_PITCH], tot_ev[PFA_EV_PRESSURE],
           tot_ev[PFA_EV_CHANPRESS], tot_ev[PFA_EV_SYSEX], tot_ev[PFA_EV_META], tot_ev[PFA_EV_DELAY], n_ignored, tot_unsup,
           tot_past, max_dur);
    printf("inventory: controllers");
    for (k = 0; k < 128; k++) if (tot_ctl[k]) printf(" %d:%ld", k, tot_ctl[k]);
    printf("\ninventory: meta");
    for (k = 0; k < 128; k++) if (tot_meta[k]) printf(" %02x:%ld", k, tot_meta[k]);
    printf("\ninventory: notes per channel");
    for (k = 0; k < 16; k++) if (tot_chan[k]) printf(" %d:%ld", k + 1, tot_chan[k]);
    printf("\ninventory: %ld samples, blocks", voc_n);
    for (k = 0; k < 10; k++) if (voc_blocks[k]) printf(" %d:%ld", k, voc_blocks[k]);
    printf(", rates");
    for (k = 0; k < voc_nrates; k++) printf(" %ld Hz:%ld", voc_rate_hz[k], voc_rates[k]);
    printf(", %ld PCM bytes, %ld bytes after terminators, %ld frames at 22050 Hz\n", voc_pcm, voc_tail, voc_frames);
    printf("t_audio_data: %s (%d failures)\n", failed ? "FAILED" : "ok", failed);
    return failed ? 1 : 0;
}
