/* Class 3 unit test with fakes, CODE.2: the message strip, the party speech and the story events of m2c0c0 (unmodified
   object; its own data and bss are real: quest flags, party records, message state, clocks).  Everything outside the
   module is a driver-side fake: drawing and page calls only COUNT (their arguments go into a running CRC, printed per
   case), the calls that identify what happens are LOGGED: the string text (dialogue_expand_alternatives), the portrait
   picture, the voice, the NPC / item queries, the damage, the ring checks, the triggers.  The string file is an in-memory
   file of 900 strings in the game's format (offset table, 16-bit length, bytes XOR 0xdc).  The mouse is scripted so that
   the click wait of hud_party_say ends.
   hud_msg_draw / hud_msg_expire / hud_msg_update  pending message, deadline before / at / after the tick, redraw
   res_string_get                 strings 0, 7, 399 (empty), the buffer terminator
   hud_party_say                  every member, possessed or not, with and without a voice
   story_party_remark             flag f (-1 or one-shot), the four (condition, string) pairs: any member (33), none (-1), searched conditions
   story_event_dispatch           every pending event 0 .. 130 and 9999 on seeded parties and flag sets
   party_poison_disease_tick      poison / disease bits x slow bit x phase
   clock_advance_time             hour and effect timers, midnight refresh, ring healing
   script_run_timed_triggers      phases 0..4 and the 180 tick period
   story_party_remark, story_event_dispatch call hud_party_say and the party search functions of the same module (real). */
/* branch-review: party_poison_disease_tick CODE2 (4.S11)
 *   source: src/game/party/party.c at phase3; case ids of tests/expected/code2/story1.txt (72 seeded cases, CRC line
 *           "poison tick 72 cases"; six printed "poison states=" lines; eight "poison phase=" lines for the slow bit)
 *   loop#1  members 0..3: exit at the bound poison (states=2: member 0 diseased, the loop runs on); early exit by if#3 poison (phase=1)
 *   if#1    status & 0xc000 (dead / gone): skipped poison (states=4, 0x4800 / 0x8400); not taken poison (states=2)
 *   if#2    poisoned 0x800: taken poison (phase=0 damage(1,1)); not taken poison (states=2: diseased only)
 *   if#3    slow bit && tick % 4: return poison (phase=1 slow=1, empty log); slow bit clear poison (phase=0); tick % 4 == 0 with
 *           the slow bit in the 72 cases (tick 0, 4, 8) poison (mutations +0x4e, +0x5b killed)
 *   if#4    diseased 0x400: taken poison (states=2 damage(0,3)); not taken poison (phase=0)
 *   mutate-branches: 18 of 18 killed (CONFIG=reference)
 */
/* branch-review: clock_advance_time CODE2 (4.S11)
 *   source: src/game/clock/clock.c at phase3; case ids of tests/expected/code2/story1.txt (32 "clock gap=" cases: gaps 0 .. 0x1500
 *           x first phase -1 .. 2 x time of day 23:00 / ffff:0000 x ring masks; "clock.party" the whole party after each case)
 *   if#1    phase == -1: taken clock (phase0=-1 -> phase=0); not taken clock (phase0=0)
 *   if#2    clock - hour mark >= one hour: taken clock (gap=438); not taken clock (gap=437)
 *   loop#1  while elapsed >= one hour: once clock (gap=438), twice clock (gap=870); exit clock (gap=438)
 *   if#3    time of day high word 0 (midnight): taken clock (gap=439 tod=ffff0000 -> 00000000); not taken clock (gap=438)
 *   loop#2  members 0..3 (midnight): exit at the bound clock (gap=439)
 *   if#4    status < 0x4000: taken / not taken clock (gap=439; party_random puts 0x4000 / 0x8000 members)
 *   if#5    class 0 paladin: taken clock.party (paladin_cells=6); not taken clock (gap=439)
 *   if#6    hp < maxhp: taken clock (gap=439 hp=11,10,10,8); not taken (hp == maxhp) clock.party
 *   loop#3  members 0..3 (ring healing): exit at the bound clock (gap=438)
 *   if#7    (status < 0x4000 || race != 5) && ring && hp < maxhp: taken clock (gap=438 ring=3 dirty=0100); ring 0 clock (gap=438
 *           ring=2 ring(1,47) .. no heal); hp at max clock (gap=870); each operand decided (mutations +0xde .. +0xfd killed)
 *           B077 (dead members regenerate unless elves) kept
 *   if#8    clock - effect mark > half an hour: taken clock (gap=21d); not taken clock (gap=21c)
 *   mutate-branches: 15 of 15 killed (CONFIG=reference)
 *   cases added: clock.party (4.S11)
 */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
