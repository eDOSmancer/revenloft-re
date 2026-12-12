/* Class 3 unit test with fakes, CODE.2: front_manual_word_check, the copy-protection question of the front end, from
   the unmodified object of m28d90 with its real question table g_manual_quiz.  The panel is drawn with tiles chosen by
   the C library generator, which is pinned with srand per case; the question is drawn from it as well.  Fakes record
   every call (draw tiles with their positions, page and palette calls, texts) into a log whose CRC is the result.
   The key function answers by script: per attempt "right" (the rest of the word and Enter), "wrong" (Enter at once),
   "edit" (junk, Backspace, then the word), looked up from the question text shown; after three wrong answers the game
   exit is called (recorded, then the function returns).  The check is skipped when the configuration flag is set. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "fixes.h"
#include "keys.h"
#include "t.h"
#include "p32.h"
/* branch-review: front_manual_word_check CODE2 (4.S12)
 *   source: src/game/ui/frontend.c at phase3; case ids of tests/expected/code2/fmw.txt (plan letters per attempt: r right, w wrong, e edit, l long)
 *   if#1    g_cfg->intro_done == 1: taken asked; not taken plan.*
 *   loop#1  for x < 0xf0 (tile columns): exit at the bound plan.*
 *   loop#2  for y < SCREEN_HEIGHT (tiles of a column): exit at the bound plan.*
 *   loop#3  for y < SCREEN_HEIGHT (the two edges): exit at the bound plan.*
 *   loop#4  for x < 0xe0 (top and bottom edge): exit at the bound plan.*
 *   loop#5  do ... while (attempts < 3): exit at the bound plan.www.*; early exit (right answer) plan.r.* plan.wr.* plan.lr.*
 *   loop#6  do ... while (key != KEY_ENTER): exit on Enter plan.*; repeats plan.r.* plan.e*
 *   if#2    redraw: taken plan.r.* (first draw, each typed letter); not taken plan.lr.* (Backspace on the empty line, the refused control key, letters past 29)
 *   if#3    !palette_loaded: taken plan.r.* (first draw); not taken plan.r.* (every later draw)
 *   if#4    key != KEY_ENTER: taken plan.r.*; not taken plan.w*
 *   if#5    key == KEY_BACKSPACE: taken plan.er.* plan.wer.*; not taken plan.r.*
 *   if#6    strlen(typed) > 0: taken plan.er.* (junk deleted) plan.lr.* (the first letter); not taken plan.lr.* (the second Backspace)
 *   if#7    strlen(typed) < 0x1d: taken plan.r.*; not taken plan.lr.* (letters past 29)
 *   if#8    isspace(key) | isalnum(key) | ispunct(key): isspace plan.er.* (' '); isalnum plan.r.*; ispunct plan.er.* ('?', '!'); none plan.lr.* (key 1)
 *   if#9    !strcmp(typed, answer): taken plan.r.* plan.wr.* plan.lr.*; not taken plan.w* plan.lr.* (first attempt)
 *   if#10   attempts == 3: taken plan.www.* (exit -1); not taken plan.r.*
 *   mutate-branches: 18 of 18 killed (CONFIG=modular, lane 4.V4: the code at refactor-int, with 4.V2's key read as an engine event; at tag phase3 16 of 16: the phase 3 code, allow.txt step 3.4)
 *   cases added: plan.lr.* (4.S12; the first attempt edits the line to empty and beyond, then the second is right)
 *   4.V2: the key read as an engine event (eng_next_event with ENG_EVENT_WAIT, key = ev.code: the code eng_key_get
 *           returned, no branch at the call); no branch added or removed: if#1 .. if#10 and loop#1 .. loop#6 above with
 *           the same cases (reviewed after the change, on 2026-11-25: link/modular/transition-2a.txt)
 *   4.V4: the drawing calls gfx_fill_rect, gfx_blit -> gfx_rect_fill, gfx_image_blit (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 */
/* covers: front_manual_word_check */
struct QZ { int page; P32T(char) heading; P32T(char) ordinal; P32T(char) answer; };
struct CFG { char unknown_0[0x72]; unsigned char asked; };
extern void front_manual_word_check(void);
extern struct QZ g_manual_quiz[]; extern P32T(void) g_cfg; extern int g_draw_page, g_res_base_hud; extern char g_text_buf[]; extern unsigned char g_palette[];

