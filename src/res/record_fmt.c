/* @modular CODE1 CODE2 */
/* The record formats of the game's files (include/res_fmt.h; docs/REFACTOR.md appendix A, phase 3 step 3.5): byte order
   helpers, the party member record (0x248 bytes), the placed object record (0x16 bytes) and the file CHARS.  Each field
   is put at its file offset; the offsets are those of the original's packed structures, which it wrote and read as
   blocks.  Made in phase 3: no original, no row in the symbol database. */
#include "res_fmt.h"

extern int pf_file_read(void *, unsigned, int);
extern int pf_file_write(void *, unsigned, int);

unsigned fmt_get16(const unsigned char *p) { return p[0] | (unsigned)p[1] << 8; }
unsigned long fmt_get32(const unsigned char *p) { return p[0] | (unsigned long)p[1] << 8 | (unsigned long)p[2] << 16 | (unsigned long)p[3] << 24; }
void fmt_put16(unsigned char *p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
void fmt_put32(unsigned char *p, unsigned long v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }

static void put_bytes(unsigned char *p, const void *src, unsigned n) { const unsigned char *s = src; while (n--) *p++ = *s++; }
static void get_bytes(void *dst, const unsigned char *p, unsigned n) { unsigned char *d = dst; while (n--) *d++ = *p++; }
static void put_ints(unsigned char *p, const int *v, int n) { while (n--) { fmt_put32(p, (unsigned long)*v++); p += 4; } }
static void get_ints(int *v, const unsigned char *p, int n) { while (n--) { *v++ = (int)fmt_get32(p); p += 4; } }
static void put_shorts(unsigned char *p, const short *v, int n) { while (n--) { fmt_put16(p, (unsigned short)*v++); p += 2; } }
static void get_shorts(short *v, const unsigned char *p, int n) { while (n--) { *v++ = (short)fmt_get16(p); p += 2; } }
/* a spell cell: the memorised count in the low nibble, the casts left in the high one */
static void put_cells(unsigned char *p, const struct spell_cell *c, int n) { while (n--) { *p++ = (unsigned char)(c->memorised | c->left << 4); c++; } }
static void get_cells(struct spell_cell *c, const unsigned char *p, int n) { while (n--) { c->memorised = *p & 0xf; c->left = *p >> 4; c++; p++; } }

/* the party member record: the character part (+0x00 .. +0x10a, also the file CHARS) and the run-time part (+0x10b ..) */
void fmt_member_encode(const struct party_member *m, unsigned char *out)
{
    put_bytes(out + 0x00, m->name, sizeof m->name);
    fmt_put16(out + 0x10, m->status);
    out[0x12] = m->face; out[0x13] = m->sex; out[0x14] = m->race;
    put_bytes(out + 0x15, m->cls, 3);
    fmt_put16(out + 0x18, m->age);
    out[0x1a] = m->alignment; out[0x1b] = (unsigned char)m->ac_base;
    fmt_put16(out + 0x1c, (unsigned short)m->hp); fmt_put16(out + 0x1e, (unsigned short)m->hp_max);
    put_shorts(out + 0x20, m->level, 3);
    put_ints(out + 0x26, m->xp, 3);
    put_bytes(out + 0x32, m->ability, 14);
    put_shorts(out + 0x40, m->inv, 21);
    put_cells(out + 0x6a, &m->mage_spell[0][0], 80);
    put_cells(out + 0xba, &m->priest_spell[0][0], 80);
    out[0x10a] = m->thac0;
    put_ints(out + 0x10b, m->hand_cooldown, 2);
    fmt_put32(out + 0x113, (unsigned long)m->temp_hp); fmt_put32(out + 0x117, (unsigned long)m->armour_absorb);
    put_ints(out + 0x11b, m->unk_11b, 2);
    fmt_put32(out + 0x123, (unsigned long)m->strength_boost); fmt_put32(out + 0x127, (unsigned long)m->dex_boost);
    fmt_put32(out + 0x12b, (unsigned long)m->identified);
    out[0x12f] = (unsigned char)m->spell_level_shown; out[0x130] = m->spell_first_shown; out[0x131] = m->caster;
    fmt_put32(out + 0x132, (unsigned long)m->effects);
    put_ints(out + 0x136, m->effect_timer, 26);
    put_ints(out + 0x19e, m->hand_ready, 3);
    put_ints(out + 0x1aa, m->last_damage, 3);
    put_ints(out + 0x1b6, m->item_strength_saved, 2);
    fmt_put32(out + 0x1be, (unsigned long)m->giant_strength_saved); fmt_put32(out + 0x1c2, (unsigned long)m->item_effects);
    put_ints(out + 0x1c6, m->item_timer, 9);
    fmt_put32(out + 0x1ea, (unsigned long)m->absorb_extra); fmt_put32(out + 0x1ee, (unsigned long)m->str_drain_tick);
    fmt_put32(out + 0x1f2, (unsigned long)m->unk_1f2);
    put_bytes(out + 0x1f6, m->unk_1f6, sizeof m->unk_1f6);
}

void fmt_member_decode(const unsigned char *in, struct party_member *m)
{
    get_bytes(m->name, in + 0x00, sizeof m->name);
    m->status = (unsigned short)fmt_get16(in + 0x10);
    m->face = in[0x12]; m->sex = in[0x13]; m->race = in[0x14];
    get_bytes(m->cls, in + 0x15, 3);
    m->age = (unsigned short)fmt_get16(in + 0x18);
    m->alignment = in[0x1a]; m->ac_base = (signed char)in[0x1b];
    m->hp = (short)fmt_get16(in + 0x1c); m->hp_max = (short)fmt_get16(in + 0x1e);
    get_shorts(m->level, in + 0x20, 3);
    get_ints(m->xp, in + 0x26, 3);
    get_bytes(m->ability, in + 0x32, 14);
    get_shorts(m->inv, in + 0x40, 21);
    get_cells(&m->mage_spell[0][0], in + 0x6a, 80);
    get_cells(&m->priest_spell[0][0], in + 0xba, 80);
    m->thac0 = in[0x10a];
    get_ints(m->hand_cooldown, in + 0x10b, 2);
    m->temp_hp = (int)fmt_get32(in + 0x113); m->armour_absorb = (int)fmt_get32(in + 0x117);
    get_ints(m->unk_11b, in + 0x11b, 2);
    m->strength_boost = (int)fmt_get32(in + 0x123); m->dex_boost = (int)fmt_get32(in + 0x127);
    m->identified = (int)fmt_get32(in + 0x12b);
    m->spell_level_shown = (signed char)in[0x12f]; m->spell_first_shown = in[0x130]; m->caster = in[0x131];
    m->effects = (int)fmt_get32(in + 0x132);
    get_ints(m->effect_timer, in + 0x136, 26);
    get_ints(m->hand_ready, in + 0x19e, 3);
    get_ints(m->last_damage, in + 0x1aa, 3);
    get_ints(m->item_strength_saved, in + 0x1b6, 2);
    m->giant_strength_saved = (int)fmt_get32(in + 0x1be); m->item_effects = (int)fmt_get32(in + 0x1c2);
    get_ints(m->item_timer, in + 0x1c6, 9);
    m->absorb_extra = (int)fmt_get32(in + 0x1ea); m->str_drain_tick = (int)fmt_get32(in + 0x1ee);
    m->unk_1f2 = (int)fmt_get32(in + 0x1f2);
    get_bytes(m->unk_1f6, in + 0x1f6, sizeof m->unk_1f6);
}

unsigned char fmt_scratch[FMT_SCRATCH_SIZE];

/* @modular CODE1 */

/* CHARS: the four member records as one block (chargen_write_chars) */
void chars_fmt_write(int fd, const struct party_member *party)
{
    int k;
    for (k = 0; k < 4; k++) fmt_member_encode(&party[k], fmt_scratch + k * FMT_MEMBER_SIZE);
    pf_file_write(fmt_scratch, FMT_PARTY_SIZE, fd);
}

/* @modular CODE2 */
/* the placed object record: position, four bytes of flags, cell, type, timer, count and the state word, whose bit
   fields are allocated from bit 0 up (unk_bit0, state, face, frame, unk_bit9, unk_bit10, owner, top) */
void fmt_object_encode(const struct placed_object *o, unsigned char *out)
{
    fmt_put32(out + 0x00, (unsigned long)o->row); fmt_put32(out + 0x04, (unsigned long)o->col);
    out[0x08] = o->unk_8; out[0x09] = o->unk_9; out[0x0a] = o->unk_a; out[0x0b] = o->unk_b;
    fmt_put16(out + 0x0c, o->cell); fmt_put16(out + 0x0e, o->type);
    fmt_put16(out + 0x10, (unsigned short)o->timer); fmt_put16(out + 0x12, (unsigned short)o->count);
    fmt_put16(out + 0x14, o->unk_bit0 | o->state << 1 | o->face << 3 | o->frame << 6 | o->unk_bit9 << 9 | o->unk_bit10 << 10 | o->owner << 11 | o->top << 14);
}

void fmt_object_decode(const unsigned char *in, struct placed_object *o)
{
    unsigned w = fmt_get16(in + 0x14);
    o->row = (int)fmt_get32(in + 0x00); o->col = (int)fmt_get32(in + 0x04);
    o->unk_8 = in[0x08]; o->unk_9 = in[0x09]; o->unk_a = in[0x0a]; o->unk_b = in[0x0b];
    o->cell = (unsigned short)fmt_get16(in + 0x0c); o->type = (unsigned short)fmt_get16(in + 0x0e);
    o->timer = (short)fmt_get16(in + 0x10); o->count = (short)fmt_get16(in + 0x12);
    o->unk_bit0 = w & 1; o->state = w >> 1 & 3; o->face = w >> 3 & 7; o->frame = w >> 6 & 7;
    o->unk_bit9 = w >> 9 & 1; o->unk_bit10 = w >> 10 & 1; o->owner = w >> 11 & 7; o->top = w >> 14 & 3;
}

/* CHARS: read over the present records (party_load_chars) */
int chars_fmt_read(int fd, struct party_member *party)
{
    int k, got;
    for (k = 0; k < 4; k++) fmt_member_encode(&party[k], fmt_scratch + k * FMT_MEMBER_SIZE);
    got = pf_file_read(fmt_scratch, FMT_PARTY_SIZE, fd);
    for (k = 0; k < 4; k++) fmt_member_decode(fmt_scratch + k * FMT_MEMBER_SIZE, &party[k]);
    return got;
}
