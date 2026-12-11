/* Class 1 unit test, CODE.2: mon_cannot_see_party of m2af90 (unmodified object; it calls nothing).  Inputs are the four
   member records of g_party (status word at +0x10, effect bits at +0x132) and the monster type table (0x45 bytes per
   type: flag word at +0x3a, hit dice byte at +0x1d), both data stubs; the type table pointer g_monster_types points to
   the driver's table.  Per call "nothing else changed": CRC of the module's data and bss and of all data stubs (the
   pointer g_monster_types excluded, it is never written).
   Arms and cases:
     member loop: status < 0x4000 (alive) counted, else skipped        : mon2.status (0, 0x3fff, 0x4000, 0x8000, 0xffff)
       alive and effect 0x20 (invisible) -> invisible                  : mon2.grid, mon2.bits
       alive and effect 0x200 (invisible to undead): type flag 0x20 and hit dice <= 4 -> counted, else not
                                                                        : mon2.types (flags / hit dice, incl. 0x80, 0xff)
     return 1 when invisible or the count equals the living count (also when nobody is alive: 0 == 0), else 0
                                                                        : mon2.grid, mon2.alldead
   No arm unreached.
   Recorded as found: with no living member the function returns 1 (0 undead-blind == 0 living); the hit dice are
   compared unsigned (0x80 and 0xff are not <= 4); only bit 0x20 of the flag word counts (0x10 / 0x40 / bits above
   the low byte do not); effect bits are tested in the whole int at +0x132 (0x20 and 0x200 only).
   (t_mon1.c calls this function too but names it mon_is_repelled in its covers: line, an old name.) */
/* branch-review: mon_cannot_see_party CODE2 (4.S10)
 *   source: src/game/monster/monster.c at phase3; case ids of tests/expected/code2/mon2.txt
 *   loop#1  members 0 .. 3: all four mon2.grid (no early exit)
 *   if#1    status < MEMBER_DEAD: living mon2.status (0000 .. 3fff); dead / empty mon2.status (4000 .. ffff)
 *   if#2    EFFECT_INVISIBLE: mon2.bits (effect=00000020); not mon2.bits (effect=00000000)
 *   if#3    EFFECT_INVIS_UNDEAD: mon2.bits (effect=00000200); not mon2.bits
 *   if#4    undead type (two operands: flag 0x20, hit dice <= 4): counted mon2.types; flag missing / dice > 4 mon2.types
 *   if#5    invisible || all living blind (two operands): mon2.grid mon2.alldead; neither mon2.bits (type1 0)
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* covers: mon_cannot_see_party */
extern int mon_cannot_see_party(int);
extern unsigned char g_party[4 * 0x248];
extern P32T(char) g_monster_types;
#define MEMBER_STATUS(k) (*(unsigned short *)(g_party + (k) * 0x248 + 0x10))
#define MEMBER_EFFECTS(k) (*(int *)(g_party + (k) * 0x248 + 0x132))

static char types[16 * 0x45];
static unsigned char *dlo, *dhi, *blo, *bhi;
static int bad;
static unsigned long snap(void)
{
    t_span ex[1]; ex[0].p = &g_monster_types; ex[0].n = sizeof g_monster_types;
    return t_crc_except(dlo, dhi, ex, 1) ^ t_crc_except(blo, bhi, ex, 1) ^ t_crc_stubdata() ^ t_crc(0, types, sizeof types);
}
static int call(int t)
{
    unsigned long before = snap(); int r = mon_cannot_see_party(t); unsigned long after = snap();
    if (before != after) { bad++; t_line("CHANGED type %d", t); }
    return r;
}
static void party(int s0, int e0, int s1, int e1, int s2, int e2, int s3, int e3)
{
    MEMBER_STATUS(0) = (unsigned short)s0; MEMBER_EFFECTS(0) = e0; MEMBER_STATUS(1) = (unsigned short)s1; MEMBER_EFFECTS(1) = e1;
    MEMBER_STATUS(2) = (unsigned short)s2; MEMBER_EFFECTS(2) = e2; MEMBER_STATUS(3) = (unsigned short)s3; MEMBER_EFFECTS(3) = e3;
}
static void settype(int t, unsigned flags, int hd) { *(unsigned *)(types + t * 0x45 + 0x3a) = flags; types[t * 0x45 + 0x1d] = (char)hd; }

