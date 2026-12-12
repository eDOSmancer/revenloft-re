/* Unit test (docs/REFACTOR.md, section 5.8): "no sound device keeps the sound code quiet".  The two sound
   modules of CODE.2 (digital effects m37d20, music m38210) as unmodified objects, in the state they are in when the
   system start-up has NOT called their init functions snd_sfx_init / snd_music_init (it skips both when the device
   word of the configuration block is 0x71, "none": m3e340.c sys_init).  Every other function of the two modules
   is called once with zero arguments; every symbol outside the two modules is a generated stub that counts.
   TWIN TEST: on CODE.1 it runs against m1c2d0 / m1b060.
   Expected: no call reaches the sound library (the AIL thunks FUN_00045xxx / FUN_00046xxx of a45680.asm). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "p32.h"
typedef int (*fn5)(int, int, int, int, int);
extern int snd_sfx_shutdown(int, int, int, int, int);
extern int snd_sfx_play(int, int, int, int, int);
extern int snd_sfx_stop(int, int, int, int, int);
extern int snd_sfx_read_block(int, int, int, int, int);
extern int snd_sfx_free_block(int, int, int, int, int);
extern int snd_sfx_set_enabled(int, int, int, int, int);
extern int snd_sfx_set_res_type(int, int, int, int, int);
extern int snd_sfx_is_playing(int, int, int, int, int);
extern int snd_sfx_queue(int, int, int, int, int);
extern int snd_sfx_queue_pan_stub(int, int, int, int, int);
extern int snd_sfx_flush_queue(int, int, int, int, int);
extern int snd_music_load_timbres(int, int, int, int, int);
extern int snd_music_shutdown(int, int, int, int, int);
extern int snd_music_find_timbre(int, int, int, int, int);
extern int snd_music_read_block(int, int, int, int, int);
extern int snd_music_free_block(int, int, int, int, int);
extern int snd_music_volume_scaled(int, int, int, int, int);
extern int snd_music_load_song(int, int, int, int, int);
extern int snd_music_release_song(int, int, int, int, int);
extern int snd_music_release_all(int, int, int, int, int);
extern int snd_music_set_res_type(int, int, int, int, int);
extern int snd_music_set_alt_offset(int, int, int, int, int);
extern int snd_music_start(int, int, int, int, int);
extern int snd_music_start_fade_in(int, int, int, int, int);
extern int snd_music_switch(int, int, int, int, int);
extern int snd_music_play(int, int, int, int, int);
extern int snd_music_stop(int, int, int, int, int);
extern int snd_music_fade_out(int, int, int, int, int);
extern int snd_music_fade_to_song(int, int, int, int, int);
extern int snd_music_play_fade(int, int, int, int, int);
extern int snd_music_wait_fade(int, int, int, int, int);
extern int snd_music_set_volume(int, int, int, int, int);
extern int snd_music_set_tempo(int, int, int, int, int);
extern int snd_music_get_song(int, int, int, int, int);
extern int snd_music_get_group(int, int, int, int, int);
extern int snd_music_is_active(int, int, int, int, int);
extern int snd_music_get_tempo(int, int, int, int, int);
extern int snd_music_get_volume(int, int, int, int, int);
extern int snd_music_set_enabled(int, int, int, int, int);

static const struct { const char *name; fn5 f; } T[] = {
    { "FUN_00037ecc", snd_sfx_shutdown },
    { "FUN_00037f24", snd_sfx_play },
    { "FUN_00037ff0", snd_sfx_stop },
    { "FUN_00038020", snd_sfx_read_block },
    { "FUN_00038078", snd_sfx_free_block },
    { "FUN_00038098", snd_sfx_set_enabled },
    { "FUN_000380dc", snd_sfx_set_res_type },
    { "FUN_000380e8", snd_sfx_is_playing },
    { "FUN_00038110", snd_sfx_queue },
    { "FUN_00038164", snd_sfx_queue_pan_stub },
    { "FUN_00038168", snd_sfx_flush_queue },
    { "FUN_00038210", snd_music_load_timbres },
    { "FUN_000385d4", snd_music_shutdown },
    { "FUN_00038670", snd_music_find_timbre },
    { "FUN_000386c4", snd_music_read_block },
    { "FUN_0003871c", snd_music_free_block },
    { "FUN_0003873c", snd_music_volume_scaled },
    { "FUN_0003878c", snd_music_load_song },
    { "FUN_0003885c", snd_music_release_song },
    { "FUN_00038884", snd_music_release_all },
    { "FUN_000388e4", snd_music_set_res_type },
    { "FUN_000388f0", snd_music_set_alt_offset },
    { "FUN_000388fc", snd_music_start },
    { "FUN_000389e4", snd_music_start_fade_in },
    { "FUN_00038ae0", snd_music_switch },
    { "FUN_00038c54", snd_music_play },
    { "FUN_00038ce8", snd_music_stop },
    { "FUN_00038dcc", snd_music_fade_out },
    { "FUN_00038e30", snd_music_fade_to_song },
    { "FUN_00038e58", snd_music_play_fade },
    { "FUN_00038ef0", snd_music_wait_fade },
    { "FUN_00038f58", snd_music_set_volume },
    { "FUN_00039008", snd_music_set_tempo },
    { "FUN_00039048", snd_music_get_song },
    { "FUN_00039050", snd_music_get_group },
    { "FUN_00039058", snd_music_is_active },
    { "FUN_00039098", snd_music_get_tempo },
    { "FUN_000390a0", snd_music_get_volume },
    { "FUN_000390a8", snd_music_set_enabled },
};
static int is_ail(const char *n)            /* the sound library: CODE.2 a45680.asm; CODE.1 a1e3b4.asm and m1f750.c */
{
    unsigned long a = strncmp(n, "FUN_", 4) ? 0 : strtoul(n + 4, 0, 16);
#ifdef TEST_CODE1
    return (a >= 0x1e3b4UL && a < 0x1ede0UL) || a >= 0x1f750UL;
#else
    return a >= 0x45680UL && a < 0x474e0UL;
#endif
}
/* snd_music_find_timbre reads the directory of the timbre bank, which snd_music_load_timbres has not loaded here (the
   pointer is 0): under DOS/4GW the scan read whatever lies at address 0 (lane 5.C: the real-mode interrupt table there,
   a fault elsewhere).  It gets an empty directory for its call (the end mark first); nothing it does calls out either way */
