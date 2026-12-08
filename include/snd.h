/* Sound / music driver interface (the routines at 0x45f88-0x469c0 are assembler and clobber EBX;
   callers therefore save EBX around them). */
#ifndef _SND_H
#define _SND_H
#include "p32.h"
extern int  pf_audio_digital_status(int);          /* status of a playing sample/sequence */
extern void pf_audio_stop_digital(int);
extern void pf_audio_start_sequence(int, int);
extern void pf_audio_stop_sequence(int, int);
extern int  pf_audio_sequence_status(int, int);
extern void pf_audio_set_sequence_volume(int, int, int, int);
extern int pf_audio_sequence_volume(int, int);
#pragma aux pf_audio_sequence_volume modify [eax ebx ecx edx];
extern void snd_music_stop(void);
extern void pf_audio_set_sequence_tempo(int, int, int, int);
extern void FUN_000463dd(int);
extern void FUN_00045fb4(int);
extern void pf_audio_release_driver(int);
#pragma aux pf_audio_release_driver modify [eax ebx ecx edx];
extern int pf_dosmem_free(int);
#pragma aux pf_audio_digital_status modify [eax ebx ecx edx];
#pragma aux pf_audio_stop_digital modify [eax ebx ecx edx];
#pragma aux pf_audio_start_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_stop_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_sequence_status modify [eax ebx ecx edx];
extern void pf_audio_release_sequence(int, int);
#pragma aux pf_audio_release_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux pf_audio_set_sequence_tempo modify [eax ebx ecx edx];
#pragma aux FUN_000463dd modify [eax ebx ecx edx];
#pragma aux FUN_00045fb4 modify [eax ebx ecx edx];
extern int g_snd_sfx_ready, g_snd_sfx_driver, g_snd_music_ready, g_snd_music_driver, g_snd_cur_handle, g_snd_cur_song, g_snd_music_tempo;
extern unsigned short g_snd_sfx_buf_sel;
extern int g_snd_sfx_q0_id, g_snd_sfx_q1_id, g_snd_sfx_q0_prio, g_snd_sfx_q1_prio, g_snd_timbre_cache_size, g_snd_state_size, g_snd_cur_group, g_snd_music_res_type, g_snd_music_alt_offset;
extern unsigned char g_snd_timbres_loaded, g_snd_music_enabled; extern P32T(void) g_snd_timbre_bank; extern P32T(void) g_snd_seq_buf;
extern unsigned short g_snd_timbre_cache_sel, g_snd_seq_buf_sel; extern P32S(game_config) g_cfg;
extern void snd_sfx_play(int), snd_music_start(int), snd_music_start_fade_in(int, int), pf_mem_free(void *);
#include <string.h>   /* memmove */
extern int pf_audio_register_sequence(int, void *, int, void *, int), pf_audio_timbre_request(int, int);
extern void pf_audio_install_timbre(int, int, int, void *);
#pragma aux pf_audio_register_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_timbre_request modify [eax ebx ecx edx];
#pragma aux pf_audio_install_timbre modify [eax ebx ecx edx];
extern char *snd_music_find_timbre(unsigned short, unsigned short);
#endif
