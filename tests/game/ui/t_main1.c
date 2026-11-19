/* Class 3 / 4 unit test (driver-side fakes with a log), CODE.2 (docs/REFACTOR.md, section 5.5): the start-up, the entry point and the main loop of
   m2c0c0 (src/app/code2/main.c; unmodified objects, same link as t_hud2).  Everything outside the module is a driver-side fake that logs its
   arguments; the functions of the module that these call (the clock, the hud, the drawing and sound calls of t_hud2, the story events, the
   movement clamp, the timed scripts) are the real ones.  The loops are left by a jump back: the key-space latch kbd_take_space, which the loop calls once
   at the end of every iteration, counts the iterations and jumps back after the scripted number.
   game_init           the option block (g_cfg[0x72]: disk check skipped / run), CHARS present (the party is loaded, the cursor shown, the level entered) or absent
                       (the intro and the title); the order of the start-up calls
   game_main_loop      every key of the switch (0x53 quick save, 0x149 / 0x147 / 0x148 / 0x150 each plain and with the other keys held (0x47 0x49 0x48 0x50),
                       0x14d 0x151 / 0x14b 0x14f strafe, 0x14c clear, 0x52 with and without shift, 0x54 time of day, an unknown key); the pause request; the three
                       velocity cases (intent 4 and 5 diagonals, the deceleration of the axes, the clamps by move_clamp_axis); the mouse-look values (forward / turn /
                       strafe from mouse_poll_move_input) against the velocity values; story event pending; menu request; the spin of the view (step movement option on /
                       off); the mouse toggle request and the space latch.  Per iteration the line shows the movement values handed to the party update and
                       the velocities after it.
   Not here: the game's own `main` (the entry point): it has the name of this driver's main, so its code cannot be called by name from a unit test (the linker keeps
   the driver's); it is run by every integration test (world1 ... cine1, the relinked program starts at it), see `make coverage-run`.
   Not reached: the return of game_main_loop (the loop is endless). */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <dos.h>
#include "world.h"
#include "t.h"
/* covers: game_init game_main_loop */
extern void game_init(int arg), game_main_loop(void);
extern int g_draw_page, g_palette_set, g_res_base_hud, g_text_fd, g_clock_running, g_game_clock, g_view_param_a, g_view_scale, g_view_cos, g_view_sin, g_ray_origin_x, g_ray_origin_y, g_ray_column_base, g_ray_step_a, g_ray_step_c,
           g_ray_x, g_ray_y, g_ray_step_b, g_ray_aux_offset, g_ray_aux_y, g_ray_aux_x, g_party_facing, g_view_spin, g_move_forward, g_move_turn, g_move_strafe, g_msg_expire_tick, g_quest_flags[8];
extern unsigned g_time_of_day, g_pending_story_event;
extern short g_move_intent_a, g_move_intent_b, g_menu_request, g_move_limit, g_move_limit_1, g_move_limit_2, g_move_limit_3, g_move_limit_4, g_move_limit_5, g_pause_requested, g_move_vel[6], g_move_accel[6], g_move_decel[6];
extern unsigned char g_cursor_page, g_mouse_toggle_request, g_opt_step_movement, g_world_active, g_msg_pending, g_palette[768];
extern char *g_cfg, g_msg_text[2048], *g_fmt_time_of_day, *g_msg_game_paused; extern unsigned char g_text_buf[177];
extern int g_timed_script_mark, g_timed_script_phase;

