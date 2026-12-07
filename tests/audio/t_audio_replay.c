/* t_audio_replay.c - the suite's "sound as a list of requests" fed into the portable audio engine (lane 5.D).
   tests/engine/audio/t_snd.c runs the game's sound front ends (music.c, sfx.c) against fakes of the AIL calls and its
   expected file (tests/expected/code2/snd.txt, captured from the exact build) lists, per case, the calls in order:
   "log calls=N: register_sequence(d,buf,k,state,0) set_volume(d,h,vol,ms) start_sequence(d,h) ...".  This program
   replays every case's AIL calls into a fresh engine (OPL2, 22050 Hz), one call per 1/120 s of rendered output:
     register_sequence -> pfa_seq_register (sequence k of the group below), timbre_request / install_timbre,
     start / stop / resume / release_sequence, seq_status, seq_volume, set_volume, set_tempo -> the pfa_seq_* calls,
     register_buffer (play_VOC_file) / start_digital / digital_status / stop_digital -> the pfa_voc_* calls;
   the other calls (memory, files, driver loading) have no audio effect and are counted.  The handles of the log are
   the fakes' (40 + song for a registered one; scripted ones for the state a case starts from): each is mapped to an
   engine handle, registered on first use.  The XMIDI group and the sample are made here (no game data); the per-case
   output is the engine's answers to the status calls and a hash of the PCM.  What it shows: every request the game's
   sound code issued in those cases is one the engine accepts, in that order, producing sound; the values are pinned
   by tests/audio/expected/t_audio_replay.txt, the same from all four builds. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pfa.h"

static uint8_t group[4096]; static size_t group_n;
static uint8_t voc[4096]; static size_t voc_n;
/* the timbre the group's songs ask for (bank 0, patch 5), as in t_audio.c */
static const uint8_t T1[14] = { 14, 0, 0, 0x21, 0x8f, 0xf2, 0x74, 0x01, 0x0a, 0x01, 0x00, 0xf4, 0x56, 0x00 };

