/* @fragment CODE1:m1f750:1 */
#include "c1ail.h"
/* Loader for the sound library (AIL drivers), which are LX executables (the DOS/4G format): lx_read reads
   from a file or a memory image, lx_image_size computes the memory an image needs and lx_load loads it
   into memory and applies its internal fixups.
   Main entry points: lx_load, lx_image_size.
   Common parameters: `flags` bit 0 (LX_IMAGE_IN_MEMORY) says that the "file" is an image already in memory
   (the `fd` / `name` argument is then its address); bit 2 (LX_ALLOC_DEST) makes lx_load allocate the
   destination block. */
#define LX_IMAGE_IN_MEMORY 1
#define LX_ALLOC_DEST 4
#include "pf_open.h"
/* STANDIN: the 4-byte initialiser of the signature buffer used by lx_image_size sits between lx_read and
   lx_image_size in the code segment, as in the original image */
void *memcpy(void *, const void *, unsigned); int read(int, void *, unsigned); long lseek(int, long, int); long tell(int);
/* Reads `n` bytes at offset `off` of the file `fd` (or of the memory image at address `fd` when
   `flags` has LX_IMAGE_IN_MEMORY) into `dst`. Returns the offset behind the data read. */
int lx_read(int fd, int off, int flags, void * dst, int n) { if (flags & LX_IMAGE_IN_MEMORY) { memcpy(dst, (char *)fd + off, n); return off + n; } lseek(fd, off, 0); read(fd, dst, n); return tell(fd); }

int open(const char *, int, ...); int close(int); int strcmp(const char *, const char *);
struct lx_object { unsigned virtual_size, base_address, flags, page_index, page_count, reserved; };
struct lx_header_head { char unk_00[0x40]; unsigned object_table_offset, object_count; char unk_48[0xac - 0x48]; };
/* STANDIN: the sound library's C modules declare their entry points (this one included) as clobbering
   ebx, so the function neither saves nor uses it */
#pragma aux lx_image_size modify [eax ebx ecx edx];
#pragma aux lx_read modify [eax ebx ecx edx];
/* Returns the number of bytes of memory the LX executable `name` (or the memory image at `name`, see
   `flags`) needs when loaded: the sum of the virtual sizes of its objects plus 15 bytes of slack for
   16-byte alignment. Returns 0 if the file cannot be opened or is not an LX executable. */
int lx_image_size(char *name, int flags)
{
    unsigned k; char signature[4] = "  "; struct lx_object object_entry; struct lx_header_head header; int header_offset; int fd; int pos; int total;
    total = 0;
    if (flags & LX_IMAGE_IN_MEMORY) fd = (int)name;
    else {
        fd = open(name, O_RDONLY | O_BINARY);
        if (fd == -1) return 0;
    }
    lx_read(fd, 0x3c, flags, &header_offset, 4);
    lx_read(fd, header_offset, flags, signature, 2);
    if (strcmp(signature, "LX")) { close(fd); return 0; }
    lx_read(fd, header_offset, flags, &header, 0xac);
    pos = header_offset + header.object_table_offset;
    for (k = 0; k < header.object_count; k++) {
        pos = lx_read(fd, pos, flags, &object_entry, 0x18);
        total += object_entry.virtual_size;
    }
    if (!(flags & LX_IMAGE_IN_MEMORY)) close(fd);
    return total + 0xf;
}

/* STANDIN: the tags of the structures below are renamed by macros because struct lx_object and struct
   lx_header_head above use the same tags with other layouts in the same file */
#define lx_header lx_header_load
#define lx_object lx_object_load
/* Loads the LX executable `name` (or the image in memory at `name`, see `flags`) into `dst` (a block of
   lx_image_size bytes, allocated here when `flags` has LX_ALLOC_DEST): zeroes it, copies the pages of
   each object one after the other (objects that are both readable and writable are aligned to 16 bytes),
   then applies the internal 32-bit fixups of every page (source offset in the page -> address of the target
   object + target offset). Returns the destination, or 0 on failure (cannot open, allocation failed, not an
   LX file, or a fixup record of an unsupported kind). One read cursor (`pos`) serves every read; the
   variable `i` is the object counter first and is then reused for the position in the fixup page table and
   for the address of the word to patch. */
int open(const char *, int, ...); int close(int); int strcmp(const char *, const char *); void *memset(void *, int, unsigned);
extern int lx_read(int, int, int, void *, int); extern int lx_image_size(char *, int); extern void *mem_alloc(int);
#pragma aux lx_read modify [eax ebx ecx edx];
#pragma aux lx_image_size modify [eax ebx ecx edx];
#pragma aux lx_load modify [eax ebx ecx edx];
struct lx_object { unsigned virtual_size, base_address, flags, page_index, page_count, reserved; };
struct lx_page { unsigned data_offset; unsigned short data_size, flags; };
struct lx_header { char unk_00[0x14]; unsigned page_count; char unk_18[0x10]; unsigned page_size, page_shift; char unk_30[0x10];
             unsigned object_table_offset, object_count, page_table_offset; char unk_4c[0x1c]; unsigned fixup_page_table_offset, fixup_record_table_offset; char unk_70[0x10]; unsigned data_pages_offset; char unk_84[0xac - 0x84]; };
