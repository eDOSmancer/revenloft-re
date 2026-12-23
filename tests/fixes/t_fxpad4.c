/* Fix test (phase 6, lane 6.L; docs/fixes.md FIX_B1131), CODE.2: the game pad's fourth slice, the pure parts.
   - Cast's button (src/game/world/interact.c pad_button_map, Use's machine for any button): a tap at the release before
     `hold` steps, the wheel at `hold` steps, its release; a press used by something else (st[0] -1) gives neither.
   - The Spells list's stick (pad_list_step, 2026-12-23: the list of full names that replaced the ring of short names): a
     push down / up steps the highlighted line - down from none to the first, up from the first to none, at the last line
     down stays, at none up stays -, held it steps again after 4 steps, then every 2; a wheel just opened (PADL_WAIT)
     waits for the stick to come back to the middle; a push more sideways than up or down, or less than 640 out, is none;
     an empty list stays at none; a line beyond the list is its last.
   - The dark backdrop behind a line of overlay text (pad_text_backdrop): centred, as wide as the letters can be drawn and
     two columns more on each side, at most the text's rectangle, a row more above and below; none without letters.
   - What every spell asks for (src/game/items/use.c pad_spell_target) against spell_cast's switch (src/game/spells/cast.c:
     spell_pick_direction, spell_pick_monster, spell_cast_on_member), and what the scrolls and the staff ask for
     (pad_item_target, pad_item_spell).
   - The spell lines of the favourites file (pad_fav_spell_encode, pad_fav_spell_parse): "spell N NAME" in the order of
     the numbers after the item lines; read back - item lines, bad numbers and numbers out of range skipped, no header:
     nothing; the item reader (pad_fav_parse) skips the spell lines, so files of both versions load.
   - The overlay's mark (include/pf_overlay.h PF_OVL_MARK): a frame cut to the 3D view, never below it.
   Native builds only (manifest option native).  Expected values written by hand (tests/expected-fix/code2/fx1131x.txt).
   covers: pad_button_map pad_list_step pad_text_backdrop pad_spell_target pad_item_target pad_item_spell pad_fav_spell_encode pad_fav_spell_parse */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "t.h"
#include "pf_overlay.h"
#include "padui.h"
extern int pad_button_map(int *st, int down, int hold), pad_list_step(int rx, int ry, int n, int cur, int *st), pad_text_backdrop(int col, int row, int w, int h, int len, int *o);
extern int pad_spell_target(int spell), pad_item_target(int item), pad_item_spell(int item);
extern int pad_fav_spell_encode(const unsigned char *set, const char *const *names, char *out, int max), pad_fav_spell_parse(const char *text, int len, unsigned char *set);
extern int pad_fav_parse(const char *text, int len, unsigned char *set);

static const char *const yname[] = { "-", "TAP", "OPEN", "RELEASE" };
static int cst[2];
static void cast(const char *what, int down, int hold)
{
    int a = pad_button_map(cst, down, hold);
    t_line("cast %-12s: %-7s (held %2d, wheel %d)", what, a >= 0 && a <= 3 ? yname[a] : "?", cst[0], cst[1]);
}
static int lcur = -1, lst[2];
static void lstep(const char *what, int rx, int ry, int n)
{
    lcur = pad_list_step(rx, ry, n, lcur, lst);
    t_line("list %-14s (%5d %5d of %d): line %2d (held %2d %d)", what, rx, ry, n, lcur, lst[0], lst[1]);
}
static void backdrop(const char *what, int col, int row, int w, int h, int len)
{
    int o[4] = { -1, -1, -1, -1 }, r = pad_text_backdrop(col, row, w, h, len, o);
    t_line("backdrop %-10s -> %d at %d %d size %d %d", what, r, o[0], o[1], o[2], o[3]);
}
static void clip(const char *what, int kind, int colour, int col, int row, int w, int h)
{
    struct pf_overlay_item it; int r;
    memset(&it, 0, sizeof it);
    it.kind = kind; it.colour = colour; it.col = col; it.row = row; it.w = w; it.h = h;
    r = pf_overlay_clip(&it);
    t_line("clip %-12s -> %d at %d %d size %d %d", what, r, it.col, it.row, it.w, it.h);
}
static void shown(const char *what, const char *s)
{
    char b[300]; int k, n = 0;
    for (k = 0; s[k] && n < 290; k++) { if (s[k] == '\n') { b[n++] = '\\'; b[n++] = 'n'; } else b[n++] = s[k]; }
    b[n] = 0;
    t_line("%s: \"%s\"", what, b);
}
static void set_line(const char *what, const unsigned char *set, int nbits, int r)
{
    char b[200]; int k, n = 0;
    b[0] = 0;
    for (k = 0; k < nbits && n < 180; k++) if (set[k >> 3] >> (k & 7) & 1) n += sprintf(b + n, " %d", k);
    t_line("parse %-12s -> %d:%s", what, r, b);
}

