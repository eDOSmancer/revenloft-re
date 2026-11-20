/* Class 3 unit test, CODE.2: item_use_hand of m33df0 (the use of the item in a hand: the whole switch), from the unmodified object
   build/CODE.2/cc/M33DF0.OBJ (docs/REFACTOR.md 5.5, class 3 technique, same fakes and fixture as t_items2: every callee outside the
   module is a driver-side fake that logs its arguments, the mouse / key polls are scripted, the quest flags are a driver table).
   The functions of the module that item_use_hand calls (item_is_throwable, hud_clear_hand, hud_set_hand_cooldown, member_rearm_hand,
   item_read_document / item_read_with_glass, item_shoot_bow, item_fire_sling, story_*, spell_cast_from_scroll, item_potion_heal) are the
   real ones and run with those fakes.  Per case the line shows the item number, the variant, the state the call changed (the member
   record, portrait flags, pending story event, charges, detect counter, the monster record, the text buffer) and the ordered call log.
   Arms (case taking each):
     return at once            the hand is cooling down (hand_cooldown[hand] != 0)
     throwable item            item_is_throwable true (thrown_item_throw, hud_clear_hand, member_rearm_hand, cooldown)
     class blunt / edged / thrown   party_attack with the target
     class scroll              every scroll item number of the switch (special scrolls 0x114 0x115 0x128, the mage and priest scrolls) and one number
                               without a case
     other classes, by item    0x7f 0x81 0x82 0x83 0x84 (attack, clear the hand); 0x7e 0x80 0x85 0x86 (attack only); 0x4c 0x14a..0x14d (charged: 0 / 1 / 2
                               charges, last charge clears the hand); 0x61..0x64 (story event 0x1a); 0x49 (rod of rebirth); 0x35 (tome of evil); the bow and the
                               slings 0x30 0x31 0x5b; documents 0x38 0x78 0x113 0x8c 0x8d 0x8e 0x8f 0xe5 0xe8 0xe9 0xea 0xeb 0x126; letter halves 0xe6 0xe7 and the
                               magnifying glass 0x7a with the glass / half / other item in the other hand; 0x79 (all five relics: the ending, or one missing:
                               event 0x35); 0x4b (charged detect enemies, with and without charge); 0x4e, 0x4d 0x14e 0x14f (charged missiles); 0x4f (the staff:
                               no charge, no monster picked, a monster of type 8 untouched, another type flagged with a timer); 0x3d 0x3e 0x40 (potions);
                               0x3f 0x3c (healing potions); 0x42 (the ointment: used when hurt or when not diseased / poisoned: the inverted test; four cases);
                               0x7c (golden dust); 0x7b; 0x65 (pick); 0x73 (the ray fan, direction relative to the facing); an item number with no case
   no item (-1): the class becomes 10 (edged), so the call is a bare-handed party_attack with item -1.
   Not reached: nothing by arm; the effects inside the called functions are covered by t_items2.  game_exit and cine_play of the ending are fakes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
/* covers: item_use_hand */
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
extern char *g_msg_no_quiver, *g_msg_no_arrows, *g_msg_no_stones, *g_msg_need_sling_stone, *g_fmt_no_healing_needed, *g_fmt_feels_better;   /* the module's own strings */
extern char *g_spell_msg_casts, *g_spell_msg_fails, *g_spell_msg_aborted;   /* m32e40's: data stubs here, set by the driver */

/* ---- fakes */
static int quest[0x100], quest_set_log;
static int ticks = 7000, grab_n, grab_log, grab_hash, free_hash, free_n, sprite_ret;
static int ms[12], ks[12], mi, ki, polls, mouse_script, cast_result, note_res;
static unsigned char pic[16];                         /* picture header: +2 width, +4 cell width, +6 height / 8 */
static int music_group = -1, music_song = 5;
static int container_ident, party_ident;
void view_render_frame(void) { lg("view_render_frame", 0); }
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
void *mem_alloc(int n) { static int buf[512]; lg("mem_alloc", 1, n); return buf; }
void mem_free(void *p) { lg("mem_free", 0); }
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
int spell_cast(char *sp, int who) { lg("spell_cast", 2, (int)sp, who); return cast_result; }   /* item_use_hand passes the spell NUMBER (0 .. 0x83) as the pointer: logged as it is */
void floor_item_drop(int a, int b, int c, int d, int e, int f, int g) { lg("floor_item_drop", 7, a, b, c, d, e, f, g); }
void clock_state_push(int a) { lg("clock_state_push", 1, a); }

