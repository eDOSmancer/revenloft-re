/* Class 3 unit test (call-log fakes, a RAM file), CODE.2 (docs/REFACTOR.md, section 5.5): the save game code of module m13a78 from the
   unmodified object build/CODE.2/cc/M13A78.OBJ.  Callees of other modules are the fakes of tests/unit/t_fk13a78.c (log of the
   calls); the file functions of the platform module are hooks of this driver working on one file in memory (written by
   save_write, read by save_read; a write that fails after n bytes), the keyboard and the mouse are scripted.  The world state
   (other modules) is a data stub set by field.  rand() and the character classification are the C library's.
   save_write  the sequence of writes of SAVE.DAT, every error exit (the write number n returns short), the open failure, slot -1 (TEMP)
   save_read  the same file read back: every field restored (property), the class bits of the casters, the step-movement option, the open failure
   save_list_slots / save_free_slot_images / save_draw_slot_screen  the ten slots: file names SAVE01..SAVE10, EMPTY for a missing one
   save_edit_slot_name  typing, backspace, the first key replacing the old name, the width limit, Esc, Enter
   save_screen_save / save_screen_load  the screens as far as they do not reach the directory functions of the C library: the right button,
                  clicks outside the ten buttons, a slot whose name editing is cancelled (the directory functions, save_copy_dir
                  and the FCB delete of the module are not covered)
   Per case "nothing else changed" is a CRC of the data and bss of the module and of all data stubs, without the objects the function may write. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "records.h"
#include "codes.h"
#include "t.h"
/* branch-review: save_edit_slot_name CODE2 (4.V4)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/svgame1.txt (edit.N: row N of the key script ks[] in t_save1.c)
 *   loop#1  while (key != KEY_ENTER): body edit.0 .. edit.8 edit_wide.0; exit at Enter edit.0 edit.1 edit.3 .. edit.7 edit_wide.0; early exit (Esc: return 0) edit.2 edit.8
 *   if#1    redraw: taken edit.0 (the first pass, every accepted key); not taken edit.7 (the rejected keys of a full name) edit.4 (0x7f, 1)
 *   if#2    key == KEY_ESCAPE: taken edit.2 edit.8 (returns 0, text unchanged); not taken edit.0
 *   if#3    key != KEY_ENTER: taken edit.0 ('a', 'b', 'c'); not taken edit.0 (the final Enter) edit.6
 *   if#4    key == KEY_BACKSPACE: taken edit.1 edit.3 edit.8; not taken edit.0
 *   if#5    strlen(g_save_name_edit) > 0: taken edit.3 (ELD -> EL -> E) edit.1 (x deleted); not taken edit.1 (the second and third Backspace on an empty name)
 *   if#6    strlen < SAVE_NAME_MAX_CHARS && text_width < 0xd2: both true edit.0; the length operand false edit.7 (64 characters: no key accepted);
 *           the width operand false edit_wide.0 (70 pixels a character: the fourth key 'd' at 210 pixels refused)
 *   if#7    first_key: taken edit.0 edit.5 (OLD NAME cleared by the first key); not taken edit.0 ('b', 'c') edit.8 ('k' after Backspace: ABC -> AB, then ABk)
 *   if#8    isalnum(key) || isspace(key) || ispunct(key): isalnum edit.0 ('a') edit.4 ('M', '9'); isspace edit.4 (' '); ispunct edit.4 ('!'); none edit.4 (0x7f, 1)
 *   mutate-branches: 16 of 16 killed (CONFIG=reference)
 *   cases added: edit_wide.0 (4.V4)
 *   4.V4: the drawing calls gfx_blit -> gfx_image_blit (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 */
