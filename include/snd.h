/* Sound / music driver interface (the routines at 0x45f88-0x469c0 are assembler and clobber EBX;
   callers therefore save EBX around them). */
#ifndef _SND_H
#define _SND_H
extern int  ail_digital_playback_status(int);          /* status of a playing sample/sequence */
extern void ail_stop_digital_playback(int);
extern void ail_start_sequence(int, int);
extern void ail_stop_sequence(int, int);
extern int  ail_sequence_status(int, int);
extern void ail_set_sequence_volume(int, int, int, int);
extern int ail_sequence_volume(int, int);
#pragma aux ail_sequence_volume modify [eax ebx ecx edx];
extern void snd_music_stop(void);
extern void ail_set_sequence_tempo(int, int, int, int);
extern void FUN_000463dd(int);
extern void FUN_00045fb4(int);
extern void ail_release_driver_handle(int);
#pragma aux ail_release_driver_handle modify [eax ebx ecx edx];
extern int pf_dosmem_free(int);
#pragma aux ail_digital_playback_status modify [eax ebx ecx edx];
#pragma aux ail_stop_digital_playback modify [eax ebx ecx edx];
#pragma aux ail_start_sequence modify [eax ebx ecx edx];
#pragma aux ail_stop_sequence modify [eax ebx ecx edx];
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
extern void ail_release_sequence_handle(int, int);
#pragma aux ail_release_sequence_handle modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
#pragma aux FUN_000463dd modify [eax ebx ecx edx];
#pragma aux FUN_00045fb4 modify [eax ebx ecx edx];
extern int g_snd_sfx_ready, g_snd_sfx_driver, g_snd_music_ready, g_snd_music_driver, g_snd_cur_handle, g_snd_cur_song, g_snd_music_tempo;
extern unsigned char g_snd_sfx_enabled, g_snd_song_loaded[]; extern int g_snd_song_handle[]; extern unsigned short g_snd_sfx_buf_sel;
extern int g_snd_sfx_q0_id, g_snd_sfx_q1_id, g_snd_sfx_q0_prio, g_snd_sfx_q1_prio, g_snd_timbre_cache_size, g_snd_state_size, g_snd_cur_group, g_snd_music_res_type, g_snd_music_alt_offset;
extern unsigned char g_snd_timbres_loaded, g_snd_music_enabled; extern void *g_snd_timbre_bank, *g_snd_seq_buf;
extern unsigned short g_snd_timbre_cache_sel, g_snd_state_buf_sel[8], g_snd_seq_buf_sel; extern char *g_cfg;
extern void snd_sfx_play(int), snd_music_start(int), snd_music_start_fade_in(int, int), mem_free(void *);
extern int *res_get(int, int);
void *memmove(void *, const void *, unsigned);
extern int ail_register_sequence(int, int, int, int, int), ail_timbre_request(int, int);
extern void ail_install_timbre(int, int, int, int);
#pragma aux ail_register_sequence modify [eax ebx ecx edx];
#pragma aux ail_timbre_request modify [eax ebx ecx edx];
#pragma aux ail_install_timbre modify [eax ebx ecx edx];
extern char *snd_music_find_timbre(unsigned short, unsigned short); extern void *g_snd_state_buf[];
#endif
