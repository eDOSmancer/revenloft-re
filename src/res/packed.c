/* @fragment CODE1:m1e190:1 */
#include "c1res.h"
#include "c1pf.h"
/* Resource types 6 and 7 (LZSS-packed blobs): loaders and free routines.
   Two identical copies of each exist, one per resource type. */

/* Loader for type 6. Reads a 16-bit unpacked length n from file `fd`, allocates n + 2 bytes,
   stores n in the first word and unpacks the LZSS stream from the file behind it.
   `res` (the resource entry) is unused. Returns the block. */
unsigned short *res_load_packed_blob(struct res_header *res, int fd) { unsigned short len; unsigned short *blk; (void)res; pf_file_read(&len, 2, fd); blk = pf_mem_alloc(len + 2); *blk = len; stream_set_file(fd); stream_begin(); lzss_unpack_start(0, 0, blk + 1, len, 0); return blk; }
/* @fragment CODE2:m47590:1 */
#include "c2pf.h"
#include "c2res.h"
/* Resource loader for the packed-blob resource types (6 and 7: a length-prefixed LZSS block), and its free routine.
   Entry points: res_load_packed_blob, res_free_packed_blob. */
extern void pf_mem_free(void *);

/* Reads one packed blob from file handle fd: a 16-bit unpacked length n, then the compressed data.  Allocates n + 2
   bytes, stores n in the first word and unpacks the data behind it (through the level-file byte stream).  The first
   parameter is unused. */
unsigned short *res_load_packed_blob(struct res_header *unused, int fd)
{
    unsigned short length; unsigned short *blob;
    (void)unused;
    pf_file_read(&length, 2, fd);
    blob = pf_mem_alloc(length + 2);
    *blob = length;
    stream_set_file(fd);
    stream_begin();
    lzss_unpack_start(0, 0, blob + 1, length, 0);
    return blob;
}
/* @fragment CODE1:m1e190:2 */

/* Free routine for type 6. */
void res_free_packed_blob_t6(void *block) { pf_mem_free(block); }

/* Loader for type 7: same code as the type 6 loader. */
unsigned short *res_load_packed_blob_t7(struct res_header *res, int fd) { unsigned short len; unsigned short *blk; (void)res; pf_file_read(&len, 2, fd); blk = pf_mem_alloc(len + 2); *blk = len; stream_set_file(fd); stream_begin(); lzss_unpack_start(0, 0, blk + 1, len, 0); return blk; }

/* Generic free routine for types 6 and 7. */
void res_free_packed_blob(void *block) { pf_mem_free(block); }
/* @fragment CODE2:m47590:2 */

/* Releases a blob made by res_load_packed_blob. */
void res_free_packed_blob(void *blob) { pf_mem_free(blob); }