int main(void)
{
    int k, n, t; char b[600], text[400]; static const char *names[160]; unsigned char set[20], back[64];
    static const char in1[] = "RAVENLOFT PAD FAVOURITES 1\nitem 63 POTION\nspell 81 CURE LIGHT WOUNDS\nspell 159\r\nspell 160\nspell x\nspell 5a\n spell 7\nspell 0\nspell 81";
    t_check("fix.B1131 switch on", FIX_B1131, 1);
    /* Cast's button, hold 3 */
    cast("down", 1, 3); cast("up.tap", 0, 3);
    cast("down", 1, 3); cast("held", 1, 3); cast("held.open", 1, 3); cast("held.more", 1, 3); cast("up.release", 0, 3); cast("idle", 0, 3);
    cast("down", 1, 3); cst[0] = -1; cast("used.held", 1, 3); cast("used.held", 1, 3); cast("used.held", 1, 3); cast("used.up", 0, 3); cast("idle", 0, 3);
    /* the Spells list's stick: five lines, a wheel just opened (PADL_WAIT 2) */
    lst[0] = 2; lst[1] = 0; lcur = -1;
    lstep("wait.pushed", 0, 1024, 5); lstep("wait.centre", 0, 0, 5); lstep("first.down", 0, 1024, 5);
    lstep("held", 0, 1024, 5); lstep("held", 0, 1024, 5); lstep("held", 0, 1024, 5); lstep("held.delay", 0, 1024, 5);
    lstep("held", 0, 1024, 5); lstep("held.repeat", 0, 1024, 5); lstep("held", 0, 1024, 5); lstep("held.repeat", 0, 1024, 5);
    lstep("held", 0, 1024, 5); lstep("held.repeat", 0, 1024, 5); lstep("held", 0, 1024, 5); lstep("held.at.end", 0, 1024, 5);
    lstep("centre", 0, 0, 5); lstep("down.at.end", 0, 1024, 5); lstep("flip.up", 0, -1024, 5);
    lstep("centre", 0, 0, 5); lstep("up", 0, -1024, 5); lstep("centre", 0, 0, 5); lstep("up", 0, -1024, 5);
    lstep("centre", 0, 0, 5); lstep("up", 0, -1024, 5); lstep("centre", 0, 0, 5); lstep("up.to.none", 0, -1024, 5);
    lstep("centre", 0, 0, 5); lstep("up.at.none", 0, -1024, 5); lstep("centre", 0, 0, 5);
    lstep("sideways", 1024, 700, 5); lstep("sideways.up", -1024, -1023, 5); lstep("diagonal.down", 700, 1000, 5);
    lstep("short.push", 0, 639, 5); lstep("push.640", 0, 640, 5); lstep("centre", 0, 0, 5);
    lcur = -1; lstep("empty", 0, 1024, 0); lstep("centre", 0, 0, 0);
    lcur = 7; lstep("beyond.centre", 0, 0, 3); lcur = 7; lstep("beyond.down", 0, 1024, 3); lstep("centre", 0, 0, 3);
    lcur = 7; lstep("beyond.up", 0, -1024, 3); lcur = -5; lstep("below.none", 0, 0, 3);
    /* the dark backdrop behind a line: the wheel's line (200 x 9), the inventory's (312 x 14) */
    backdrop("20 letters", 60, 0x105, 200, 9, 20); backdrop("39 letters", 60, 0x105, 200, 9, 39); backdrop("too many", 60, 0x105, 200, 9, 60);
    backdrop("1 letter", 0, 0x105, 200, 9, 1); backdrop("none", 60, 0x105, 200, 9, 0); backdrop("inventory", 4, 0x63, 312, 14, 10);
    /* every spell's target, by class (0 nothing, 1 a direction, 2 a monster, 3 a member) */
    for (t = 0; t < 4; t++) {
        int p = 0;
        for (k = 0; k < 160; k++) if (pad_spell_target(k) == t && t) p += sprintf(b + p, " %02x", k);
        if (t) t_line("spells %d:%s", t, b);
    }
    for (n = k = 0; k < 160; k++) if (pad_spell_target(k) == 0) n++;
    t_line("spells 0: %d", n);
    /* the scrolls and the staff */
    t_line("items: a7 %d/%d, b8 %d/%d, ae %d/%d, ab %d/%d, c1 %d/%d, cb %d/%d, d7 %d/%d, 4f %d/%d, 114 %d/%d", pad_item_target(0xa7), pad_item_spell(0xa7),
           pad_item_target(0xb8), pad_item_spell(0xb8), pad_item_target(0xae), pad_item_spell(0xae), pad_item_target(0xab), pad_item_spell(0xab),
           pad_item_target(0xc1), pad_item_spell(0xc1), pad_item_target(0xcb), pad_item_spell(0xcb), pad_item_target(0xd7), pad_item_spell(0xd7),
           pad_item_target(0x4f), pad_item_spell(0x4f), pad_item_target(0x114), pad_item_spell(0x114));
    /* the spell lines of the favourites file */
    memset(set, 0, sizeof set); set[0] = 1; set[0x51 >> 3] |= 1 << (0x51 & 7); set[0x9f >> 3] |= 1 << (0x9f & 7);
    names[0x51] = "CURE LIGHT WOUNDS";
    n = pad_fav_spell_encode(set, names, text, sizeof text); t_line("encode: %d", n); shown("text", text);
    n = pad_fav_spell_encode(set, names, text, 40); t_line("encode in 40: %d", n); shown("text", text);
    n = pad_fav_spell_encode(set, 0, text, sizeof text); shown("no names", text);
    memset(back, 0xff, sizeof back);
    t_line("parse no header: %d, set kept %d", pad_fav_spell_parse(text, n, back), back[0]);
    sprintf(b, "RAVENLOFT PAD FAVOURITES 1\n%s", text);
    set_line("round trip", back, 160, pad_fav_spell_parse(b, (int)strlen(b), back));
    memset(back, 0, sizeof back);           /* a spell number past the set (160) would show in the count */
    set_line("lines", back, 160, pad_fav_spell_parse(in1, (int)strlen(in1), back));
    set_line("items of it", back, 512, pad_fav_parse(in1, (int)strlen(in1), back));
    set_line("6.K file", back, 160, pad_fav_spell_parse("RAVENLOFT PAD FAVOURITES 1\nitem 43 DAGGER\n", 42, back));
    /* the mark */
    clip("view", PF_OVL_MARK, PF_OVL_HIGHLIGHT, 0x60, 0x40, 0x20, 0x30);
    clip("into band", PF_OVL_MARK, PF_OVL_DIM, 0x60, 0xf0, 0x20, 0x30);
    clip("left edge", PF_OVL_MARK, PF_OVL_HIGHLIGHT, 0x10, 0x02, 0x20, 0x30);
    clip("right edge", PF_OVL_MARK, PF_OVL_HIGHLIGHT, 0x110, 0x40, 0x20, 0x30);
    clip("band only", PF_OVL_MARK, PF_OVL_HIGHLIGHT, 0x60, 0x104, 0x20, 0x30);
    clip("frame band", PF_OVL_FRAME, PF_OVL_HIGHLIGHT, 0x60, 0xf0, 0x20, 0x30);
    clip("bad kind", PF_OVL_MARK + 1, PF_OVL_HIGHLIGHT, 0x60, 0x40, 0x20, 0x30);
    return t_done();
}
