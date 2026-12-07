/* Class 3 unit test (call-log fakes), CODE.2 (docs/REFACTOR.md, section 5.5): resting in module m13a78 from the unmodified object
   build/CODE.2/cc/M13A78.OBJ.  Callees of other modules are the fakes of tests/unit/t_fk13a78.c (log of the calls); the keyboard
   (ESC ends the rest), the mouse (the confirmation dialogue), the cure spell, the damage and the placement test are scripted
   by hooks of this driver; the party, the monsters, the clocks and the level header (other modules) are data stubs set by
   field.  The module's own callees (rest_blocked, rest_count_unlearned, spell_caster_slot and the confirmation dialogue) are
   real.  The hit points of the party change through the hooks only.
   rest_cast_cure  cure spell from a slot until the member is healed or the charges are used up, the reported charge
   rest_wandering_monster  a monster of one of the three wandering types, out of sight and more than 10 cells away, moved next
                  to the party: the four candidate cells in turn (the placement fake answers from a bit mask)
   rest_party  blocked place; nothing to do; healing by time; poison and disease with both answers; healing by spells; priests
               and mages learning on the way (messages), the spell panels refreshed, the final message in hours and minutes
   Per case "nothing else changed" is a CRC of the data and bss of the module and of all data stubs, without the objects the
   function may write.  The stack garbage read as `heal` by rest_party when no caster was found (see the report) is pinned by
   filling the stack below the call with a pattern first. */
/* branch-review: rest_cast_cure CODE2 (4.S11)
 *   source: src/game/party/rest.c at phase3; case ids of tests/expected/code2/rest1.txt
 *   if#1    cell not known (0xf): return cure.5; known cure.0
 *   if#2    no casts left: return cure.empty; casts left cure.0
 *   loop#1  targets 0..3: exit at the bound cure.0 (no early exit)
 *   if#3    target alive && hurt (two operands): taken cure.0 (member 1); dead / gone cure.7 (member 0 gone, member 3 dead); at full
 *           hit points cure.4 (member 0)
 *   loop#2  while casts left && target hurt: casts run out cure.0 (three casts, 17/21); target healed cure.4; not entered cure.5
 *   if#4    not Lay on Hands && timer 0 (two operands): armed cure.0 (e=340); timer already set cure.1 (e=5); Lay on Hands cure.4 (0x57)
 *   if#5    target healed: count down cure.4 (f=1); still hurt cure.0 (f=3)
 *   mutate-branches: 10 of 10 killed (CONFIG=reference)
 *   cases added: cure.empty (4.S11)
 *   4.U1: the split (rest_cure_begin / rest_cure_cast / rest_cure_cast_done of restrule.c, the panels between them)
 *           starts from 4.S11's code above; its branches are those above with their cases, reviewed again on it
 *   mutate-branches: 10 of 10 killed (CONFIG=modular, the code the 4.U1 split starts from)
 *   4.V6: rerun on the code 4.U1 left after the driver gained the prompt.* lines (rest1's files changed): the loop
 *         over the casts and the begin test of 4.U1's form, cure.0 .. cure.7, cure.empty
 *   mutate-branches: 2 of 2 killed (CONFIG=modular, the code 4.U1 left)
 */