void *lx_load(char *name, int flags, char *dst)
{
    unsigned next_page_entry; struct lx_header header; unsigned char fixup_object; unsigned char fixup_type; unsigned short fixup_target_offset; char *cur; unsigned char fixup_flags; unsigned page; unsigned j; unsigned len; int page_total; unsigned saved_pos; char signature[4] = "  "; unsigned fixup_start; unsigned fixup_end; unsigned short fixup_source; int header_offset; struct lx_page page_entry; struct lx_object object_entry; char *object_base[10]; unsigned next_object_entry; char *page_addr[100]; int fd; unsigned i; int size; unsigned pos; unsigned next_pos;
    page_total = 0;
    if (flags & LX_IMAGE_IN_MEMORY) fd = (int)name;
    else {
        fd = open(name, O_RDONLY | O_BINARY);
        if (fd == -1) return 0;
    }
    size = lx_image_size(name, flags);
    if (flags & LX_ALLOC_DEST) {
        dst = mem_alloc(size);
        if (!dst) {
            if (!(flags & LX_IMAGE_IN_MEMORY)) close(fd);
            return 0;
        }
    }
    memset(dst, 0, size);
    cur = dst;
    lx_read(fd, 0x3c, flags, &header_offset, 4);
    lx_read(fd, header_offset, flags, signature, 2);
    if (strcmp(signature, "LX")) {
        if (!(flags & LX_IMAGE_IN_MEMORY)) close(fd);
        return 0;
    }
    lx_read(fd, header_offset, flags, &header, 0xac);
    pos = header_offset + header.object_table_offset;
    for (i = 0; i < header.object_count; i++) {
        pos = lx_read(fd, pos, flags, &object_entry, 0x18);
        next_object_entry = pos;
        pos = header_offset + header.page_table_offset;
        for (j = 0; j < object_entry.page_count; j++) {
            pos = lx_read(fd, pos, flags, &page_entry, 8);
            if (j == 0) {
                if ((object_entry.flags & 2) && (object_entry.flags & 1) && ((unsigned)cur & 0xf)) cur += 0x10 - ((unsigned)cur & 0xf);
                object_base[i + 1] = cur;
            }
            page_addr[page_total] = cur;
            next_page_entry = pos;
            page_total++;
            if (object_entry.virtual_size - (cur - object_base[i + 1]) < page_entry.data_size) len = object_entry.virtual_size - (cur - object_base[i + 1]);
            else len = page_entry.data_size;
            pos = (page_entry.data_offset << header.page_shift) + header.data_pages_offset;
            lx_read(fd, pos, flags, cur, len);
            cur += len;
            pos = next_page_entry;
        }
        pos = next_object_entry;
    }
    i = header_offset + header.fixup_page_table_offset;
    i = lx_read(fd, i, flags, &fixup_start, 4);
    for (page = 0; page < header.page_count; page++) {
        i = lx_read(fd, i, flags, &fixup_end, 4);
        if (fixup_start != fixup_end) {
            saved_pos = i;
            pos = fixup_start + header_offset + header.fixup_record_table_offset;
            do {
                pos = lx_read(fd, pos, flags, &fixup_type, 1);
                next_pos = lx_read(fd, pos, flags, &fixup_flags, 1);
                if (!(fixup_type & 7)) { if (!(flags & LX_IMAGE_IN_MEMORY)) close(fd); return 0; }
                if ((fixup_flags & 4) && !(fixup_flags & 0x20)) { if (!(flags & LX_IMAGE_IN_MEMORY)) close(fd); return 0; }
                if (fixup_type & 0x20) { if (!(flags & LX_IMAGE_IN_MEMORY)) close(fd); return 0; }
                pos = lx_read(fd, next_pos, flags, &fixup_source, 2);
                pos = lx_read(fd, pos, flags, &fixup_object, 1);
                pos = lx_read(fd, pos, flags, &fixup_target_offset, 2);
                if (fixup_source <= header.page_size) {
                    i = (unsigned)(fixup_source + page_addr[page]);
                    *(char **)i = object_base[fixup_object] + fixup_target_offset;
                }
            } while (pos < fixup_end + header_offset + header.fixup_record_table_offset);
            i = saved_pos;
        }
        fixup_start = fixup_end;
    }
    if (!(flags & LX_IMAGE_IN_MEMORY)) close(fd);
    return dst;
}

#undef lx_header
#undef lx_object