int main(void)
{
    int t, i, n, k; char w[200];
    t_region("m2af90.data", &dlo, &dhi); t_check("region m2af90.bss", t_region("m2af90.bss", &blo, &bhi), 1);
    memset(types, 0, sizeof types); P32_SET(g_monster_types, types);
    /* types: 0 undead hd 4, 1 undead hd 5, 2 not undead hd 0, 3 undead hd 0, 4 undead hd 0x80, 5 undead hd 0xff, 6 flags 0x10,
       7 flags 0x40, 8 flags 0x2000 (0x20 in the second byte), 9 flags 0xffffffff hd 1, 10 flags 0x20000020 hd 3, 11 undead hd 0xfc */
    settype(0, 0x20, 4); settype(1, 0x20, 5); settype(2, 0, 0); settype(3, 0x20, 0); settype(4, 0x20, 0x80); settype(5, 0x20, 0xff);
    settype(6, 0x10, 1); settype(7, 0x40, 1); settype(8, 0x2000, 1); settype(9, 0xffffffffu, 1); settype(10, 0x20000020u, 3); settype(11, 0x20, 0xfc);

    /* every type with all members invisible to undead */
    party(0, 0x200, 0, 0x200, 0, 0x200, 0, 0x200);
    w[0] = 0; for (t = 0; t < 12; t++) sprintf(w + strlen(w), " %d", call(t)); t_line("mon2.types all 0x200:%s", w);
    /* three of four invisible to undead: never equal */
    party(0, 0x200, 0, 0x200, 0, 0x200, 0, 0);
    w[0] = 0; for (t = 0; t < 12; t++) sprintf(w + strlen(w), " %d", call(t)); t_line("mon2.types three 0x200:%s", w);
    /* the fourth member dead: three living, all three 0x200 */
    party(0, 0x200, 0, 0x200, 0, 0x200, 0x4000, 0);
    w[0] = 0; for (t = 0; t < 12; t++) sprintf(w + strlen(w), " %d", call(t)); t_line("mon2.types three living 0x200:%s", w);

    /* status boundary: member 0 alone matters (the others dead); effect 0x20 or 0x200 */
    { static const int st[] = { 0, 1, 0x3fff, 0x4000, 0x4001, 0x8000, 0xffff };
      for (i = 0; i < 7; i++) { party(st[i], 0x20, 0x4000, 0, 0x4000, 0, 0x4000, 0); k = call(2);
        party(st[i], 0x200, 0x4000, 0, 0x4000, 0, 0x4000, 0); n = call(0);
        party(st[i], 0, 0x8000, 0x20, 0xffff, 0x20, 0x4000, 0x20); t_line("mon2.status %04x: eff20 type2 -> %d, eff200 type0 -> %d, none (others dead with 0x20) type2 -> %d", st[i], k, n, call(2)); } }

    /* effect bits of the member word: which bits count */
    { static const int eb[] = { 0, 0x1f, 0x20, 0x40, 0x100, 0x200, 0x400, 0x220, 0x20000, 0x2000000, -1, ~0x220 };
      for (i = 0; i < 12; i++) { party(0, eb[i], 0x4000, 0, 0x4000, 0, 0x4000, 0);
        t_line("mon2.bits effect=%08x -> type0 %d type1 %d type2 %d", eb[i], call(0), call(1), call(2)); } }

    /* all four dead or gone: 1 for any type, whatever the effects */
    party(0x4000, 0, 0x8000, 0, 0xffff, 0, 0x4000, 0); t_line("mon2.alldead none -> %d %d", call(0), call(2));
    party(0x4000, 0x20, 0x8000, 0x200, 0xffff, 0x220, 0x4000, 0); t_line("mon2.alldead effects -> %d %d", call(0), call(2));

    /* grid: each member status alive/dead x effect 0 / 0x20 / 0x200 / 0x220 (8 states, 4096 parties) for types 0..3 */
    for (t = 0; t < 4; t++) { unsigned long crc = 0; int yes = 0;
        for (n = 0; n < 4096; n++) { int s[4], r;
            for (i = 0; i < 4; i++) s[i] = (n >> (3 * i)) & 7;
            party((s[0] & 1) ? 0x4000 : 0x3fff, (s[0] >> 1) == 0 ? 0 : (s[0] >> 1) == 1 ? 0x20 : (s[0] >> 1) == 2 ? 0x200 : 0x220,
                  (s[1] & 1) ? 0x4000 : 0x3fff, (s[1] >> 1) == 0 ? 0 : (s[1] >> 1) == 1 ? 0x20 : (s[1] >> 1) == 2 ? 0x200 : 0x220,
                  (s[2] & 1) ? 0x4000 : 0x3fff, (s[2] >> 1) == 0 ? 0 : (s[2] >> 1) == 1 ? 0x20 : (s[2] >> 1) == 2 ? 0x200 : 0x220,
                  (s[3] & 1) ? 0x4000 : 0x3fff, (s[3] >> 1) == 0 ? 0 : (s[3] >> 1) == 1 ? 0x20 : (s[3] >> 1) == 2 ? 0x200 : 0x220);
            r = (n & 255) ? mon_cannot_see_party(t) : call(t);
            if (r != 0 && r != 1) bad++;
            crc = t_crc_long(crc, r); yes += r; }
        t_line("mon2.grid type=%d crc=%08lx yes=%d of 4096", t, crc, yes); }

    t_check("property failures", bad, 0);
    return t_done();
}