/* branch-review: save_write CODE2 (4.V1)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/svgame1.txt
 *   if#1    file == -1: taken write.noopen (returns 1 after the open, nothing written); not taken write.0 write.1 write.2
 *   if#2    slot == -1 (TEMP, else the slot's name): taken write.2; not taken write.0 (slot 0) write.1 (slot 4)
 *   if#3    save_fmt_write(.., SAVE_NAME, SAVE_TICKS) == 0: taken write.0 write.fail (failing write 11 .. 149); not taken write.fail (failing write 1 .. 10, the blocks before the tick count: 1:1/9 9:1/25)
 *   if#4    save_fmt_write(.., SAVE_TICKS, SAVE_END) == 0: taken write.0 write.1 write.2 write.fail (149: none fails, 0); not taken write.fail (failing write 11 .. 148: 17:1/42 ...)
 *   mutate-branches: 35 of 37 killed (CONFIG=reference); survivors: +0x3e je, +0x4e jne (the inline strcat of "\\" after the work directory, a byte-copy loop unrolled by two: +0x4e on the terminator jumps back and copies the literal's zero padding behind it, the same terminator; +0x3e leaves the terminator uncopied and the next strcat finds the zero that follows in g_save_path, as on every input of the test - equivalent there; code of the library expansion, not a branch of the text)
 */
/* branch-review: save_list_slots CODE2 (4.V1)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/svgame1.txt
 *   loop#1  do .. while (slot < 10): exit at the bound slots.0 slots.1 slots.2 (ten slots each); no early exit
 *   if#1    file == -1 (EMPTY): taken slots.1 (every slot) slots.2 (odd slots); not taken slots.0 slots.2 (even slots: the name read, the file closed)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: save_draw_slot_screen CODE2 (4.G3)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/svgame1.txt (slotscreen.<k>: the number of calls and the CRC
 *   of the call log - every tile with its rand() variant, then the slot list - and the page)
 *   loop#1  y < 400 (the fill, rows): exit at the bound slotscreen.0 (25 rows); no early exit
 *   loop#2  x < 0x140 (the fill, columns): exit at the bound slotscreen.0 (40 columns); no early exit
 *   loop#3  x < 0x138 (the top and bottom edge): exit at the bound slotscreen.0; no early exit
 *   loop#4  y < 0x180 (the left and right edge): exit at the bound slotscreen.0; no early exit
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* covers: save_write save_read save_list_slots save_free_slot_images save_draw_slot_screen save_edit_slot_name save_screen_save save_screen_load */
extern struct party_member g_party[4]; extern struct container_type g_container_types[62];
extern int save_write(int slot), save_read(void), save_edit_slot_name(char *text, int row), save_screen_save(void), save_screen_load(void);
extern void save_list_slots(int a), save_free_slot_images(void), save_draw_slot_screen(int m);
extern int g_draw_page, g_palette_set, g_level, g_party_x, g_party_y, g_party_facing, g_time_of_day, g_game_clock, g_missile_count, g_ambient_level, g_light_boost, g_spellpanel_member[2], g_pending_story_event,
           g_member_sheet_mode[4], g_view_spin; extern int g_res_base_hud;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, g_held_item; extern unsigned char g_held_item_flag, g_item_charges[14], g_open_container[16], g_portrait_dirty[4], g_spellpanel_open, g_spellpanel_open_1,
           g_opt_step_movement, g_quest_flags[0x20], g_missiles[150 * 0x16], g_npc_member_templates[5840], g_dir_work[5], g_see_illusions_count[8];
extern unsigned char g_mouse_col[2], g_mouse[2], g_mouse_buttons[2];
extern char g_save_slot_names[551], g_save_dir_template[16], g_save_path[160], g_save_name_edit[80]; extern P32T(void) g_ui_saved_strips[10];
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int), (*fk_fn_pf_key_get)(int, int, int, int, int, int), (*fk_fn_pf_file_open_read)(int, int, int, int, int, int),
           (*fk_fn_pf_file_open_rw)(int, int, int, int, int, int), (*fk_fn_pf_file_create)(int, int, int, int, int, int), (*fk_fn_pf_file_write)(int, int, int, int, int, int),
           (*fk_fn_pf_file_read)(int, int, int, int, int, int), (*fk_fn_pf_file_seek)(int, int, int, int, int, int), (*fk_fn_pf_ticks)(int, int, int, int, int, int),
           (*fk_fn_mem_alloc)(int, int, int, int, int, int), (*fk_fn_gfx_grab_sprite)(int, int, int, int, int, int), (*fk_fn_text_width)(int, int, int, int, int, int),
           (*fk_fn_pf_file_close)(int, int, int, int, int, int);
