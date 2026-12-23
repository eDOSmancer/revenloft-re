/* @host */
/* pfa_parse.c - the file formats the audio engine reads (lane 5.D): XMIDI (IFF), the global timbre library, the
   Creative Voice File.  Pure functions over caller memory; every read is checked against the size given (AIL reads
   without bounds - where it would run off its data, these return "not found" / "malformed").
   XMIDI layout as AIL's find_seq / register_seq walk it (XMIDI.ASM): an optional "FORM <len> XDIR" (its INFO chunk:
   u16 sequence count), then "CAT <len> XMID" holding "FORM <len> XMID" per sequence, or one "FORM XMID" alone; inside
   a sequence the chunks TIMB (u16 count, then count x {patch, bank}), RBRN (u16 count, then count x {u16 marker,
   u32 offset}) and EVNT (the events), EVNT last.  Chunk lengths big-endian; like AIL, no IFF pad byte is skipped. */
#include <string.h>
#include "pfa_int.h"

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static unsigned le16(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }
static uint32_t le32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int is_id(const uint8_t *p, const char *id) { return memcmp(p, id, 4) == 0; }

/* the offset of the FORM XMID of sequence `num`, or -1 (find_seq) */
static long find_form(const uint8_t *d, size_t size, int num)
{
    size_t pos = 0, p, len; long cx; int64_t end; uint32_t n;
    if (num < 0) return -1;
    cx = (long)num + 1;
    for (;;) {                                              /* the first CAT / FORM whose type is XMID */
        if (pos + 12 > size) return -1;
        if (!is_id(d + pos, "CAT ") && !is_id(d + pos, "FORM")) return -1;
        if (is_id(d + pos + 8, "XMID")) break;
        n = be32(d + pos + 4);
        if (n > size - pos - 8) return -1;                  /* past the end (and + 8 cannot wrap) */
        pos += (size_t)n + 8;
    }
    end = (int64_t)be32(d + pos + 4) - 5;                   /* AIL: "last byte of all FORMs" */
    if (is_id(d + pos, "FORM")) return cx == 1 ? (long)pos : -1;
    for (p = pos + 12;;) {
        if (p + 12 > size) return -1;
        if (is_id(d + p + 8, "XMID") && --cx == 0) return (long)p;
        n = be32(d + p + 4);
        if (n > size - p - 8) return -1;                    /* past the end (and + 8 cannot wrap) */
        len = (size_t)n + 8;
        end -= (int64_t)len;
        if (end < 0) return -1;
        p += len;
    }
}

int pfa_xmidi_find(const void *data, size_t size, int num, struct pfa_xmidi_seq *out)
{
    const uint8_t *d = data; long form = find_form(d, size, num); size_t c;
    if (form < 0) return 0;
    memset(out, 0, sizeof *out);
    for (c = (size_t)form + 12; c + 8 <= size;) {           /* register_seq's chunk walk */
        uint32_t len = be32(d + c + 4);
        if (len > size - c - 8) return 0;
        if (is_id(d + c, "TIMB")) { out->timb = d + c + 8; out->timb_size = len; }
        else if (is_id(d + c, "RBRN")) { out->rbrn = d + c + 8; out->rbrn_size = len; }
        else if (is_id(d + c, "EVNT")) { out->evnt = d + c + 8; out->evnt_size = len; return 1; }
        c += (size_t)len + 8;
    }
    return 0;
}

int pfa_xmidi_count(const void *data, size_t size)
{
    struct pfa_xmidi_seq s; int n = 0;
    if (pfa_xmidi_find(data, size, 0, &s) == 0) return find_form(data, size, 0) < 0 ? -1 : 0;
    while (n < 4096 && pfa_xmidi_find(data, size, n, &s)) n++;
    return n;
}

int pfa_xmidi_unsupported_control(int control) { return control == CC_INDIRECT; }

/* a variable-length number at e[*p]; 0 when it runs past `size` */
static int vln(const uint8_t *e, size_t size, size_t *p, uint32_t *v)
{
    uint32_t x = 0; int k;
    for (k = 0; k < 5; k++) {
        if (*p >= size) return 0;
        x = x << 7 | (e[*p] & 0x7f);
        if (!(e[(*p)++] & 0x80)) { *v = x; return 1; }
    }
    return 0;
}