static char L[6000]; static unsigned long lcrc; static int ln;
static void R(const char *fmt, ...)
{
    char b[140]; va_list a; int n;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a); lcrc = t_crc(lcrc, b, (unsigned)n + 1); ln++;
    if (strlen(L) + (unsigned)n + 2 < sizeof L) { if (L[0]) strcat(L, " "); strcat(L, b); }
}
static void emit(const char *tag, int head)
{
    if ((int)strlen(L) <= head) t_line("%s calls=%d log:%s", tag, ln, L); else t_line("%s calls=%d crc=%08lx head:%.*s", tag, ln, lcrc, head, L);
    L[0] = 0; ln = 0; lcrc = 0;
}
static jmp_buf jb; static int armed, iterations, limit_iter;
static int ticks, clk, files_chars, usable;
int pf_ticks(void) { return ticks; }
int clock_game_ticks(void) { return clk; }
void gfx_set_draw_page(unsigned char c) { R("page(%d)", c); }
void gfx_set_show_page(int c) { R("showpage(%d)", c); }
void gfx_page_show(int p) { R("show(%d)", p); }
void pagestack_push(int p) { R("push(%d)", p); }
void pagestack_pop(void) { R("pop"); }
void pf_video_fill_rect(int a, int b, int c, int d, int e) { R("fill(%d,%d,%d,%d,%d)", a, b, c, d, e); }
void sys_init(char *n, int c) { R("sys_init(%s,%d)", n, c); }
void ui_set_msgbox_style(char *n, int a, int b) { R("msgbox_style(%s,%d,%d)", n, a, b); }
void gfx_set_mode(int m) { R("mode(%x)", m); }
void gfx_set_palette(unsigned char *p) { R("setpal(%d)", p == g_palette); }
void options_load(void) { R("options_load"); }
void snd_music_set_volume(int v) { R("volume(%d)", v); }
int pf_file_exists(const char *n, unsigned short m) { R("exists(%s,%d)", n, m); return files_chars; }
int pf_file_open_read(const char *n) { R("open(%s)", n); return 6; }
void res_load_game_data(void) { R("res_load_game_data"); }
void sintab_load(void) { R("sintab_load"); }
void front_intro_and_title(void) { R("intro_and_title"); }
void party_load_chars(void) { R("party_load_chars"); }
void pal_load(unsigned char *p, int a, int b, char *name, int n) { R("palload(%d,%d,%s,%d)", a, b, name, n); }
void sys_quit_enable(void) { R("quit_enable"); }
void res_load(char *a, int b) { R("res_load(%d,%d)", (int)a, b); }
void res_lock(char *a, int b) { R("res_lock(%d,%d)", (int)a, b); }
void mouse_init_cursor(void) { R("mouse_init_cursor"); }
void cursor_show(void) { R("cursor_show"); }
void level_enter(int l) { R("level_enter(%d)", l); }
void pf_dos_print(char *s) { R("print"); }
unsigned _dos_getdiskfree(unsigned drive, struct diskfree_t *d) { R("getdiskfree"); d->total_clusters = 1000; d->avail_clusters = 5000; d->sectors_per_cluster = 8; d->bytes_per_sector = 1024; return 0; }
void gfx_page_show_with_item(int p, int i, int f) { R("show_item(%d)", p); }
void ui_click_flush(void) { R("clickflush"); }
void sys_poll_quit(void) { }
void kbd_restore_last_key(void) { }
void save_quick_save(void) { R("quick_save"); }
void save_quick_load(void) { R("quick_load"); }
static int downs, shift, mv_f, mv_t, mv_s;
int pf_key_is_down(int k) { return (downs >> (k - 0x47)) & 1; }
int pf_shift_state(int m) { R("shift(%d)", m); return shift & m; }
static int keyseq[64], nkey, kpos;
int pf_key_peek(void) { int v = kpos < nkey ? keyseq[kpos++] : 0; if (v == 0xffff) { g_pause_requested = 1; return 0; } return v; }
int pf_key_get(void) { return 0; }
void mouse_poll_move_input(void) { g_move_forward = mv_f; g_move_turn = mv_t; g_move_strafe = mv_s; }
void sys_frame_mark(void) { }
void party_expire_effects(void) { R("expire_effects"); }
void party_motion_update(void) { R("motion(%d,%d,%d intent=%d,%d vel=%d,%d,%d,%d,%d,%d)", g_move_forward, g_move_turn, g_move_strafe, g_move_intent_a, g_move_intent_b, g_move_vel[0], g_move_vel[1], g_move_vel[2], g_move_vel[3], g_move_vel[4], g_move_vel[5]); }
void door_anim_step(void) { R("door_anim"); }
void snd_sfx_flush_queue(void) { R("sfx_flush"); }
void sys_wait_ticks(unsigned t, int f) { R("wait(%u,%d)", t, f); }
void game_menu(void) { R("game_menu"); g_menu_request = 0; }
void ui_click_dispatch(void) { R("click_dispatch"); }
void mouse_toggle_capture(void) { R("toggle_capture"); }
int kbd_take_space(void) { iterations++; R("space"); if (iterations >= limit_iter && armed) { armed = 0; longjmp(jb, 1); } return iterations == 7; }
void view_render_frame(void) { R("render"); }
void snd_update_ambient(void) { R("ambient"); }
void hud_draw_party_panels(int f) { R("panels(%d)", f); }
void hud_expire_spell_panels(void) { }
void party_expire_hand_timers(void) { }
void story_event_dispatch(void) { R("story_event(%u)", g_pending_story_event); g_pending_story_event = 0; }
void clock_advance_time(void) { R("advance_time"); }
void script_run_timed_triggers(void) { }
void hud_msg_draw(void) { R("msg_draw"); }
void hud_msg_expire(void) { R("msg_expire"); }
void exit(int c) { void _exit(int); _exit(c); }
int rand_dummy;

static void clear_state(void)
{
    int i; for (i = 0; i < 6; i++) { g_move_vel[i] = 0; }
    g_move_intent_a = -1; g_move_intent_b = 0; g_pause_requested = 0; g_menu_request = 0; g_mouse_toggle_request = 0; g_pending_story_event = 0; g_view_spin = 0; g_opt_step_movement = 0; downs = 0; shift = 0; mv_f = mv_t = mv_s = 0;
    g_party_facing = 100; g_time_of_day = 0x120000; g_msg_pending = 0; g_msg_expire_tick = 0; ticks = 500; kpos = 0; nkey = 0; iterations = 0;
}

