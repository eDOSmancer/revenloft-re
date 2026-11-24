/* Class 1 / 2 unit test with state fixtures, CODE.2 (docs/REFACTOR.md, section 5.5): the party-record functions of m2c0c0,
   from the unmodified object build/CODE2/cc/M2C0C0.OBJ.  The party records g_party and the module's own data are
   defined by the object itself; the data it imports (the two timer-expiry words g_spellpanel_busy_until / g_spellpanel_busy_until_1 and the portrait
   marks g_spellpanel_open / g_spellpanel_open_1 of m33df0) are data stubs set by name.  The game clock clock_game_ticks is a fake that
   returns the value the driver sets.
   party_random_able_member  pick a random living member (rand() pinned by srand): every combination of six state words in four slots
   party_find_by_condition  first able member that meets condition n (0..34, and the values outside): seeded random parties
   party_status_icon  status icon of member i: every combination of the five state bits it looks at
   party_expire_hand_timers  expire the five per-member timers against the clock, mark the portrait (g_portrait_dirty[k]) for redraw
   hud_expire_spell_panels  the same for the two party-wide expiry words
   Per case the property "nothing else changed" is a CRC of the module's data and bss and of all data stubs
   without the objects the function may write. */
/* branch-review: party_expire_hand_timers CODE2 (4.S11)
 *   source: src/game/party/party.c at phase3; case ids of tests/expected/code2/party2.txt (8 seeded cases expire.s0 .. expire.s7:
 *           per member a quarter gone, per timer a quarter zero, the others clock - 2 .. clock + 2)
 *   loop#1  members 0..3: exit at the bound expire.s0 .. expire.s7 (the loop has no early exit)
 *   if#1    status bit 0x8000 clear: taken expire.s1 (marks=1111); not taken (gone members) expire.s* (mutation +0x2b killed)
 *   loop#2  hand lock timers 0..1: exit at the bound expire.s0
 *   if#2    timer != 0 && timer <= clock: taken expire.s1; zero timer / pending timer (not taken) expire.s0 expire.s7 (+0x38, +0x40 killed)
 *   loop#3  ready timers 0..2: exit at the bound expire.s0
 *   if#3    timer != 0 && timer <= clock: taken expire.s1; zero / pending expire.s0 expire.s7 (+0x64, +0x6c killed)
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* covers: party_random_able_member party_find_by_condition party_status_icon party_expire_hand_timers hud_expire_spell_panels */
extern int party_random_able_member(void), party_find_by_condition(int n), party_status_icon(int i);
extern void party_expire_hand_timers(void), hud_expire_spell_panels(void);
extern struct party_member g_party[4];
extern unsigned char g_portrait_dirty[];
extern unsigned g_spellpanel_busy_until, g_spellpanel_busy_until_1;
extern unsigned char g_spellpanel_open, g_spellpanel_open_1;
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];             /* all data stubs (were named by the first and last one, g_detect_magic_count and g_move_intent_b: the same bytes; the stub region is described as the reference has it in the modular configuration, step 3.10) */

static unsigned clock_;
unsigned clock_game_ticks(void) { return clock_; }

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{
    return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n);
}

static const unsigned short flv[] = { 0, 0x80, 0x40, 0x4000, 0x2000, 0x0001, 0x8000, 0x1000, 0x800, 0x400, 0xf240, 0x0200, 0x8240 };

