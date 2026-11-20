/* @fragment CODE1:m1e0d0:1 */
#include "c1res.h"
/* Resource type 5 (sound block): loader and free routine. */

/* Sound block as stored in the resource: 11 header words, the size of the data that follows,
   and two flag bytes (purpose not determined). */
#pragma pack(1)
struct snd_block { short hdr_word[11]; int size; char flag_a, flag_b; };
#pragma pack()
extern struct snd_block *mem_alloc(int); extern int pf_file_read(void *, int, int);

/* Resource loader for type 5. `res` is the resource entry; the 0x1c-byte header pointed to by the
   word at offset 5 is copied into a new block of 0x1b + size bytes, and the data (size - 1 bytes)
   is read from file `fd` behind it. Returns the new block. */
struct snd_block *res_load_sound_block(char *res, int fd) { struct snd_block *src, *blk; src = *(struct snd_block **)(res + 5); blk = mem_alloc(0x1b + src->size); blk->hdr_word[0] = src->hdr_word[0]; blk->hdr_word[1] = src->hdr_word[1]; blk->hdr_word[2] = src->hdr_word[2]; blk->hdr_word[3] = src->hdr_word[3]; blk->hdr_word[4] = src->hdr_word[4]; blk->hdr_word[5] = src->hdr_word[5]; blk->hdr_word[6] = src->hdr_word[6]; blk->hdr_word[7] = src->hdr_word[7]; blk->hdr_word[8] = src->hdr_word[8]; blk->hdr_word[9] = src->hdr_word[9]; blk->hdr_word[10] = src->hdr_word[10]; blk->size = src->size; blk->flag_a = src->flag_a; blk->flag_b = src->flag_b; pf_file_read(blk + 1, blk->size - 1, fd); return blk; }
/* @fragment CODE2:m474e0:1 */
#include "farproc.h"
#include "c2pf.h"
/* Resource loader for resource type 5 (a block with a 0x1c-byte header followed by data), and its free routine.
   Entry points: res_load_sound_block, res_free_sound_block. */
#pragma pack(1)
struct res_block { short header_words[11]; int size; char tail0, tail1; };
#pragma pack()
extern void *mem_alloc(int); extern int pf_file_read(void *, unsigned, int); extern void mem_free(void *);

/* Reads one type-5 resource.  entry points (at +5) to a template header already in memory; the result is a new block
   of 0x1b + size bytes that starts with a copy of that 0x1c-byte header, with the data read from file handle fd right
   behind it (size - 1 bytes).  The meaning of the block (sound or instrument data) is not confirmed. */
struct res_block *res_load_sound_block(char *entry, int fd)
{
    struct res_block *src, *dst;
    src = *(struct res_block **)(entry + 5);
    dst = mem_alloc(0x1b + src->size);
    dst->header_words[0] = src->header_words[0]; dst->header_words[1] = src->header_words[1]; dst->header_words[2] = src->header_words[2]; dst->header_words[3] = src->header_words[3]; dst->header_words[4] = src->header_words[4]; dst->header_words[5] = src->header_words[5];
    dst->header_words[6] = src->header_words[6]; dst->header_words[7] = src->header_words[7]; dst->header_words[8] = src->header_words[8]; dst->header_words[9] = src->header_words[9]; dst->header_words[10] = src->header_words[10];
    dst->size = src->size; dst->tail0 = src->tail0; dst->tail1 = src->tail1;
    pf_file_read(dst + 1, dst->size - 1, fd);
    return dst;
}
/* @fragment CODE1:m1e0d0:2 */

/* Free routine for type 5: releases the block. */
extern void mem_free(int);
void res_free_sound_block(int block) { mem_free(block); }
/* @fragment CODE2:m474e0:2 */

/* Releases a block made by res_load_sound_block. */
void res_free_sound_block(void *block) { mem_free(block); }
