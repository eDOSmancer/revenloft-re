/* @modular CODE1 */
/* The file wrappers both backends share (phase 5, lane 5.M; docs/refactor/native-inventory.md section 7 item 3): the
   platform interface's open / read / write / seek / close / delete of a file by its DOS name (include/pf_file.h), with
   the interface's argument order (the handle last) and the offset table of pf_file_seek_entry.  The lower service is the
   C library's handle I/O of <io.h> - open, creat, read, write, lseek, close, unlink, access - with DOS names and
   modes: Watcom's C library on DOS, the host backend's DOS-name layer elsewhere (src/platform/host/dosfs.c through
   tools/port/compat.h: drive letters, '\', any case).  The searches, drives and directories (_dos_findfirst,
   _dos_setdrive, ...) stay with each backend (src/platform/dos/file.c, services.c; src/platform/native/native.c).
   The functions are fragments of the original module of the DOS backend's file.c (CODE.1 m161c0, CODE.2 m411e0),
   moved here unchanged (gate b4: equivalent). */
#include "c1pf.h"
#include <io.h>
#include "pf_open.h"
/* @modular CODE2 */
#include "c2pf.h"
#include <io.h>          /* access, open, creat, close, read, write, lseek, unlink */
#include "pf_open.h"     /* the open() / creat() modes */
/* @fragment CODE1:m161c0:4 */

/* Returns 1 if the file `path` can be accessed with `mode` (C library access()), else 0. */
int pf_file_exists(const char *path, unsigned short mode) { return access(path, mode) == 0; }
/* @fragment CODE2:m411e0:3 */

/* Returns 1 if the file path can be accessed with the access() mode word, else 0. */
int pf_file_exists(const char *path, unsigned short mode) { return access(path, mode) == 0; }
/* @fragment CODE1:m161c0:9 */

/* Opens the file `name` for binary reading. Returns the handle, or -1 on failure. */
int pf_file_open_read(const char *name) { return open(name, O_RDONLY | O_BINARY); }
/* @fragment CODE2:m411e0:8 */

/* Opens an existing file for reading in binary mode; returns the handle or -1. */
int pf_file_open_read(const char *name) { return open(name, O_RDONLY | O_BINARY); }
/* @fragment CODE1:m161c0:10 */

/* Opens the file `name` for binary reading and writing. Returns the handle, or -1 on failure. */
int pf_file_open_rw(const char *name) { return open(name, O_RDWR | O_BINARY); }
/* @fragment CODE2:m411e0:9 */

/* Opens an existing file for reading and writing in binary mode; returns the handle or -1. */
int pf_file_open_rw(const char *name) { return open(name, O_RDWR | O_BINARY); }
/* @fragment CODE1:m161c0:11 */

/* Creates (or truncates) the file `name` with read / write permission. Returns the handle, or -1. */
int pf_file_create(const char *name) { return creat(name, S_IRUSR | S_IWUSR); }
/* @fragment CODE2:m411e0:10 */

/* Creates (or truncates) a file with owner read/write permission; returns the handle or -1. */
int pf_file_create(const char *name) { return creat(name, S_IRUSR | S_IWUSR); }
/* @fragment CODE1:m161c0:12 */

/* Closes the file handle `fd`. */
/* @fragment CODE2:m411e0:11 */

/* Closes a file handle. */
/* @fragment CODE1:m161c0:13 CODE2:m411e0:12 */
void pf_file_close(int fd) { close(fd); }
/* @fragment CODE1:m161c0:14 */

/* Reads `count` bytes from the file `fd` into `buf`. Returns the number of bytes read (-1 on error). */
int pf_file_read(void *buf, unsigned count, int fd) { return read(fd, buf, count); }
/* @fragment CODE2:m411e0:13 */

/* File I/O wrappers: the arguments are in the order (buffer, length, handle) instead of the library's
   (handle, buffer, length).  pf_file_read and pf_file_write return the byte count transferred. */
int pf_file_read(void *buf, unsigned len, int fd) { return read(fd, buf, len); }
/* @fragment CODE1:m161c0:15 */

/* Writes `count` bytes from `buf` to the file `fd`. Returns the number of bytes written (-1 on error). */
int pf_file_write(void *buf, unsigned count, int fd) { return write(fd, buf, count); }
/* @fragment CODE2:m411e0:14 */

int pf_file_write(void *buf, unsigned len, int fd) { return write(fd, buf, len); }
/* @fragment CODE1:m161c0:16 */

/* Moves the file position of `fd` to `pos`, relative to `whence` (0 start, 1 current, 2 end).
   Returns the new position. */
long pf_file_seek(long pos, int whence, int fd) { return lseek(fd, pos, whence); }
/* @fragment CODE2:m411e0:15 */

/* Moves the file position of fd by offset relative to whence (0 = start, 1 = current, 2 = end); returns the new
   position.  Argument order (offset, whence, handle). */
long pf_file_seek(long offset, int whence, int fd) { return lseek(fd, offset, whence); }
/* @fragment CODE1:m161c0:17 */

/* Positions the file `fd` at entry `index` of an offset table: the file starts with a count word, followed
   by one 4-byte offset per entry; the offset at 4 + index * 4 is read and the file is moved to it. */
void pf_file_seek_entry(int index, int fd) { volatile int offset; pf_file_seek(index * 4 + 4, 0, fd); pf_file_read((void *)&offset, 4, fd); pf_file_seek(offset, 0, fd); }
/* @fragment CODE2:m411e0:16 */

/* Positions fd at the data of entry entry_index of an offset-table file: the table of 32-bit absolute offsets starts
   at byte 4 (the first dword of the file is not part of it); the offset found is then seeked to. */
void pf_file_seek_entry(int entry_index, int fd)
{
    long offset;
    lseek(fd, entry_index * 4 + 4, 0);
    read(fd, &offset, 4);
    lseek(fd, offset, 0);
}
/* @fragment CODE1:m161c0:18 */

/* Deletes the file `path`. */
void pf_file_delete(const char *path) { unlink(path); }
/* @fragment CODE2:m411e0:17 */

/* Deletes a file. */
void pf_file_delete(const char *name) { unlink(name); }