extern void fk_L(const char *fmt, ...);

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{ return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n); }

/* the RAM file */
static unsigned char file[0x8000]; static long fsize, rpos; static int fail_at, nwrites, open_ok, miss_mask, nopen;
static int h_open_rw(int s, int b, int c, int d, int e, int f) { fk_L("[%s]", (char *)s); return open_ok ? 5 : -1; }
static int h_create(int s, int b, int c, int d, int e, int f) { fk_L("[%s]", (char *)s); fsize = 0; return 6; }
static int h_open_read(int s, int b, int c, int d, int e, int f)
{
    const char *n = (const char *)s; int slot;
    fk_L("[%s]", n); nopen++;
    if (n[0] == 'S' && n[1] == 'A' && n[4] != 0 && n[4] != '\\' && n[4] >= '0') { slot = (n[4] - '0') * 10 + n[5] - '0'; return (miss_mask >> (slot - 1)) & 1 ? -1 : 20 + slot; }
    rpos = 0; return open_ok ? 5 : -1;
}
static int h_write(int p, int n, int fd, int d, int e, int f)
{
    nwrites++; if (nwrites == fail_at) { fk_L("[fail %d]", n); return n - 1; }
    if (p && n > 0 && fsize + n <= (long)sizeof file) { memcpy(file + fsize, (void *)p, (unsigned)n); }
    fsize += n > 0 ? n : 0; fk_L("[%d:%08lx]", n, p && n > 0 ? t_crc(0, (void *)p, (unsigned)n) : 0); return n;
}
static int h_read(int p, int n, int fd, int d, int e, int f)
{
    long left = fsize - rpos; int r;
    if (fd > 10) { sprintf((char *)p, "SLOT%d", fd - 20); return n; }       /* a slot name file */
    r = n < left ? n : (int)left; if (r < 0) r = 0; if (p && r > 0) memcpy((void *)p, file + rpos, (unsigned)r); rpos += r; fk_L("[%d:%d]", n, r); return r;
}
static int h_seek(int off, int whence, int fd, int d, int e, int f) { rpos = off; return off; }
static int h_ticks(int a, int b, int c, int d, int e, int f) { return 31337; }
static char pool[8][0x248 + 16]; static int npool;
static int h_alloc(int n, int b, int c, int d, int e, int f) { return (int)pool[npool++ & 7]; }
static int gcount; static int h_grab(int x, int y, int w, int h, int k, int f) { return 0x1000 + ++gcount; }
static int h_width(int s, int font, int c, int d, int e, int f) { return 6 * (int)strlen((char *)s); }
static int h_width_wide(int s, int font, int c, int d, int e, int f) { return 70 * (int)strlen((char *)s); }   /* lane 4.V4: the width bound of a name */
static int keys[64], nkeys, kpos;
static int h_key(int a, int b, int c, int d, int e, int f) { return kpos < nkeys ? keys[kpos++] : 0xd; }
typedef struct { int r, row, col, btn; } ms_t;
static ms_t script[16]; static int nscript, pos;
static int h_poll(int a, int b, int c, int d, int e, int f) { ms_t *m; if (pos >= nscript) return 0; m = &script[pos++]; *(short *)g_mouse = (short)m->row; *(short *)g_mouse_col = (short)m->col; *(short *)g_mouse_buttons = (short)m->btn; return m->r; }
static void ms(int r, int row, int col, int btn) { script[nscript].r = r; script[nscript].row = row; script[nscript].col = col; script[nscript++].btn = btn; }
static void rep(const char *tag)
{
    if (fk_len < 600) t_line("%s calls=%d log:%s", tag, fk_calls, fk_lg);
    else t_line("%s calls=%d crc=%08lx head:%.240s", tag, fk_calls, fk_crc, fk_lg);
}
static short slots_a[300], slots_b[300];
static void world(int v)
{
    int k, i; memset(g_party, 0, sizeof g_party);
    for (k = 0; k < 4; k++) { g_party[k].cls[0] = (signed char)(1 + (k + v) % 4); g_party[k].cls[1] = (signed char)(k == 1 ? 4 : -1); g_party[k].cls[2] = -1; g_party[k].hp = (short)(10 + k); g_party[k].name[0] = (char)('A' + k); }
    g_party[3].status = (unsigned short)(v ? MEMBER_GONE : 0);
    for (i = 0; i < 0x20; i++) g_quest_flags[i] = (unsigned char)(i * 7 + v);
    g_level = 5 + v; g_party_x = 0x30000 + v; g_party_y = 0x40000 + v; g_party_facing = 90 * v; g_detect_undead_count = 3; g_detect_enemies_count = 4; g_detect_magic_count = 5; memset(g_see_illusions_count, 6, 4);
    g_time_of_day = 0x1234 + v; g_game_clock = 777 + v; g_held_item = (short)(12 + v); g_held_item_flag = (unsigned char)(1 + v); g_missile_count = 2 + v; for (i = 0; i < 150 * 0x16; i++) g_missiles[i] = (unsigned char)(i * 3);
    g_spellpanel_member[0] = 1; g_spellpanel_member[1] = 2; g_ambient_level = 9; g_light_boost = 4; for (i = 0; i < 14; i++) g_item_charges[i] = (unsigned char)i;
    for (i = 0; i < 5840; i++) g_npc_member_templates[i] = (unsigned char)(i * 5 + v); for (i = 0; i < 16; i++) g_open_container[i] = (unsigned char)(i + 1);
    for (i = 0; i < 62; i++) { g_container_types[i].capacity = (unsigned char)(i % 4); P32_SET(g_container_types[i].slots, (i & 1) ? slots_a + i * 4 : slots_b + i * 4); g_container_types[i].id_mask = (unsigned char)(i * 3); }
    for (i = 0; i < 300; i++) { slots_a[i] = (short)(i * 11); slots_b[i] = (short)(i * 13 + 1); }
    strcpy((char *)g_dir_work, "WORK"); for (k = 0; k < 11; k++) sprintf(g_save_slot_names + k * 0x32, "NAME%d", k);
    g_opt_step_movement = 0;
}