int pfa_xmidi_scan(const struct pfa_xmidi_seq *s, struct pfa_xmidi_stats *st)
{
    enum { MAXQ = 512 };
    long qend[MAXQ]; int nq = 0, k;                         /* end interval of each note still on */
    const uint8_t *e = s->evnt; size_t n = s->evnt_size, p = 0; long now = 0;
    memset(st, 0, sizeof *st);
    if (s->timb && s->timb_size >= 2) st->timbres = (long)le16(s->timb);
    while (p < n) {
        unsigned b = e[p], kind;
        if (b < 0x80) {                                     /* a delay byte: AIL waits max(b, 1) intervals */
            st->events[PFA_EV_DELAY]++; now += b ? b : 1; p++;
            for (k = 0; k < nq;) if (qend[k] <= now) qend[k] = qend[--nq]; else k++;
            continue;
        }
        kind = b >> 4;
        if (b == 0xff) {
            uint32_t len; unsigned type;
            if (p + 2 > n) return 0;
            type = e[p + 1]; p += 2;
            if (!vln(e, n, &p, &len) || len > n - p) return 0;
            st->events[PFA_EV_META]++; st->meta[type < 0x7f ? type : 0x7f]++;
            p += len;
            if (type == 0x2f) { st->ended = 1; st->intervals = now; st->notes_past_end = nq; return 1; }
            continue;
        }
        if (b == 0xf0 || b == 0xf7) {
            uint32_t len; p++;
            if (!vln(e, n, &p, &len) || len > n - p) return 0;
            st->events[PFA_EV_SYSEX]++; p += len;
            continue;
        }
        if (kind == 0xf) return 0;                          /* F1..FE: not in XMIDI */
        if (kind == 0xc || kind == 0xd) {
            if (p + 2 > n) return 0;
            st->events[kind == 0xc ? PFA_EV_PROGRAM : PFA_EV_CHANPRESS]++; p += 2;
            continue;
        }
        if (p + 3 > n) return 0;
        if (kind == 0x8 || kind == 0x9) {                   /* note on with duration (AIL plays 8x as 9x too) */
            uint32_t dur; p += 3;
            if (!vln(e, n, &p, &dur)) return 0;
            st->events[PFA_EV_NOTE]++; st->notes_chan[b & 0x0f]++;
            if ((long)dur > st->max_duration) st->max_duration = (long)dur;
            if (nq < MAXQ) qend[nq++] = now + (dur ? (long)dur : 1);
            continue;
        }
        if (kind == 0xb) {
            st->events[PFA_EV_CONTROL]++; st->control[e[p + 1] & 0x7f]++;
            if (pfa_xmidi_unsupported_control(e[p + 1])) st->unsupported++;
        } else st->events[kind == 0xa ? PFA_EV_PRESSURE : PFA_EV_PITCH]++;
        p += 3;
    }
    st->intervals = now; st->notes_past_end = nq;
    return 1;                                               /* no end event: ended stays 0 */
}

/* ------------------------------------------------------------------ global timbre library */
int pfa_gtl_entry(const void *lib, size_t size, int index, int *bank, int *patch, const uint8_t **timbre)
{
    const uint8_t *d = lib; size_t at = (size_t)index * 6; uint32_t off;
    if (index < 0 || at + 2 > size || d[at + 1] == 0xff || at + 6 > size) return 0;
    off = le32(d + at + 2);
    if (off > size || size - off < 2 || le16(d + off) < 2 || le16(d + off) > size - off) return 0;
    *patch = d[at]; *bank = d[at + 1]; *timbre = d + off;
    return 1;
}

int pfa_gtl_count(const void *lib, size_t size)
{
    const uint8_t *d = lib; int n; int b, p; const uint8_t *t;
    for (n = 0; (size_t)n * 6 + 2 <= size && d[n * 6 + 1] != 0xff; n++)
        if (!pfa_gtl_entry(lib, size, n, &b, &p, &t)) return -1;
    return (size_t)n * 6 + 2 <= size ? n : -1;
}

const uint8_t *pfa_gtl_find(const void *lib, size_t size, int bank, int patch)
{
    int n, b, p; const uint8_t *t;
    for (n = 0; pfa_gtl_entry(lib, size, n, &b, &p, &t); n++)      /* snd_music_find_timbre: first match */
        if (b == bank && p == patch) return t;
    return 0;
}

/* ------------------------------------------------------------------ Creative Voice File */
static void add_rate(struct pfa_voc_stats *st, long hz)
{
    long k;
    for (k = 0; k < st->rate_count && k < 4; k++) if (st->rates[k] == hz) return;
    if (st->rate_count < 4) st->rates[st->rate_count] = hz;
    st->rate_count++;
}

int pfa_voc_scan(const void *voc, size_t size, struct pfa_voc_stats *st)
{
    const uint8_t *d = voc; size_t p;
    memset(st, 0, sizeof *st);
    if (size < 26 || memcmp(d, "Creative Voice File\x1a", 20) != 0) return 0;
    for (p = le16(d + 20); p < size;) {
        unsigned t = d[p]; uint32_t len;
        if (t == 0) { st->blocks[0]++; st->terminated = 1; st->tail_bytes = (long)(size - p - 1); return 1; }
        if (p + 4 > size) break;
        len = d[p + 1] | (uint32_t)d[p + 2] << 8 | (uint32_t)d[p + 3] << 16;
        if (len > size - p - 4) break;
        if (t > 9) st->unknown_blocks++; else st->blocks[t]++;
        if (t == 1 && len >= 2) {
            add_rate(st, 1000000L / (256 - d[p + 4])); st->pcm_bytes += (long)len - 2;
            if (d[p + 5]) st->packed++;
        } else if (t == 2) st->pcm_bytes += (long)len;
        else if (t == 3 && len >= 3) st->silence_samples += (long)le16(d + p + 4) + 1;
        else if (t == 8 && len >= 4) { if (d[p + 6] || d[p + 7]) st->packed++; }
        else if (t == 9 && len >= 12) {
            add_rate(st, (long)le32(d + p + 4)); st->pcm_bytes += (long)len - 12;
            if (d[p + 8] != 8 || d[p + 9] != 1 || le16(d + p + 10) != 0) st->packed++;
        }
        p += (size_t)len + 4;
    }
    return 1;                                               /* no terminator: terminated stays 0 */
}
