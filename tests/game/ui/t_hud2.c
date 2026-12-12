/* Class 3 / 4 unit test (driver-side fakes with a log), CODE.2 (docs/REFACTOR.md, section 5.5): the screen drawing, the frame and the
   main-screen functions of m2c0c0 (unmodified objects of the module: hud.c, frame.c, main.c, the other files of the link line; its
   own data and bss are real).  Everything outside the module is a driver-side fake: the drawing, page and resource calls log their
   arguments (a log line per call, the head of the log and its CRC are printed per case); pointers are logged as null / non-null or by
   what they hold; the random generator is the C library's, reseeded by the driver.  The functions of the module that these call
   (hud_draw_party_panels from view_redraw_screen, hud_msg_draw / hud_msg_expire from game_pause, snd_start_area_music from
   snd_update_ambient, level_animate_wall_textures, party_status_icon ...) are the real ones.
   ui_draw_stone_frame     the size clamps (width at least 0x40, height at least 0x50), the rounding to 32 x 16 units, tile choices from rand
   hud_draw_view_frame     the two strips and the twelve pieces for palette set 0, 1, 2
   gfx_present_page        page 0 / 1: shown, then the draw page flipped
   hud_draw_hand_button    state -1 (derived: cooling down or a status bit 0xf240 -> 0, bit 0x2000 -> 1, else 2) and 0..5; detect magic with an
                           enchanted / flagged item (state 5); a hand that cannot be used (state 0); an item in the main hand with the mirrored
                           numbers 0x7e..0x85 (sprite mirrored around the draw), another item; no item (the bare-hand glyph by class and race mask,
                           the second hand mirrored); the active hand frame; the cool-down counter (elapsed: cleared, running: drawn)
   hud_draw_party_panels   members dirty / clean; dead (0x8000) with the panel visible / hidden by a spell panel; alive: portrait tint, health bar
                           (full, above 20 %, below), frames for effect / condition bits, the number overlay, the caster icon (spell panel member or
                           not), both hand buttons; with and without flip; spell panels open (state 2: drawn)
   view_set_palette_set    the recapture flag set; the same palette set (nothing else); another one (redraw)
   view_redraw_screen      with and without recapture (strips kept / freed), spell panels open (set to 2), overlay mode 0 / 1 / 2, palette load on recapture
   world_step_and_render       sky set 0xff or not, ceiling texture 0x2c, the options (floors, ceiling, sky) in all combinations, the maximum depth 0x800 or not,
                           a changed facing (plane table rebuilt), the textured plane rows positive / not
   snd_update_ambient      hostile distance 0, 1 (the quiet song), 2 and above (the loud song, volume and tempo from the distance), song numbers 1, 2, other;
                           the random restart of the area music (a seed that makes it fire, one that does not)
   game_pause              the key script: held key first, then released, then pressed; the message text and deadline
   gfx_clear_both_pages    both pages cleared with the screen rows
   sys_check_disk_space    DOS call failing; free space below 2 MB (three lines, exit(1)); between 2 MB and 0x306000 (seven lines and a key);
                           above (nothing); the boundaries 0x200000, 0x2fffff, 0x306000 (the DOS call is a driver fake, exit is a fake that jumps back)
   game_exit               code 10 and 12 (text mode kept), others (gfx_set_mode(0xff)); exit(code) is the fake
   Not reached: nothing by arm in these functions; game_init, main and game_main_loop are in t_main1. */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <dos.h>
#include "world.h"
#include "t.h"
/* branch-review: hud_draw_hand_button CODE2 (4.V4)
 *   source: src/game/ui/hud.c at phase3; case ids of tests/expected/code2/hud2.txt (hand: cs=C h=H item=I st=S - the loop over cs 0 .. 11 of t_hud2.c: status
 *   0 / 0x40 / 0x2000 / 0x8000 / 0x200 (cs 0 .. 4), the state argument -1 / 0 / 3 / 5 / 1 (cs 5 .. 9), hand not usable (cs 10), detect magic (cs 11), the hand's
 *   cooldown 100 (cs 3) / 500 (cs 8), items -1, 5, 0x7e, 0x85, 0x86; hand2.*: the cases added, with the active hand)
 *   if#1    st == -1: taken hand (cs=0 st=-1); not taken hand (cs=6 st=0)
 *   if#2    the hand's block word || status & 0xf240 (st 0): first operand hand (cs=4: word 9); second hand (cs=1: 0x40, cs=3: 0x8000); neither hand (cs=0, cs=2)
 *   if#3    else status & 0x2000 (st 1): taken hand (cs=2); not taken hand (cs=0: st 2)
 *   if#4    g_detect_magic_count && item != -1: both hand (cs=11 item=5); the count 0 hand (cs=0); item -1 hand (cs=11 item=ffff)
 *   if#5    the item's enchantment byte (st 5): taken hand (cs=11 item=5, odd it); not taken hand (cs=11 item=7e)
 *   if#6    the item's word +0x32 (st 5): taken hand (cs=11 item=7e, even it); not taken hand (cs=11 item=5)
 *   if#7    !member_hand_usable (st 0): taken hand (cs=10); not taken hand (cs=0)
 *   if#8    it != -1: taken hand (item=5); not taken hand (item=ffff)
 *   if#9    h == 0 && it >= 0x7e && it < 0x86 (mirror before): all true hand (h=0 item=7e, 85); h 1 hand (h=1 item=7e); it < 0x7e hand (h=0 item=5); it >= 0x86 hand (h=0 item=86)
 *   if#10   the same test (mirror back after the draw): all true hand (h=0 item=7e); h 1 hand (h=1 item=7e); it < 0x7e hand (h=0 item=5); it >= 0x86 hand (h=0 item=86)
 *   if#11   h == 1 (the empty hand's glyph mirrored before): taken hand (h=1 item=ffff); not taken hand (h=0 item=ffff)
 *   if#12   h == 1 (mirrored back): taken hand (h=1 item=ffff) hand2.other; not taken hand (h=0 item=ffff)
 *   if#13   g_active_hand / 2 == i && g_active_hand % 2 == h: both hand2.same (the frame); member differs hand (cs=0: the hand 7 - see the note in the cases added);
 *           the other hand of the member hand2.other
 *   if#14   the hand's cooldown: taken hand (cs=3, cs=8); not taken hand (cs=0)
 *   if#15   clock_game_ticks() > cooldown: taken hand (cs=3: 300 > 100, cleared: cool=0); not taken hand (cs=8: 500, the cooldown picture and count)
 *   mutate-branches: 22 of 22 killed (CONFIG=reference)
 *   cases added: hand2.other hand2.same (4.V4)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 22 of 22 killed (CONFIG=modular)
 */