int main(void)
{
    int bad = 0, i, k, r, total; unsigned long before, after; t_span ex[40]; char s[100]; int nex;
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)   /* lane 4.A1d: the charge table and the constitution table behind it (span=) are a member of g_combat_tables in the product, with its
       content; a zero data stub in the reference's and the phase 3 build's run of this test - the same start here */
    { extern unsigned char g_item_charges[]; memset(g_item_charges, 0, 53); }
#endif
    t_check("region m13a78.data known", t_region("m13a78.data", &dlo, &dhi), 1);
    t_check("region m13a78.bss known", t_region("m13a78.bss", &blo, &bhi), 1);
    t_stub_counting = 1; g_res_base_hud = 1000; g_palette_set = 3; open_ok = 1;
    fk_fn_mouse_poll_buttons = h_poll; fk_fn_pf_key_get = h_key; fk_fn_pf_file_open_read = h_open_read; fk_fn_pf_file_open_rw = h_open_rw; fk_fn_pf_file_create = h_create; fk_fn_pf_file_write = h_write;
    fk_fn_pf_file_read = h_read; fk_fn_pf_file_seek = h_seek; fk_fn_pf_ticks = h_ticks; fk_fn_mem_alloc = h_alloc; fk_fn_gfx_grab_sprite = h_grab; fk_fn_text_width = h_width;
    nex = 0;