/* covers: hud_msg_draw hud_msg_update hud_msg_expire res_string_get hud_party_say story_party_remark story_event_dispatch party_poison_disease_tick clock_advance_time script_run_timed_triggers */
extern void hud_msg_draw(void), hud_msg_update(void), hud_msg_expire(void), res_string_get(unsigned char *, int), hud_party_say(int, int), story_party_remark(int, int, int, int, int, int, int, int, int),
            story_event_dispatch(void), party_poison_disease_tick(int), clock_advance_time(void), script_run_timed_triggers(void), hud_msg_post(const char *);
extern unsigned char g_msg_pending, g_portrait_dirty[4];
extern int g_msg_expire_tick, g_draw_page, g_speech_voice, g_quest_flags[8], g_effect_tick_phase, g_clock_hour_mark, g_clock_effect_mark, g_timed_script_phase, g_timed_script_mark;
extern unsigned g_pending_story_event, g_time_of_day;
extern char g_msg_text[2048];
extern unsigned char g_party[4 * 0x248];
extern int g_game_clock, g_text_fd, g_res_base_portraits, g_snd_base_dialogue, g_msgline_saved_rect;
extern short g_view_zone_active, g_move_panel_active;
extern unsigned char g_text_buf[177];
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];

#define STATUS(k) (*(unsigned short *)(g_party + (k) * 0x248 + 0x10))
#define EFFECTS(k) (*(int *)(g_party + (k) * 0x248 + 0x132))

static char lg[3000];
static void LOGF(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt); if (strlen(lg) < 2600) vsprintf(lg + strlen(lg), fmt, ap); va_end(ap);
}
static unsigned long gcrc; static int gn, ticks, clk, polls;

#define G(a) do { gn++; gcrc = t_crc_long(gcrc, (long)(a)); } while (0)
int pf_ticks(void) { return ticks; }
int clock_game_ticks(void) { return clk; }
void gfx_set_draw_page(unsigned char c) { G(1); G(c); LOGF(" setpage(%d)", c); }
void gfx_draw_image(int pg, int x, int y, int img) { G(2); G(pg); G(x); G(y); G(img); LOGF(" image(%d,%x,%x,%d)", pg, x, y, img); }
void text_draw_at(int a, int b, signed char *s, int font) { G(3); G(a); G(b); G(font); gcrc = t_crc(gcrc, s, strlen((char *)s)); LOGF(" text(%x,%x,'%s',%d)", a, b, s, font); }
void gfx_page_copy_region(int pg, int x, int y, int w, int h) { G(4); G(pg); G(x); G(y); G(w); G(h); LOGF(" copy(%d,%x,%x,%x,%x)", pg, x, y, w, h); }
void pagestack_push(int p) { G(5); G(p); }
void pagestack_pop(void) { G(6); }
void res_load(int idx, int grp) { G(18); G(idx); G(grp); }
int *res_get(int a, int b) { static int blk[8]; G(19); G(a); G(b); return blk; }
void res_release(int a, int b) { G(20); G(a); G(b); }
int gfx_draw_res_clip(int a, int b, int c, int d, int e) { G(7); G(a); G(b); G(c); G(d); G(e); return 0; }
void gfx_page_show_back(void) { G(8); }
void gfx_page_show(int p) { G(9); G(p); }
void gfx_draw_res(int pg, int x, int y, int id, int sub) { G(10); G(pg); G(x); G(y); G(sub); LOGF(" portrait(%x)", id); }
void snd_play_voice(int a) { LOGF(" voice(%d)", a); }
void snd_sfx_stop(void) { LOGF(" sfxstop"); }
void ui_click_flush(void) { G(11); }
int sys_wait_ticks(unsigned t, int f) { G(12); G(t); G(f); return 0; }
int mouse_poll_buttons(void) { static const int pat[5] = { 0, 0, 1, 1, 0 }; int r = pat[polls % 5]; polls++; return r; }   /* each speech takes exactly five polls: 0 | 0 1 | 1 0 */
static unsigned char arena[4096];
void *mem_alloc(int n) { G(13); G(n); LOGF(" alloc(%d)", n); return arena; }
void mem_free(void *p) { G(14); LOGF(" free(%d)", p == (void *)arena); }
void dialogue_expand_alternatives(unsigned char *s, unsigned char *d, int n) { LOGF(" says('%s',%d)", s, n); strcpy((char *)d, (char *)s); }
int gfx_draw_text_wrapped(int c, int x, int y, int step, int w, char *s, int font) { G(15); G(c); G(x); G(y); G(step); G(w); G(font); gcrc = t_crc(gcrc, s, strlen(s)); return (int)(strlen(s) / 12); }
void party_elf_vision(void) { LOGF(" elfvision"); }
static int item_mask; static int npc_idx;
int party_has_item(int b) { LOGF(" hasitem(%x)", b); return (item_mask >> (b & 15)) & 1; }
int party_find_npc(const char *name) { LOGF(" findnpc(%s)", name); return npc_idx; }
void combat_damage_member(int i, int d) { LOGF(" damage(%d,%d)", i, d); }
void sky_hourly_update(void) { LOGF(" sky"); }
static int ring_mask;
int party_wears_ring(int i, int v) { LOGF(" ring(%d,%x)", i, v); return (ring_mask >> i) & 1; }
void script_run_trigger(int n) { LOGF(" trigger(%x)", n); }

