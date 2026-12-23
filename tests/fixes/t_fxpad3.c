/* Fix test (phase 6, lane 6.K; docs/fixes.md FIX_B1131), CODE.2: the game pad's third slice, the pure parts.
   - The wheel's pointer (src/game/world/interact.c pad_wheel_point): the segment nearest the right stick's direction
     (clockwise from the top), from PADW_POINT_MIN (640 of 1024) out; nearer the centre the segment stays pointed.
   - The pages (pad_wheel_pages, pad_wheel_step): eight segments a page; LB / RB past a wheel's last page to the next
     wheel that has one, round both ways; nowhere else to go: no change.
   - Use's button (pad_use_map): a tap at the release before `hold` steps, the wheel at `hold` steps, its release.
   - The D-pad on the wheels (pad_wheel_dpad): opens, switches, closes (only a D-pad wheel), the first member counts.
   - The ring's geometry (pad_wheel_centre, pad_wheel_seg_pos): over the member's portrait, kept inside the picture.
   - The sprite's pixels (pad_sprite_pixels): the planar frames of a sprite set as rows of palette indices, the key.
   - The scrolls' spells and what a spell asks for (src/game/items/use.c pad_scroll_spell, pad_spell_target), against
     item_use_hand's and spell_cast's switches.
   - The favourites file's text (pad_fav_encode, pad_fav_parse): written in the order of the numbers, a line that does
     not fit left out; read back - other lines, bad numbers and numbers out of range skipped, no header: nothing.
   - The overlay's platform side (include/pf_overlay.h): the image and text items' cut, the text's layout, the letters.
   Native builds only (manifest option native).  Expected values written by hand (tests/expected-fix/code2/fx1131v.txt).
   covers: pad_wheel_point pad_wheel_pages pad_wheel_step pad_use_map pad_wheel_dpad pad_wheel_centre pad_wheel_seg_pos pad_sprite_pixels pad_sprite_extent pad_sprite_backdrop pad_scroll_spell pad_spell_target pad_fav_encode pad_fav_parse */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "t.h"
#include "pf_overlay.h"
#include "padui.h"
extern int pad_wheel_point(int rx, int ry, int n, int cur), pad_wheel_pages(int count), pad_wheel_step(const int *counts, int nkinds, int *kind, int *page, int dir);
extern int pad_use_map(int *st, unsigned bits, int hold), pad_wheel_dpad(int open, int member, unsigned pressed);
extern void pad_wheel_centre(int m, int *col, int *row), pad_wheel_seg_pos(int m, int n, int k, int *col, int *row);
extern int pad_sprite_pixels(const unsigned char *pic, int frame, unsigned char *out, int max, int *w, int *h, int *key);
extern int pad_sprite_extent(const unsigned char *pic, int frame, int *row, int *col, int *h, int *w);
extern int pad_scroll_spell(int item), pad_spell_target(int spell);
extern int pad_fav_encode(const unsigned char *set, const char *const *names, char *out, int max), pad_fav_parse(const char *text, int len, unsigned char *set);