/* branch-review: hud_draw_party_panels CODE2 (4.V4)
 *   source: src/game/ui/hud.c at phase3; case ids of tests/expected/code2/hud2.txt (panels k=N: the loop over k 0 .. 13 of t_hud2.c - dirty members by (k + i) & 1, all
 *   for k >= 8, none for k 0; spell panels open 1 (k 3, 4), 2 (k 5) / second 1 (k 6, 9), 2 (k 7); dead member 0 (k 8), 2 (k 9); possessed (k 10); marks (k 11); status
 *   0x4000 (k 12); low health (k 13); panels2.mid: the added cases, health 10 and 5 of 20)
 *   loop#1  for (k = 0; k < 4; k++): exit at the bound panels (k=1); no early exit
 *   if#1    !g_portrait_dirty[k] (continue): taken panels (k=0, every member); not taken panels (k=1, members 0 and 2)
 *   if#2    k < 2 && g_spellpanel_open[0]: both panels (k=3: members 0, 1 hidden); k >= 2 panels (k=8: members 2, 3); panel closed panels (k=1)
 *   if#3    k >= 2 && g_spellpanel_open_1: both panels (k=6, k=9); k < 2 panels (k=8: members 0, 1); closed panels (k=8: members 2, 3)
 *   if#4    status & 0x8000 (dead): taken panels (k=8: member 0, k=9: member 2); not taken panels (k=1)
 *   if#5    vis (dead): taken panels (k=8: the picture); not taken panels (k=9: hidden, the picture part)
 *   if#6    vis (alive): taken panels (k=1); not taken panels (k=3: only the caster icon and the hands)
 *   if#7    status & 0x100 (possessed face): taken panels (k=10: member 1); not taken panels (k=1)
 *   if#8    status < 0x4000 (the health bar): taken panels (k=1); not taken panels (k=12: 0x4000)
 *   if#9    pct > 0x50: taken panels (k=1: 21 of 20); not taken panels (k=13) panels2.mid
 *   if#10   pct > 0x14: taken panels2.mid (k=0: 40, colour 0x43); not taken panels (k=13: 12) panels2.mid (k=1: 20, colour 0x57)
 *   if#11   the member's mark word +0x132: taken panels (k=11); not taken panels (k=1)
 *   if#12   status & 0x1e00: taken panels (k=11); not taken panels (k=1)
 *   if#13   the member's word +0x1a6 (the count picture): taken panels (k=11); not taken panels (k=1)
 *   if#14   g_spellpanel_open[k / 2] && g_spellpanel_member[k / 2] == k: both panels (k=3: caster(0,4), k=4: caster(1,4)); closed panels (k=1); another member
 *           panels (k=6: member 2, the panel's member 3)
 *   if#15   flip: taken panels (k=1); not taken panels (k=2)
 *   if#16   g_spellpanel_open[0] == 2: taken panels (k=5); not taken panels (k=3: 1)
 *   if#17   g_spellpanel_open_1 == 2: taken panels (k=7); not taken panels (k=6: 1)
 *   mutate-branches: 21 of 21 killed (CONFIG=reference)
 *   cases added: panels2.mid (4.V4)
 */
/* branch-review: view_redraw_screen CODE2 (4.S13)
 *   source: src/app/code2/main.c at phase3; case ids of tests/expected/code2/hud2.txt (redraw k=0..7: recapture = k bit 1,
 *           strips held for k < 4, spell panels k & 1 / k >> 2 & 1, overlay k % 3; palette_set same=0 reaches it too)
 *   if#1    g_frame_recapture (strips): grabbed redraw (k=2 3 6 7) palette_set (same=0); not taken redraw (k=0 1 4 5)
 *   if#2    g_frame_strip_left held: freed first redraw (k=2 3); none held redraw (k=6 7)
 *   if#3    g_spellpanel_open: set to 2 redraw (k=1 3 5 7: panels=2,.); closed redraw (k=0 2 4 6)
 *   if#4    g_spellpanel_open_1: set to 2 redraw (k=4..7: panels=.,2); closed redraw (k=0..3)
 *   if#5    g_frame_recapture (palette): loaded redraw (k=2 3 6 7); not taken redraw (k=0 1 4 5)
 *   if#6    overlay mode 1: picture 0x7b and the frame redraw (k=1 4 7); other modes redraw (k=0 2 3 5 6)
 *   if#7    overlay mode 2: view picture 0x14 and the frame redraw (k=2 5); other modes redraw (k=0 1 3 4 6 7)
 *   mutate-branches: 7 of 7 killed (CONFIG=reference)
 */