#define EX(obj, len) do { ex[nex].p = (const void *)(obj); ex[nex++].n = (unsigned)(len); } while (0)
    EX(&g_draw_page, 4); EX(g_mouse, 2); EX(g_mouse_col, 2); EX(g_mouse_buttons, 2); EX(g_ui_saved_strips, sizeof g_ui_saved_strips); EX(g_save_slot_names, 551); EX(g_save_dir_template, 16); EX(g_save_path, 160); EX(g_save_name_edit, 80);
    EX(g_party, sizeof g_party); EX(g_quest_flags, 0x20); EX(&g_level, 4); EX(&g_party_x, 4); EX(&g_party_y, 4); EX(&g_party_facing, 4); EX(&g_detect_undead_count, 2); EX(&g_detect_enemies_count, 2); EX(g_see_illusions_count, 8);
    EX(&g_detect_magic_count, 2); EX(&g_time_of_day, 4); EX(&g_game_clock, 4); EX(&g_held_item, 2); EX(&g_held_item_flag, 1); EX(&g_missile_count, 4); EX(g_missiles, 150 * 0x16); EX(g_spellpanel_member, 8);
    EX(&g_ambient_level, 4); EX(&g_light_boost, 4); EX(g_item_charges, 14); EX(g_npc_member_templates, 5840); EX(g_open_container, 16); EX(g_container_types, sizeof g_container_types); EX(g_portrait_dirty, 4);
    EX(&g_spellpanel_open, 1); EX(&g_spellpanel_open_1, 1); EX(g_member_sheet_mode, 16); EX(&g_pending_story_event, 4); EX(&g_view_spin, 4); EX(g_dir_work, 5);

    /* ---- save_write: the whole file, slot names, TEMP */
    for (k = 0; k < 3; k++) {
        world(k & 1); fsize = 0; nwrites = 0; fail_at = 0; open_ok = 1; fk_reset(); before = snap(ex, nex); r = save_write(k == 2 ? -1 : k * 4); after = snap(ex, nex);
        if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "write.%d", k); rep(s); t_line("  returned %d writes=%d size=%ld file crc=%08lx", r, nwrites, fsize, t_crc(0, file, (unsigned)fsize)); total = nwrites;
    }
    open_ok = 0; world(0); fk_reset(); r = save_write(1); t_line("write.noopen returned %d calls=%d", r, fk_calls); open_ok = 1;
    { char w[400]; unsigned long c = 0; w[0] = 0;
      for (k = 1; k <= total + 1; k++) { world(0); nwrites = 0; fail_at = k; fk_reset(); r = save_write(3); c = t_crc_long(c, r * 1000 + fk_calls); if (k % 8 == 1 || k > total - 3) sprintf(w + strlen(w), " %d:%d/%d", k, r, fk_calls); }
      t_line("write.fail crc=%08lx (failing write: result/calls)%s", c, w); }
    fail_at = 0;
    /* ---- save_read: back what save_write wrote */
    for (k = 0; k < 4; k++) {
        static unsigned char keep_g[sizeof g_party]; unsigned long cw;
        world(k & 1); fsize = 0; nwrites = 0; save_write(2); cw = t_crc(0, g_party, sizeof g_party); memcpy(keep_g, g_party, sizeof g_party);
        for (i = 0; i < 0x20; i++) g_quest_flags[i] = 0; g_level = 0; g_party_x = g_party_y = g_party_facing = 0; g_detect_undead_count = g_detect_enemies_count = g_detect_magic_count = 0; g_time_of_day = g_game_clock = 0;
        g_held_item = 0; g_held_item_flag = 0; g_missile_count = 0; memset(g_party, 0, sizeof g_party); memset(g_item_charges, 0, 14); memset(g_open_container, 0, 16); memset(g_npc_member_templates, 0, 5840); g_spellpanel_member[0] = 0;
        g_ambient_level = g_light_boost = 0; for (i = 0; i < 62; i++) { memset(slots_a, 0, sizeof slots_a); memset(slots_b, 0, sizeof slots_b); }
        g_opt_step_movement = (unsigned char)(k >= 2); open_ok = k != 3; rpos = 0; npool = 0; g_spellpanel_open = 5; g_spellpanel_open_1 = 6;
        fk_reset(); before = snap(ex, nex); r = save_read(); after = snap(ex, nex); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "read.%d", k); rep(s);
        t_line("  returned %d level=%d pos=%x,%x facing=%d held=%d/%d clock=%d tod=%x missiles=%d counts=%d,%d,%d flags crc=%08lx", r, g_level, g_party_x, g_party_y, g_party_facing, g_held_item, g_held_item_flag, g_game_clock, g_time_of_day,
               g_missile_count, g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, t_crc(0, g_quest_flags, 0x20));
        t_line("  party crc=%08lx (written %08lx) charges crc=%08lx templates crc=%08lx open crc=%08lx slots crc=%08lx,%08lx panels=%d,%d dirty=%d%d%d%d casters=%d%d%d%d", t_crc(0, g_party, sizeof g_party), cw, t_crc(0, g_item_charges, 14),
               t_crc(0, g_npc_member_templates, 5840), t_crc(0, g_open_container, 16), t_crc(0, slots_a, sizeof slots_a), t_crc(0, slots_b, sizeof slots_b), g_spellpanel_open, g_spellpanel_open_1, g_portrait_dirty[0], g_portrait_dirty[1], g_portrait_dirty[2], g_portrait_dirty[3],
               g_party[0].caster, g_party[1].caster, g_party[2].caster, g_party[3].caster);
        if (k == 0) { /* the written fields come back: property (the party record differs by the caster bits the read sets) */ for (i = 0; i < 14; i++) t_prop("read: item charges restored", g_item_charges[i] == i); for (i = 0; i < 16; i++) t_prop("read: open container restored", g_open_container[i] == i + 1); t_prop("read: party names restored", g_party[2].name[0] == 'C' && memcmp(&g_party[1].hp, keep_g + 0x248 + 0x1c, 2) == 0); }
    }
    open_ok = 1; g_opt_step_movement = 0;
    /* ---- the slot list */
    for (k = 0; k < 3; k++) {
        miss_mask = k == 0 ? 0 : k == 1 ? 0x3ff : 0x155; gcount = 0; nopen = 0; strcpy(g_save_dir_template, "SAVE??\\SAVE.DAT"); for (i = 0; i < 11; i++) memset(g_save_slot_names + i * 0x32, 'z', 8);
        fk_reset(); before = snap(ex, nex); save_list_slots(1000 + k); after = snap(ex, nex); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "slots.%d", k); rep(s); { char w[200]; w[0] = 0; for (i = 1; i <= 10; i++) sprintf(w + strlen(w), " %s", g_save_slot_names + i * 0x32); t_line("  names:%s tail=%s", w, g_save_dir_template + 4); }
        fk_reset(); before = snap(ex, nex); save_free_slot_images(); after = snap(ex, nex); rep("  free"); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        miss_mask = 0x2a; srand(5 + k); fk_reset(); gcount = 0; before = snap(ex, nex); save_draw_slot_screen(2000 + k); after = snap(ex, nex); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "slotscreen.%d", k); rep(s); t_line("  page=%d", g_draw_page);
    }
    /* ---- save_edit_slot_name: scripted keys */
    for (k = 0; k < 9; k++) {
        static const int ks[9][12] = { { 'a', 'b', 'c', 0xd }, { 'x', 8, 8, 8, 'q', 'r', 0xd }, { 0x1b }, { 8, 8, 0xd }, { ' ', 'M', '!', 0x7f, 1, '9', 0xd }, { 'a', 'b', 0xd }, { 0xd }, { 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a', 0xd }, { 8, 'k', 0x1b } };
        char text[0x60]; strcpy(text, k == 5 ? "OLD NAME" : k == 8 ? "ABC" : k == 6 ? "KEEP" : "ELD"); if (k == 7) memset(text, 'W', 0x40), text[0x40] = 0;
        for (i = 0; i < 12; i++) keys[i] = ks[k][i]; nkeys = k == 7 ? 12 : 12; kpos = 0; if (k < 7) { nkeys = 0; while (nkeys < 12 && (nkeys == 0 || keys[nkeys - 1] != 0xd && keys[nkeys - 1] != 0x1b)) nkeys++; }
        g_draw_page = k & 1; fk_reset(); before = snap(ex, nex); r = save_edit_slot_name(text, k % 10); after = snap(ex, nex); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "edit.%d", k); rep(s); t_line("  returned %d text=[%s] keys used %d edit buffer=[%s]", r, text, kpos, g_save_name_edit);
    }
    /* ---- the two screens: the paths that stay clear of the directory functions */
    for (k = 0; k < 6; k++) {
        nscript = 0; pos = 0; npool = 0; miss_mask = 0; srand(k); g_draw_page = 0; nkeys = 1; keys[0] = 0x1b; kpos = 0;
        if (k == 0) { ms(0, 0, 0, 0); ms(1, 10, 10, 2); }                                        /* right button */
        if (k == 1) { ms(0, 0, 0, 0); ms(1, 0x14, 0x20, 0); ms(0, 0, 0, 0); ms(1, 0x15, 0x13, 0); ms(0, 0, 0, 0); ms(1, 0x17b, 0x20, 0); ms(0, 0, 0, 0); ms(1, 0x15 + 0x1a, 0x20, 0); ms(0, 0, 0, 0); ms(1, 0, 0, 2); }  /* outside, the gap between buttons, then the right button */
        if (k == 2) { ms(0, 0, 0, 0); ms(1, 0x15 + 0x25 * 3 + 2, 0x30, 0); }                       /* slot 4 chosen, the name editing cancelled with Esc (save screen only) */
        if (k == 3) { ms(0, 0, 0, 0); ms(1, 0x15 + 0x25 * 9 + 0x18, 0x5b, 0); }
        if (k == 4) { ms(0, 0, 0, 0); ms(1, 0x15 + 0x1a, 0x20, 0); ms(0, 0, 0, 0); ms(1, 0, 0, 2); }
        if (k == 5) { ms(0, 0, 0, 0); ms(1, 0x15, 0x5c, 0); ms(0, 0, 0, 0); ms(1, 0, 0, 2); }
        for (i = 0; i < 2; i++) {
            if (i == 1 && (k == 2 || k == 3)) continue;                                           /* a valid click on the load screen goes to the directory functions */
            nscript = i == 0 || 1 ? nscript : 0; pos = 0; gcount = 0; fk_reset(); before = snap(ex, nex); r = i ? save_screen_load() : save_screen_save(); after = snap(ex, nex);
            if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
            sprintf(s, "screen.%s.%d", i ? "load" : "save", k); rep(s); t_line("  returned %d used %d of %d page=%d", r, pos, nscript, g_draw_page);
        }
    }
    /* ---- cases added by lane 4.V4: save_edit_slot_name stopped by the width of the name (text_width >= 0xd2) before its length */
    for (k = 0; k < 1; k++) {
        static const int kw[] = { 'a', 'b', 'c', 'd', 0xd };
        char text[0x60]; strcpy(text, "E");
        for (i = 0; i < 5; i++) keys[i] = kw[i]; nkeys = 5; kpos = 0; fk_fn_text_width = h_width_wide;
        g_draw_page = 0; fk_reset(); before = snap(ex, nex); r = save_edit_slot_name(text, 3); after = snap(ex, nex); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        fk_fn_text_width = h_width;
        sprintf(s, "edit_wide.%d", k); rep(s); t_line("  returned %d text=[%s] keys used %d edit buffer=[%s]", r, text, kpos, g_save_name_edit);
    }
    t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
