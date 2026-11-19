/* @fragment CODE2:m47590:1 */
#include "farproc.h"
#include "c2pf.h"
#include "c2res.h"
/* Resource loader for the packed-blob resource types (6 and 7: a length-prefixed LZSS block), and its free routine.
   Entry points: res_load_packed_blob, res_free_packed_blob. */
extern void *mem_alloc(int); extern int pf_file_read(void *, unsigned, int); extern void mem_free(void *);

/* Reads one packed blob from file handle fd: a 16-bit unpacked length n, then the compressed data.  Allocates n + 2
   bytes, stores n in the first word and unpacks the data behind it (through the level-file byte stream).  The first
   parameter is unused. */
unsigned short *res_load_packed_blob(int unused, int fd)
{
    unsigned short length; unsigned short *blob;
    pf_file_read(&length, 2, fd);
    blob = mem_alloc(length + 2);
    *blob = length;
    stream_set_file(fd);
    stream_begin();
    lzss_unpack_start(0, 0, (int)(blob + 1), length, 0);
    return blob;
}

/* Releases a blob made by res_load_packed_blob. */
void res_free_packed_blob(void *blob) { mem_free(blob); }