/* branch-review: game_pause CODE2 (4.V2)
 *   source: src/app/code2/main.c at phase3; case ids of tests/expected/code2/hud2.txt (pause (k=N) = row N of the key script sc[] in t_hud2.c, peek values in the log)
 *   loop#1  while (pf_key_peek() == 0x50) (wait for the release of P): exit at once pause (k=1: peek=0; k=2: peek=11); body pause (k=0: peek=50 twice, exit at peek=0)
 *   loop#2  while (pf_key_peek() != 0x50) (wait for P again): exit at once pause (k=0: peek=50 after the release; k=2: peek=50); body pause (k=1: peek=0, exit at peek=50)
 *   none:   no if / case / ?: - the rest is straight-line code
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   5.L: today's code (g_msg_pending a member of g_panels): mutate-branches: 6 of 6 killed (CONFIG=modular)
 */
/* branch-review: sys_check_disk_space CODE2 (4.V2)
 *   source: src/app/code2/main.c at phase3; case ids of tests/expected/code2/hud2.txt (disk (<tag>) = the line "disk <tag> exit=..")
 *   if#1    pf_disk_free(&free) == 0: taken disk (below 2 MB) disk (plenty) and the other five; not taken disk (dos call fails: U1..U7, keyget)
 *   if#2    free < 0x200000: taken disk (below 2 MB: LOW1..3, exit(1)) disk (0x1fe000, just under 2 MB); not taken disk (exactly 2 MB (0x200000): the warning)
 *   if#3    free < 0x306000: taken disk (exactly 2 MB (0x200000)) disk (0x304000, under 0x306000: W1..W6, ANYKEY, keyget); not taken disk (exactly 0x306000: nothing printed) disk (plenty)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: ui_draw_stone_frame CODE2 (4.G3)
 *   source: src/game/ui/hud.c at phase3; case ids of tests/expected/code2/hud2.txt (ten lines `stone w=.. h=..`: the
 *   number of calls and the CRC of the call log, the first calls in full)
 *   if#1    w < 0x40: taken stone (w=0 h=0, w=63 h=79, w=-5 h=-5); not taken stone (w=64 h=80, w=65 h=81)
 *   if#2    h < 0x50: taken stone (w=0 h=0, w=63 h=79, w=-5 h=-5); not taken stone (w=64 h=80, w=65 h=81)
 *   loop#1  j < h (the left edge): exit at the bound stone (every line; h=80: 10 tiles, w=300 h=200: 26); no early exit
 *   loop#2  j < (h - 0x50) / 2 (the right edge): exit at the bound stone (w=65 h=81: one pair, w=64 h=160: five); not entered stone (w=64 h=80)
 *   loop#3  i < (w - 0x40) / 2 (top and bottom): exit at the bound stone (w=65 h=81: one step, w=300 h=200: eight); not entered stone (w=64 h=80)
 *   loop#4  i < w (the fill, columns): exit at the bound stone (every line); no early exit
 *   loop#5  j < h (the fill, rows): exit at the bound stone (every line); no early exit
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 */
/* covers: ui_draw_stone_frame hud_draw_view_frame gfx_present_page hud_draw_hand_button hud_draw_party_panels view_set_palette_set view_redraw_screen world_step_and_render snd_update_ambient game_pause gfx_clear_both_pages sys_check_disk_space game_exit */
extern void ui_draw_stone_frame(int pg, int x, int y, int w, int h), hud_draw_view_frame(void), gfx_present_page(void), hud_draw_hand_button(int i, int h, int st), hud_draw_party_panels(int flip),
            view_set_palette_set(int m), view_redraw_screen(void), world_step_and_render(void), snd_update_ambient(void), game_pause(void), gfx_clear_both_pages(void), sys_check_disk_space(void), game_exit(int code);
extern int g_draw_page, g_palette_set, g_frame_strip_left, g_frame_strip_right, g_view_frame_piece_row[12], g_view_frame_piece_col[12], g_res_base_hud, g_level;
extern short g_detect_magic_count; extern unsigned char g_active_hand, g_portrait_dirty[4], g_spellpanel_open, g_spellpanel_open_1, g_frame_recapture, g_ui_screen, g_world_active, g_msg_pending, g_opt_floors, g_opt_ceiling, g_opt_sky;
extern unsigned char g_party[4 * 0x248], g_status_tint_0_2[768], g_sky_fill_by_light[12];
extern int g_hand_glyph_mask[2], g_spellpanel_member[2], g_res_base_portraits, g_game_clock_dummy, g_view_overlay_mode, g_res_base_view_pics, g_msgline_saved_rect, g_compass_last_angle, g_compass_last_angle_page1,
           g_ray_max_depth, g_plane_row_count, g_plane_direction, g_plane_row_step, g_plane_start_offset, g_ambient_level, g_res_base_textures, g_sky_last_facing, g_party_facing, g_view_scale_table[256], g_view_page_base,
           g_view_subcell_row, g_view_subcell_col, g_msg_expire_tick;