/* string file ------------------------------------------------------------------------------------------------------ */
static unsigned char tf[24000]; static long tfpos;
static void make_text(void)
{
    int n; long at = 4 + 900 * 4;
    for (n = 0; n < 900; n++) {
        char s[40]; int len, k; sprintf(s, "S%d%s", n, n % 7 == 0 ? " WITH TEXT" : "."); len = n == 399 ? 0 : (int)strlen(s);
        tf[4 + n * 4] = (unsigned char)at; tf[5 + n * 4] = (unsigned char)(at >> 8); tf[6 + n * 4] = (unsigned char)(at >> 16); tf[7 + n * 4] = 0;
        tf[at] = (unsigned char)len; tf[at + 1] = 0; for (k = 0; k < len; k++) tf[at + 2 + k] = (unsigned char)(s[k] ^ 0xdc); at += 2 + len;
    }
}
long pf_file_seek(long off, int whence, int h) { G(16); G(off); G(whence); G(h); tfpos = off; return off; }
int pf_file_read(void *buf, unsigned n, int h) { G(17); G(n); G(h); memcpy(buf, tf + tfpos, n); tfpos += n; return (int)n; }

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{
    return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n);
}
#define SP(o) { (const void *)&(o), sizeof(o) }
static t_span wr[] = { SP(g_msg_pending), SP(g_msg_expire_tick), SP(g_msg_text), SP(g_draw_page), SP(g_speech_voice), SP(g_quest_flags), SP(g_effect_tick_phase), SP(g_clock_hour_mark), SP(g_clock_effect_mark),
    SP(g_timed_script_phase), SP(g_timed_script_mark), SP(g_pending_story_event), SP(g_time_of_day), SP(g_party), SP(g_portrait_dirty), SP(g_view_zone_active), SP(g_move_panel_active), SP(g_text_buf) };
#define NWR (sizeof wr / sizeof wr[0])

