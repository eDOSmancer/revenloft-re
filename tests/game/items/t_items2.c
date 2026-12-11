/* Class 3 unit test, CODE.2: the item-use and story-item functions of m33df0 that reach drawing, input, sound and the
   quest flags (the rule predicates are in t_items.c), from the unmodified object build/CODE2/cc/M33DF0.OBJ (docs/REFACTOR.md
   5.5, class 3 technique).  Every callee outside the module is a driver-side fake that logs its arguments (tests/include/lg.h)
   and returns scripted values: the quest flag table is a driver array (quest_flag_test reads it, quest_flag_set sets it), the
   mouse / key polls follow a script that ends the wait loops, the resource lookup returns a driver-side picture header.  The
   state the functions read (party records, level header, entities, doors, map cells, item and container tables, the draw
   list) is a fixture set through data stubs of other modules.  Per case: the changed state, the ordered call log and the
   CRC of everything else the fixture knows ("nothing else changed", except the objects the function may write).
   covers: story_end_game hud_clear_hand hud_set_hand_cooldown ui_magnifier_save_rect ui_magnifier_run item_read_with_glass item_read_document item_shoot_bow item_fire_sling story_use_tome_of_evil story_use_special_scroll story_use_golden_dust spell_cast_from_scroll story_dig_with_pick item_potion_heal */
/* branch-review: item_read_with_glass CODE2 (4.V4)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items2.txt (read_with_glass k=0 .. 11: the picture width by k & 1 / k & 2, the
 *   height by k & 4, the saved music group 4 for k & 8, else -1)
 *   if#1    pic_x < 0: taken read_with_glass (k=2: 506 columns); not taken read_with_glass (k=0)
 *   if#2    pic_y < 0: taken read_with_glass (k=4: 720 rows); not taken read_with_glass (k=0)
 *   if#3    saved_group != -1: taken read_with_glass (k=8: snd_music_play at the end); not taken read_with_glass (k=0)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: item_read_document CODE2 (4.V4)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items2.txt (read_document k=0 .. 47: picture 2 / 5 by k & 1, caption 0 / 3 / 6 by
 *   (k >> 1) % 3, the picture header by k & 16 / k & 32, quest flags by bits of k, the key script for k & 8, music group -1 for k % 5 == 0)
 *   if#1    pic_x < 0: taken read_document (k=16 .. 31: width 2 x 506); not taken read_document (k=0 .. 15)
 *   if#2    pic_y < 0: taken read_document (k=32 .. 47: height 720); not taken read_document (k=0 .. 31)
 *   if#3    caption == 5 || caption == 2: first operand read_document (s=6); second operand read_document (s=3); neither read_document (s=0)
 *   if#4    caption != -1: taken read_document (s=3, s=6: res_string_get, the text); not taken read_document (s=0)
 *   if#5    picture == 5: taken read_document (p=5, odd k); not taken read_document (p=2)
 *   if#6    quest_flag_test(0): taken read_document (k=3, k & 2); not taken read_document (k=1)
 *   if#7    quest_flag_test(1): taken read_document (k=5); not taken read_document (k=1)
 *   if#8    quest_flag_test(2): taken read_document (k=9); not taken read_document (k=1)
 *   if#9    quest_flag_test(3): taken read_document (k=17); not taken read_document (k=1)
 *   loop#1  while (mouse_poll_buttons()): body read_document (keys=0: the first poll 1); exit at once read_document (keys=1) read_document_held
 *   loop#2  while (!mouse_poll_buttons() && !eng_key_peek()): body read_document (keys=0, keys=1) read_document_late (two peeks without a key); the mouse operand
 *           ends it read_document (keys=0) read_document_held; the key operand ends it read_document (keys=1) read_document_late
 *   loop#3  while (mouse_poll_buttons() || eng_key_peek()): the mouse operand keeps it read_document_held (the button still held after the press); the key operand
 *           keeps it read_document (keys=0, keys=1); exit read_document read_document_held
 *   if#10   saved_group != -1: taken read_document (k=1: group 8, snd_music_play at the end); not taken read_document (k=0, k=5: group -1)
 *   mutate-branches: 16 of 16 killed (CONFIG=reference); the key operand of loop#2 (+0x1da) survived without read_document_late (equivalent on the keys=1 script)
 *   cases added: read_document_held read_document_late (4.V4)
 */