int main(void)
{
    int a, b, c, d, n, k, j, i, r, bad = 0, v; unsigned long crc, h; int cnt[5]; unsigned seed;
    t_check("region m2c0c0.data known", t_region("m2c0c0.data", &dlo, &dhi), 1);
    t_check("region m2c0c0.bss known", t_region("m2c0c0.bss", &blo, &bhi), 1);

    /* party_random_able_member: member flag words from six values (one of them leaves a slot usable); four calls per combination
       with a pinned rand(); every result must be a member without the dead / gone / paralysed bits (0xf240) */
    { static const unsigned short pick[] = { 0, 0x80, 0x40, 0x4000, 0x1000, 0x2000, 0x200 };
      for (seed = 1; seed <= 3; seed++) {
        crc = 0; cnt[0] = cnt[1] = cnt[2] = cnt[3] = 0; srand(seed * 7);
        for (a = 0; a < 7; a++) for (b = 0; b < 7; b++) for (c = 0; c < 7; c++) for (d = 0; d < 7; d++) {
            g_party[0].status = pick[a]; g_party[1].status = pick[b]; g_party[2].status = pick[c]; g_party[3].status = pick[d];
            for (k = 0; k < 4; k++) if (!(g_party[k].status & 0xf240)) break;
            if (k == 4) continue;                    /* nobody able: the function would not return (second loop has no exit) */
            for (j = 0; j < 4; j++) {
                r = party_random_able_member(); crc = t_crc_long(crc, r);
                if (r < 0 || r > 3 || (g_party[r].status & 0xf240)) bad++; else cnt[r]++;
            }
        }
        t_line("pick.s%u crc=%08lx picks=%d,%d,%d,%d", seed, crc, cnt[0], cnt[1], cnt[2], cnt[3]);
      } }
    /* a single able member, others unable and 0x80 variants: always that member */
    for (k = 0; k < 4; k++) { for (j = 0; j < 4; j++) g_party[j].status = 0x4000; g_party[k].status = 0; for (j = 0; j < 8; j++) if (party_random_able_member() != k) bad++; }
    for (j = 0; j < 4; j++) g_party[j].status = 0x80; g_party[2].status = 0x0080;       /* all with 0x80 but none unable: any one */
    t_line("pick.all80 first=%d", party_random_able_member());

    /* party_find_by_condition: seeded random parties, every condition number from -2 to 36 */
    for (n = -2; n <= 36; n++) {
        crc = 0; cnt[0] = cnt[1] = cnt[2] = cnt[3] = cnt[4] = 0;
        for (seed = 0; seed < 60; seed++) {
            unsigned char *rec = (unsigned char *)g_party;
            t_seed(1000 + seed * 3 + (seed >> 2));
            for (k = 0; k < 4; k++) {
                struct party_member *p = &g_party[k];
                memset(p, 0, sizeof *p);
                p->status = flv[t_rand_n(13)] | (t_rand_n(3) == 0 ? 0x80 : 0);
                p->sex = (unsigned char)t_rand_n(2); p->race = (unsigned char)t_rand_n(6);
                for (j = 0; j < 3; j++) p->cls[j] = (signed char)((int)t_rand_n(7) - 1);
                p->alignment = (unsigned char)t_rand_n(6);
                for (j = 0; j < 12; j++) ((unsigned char *)p->ability)[1 + j] = (unsigned char)(t_rand_n(3) ? 9 + t_rand_n(9) : t_rand_n(19));   /* 9..17 bracket the tests at 10 and 16 */
            }
            h = t_crc(0, rec, sizeof g_party);
            r = party_find_by_condition(n); crc = t_crc_long(crc, r); cnt[r + 1]++;
            if (h != t_crc(0, rec, sizeof g_party)) bad++;                   /* reads only */
            if (r != -1 && (r < 0 || r > 3 || (g_party[r].status & 0xf240))) bad++;
        }
        t_line("cond.%d crc=%08lx none=%d m0=%d m1=%d m2=%d m3=%d", n, crc, cnt[0], cnt[1], cnt[2], cnt[3], cnt[4]);
    }

    /* party_status_icon: the five bits it looks at in every combination, other bits 0 and set; the four members alike */
    { char s[80]; static const unsigned short bits[5] = { 0x4000, 0x1000, 0x40, 0x800, 0x400 };
      for (v = 0; v < 2; v++) {
        for (n = 0; n < 32; n++) {
            unsigned short w = (unsigned short)(v ? 0xa3bf & ~0x5c40 : 0);
            for (k = 0; k < 5; k++) if (n & (1 << k)) w |= bits[k];
            for (i = 0; i < 4; i++) { memset(g_party, 0, sizeof g_party); g_party[i].status = w; s[i] = (char)('0' + party_status_icon(i)); if (party_status_icon((i + 1) % 4) != 2) bad++; }   /* only member i has the bits: the others show 2 */
            s[4] = 0; t_line("icon.%d.%02x bits=%04x -> %s", v, n, w, s);
        }
      } }

    /* party_expire_hand_timers: timers (2 at +0x10b, 3 at +0x19e per member): zero, expired (<= clock), pending, members gone (0x8000) */
    for (seed = 0; seed < 8; seed++) {
        t_span ex[4 + 8 + 1]; unsigned long before, after, c; int x = 0, changed = 0;
        t_seed(9000 + seed); clock_ = 100 + seed * 10;
        memset(g_party, 0x3c, sizeof g_party); memset(g_portrait_dirty, 0, 4);
        for (k = 0; k < 4; k++) {
            g_party[k].status = (unsigned short)(t_rand_n(4) == 0 ? 0x8000 : 0x0040 * t_rand_n(2));
            for (j = 0; j < 2; j++) { static const int off[] = { -1, 0, 1 }; v = (int)clock_ + off[t_rand_n(3)] * (int)t_rand_n(3); if (t_rand_n(4) == 0) v = 0; memcpy((char *)&g_party[k] + 0x10b + j * 4, &v, 4); }
            for (j = 0; j < 3; j++) { static const int off[] = { -1, 0, 1 }; v = (int)clock_ + off[t_rand_n(3)] * (int)t_rand_n(3); if (t_rand_n(4) == 0) v = 0; memcpy((char *)&g_party[k] + 0x19e + j * 4, &v, 4); }
            ex[x].p = (char *)&g_party[k] + 0x10b; ex[x++].n = 8; ex[x].p = (char *)&g_party[k] + 0x19e; ex[x++].n = 12;
        }
        ex[x].p = g_portrait_dirty; ex[x++].n = 4;
        before = snap(ex, x);
        c = t_crc(0, (char *)g_party, sizeof g_party);
        party_expire_hand_timers();
        after = snap(ex, x); changed = before != after; if (changed) bad++;
        t_line("expire.s%u clock=%u marks=%d%d%d%d crc=%08lx before=%08lx other=%s", seed, clock_, g_portrait_dirty[0], g_portrait_dirty[1], g_portrait_dirty[2], g_portrait_dirty[3],
               t_crc(0, (char *)g_party, sizeof g_party), c, changed ? "CHANGED" : "same");
    }

    /* hud_expire_spell_panels: the two party-wide expiry words and the marks 1 -> 2 */
    { static const unsigned wv[] = { 0, 49, 50, 51 }; static const unsigned char mk[] = { 0, 1, 2, 5 };
      for (a = 0; a < 4; a++) for (b = 0; b < 4; b++) for (c = 0; c < 4; c++) for (d = 0; d < 4; d++) {
          t_span ex[4]; unsigned long before, after;
          clock_ = 50; g_spellpanel_busy_until = wv[a]; g_spellpanel_busy_until_1 = wv[b]; g_spellpanel_open = mk[c]; g_spellpanel_open_1 = mk[d];
          ex[0].p = &g_spellpanel_busy_until; ex[0].n = 4; ex[1].p = &g_spellpanel_busy_until_1; ex[1].n = 4; ex[2].p = &g_spellpanel_open; ex[2].n = 1; ex[3].p = &g_spellpanel_open_1; ex[3].n = 1;
          before = snap(ex, 4); hud_expire_spell_panels(); after = snap(ex, 4); if (before != after) bad++;
          t_line("guard %u,%u marks %d,%d -> %u,%u marks %d,%d", wv[a], wv[b], mk[c], mk[d], g_spellpanel_busy_until, g_spellpanel_busy_until_1, g_spellpanel_open, g_spellpanel_open_1);
      } }
    t_check("property failures", bad, 0);
    return t_done();
}