/* branch-review: rest_party CODE2 (4.S11)
 *   source: src/game/party/rest.c at phase3; case ids of tests/expected/code2/rest1.txt (rest.0 .. rest.25; 12 .. 25 added)
 *   if#1    rest_blocked: refused rest.0; allowed rest.1
 *   loop#1  members 0..3 (paralysis): exit at the bound rest.1
 *   if#2    paralysed: cleared rest.10 (member 2); not paralysed rest.1
 *   loop#2  members 0..3 (what to recover): exit at the bound rest.1
 *   if#3    alive && hurt (two operands): counted rest.2; dead rest.12 (member 0); healthy rest.1
 *   if#4    at full hit points && poisoned / diseased (two operands): counted rest.13 (member 0); hurt and poisoned rest.3; healthy rest.1
 *   if#5    alive (the spell books): rest.7; dead rest.21 (member 3, a dead mage)
 *   loop#3  spell levels 0..7: exit at the bound rest.7
 *   loop#4  spells 0..9: exit at the bound rest.7
 *   if#6    mage caster: rest.9; not rest.7
 *   if#7    mage cell known && memorised != left (two operands): rest.9; unknown / equal rest.1 rest.21
 *   if#8    left > memorised: clamped rest.21 (level 5 cell 9: 5 > 2); else counted rest.9
 *   if#9    priest / paladin caster: rest.7; not rest.1
 *   if#10   priest cell known && memorised != left (two operands): rest.9 (cell [0][4]); equal rest.12 (the cleric with no spells)
 *   if#11   left > memorised: clamped rest.22 (cell [2][2]: 4 > 1); else ready minute 720 rest.9
 *   if#12   ready minute set: priest pending rest.9; not rest.1
 *   if#13   someone hurt: ask about healing rest.7; nobody rest.1
 *   loop#5  members 0..3 (the healing prompt): exit at the bound rest.2 (no caster); early exit (break) rest.7
 *   if#14   alive: rest.7; dead rest.10 (member 3)
 *   if#15   priest caster (spell_caster_slot >= 0): rest.7; not rest.2
 *   if#16   one of the four healing cells: asked rest.7 ([0][1]) rest.14 ([3][0]) rest.17 ([4][0]) rest.18 ([5][0]) rest.19;
 *           not asked rest.15 (all known but [0][1] empty) rest.16 (none known); eight operands, B035: the second operand of
 *           each pair re-reads cell [0][1]
 *   if#17   paladin (member_has_class): asked rest.25 (member 2); not rest.2
 *   loop#6  do .. while no Esc: ends by Esc rest.2; ends by break rest.1 (nothing to recover)
 *   if#18   nothing to recover (three operands): break rest.1 rest.24; hurt rest.2; mage pending rest.21; priest pending rest.22
 *   loop#7  ten minutes: exit at the bound rest.2
 *   if#19   hour 0 (midnight refresh): rest.12 (starts at hour 0); not rest.2
 *   loop#8  members 0..3 (midnight refresh): exit at the bound rest.12
 *   if#20   alive: rest.12 (members 1..3); dead rest.12 (member 0)
 *   if#21   class 0 paladin: refreshed rest.12 (member 2); not rest.12 (member 3)
 *   if#22   priest caster: refreshed rest.12 (member 3, cleric); not rest.12 (member 1)
 *   if#23   eight hours over: time up rest.9; not yet rest.3
 *   if#24   sky && 4 per cent && a wandering monster arrives (three operands): rest ends rest.20; no sky rest.2; the roll fails rest.20
 *           (34 steps before the monster came)
 *   loop#9  members 0..3 (poison / disease): exit at the bound rest.3
 *   if#25   alive: rest.3; dead rest.10
 *   if#26   poisoned: damaged rest.3; not rest.5
 *   if#27   hit points 1 (would die): leaves the counts rest.23 (member 0); not rest.3
 *   if#28   first poisoning: prompt rest.3; told already rest.13 (second step)
 *   if#29   answered stop: return rest.4; continue rest.3
 *   if#30   diseased: damaged rest.5; not rest.3
 *   if#31   hit points <= 3: leaves the counts rest.5 (2/22) rest.23 (3/21); above 3: no case (the inverted jump is killed by rest.5)
 *   if#32   first disease: prompt rest.5; told already rest.5 (second step)
 *   if#33   answered stop: return rest.6; continue rest.5
 *   if#34   heal_wanted (B035: unassigned when nobody was asked; the stack below the call is filled first, rest.2 / rest.3): cast
 *           rest.7; not rest.8 (answered no)
 *   loop#10 members 0..3 (healing casts): exit at the bound rest.7
 *   if#35   alive: rest.7; dead rest.10
 *   if#36   priest caster: casts rest.7; not rest.7 (members 1..3)
 *   if#37   paladin: Lay on Hands rest.25; not rest.7
 *   if#38   full hour: rest.25 (the paladin's cell refilled at 60, 120 ..); not rest.3
 *   loop#11 members 0..3 (hourly paladin refresh): exit at the bound rest.25
 *   if#39   not gone && class 0 paladin (two operands): rest.25 (member 2); gone rest.13 (member 1); other classes rest.25
 *   if#40   hurt && a full day (two operands): heal by time rest.2 rest.24; nobody hurt rest.22; not a full day rest.3
 *   loop#12 members 0..3 (heal by time): exit at the bound rest.2
 *   if#41   alive && hurt (two operands): +3 rest.2; dead rest.24 (member 2); healthy rest.24 (member 1)
 *   if#42   healed to the maximum: rest.24; still hurt rest.2
 *   if#43   time up: relearn rest.9; not rest.3
 *   if#44   priest pending: rest.9; not rest.21
 *   loop#13 members 0..3 (priests): exit at the bound rest.9
 *   if#45   alive && priest / paladin && ready minute set && passed (four operands): relearn rest.9; dead rest.22 (member 3);
 *           not a caster rest.9 (member 1); not set rest.22 (member 2 before 720); not passed rest.22
 *   loop#14 spell levels 0..7: exit at the bound rest.9
 *   loop#15 spells 0..9: exit at the bound rest.9
 *   if#46   known && left != memorised (two operands): relearned and announced rest.9; equal / unknown rest.9 (the other cells)
 *   if#47   mage pending: rest.9; not rest.22
 *   loop#16 members 0..3 (mages): exit at the bound rest.9
 *   if#48   alive && mage caster (two operands): rest.9 (member 1); dead mage rest.21 (member 3); not a mage rest.9 (member 0)
 *   loop#17 spell levels < ready levels && < 8 (two operands): bound by the ready levels rest.21; by 8 rest.21 (long rest);
 *           early exit (if#50) rest.9
 *   loop#18 spells 0..9: exit at the bound rest.21 (a level with nothing left to learn); early exit (break) rest.9
 *   if#49   known && left != memorised (two operands): one use relearned rest.9; equal rest.21
 *   if#50   i != 10 (a spell was learned): break rest.9; not rest.21
 *   if#51   a key waiting after the loop: eaten rest.2 (Esc); none rest.1
 *   if#52   anything relearned: refresh the panels rest.9; not rest.2
 *   if#53   left panel open: rebuilt rest.9 (spellopen=2); closed rest.2
 *   if#54   right panel open: rebuilt rest.11 (spellopen=2,2); closed rest.9
 *   if#55   whole hours: "RESTED .. HOURS .. MINUTES" rest.2; minutes only rest.3
 *   mutate-branches: 101 of 101 killed (CONFIG=reference)
 *   cases added: rest.12 .. rest.25 (4.S11)
 *   4.V2: the peeks and the final key read as engine events: loop#6 ends on `!eng_next_event(&ev, ENG_EVENT_PEEK) ||
 *           ev.code != KEY_ESCAPE` for `eng_key_peek() != KEY_ESCAPE`, one operand more: no key waiting (goes on)
 *           rest.2; Esc (ends) rest.2; another key waiting (goes on) rest.26.  if#51 `if (eng_next_event(PEEK))` takes
 *           the key with a wait event: the same condition as `if (eng_key_peek())`, cases as above.  The other branches
 *           are those above with the same cases (reviewed after the change, on 2026-11-25:
 *           link/modular/transition-2a.txt)
 *   cases added: rest.26 (4.V2 review, after the fact)
 *   mutate-branches: 102 of 102 killed (CONFIG=modular, 4.V2's code: the 101 sites above and the added operand)
 *   4.U1: the rule / UI split starts from 4.V2's code above (the steps of include/c2rest.h take the rules, rest_party
 *           keeps the prompts, panels, announcements and key events in their order); its branches are those above with
 *           their cases, reviewed again on that code (loop#6 / if#51 in the 4.V2 form)
 *   mutate-branches: 102 of 102 killed (CONFIG=modular, the code the 4.U1 split starts from)
 *   4.V6: the code 4.U1 left (the steps of c2rest.h; the branches are those above, the prompt choice now one ?:);
 *         the change: rest_step_time / party_expire_effects here / rest_step_wander (the expiry between the minutes and
 *         the wandering monster, as before) and the poison / disease damage dealt here on REST_DAMAGE (combat_damage_member,
 *         then the rule goes on) - the logged calls in their order: rest.3 .. rest.6, rest.13, rest.23 (poison, disease),
 *         rest.20 (monster), rest.2 rest.24 (time)
 *   cond#1  ask == REST_ASK_POISON ? poisoned : diseased prompt: poisoned prompt.3 prompt.4 prompt.13; diseased prompt.5 prompt.6;
 *           both prompt.23
 *   cases added: prompt.* (4.V6: the text the confirmation dialogue shows; the survivor +0xb9 jne of the first run, the
 *           ?: above, is killed by them)
 *   mutate-branches: 20 of 20 killed (CONFIG=modular, the code 4.U1 left)
 *   4.X1: today's code (the record carries its code key since lane 4.X1, phase4-rules section 2 step 4; run again on
 *          the build of 2026-12-01): mutate-branches: 21 of 21 killed (CONFIG=modular)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "records.h"
#include "codes.h"
#include "t.h"
/* covers: rest_cast_cure rest_wandering_monster rest_party */
extern struct party_member g_party[4];
extern void rest_party(void); extern int rest_cast_cure(int a, int b, int c, int d, int *e, int *f, int g), rest_wandering_monster(void);
extern int g_draw_page, g_palette_set, g_time_of_day, g_game_clock, g_level, g_party_x, g_party_y, g_rest_enclosed, g_spellpanel_member, g_spellpanel_member_1; extern char *g_res_base_hud;
extern unsigned char g_portrait_dirty, g_spellpanel_open, g_spellpanel_open_1, g_monsters[], g_level_map[];
extern unsigned char g_mouse_col[2], g_mouse[2], g_mouse_buttons[2]; extern char g_text_buf[177];
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int), (*fk_fn_pf_key_peek)(int, int, int, int, int, int), (*fk_fn_spell_apply_cure)(int, int, int, int, int, int),
           (*fk_fn_combat_damage_member)(int, int, int, int, int, int), (*fk_fn_move_can_stand_at)(int, int, int, int, int, int), (*fk_fn_member_has_class)(int, int, int, int, int, int),
           (*fk_fn_clock_set)(int, int, int, int, int, int), (*fk_fn_text_draw_centred)(int, int, int, int, int, int);