/* branch-review: spell_cast_from_scroll CODE2 (4.H1)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items2.txt (spell_from_scroll: k=0..15, the result
 *   of the faked spell_cast 1 / 0 / -2 / 3, members 0..3, both hands; each line shows the hands, the dirty flag and the text)
 *   if#1    result == 1: taken spell_from_scroll (k=0..3, "CASTS"); not taken spell_from_scroll (k=4..15)
 *   if#2    result == 0: taken spell_from_scroll (k=4..7, no text: the failure message); not taken spell_from_scroll (k=8..15)
 *   if#3    result == -2: taken spell_from_scroll (k=8..11, "CASTS"); not taken spell_from_scroll (k=12..15: item restored, hands=-1,45..48)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: story_dig_with_pick CODE2 (4.S5)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items2.txt (the dig sweep: levels 10 .. 12, columns 1 .. 5, rows 0x75 .. 0x7b,
 *   quest flag 0x40 clear / set; the nine hits are printed, the rest is in the sweep CRC)
 *   if#1    flag clear && level 11 && column 2 .. 4 && row 0x77 .. 0x79 (six operands): taken dig (level=11 col=2..4 row=77..79 flag=0); the flag set,
 *           level 10 / 12, column 1 / 5, row 0x75, 0x76 / 0x7a, 0x7b each fail one operand dig (sweep crc, hits=9)
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
/* branch-review: item_shoot_bow CODE2 (4.S5)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items2.txt (shoot_bow k=0 .. 13)
 *   if#1    no quiver (inv[19] == -1): message, return shoot_bow (k=0); a quiver shoot_bow (k=1 .. 13)
 *   loop#1  container slots 0 .. capacity - 1: exit at the bound shoot_bow (k=1: four empty slots; k=9: capacity 0, not entered); early exit (break)
 *           shoot_bow (k=2 .. 8, 10 .. 13)
 *   if#2    slot holds an arrow: shot shoot_bow (k=2 slot 0, k=5 slot 3, k=6 slot 1); empty shoot_bow (k=3: slots 0 empty, k=6: slot 0 empty)
 *   if#3    k == capacity (no arrow found): message shoot_bow (k=1, k=9); shot shoot_bow (k=2)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: story_use_golden_dust CODE2 (4.S5)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items2.txt (the golden_dust sweep: 600 seeded worlds of 1 .. 4 monsters of
 *   types 0x3b / 0x3c / 0x10 and others on cells 0 .. 5 with / without flag 0x40, quest flags 0x35 / 0x36 set in a fifth; sample lines golden_dust t=...,
 *   every case in the sweep CRC: dialogues=462)
 *   loop#1  monsters 0 .. n_monsters - 1: exit at the bound golden_dust (no early exit)
 *   if#1    type 0x3b && flag 0x35 clear (two operands): taken golden_dust (dialogue 0x19); 0x3b with 0x35 set golden_dust; other type golden_dust
 *   if#2    its cell has flag 0x40: encounter 0x19 golden_dust; not golden_dust
 *   if#3    type 0x3c && flag 0x36 clear (two operands): taken golden_dust (dialogue 0x1a); 0x3c with 0x36 set golden_dust; other type golden_dust
 *   if#4    its cell has flag 0x40: encounter 0x1a golden_dust; not golden_dust
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 */
/* branch-review: story_use_special_scroll CODE2 (4.S5)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items2.txt (the special_scroll sweep: 600 seeded worlds, monsters of type 0x37
 *   and others, quest flags 0x43, 0x32 .. 0x34 set in four fifths, 0x27 in a fifth; sample lines special_scroll t=..., all cases in the sweep CRC)
 *   if#1    flag 0x27 set: return special_scroll (no call logged); clear special_scroll
 *   loop#1  monsters: exit at the bound special_scroll (pending 0x15 / a scroll used without the three flags); early exit (break) special_scroll (flag 0x27 set, encounter 0x15)
 *   if#2    type 0x37 && cell flag 0x40 && flag 0x43 (three operands): taken special_scroll; each operand false special_scroll
 *   if#3    flags 0x32, 0x33, 0x34 all set (three operands): encounter 0x15 special_scroll; one missing special_scroll
 *   loop#2  monsters (type 0x37 flagged): exit at the bound special_scroll
 *   if#4    type 0x37: absent bit set special_scroll; other type special_scroll
 *   if#5    k == n_monsters && !found (two operands): story event 0x15 special_scroll (pending_set=186); found special_scroll; loop left early special_scroll
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 */
/* branch-review: story_use_tome_of_evil CODE2 (4.S5)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items2.txt (the tome_of_evil sweep: 600 seeded worlds, monsters of types 0x39,
 *   0x29, 0x2a, 0x3a and others, quest flags 0 .. 3 set in four fifths, 0x2c in a fifth; sample lines tome_of_evil t=..., all in the sweep CRC)
 *   if#1    flag 0x2c clear && flags 0, 1, 2, 2 set (five operands): the search tome_of_evil; each operand false tome_of_evil (document_shown=507)
 *   loop#1  monsters: exit at the bound tome_of_evil (pending 0x19, the document); early exit (break) tome_of_evil (encounter 0x17)
 *   if#2    type 0x39 && cell flag 0x40 (two operands): taken tome_of_evil; type 0x39 on a cell without the flag tome_of_evil; other type tome_of_evil
 *   loop#2  monsters (the flips): exit at the bound tome_of_evil
 *   if#3    type 0x29: set tome_of_evil; other tome_of_evil
 *   if#4    type 0x2a: cleared tome_of_evil; other tome_of_evil
 *   if#5    type 0x39: set tome_of_evil; other tome_of_evil
 *   if#6    type 0x3a: cleared tome_of_evil; other tome_of_evil
 *   if#7    mon == n_monsters (no match): story event 0x19 tome_of_evil (pending_set=135); matched tome_of_evil
 *   if#8    mon == n_monsters: the document (picture 5) tome_of_evil; matched tome_of_evil (no document)
 *   mutate-branches: 16 of 16 killed (CONFIG=reference)
 */
/* branch-review: item_fire_sling CODE2 (4.S5)
 *   source: src/game/items/use.c at phase3; case ids of tests/expected/code2/items2.txt (fire_sling k=0 .. 95: mode = k % 6 - 0 empty hand, 1 a stone in hand,
 *   2 a pouch with stones from slot 1, 3 an empty pouch, 4 a pouch of kind 2, 5 another item class; sling 0x31 / 0x10 by bit 6 of k; lay = k / 12 - the draw list
 *   order reversed (0), forward (1), a fixture in front (2), no monster below type 0x22 (3 ..))
 *   if#1    an item in the other hand: fire_sling (mode 1 .. 5); empty hand fire_sling (k=0: "MUST HOLD A SLING STONE")
 *   if#2    class bullet: fire_sling (mode 1, k=1); not fire_sling (k=2)
 *   if#3    class container: fire_sling (k=2 .. 4); other class fire_sling (k=5)
 *   if#4    container kind 3: fire_sling (k=2, k=3); kind 2 fire_sling (k=4)
 *   loop#1  pouch slots: exit at the bound fire_sling (k=3: empty pouch); early exit fire_sling (k=2: stone 55 in slot 1)
 *   if#5    slot holds a stone: fire_sling (k=2, slot 1); empty fire_sling (k=2, slot 0)
 *   if#6    found: fire_sling (k=1, k=2); no stone fire_sling (k=3, 4, 5: "NO STONES")
 *   if#7    sling 0x31: straight ahead fire_sling (k=7, k=8: direction 128); aimed fire_sling (k=1, k=2)
 *   loop#2  depth from the back: exit at the bound (depth -1) fire_sling (lay 3: k=37, 38 - no monster below type 0x22); early exit (throw) fire_sling (k=1)
 *   loop#3  draw entries: early exit (the entry of this order) fire_sling (k=1, k=13); exit at the bound: unreached - every order 0 .. count - 1 is held by
 *           an entry in every case (the fixture's draw lists are permutations)
 *   if#8    entry has this order: fire_sling (k=1); not fire_sling (k=13: forward order, the first entries skipped)
 *   if#9    a monster below type 0x22 (two operands): thrown fire_sling (k=1); a fixture (kind 1) skipped fire_sling (k=25: thrown at the next entry, column
 *           130); type 0x30 fire_sling (k=37)
 *   if#10   depth == -1: source -1 fire_sling (k=37); thrown fire_sling (k=1)
 *   if#11   stone from the hand: hud_clear_hand fire_sling (k=1); from the pouch fire_sling (k=2)
 *   if#12   source == -1 (no target): return fire_sling (k=37 stone kept in the hand, k=38 pouch slot kept); pouch slot emptied fire_sling (k=2)
 *   mutate-branches: 17 of 17 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "lg.h"
#include "records.h"
#include "world.h"
#include "codes.h"

extern void story_end_game(void), hud_clear_hand(int who, int s), hud_set_hand_cooldown(int i, int k, int c, int dur);
extern int ui_magnifier_save_rect(int x, int y, int *px, int *py, int *pw, int *ph);
extern void ui_magnifier_run(void), item_read_with_glass(int a, int b, int c, int d, int e), item_read_document(int p, int s, int dx, int dy, int m);
extern void item_shoot_bow(int i), item_fire_sling(int i, int b, int slot), story_use_tome_of_evil(void), story_use_special_scroll(int a, int b, int c), story_use_golden_dust(int a, int b);
extern void spell_cast_from_scroll(char *sp, int who, int slot), story_dig_with_pick(void), item_potion_heal(int i, int b, short n);

extern struct party_member g_party[4];
extern int g_draw_page, g_level, g_party_x, g_party_y, g_snd_base_world, g_res_base_hud, g_pending_story_event;
int g_cursor_shapes_enabled;   /* a short in the game (m29c80, g_menu_request behind it) that ui_magnifier_run writes as an int (B210): defined here
   with the 4 bytes written (as a 2-byte data stub its upper half landed in whatever stub followed: g_world_active, or another stub when the
   set of linked objects changed - step 3.14) */