static unsigned long lcrc; static int nlog; static char first[200];
static void L(const char *fmt, int a, int b, int c, int d) { char s[100]; sprintf(s, fmt, a, b, c, d); lcrc = t_crc(lcrc, s, strlen(s)); if (nlog++ < 3) strcat(first, s); }
void cursor_hide(void) { L("ch %d%d%d%d", 0, 0, 0, 0); }
void cursor_show(void) { L("cs %d%d%d%d", 0, 0, 0, 0); }
void gfx_clear_both_pages(void) { L("cb %d%d%d%d", 0, 0, 0, 0); }
void gfx_set_draw_page(int p) { L("dp %d%d%d%d", p, 0, 0, 0); }
void gfx_set_show_page(int p) { L("sp %d%d%d%d", p, 0, 0, 0); }
void pf_video_fill_rect(int a, int b, int c, int d, int e) { L("fr %d,%d,%d,%d", a, b, c, d + e); }
void gfx_draw_res(int a, int b, int c, int d, int e) { L("dr %d,%d,%d,%d", a, b, c, d + e); }
void *gfx_grab_sprite(int a, int b, int c, int d, int e) { static char blob[8]; L("gs %d,%d,%d,%d", a, b, c, d + e); return blob; }
void pal_load(unsigned char *p, int a, int b, char *n, int c) { L("pl %d,%d,%d,%d", a, b, c, n[0]); }
void pal_fade_in(unsigned char *p, int a, int b, unsigned char c, unsigned char d, unsigned char e) { L("fi %d,%d,%d,%d", a, b, c, d + e); }
void pal_fade_out(unsigned char *p, int a, int b, unsigned char c, unsigned char d, unsigned char e) { L("fo %d,%d,%d,%d", a, b, c, d + e); }
void pf_video_blit(int a, int b, int c, void *p) { L("vb %d,%d,%d,%d", a, b, c, 0); }
void text_draw_centred(int a, int b, int c, char *s, int d) { char z[160]; sprintf(z, "tc %d,%d,%d,%d:%s", a, b, c, d, s); lcrc = t_crc(lcrc, z, strlen(z)); nlog++; }
void text_draw_char(int a, int b) { L("tch %d,%d,%d,%d", a, b, 0, 0); }
void gfx_page_copy_region(int a, int b, int c, int d, int e) { L("pc %d,%d,%d,%d", a, b, c, d + e); }
static int exits, exitcode;
void game_exit(int c) { exits++; exitcode = c; }
static unsigned tk = 777; static int boot_calls;
int pf_boot_ticks(void) { boot_calls++; return tk; }
unsigned short rng_seed_from_ticks(unsigned short s) { if (!s) s = 1; srand(s); L("rs %d,%d,%d,%d", s, 0, 0, 0); return s; }
#if FIX_B1122
/* FIX_B1122 (docs/fixes.md): the drawing twin the function calls instead - the same fake on the drawing generator (logged
   as the original's seeding: the same call with the same seed) */
extern void rng_draw_seed(unsigned);
unsigned short rng_draw_seed_from_ticks(unsigned short s) { if (!s) s = 1; rng_draw_seed(s); L("rs %d,%d,%d,%d", s, 0, 0, 0); return s; }
#endif

static const char *plan; static int attempt, phase, pos, cur = -1, nkeys;
static const char *junk = "?!x 7";
int pf_key_wait(void)
{
    int q, k; char t[200];
    nkeys++;
    if (phase == 0) {                                   /* a new question: find it from the text shown */
        for (q = 0; q < 51; q++) {
            sprintf(t, "On page %d, under the heading \"%s\", enter the %s word:", g_manual_quiz[q].page, P32_GET(g_manual_quiz[q].heading), P32_GET(g_manual_quiz[q].ordinal));
            if (!strcmp(t, g_text_buf)) break;
        }
        t_prop("question text found", q < 51); cur = q < 51 ? q : 0; phase = 1; pos = 0;
        L("q %d,%d,%d,%d", cur, attempt, 0, 0);
    }
    switch (plan[attempt < 3 ? attempt : 2]) {
    case 'w': phase = 0; attempt++; return KEY_ENTER;                                         /* the first letter alone */
    case 'l':                                                     /* two Backspaces (the second on an empty line), a control key, more letters than fit */
        if (pos < 2) { pos++; return KEY_BACKSPACE; }
        if (pos == 2) { pos++; return 1; }
        if (pos < 38) { pos++; return 'a'; }
        phase = 0; attempt++; return KEY_ENTER;
    case 'e':
        if (pos < 5) return junk[pos++];
        if (pos < 10) { pos++; return KEY_BACKSPACE; }                                         /* five junk characters, then more backspaces than characters */
        k = P32_GET(g_manual_quiz[cur].answer)[pos - 9]; if (pos - 9 >= (int)strlen(P32_GET(g_manual_quiz[cur].answer))) { phase = 0; attempt++; return KEY_ENTER; }
        pos++; return k;
    default:
        k = P32_GET(g_manual_quiz[cur].answer)[pos + 1]; if (!k) { phase = 0; attempt++; return KEY_ENTER; }
        pos++; return k;
    }
}

int main(void)
{
    static const char *plans[] = { "r", "wr", "wwr", "www", "er", "wer", "wwe", "lr" };
    int p, s, k; unsigned long all = 0; unsigned char cfgbuf[0x80]; struct CFG *cfg = (struct CFG *)cfgbuf;
    P32_SET(g_cfg, cfg);
    for (p = 0; p < 8; p++) for (s = 0; s < 6; s++) {
        memset(cfgbuf, 0, sizeof cfgbuf); lcrc = 0; nlog = 0; first[0] = 0; exits = 0; exitcode = 0; boot_calls = 0; nkeys = 0;
        plan = plans[p]; attempt = 0; phase = 0; pos = 0; g_draw_page = s & 1; tk = 100 + s * 31;
        srand(500 + p * 10 + s);
        front_manual_word_check();
        k = rand();
        t_line("plan.%s.%d asked=%d log=%d crc=%08lx keys=%d attempts=%d exit=%d/%d boot=%d next=%d", plans[p], s, cfg->asked, nlog, lcrc, nkeys, attempt, exits, exitcode, boot_calls, k);
        all ^= lcrc;
    }
    /* already asked: nothing happens */
    memset(cfgbuf, 0, sizeof cfgbuf); cfg->asked = 1; lcrc = 0; nlog = 0; nkeys = 0; boot_calls = 0; srand(5);
    front_manual_word_check(); k = rand();
    t_line("asked log=%d keys=%d boot=%d next=%d", nlog, nkeys, boot_calls, k);
    t_line("first calls of the last case: %s", first);
    return t_done();
}