extern P32T(void) g_snd_timbre_bank;
static const unsigned char no_timbres[6] = { 0, 0xff, 0, 0, 0, 0 };
/* the configuration block: the music functions read its mode word (the volume and the song paths); the start-up that
   sets g_cfg has not run here, and with g_cfg = 0 they read the same address 0 (lane 5.C): a block of zeros (mode 0: no
   path that calls out depends on it - the play paths stop at the ready flag first) */
extern P32T(uchar) g_cfg;
static unsigned char no_cfg[256];
int main(void)
{
    int i, k, ail = 0, other = 0, quiet = 0;
    t_stub_counting = 1; P32_SET(g_cfg, no_cfg);
    for (i = 0; i < (int)(sizeof T / sizeof T[0]); i++) {
        t_stub_reset();
        printf("%s:", T[i].name); fflush(stdout);
        if (T[i].f == snd_music_find_timbre) P32_SET(g_snd_timbre_bank, (void *)no_timbres);
        T[i].f(0, 0, 0, 0, 0);
        if (T[i].f == snd_music_find_timbre) P32_SET(g_snd_timbre_bank, 0);
        for (k = 0, other = 0; k < t_stub_count; k++) if (t_stub_hits[k]) {
            printf(" %s x%d", t_stub_name[k], t_stub_hits[k]); other++;
            if (t_stub_name[k][0] == '_' || is_ail(t_stub_name[k])) ail++;
        }
        if (!other) { printf(" quiet"); quiet++; }
        printf("\n"); fflush(stdout);
    }
    t_line("%d functions called, %d reach no stub", i, quiet);
    t_check("calls into the sound library", ail, 0);
    return t_done();
}