extern short g_mouse, g_mouse_col, g_mouse_buttons, g_held_item;
extern unsigned char g_held_item_flag, g_portrait_dirty[8], g_palette[769], g_status_tint_5[512];
extern char g_text_buf[177];
extern unsigned char g_fixtures[9900], g_monsters[2200];
extern unsigned short g_level_map[128 * 128];
extern struct container_type g_container_types[62];
extern unsigned short g_view_draw_count[2];
extern struct draw_entry g_view_draw_list[2][400];
extern P32T(char) g_msg_no_quiver; extern P32T(char) g_msg_no_arrows; extern P32T(char) g_msg_no_stones; extern P32T(char) g_msg_need_sling_stone; extern P32T(char) g_fmt_no_healing_needed; extern P32T(char) g_fmt_feels_better;   /* the module's own strings */
extern P32T(char) g_spell_msg_casts; extern P32T(char) g_spell_msg_fails; extern P32T(char) g_spell_msg_aborted;   /* m32e40's: data stubs here, set by the driver */

/* ---- fakes */
static int quest[0x100], quest_set_log;
static int ticks = 7000, grab_n, grab_log, grab_hash, free_hash, free_n, sprite_ret;
static int ms[12], ks[12], mi, ki, polls, mouse_script, cast_result, note_res;
static unsigned char pic[16];                         /* picture header: +2 width, +4 cell width, +6 height / 8 */
static int music_group = -1, music_song = 5;
static int container_ident, party_ident;
void world_step_and_render(void) { lg("view_render_frame", 0); }
void gfx_present_page(void) { lg("gfx_present_page", 0); }
void snd_sfx_flush_queue(void) { lg("snd_sfx_flush_queue", 0); }
void cine_play(int a) { lg("cine_play", 1, a); }
void game_exit(int a) { lg("game_exit", 1, a); }
void party_set_slot_identified(int a, int b, int c) { lg("party_set_slot_identified", 3, a, b, c); }
unsigned char party_slot_identified(int a, int b) { lg("party_slot_identified", 2, a, b); return (unsigned char)(party_ident + a * 4 + b); }
unsigned char container_slot_identified(int a, int b) { lg("container_slot_identified", 2, a, b); return (unsigned char)(container_ident + a * 8 + b); }
void container_set_slot_identified(int a, int b, int c) { lg("container_set_slot_identified", 3, a, b, c); }
void gfx_set_draw_page(int a) { lg("gfx_set_draw_page", 1, a & 0xff); }
void hud_draw_hand_button(int a, int b, int c) { lg("hud_draw_hand_button", 3, a, b, c); }
void gfx_page_copy_region(int a, int b, int c, int d, int e) { lg("gfx_page_copy_region", 5, a, b, c, d, e); }
int clock_game_ticks(void) { return ticks; }
int gfx_grab_sprite(int a, int b, int c, int d, int e) { grab_n++; grab_hash = grab_hash * 31 + a * 7 + b * 5 + c * 3 + d + e; if (grab_log) lg("gfx_grab_sprite", 5, a, b, c, d, e); return sprite_ret + (grab_n & 0xff); }
void *pf_mem_alloc(int n) { static int buf[512]; lg("mem_alloc", 1, n); return buf; }
void pf_mem_free(void *p) { lg("mem_free", 0); }
void gfx_page_show_back(void) { lg("gfx_page_show_back", 0); }
void gfx_draw_image(int a, int b, int c, int d) { lg("gfx_draw_image", 4, a, b, c, d); }
void res_sprite_free(int a) { free_n++; free_hash = free_hash * 31 + a; if (grab_log) lg("res_sprite_free", 1, a); }
static int clip[4] = { 11, 22, 33, 44 };
void gfx_get_clip(int *p) { lg("gfx_get_clip", 0); p[0] = clip[0]; p[1] = clip[1]; p[2] = clip[2]; p[3] = clip[3]; }
void gfx_set_clip(int a, int b, int c, int d) { lg("gfx_set_clip", 4, a, b, c, d); }
void gfx_draw_image_clipped(int a, int b, int c, int d) { if (grab_log) lg("gfx_draw_image_clipped", 4, a, b, c, d); else { grab_hash = grab_hash * 17 + a + b * 3 + c * 5 + d; free_n += 0; } }
void gfx_draw_res_clip(int a, int b, int c, int d, int e) { lg("gfx_draw_res_clip", 5, a, b, c, d, e); }
void gfx_page_show(int a) { lg("gfx_page_show", 1, a); }
void pal_fade_in(unsigned char *p, int a, int b, int c, int d, int e) { lg("pal_fade_in", 6, p == g_palette, a, b, c, d, e); }
void pal_fade_out(unsigned char *p, int a, int b, int c, int d, int e) { lg("pal_fade_out", 6, p == g_palette, a, b, c, d, e); }
void sys_poll_quit(void)
{
    polls++;
    if (mouse_script && mi < 12) { g_mouse = (short)(40 * mi + 20); g_mouse_col = (short)(30 * mi + 25); g_mouse_buttons = (short)ms[mi]; mi++; }
}
int snd_music_get_group(void) { lg("snd_music_get_group", 0); return music_group; }
int snd_music_get_song(void) { lg("snd_music_get_song", 0); return music_song; }
void snd_music_fade_out(int a) { lg("snd_music_fade_out", 1, a); }
void snd_music_wait_fade(void) { lg("snd_music_wait_fade", 0); }
void snd_music_play_fade(int a, int b, int c) { lg("snd_music_play_fade", 3, a, b, c); }
void snd_music_play(int a, int b) { lg("snd_music_play", 2, a, b); }
void *res_get(int a, int b) { lg("res_get", 2, a, b); return pic; }
void res_release(int a, int b) { lg("res_release", 2, a, b); }
void pf_video_fill_rect(int a, int b, int c, int d, int e) { lg("pf_video_fill_rect", 5, a, b, c, d, e); }
void gfx_draw_picture(int a, int b, unsigned char *p) { lg("gfx_draw_picture", 3, a, b, p == pic); }
static char spbuf[0x80];
void res_string_get(char *d, int id) { if ((unsigned)id > 0x10000u) id = 100000 + (id - (int)spbuf); lg("res_string_get", 1, id); sprintf(d, "T%d", id); }
void gfx_draw_text_wrapped(int a, int b, int c, int d, int e, char *s, int f) { char t[40]; sprintf(t, "%d,%d,%d,%d,%d,%d:%s", a, b, c, d, e, f, s); lg_s("gfx_draw_text_wrapped", t); }
void gfx_remap_picture(unsigned char *a, unsigned char *b) { lg("gfx_remap_picture", 2, a == g_status_tint_5, b == pic); }
void text_set_colour(unsigned char *p) { lg("text_set_colour", 1, p == g_status_tint_5 ? 5 : p == 0 ? 0 : 9); }
void view_redraw_screen(void) { lg("view_redraw_screen", 0); }
void ui_click_flush(void) { lg("ui_click_flush", 0); }
int quest_flag_test(int q) { return quest[q & 0xff]; }
void quest_flag_set(int q) { lg("quest_flag_set", 1, q); quest[q & 0xff] = 1; }
void dialogue_start_encounter(int a) { lg("dialogue_start_encounter", 1, a); }
int mouse_poll_buttons(void) { int v = mi < 12 ? ms[mi] : 0; mi++; return v; }
int pf_key_peek(void) { int v = ki < 12 ? ks[ki] : 0; ki++; return v; }
void gfx_draw_resource_picture(int a, int b, int c, int d) { lg("gfx_draw_resource_picture", 4, a, b, c, d); }
void gfx_page_show_with_item(int a, int b, int c) { lg("gfx_page_show_with_item", 3, a, b, c); }
void hud_msg_post(char *s) { lg_s("hud_msg_post", s); }
void snd_sfx_queue(int a, int b, int c, int d) { lg("snd_sfx_queue", 4, a, b, c, d); }
void thrown_item_throw(int a, int b, int c, int d) { lg("thrown_item_throw", 4, a, b, c, d); }
int spell_cast(char *sp, int who) { lg("spell_cast", 2, sp ? sp[0] : -1, who); return cast_result; }
void floor_item_drop(int a, int b, int c, int d, int e, int f, int g) { lg("floor_item_drop", 7, a, b, c, d, e, f, g); }
void clock_state_push(int a) { lg("clock_state_push", 1, a); }