static void party_random(unsigned long seed)
{
    int k, j; t_seed(seed); memset(g_party, 0, sizeof g_party);
    for (k = 0; k < 4; k++) {
        unsigned char *p = g_party + k * 0x248; static const unsigned short sv[7] = { 0, 0, 0, 0x100, 0x80, 0x4000, 0x8000 };
        sprintf((char *)p, "MEMBER%d", k); STATUS(k) = sv[t_rand_n(7)]; p[0x12] = (unsigned char)(0x10 + k); p[0x13] = (unsigned char)t_rand_n(2); p[0x14] = (unsigned char)t_rand_n(6);
        for (j = 0; j < 3; j++) p[0x15 + j] = (unsigned char)(j == 0 ? t_rand_n(6) : (int)t_rand_n(5) - 1);
        p[0x1a] = (unsigned char)t_rand_n(6);
        for (j = 0; j < 12; j++) p[0x33 + j] = (unsigned char)(t_rand_n(3) ? 9 + t_rand_n(9) : t_rand_n(19));
        for (j = 0; j < 21; j++) ((short *)(p + 0x40))[j] = (short)(t_rand_n(3) ? -1 : (int)t_rand_n(0x90));
    }
    STATUS((int)(seed & 3)) = 0;     /* party_random_able_member does not return when nobody is able */
}