/* ---- state */
static unsigned char *dlo, *dhi, *blo, *bhi;
static short slotsA[8], slotsB[8];
static unsigned char tabbuf[0x41 * 0x152];
#define tab (tabbuf + 0x41)       /* one record in front of the table: item -1 reads it (item_use_hand: ITEMS[-1].cls, item_is_throwable(-1)) */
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
    g_item_types = (struct IT *)tab;
    strcpy(g_party[0].name, "ALPHA"); strcpy(g_party[1].name, "BETA"); strcpy(g_party[2].name, "GAMMA"); strcpy(g_party[3].name, "DELTA");
}
#define ENT(i) (g_monsters + (i) * 0x16)
static void ent(int i, int type, int cell, int fl) { *(int *)(ENT(i) + 0xb) = fl; *(unsigned short *)(ENT(i) + 0xc) = (unsigned short)cell; *(unsigned short *)(ENT(i) + 0xe) = (unsigned short)type; }   /* the flag int at +0xb overlaps the low byte of the type at +0xe: flags first */
#define ENT_FL(i) (*(int *)(ENT(i) + 0xb))


/* ---- extra fakes for item_use_hand */
static int pick_dir = 3, pick_mon = -1, add_str = 7, dice_val = 9, has_all = 1, has_missing = -1;
extern signed char g_item_charges[64]; extern int g_party_facing; extern short g_detect_enemies_count; extern unsigned char g_world_active;
extern char *g_fmt_no_ointment_needed;
int party_attack(int who, int hand, unsigned wpn, int target) { lg("party_attack", 4, who, hand, (int)wpn, target); return 0; }
int spell_pick_direction(int a) { lg("spell_pick_direction", 1, a); return pick_dir; }
void missile_launch(int a, int b, int c, int d, int e) { lg("missile_launch", 5, a, b, c, d, e); }
int party_has_item(int id) { lg("party_has_item", 1, id); return has_all && id != has_missing; }
int spell_apply_cure(int a, int b, int c) { lg("spell_apply_cure", 3, a, b, c); return 0; }
int spell_pick_monster(void) { lg("spell_pick_monster", 0); return pick_mon; }
void party_break_invisibility(int m) { lg("party_break_invisibility", 1, m); }
void spell_ray_fan(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j) { lg("spell_ray_fan", 10, a, b, c, d, e, f, g, h, i, j); }
int dice_roll(int a, int b, int c, int d) { lg("dice_roll", 4, a, b, c, d); return dice_val; }
int member_add_strength(int a, int b) { lg("member_add_strength", 2, a, b); return add_str; }
void ui_show_picture(int a) { lg("ui_show_picture", 1, a); }
void automap_screen(int a) { lg("automap_screen", 1, a); }
void hud_party_say(int a, int b) { lg("hud_party_say", 2, a, b); }
extern void item_use_hand(int member, int hand, int target);