static void be32(uint8_t *p, size_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static void add(const void *p, size_t n) { memcpy(group + group_n, p, n); group_n += n; }

/* a group as the game's: XDIR + CAT of 8 sequences; song 0 silent (the stop detour), songs 1..7 two notes each in
   an endless FOR loop on channel 2, at different keys */
static void make_group(void)
{
    static const uint8_t timb[] = { 1, 0, 5, 0 };
    size_t cat; int k;
    add("FORM\0\0\0\x0eXDIRINFO\0\0\0\x02\x08\0", 22);
    cat = group_n; add("CAT \0\0\0\0XMID", 12);
    for (k = 0; k < 8; k++) {
        uint8_t ev[64]; size_t n = 0, form = group_n;
        if (k == 0) { ev[n++] = 0xff; ev[n++] = 0x2f; ev[n++] = 0x00; }
        else {
            ev[n++] = 0xc1; ev[n++] = 5; ev[n++] = 0xb1; ev[n++] = 7; ev[n++] = 100;
            ev[n++] = 0xb1; ev[n++] = 116; ev[n++] = 0;                     /* FOR, for ever */
            ev[n++] = 0x91; ev[n++] = (uint8_t)(48 + 2 * k); ev[n++] = 100; ev[n++] = 20; ev[n++] = 24;
            ev[n++] = 0x91; ev[n++] = (uint8_t)(55 + 2 * k); ev[n++] = 80; ev[n++] = 20; ev[n++] = 24;
            ev[n++] = 0xb1; ev[n++] = 117; ev[n++] = 127;                   /* NEXT */
            ev[n++] = 0xff; ev[n++] = 0x2f; ev[n++] = 0x00;
        }
        add("FORM\0\0\0\0XMID", 12);
        if (k) { add("TIMB", 4); be32(group + group_n, sizeof timb); group_n += 4; add(timb, sizeof timb); }
        add("EVNT", 4); be32(group + group_n, n); group_n += 4; add(ev, n);
        be32(group + form + 4, group_n - form - 8);
    }
    be32(group + cat + 4, group_n - cat - 8);
}

/* a sample: 10000 Hz (time constant 156), 1000 samples of a triangle wave */
static void make_voc(void)
{
    int k;
    memcpy(voc, "Creative Voice File\x1a\x1a\x00\x0a\x01\x29\x11", 26); voc_n = 26;
    voc[voc_n++] = 1; voc[voc_n++] = 1002 & 0xff; voc[voc_n++] = 1002 >> 8; voc[voc_n++] = 0;
    voc[voc_n++] = 156; voc[voc_n++] = 0;
    for (k = 0; k < 1000; k++) voc[voc_n++] = (uint8_t)(128 + ((k % 40) < 20 ? (k % 20) * 4 : 76 - (k % 20) * 4));
    voc[voc_n++] = 0;
}

static uint64_t fnv(uint64_t h, const int16_t *p, size_t n)
{
    size_t k;
    for (k = 0; k < n; k++) { h = (h ^ (uint8_t)(p[k] & 0xff)) * 0x100000001b3ull; h = (h ^ (uint8_t)((uint16_t)p[k] >> 8)) * 0x100000001b3ull; }
    return h;
}

enum { RATE = 22050, MAXH = 256, STEP = RATE / 120 + 1 };
struct replay { struct pfa *a; int map[MAXH]; uint64_t hash; char answers[4096]; size_t alen; long mapped, other; };

/* the engine handle of a logged handle; the first use registers sequence `k` (or the logged handle mod 8) */
static int handle(struct replay *r, long fake, int k)
{
    int h;
    if (fake < 0 || fake >= MAXH) return -1;
    if (r->map[fake] != -2) return r->map[fake];
    h = pfa_seq_register(r->a, group, group_n, k >= 0 ? k : (int)(fake % 8));
    r->map[fake] = h;
    return h;
}

static void answer(struct replay *r, const char *what, long v)
{
    char s[32]; size_t n;
    sprintf(s, " %s=%ld", what, v); n = strlen(s);
    if (r->alen + n < sizeof r->answers) { memcpy(r->answers + r->alen, s, n + 1); r->alen += n; }
}

static void call(struct replay *r, const char *name, const long *v, int n)
{
    struct pfa *a = r->a; static int16_t buf[2 * STEP];
    if (!strcmp(name, "register_sequence") && n >= 3) {
        int k = (int)(v[2] & 7);
        r->map[40 + k] = -2;
        answer(r, "reg", handle(r, 40 + k, k));
    } else if (!strcmp(name, "timbre_request") && n >= 2) {
        unsigned q = pfa_timbre_request(a, handle(r, v[1], -1));
        answer(r, "req", (long)q);
        if (q != 0xffff) pfa_timbre_install(a, (int)(q >> 8), (int)(q & 0xff), T1);   /* snd_music_load_song's next step */
    } else if (!strcmp(name, "install_timbre") && n >= 3) pfa_timbre_install(a, (int)v[1], (int)v[2], T1);
    else if (!strcmp(name, "start_sequence") && n >= 2) pfa_seq_start(a, handle(r, v[1], -1));
    else if (!strcmp(name, "stop_sequence") && n >= 2) pfa_seq_stop(a, handle(r, v[1], -1));
    else if (!strcmp(name, "resume_sequence") && n >= 2) pfa_seq_resume(a, handle(r, v[1], -1));
    else if (!strcmp(name, "release_sequence") && n >= 2) pfa_seq_release(a, handle(r, v[1], -1));
    else if (!strcmp(name, "seq_status") && n >= 2) answer(r, "st", pfa_seq_status(a, handle(r, v[1], -1)));
    else if (!strcmp(name, "seq_volume") && n >= 2) answer(r, "vol", pfa_seq_volume(a, handle(r, v[1], -1)));
    else if (!strcmp(name, "set_volume") && n >= 4) pfa_seq_set_volume(a, handle(r, v[1], -1), (int)v[2], (int)v[3]);
    else if (!strcmp(name, "set_tempo") && n >= 4) pfa_seq_set_tempo(a, handle(r, v[1], -1), (int)v[2], (int)v[3]);
    else if (!strcmp(name, "register_buffer")) answer(r, "voc", pfa_voc_load(a, voc, voc_n, -1));
    else if (!strcmp(name, "start_digital")) pfa_voc_start(a);
    else if (!strcmp(name, "stop_digital")) pfa_voc_stop(a);
    else if (!strcmp(name, "digital_status")) answer(r, "dac", pfa_voc_status(a));
    else { r->other++; return; }
    r->mapped++;
    pfa_render(a, buf, STEP);                               /* 1/120 s of output after each audio request */
    r->hash = fnv(r->hash, buf, 2 * STEP);
}

/* one "log calls=N: ..." line: name(arg,arg,...) items; string arguments are skipped */
static void replay_line(const char *p, int case_no, long *tot_mapped, long *tot_other)
{
    struct replay r; struct pfa_config c; int k;
    memset(&r, 0, sizeof r);
    for (k = 0; k < MAXH; k++) r.map[k] = -2;
    memset(&c, 0, sizeof c); c.rate = RATE; c.music = PFA_MUSIC_OPL2;
    r.a = pfa_create(&c);
    r.hash = 0xcbf29ce484222325ull;
    while (*p) {
        char name[48]; long v[8]; int n = 0, len = 0;
        while (*p == ' ') p++;
        while ((*p >= 'a' && *p <= 'z') || *p == '_') { if (len < 47) name[len++] = *p; p++; }
        name[len] = 0;
        if (*p != '(') break;
        p++;
        while (*p && *p != ')') {
            if (*p == '"') { p++; while (*p && !(*p == '"' && p[-1] != '\\')) p++; if (*p) p++; }
            else if (*p == ',') p++;
            else { char *e; long x = strtol(p, &e, 10); if (e == p) { p++; continue; } if (n < 8) v[n++] = x; p = e; }
        }
        if (*p == ')') p++;
        call(&r, name, v, n);
    }
    printf("case %3d: %2ld audio requests, %2ld others;%s pcm %016llx\n", case_no, r.mapped, r.other, r.answers,
           (unsigned long long)r.hash);
    *tot_mapped += r.mapped; *tot_other += r.other;
    pfa_destroy(r.a);
}

int main(int argc, char **argv)
{
    FILE *f; static char line[1 << 16]; int cases = 0; long mapped = 0, other = 0;
    if (argc != 2 || !(f = fopen(argv[1], "r"))) { printf("FAIL usage: t_audio_replay tests/expected/code2/snd.txt\n"); return 2; }
    make_group(); make_voc();
    if (pfa_xmidi_count(group, group_n) != 8) { printf("FAIL the replay group\n"); return 1; }
    while (fgets(line, sizeof line, f)) {
        const char *p = strstr(line, "log calls=");
        if (!p || !(p = strchr(p, ':'))) continue;
        replay_line(p + 1, cases++, &mapped, &other);
    }
    fclose(f);
    printf("t_audio_replay: %d cases, %ld audio requests replayed, %ld other calls\n", cases, mapped, other);
    return cases ? 0 : 1;
}