int main(void)
{
    int i, k; static char cfg[256]; static char dummy[1];
    t_stub_counting = 1; g_res_base_hud = 1000; g_cfg = cfg; g_msg_game_paused = "PAUSED"; g_fmt_time_of_day = "TIME %d-%d";
    /* ---- game_init */
    for (k = 0; k < 4; k++) {
        files_chars = k & 1; cfg[0x72] = (char)(k >> 1); g_draw_page = 0; g_palette_set = 2; g_cursor_page = 99; g_clock_running = 0; g_time_of_day = 0; g_text_fd = 0; L[0] = 0; ln = 0; lcrc = 0;
        game_init(0x20 + k);
        { char t[100]; sprintf(t, "init chars=%d diskcheck=%s", files_chars, cfg[0x72] ? "skipped" : "run"); emit(t, 700); }
        t_line("  after: time=%08x clock_running=%d cursor_page=%d text_fd=%d", g_time_of_day, g_clock_running, g_cursor_page, g_text_fd);
    }
    /* ---- the loop, key by key */
    {
        static const struct { int key, downs, shift, spin, step, pause, menu, story, toggle; } sc[] = {
            { 0x148, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0x148, 1 << 0, 0, 0, 0, 0, 0, 0, 0 }, { 0x148, 1 << 2, 0, 0, 0, 0, 0, 0, 0 }, { 0x150, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0x150, 1 << 0, 0, 0, 0, 0, 0, 0, 0 },
            { 0x150, 1 << 2, 0, 0, 0, 0, 0, 0, 0 }, { 0x149, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0x149, 1 << 1, 0, 0, 0, 0, 0, 0, 0 }, { 0x149, 1 << 3, 0, 0, 0, 0, 0, 0, 0 }, { 0x147, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 0x147, 1 << 1, 0, 0, 0, 0, 0, 0, 0 }, { 0x147, 1 << 3, 0, 0, 0, 0, 0, 0, 0 }, { 0x14d, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0x151, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0x14b, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 0x14f, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0x14c, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0x52, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0x52, 0, 3, 0, 0, 0, 0, 0, 0 }, { 0x54, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0x53, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 0x01, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 1, 0, 0, 0, 0, 0 }, { 0, 0, 0, 1, 1, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 1, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 1, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 1, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 1 },
        };
        for (i = 0; i < (int)(sizeof sc / sizeof sc[0]); i++) {
            int rep, cnt = i == 5 || i == 6 ? 12 : 3;
            clear_state(); limit_iter = cnt; for (k = 0; k < 6; k++) { g_move_accel[k] = (short)(10 + k); g_move_decel[k] = (short)(3 + k); }
            keyseq[0] = sc[i].pause ? 0xffff : sc[i].key; keyseq[1] = 0; keyseq[2] = 0x50; nkey = sc[i].pause ? 3 : 1; downs = sc[i].downs; shift = sc[i].shift; g_view_spin = sc[i].spin; g_opt_step_movement = (unsigned char)sc[i].step; g_menu_request = (short)sc[i].menu;
            g_pending_story_event = sc[i].story ? 77 : 0; g_mouse_toggle_request = (unsigned char)sc[i].toggle; g_party_facing = 100; g_time_of_day = 0x120000; g_move_vel[3] = 2; g_move_vel[0] = i & 1 ? -5 : 4;
            for (rep = 0; rep < 1; rep++) { armed = 1; L[0] = 0; ln = 0; lcrc = 0; if (!setjmp(jb)) game_main_loop(); armed = 0; }
            { char t[160]; sprintf(t, "loop %d key=%x downs=%x shift=%d spin=%d step=%d pause=%d menu=%d story=%d toggle=%d text=[%.30s] msgpending=%d facing=%d", i, sc[i].key, sc[i].downs, sc[i].shift, sc[i].spin, sc[i].step, sc[i].pause, sc[i].menu, sc[i].story, sc[i].toggle, g_text_buf, g_msg_pending, g_party_facing); emit(t, 520); }
        }
        /* mouse-look values against the velocities */
        for (i = 0; i < 3; i++) {
            clear_state(); limit_iter = 4; mv_f = i == 0 ? 40 : 0; mv_t = i == 1 ? -24 : 0; mv_s = i == 2 ? 16 : 0; g_move_vel[1] = 8; g_move_vel[2] = 3; g_move_vel[3] = 5; g_move_vel[0] = 1;
            armed = 1; L[0] = 0; ln = 0; lcrc = 0; if (!setjmp(jb)) game_main_loop(); armed = 0;
            { char t[60]; sprintf(t, "loop mouse look forward=%d turn=%d strafe=%d", mv_f, mv_t, mv_s); emit(t, 450); }
        }
    }
    (void)dummy; t_stub_report(); t_check("stub report above", 1, 1);
    return t_done();
}