static void show(const char *tag, int m)
{
    int e; char w[200];
    sprintf(w, "%s pend=%d dirty=%d%d%d%d det=%d charges=", tag, g_pending_story_event, g_portrait_dirty[0], g_portrait_dirty[1], g_portrait_dirty[2], g_portrait_dirty[3], g_detect_enemies_count);
    for (e = 0; e < 16; e++) sprintf(w + strlen(w), "%d,", g_item_charges[e]);
    t_line("%s member=%08lx hands=%d,%d,%d cool=%d,%d eff=%08x t19=%d t23=%d t24=%d t25=%d giant=%d hp=%d text=[%s] mon0=%08lx world=%d", w, t_crc(0, (char *)&g_party[m], sizeof g_party[m]), g_party[m].inv[SLOT_HAND0], g_party[m].inv[SLOT_HAND0 + 1],
           g_party[m].inv[SLOT_HAND0 + 2], g_party[m].hand_cooldown[0], g_party[m].hand_cooldown[1], g_party[m].effects, g_party[m].effect_timer[19], g_party[m].effect_timer[23], g_party[m].effect_timer[24], g_party[m].effect_timer[25],
           g_party[m].giant_strength_saved, g_party[m].hp, g_text_buf, t_crc(0, g_monsters, 0x16 * 3), g_world_active);
}
static void prep(int id, int cls)
{
    int k;
    reset(); for (k = 0; k < (int)sizeof tabbuf; k++) tabbuf[k] = (unsigned char)(k * 5 + 3);
    for (k = -1; k < 0x151; k++) { tab[k * 0x41 + 0x2f] = 1; tab[k * 0x41 + 0x31] = (unsigned char)(k % 16); tab[k * 0x41 + 0x35] = (unsigned char)(3 << 2); }
    if (id >= 0) tab[id * 0x41 + 0x2f] = (unsigned char)cls;
    for (k = 0; k < 64; k++) g_item_charges[k] = 3; g_detect_enemies_count = 0; g_party_facing = 100; g_world_active = 1;
    g_party_x = 0x00030000 + 0x40; g_party_y = 0x00040000 + 0x80;
    g_party[1].hp = 5; g_party[1].hp_max = 12; g_party[1].status = 0; g_party[1].effects = 0;
    pick_dir = 3; pick_mon = -1; add_str = 7; dice_val = 9; has_all = 1; has_missing = -1; srand(77);
    g_fmt_no_ointment_needed = "%s DOES NOT NEED"; g_fmt_feels_better = "%s BETTER"; g_fmt_no_healing_needed = "%s FULL";
    mouse_script = 0; mi = 0; ki = 0; g_mouse_buttons = 1;
}
static void run(const char *tag, int id, int hand, int target)
{
    char w[120];
    g_party[1].inv[SLOT_HAND0 + hand] = (short)id; lg_reset();
    item_use_hand(1, hand, target);
    sprintf(w, "%s id=%x hand=%d", tag, id & 0xffff, hand); show(w, 1); lg_dump("   log");
}