/* ---- state */
static unsigned char *dlo, *dhi, *blo, *bhi;
static short slotsA[8], slotsB[8];
static unsigned char tab[0x41 * 0x40];
static unsigned long logcrc(void)
{
    unsigned long c = 0; int k;
    for (k = 0; k < lg_n && k < LG_MAX; k++) c = t_crc(c, lg_text[k], strlen(lg_text[k]));
    return t_crc_long(c, lg_n);
}
static unsigned long world_crc(const t_span *ex, int n)
{
    unsigned long c = 0;
    c ^= t_crc_except(g_party, g_party + 4, ex, n);
    c ^= t_crc_except(&g_level_header, &g_level_header + 1, ex, n) * 3;
    c ^= t_crc_except(g_fixtures, g_fixtures + sizeof g_fixtures, ex, n) * 5;
    c ^= t_crc_except(g_monsters, g_monsters + sizeof g_monsters, ex, n) * 7;
    c ^= t_crc_except(g_level_map, g_level_map + 128 * 128, ex, n) * 9;
    c ^= t_crc_except(g_portrait_dirty, g_portrait_dirty + 8, ex, n) * 11;
    c ^= t_crc_except(g_text_buf, g_text_buf + sizeof g_text_buf, ex, n) * 13;
    c ^= t_crc_except(slotsA, slotsA + 8, ex, n) * 15;
    c ^= t_crc_except(slotsB, slotsB + 8, ex, n) * 17;
    c ^= t_crc_except(g_view_draw_list, g_view_draw_list + 2, ex, n) * 19;
    c ^= t_crc_except(g_view_draw_count, g_view_draw_count + 2, ex, n) * 21;
    c ^= t_crc_except(&g_pending_story_event, &g_pending_story_event + 1, ex, n) * 23;
    c ^= t_crc_except(&g_draw_page, &g_draw_page + 1, ex, n) * 25;
    c ^= t_crc_except(&g_cursor_shapes_enabled, &g_cursor_shapes_enabled + 1, ex, n) * 27;
    c ^= t_crc_except(dlo, dhi, ex, n) * 29;
    c ^= t_crc_except(blo, bhi, ex, n) * 31;
    return c;
}
static void same(const char *id, unsigned long before, const t_span *ex, int n)
{
    if (before != world_crc(ex, n)) { t_line("%s: STATE CHANGED OUTSIDE THE WRITE SET", id); t_fails++; }
}
static void reset(void)
{
    int k;
    memset(g_party, 0, sizeof g_party); memset(&g_level_header, 0, sizeof g_level_header); memset(g_fixtures, 0, sizeof g_fixtures); memset(g_monsters, 0, sizeof g_monsters);
    memset(g_level_map, 0, sizeof g_level_map); memset(g_portrait_dirty, 0, 8); memset(g_text_buf, 0, sizeof g_text_buf); memset(quest, 0, sizeof quest);
    memset(slotsA, 0xff, sizeof slotsA); memset(slotsB, 0xff, sizeof slotsB); memset(g_view_draw_list, 0, sizeof g_view_draw_list); g_view_draw_count[0] = g_view_draw_count[1] = 0;
    for (k = 0; k < 4; k++) memset(g_party[k].inv, 0xff, sizeof g_party[k].inv);
    g_pending_story_event = 0; g_draw_page = 0; g_cursor_shapes_enabled = 1; g_level = 0; g_party_x = 0x00030000 + 0x40; g_party_y = 0x00040000 + 0x80; g_snd_base_world = 500; g_res_base_hud = 200;
    g_mouse = 100; g_mouse_col = 130; g_mouse_buttons = 0; g_held_item = -1; g_held_item_flag = 0;
    lg_reset(); quest_set_log = 0; ticks = 7000; grab_n = grab_hash = free_hash = free_n = 0; grab_log = 0; sprite_ret = 1000; mouse_script = 0; mi = ki = polls = 0; memset(ms, 0, sizeof ms); memset(ks, 0, sizeof ks); ks[1] = ks[2] = 1;   /* default script: a key press ends item_read_document's waits */
    cast_result = 1; music_group = -1; music_song = 5; party_ident = 1; container_ident = 40;
    memset(pic, 0, sizeof pic); pic[2] = 2; pic[4] = 40; pic[6] = 20;
    P32_SET(g_item_types, (struct item_type *)tab);
    strcpy(g_party[0].name, "ALPHA"); strcpy(g_party[1].name, "BETA"); strcpy(g_party[2].name, "GAMMA"); strcpy(g_party[3].name, "DELTA");
}
#define ENT(i) (g_monsters + (i) * 0x16)
static void ent(int i, int type, int cell, int fl) { *(int *)(ENT(i) + 0xb) = fl; *(unsigned short *)(ENT(i) + 0xc) = (unsigned short)cell; *(unsigned short *)(ENT(i) + 0xe) = (unsigned short)type; }   /* the flag int at +0xb overlaps the low byte of the type at +0xe: flags first */
#define ENT_FL(i) (*(int *)(ENT(i) + 0xb))

