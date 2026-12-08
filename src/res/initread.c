/* @modular CODE1 */
/* A reader of the INIT table (CODE.1; CODE.2's twin is in src/res/gamedata.c).  Moved here from
   src/game/chargen/chargen.c by lane 4.M1 (a resource reader in a game file, docs/REFACTOR.md 6.4 "Phase 3 exit");
   compiled with that module's options (m10010, link/modular/CODE1/order.txt). */
#include "c1svc.h"
extern int pf_file_read(void *buf, unsigned count, int fd); extern long pf_file_seek(long pos, int whence, int fd);   /* lane 4.V5: res calls the platform */

/* Reads the 16-bit entry number `index` of the open table file `f` and returns it. */
int res_init_read_entry(int index, int f)
{
    pf_file_seek(index * 2, 0, f);
    pf_file_read((void *)&f, 2, f); /* B009 (original defect, kept): the entry is read over the file parameter itself - the high half of the handle stays in the result (chgen6 load_init.s1 reads with the handle -1) */
    return f;
}

#include "resfiles.h"
/* The other resource files of character creation (lane 4.V1; include/resfiles.h): the table INIT and the text file
   T are opened (the handle, or -1) and closed here; a text of T and the item type table of OBJECTS.DAT are read
   here, with the file calls chargen made before. */
extern int pf_file_open_read(const char *name);
extern void pf_file_close(int fd);
extern void *pf_mem_alloc(int size);
extern int pf_file_read(void *buf, unsigned count, int fd); extern long pf_file_seek(long pos, int whence, int fd);
int res_init_open(const char *name) { return pf_file_open_read((char *)name); }
void res_init_close(int fd) { pf_file_close(fd); }
int res_text_open(const char *name) { return pf_file_open_read((char *)name); }
void res_text_close(int fd) { pf_file_close(fd); }

/* Reads text number `index` of the open text file `fd` into `buf` as a NUL terminated string: the file has a 4-byte
   header, then one 4-byte offset per text; a text is a 16-bit length followed by its bytes, each xor-ed with
   RES_TEXT_XOR. */
void res_text_load(int fd, int index, char *buf)
{
    int offset;
    unsigned short length;
    pf_file_seek(index * 4 + 4, 0, fd);
    pf_file_read(&offset, 4, fd);
    pf_file_seek(offset, 0, fd);
    pf_file_read(&length, 2, fd);
    pf_file_read(buf, length, fd);
    buf[length] = 0;
    while (length) {
        buf[length - 1] ^= RES_TEXT_XOR;
        length--;
    }
}

/* Reads the item type table of the file `name` (a 4-byte count into *count, then RES_ITEM_TYPE_BYTES bytes per type
   into a block allocated for them, *types).  NOTE (original behaviour): the file is closed only when the count is
   not 0. */
void res_item_types_load(const char *name, int *count, P32T(uchar) *types)
{
    int fd = pf_file_open_read((char *)name);
    pf_file_read(count, 4, fd);
    if (*count) {
        P32_SET(*types, pf_mem_alloc(*count * RES_ITEM_TYPE_BYTES));
        pf_file_read(P32_GET(*types), *count * RES_ITEM_TYPE_BYTES, fd);
        pf_file_close(fd);
    }
}