int main(void)
{
    static const int scrolls[] = { 0x114, 0x115, 0x128, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf, 0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xd3, 0xba, 0xbb, 0xbc, 0xbd, 0xbe, 0xbf, 0xc0, 0xc1, 0xc2, 0xc3,
        0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0xd2, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf, 0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0x12d, 0xe5 + 0x100 };
    static const int simple[] = { 0x7f, 0x81, 0x82, 0x83, 0x84, 0x7e, 0x80, 0x85, 0x86, 0x61, 0x62, 0x63, 0x64, 0x49, 0x35, 0x30, 0x31, 0x5b, 0x38, 0x126, 0x78, 0x113, 0x8c, 0x8d, 0x8e, 0x8f, 0xe5, 0xe8, 0xe9, 0xea, 0xeb, 0x3d, 0x3e, 0x40,
        0x7c, 0x7b, 0x65, 0x73, 0x20, 0x150 - 1, 0x7d };
    int i, k, h, v;
    t_check("region m33df0.data", t_region("m33df0.data", &dlo, &dhi), 1);
    if (!t_region("m33df0.bss", &blo, &bhi)) blo = bhi = 0;
    t_stub_counting = 1;
    g_spell_msg_casts = "%s CASTS "; g_spell_msg_fails = "FAILS"; g_spell_msg_aborted = "ABORTED";

    /* the hand is cooling down; no item in the hand; the item number has no case */
    prep(0x3d, 1); g_party[1].hand_cooldown[0] = 5; run("cooling down", 0x3d, 0, 0);
    prep(-1, 1); run("no item", -1, 0, 0); prep(-1, 1); run("no item", -1, 1, 0);
    /* throwable: the module's own rule decides; try every item class and some item numbers */
    for (k = 0; k < 16; k++) { prep(0x40 + k, k); run("by class", 0x40 + k, k & 1, 2); }
    prep(0x40, 11); run("thrown class", 0x40, 0, 3);
    for (k = 9; k <= 11; k++) { prep(0x50, k); run("attack class", 0x50, 1, 5 + k); }
    for (i = 0; i < (int)(sizeof scrolls / sizeof scrolls[0]); i++) { prep(scrolls[i] & 0x1ff, ITEM_CLASS_SCROLL); run("scroll", scrolls[i] & 0x1ff, i & 1, 0); }
    for (i = 0; i < (int)(sizeof simple / sizeof simple[0]); i++) for (h = 0; h < 2; h++) { prep(simple[i], 1); mouse_script = 0; run("item", simple[i], h, 0); }
    /* charged items: 0 / 1 / 2 charges; the staff 0x4f; detect enemies 0x4b */
    {
        static const int ch[] = { 0x4c, 0x14a, 0x14b, 0x14c, 0x14d, 0x4e, 0x4d, 0x14e, 0x14f, 0x4f, 0x4b };
        for (i = 0; i < (int)(sizeof ch / sizeof ch[0]); i++) for (v = 0; v < 3; v++) {
            prep(ch[i], 1); g_item_charges[ch[i] % 16] = (signed char)v; pick_mon = ch[i] == 0x4f ? 1 : -1; { unsigned char *m = g_monsters + 0x16; *(unsigned short *)(m + 14) = 3; }
            run("charged", ch[i], v & 1, 0);
            if (ch[i] == 0x4f && v) { prep(ch[i], 1); g_item_charges[ch[i] % 16] = (signed char)v; pick_mon = -1; run("staff, no pick", ch[i], 0, 0); prep(ch[i], 1); g_item_charges[ch[i] % 16] = (signed char)v; pick_mon = 1; *(unsigned short *)(g_monsters + 0x16 + 14) = 8; run("staff, type 8", ch[i], 0, 0);
                for (k = 0; k < 3; k++) { prep(ch[i], 1); g_item_charges[ch[i] % 16] = 2; pick_mon = 2; *(unsigned short *)(g_monsters + 0x2c + 14) = 4; srand(k * 9 + 1); run("staff, other type", ch[i], 1, 0); } }
        }
    }
    /* healing potions, the ointment */
    for (v = 0; v < 2; v++) { prep(0x3f, 1); dice_val = 3 + v * 20; run("healing", 0x3f, 0, 0); prep(0x3c, 1); dice_val = 5 + v * 20; run("extra healing", 0x3c, 1, 0); }
    for (v = 0; v < 4; v++) {
        prep(0x42, 1); g_party[1].hp = (short)(v & 1 ? 12 : 5); g_party[1].hp_max = 12; g_party[1].status = (unsigned short)(v & 2 ? MEMBER_DISEASED : 0); if (v == 3) g_party[1].status |= MEMBER_POISONED;
        run("ointment", 0x42, 0, 0);
    }
    prep(0x42, 1); g_party[1].hp = 12; g_party[1].status = 0; run("ointment, healthy", 0x42, 1, 0);
    /* the ending: all relics, or one missing */
    prep(0x79, 1); run("ending", 0x79, 0, 0);
    { static const int rel[5] = { 0x74, 0x5c, 0x76, 0x8b, 0x77 }; for (k = 0; k < 5; k++) { prep(0x79, 1); has_missing = rel[k]; run("ending, one relic missing", 0x79, 1, 0); } }
    /* the magnifying glass and the letter halves: the other hand */
    {
        static const int other[4] = { -1, 0x7a, 0xe6, 0xe7 };
        for (k = 0; k < 4; k++) for (i = 0; i < 3; i++) {
            static const int ids[3] = { 0xe6, 0xe7, 0x7a };
            prep(ids[i], 1); g_party[1].inv[SLOT_HAND0 + 1] = (short)other[k]; run("glass / half", ids[i], 0, 0);
            prep(ids[i], 1); g_party[1].inv[SLOT_HAND0] = (short)other[k]; run("glass / half, hand 1", ids[i], 1, 0);
        }
    }
    prep(0x7a, 1); g_party[1].inv[SLOT_HAND0 + 1] = 0xe6; run("glass, half 0xe6 in the other hand", 0x7a, 0, 0);
    t_stub_report();
    t_check("stub report above", 1, 1);
    return t_done();
}