/* lane 4.V4: the cases added at the end keep the data stub region as the earlier cases left it (the stubcrc line at the end
   hashes that state): a copy before them, written back after them - the region the stubcrc line hashes, through its view
   where the configuration has one (the modular build's state members, PERTURB's gaps: tests/tstub.c, t.c) */
struct t_viewseg { const unsigned char *p; unsigned n; };
struct t_viewdef { const unsigned char *lo, *hi; const struct t_viewseg *seg; };
extern const struct t_viewdef t_views[];
extern const unsigned char *const t_stubfull_key[2];
extern unsigned char t_stubdata_lo[]; extern const unsigned long t_stubdata_total;
static const struct t_viewseg *stub_segs(void)
{
    static struct t_viewseg raw[2]; const struct t_viewdef *v;
    if (t_stubfull_key[0]) for (v = t_views; v->lo; v++) if (v->lo == t_stubfull_key[0] && v->hi == t_stubfull_key[1]) return v->seg;
    raw[0].p = t_stubdata_lo; raw[0].n = (unsigned)t_stubdata_total; raw[1].p = 0; raw[1].n = 0;
    return raw;
}
static unsigned char *stub_keep(void)
{
    const struct t_viewseg *s; unsigned long n = 0; unsigned char *k, *q;
    for (s = stub_segs(); s->n; s++) if (s->p) n += s->n;
    k = q = malloc(n ? n : 1); if (!k) { t_line("no memory for the stub copy\nFAILED"); exit(1); }
    for (s = stub_segs(); s->n; s++) if (s->p) { memcpy(q, s->p, s->n); q += s->n; }
    return k;
}
static void stub_restore(unsigned char *k)
{
    const struct t_viewseg *s; unsigned char *q = k;
    for (s = stub_segs(); s->n; s++) if (s->p) { memcpy((void *)s->p, q, s->n); q += s->n; }
    free(k);
}
int main(void)
{
    int i, j, k, m, a, b, c, n, s, w, x, y; char id[120]; unsigned long before; t_span ex[10];
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)   /* lane 4.A1d: the charge table is a member of g_combat_tables in the product, with its
       content; a zero data stub in the reference's and the phase 3 build's run of this test - the same start here */
    { extern unsigned char g_item_charges[]; memset(g_item_charges, 0, 14); }