int main(void)
{
    int bad = 0, i, j, k, v, ev; unsigned long before, after, crc; t_span ex[NWR + 2];
    t_check("m2c0c0.data", t_region("m2c0c0.data", &dlo, &dhi), 1);
    t_check("m2c0c0.bss", t_region("m2c0c0.bss", &blo, &bhi), 1);
    memcpy(ex, wr, sizeof wr); make_text(); g_text_fd = 77; g_res_base_portraits = 0x300; g_snd_base_dialogue = 0x500;

    /* message strip ----------------------------------------------------------------------------------------------------- */
    for (v = 0; v < 8; v++) {
        static const int tk[4] = { 99, 100, 101, -1 };
        g_msg_pending = (unsigned char)(v & 1); g_msg_expire_tick = 100; g_draw_page = (v >> 1) & 1; g_msgline_saved_rect = 7000 + v; ticks = tk[(v >> 1) & 3]; strcpy(g_msg_text, "HELLO"); lg[0] = 0;
        ex[NWR].p = &g_msgline_saved_rect; ex[NWR].n = 0;
        before = snap(ex, NWR); { int k2 = v % 3; if (k2 == 0) hud_msg_draw(); else if (k2 == 1) hud_msg_expire(); else hud_msg_update(); } after = snap(ex, NWR); if (before != after) bad++;
        t_line("msg case %d pending=%d tick=%d fn=%d -> pending=%d expire=%d log:%s", v, v & 1, ticks, v % 3, g_msg_pending, g_msg_expire_tick, lg);
    }
    for (v = 0; v < 6; v++) {      /* hud_msg_update over all combinations of pending and the clock; expire tick -1 afterwards */
        g_msg_pending = (unsigned char)(v & 1); g_msg_expire_tick = 50; ticks = v < 2 ? 50 : v < 4 ? 51 : 10; lg[0] = 0; hud_msg_update();
        t_line("msg update pending=%d ticks=%d -> pending=%d expire=%d log:%s", v & 1, ticks, g_msg_pending, g_msg_expire_tick, lg);
    }

    /* res_string_get ------------------------------------------------------------------------------------------------------ */
    { static const int ns[6] = { 0, 1, 7, 8, 14, 399 };
      for (i = 0; i < 6; i++) { unsigned char b[64]; memset(b, 0x55, sizeof b); res_string_get(b, ns[i]); t_line("string %d -> '%s' tail=%02x%02x len=%d", ns[i], b, b[strlen((char *)b) + 1], b[strlen((char *)b) + 2], (int)strlen((char *)b)); } }

    /* hud_party_say -------------------------------------------------------------------------------------------------------------- */
    for (v = 0; v < 8; v++) {
        party_random(30 + (unsigned)v); STATUS(v & 3) = (unsigned short)((v & 4) ? 0x100 : 0); g_speech_voice = (v & 2) ? 5 : 0; g_draw_page = v & 1; lg[0] = 0; gcrc = 0; gn = 0;
        polls = 0;
        before = snap(ex, NWR); hud_party_say(v & 3, 7 * (v + 1)); after = snap(ex, NWR); if (before != after) bad++;
        t_line("say member=%d possessed=%d voice=%d -> page=%d voice=%d zones=%d,%d polls=%d gfx=%d crc=%08lx log:%s", v & 3, (v >> 2) & 1, (v & 2) ? 5 : 0, g_draw_page, g_speech_voice, g_move_panel_active, g_view_zone_active, polls, gn, gcrc, lg);
    }

    /* story_party_remark: f in {-1, 0, 50}, conditions 33 / 0..34 / -1, flags set or clear ------------------------------------------------------ */
    {
        static const int cond[8] = { 33, -1, 0, 19, 26, 10, 34, 25 };
        for (v = 0; v < 24; v++) {
            int f = v % 3 == 0 ? -1 : v % 3 == 1 ? 3 : 50;
            party_random(80 + (unsigned)v); memset(g_quest_flags, 0, sizeof g_quest_flags); if (v & 8) g_quest_flags[(f + 0x80) / 32] |= 1 << ((f + 0x80) % 32);
            g_speech_voice = 0; lg[0] = 0; gcrc = 0; polls = 0;
            story_party_remark(f, cond[v % 8], 100 + v, cond[(v + 3) % 8], 130 + v, cond[(v + 5) % 8], 160 + v, cond[(v * 5 + 1) % 8], 210 - v);
            t_line("remark f=%d conds %d %d %d %d flagset=%d -> flags crc=%08lx w4=%08x w5=%08x w3=%08x says:%s", f, cond[v % 8], cond[(v + 3) % 8], cond[(v + 5) % 8], cond[(v * 5 + 1) % 8], (v >> 3) & 1,
                   t_crc(0, g_quest_flags, sizeof g_quest_flags) & 0xffffffffu, g_quest_flags[4], g_quest_flags[5], g_quest_flags[3], strstr(lg, " says") ? strstr(lg, " says") : "(none)");
        }
    }

    /* story_event_dispatch: every event id on seeded parties / flag sets -------------------------------------------------------------------------- */
    srand(4242);
    for (ev = 0; ev <= 131; ev++) {
        unsigned long all = 0; char first[400]; int nsay0 = 0; first[0] = 0;
        for (v = 0; v < 6; v++) {
            int id = ev == 131 ? 9999 : ev;
            party_random(1000 + (unsigned)(ev * 7 + v)); memset(g_quest_flags, 0, sizeof g_quest_flags); t_seed(77 + (unsigned)(ev * 13 + v));
            if (v) for (k = 0; k < 8; k++) g_quest_flags[k] = (int)t_rand() & (int)t_rand() & (v == 5 ? -1 : (int)t_rand());
            item_mask = (int)t_rand_n(65536) | (v == 3 ? 0xffff : 0); npc_idx = (int)t_rand_n(4); g_speech_voice = 0; g_pending_story_event = (unsigned)id; g_draw_page = 0;
            lg[0] = 0; gcrc = 0; polls = 0;
            before = snap(ex, NWR); story_event_dispatch(); after = snap(ex, NWR); if (before != after) bad++;
            all = t_crc(all, lg, strlen(lg)); all = t_crc(all, g_quest_flags, sizeof g_quest_flags); all = t_crc_long(all, (long)g_pending_story_event); all = t_crc_long(all, gcrc);
            if (v == 0) { strncpy(first, lg, 380); first[380] = 0; }
            if (strstr(lg, "says")) nsay0++;
        }
        t_line("event %d: said in %d of 6 runs; crc=%08lx; run 0 log:%s", ev == 131 ? 9999 : ev, nsay0, all, first);
    }

    /* party_poison_disease_tick ---------------------------------------------------------------------------------------------------------------------- */
    {
        static const unsigned short st[6] = { 0, 0x800, 0x400, 0xc00, 0x4800, 0x8400 };
        crc = 0;
        for (i = 0; i < 6; i++) for (j = 0; j < 3; j++) for (k = 0; k < 4; k++) {
            int m; party_random(5); for (m = 0; m < 4; m++) { STATUS(m) = st[(i + m) % 6]; g_party[m * 0x248 + 0x134] = (unsigned char)((m + i) & 1); }
            lg[0] = 0; g_msg_pending = 0; ticks = 40 + i; g_msg_expire_tick = 0;
            party_poison_disease_tick(j * 3 + k);
            crc = t_crc(crc, lg, strlen(lg)); crc = t_crc(crc, g_msg_text, strlen(g_msg_text)); crc = t_crc_long(crc, g_msg_expire_tick + g_msg_pending);
            if (j == 1 && k == 0) t_line("poison states=%d t=%d -> pending=%d expire=%d text='%s' log:%s", i, j * 3 + k, g_msg_pending, g_msg_expire_tick, g_msg_text, lg);
        }
        t_line("poison tick 72 cases crc=%08lx", crc);
        /* the slow bit (bit 0 of the byte at +0x134, member 1 poisoned): damage only every fourth phase, the other phases return from the loop */
        for (k = 0; k < 8; k++) {
            party_random(6); for (i = 0; i < 4; i++) { STATUS(i) = (unsigned short)(i == 1 ? 0x800 : 0x4000); g_party[i * 0x248 + 0x134] = (unsigned char)(k & 1); }
            lg[0] = 0; ticks = 5; party_poison_disease_tick(k); t_line("poison phase=%d slow=%d log:%s", k, k & 1, lg);
        }
    }

    /* clock_advance_time --------------------------------------------------------------------------------------------------------------------------------- */
    {
        static const int gaps[8] = { 0, 0x437, 0x438, 0x439, 0x870, 0x21c, 0x21d, 0x1500 }; unsigned long pc = 0; int paladins = 0;
        for (v = 0; v < 8; v++) for (k = 0; k < 4; k++) {
            party_random(500 + (unsigned)v); for (i = 0; i < 4; i++) { *(short *)(g_party + i * 0x248 + 0x1c) = (short)(10 - i); *(short *)(g_party + i * 0x248 + 0x1e) = (short)(14 - (i & 1) * 4); }
            g_effect_tick_phase = k == 0 ? -1 : k - 1; g_game_clock = 0x10000 + gaps[v]; g_clock_hour_mark = 0x10000; g_clock_effect_mark = 0x10000; if (k == 0) { g_clock_hour_mark = 3; g_clock_effect_mark = 3; }
            g_time_of_day = (unsigned)((v & 1) ? 0xffff0000u : 0x00170000u); ring_mask = (v + k) & 15; ticks = 7; lg[0] = 0; memset(g_portrait_dirty, 0, 4);
            before = snap(ex, NWR); clock_advance_time(); after = snap(ex, NWR); if (before != after) bad++;
            t_line("clock gap=%x phase0=%d tod=%08x ring=%x -> phase=%d hourmark=%x effmark=%x tod=%08x hp=%d,%d,%d,%d dirty=%d%d%d%d log:%s", gaps[v], k == 0 ? -1 : k - 1, (unsigned)((v & 1) ? 0xffff0000u : 0x00170000u), (v + k) & 15,
                   g_effect_tick_phase, g_clock_hour_mark, g_clock_effect_mark, g_time_of_day, *(short *)(g_party + 0x1c), *(short *)(g_party + 0x248 + 0x1c), *(short *)(g_party + 2 * 0x248 + 0x1c), *(short *)(g_party + 3 * 0x248 + 0x1c),
                   g_portrait_dirty[0], g_portrait_dirty[1], g_portrait_dirty[2], g_portrait_dirty[3], lg);
            pc = t_crc(pc, g_party, sizeof g_party); for (i = 0; i < 4; i++) paladins += g_party[i * 0x248 + 0x15] == 1 && g_party[i * 0x248 + 0xc1] == 0x11;
        }
        t_line("clock.party crc=%08lx paladin_cells=%d", pc, paladins);   /* the whole party after each case: the midnight refresh of the paladin cell (+0xc1) */
    }

    /* script_run_timed_triggers -------------------------------------------------------------------------------------------------------------------- */
    for (v = 0; v < 6; v++) for (k = 0; k < 3; k++) {
        g_timed_script_phase = v; g_timed_script_mark = 1000; clk = k == 0 ? 1000 + 0xb4 : k == 1 ? 1000 + 0xb5 : 5000; lg[0] = 0;
        before = snap(ex, NWR); script_run_timed_triggers(); after = snap(ex, NWR); if (before != after) bad++;
        t_line("timed phase=%d clock=%d -> phase=%d mark=%d log:%s", v, clk - 1000, g_timed_script_phase, g_timed_script_mark, lg);
    }
    t_check("property failures", bad, 0);
    return t_done();
}
