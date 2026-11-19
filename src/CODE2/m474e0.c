/* @fragment CODE2:m474e0:1 */
#include "farproc.h"
#include "c2pf.h"
/* Resource loader for resource type 5 (a block with a 0x1c-byte header followed by data), and its free routine.
   Entry points: res_load_sound_block, res_free_sound_block. */
struct res_block { short header_words[11]; int size; char tail0, tail1; };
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

/* Releases a block made by res_load_sound_block. */
void res_free_sound_block(void *block) { mem_free(block); }