extern void fk_L(const char *fmt, ...);

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{ return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n); }

typedef struct { int r, row, col; } ms_t;
static ms_t script[16]; static int nscript, pos; static int nkeys, kcalls, other_from, other_to;
static int h_poll(int a, int b, int c, int d, int e, int f) { ms_t *m; if (pos >= nscript) return 0; m = &script[pos++]; *(short *)g_mouse = (short)m->row; *(short *)g_mouse_col = (short)m->col; return m->r; }
static void ms(int r, int row, int col) { script[nscript].r = r; script[nscript].row = row; script[nscript++].col = col; }
static int h_key(int a, int b, int c, int d, int e, int f) { kcalls++; return kcalls > nkeys ? 0x1b : kcalls >= other_from && kcalls < other_to ? 0x41 : 0; }     /* nkeys idle polls (key 65 at polls other_from .. other_to - 1: case 26), then ESC for good */
static int curebonus;
static int h_cure(int spell, int k, int caster, int d, int e, int f) { g_party[k].hp = (short)(g_party[k].hp + curebonus); if (g_party[k].hp > g_party[k].hp_max) g_party[k].hp = g_party[k].hp_max; return 0; }
static int h_dmg(int k, int dmg, int c, int d, int e, int f) { g_party[k].hp = (short)(g_party[k].hp - dmg); if (g_party[k].hp < 1) g_party[k].hp = 1; return 0; }
static unsigned stand_mask; static int stand_calls;
static int h_stand(int y, int x, int who, int d, int e, int f) { int r = (int)((stand_mask >> stand_calls) & 1); stand_calls++; fk_L("[stand %d]", r); return r; }
static int warrior_k = -1;
/* the texts the confirmation dialogue shows (text_draw_centred), per rest_party case: which prompt was asked (lane 4.V6;
   the fake's log line has only `msg != 0`) - printed after the cases, so that their lines stay as they were */