extern short g_held_item, g_gfx_rows, g_pause_requested; extern unsigned char g_held_item_flag; extern char *g_item_types_dummy; extern char g_msg_text[2048]; extern P32T(char) g_msg_game_paused;
extern P32T(char) g_msg_disk_low_1; extern P32T(char) g_msg_disk_low_2; extern P32T(char) g_msg_disk_low_3; extern P32T(char) g_msg_disk_warn_1; extern P32T(char) g_msg_disk_warn_2; extern P32T(char) g_msg_disk_warn_3; extern P32T(char) g_msg_disk_warn_4; extern P32T(char) g_msg_disk_warn_5; extern P32T(char) g_msg_disk_warn_6; extern P32T(char) g_msg_press_any_key;
           extern P32T(char) g_msg_disk_unknown_1; extern P32T(char) g_msg_disk_unknown_2; extern P32T(char) g_msg_disk_unknown_3; extern P32T(char) g_msg_disk_unknown_4; extern P32T(char) g_msg_disk_unknown_5; extern P32T(char) g_msg_disk_unknown_6; extern P32T(char) g_msg_disk_unknown_7;
extern P32S(item_type) g_item_types;

static char L[5000]; static unsigned long lcrc; static int ln, ticks, clk, songs[8], nsong, si, hostile, keys[16], nkeys, ki, usable, rets;
static void R(const char *fmt, ...)
{
    char b[120]; va_list a; int n;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a); lcrc = t_crc(lcrc, b, (unsigned)n + 1); ln++;
    if (strlen(L) + (unsigned)n + 2 < sizeof L) { if (L[0]) strcat(L, " "); strcat(L, b); }
}
static void emit(const char *tag, int head)
{
    if ((int)strlen(L) <= head) t_line("%s calls=%d log:%s", tag, ln, L); else t_line("%s calls=%d crc=%08lx head:%.*s", tag, ln, lcrc, head, L);
    L[0] = 0; ln = 0; lcrc = 0;
}
static int blk[16];
int pf_ticks(void) { return ticks; }
int clock_game_ticks(void) { return clk; }
void gfx_set_draw_page(unsigned char c) { R("page(%d)", c); }
void gfx_draw_image(int a, int b, int c, int d) { R("image(%d,%d,%d,%d)", a, b, c, d == (int)blk ? -77 : d); }
void gfx_page_copy_region(int a, int b, int c, int d, int e) { R("copy(%d,%d,%d,%d,%d)", a, b, c, d, e); }
void gfx_page_show(int p) { R("show(%d)", p); }
void gfx_page_show_with_item(int p, int item, int fl) { R("show_item(%d,%d,%d)", p, item, fl); }
void pagestack_push(int p) { R("push(%d)", p); }
void pagestack_pop(void) { R("pop"); }
void res_load(int a, int b) { R("load(%d,%d)", a, b); }
void res_release(int a, int b) { R("release(%d,%d)", a, b); }
int *res_get(int a, int b) { R("get(%d,%d)", a, b); return blk; }
int gfx_draw_res_clip(int a, int b, int c, int d, int e) { R("clip(%d,%d,%d,%d,%d)", a, b, c, d, e); return 0; }
void gfx_draw_res(int a, int b, int c, int d, int e) { R("res(%d,%d,%d,%d,%d)", a, b, c, d, e); }
void gfx_draw_res_remap(int a, int b, int c, int d, int e, unsigned char *t) { R("remap(%d,%d,%d,%d,%d,t%d)", a, b, c, d, e, (int)(t - g_status_tint_0_2) / 256); }
void gfx_draw_resource_picture(int a, int b, int c, int d) { R("picture(%d,%d,%d,%d)", a, b, c, d); }
void gfx_draw_picture_part(int a, int b, int c, int d, int *p) { R("part(%d,%d,%d,%d,%d)", a, b, c, d, p != 0); }
void pf_video_sprite_mirror(int a, unsigned char *p) { R("mirror(%d,%d)", a, p != 0); }
void text_draw_centred(int a, int b, int c, char *s, int f) { R("centred(%d,%d,%d,'%s',%d)", a, b, c, s, f); }
char *str_int_to_dec(int v) { static char b[16]; sprintf(b, "%d", v); return b; }
void pf_video_fill_rect(int a, int b, int c, int d, int e) { R("fill(%d,%d,%d,%d,%d)", a, b, c, d, e); }
void gfx_draw_frame(int a, int b, int c, int d, int e) { R("frame(%d,%d,%d,%d,%d)", a, b, c, d, e); }
int member_hand_usable(int i, int h) { R("usable(%d,%d)", i, h); return (usable >> (i * 2 + h)) & 1; }
int party_effective_hp(int k) { R("ehp(%d)", k); return rets; }
void hud_draw_caster_icon(int k, int c) { R("caster(%d,%d)", k, c); }
void spellpanel_draw(int s, int f) { R("spanel(%d,%d)", s, f); }
void gfx_set_palette(unsigned char *p) { R("setpal"); }
void pal_load(unsigned char *p, int a, int b, char *name, int n) { R("palload(%d,%d,%s,%d)", a, b, name, n); }
void res_sprite_free(int a) { R("free(%d)", a); }
int gfx_grab_sprite(int a, int b, int c, int d, int e) { R("grab(%d,%d,%d,%d,%d)", a, b, c, d, e); return 500 + a; }
void ui_click_flush(void) { R("clickflush"); }
void sys_poll_quit(void) { R("pollquit"); }
void pf_key_restore_last(void) { R("restorekey"); }
void hud_msg_post(const char *s) { R("post"); }
void view_cast(void) { R("cast"); }
void view_build_plane_table(void) { R("planetable"); }
void view_draw_sky(int c) { R("sky(%d)", c); }
void view_fill_ceiling(int c) { R("fillceil(%d)", c); }
void view_fill_floor(int c) { R("fillfloor(%d)", c); }
void view_draw_textured_plane(void) { R("plane(dir=%d,row=%d,start=%d,rows=%d)", g_plane_direction, g_plane_row_step, g_plane_start_offset, g_plane_row_count); }
void decal_draw_all(void) { R("decals"); }
void world_step(void) { R("world_step"); }
void view_draw_sprites(void) { R("sprites"); }
void view_draw_compass(void) { R("compass"); }
int mon_nearest_hostile_dist(void) { R("hostile"); return hostile; }
int snd_music_get_song(void) { int v = songs[si < nsong ? si : nsong - 1]; si++; R("song=%d", v); return v; }
void snd_music_switch(int a, int b) { R("music_switch(%d,%d)", a, b); }
void snd_music_start(int a) { R("music_start(%d)", a); }
void snd_music_set_volume(int a) { R("volume(%d)", a); }
void snd_music_set_tempo(int a) { R("tempo(%d)", a); }
void snd_sfx_queue(int a, int b, int c, int d) { R("sfx(%d,%d,%d,%d)", a, b, c, d); }
int pf_key_peek(void) { int v = ki < nkeys ? keys[ki] : 0x50; ki++; R("peek=%x", v); return v; }
int pf_key_wait(void) { R("keyget"); return 0; }
void hud_msg_draw_dummy(void) { }
void gfx_set_mode(int m) { R("mode(%x)", m); }
void mouse_refresh_cursor(void) { R("refresh_cursor"); }
void pf_mem_free(void *p) { R("memfree(%d)", p != 0); }
void sintab_free(void) { R("sintab_free"); }
void sys_shutdown_devices(void) { R("shutdown_devices"); }
void pf_dos_print(char *s) { R("print[%s]", s); }
static jmp_buf jb; static int exit_code = -999, armed;
void _exit(int);
void exit(int c) { if (!armed) _exit(c); R("exit(%d)", c); exit_code = c; armed = 0; longjmp(jb, 1); }
static unsigned dfree_rc, dfree_total, dfree_avail, dfree_spc, dfree_bps;
unsigned _dos_getdiskfree(unsigned drive, struct diskfree_t *d) { R("getdiskfree(%u)", drive); d->total_clusters = dfree_total; d->avail_clusters = dfree_avail; d->sectors_per_cluster = dfree_spc; d->bytes_per_sector = dfree_bps; return dfree_rc; }

