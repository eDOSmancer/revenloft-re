/* @fragment CODE1:m1b060:1 */
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int g_pad_00038a1c[3];   /* no code references it */
struct SNDCFG *g_snd_cfg;
/* @fragment CODE2:m38210:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
char *g_snd_cfg;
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
extern int pf_file_size(char *), pf_file_open_read(char *); extern void *mem_alloc(int);
extern void *g_snd_timbre_bank; extern unsigned char g_snd_timbres_loaded;
struct SNDCFG { char pad[0x32]; short mode; };
extern void *pf_dosmem_alloc(int, int *, unsigned short *), *mem_alloc(int), *lx_load(void *, int, int);
extern int pf_file_size(char *);
#pragma aux lx_load modify [eax ebx ecx edx];
extern int g_snd_state_buf_seg[];
extern unsigned short g_snd_state_buf_sel[];
extern void *g_snd_state_buf[];
extern struct SNDCFG *g_cfg, *g_snd_cfg;
extern int g_snd_music_ready, g_snd_music_driver, g_snd_timbre_cache_size, g_snd_state_size; extern unsigned short g_snd_timbre_cache_sel, g_snd_state_buf_sel[], g_snd_seq_buf_sel; extern unsigned char g_snd_timbres_loaded; extern void *g_snd_timbre_bank;
#define g_snd_timbre_bank (*(signed char **)&g_snd_timbre_bank)
#undef g_snd_timbre_bank
extern int *mem_alloc(int); extern int g_snd_music_ready;
#define g_cfg (*(char **)&g_cfg)
#define g_snd_cfg (*(char **)&g_snd_cfg)
#undef g_cfg
#undef g_snd_cfg
#define g_snd_seq_buf (*(int *)&g_snd_seq_buf)
#define g_snd_state_buf ((int *)g_snd_state_buf)
extern int ail_register_sequence(int, int, int, int, int); extern unsigned short ail_timbre_request(int, int); extern void ail_install_timbre(int, int, int, int); extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[]; extern unsigned char g_snd_song_loaded[], g_snd_timbres_loaded;
#undef g_snd_seq_buf
#undef g_snd_state_buf
extern int g_snd_song_handle[];
extern unsigned char g_snd_song_loaded[];
extern struct SNDCFG *g_cfg;
extern int *res_get(int, int);
void *memmove(void *, const void *, unsigned);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[]; extern unsigned char g_snd_song_loaded[];
extern int g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_song_handle[], g_snd_music_tempo, g_snd_music_driver; extern unsigned char g_snd_music_enabled;
extern int g_snd_song_handle[];
#define g_cfg (*(char **)&g_cfg)
void *memmove(void *, const void *, unsigned);  extern int *res_get(int, int); extern int g_snd_music_ready, g_snd_cur_group, g_snd_music_alt_offset, g_snd_music_res_type; extern unsigned char g_snd_music_enabled;  extern void *g_snd_seq_buf;
#undef g_cfg
/* @modular CODE2 */
#include "c2ail.h"
#include "c2pf.h"
#include "c2snd.h"
#include "codes.h"
#include <string.h>
#include <stdio.h>
extern void *g_snd_timbre_bank; extern unsigned char g_snd_timbres_loaded;
extern int g_snd_state_buf_seg[];
extern unsigned short g_snd_state_buf_sel[];
extern void *g_snd_state_buf[];
#include "snd.h"
#include <string.h>
#include "snd.h"
#include "snd.h"
#include "snd.h"
#include <string.h>
extern int g_snd_song_handle[];
extern int g_snd_song_handle[];
#include "snd.h"
#include "snd.h"
extern int g_snd_song_handle[];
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
unsigned char g_pad_00032b95[3] = { 0x75, 0x66, 0x66 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
/* @fragment CODE2:m38210:40 */
unsigned char g_pad_5ee89[3] = { 0x65, 0x5f, 0x63 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
/* @fragment CODE1:m1b060:41 CODE2:m38210:41 */
void *g_snd_timbre_bank = 0;
void *g_snd_seq_buf = 0;
int g_snd_seq_buf_seg = 0;
unsigned short g_snd_seq_buf_sel = 0;
/* @fragment CODE1:m1b060:42 */
unsigned char g_pad_00032ba6[2] = { 0x76, 0x65 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
/* @fragment CODE2:m38210:42 */
unsigned char g_pad_5ee9a[2] = { 0x65, 0x64 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
/* @fragment CODE1:m1b060:43 CODE2:m38210:43 */
void *g_snd_state_buf[8] = { 0 };
int g_snd_state_buf_seg[8] = { 0 };
unsigned short g_snd_state_buf_sel[8] = { 0 };
void *g_snd_timbre_cache = 0;
int g_snd_timbre_cache_seg = 0;
unsigned short g_snd_timbre_cache_sel = 0;
/* @fragment CODE1:m1b060:44 */
unsigned char g_pad_00032c02[2] = { 0, 0 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
/* @fragment CODE2:m38210:44 */
unsigned char g_pad_5eef6[2] = { 0, 0 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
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