static char prompts[27][120];
static int prompt_case = -1;
static int h_text(int x, int y, int w, int msg, int e, int f)
{
    char *p;
    if (prompt_case < 0 || !msg) return 0;
    p = prompts[prompt_case];
    if (strlen(p) + 40 < sizeof prompts[0]) sprintf(p + strlen(p), " [%.30s]", (char *)msg);
    return 0;
}
static int h_class(int k, int cls, int c, int d, int e, int f) { return k == warrior_k && cls == 1; }
static void rep(const char *tag)
{
    if (fk_len < 600) t_line("%s calls=%d log:%s", tag, fk_calls, fk_lg);
    else t_line("%s calls=%d crc=%08lx head:%.240s", tag, fk_calls, fk_crc, fk_lg);
}
/* the stack below rest_party's frame filled (B035): a call of its own, below the caller's frame - lane 5.E: gcc inlines a static
   function called once into the caller (-O1), which put the array into main's frame, above rest_party's */
#ifdef __GNUC__
__attribute__((noinline))
#endif
static void poison(int v) { volatile int a[600]; int i; for (i = 0; i < 600; i++) a[i] = v; }
static void hps(char *s) { int k; s[0] = 0; for (k = 0; k < 4; k++) sprintf(s + strlen(s), " %d/%d", g_party[k].hp, g_party[k].hp_max); }
static void healthy_party(void)
{
    int k; memset(g_party, 0, sizeof g_party);
    for (k = 0; k < 4; k++) { g_party[k].cls[0] = g_party[k].cls[1] = g_party[k].cls[2] = -1; g_party[k].hp = g_party[k].hp_max = (short)(20 + k); g_party[k].level[0] = 4; g_party[k].name[0] = (char)('A' + k); g_party[k].name[1] = 0; }
    g_level = 0xb; g_party_x = 5 << 16; g_party_y = 8 << 16; g_level_header.sky_set = 0xff; g_game_clock = 1000; g_time_of_day = 0x20000 + 100; g_draw_page = 0; g_rest_enclosed = 7;
    g_spellpanel_open = 0; g_spellpanel_open_1 = 0;
}

