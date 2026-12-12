/* The rules of the item uses alone, CODE.2 (lane 4.U2; modular-only: the functions are made in phase 4):
   src/game/items/itemrule.c with its callees as driver-side fakes that log (the dice, the generator, the game clock, the
   strength change, the party's item test).  Nothing of the UI is linked (stubs: the report shows the rules call nothing
   else).  Per case the result and the CRC of the changed state (party, monsters, charges, detect counter, story event)
   with the ordered log.  The rules' behaviour is certified by the class 3 test items3 (the original's goldens: item_use_hand
   calls these rules and items3's expected file stays unchanged); this expected file is taken from the modular build at
   the commit of the split, a regression net for the rules' interface, and runs natively (tests/host.txt). */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
#include "c2rules.h"
/* covers: item_charge_left item_charge_spend item_wand_missile member_detect_enemies item_staff_hold item_potion_drink member_ointment_helps item_relics_complete */

extern struct party_member g_party[4];
extern unsigned char g_monsters[2200];
extern unsigned char g_item_charges[14];
extern short g_detect_enemies_count;
extern int g_pending_story_event;

static char flog[300], ftmp[80];
static void lg(void) { if (strlen(flog) + strlen(ftmp) < sizeof flog - 2) strcat(flog, ftmp); }
static int dice_ret, rng_ret, missing;
int dice_roll(int n, int s, int a, int b) { sprintf(ftmp, " d(%d,%d,%d,%d)=%d", n, s, a, b, dice_ret); lg(); return dice_ret; }
int rng_next(void) { sprintf(ftmp, " rng=%d", rng_ret); lg(); return rng_ret; }
int clock_game_ticks(void) { sprintf(ftmp, " clock"); lg(); return 7000; }
int member_add_strength(int m, int d) { sprintf(ftmp, " str(%d,%d)", m, d); lg(); return d - 3; }
int party_has_item(short id) { int r = id != missing; sprintf(ftmp, " has(%x)=%d", id, r); lg(); return r; }

static unsigned char ittab[0x150 * 0x41];
static unsigned long state(void)
{
    unsigned long c = t_crc(t_crc(0, g_party, sizeof g_party), g_monsters, sizeof g_monsters);
    c = t_crc(c, g_item_charges, sizeof g_item_charges);
    return t_crc_long(t_crc_long(c, g_detect_enemies_count), g_pending_story_event);
}
static void reset(void)
{
    int m;
    memset(g_party, 0, sizeof g_party); memset(g_monsters, 0, sizeof g_monsters);
    for (m = 0; m < 4; m++) {
        g_party[m].hp_max = (short)(5 + t_rand_n(20)); g_party[m].hp = (short)(t_rand_n(2) ? g_party[m].hp_max : t_rand_n(g_party[m].hp_max));
        g_party[m].status = (unsigned short)(t_rand_n(4) << 10); g_party[m].effects = (int)(t_rand() & 0xff);
    }
    for (m = 0; m < 14; m++) g_item_charges[m] = (unsigned char)t_rand_n(3);
    g_detect_enemies_count = (short)t_rand_n(3); g_pending_story_event = 0; flog[0] = 0;
    dice_ret = 1 + (int)t_rand_n(4); rng_ret = (int)t_rand_n(0x8000);
}

int main(void)
{
    static const int ids[] = { 0x4c, 0x14a, 0x14b, 0x14c, 0x14d, 0x4e, 0x4d, 0x14e, 0x14f, 0x4b, 0x4f, 0x30 };
    static const int potions[] = { 0x3d, 0x3e, 0x40, 0x3f };
    static const int relics[] = { -1, 0x74, 0x5c, 0x76, 0x8b, 0x77 };
    int n, k, r, m; unsigned long cc;
    t_stub_counting = 1;
    t_seed(4022);
    for (k = 0; k < (int)sizeof ittab; k++) ittab[k] = (unsigned char)t_rand();
    for (k = 0; k < 0x150; k++) ittab[k * 0x41 + 0x31] = (unsigned char)(k % 14);
    P32_SET(g_item_types, (struct item_type *)ittab);

    for (n = 0, cc = 0; n < 120; n++) {                  /* charges: left, spent, the wand's missile */
        int id = ids[n % 12], left, last = -1; reset();
        left = item_charge_left(id);
        if (left) last = item_charge_spend(id);
        r = item_wand_missile(id);
        cc = t_crc(t_crc_long(t_crc_long(t_crc_long(t_crc_long(cc, left), last), r), state()), flog, strlen(flog));
        if (n < 24) t_line("charge.%d id=%x left=%d last=%d kind=%d state=%08lx", n, id, left, last, r, state());
    }
    t_line("charge.crc=%08lx", cc);
    for (n = 0, cc = 0; n < 40; n++) {                   /* detect enemies, the staff */
        reset(); m = (int)t_rand_n(4);
        member_detect_enemies(m);
        k = (int)t_rand_n(6); *(unsigned short *)(g_monsters + k * 0x16 + 0xe) = (unsigned short)(t_rand_n(2) ? 8 : t_rand_n(0x40));
        item_staff_hold(k);
        cc = t_crc(t_crc_long(cc, state()), flog, strlen(flog));
        if (n < 8) t_line("detect.%d m=%d mon=%d eff=%08x t25=%d det=%d mon=%08lx%s", n, m, k, g_party[m].effects, g_party[m].effect_timer[25], g_detect_enemies_count, t_crc(0, g_monsters + k * 0x16, 0x16), flog);
    }
    t_line("detect.crc=%08lx", cc);
    for (n = 0, cc = 0; n < 40; n++) {                   /* the potions (0x3f: no rule of its own here, nothing changes) */
        reset(); m = (int)t_rand_n(4);
        item_potion_drink(m, potions[n % 4]);
        cc = t_crc(t_crc_long(cc, state()), flog, strlen(flog));
        if (n < 8) t_line("potion.%d id=%x m=%d eff=%08x t19=%d t23=%d t24=%d giant=%d%s", n, potions[n % 4], m, g_party[m].effects, g_party[m].effect_timer[19], g_party[m].effect_timer[23], g_party[m].effect_timer[24], g_party[m].giant_strength_saved, flog);
    }
    t_line("potion.crc=%08lx", cc);
    for (n = 0, cc = 0; n < 40; n++) {                   /* the ointment (B083), the relics */
        reset(); m = (int)t_rand_n(4); missing = relics[n % 6];
        k = member_ointment_helps(m);
        r = item_relics_complete();
        cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, k), r), state()), flog, strlen(flog));
        if (n < 12) t_line("ointment.%d m=%d hp=%d/%d status=%04x helps=%d relics=%d pend=%d%s", n, m, g_party[m].hp, g_party[m].hp_max, g_party[m].status, k, r, g_pending_story_event, flog);
    }
    t_line("ointment.crc=%08lx", cc);
    t_stub_report();
    return t_done();
}