#endif
    t_check("region m33df0.data", t_region("m33df0.data", &dlo, &dhi), 1);
    if (!t_region("m33df0.bss", &blo, &bhi)) blo = bhi = 0;
    t_stub_counting = 1;
    for (k = 0; k < (int)sizeof tab; k++) tab[k] = (unsigned char)(k * 5 + 3);
    P32_SET(g_spell_msg_casts, "%s CASTS "); P32_SET(g_spell_msg_fails, "FAILS"); P32_SET(g_spell_msg_aborted, "ABORTED");

    /* ---- story_end_game */
    reset(); before = world_crc(0, 0); story_end_game(); lg_dump("story_end_game"); same("story_end_game", before, 0, 0);

    /* ---- hud_clear_hand: member x slot (the draw page both ways) */
    for (i = 0; i < 4; i++) for (s = 0; s < 3; s++) for (k = 0; k < 2; k++) {
        reset(); g_draw_page = k; for (j = 0; j < 21; j++) g_party[i].inv[j] = (short)(100 + j);
        ex[0].p = &g_party[i].inv[SLOT_HAND0 + s]; ex[0].n = 2; before = world_crc(ex, 1);
        hud_clear_hand(i, s); sprintf(id, "hud_clear_hand who=%d s=%d page=%d inv=%d,%d,%d", i, s, k, g_party[i].inv[SLOT_HAND0], g_party[i].inv[SLOT_HAND0 + 1], g_party[i].inv[SLOT_HAND0 + 2]); lg_dump(id); same(id, before, ex, 1);
    }
    /* ---- hud_set_hand_cooldown */
    for (i = 0; i < 4; i++) for (k = 0; k < 2; k++) for (c = 0; c < 2; c++) for (n = 0; n < 2; n++) {
        reset(); g_draw_page = n; ticks = 12345; g_party[i].hand_cooldown[0] = 1; g_party[i].hand_cooldown[1] = 2;
        ex[0].p = g_party[i].hand_cooldown; ex[0].n = 8; before = world_crc(ex, 1);
        hud_set_hand_cooldown(i, k, c * 5 - 1, c ? 33 : 0); sprintf(id, "set_hand_cooldown i=%d k=%d c=%d dur=%d page=%d -> %d,%d", i, k, c * 5 - 1, c ? 33 : 0, n, g_party[i].hand_cooldown[0], g_party[i].hand_cooldown[1]); lg_dump(id); same(id, before, ex, 1);
    }

    /* ---- ui_magnifier_save_rect: edges of the 400 x 320 screen, the alignment of y and h */
    {
        static const int xv[] = { -20, 0, 6, 7, 8, 100, 314, 315, 316, 399, 450 };
        static const int yv[] = { -40, 0, 28, 29, 30, 31, 33, 34, 100, 170, 171, 172, 173, 200, 300, 319 };
        unsigned long cc = 0; int px, py, pw, ph, r;
        for (a = 0; a < 11; a++) for (b = 0; b < 16; b++) {
            reset(); g_draw_page = (a + b) & 1; px = py = pw = ph = -77; sprite_ret = 3000 + a * 16 + b; grab_log = 1;
            r = ui_magnifier_save_rect(xv[a], yv[b], &px, &py, &pw, &ph);
            sprintf(id, "save_rect x=%d y=%d -> r=%d rect=%d,%d,%d,%d", xv[a], yv[b], r, px, py, pw, ph);
            if ((a * 16 + b) % 7 == 0) { t_line("%s", id); lg_dump("   log"); } else { cc = t_crc(cc, id, strlen(id)); cc = t_crc_long(cc, logcrc()); lg_reset(); }
        }
        t_line("save_rect sweep crc=%08lx", cc);
    }

    /* ---- ui_magnifier_run: the mouse script ends the loop; the 400 column grabs / frees and the 40 clipped columns per frame are hashed */
    for (k = 0; k < 8; k++) {
        reset(); mouse_script = 1; g_draw_page = k & 1; g_mouse = (short)(k < 4 ? 100 : 390); g_mouse_col = (short)(k & 2 ? 5 : 130);
        for (j = 0; j < 12; j++) ms[j] = j >= 2 + (k % 4) * 2;
        if (k == 7) { g_mouse_buttons = 1; mouse_script = 0; }
        ex[0].p = &g_cursor_shapes_enabled; ex[0].n = 4; ex[1].p = &g_draw_page; ex[1].n = 4; before = world_crc(ex, 2);
        ui_magnifier_run(); sprintf(id, "magnifier_run k=%d", k);
        t_line("%s: polls=%d grabs=%d grab_hash=%08x frees=%d free_hash=%08x cursor=%d page=%d mouse=%d,%d buttons=%d", id, polls, grab_n, grab_hash, free_n, free_hash, g_cursor_shapes_enabled, g_draw_page, g_mouse, g_mouse_col, g_mouse_buttons);
        lg_dump("   log"); same(id, before, ex, 2);
    }

    /* ---- item_read_with_glass: picture sizes (sx / sy clamped at 0), a saved music group or none */
    for (k = 0; k < 12; k++) {
        reset(); g_mouse_buttons = 1; pic[2] = (unsigned char)((k & 1) ? 2 : 1); pic[4] = (unsigned char)((k & 2) ? 250 : 40); pic[5] = (k & 2) ? 1 : 0; pic[6] = (unsigned char)((k & 4) ? 90 : 20);
        music_group = (k & 8) ? 4 : -1; music_song = 17 + k; g_draw_page = k & 1;
        ex[0].p = &g_draw_page; ex[0].n = 4; ex[1].p = &g_cursor_shapes_enabled; ex[1].n = 4; ex[2].p = g_text_buf; ex[2].n = sizeof g_text_buf; before = world_crc(ex, 3);
        item_read_with_glass(3 + k, 5 + k, 10 + k, 6 + (k & 3), 40 + k); sprintf(id, "read_with_glass k=%d", k);
        t_line("%s: grabs=%d frees=%d page=%d", id, grab_n, free_n, g_draw_page); lg_dump("   log"); same(id, before, ex, 3);
    }

    /* ---- item_read_document: picture 5 (the quest marks), caption ids, the two click / key scripts, saved music */
    for (k = 0; k < 48; k++) {
        int pv = (k & 1) ? 5 : 2, sv = (k >> 1) % 3 == 0 ? 0 : (k >> 1) % 3 == 1 ? 3 : 6, keyscript = (k >> 3) & 1;
        reset(); pic[2] = (unsigned char)((k & 16) ? 1 : 2); pic[4] = (unsigned char)((k & 16) ? 250 : 40); pic[5] = (k & 16) ? 1 : 0; pic[6] = (unsigned char)((k & 32) ? 90 : 20);
        quest[0] = k & 2; quest[1] = (k >> 2) & 1; quest[2] = (k >> 3) & 1; quest[3] = (k >> 4) & 1; music_group = (k % 5 == 0) ? -1 : 8; music_song = 3 + k; g_held_item = (short)(k * 3); g_held_item_flag = (unsigned char)k; g_draw_page = k & 1;
        if (keyscript) { ms[0] = 0; ks[0] = 0; ks[1] = 1; ks[2] = 1; ks[3] = 0; }
        else { ms[0] = 1; ms[1] = 0; ms[2] = 0; ms[3] = 1; ms[4] = 0; }
        ex[0].p = &g_draw_page; ex[0].n = 4; ex[1].p = g_text_buf; ex[1].n = sizeof g_text_buf; before = world_crc(ex, 2);
        item_read_document(pv, sv, 30 + k % 7, 11, 21 + k % 3); sprintf(id, "read_document k=%d p=%d s=%d keys=%d", k, pv, sv, keyscript);
        t_line("%s: mouse_polls=%d key_polls=%d polls=%d page=%d", id, mi, ki, polls, g_draw_page); lg_dump("   log"); same(id, before, ex, 2);
    }

    /* ---- item_shoot_bow: no quiver, quiver without arrows, arrows at each slot */
    {
        t_check("sizeof container_type", sizeof(struct container_type), 10);
        for (k = 0; k < 14; k++) {
            reset(); i = k & 3; a = 4 + k % 3; tab[a * 0x41 + 0x31] = 5;
            g_party[i].inv[19] = (short)(k == 0 ? -1 : a);
            g_container_types[5].capacity = 4; P32_SET(g_container_types[5].slots, slotsA);
            for (j = 0; j < 4; j++) slotsA[j] = -1;
            if (k >= 2 && k < 6) slotsA[k - 2] = (short)(60 + k);
            if (k >= 6 && k < 9) { slotsA[3] = (short)(70 + k); slotsA[1] = (short)(80 + k); }
            if (k >= 9) g_container_types[5].capacity = (unsigned char)(k - 9);
            if (k >= 9) { slotsA[0] = 99; slotsA[2] = 98; }
            container_ident = 40;
            ex[0].p = slotsA; ex[0].n = sizeof slotsA; before = world_crc(ex, 1);
            item_shoot_bow(i); sprintf(id, "shoot_bow k=%d who=%d cap=%d", k, i, g_container_types[5].capacity); t_line("%s: slots=%d,%d,%d,%d", id, slotsA[0], slotsA[1], slotsA[2], slotsA[3]); lg_dump("   log"); same(id, before, ex, 1);
        }
    }

    /* ---- item_fire_sling: empty hand, a stone in hand, a pouch with stones, no stones, throw mode 0x31, the draw list scan */
    for (k = 0; k < 96; k++) {
        int mode = k % 6, bb = (k / 6) & 1 ? 0x31 : 0x10, lay = k / 12, slot = k & 1; int N, e, wid;
        reset(); i = (k >> 1) & 3; g_draw_page = (k >> 2) & 1;
        wid = 3 + (k % 5); memset(tab + wid * 0x41, 0, 0x41);
        if (mode == 0) g_party[i].inv[SLOT_HAND0 + slot] = -1;
        else g_party[i].inv[SLOT_HAND0 + slot] = (short)wid;
        tab[wid * 0x41 + 0x2f] = (unsigned char)(mode == 1 ? ITEM_CLASS_BULLET : mode == 5 ? 7 : ITEM_CLASS_CONTAINER);
        tab[wid * 0x41 + 0x31] = 6; g_container_types[6].capacity = 4; g_container_types[6].kind = (unsigned char)(mode == 4 ? 2 : 3); P32_SET(g_container_types[6].slots, slotsB);
        for (j = 0; j < 4; j++) slotsB[j] = (short)((mode == 3 || mode == 4) ? -1 : (j == 2 || j == 3) ? 90 + j : -1);
        if (mode == 2) slotsB[1] = 55;
        N = 5; g_view_draw_count[g_draw_page ^ 1] = (unsigned short)N;
        for (e = 0; e < N; e++) { struct draw_entry *d = &g_view_draw_list[g_draw_page ^ 1][e]; d->order = (unsigned short)(lay ? e : N - 1 - e); d->kind = (short)(lay == 2 && e == 4 ? 1 : (e == 1 ? 1 : 0)); d->index = (unsigned short)(e % 3); d->col = (unsigned short)(100 + e * 10); }
        for (e = 0; e < 3; e++) *(unsigned short *)(ENT(e) + 0xe) = (unsigned short)((lay >= 3 && e < 3) ? 0x30 : (e == 2 ? 0x30 : 0x10 + e));
        party_ident = 3; container_ident = 50;
        ex[0].p = &g_party[i]; ex[0].n = sizeof g_party[i]; ex[1].p = slotsB; ex[1].n = sizeof slotsB; before = world_crc(ex, 2);
        item_fire_sling(i, bb, slot); sprintf(id, "fire_sling k=%d mode=%d b=%x lay=%d slot=%d", k, mode, bb, lay, slot);
        t_line("%s: hand=%d,%d slots=%d,%d,%d,%d", id, g_party[i].inv[SLOT_HAND0], g_party[i].inv[SLOT_HAND0 + 1], slotsB[0], slotsB[1], slotsB[2], slotsB[3]); lg_dump("   log"); same(id, before, ex, 2);
    }

    /* ---- the quest-flag items: seeded random worlds, a hash per case, sample lines */
    {
        static const int types[] = { 0x29, 0x2a, 0x2c, 0x37, 0x39, 0x3a, 0x3b, 0x3c, 0x10, 0x28 };
        int t, cases, np, nd, nq, nr; unsigned long cs, cs_all; int f;
        for (f = 0; f < 3; f++) {
            cs_all = 0; cases = 0; np = nd = nq = nr = 0;
            t_seed(100 + f);
            for (t = 0; t < 600; t++) {
                static const int rel[3][4] = { { 0x39, 0x29, 0x2a, 0x3a }, { 0x37, 0x37, 0x10, 0x37 }, { 0x3b, 0x3c, 0x3b, 0x10 } };
                int ne = 1 + (int)t_rand_n(4), aa = (int)t_rand_n(4), bb = (int)t_rand_n(4), cc = (int)t_rand_n(2);
                reset(); g_level_header.n_monsters = (short)ne;
                for (j = 0; j < ne; j++) { int cell = (int)t_rand_n(6), st = (int)t_rand_n(8), ty = t_rand_n(6) ? rel[f][t_rand_n(4)] : types[t_rand_n(10)]; ent(j, ty, cell, st); }   /* lane 5.E: the original compiler's order (arguments right to left) */
                for (j = 0; j < 6; j++) g_level_map[j] = (unsigned short)(t_rand_n(5) ? 0x40 + t_rand_n(3) * 0x100 : t_rand_n(0x40));
                { static const int on[3][5] = { { 0, 1, 2, 3, 3 }, { 0x43, 0x32, 0x33, 0x34, 0x34 }, { 0x35, 0x36, 0x36, 0x36, 0x36 } };
                  static const int off[3][2] = { { 0x2c, 0x2c }, { 0x27, 0x27 }, { 0x35, 0x36 } };
                  for (j = 0; j < 5; j++) quest[on[f][j] & 0xff] = f == 2 ? 0 : (t_rand_n(5) != 0);
                  quest[off[f][0]] = t_rand_n(5) == 0; if (f == 2) quest[off[f][1]] = t_rand_n(5) == 0; }
                ex[0].p = g_monsters; ex[0].n = sizeof g_monsters; ex[1].p = &g_pending_story_event; ex[1].n = 4; ex[2].p = g_party; ex[2].n = 4 * sizeof g_party[0]; ex[3].p = g_text_buf; ex[3].n = sizeof g_text_buf;
                ex[4].p = g_portrait_dirty; ex[4].n = 8; ex[5].p = g_view_draw_list; ex[5].n = sizeof g_view_draw_list; ex[6].p = &g_draw_page; ex[6].n = 4; ex[7].p = &g_cursor_shapes_enabled; ex[7].n = 4;
                if (t % 50 == 0) before = world_crc(ex, 8);
                if (f == 0) story_use_tome_of_evil(); else if (f == 1) story_use_special_scroll(0x30 + aa, bb, cc); else story_use_golden_dust(aa, bb);
                cs = t_crc(0, g_monsters, 22 * 5); cs = t_crc_long(cs, g_pending_story_event); cs = t_crc(cs, quest, sizeof quest); cs = t_crc_long(cs, logcrc());
                cs_all ^= cs * (unsigned long)(t + 1); cases++;
                sprintf(id, "%s t=%d", f == 0 ? "tome_of_evil" : f == 1 ? "special_scroll" : "golden_dust", t);
                np += g_pending_story_event != 0; for (j = 0; j < lg_n && j < LG_MAX; j++) { nd += strncmp(lg_text[j], "dialogue", 8) == 0; nq += strncmp(lg_text[j], "quest_flag_set", 14) == 0; nr += strncmp(lg_text[j], "gfx_page_show_with_item", 23) == 0; }
                if ((lg_n > 2 && t % 5 == 0) || t % 60 == 0) { t_line("%s: ne=%d pending=%d crc=%08lx", id, ne, g_pending_story_event, cs); lg_dump("   log"); } else lg_reset();
                if (t % 50 == 0) same(id, before, ex, 8);
            }
            t_line("%s sweep: cases=%d crc=%08lx pending_set=%d dialogues=%d flags_set=%d document_shown=%d", f == 0 ? "tome_of_evil" : f == 1 ? "special_scroll" : "golden_dust", cases, cs_all, np, nd, nq, nr);
        }
    }

    /* ---- spell_cast_from_scroll: result 1 / 0 / -2 / other (restored), both hands */
    for (k = 0; k < 16; k++) {
        static const int res[] = { 1, 0, -2, 3 }; reset(); i = k & 3; s = (k >> 2) & 1; cast_result = res[(k >> 2) % 4 == k % 4 ? 0 : (k / 4)]; cast_result = res[k / 4];
        g_party[i].inv[SLOT_HAND0 + s] = (short)(33 + k); party_ident = 9; memset(spbuf, 0, sizeof spbuf); spbuf[0] = 'A' + k;
        ex[0].p = &g_party[i].inv[SLOT_HAND0]; ex[0].n = 4; ex[1].p = g_text_buf; ex[1].n = sizeof g_text_buf; ex[2].p = g_portrait_dirty; ex[2].n = 8; before = world_crc(ex, 3);
        spell_cast_from_scroll(spbuf, i, s); sprintf(id, "spell_from_scroll k=%d who=%d slot=%d result=%d", k, i, s, cast_result);
        t_line("%s: hands=%d,%d dirty=%d text=%s", id, g_party[i].inv[SLOT_HAND0], g_party[i].inv[SLOT_HAND0 + 1], g_portrait_dirty[i], g_text_buf); lg_dump("   log"); same(id, before, ex, 3);
    }

    /* ---- story_dig_with_pick: the level, the party cell window and the flag */
    {
        int lv, col, row, q; unsigned long cs = 0; int hits = 0;
        for (lv = 10; lv <= 12; lv++) for (col = 1; col <= 5; col++) for (row = 0x75; row <= 0x7b; row++) for (q = 0; q < 2; q++) {
            reset(); g_level = lv; g_party_x = (col << 16) + 0x1234; g_party_y = (row << 16) + 0x4321; quest[0x40] = q;
            before = world_crc(0, 0); story_dig_with_pick(); cs = t_crc_long(cs, logcrc()); hits += lg_n > 0; same("story_dig_with_pick", before, 0, 0);
            if (lg_n) { t_line("dig level=%d col=%d row=%x flag=%d", lv, col, row, q); lg_dump("   log"); } else lg_reset();
        }
        t_line("dig sweep crc=%08lx hits=%d", cs, hits);
    }

    /* ---- item_potion_heal: full health message, the heal clamp at the maximum */
    for (k = 0; k < 24; k++) {
        reset(); i = k & 3; g_party[i].hp = (short)((k & 4) ? 20 : 5 + k); g_party[i].hp_max = (short)((k & 4) ? 20 : 30); if ((k & 12) == 8) g_party[i].hp_max = 40;
        ticks = 900 + k;
        ex[0].p = &g_party[i].hp; ex[0].n = 2; ex[1].p = g_party[i].hand_cooldown; ex[1].n = 8; ex[2].p = g_party[i].inv; ex[2].n = sizeof g_party[i].inv; ex[3].p = g_text_buf; ex[3].n = sizeof g_text_buf; ex[4].p = g_portrait_dirty; ex[4].n = 8; before = world_crc(ex, 5);
        item_potion_heal(i, k & 1, (short)(k * 3 - 8)); sprintf(id, "potion_heal k=%d who=%d hp_max=%d n=%d", k, i, g_party[i].hp_max, k * 3 - 8);
        t_line("%s: hp=%d dirty=%d cd=%d,%d text=%s", id, g_party[i].hp, g_portrait_dirty[i], g_party[i].hand_cooldown[0], g_party[i].hand_cooldown[1], g_text_buf); lg_dump("   log"); same(id, before, ex, 5);
    }
    { unsigned char *keep_ = stub_keep();   /* lane 4.V4: the stub region as the cases before left it, for the stubcrc line */
    /* ---- cases added by lane 4.V4: item_read_document with the button still held after the press (the release wait sees it) */
    for (k = 0; k < 1; k++) {
        reset(); pic[2] = 2; pic[4] = 40; pic[5] = 0; pic[6] = 20; quest[0] = quest[1] = quest[2] = quest[3] = 0; music_group = 8; music_song = 3; g_held_item = 7; g_held_item_flag = 1; g_draw_page = 0;
        memset(ms, 0, sizeof ms); memset(ks, 0, sizeof ks); ms[1] = 1; ms[2] = 1;
        ex[0].p = &g_draw_page; ex[0].n = 4; ex[1].p = g_text_buf; ex[1].n = sizeof g_text_buf; before = world_crc(ex, 2);
        item_read_document(2, 0, 30, 11, 21); sprintf(id, "read_document_held k=%d", k);
        t_line("%s: mouse_polls=%d key_polls=%d polls=%d page=%d", id, mi, ki, polls, g_draw_page); lg_dump("   log"); same(id, before, ex, 2);
    }
    /* the key pressed only at the third peek of the press wait (no button): the wait goes on while no key is waiting */
    for (k = 0; k < 1; k++) {
        reset(); pic[2] = 2; pic[4] = 40; pic[5] = 0; pic[6] = 20; quest[0] = quest[1] = quest[2] = quest[3] = 0; music_group = 8; music_song = 4; g_held_item = 7; g_held_item_flag = 1; g_draw_page = 1;
        memset(ms, 0, sizeof ms); memset(ks, 0, sizeof ks); ks[2] = 1;
        ex[0].p = &g_draw_page; ex[0].n = 4; ex[1].p = g_text_buf; ex[1].n = sizeof g_text_buf; before = world_crc(ex, 2);
        item_read_document(2, 0, 30, 11, 21); sprintf(id, "read_document_late k=%d", k);
        t_line("%s: mouse_polls=%d key_polls=%d polls=%d page=%d", id, mi, ki, polls, g_draw_page); lg_dump("   log"); same(id, before, ex, 2);
    }
    stub_restore(keep_); }
    t_line("stubs reached:"); t_stub_report();
    return t_done();

}
