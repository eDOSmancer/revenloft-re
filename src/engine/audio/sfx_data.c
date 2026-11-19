/* @modular CODE1 */
#include "c1ail.h"
#include "c1pf.h"
#include "c1snd.h"
extern void *pf_dosmem_alloc(int, int *, unsigned short *), *mem_alloc(int), *lx_load(void *, int, int);
extern int pf_file_size(char *), pf_file_read(void *, int, int);
#pragma aux lx_load modify [eax ebx ecx edx];
extern int g_snd_sfx_ready, g_snd_sfx_driver; extern unsigned short g_snd_sfx_buf_sel;
extern int g_snd_sfx_ready, g_snd_sfx_res_type, g_snd_sfx_driver, g_snd_sfx_buf_seg; extern char g_snd_sfx_enabled; extern void *g_snd_sfx_buf;
extern int pf_file_read(void *, int, int); extern int *mem_alloc(int); extern int g_snd_sfx_ready;
extern int g_snd_sfx_ready, g_snd_sfx_driver; extern unsigned char g_snd_sfx_enabled;
struct sfx_queue_entry { int sound, unk_04, priority; }; extern struct sfx_queue_entry g_snd_sfx_queue[];
/* @fragment CODE1:m1c2d0:17 */

int g_snd_sfx_ready = 0;
/* @modular CODE2 */
#include "farproc.h"
#include "c2ail.h"
#include "c2pf.h"
#include "c2snd.h"
#include "snd.h"
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg; extern char g_snd_sfx_buf_size_decl[];
#include "snd.h"
#include <string.h>
#include "snd.h"
#include <string.h>
#include "snd.h"
#include <string.h>
#include "snd.h"
#include <string.h>
#include "snd.h"
#include <string.h>
/* @fragment CODE2:m37d20:16 */

/* Module data (sound effect state; also used by other modules). */
int g_snd_sfx_ready = 0;
/* @fragment CODE1:m1c2d0:18 CODE2:m37d20:17 */
int g_snd_sfx_res_type = 0;
/* @fragment CODE1:m1c2d0:19 */
struct sfx_queue_entry g_snd_sfx_queue[2] = { -1, -1, -1, -1, -1, -1 };
/* @fragment CODE2:m37d20:18 */
int g_snd_sfx_q0_id = -1;
unsigned char g_snd_sfx_q0_vol[4] = { 0xff, 0xff, 0xff, 0xff };   /* volume bytes of the queue slot, set via snd_sfx_queue */
int g_snd_sfx_q0_prio = -1;
int g_snd_sfx_q1_id = -1;
unsigned char g_snd_sfx_q1_vol[4] = { 0xff, 0xff, 0xff, 0xff };   /* volume bytes of the queue slot, set via snd_sfx_queue */
int g_snd_sfx_q1_prio = -1;
/* @fragment CODE1:m1c2d0:20 CODE2:m37d20:19 */
void *g_snd_sfx_buf = 0;
int g_snd_sfx_buf_seg = 0;
unsigned short g_snd_sfx_buf_sel = 0;
/* @fragment CODE1:m1c2d0:21 */
unsigned char g_pad_00032f72[2] = { 0x20, 0x75 };   /* STANDIN: two filler bytes before the next object (alignment padding in the original image; they hold leftover compiler buffer contents) */
/* @fragment CODE2:m37d20:20 */
unsigned char g_pad_5ee6a[2] = { 0x68, 0x79 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
/* @fragment CODE1:m1c2d0:22 CODE2:m37d20:21 */
int g_snd_sfx_driver = 0;
/* @fragment CODE1:m1c2d0:23 */
char g_snd_sfx_enabled = 1;
/* @fragment CODE2:m37d20:22 */
unsigned char g_snd_sfx_enabled = 1;
/* @fragment CODE1:m1c2d0:24 */
unsigned char g_snd_sfx_unused[15] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources: 15 bytes after the driver handle, never referenced */
/* @fragment CODE2:m37d20:23 */