int main(void)
{
    int bad = 0, i, k, r, e1, e2; unsigned long before, after; t_span ex[12]; char s[160], t2[100];
    t_check("region m13a78.data known", t_region("m13a78.data", &dlo, &dhi), 1);
    t_check("region m13a78.bss known", t_region("m13a78.bss", &blo, &bhi), 1);
    t_stub_counting = 1; g_res_base_hud = (char *)1000; g_palette_set = 3;
    fk_fn_mouse_poll_buttons = h_poll; fk_fn_pf_key_peek = h_key; fk_fn_spell_apply_cure = h_cure; fk_fn_combat_damage_member = h_dmg; fk_fn_move_can_stand_at = h_stand; fk_fn_member_has_class = h_class;
    ex[0].p = &g_draw_page; ex[0].n = 4; ex[1].p = g_party; ex[1].n = sizeof g_party; ex[2].p = &g_time_of_day; ex[2].n = 4; ex[3].p = &g_game_clock; ex[3].n = 4; ex[4].p = &g_portrait_dirty; ex[4].n = 4;
    ex[5].p = g_text_buf; ex[5].n = 177; ex[6].p = &g_rest_enclosed; ex[6].n = 4; ex[7].p = &g_spellpanel_open; ex[7].n = 1; ex[8].p = &g_spellpanel_open_1; ex[8].n = 1;
    ex[9].p = g_mouse; ex[9].n = 2; ex[10].p = g_mouse_col; ex[10].n = 2; ex[11].p = g_monsters; ex[11].n = 0;

    /* ---- rest_cast_cure: the slot, the member, the target hit points, the report flags */
    for (k = 0; k < 8; k++) {
        int e = (k & 1) ? 5 : 0, f = 3, a = k % 3, row = k % 2 ? 3 : 0, idx = k % 2 ? 0 : 1; unsigned char *cell;
        healthy_party(); g_party[1].hp = 5; g_party[2].hp = 10; g_party[3].status = MEMBER_DEAD; g_party[3].hp = 1; g_party[0].status = (unsigned short)(k == 7 ? MEMBER_GONE : 0);
        curebonus = k < 4 ? 4 : 30;
        cell = (unsigned char *)&g_party[a].priest_spell[row][idx]; *cell = (unsigned char)(k == 5 ? 0x0f : k == 6 ? 0x30 : 0x35);
        e1 = e; e2 = f; fk_reset(); before = snap(ex, 12); r = rest_cast_cure(a, row, idx, k == 4 ? 0x57 : 0x51, &e1, &e2, 100 + k); after = snap(ex, 12);
        if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        hps(t2); sprintf(s, "cure.%d", k); rep(s); t_line("  returned %d e=%d f=%d cell=%02x hp%s", r, e1, e2, *cell, t2);
    }
    /* a known cell without casts left: nothing cast, 0 */
    { unsigned char *cell; healthy_party(); g_party[1].hp = 5; cell = (unsigned char *)&g_party[0].priest_spell[0][1]; *cell = 0x05; e1 = 0; e2 = 3; fk_reset(); before = snap(ex, 12);
      r = rest_cast_cure(0, 0, 1, 0x51, &e1, &e2, 100); after = snap(ex, 12); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
      hps(t2); rep("cure.empty"); t_line("  returned %d e=%d f=%d cell=%02x hp%s", r, e1, e2, *cell, t2); }
    /* ---- rest_wandering_monster */
    for (k = 0; k < 20; k++) {
        unsigned char *m; healthy_party(); memset(g_monsters, 0, 4 * 0x16); memset(g_level_map, 0, 64);
        g_level_header.respawn_types[0] = 3; g_level_header.respawn_types[1] = 4; g_level_header.respawn_types[2] = 5; g_level_header.n_monsters = 4;
        for (i = 0; i < 4; i++) {
            m = g_monsters + i * 0x16; *(int *)(m + 4) = (30 + i) << 16 | 0x1111; *(int *)m = (30 + (k & 1 ? i : 0)) << 16 | 0x2222;
            *(unsigned short *)(m + 12) = (unsigned short)i; *(unsigned short *)(m + 14) = (unsigned short)(3 + (i + k) % 4);
        }
        if (k & 2) g_monsters[11] |= 2;                         /* the first one dead */
        if (k & 4) g_level_map[1] = 0x40;                       /* the second one in sight */
        if (k & 8) *(int *)(g_monsters + 0x16 * 2) = 8 << 16;   /* the third one within 10 rows */
        if (k == 16) for (i = 0; i < 4; i++) *(unsigned short *)(g_monsters + i * 0x16 + 14) = 9;
        if (k == 17) memset(g_level_map, 0x40, 8);
        if (k == 18) for (i = 0; i < 4; i++) *(int *)(g_monsters + i * 0x16 + 4) = 6 << 16;
        if (k == 19) for (i = 0; i < 4; i++) g_monsters[i * 0x16 + 11] |= 2;
        stand_mask = (unsigned)(k * 7 + 1); stand_calls = 0; ex[11].n = 4 * 0x16;
        fk_reset(); before = snap(ex, 12); r = rest_wandering_monster(); after = snap(ex, 12); ex[11].n = 0;
        { unsigned long c = 0; c = t_crc(0, g_monsters, 4 * 0x16); sprintf(s, "wander.%d", k); rep(s); t_line("  returned %d stand calls %d monsters crc=%08lx st=%d,%d,%d,%d", r, stand_calls, c, (g_monsters[11] >> 4) & 3, (g_monsters[0x16 + 11] >> 4) & 3, (g_monsters[0x2c + 11] >> 4) & 3, (g_monsters[0x42 + 11] >> 4) & 3); }
        if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
    }
    /* ---- rest_party (cases 12 .. 25 added by lane 4.S11 for the branch review; 26 for the 4.V2 review) */
    for (k = 0; k < 27; k++) {
        healthy_party(); stand_mask = 0; stand_calls = 0; curebonus = 6; nkeys = 3; kcalls = 0; other_from = other_to = -1; nscript = 0; pos = 0; srand(77 + k); g_level_header.n_monsters = 0; memset(g_level_map, 0, 64);
        g_portrait_dirty = 0; warrior_k = k == 11 ? 3 : -1;
        switch (k) {
        case 0: g_level = 0x1d; g_party_x = 0x50 << 16; break;                                       /* blocked: message only */
        case 1: break;                                                                              /* nothing to do */
        case 2: g_party[0].hp = 5; g_party[1].hp = 3; nkeys = 150; break;                           /* hurt, no casters: heals by time (1440 minutes) */
        case 3: g_party[1].status = MEMBER_POISONED; g_party[1].hp = 3; g_party[0].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;     /* poison, continue */
        case 4: g_party[1].status = MEMBER_POISONED; g_party[1].hp = 3; g_party[0].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0x70); break;     /* poison, stop */
        case 5: g_party[2].status = MEMBER_DISEASED; g_party[2].hp = 2; g_party[3].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;     /* disease, continue */
        case 6: g_party[2].status = MEMBER_DISEASED; g_party[2].hp = 2; g_party[3].hp = 9; nkeys = 5; ms(0, 0, 0); ms(1, 0xd0, 0x70); break;     /* disease, stop */
        case 7: case 8: case 9: case 10: case 11:                                                   /* priests heal; mages / priests learn */
            g_party[0].cls[0] = 3; g_party[0].caster = CASTER_PRIEST; g_party[0].level[0] = 3; g_party[0].priest_spell[0][1].memorised = 3; g_party[0].priest_spell[0][1].left = 3;
            g_party[1].hp = 6; g_party[3].hp = 8; nkeys = 3; ms(0, 0, 0); ms(1, 0xd0, k == 8 ? 0x70 : 0xb0);
            if (k >= 9) { g_party[1].cls[0] = 4; g_party[1].caster = CASTER_MAGE; g_party[1].mage_spell[1][2].memorised = 2; g_party[1].mage_spell[1][2].left = 0; g_party[1].mage_spell[0][0].memorised = 1; g_party[1].mage_spell[0][0].left = 0;
                          g_party[0].priest_spell[2][3].memorised = 1; g_party[0].priest_spell[2][3].left = 0; g_party[0].priest_spell[0][4].memorised = 2; g_party[0].priest_spell[0][4].left = 1; nkeys = 60; g_spellpanel_open = 1; g_spellpanel_member = 1; g_spellpanel_open_1 = (unsigned char)(k == 11); g_spellpanel_member_1 = 0; }
            if (k == 10) { g_party[2].cls[0] = CLASS_PALADIN; g_party[2].status = MEMBER_PARALYSED; g_party[3].status = MEMBER_DEAD; }
            break;
        case 12:                                                                                    /* from hour 0: the midnight refresh, a paladin, a cleric; hourly paladin refresh */
            g_time_of_day = 0x100; g_party[1].hp = 3; g_party[2].cls[0] = CLASS_PALADIN; g_party[3].cls[0] = CLASS_CLERIC; g_party[3].caster = CASTER_PRIEST; g_party[3].level[0] = 2;
            g_party[0].status = MEMBER_DEAD; g_party[0].cls[0] = CLASS_PALADIN; nkeys = 10; break;
        case 13:                                                                                    /* poisoned at full hit points; a gone paladin */
            g_party[0].status = MEMBER_POISONED; g_party[1].status = MEMBER_GONE; g_party[1].cls[0] = CLASS_PALADIN; g_party[1].hp = 4; nkeys = 8; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;
        case 14: case 15: case 16: case 17: case 18: case 19:                                       /* the healing prompt: which cells of a cleric are known */
            { static const unsigned char c01[] = { 0x0f, 0x00, 0x0f, 0x0f, 0x0f, 0x22 }, c30[] = { 0x01, 0x00, 0x0f, 0x0f, 0x0f, 0x0f }, c40[] = { 0x0f, 0x00, 0x0f, 0x01, 0x0f, 0x0f }, c50[] = { 0x0f, 0x00, 0x0f, 0x0f, 0x01, 0x0f };
              int v = k - 14; unsigned char *b = (unsigned char *)g_party[0].priest_spell;
              g_party[0].cls[0] = CLASS_CLERIC; g_party[0].caster = CASTER_PRIEST; g_party[0].level[0] = 3; g_party[1].hp = 5;
              b[0 * 10 + 1] = c01[v]; b[3 * 10 + 0] = c30[v]; b[4 * 10 + 0] = c40[v]; b[5 * 10 + 0] = c50[v]; nkeys = 1; ms(0, 0, 0); ms(1, 0xd0, 0x70); }
            break;
        case 20:                                                                                    /* a sky: a wandering monster ends the rest */
            g_level_header.sky_set = 0; g_party[1].hp = 3; nkeys = 200; stand_mask = 1;
            g_level_header.respawn_types[0] = 3; g_level_header.respawn_types[1] = 3; g_level_header.respawn_types[2] = 3; g_level_header.n_monsters = 1;
            memset(g_monsters, 0, 0x16); *(int *)g_monsters = 40 << 16; *(int *)(g_monsters + 4) = 40 << 16; *(unsigned short *)(g_monsters + 14) = 3; break;
        case 21:                                                                                    /* a mage relearning three levels over a long rest; a dead mage */
            g_party[1].cls[0] = CLASS_MAGE; g_party[1].caster = CASTER_MAGE; g_party[1].level[0] = 9; g_party[1].hp = 7;
            for (i = 0; i < 3; i++) { g_party[1].mage_spell[i][0].memorised = 3; g_party[1].mage_spell[i][0].left = 0; g_party[1].mage_spell[i][4].memorised = 1; g_party[1].mage_spell[i][4].left = 0; }
            g_party[1].mage_spell[4][9].memorised = 2; g_party[1].mage_spell[4][9].left = 5;
            g_party[3].cls[0] = CLASS_MAGE; g_party[3].caster = CASTER_MAGE; g_party[3].status = MEMBER_DEAD; g_party[3].mage_spell[0][0].memorised = 2; nkeys = 120; break;
        case 22:                                                                                    /* a priest relearning; a priest still busy; a dead priest */
            g_party[0].cls[0] = CLASS_CLERIC; g_party[0].caster = CASTER_PRIEST; g_party[0].level[0] = 5; g_party[0].priest_spell[1][3].memorised = 2; g_party[0].priest_spell[1][3].left = 0;
            g_party[0].priest_spell[2][2].memorised = 1; g_party[0].priest_spell[2][2].left = 4;
            g_party[2].cls[0] = CLASS_PALADIN; g_party[2].caster = CASTER_PALADIN; g_party[2].priest_spell[0][2].memorised = 1; g_party[2].priest_spell[0][2].left = 0;
            g_party[3].caster = CASTER_PRIEST; g_party[3].status = MEMBER_DEAD; g_party[3].priest_spell[0][0].memorised = 1; nkeys = 120; break;
        case 23:                                                                                    /* poisoned and diseased members dying on the way (their spells leave the counts) */
            g_party[0].cls[0] = CLASS_MAGE; g_party[0].caster = CASTER_MAGE; g_party[0].mage_spell[0][1].memorised = 2; g_party[0].mage_spell[0][1].left = 0; g_party[0].status = MEMBER_POISONED; g_party[0].hp = 1;
            g_party[1].cls[0] = CLASS_CLERIC; g_party[1].caster = CASTER_PRIEST; g_party[1].priest_spell[0][3].memorised = 2; g_party[1].priest_spell[0][3].left = 1; g_party[1].status = MEMBER_DISEASED; g_party[1].hp = 3;
            nkeys = 6; ms(0, 0, 0); ms(1, 0xd0, 0xb0); ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;
        case 24:                                                                                    /* healing by time with a member at full hit points among the hurt, 3 days */
            g_party[0].hp = 2; g_party[1].hp = 20; g_party[2].status = MEMBER_DEAD; g_party[2].hp = 3; nkeys = 500; break;
        case 25:                                                                                    /* a paladin heals with Lay on Hands, regained every hour */
            warrior_k = 2; curebonus = 1; g_party[0].cls[0] = CLASS_CLERIC; g_party[0].caster = CASTER_PRIEST; g_party[0].level[0] = 3; g_party[0].priest_spell[0][1].memorised = 1; g_party[0].priest_spell[0][1].left = 1;
            g_party[2].cls[0] = CLASS_PALADIN; g_party[2].priest_spell[0][7].memorised = 1; g_party[2].priest_spell[0][7].left = 1; g_party[1].hp = 5; nkeys = 30; ms(0, 0, 0); ms(1, 0xd0, 0xb0); break;
        case 26:                                                                                    /* hurt, no casters: the key 65 waits at polls 3 .. 6 (no Esc: the rest goes on), Esc at poll 11 (4.V2) */
            g_party[0].hp = 5; g_party[1].hp = 3; nkeys = 10; other_from = 3; other_to = 7; break;
        }
        ex[11].n = k == 20 ? 0x16 : 0;                  /* case 20 moves the wandering monster */
        fk_reset(); before = snap(ex, 12);
        poison(k % 2 ? -1 : 0);              /* behind snap(): its frames would leave their own values in the slot (step 3.10) */
        prompt_case = k; fk_fn_text_draw_centred = h_text;
        rest_party(); fk_fn_text_draw_centred = 0; prompt_case = -1; after = snap(ex, 12); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        hps(t2); sprintf(s, "rest.%d", k); rep(s);
        t_line("  clock=%d tod=%x keys=%d script used %d of %d text=[%s] hp%s status %x %x %x %x spellopen=%d,%d party crc=%08lx", g_game_clock, g_time_of_day, kcalls, pos, nscript, g_text_buf, t2,
               g_party[0].status, g_party[1].status, g_party[2].status, g_party[3].status, g_spellpanel_open, g_spellpanel_open_1, t_crc(0, g_party, sizeof g_party));
    }
    for (k = 0; k < 27; k++) if (prompts[k][0]) t_line("prompt.%d%s", k, prompts[k]);      /* 4.V6 */
    t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
