/* @fragment CODE1:m1e0d0:1 */
#include "c1res.h"
/* Resource type 5 (sound block): loader and free routine. */

/* Sound block as stored in the resource: 11 header words, the size of the data that follows,
   and two flag bytes (purpose not determined). */
struct snd_block { short hdr_word[11]; int size; char flag_a, flag_b; };
extern struct snd_block *mem_alloc(int); extern int pf_file_read(void *, int, int);

/* Resource loader for type 5. `res` is the resource entry; the 0x1c-byte header pointed to by the
   word at offset 5 is copied into a new block of 0x1b + size bytes, and the data (size - 1 bytes)
   is read from file `fd` behind it. Returns the new block. */
struct snd_block *res_load_sound_block(char *res, int fd) { struct snd_block *src, *blk; src = *(struct snd_block **)(res + 5); blk = mem_alloc(0x1b + src->size); blk->hdr_word[0] = src->hdr_word[0]; blk->hdr_word[1] = src->hdr_word[1]; blk->hdr_word[2] = src->hdr_word[2]; blk->hdr_word[3] = src->hdr_word[3]; blk->hdr_word[4] = src->hdr_word[4]; blk->hdr_word[5] = src->hdr_word[5]; blk->hdr_word[6] = src->hdr_word[6]; blk->hdr_word[7] = src->hdr_word[7]; blk->hdr_word[8] = src->hdr_word[8]; blk->hdr_word[9] = src->hdr_word[9]; blk->hdr_word[10] = src->hdr_word[10]; blk->size = src->size; blk->flag_a = src->flag_a; blk->flag_b = src->flag_b; pf_file_read(blk + 1, blk->size - 1, fd); return blk; }

/* Free routine for type 5: releases the block. */
extern void mem_free(int);
void res_free_sound_block(int block) { mem_free(block); }