#define P8(i, o) (g_party + (i) * 0x248 + (o))
#define PW(i, o) (*(unsigned short *)P8(i, o))
#define PS(i, o) (*(short *)P8(i, o))
#define PI(i, o) (*(int *)P8(i, o))
static unsigned char itab[0x41 * 0x90];
static void party_reset(void)
{
    int i, k; memset(g_party, 0, sizeof g_party);
    for (i = 0; i < 4; i++) { for (k = 0; k < 21; k++) PS(i, 0x40 + k * 2) = -1; PS(i, 0x1e) = 20; PS(i, 0x5c) = -1; PS(i, 0x5e) = -1; }
}

extern void scene_ops_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    int i, j, k, n;
#ifdef TEST_MODULAR
    scene_ops_register();   /* the game registers its scene with the engine at start-up (lane 4.G4: also the scene description view_render_scene reads) */
#endif
    t_stub_counting = 1; g_res_base_hud = 1000; P32_SET(g_item_types, (struct item_type *)itab); g_res_base_portraits = 3000;
    for (i = 0; i < (int)sizeof itab; i++) itab[i] = 0;
    for (i = 0; i < 0x90; i++) { *(short *)(itab + i * 0x41 + 0x2d) = (short)(200 + i); *(short *)(itab + i * 0x41 + 0x32) = 0; }

    /* ---- ui_draw_stone_frame */
    {
        static const int sz[10][2] = { { 0, 0 }, { 0x40, 0x50 }, { 0x41, 0x51 }, { 0x3f, 0x4f }, { 100, 100 }, { 300, 200 }, { -5, -5 }, { 0x60, 0x90 }, { 0x80, 0x50 }, { 0x40, 0xa0 } };
        for (i = 0; i < 10; i++) { srand(100 + i); L[0] = 0; ln = 0; lcrc = 0; ui_draw_stone_frame(i & 1, 20 + i, 30 + i, sz[i][0], sz[i][1]); { char t[60]; sprintf(t, "stone w=%d h=%d", sz[i][0], sz[i][1]); emit(t, 200); } }
    }
    /* ---- the view frame */
    for (k = 0; k < 3; k++) {
        g_palette_set = k; g_frame_strip_left = 11; g_frame_strip_right = 22; for (i = 0; i < 12; i++) { g_view_frame_piece_row[i] = 100 + i; g_view_frame_piece_col[i] = 200 + i; }
        hud_draw_view_frame(); { char t[40]; sprintf(t, "view_frame palette=%d", k); emit(t, 400); }
    }
    for (k = 0; k < 2; k++) { g_draw_page = k; gfx_present_page(); { char t[40]; sprintf(t, "present page=%d -> %d", k, g_draw_page); emit(t, 100); } }
    /* ---- the hand buttons */
    {
        int cs, st, it, usb, act, cd;
        static const int items[5] = { -1, 5, 0x7e, 0x85, 0x86 };
        for (cs = 0; cs < 12; cs++) for (k = 0; k < 2; k++) for (it = 0; it < 5; it++) {
            int status = cs == 0 ? 0 : cs == 1 ? 0x0040 : cs == 2 ? 0x2000 : cs == 3 ? 0x8000 : cs == 4 ? 0x0200 : 0;
            st = cs == 5 ? -1 : cs == 6 ? 0 : cs == 7 ? 3 : cs == 8 ? 5 : cs == 9 ? 1 : -1;
            party_reset(); usable = cs == 10 ? 0 : 0xff; g_detect_magic_count = (short)(cs == 11 ? 1 : 0); PW(1, 0x10) = (unsigned short)status; PS(1, 0x5c + k * 2) = (short)items[it]; PS(1, 0x5c + (k ^ 1) * 2) = -1;
            if (cs == 11 && items[it] != -1) { itab[items[it] * 0x41 + 0x37] = (unsigned char)(it & 1 ? 1 : 0); *(short *)(itab + items[it] * 0x41 + 0x32) = (short)(it & 1 ? 0 : 7); } else if (items[it] != -1) { itab[items[it] * 0x41 + 0x37] = 0; *(short *)(itab + items[it] * 0x41 + 0x32) = 0; }
            PI(1, 0x10b + k * 4) = cs == 4 ? 9 : 0; PI(1, 0x19e + k * 4) = cs == 8 ? 500 : cs == 3 ? 100 : 0; PI(1, 0x1aa + k * 4) = 42; PS(1, 0x12) = 2; PS(1, 0x13) = 1; g_active_hand = (unsigned char)(cs == 9 ? 2 + k : 7); clk = 300;
            {   /* lane 5.L: the eight ints this line wrote from g_hand_glyph_mask on reached the original's neighbours - g_active_hand
                   (the low byte of [2]: 7; the three filler bytes behind it stay 0), g_view_spin ([3]) and the first 16 bytes of
                   g_status_tint_0_2 ([4..7]); hand_glyph_mask is the last member of g_panels in the working tree's build (B1102), so
                   the same values are written by name */
                int gm; extern int g_view_spin;
                for (gm = 0; gm < 2; gm++) g_hand_glyph_mask[gm] = gm * 3 + 1;
                g_active_hand = 7; g_view_spin = 10; for (gm = 4; gm < 8; gm++) ((int *)g_status_tint_0_2)[gm - 4] = gm * 3 + 1;
            }
            L[0] = 0; ln = 0; lcrc = 0; hud_draw_hand_button(1, k, st);
            { char t[200]; sprintf(t, "hand cs=%d h=%d item=%x st=%d cool=%d", cs, k, items[it] & 0xffff, st, PI(1, 0x19e + k * 4)); if (it == 0 || it == 2 || cs == 4) emit(t, 330); else { t_line("%s calls=%d crc=%08lx", t, ln, lcrc); L[0] = 0; ln = 0; lcrc = 0; } }
        }
    }
    /* ---- the party panels */
    for (k = 0; k < 14; k++) {
        party_reset(); usable = 0xff; clk = 10; g_draw_page = k & 1; g_spellpanel_open = (unsigned char)(k == 3 || k == 4 ? 1 : k == 5 ? 2 : 0); g_spellpanel_open_1 = (unsigned char)(k == 6 ? 1 : k == 7 ? 2 : 0);
        g_spellpanel_member[0] = k == 4 ? 1 : 0; g_spellpanel_member[1] = 3;
        for (i = 0; i < 4; i++) { g_portrait_dirty[i] = (unsigned char)(k == 0 ? 0 : (k + i) & 1 ? 1 : 0); PS(i, 0x1e) = 20; PW(i, 0x10) = 0; PS(i, 0x12) = (short)i; PS(i, 0x13) = (short)(i & 1); }
        if (k >= 8) for (i = 0; i < 4; i++) g_portrait_dirty[i] = 1;
        if (k == 8) PW(0, 0x10) = 0x8000; if (k == 9) { PW(2, 0x10) = 0x8000; g_spellpanel_open_1 = 1; } if (k == 10) PW(1, 0x10) = 0x0100;
        if (k == 11) { PW(1, 0x10) = 0x1e00; PI(1, 0x132) = 5; PI(1, 0x1a6) = 7; PI(1, 0x1b2) = 9; } if (k == 12) PW(1, 0x10) = 0x4000;
        rets = k == 12 ? 25 : k == 13 ? 3 : 20 + k;
        g_palette_set = k % 3;
        hud_draw_party_panels(k & 1); { char t[60]; sprintf(t, "panels k=%d flip=%d", k, k & 1); emit(t, 360); }
    }
    /* ---- the palette set, the redraw */
    for (k = 0; k < 2; k++) { g_palette_set = 1; g_frame_recapture = 0; party_reset(); view_set_palette_set(k ? 1 : 2); { char t[60]; sprintf(t, "palette_set same=%d recapture=%d now=%d", k, g_frame_recapture, g_palette_set); emit(t, 260); } }
    for (k = 0; k < 8; k++) {
        party_reset(); usable = 0xff; g_draw_page = k & 1; g_frame_recapture = (unsigned char)((k >> 1) & 1); g_frame_strip_left = (k & 4) ? 0 : 55; g_frame_strip_right = 66; g_msgline_saved_rect = 77; g_view_overlay_mode = k % 3; g_held_item = (short)(k - 3); g_held_item_flag = (unsigned char)k;
        g_spellpanel_open = (unsigned char)(k & 1); g_spellpanel_open_1 = (unsigned char)((k >> 2) & 1); g_ui_screen = 9; g_palette_set = k % 3; g_res_base_view_pics = 800; hostile = 0; nsong = 1; songs[0] = 2; si = 0; srand(5);
        g_level_header.sky_set = 0xff; g_opt_floors = g_opt_ceiling = g_opt_sky = 0;
        view_redraw_screen(); { char t[300]; sprintf(t, "redraw k=%d recapture=%d overlay=%d screen=%d dirty=%d%d%d%d panels=%d,%d compass=%d,%d", k, (k >> 1) & 1, k % 3, g_ui_screen, g_portrait_dirty[0], g_portrait_dirty[1], g_portrait_dirty[2], g_portrait_dirty[3], g_spellpanel_open, g_spellpanel_open_1, g_compass_last_angle, g_compass_last_angle_page1); emit(t, 420); }
    }
    /* ---- the 3D frame */
    {
        int cs;
        for (cs = 0; cs < 24; cs++) {
            int sky = cs & 1 ? 0xff : 7, cex = (cs >> 1) & 1, fl = (cs >> 2) & 1, ce = (cs >> 3) & 1, so = (cs >> 4) & 1, dep = cs % 3;
            g_level_header.sky_set = (unsigned char)sky; g_level_header.ceiling_tex = (unsigned char)(cex ? 0x2c : 0x21); g_level_header.floor_tex = 0x33; g_level_header.scenery_left = 4; g_level_header.scenery_right = 9;
            g_opt_floors = (unsigned char)fl; g_opt_ceiling = (unsigned char)ce; g_opt_sky = (unsigned char)so; g_ray_max_depth = dep == 0 ? 0x800 : dep == 1 ? 0x400 : 0x7f8; for (i = 0; i < 256; i++) g_view_scale_table[i] = i * 3;
            g_sky_last_facing = cs & 2 ? 90 : 91; g_party_facing = 90; g_res_base_textures = 600; g_ambient_level = cs % 12; for (i = 0; i < 12; i++) g_sky_fill_by_light[i] = (unsigned char)(i + 100); g_draw_page = cs & 1; g_plane_row_count = 0;
            world_step_and_render(); { char t[300]; sprintf(t, "render cs=%d sky=%02x ceil=%02x floors=%d ceiling=%d skyopt=%d depth=%x rows=%d base=%d subcell=%d,%d lastfacing=%d", cs, sky, g_level_header.ceiling_tex, fl, ce, so, g_ray_max_depth, g_plane_row_count, g_view_page_base != 0, g_view_subcell_row, g_view_subcell_col, g_sky_last_facing); emit(t, 330); }
        }
    }
    /* ---- the ambient sound */
    {
        int seed_fire = 0, seed_quiet = 1, s; static const int hs[5] = { 0, 1, 2, 5, 40 };
        for (s = 1; s < 5000; s++) { srand(s); if ((int)((unsigned)(rand() * 1000) >> 15) > 0x3e6) { seed_fire = s; break; } }
        for (k = 0; k < 5; k++) for (j = 0; j < 4; j++) for (n = 0; n < 2; n++) {
            hostile = hs[k]; nsong = 3; songs[0] = j == 0 ? 1 : j == 1 ? 2 : j == 2 ? 7 : 1; songs[1] = songs[0]; songs[2] = songs[0]; si = 0; g_level = n ? 22 : 0;
            srand(n ? seed_fire : seed_quiet); snd_update_ambient();
            { char t[80]; sprintf(t, "ambient hostile=%d song=%d random=%s", hs[k], songs[0], n ? "fires" : "quiet"); emit(t, 300); }
        }
        t_line("seed that fires the area music: %s", seed_fire ? "found" : "none");
    }
    /* ---- pause */
    for (k = 0; k < 3; k++) {
        static const int sc[3][4] = { { 0x50, 0x50, 0, 0x50 }, { 0, 0, 0x50, 0 }, { 0x11, 0x50, 0x50, 0x50 } };
        for (i = 0; i < 4; i++) keys[i] = sc[k][i]; nkeys = 4; ki = 0; ticks = 1000 + k; P32_SET(g_msg_game_paused, "GAME PAUSED"); g_world_active = 1; g_pause_requested = 1; g_msg_pending = 0; g_msg_expire_tick = 0;
        game_pause(); { char t[100]; sprintf(t, "pause k=%d world=%d requested=%d pending=%d expire=%d text=[%.14s]", k, g_world_active, g_pause_requested, g_msg_pending, g_msg_expire_tick, g_msg_text); emit(t, 400); }
    }
    g_gfx_rows = 400; gfx_clear_both_pages(); emit("clear both pages", 300);
    /* ---- disk space */
    {
        static const struct { unsigned rc, total, avail, spc, bps; const char *tag; } d[] = {
            { 1, 0, 0, 0, 0, "dos call fails" }, { 0, 1000, 100, 8, 1024, "below 2 MB" }, { 0, 1000, 256, 8, 1024, "exactly 2 MB (0x200000)" }, { 0, 1000, 386, 8, 1024, "0x304000, under 0x306000" },
            { 0, 1000, 387, 8, 1024, "exactly 0x306000" }, { 0, 1000, 5000, 8, 1024, "plenty" }, { 0, 1000, 255, 8, 1024, "0x1fe000, just under 2 MB" } };
        P32_SET(g_msg_disk_low_1, "LOW1"); P32_SET(g_msg_disk_low_2, "LOW2"); P32_SET(g_msg_disk_low_3, "LOW3"); P32_SET(g_msg_disk_warn_1, "W1"); P32_SET(g_msg_disk_warn_2, "W2"); P32_SET(g_msg_disk_warn_3, "W3"); P32_SET(g_msg_disk_warn_4, "W4"); P32_SET(g_msg_disk_warn_5, "W5"); P32_SET(g_msg_disk_warn_6, "W6");
        P32_SET(g_msg_press_any_key, "ANYKEY"); P32_SET(g_msg_disk_unknown_1, "U1"); P32_SET(g_msg_disk_unknown_2, "U2"); P32_SET(g_msg_disk_unknown_3, "U3"); P32_SET(g_msg_disk_unknown_4, "U4"); P32_SET(g_msg_disk_unknown_5, "U5"); P32_SET(g_msg_disk_unknown_6, "U6"); P32_SET(g_msg_disk_unknown_7, "U7");
        for (i = 0; i < (int)(sizeof d / sizeof d[0]); i++) {
            dfree_rc = d[i].rc; dfree_total = d[i].total; dfree_avail = d[i].avail; dfree_spc = d[i].spc; dfree_bps = d[i].bps; exit_code = -999;
            armed = 1; if (!setjmp(jb)) sys_check_disk_space(); armed = 0;
            { char t[100]; sprintf(t, "disk %s exit=%d", d[i].tag, exit_code); emit(t, 330); }
        }
    }
    /* ---- the exit */
    for (k = 0; k < 4; k++) {
        static const int codes[4] = { 10, 12, 0, -1 };
        exit_code = -999; armed = 1; if (!setjmp(jb)) game_exit(codes[k]); armed = 0;
        { char t[60]; sprintf(t, "game_exit code=%d exit=%d", codes[k], exit_code); emit(t, 300); }
    }
    /* ---- cases added by lane 4.V4: the hand button of the active member's other hand (no frame) and of the active hand (the frame), and the party
       panels with a health bar between a fifth and the whole (the middle colour) */
    for (i = 0; i < 2; i++) for (k = 0; k < 2; k++) {
        party_reset(); usable = 0xff; g_detect_magic_count = 0; PW(1, 0x10) = 0; PS(1, 0x5c + k * 2) = -1; PS(1, 0x5c + (k ^ 1) * 2) = -1;
        PI(1, 0x10b + k * 4) = 0; PI(1, 0x19e + k * 4) = 0; PI(1, 0x1aa + k * 4) = 42; PS(1, 0x12) = 2; PS(1, 0x13) = 1; clk = 300;
        /* the object is int [2] (c2hud.h): the eight-entry loop of the cases above writes past it into g_active_hand (entry 2 = 7,
           so their cs=9 never had the active hand); here only its two entries, and the active hand after them */
        g_hand_glyph_mask[0] = 1; g_hand_glyph_mask[1] = 4; g_active_hand = (unsigned char)(i == 0 ? 2 + (k ^ 1) : 2 + k);
        L[0] = 0; ln = 0; lcrc = 0; hud_draw_hand_button(1, k, -1);
        { char t[100]; sprintf(t, "hand2.%s h=%d active=%d", i == 0 ? "other" : "same", k, g_active_hand); emit(t, 330); }
    }
    for (k = 0; k < 2; k++) {
        party_reset(); usable = 0xff; clk = 10; g_draw_page = k; g_spellpanel_open = 0; g_spellpanel_open_1 = 0; g_spellpanel_member[0] = 0; g_spellpanel_member[1] = 3;
        for (i = 0; i < 4; i++) { g_portrait_dirty[i] = (unsigned char)(i == 1 + k); PS(i, 0x1e) = 20; PW(i, 0x10) = 0; PS(i, 0x12) = (short)i; PS(i, 0x13) = (short)(i & 1); }
        rets = k ? 5 : 10; g_palette_set = 1;
        hud_draw_party_panels(k); { char t[60]; sprintf(t, "panels2.mid k=%d ehp=%d", k, rets); emit(t, 360); }
    }
    t_stub_report(); t_check("stub report above", 1, 1);
    return t_done();
}