static const char *const yname[] = { "-", "TAP", "OPEN", "RELEASE" };
static int yst[2];
static void use(const char *what, unsigned bits, int hold)
{
    int a = pad_use_map(yst, bits, hold);
    t_line("use %-12s: %-7s (held %2d, wheel %d)", what, a >= 0 && a <= 3 ? yname[a] : "?", yst[0], yst[1]);
}
static void step(const char *what, const int *counts, int *kind, int *page, int dir)
{
    int r = pad_wheel_step(counts, 2, kind, page, dir);
    t_line("step %-10s %+d: %d -> kind %d page %d", what, dir, r, *kind, *page);
}
static void clip(const char *what, int kind, int glyph, int colour, int col, int row, int w, int h)
{
    struct pf_overlay_item it; int r;
    memset(&it, 0, sizeof it);
    it.kind = kind; it.glyph = glyph; it.colour = colour; it.col = col; it.row = row; it.w = w; it.h = h;
    r = pf_overlay_clip(&it);
    t_line("clip %-14s -> %d", what, r);
}
static void shown(const char *what, const char *s)
{
    char b[300]; int k, n = 0;
    for (k = 0; s[k] && n < 290; k++) { if (s[k] == '\n') { b[n++] = '\\'; b[n++] = 'n'; } else if (s[k] == '\r') { b[n++] = '\\'; b[n++] = 'r'; } else b[n++] = s[k]; }
    b[n] = 0;
    t_line("%s: \"%s\"", what, b);
}
static void set_line(const char *what, const unsigned char *set, int r)
{
    char b[200]; int k, n = 0;
    b[0] = 0;
    for (k = 0; k < 512 && n < 180; k++) if (set[k >> 3] >> (k & 7) & 1) n += sprintf(b + n, " %d", k);
    t_line("parse %-12s -> %d:%s", what, r, b);
}

