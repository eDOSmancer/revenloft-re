/* The attribute editor through its UI, CODE.1 (docs/REFACTOR.md 6.4 step 3.11, the "before" test of the split of
   chargen_edit_attributes): the module m10010 (chargen.c) with the logging fakes of f_chgen.c / fchgen.c for drawing,
   sprites, cursor and cards, the cursor poll scripted from the case of stedcase.c: a click on the stat panel (card 8)
   at the case's column, the raise (card 7) and lower (card 9) clicks with the case's buttons, then the back card.
   Per case the member's scores and hit points after all actions and the CRC of its record; the fake log goes to a
   line of its own
   ("ui..."), so the result lines are those sted2 prints for the rules alone. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* covers: chargen_edit_attributes */
struct fev { int ret, x, y, btn; };
void fscript_poll(const struct fev *e, int n); void fscript_keys(const int *k, int n); void flog_reset(void); extern int flog_n; extern unsigned long flog_crc;
void fset_res(int w, int h); void fpool_reset(void);
extern void chargen_edit_attributes(void);
extern struct party_member g_chargen_party[4]; extern int g_stat_selected, g_card_pos[];
struct sted_act { int raise, button; };
extern int sted_slot, sted_x, sted_nact; extern struct sted_act sted_act[5]; void sted_case(void); unsigned long sted_state(void);
void fscript_file(const char *name, const unsigned char *img, unsigned n);
extern int g_chargen_text_fd, g_card_state[], g_card_sprites[]; extern P32T(void) g_card_sprite_name;
static struct fev evb[64]; static int nev;
static unsigned char timg[1000];
static void mk_text(void)              /* the text file T (as in t_chgen6.c) */
{
    int k, pos = 4 + 4 * 64; char s[12];
    for (k = 0; k < 64; k++) {
        int i, n; timg[4 + 4 * k] = (unsigned char)pos; timg[5 + 4 * k] = (unsigned char)(pos >> 8);
        sprintf(s, k & 1 ? "T%d X" : "T%d", k); n = (int)strlen(s); timg[pos] = (unsigned char)n; timg[pos + 1] = 0;
        for (i = 0; i < n; i++) timg[pos + 2 + i] = (unsigned char)(s[i] ^ 0xdc);
        pos += 2 + n;
    }
}
static void e_click(int x, int y, int b) { int i; for (i = 0; i < 2; i++) { evb[nev].ret = 0; evb[nev].x = evb[nev].y = evb[nev].btn = 0; nev++; } evb[nev].ret = 1; evb[nev].x = x; evb[nev].y = y; evb[nev++].btn = b; }

int main(void)
{
    int n, k; unsigned long cc = 0, uc = 0; struct party_member *p;
    t_stub_counting = 1; mk_text();
    t_seed(3112);
    for (n = 0; n < 600; n++) {
        sted_case(); nev = 0;
        fscript_file("T", timg, sizeof timg); g_chargen_text_fd = 9; fset_res(0x30, 5); fpool_reset();
        memset(g_card_state, 0, 12 * 8); for (k = 0; k < 9; k++) { g_card_state[2 * k] = 0x15; g_card_state[2 * k + 1] = -1; }
        g_stat_selected = -1; P32_SET(g_card_sprite_name, 0); g_card_sprites[0] = 0;
        e_click(sted_x, g_card_pos[15] + 5, 1);
        for (k = 0; k < sted_nact; k++) e_click(g_card_pos[sted_act[k].raise ? 12 : 16] + 5, g_card_pos[sted_act[k].raise ? 13 : 17] + 5, sted_act[k].button);
        e_click(0x114, 0x10c, 1);
        fscript_poll(evb, nev); fscript_keys(0, 0); flog_reset();
        chargen_edit_attributes();
        p = &g_chargen_party[sted_slot];
        cc = t_crc_long(cc, sted_state()); uc = t_crc_long(t_crc_long(uc, flog_n), flog_crc);
        if (n < 60) {
            t_line("sted.%d slot=%d race=%d cls=%d,%d,%d x=%d acts=%d -> str=%d/%d abil=%d,%d,%d,%d,%d hpmax=%d sel=%d state=%08lx", n, sted_slot, p->race, p->cls[0], p->cls[1], p->cls[2], sted_x, sted_nact,
                   p->ability[0][0], p->ability[6][0], p->ability[1][0], p->ability[2][0], p->ability[3][0], p->ability[4][0], p->ability[5][0], p->hp_max, g_stat_selected, sted_state());
            t_line("ui.sted.%d n=%d crc=%08lx", n, flog_n, flog_crc);
        }
    }
    t_line("sted.crc=%08lx", cc);
    t_line("ui.sted.crc=%08lx", uc);
    return t_done();
}
