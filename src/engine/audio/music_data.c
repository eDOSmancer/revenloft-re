/* @modular CODE1 CODE2 */
#include "p32.h"   /* lane 5.U: the slot declarations below (P32) */
/* @fragment CODE1:m1b060:1 */
/* Uninitialised data of this module. */
P32S(game_config) g_snd_cfg;
/* @fragment CODE2:m38210:1 */
/* Uninitialised data of this module. */
P32S(game_config) g_snd_cfg;
/* @fragment CODE1:m1b060:2 CODE2:m38210:2 */
/* BSS end */
/* @modular CODE1 */
#include "c1ail.h"
#include "c1eng.h"
#include "c1pf.h"
#include "c1snd.h"
#include "codes.h"
#include <string.h>
#include <stdio.h>
extern int pf_file_open_read(const char *);
extern P32T(void) g_snd_timbre_bank; extern unsigned char g_snd_timbres_loaded;
#pragma aux pf_audio_load_driver modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_music_driver, g_snd_timbre_cache_size, g_snd_state_size; extern unsigned short g_snd_timbre_cache_sel, g_snd_seq_buf_sel; extern unsigned char g_snd_timbres_loaded; extern P32T(void) g_snd_timbre_bank;
extern int g_snd_music_ready;
extern int pf_audio_register_sequence(int, void *, int, void *, int); extern unsigned short pf_audio_timbre_request(int, int); extern void pf_audio_install_timbre(int, int, int, void *); extern int g_snd_music_ready, g_snd_music_driver; extern unsigned char g_snd_timbres_loaded;
extern int g_snd_music_ready, g_snd_music_driver;
extern int g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_music_tempo, g_snd_music_driver; extern unsigned char g_snd_music_enabled;
extern int g_snd_music_ready, g_snd_cur_group, g_snd_music_alt_offset, g_snd_music_res_type; extern unsigned char g_snd_music_enabled;  extern P32T(void) g_snd_seq_buf;
/* @modular CODE2 */
#include "c2ail.h"
#include "c2pf.h"
#include "c2snd.h"
#include "codes.h"
#include <string.h>
#include <stdio.h>
extern P32T(void) g_snd_timbre_bank; extern unsigned char g_snd_timbres_loaded;
#include "snd.h"
#include <string.h>
#include "snd.h"
#include "snd.h"
#include "snd.h"
#include <string.h>
#include "snd.h"
#include "snd.h"
#include "snd.h"
#include <string.h>
extern int g_snd_music_ready; extern unsigned char g_snd_music_enabled; 
#include "snd.h"
#include <string.h>
#include "snd.h"
#include "snd.h"
#include <string.h>
#include "snd.h"
extern unsigned char g_snd_music_enabled; extern int g_snd_music_ready; 
/* @fragment CODE1:m1b060:39 CODE2:m38210:39 */

/* Module data (music state). */
int g_snd_music_res_type = 0;
int g_snd_music_ready = 0;
int g_snd_music_alt_offset = 0;
int g_snd_timbre_cache_size = 0;
int g_snd_music_driver = 0;
unsigned char g_snd_timbres_loaded = 0;
/* @fragment CODE1:m1b060:40 */
/* @fragment CODE2:m38210:40 */
/* @fragment CODE1:m1b060:41 CODE2:m38210:41 */
P32T(void) g_snd_timbre_bank = P32_INIT(0);
P32T(void) g_snd_seq_buf = P32_INIT(0);
int g_snd_seq_buf_seg = 0;
unsigned short g_snd_seq_buf_sel = 0;
/* @fragment CODE1:m1b060:42 */
/* @fragment CODE2:m38210:42 */
/* @fragment CODE1:m1b060:43 CODE2:m38210:43 */
P32T(void) g_snd_state_buf[8] = { P32_INIT(0) };
int g_snd_state_buf_seg[8] = { 0 };
unsigned short g_snd_state_buf_sel[8] = { 0 };
P32T(void) g_snd_timbre_cache = P32_INIT(0);
int g_snd_timbre_cache_seg = 0;
unsigned short g_snd_timbre_cache_sel = 0;
/* @fragment CODE1:m1b060:44 */
/* @fragment CODE2:m38210:44 */
/* @fragment CODE1:m1b060:45 CODE2:m38210:45 */
int g_snd_state_size = 0;
int g_snd_song_handle[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
unsigned char g_snd_song_loaded[8] = { 0 };
int g_snd_cur_handle = -1;
int g_snd_cur_group = -1;
int g_snd_cur_song = -1;
int g_snd_music_volume = 0x64;
int g_snd_music_tempo = 0x64;
unsigned char g_snd_music_enabled = 1;
/* @fragment CODE2:m38210:46 */