/* lane 6.S: the text layout (pf_overlay_text_fit), a sprite's visible part (pad_sprite_extent) */
static void fit(int w, int h, int len)
{
    int px, x0, y0, lw, lh, n = pf_overlay_text_fit(w, h, len, &px, &x0, &y0, &lw, &lh);
    t_line("fit %d %d %d: %d px %d x0 %d y0 %d lw %d lh %d", w, h, len, n, px, x0, y0, lw, lh);
}
static void extent(const char *what, const unsigned char *pic, int frame)
{
    int r = -1, c = -1, h = -1, w = -1, n = pad_sprite_extent(pic, frame, &r, &c, &h, &w);
    t_line("extent %-8s: %d row %d col %d h %d w %d", what, n, r, c, h, w);
}
/* a one-frame sprite set of rows x cols (cols a multiple of 8) with a key byte, from rows of palette indices */
static void planar(unsigned char *out, int rows, int cols, int key, const unsigned char *px)
{
    int r, c, plane = rows * cols / 4, size = 1 + rows * cols;
    out[0] = (unsigned char)size; out[1] = (unsigned char)(size >> 8); out[2] = 1; out[3] = 0;
    out[4] = (unsigned char)rows; out[5] = 0; out[6] = (unsigned char)(cols / 8); out[7] = 0x80; out[8] = (unsigned char)key;
    for (r = 0; r < rows; r++) for (c = 0; c < cols; c++) out[9 + (c & 3) * plane + r * (cols / 4) + (c >> 2)] = px[r * cols + c];
}
int main(void)
{
    int k, col, row, kind, page, w, h, key, x0, px, n;
    static const int c1[2] = { 13, 3 }, c2[2] = { 5, 0 }, c3[2] = { 0, 4 };
    /* a sprite set of two frames, 8 x 2 pixels, a key byte before each frame: per frame four planes of 2 x 2 bytes */
    static const unsigned char pic[8 + 2 * 17] = { 17, 0, 0, 0, 2, 0, 1, 0x80,
        0x07, 0x10, 0x11, 0x12, 0x13, 0x20, 0x21, 0x22, 0x23, 0x30, 0x31, 0x32, 0x33, 0x40, 0x41, 0x42, 0x43,
        0x09, 0x60, 0x61, 0x62, 0x63, 0x70, 0x71, 0x72, 0x73, 0x80, 0x81, 0x82, 0x83, 0x90, 0x91, 0x92, 0x93 };
    static const unsigned char nokey[8 + 16] = { 16, 0, 0, 0, 2, 0, 1, 0x00,
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
    unsigned char px16[64], set[64], back[64]; char text[400]; static const char *names[512];
    static const char in1[] = "RAVENLOFT PAD FAVOURITES 1\nitem 3\nitem 63 POTION\nitem 300\r\nitem 512\nitem x\nspell AB 4\nitem 63\nitem 12a\n item 5\nitem 7";
    t_check("fix.B1131 switch on", FIX_B1131, 1);
    /* the pointer */
    t_line("point up 8: %d, right 8: %d, down right 8: %d, left 8: %d", pad_wheel_point(0, -1024, 8, -1), pad_wheel_point(1024, 0, 8, -1), pad_wheel_point(724, 724, 8, -1), pad_wheel_point(-1024, 0, 8, -1));
    t_line("point down of 3: %d, up of 1: %d, left of 2: %d", pad_wheel_point(0, 1024, 3, -1), pad_wheel_point(0, -1024, 1, -1), pad_wheel_point(-1024, 0, 2, -1));
    t_line("point near the centre keeps 5 of 8: %d, 7 of 4: %d, none: %d", pad_wheel_point(300, 300, 8, 5), pad_wheel_point(300, 300, 4, 7), pad_wheel_point(0, 0, 8, -1));
    t_line("point edge 640: %d, 639: %d, no segments: %d", pad_wheel_point(640, 0, 4, -1), pad_wheel_point(639, 0, 4, -1), pad_wheel_point(0, -1024, 0, 2));
    /* the pages */
    t_line("pages 0 1 8 9 16 17: %d %d %d %d %d %d", pad_wheel_pages(0), pad_wheel_pages(1), pad_wheel_pages(8), pad_wheel_pages(9), pad_wheel_pages(16), pad_wheel_pages(17));
    kind = 0; page = 0;
    step("13/3", c1, &kind, &page, 1); step("13/3", c1, &kind, &page, 1); step("13/3", c1, &kind, &page, 1);
    step("13/3", c1, &kind, &page, -1); step("13/3", c1, &kind, &page, -1); step("13/3", c1, &kind, &page, -1);
    kind = 0; page = 0; step("5/0", c2, &kind, &page, 1);
    kind = 1; page = 0; step("0/4", c3, &kind, &page, -1);
    kind = 2; page = 0; step("bad kind", c1, &kind, &page, 1);
    /* Use's button, hold 3 */
    use("down", PADUI_USE, 3); use("up.tap", 0, 3);
    use("down", PADUI_USE, 3); use("held", PADUI_USE, 3); use("held.open", PADUI_USE, 3); use("held.more", PADUI_USE | PADUI_INTERACT, 3);
    use("up.release", 0, 3); use("idle", 0, 3); use("other", PADUI_INTERACT, 3);
    use("hold0", PADUI_USE, 0); use("up", 0, 0);
    /* the D-pad */
    t_line("dpad: open 2 %d, close %d, held same %d, switch %d, none %d, first of two %d", pad_wheel_dpad(0, -1, PADUI_MEMBER(2)), pad_wheel_dpad(1, 2, PADUI_MEMBER(2)),
           pad_wheel_dpad(2, 2, PADUI_MEMBER(2)), pad_wheel_dpad(1, 2, PADUI_MEMBER(0)), pad_wheel_dpad(1, 2, 0), pad_wheel_dpad(0, -1, PADUI_MEMBER(1) | PADUI_MEMBER(3)));
    /* the ring */
    for (k = 0; k < 4; k++) { pad_wheel_centre(k, &col, &row); t_line("centre %d: %d %d", k, col, row); }
    pad_wheel_seg_pos(1, 8, 0, &col, &row); t_line("seg 1 8 0: %d %d", col, row);
    pad_wheel_seg_pos(1, 8, 2, &col, &row); t_line("seg 1 8 2: %d %d", col, row);
    pad_wheel_seg_pos(1, 8, 3, &col, &row); t_line("seg 1 8 3: %d %d", col, row);
    pad_wheel_seg_pos(1, 8, 5, &col, &row); t_line("seg 1 8 5: %d %d", col, row);
    pad_wheel_seg_pos(0, 3, 2, &col, &row); t_line("seg 0 3 2: %d %d", col, row);
    pad_wheel_seg_pos(3, 1, 0, &col, &row); t_line("seg 3 1 0: %d %d", col, row);
    pad_wheel_seg_pos(1, 8, 9, &col, &row); t_line("seg 1 8 9: %d %d", col, row);
    /* the sprite's pixels */
    for (k = 0; k < 2; k++) {
        memset(px16, 0, sizeof px16);
        n = pad_sprite_pixels(pic, k, px16, sizeof px16, &w, &h, &key);
        t_line("sprite frame %d: %d %dx%d key %d: %02x %02x %02x %02x %02x %02x %02x %02x / %02x %02x %02x %02x %02x %02x %02x %02x", k, n, w, h, key,
               px16[0], px16[1], px16[2], px16[3], px16[4], px16[5], px16[6], px16[7], px16[8], px16[9], px16[10], px16[11], px16[12], px16[13], px16[14], px16[15]);
    }
    n = pad_sprite_pixels(nokey, 0, px16, sizeof px16, &w, &h, &key);
    t_line("sprite no key: %d key %d: %d %d %d %d %d / %d", n, key, px16[0], px16[1], px16[2], px16[3], px16[4], px16[8]);
    t_line("sprite too big: %d, none: %d", pad_sprite_pixels(pic, 0, px16, 15, &w, &h, &key), pad_sprite_pixels(0, 0, px16, 64, &w, &h, &key));
    /* lane 6.T: the backdrop of a picture without a key: joined to the border it becomes the key, enclosed it stays */
    {
        static const unsigned char hand[] = { 0, 0, 0, 0, 0, 0,
                                              0, 5, 5, 5, 0, 0,
                                              0, 5, 0, 5, 0, 5,
                                              0, 5, 5, 5, 0, 0,
                                              1, 0, 0, 0, 0, 5 };
        unsigned char b[30], all[256]; int i, r;
        memcpy(b, hand, sizeof b);
        r = pad_sprite_backdrop(b, 6, 5);
        t_line("backdrop key %d", r);
        for (i = 0; i < 5; i++) t_line("backdrop row %d: %d %d %d %d %d %d", i, b[6 * i], b[6 * i + 1], b[6 * i + 2], b[6 * i + 3], b[6 * i + 4], b[6 * i + 5]);
        for (i = 0; i < 256; i++) all[i] = (unsigned char)i;
        t_line("backdrop all colours: %d (first %d), none: %d, empty: %d", pad_sprite_backdrop(all, 16, 16), all[0], pad_sprite_backdrop(0, 4, 4), pad_sprite_backdrop(b, 0, 5));
    }
    /* the scrolls and the spells' targets */
    {
        static const short items[] = { 0xa7, 0xad, 0xae, 0xb3, 0xb4, 0xb9, 0xd3, 0xba, 0xc1, 0xc2, 0xc9, 0xca, 0xd0, 0xd2, 0xd4, 0xdb, 0xdf, 0xe2, 0xe4, 0x12d, 0x114, 0x128, 0xa6, 0xe5 };
        char b[300]; int p = 0;
        for (k = 0; k < (int)(sizeof items / sizeof items[0]); k++) p += sprintf(b + p, " %x:%d", items[k], pad_scroll_spell(items[k]));
        t_line("scrolls:%s", b);
        t_line("targets: 0a %d, 0d %d, 7a %d, 18 %d, 00 %d, 82 %d, 21 %d, 04 %d, 1b %d, 58 %d", pad_spell_target(0x0a), pad_spell_target(0x0d), pad_spell_target(0x7a), pad_spell_target(0x18),
               pad_spell_target(0x00), pad_spell_target(0x82), pad_spell_target(0x21), pad_spell_target(0x04), pad_spell_target(0x1b), pad_spell_target(0x58));
    }
    /* the favourites file */
    memset(set, 0, sizeof set); set[0] = 1 << 3; set[63 >> 3] |= 1 << (63 & 7); set[300 >> 3] |= 1 << (300 & 7);
    names[63] = "POTION";
    n = pad_fav_encode(set, names, text, sizeof text); t_line("encode: %d", n); shown("text", text);
    n = pad_fav_encode(set, names, text, 40); t_line("encode in 40: %d", n); shown("text", text);
    n = pad_fav_encode(set, 0, text, sizeof text); shown("no names", text);
    memset(back, 0xff, sizeof back);
    set_line("round trip", back, pad_fav_parse(text, n, back));
    set_line("lines", back, pad_fav_parse(in1, (int)strlen(in1), back));
    memset(back, 0, sizeof back); back[1] = 1;
    n = pad_fav_parse("RAVENLOFT PAD\nitem 3\n", 20, back); t_line("parse no header: %d, set kept %d", n, back[1]);
    set_line("header only", back, pad_fav_parse("RAVENLOFT PAD FAVOURITES 2", 26, back));
    /* the overlay's new items */
    clip("image", PF_OVL_IMAGE, 3, PF_OVL_WHITE, 70, 0x110, 16, 32);
    clip("image.slot", PF_OVL_IMAGE, PF_OVERLAY_IMAGES, PF_OVL_WHITE, 70, 0x110, 16, 32);
    clip("image.view", PF_OVL_IMAGE, 0, PF_OVL_DIM, 70, 0xf0, 16, 32);
    clip("text", PF_OVL_TEXT, 0, PF_OVL_WHITE, 0, 0x105, 200, 9);
    clip("text.edge", PF_OVL_TEXT, 0, PF_OVL_WHITE, 130, 0x105, 200, 9);
    fit(200, 18, 20); fit(600, 9, 10); fit(4, 9, 3); fit(100, 0, 5);
    fit(240, 24, 3); fit(80, 40, 2); fit(80, 47, 1);   /* lane 6.S: centred in height too, the drawn extent */
    /* lane 6.S: the highlight's margin, a sprite's visible part */
    { int f[4]; PADOVL_ROUND(10, 20, 30, 40, f); t_line("round 10 20 30 40: col %d row %d w %d h %d", f[0], f[1], f[2], f[3]); }
    extent("pic 0", pic, 0); extent("pic 1", pic, 1); extent("no key", nokey, 0); extent("none", 0, 0); extent("frame -1", pic, -1);
    {
        static const unsigned char holes[8 * 3] = { 0, 0, 0, 0, 0, 0, 0, 0,  0, 0, 5, 5, 5, 5, 0, 0,  0, 0, 0, 6, 0, 0, 0, 0 };
        static const unsigned char corner[8 * 3] = { 0, 0, 0, 0, 0, 0, 0, 9,  0, 0, 0, 0, 0, 0, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0 };
        static const unsigned char empty[8 * 3] = { 0 };
        static const unsigned char edges[8 * 3] = { 4, 0, 0, 0, 0, 0, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0,  0, 0, 0, 0, 0, 0, 0, 4 };
        unsigned char sp[8 + 1 + 24];
        planar(sp, 3, 8, 0, holes); extent("holes", sp, 0);
        planar(sp, 3, 8, 0, corner); extent("corner", sp, 0);
        planar(sp, 3, 8, 0, edges); extent("edges", sp, 0);
        planar(sp, 3, 8, 0, empty); extent("all key", sp, 0);
        planar(sp, 3, 8, 5, holes); extent("key 5", sp, 0);
    }
    t_line("font A0 %02x A3 %02x a3 %02x 70 %02x sp %02x # %02x X2 %02x :1 %02x A7 %02x !6 %02x", pf_overlay_font('A', 0), pf_overlay_font('A', 3), pf_overlay_font('a', 3), pf_overlay_font('7', 0),
           pf_overlay_font(' ', 3), pf_overlay_font('#', 3), pf_overlay_font('X', 2), pf_overlay_font(':', 1), pf_overlay_font('A', 7), pf_overlay_font('!', 6));
    return t_done();
}
