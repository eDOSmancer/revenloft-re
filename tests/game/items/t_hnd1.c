/* The hand slots and the healing potion through their UI, CODE.2 (docs/REFACTOR.md 6.4 step 3.11, the "before" test of
   the split of hud_clear_hand, hud_set_hand_cooldown and item_potion_heal): the module m33df0 (use.c) with fakes for
   the draw page, the hand button, the page copy, the sound and the message; the game callees are the fakes of
   hndcase.c.  Per case the calls of the game callees and the CRC of the party and the portrait flags; the UI calls (the
   message text included) go to lines of their own ("ui..."), so the result lines are those hnd2 prints for the rules
   alone. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: hud_clear_hand hud_set_hand_cooldown item_potion_heal */
extern void hud_clear_hand(int, int), hud_set_hand_cooldown(int, int, int, int), item_potion_heal(int, int, short);
extern char hnd_log[]; extern int hnd_kind, hnd_member, hnd_hand, hnd_state, hnd_duration, hnd_amount; void hnd_case(void); unsigned long hnd_state_crc(void);
static char ulog[300];
static void ul(const char *s) { if (strlen(ulog) + strlen(s) < sizeof ulog - 1) strcat(ulog, s); }
void gfx_set_draw_page(int p) { p = p; ul(" page"); }
void hud_draw_hand_button(int m, int h, int s) { char b[40]; sprintf(b, " button(%d,%d,%d)", m, h, s); ul(b); }
void gfx_page_copy_region(int pg, int a, int b, int c, int d) { char t[48]; sprintf(t, " copy(%d,%d,%d,%d)", a, b, c, d); pg = pg; ul(t); }
void snd_sfx_queue(int id, int v, int c, int p) { char b[40]; sprintf(b, " sfxq(%d,%d,%d)", v, c, p); id = id; ul(b); }
void hud_msg_post(char *s) { char b[80]; sprintf(b, " msg[%.60s]", s); ul(b); }

int main(void)
{
    int n; unsigned long cc = 0, uc = 0;
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)   /* lane 4.A1d: the charge table is a member of g_combat_tables in the product, with its
       content; a zero data stub in the reference's and the phase 3 build's run of this test - the same start here */
    { extern unsigned char g_item_charges[]; memset(g_item_charges, 0, 14); }
#endif
    t_seed(3116);
    for (n = 0; n < 900; n++) {
        hnd_case(); ulog[0] = 0;
        if (hnd_kind == 0) hud_clear_hand(hnd_member, hnd_hand);
        else if (hnd_kind == 1) hud_set_hand_cooldown(hnd_member, hnd_hand, hnd_state, hnd_duration);
        else item_potion_heal(hnd_member, hnd_hand, (short)hnd_amount);
        cc = t_crc(t_crc_long(cc, hnd_state_crc()), hnd_log, strlen(hnd_log)); uc = t_crc(uc, ulog, strlen(ulog));
        if (n < 45) { t_line("hand.%d kind=%d member=%d hand=%d state=%08lx%s", n, hnd_kind, hnd_member, hnd_hand, hnd_state_crc(), hnd_log); t_line("ui.hand.%d%s", n, ulog); }
    }
    t_line("hand.crc=%08lx", cc);
    t_line("ui.hand.crc=%08lx", uc);
    return t_done();
}
